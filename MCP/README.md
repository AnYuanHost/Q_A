# Q_A MCP 插件——设计案与实现说明

围绕 `Fast_CMD`（Q_A 系统内核命令行管理器）构建的 **MCP（Model Context Protocol）服务器**，加载到 Devin 后，可在 Devin 中以工具（tool）形式调用 CMD 所支持的全部内核功能。

## 1. 目标

- 把 `Fast_CMD` 的**交互式命令行功能**改造成**非交互 MCP 工具**——工具参数替代 `std::cin`，JSON 结果替代 `std::cout`。
- 在 Devin 中通过自然语言驱动内核：启动环境、管理意向性对象、读写知识库、加载/编译/执行脚本语言、运行 Bootstrap 匹配与单元测试。
- MCP 生态独立放在 VS 解决方案的 **`MCP/`** 专属文件夹下。

## 2. 总体架构

```
┌─────────────────────────────────────────────────────────────┐
│ Devin（MCP client）                                          │
│   tools/list → 发现工具  tools/call → 调用工具                │
└──────────────────────────────┬──────────────────────────────┘
                               │ JSON-RPC 2.0 / stdio（新行分隔 JSON）
┌──────────────────────────────▼──────────────────────────────┐
│ Q_A_MCP.exe（本插件，MCP server）                             │
│  ├─ MCP_Json    极简 JSON 值 + 解析器 + 序列化器              │
│  ├─ MCP_Server  initialize / tools/list / tools/call 协议循环 │
│  └─ MCP_Tools   工具注册表 + 内核桥接 + 工具处理器            │
└──────────────────────────────┬──────────────────────────────┘
                               │ 直接链接（静态库 + 头文件），进程内调用
┌──────────────────────────────▼──────────────────────────────┐
│ Q_A 内核库（不启动 Fast_CMD 主程序）                          │
│  E_S_M / ESM_Manage / Intentionality / Solution / KRS_Lib /  │
│  Polling_Base / Bootstrap_Base / Fast_CMD（头文件 + Map）      │
└─────────────────────────────────────────────────────────────┘
```

**关键决策**：MCP server **不启动 `Fast_CMD` 交互主循环**，而是直接链接内核库，在进程内调用底层 `Map` 函数——工具是"内核门面"，不是"菜单转发器"。

## 3. 目录结构（VS 解决方案 `MCP/` 文件夹）

```
MCP/
├── README.md                 本设计案
├── Q_A_MCP/
│   ├── Q_A_MCP.vcxproj       VS 工程（ConsoleApplication，输出 Q_A_MCP.exe）
│   ├── MCP_Json.h/.cpp       JSON 值/解析/序列化（无第三方依赖）
│   ├── MCP_Server.h/.cpp     JSON-RPC + stdio 帧协议
│   ├── MCP_Tools.h/.cpp      工具注册表 + 内核会话 + 工具处理器
│   └── MCP_Main.cpp          main() 入口
└── (devin 配置在仓库根 .devin/mcp_config.json)
```

## 4. MCP 协议与传输

- **传输**：stdio，**新行分隔 JSON**（每条消息一行 `\n` 结尾）。
- **RPC**：JSON-RPC 2.0——`initialize`、`tools/list`、`tools/call`、`notifications/initialized`、`ping`。
- **能力声明**：`tools`（无 `resources`/`prompts`）。
- **工具结果**：`{"content":[{"type":"text","text":"..."}],"isError":false}`。

## 5. 内核会话模型

MCP server 维护一个**进程级内核会话**（对应 `MainCMDFunction` 的 `Environment`）：

```cpp
struct MCPKernelSession {
    Element Environment;          // MainInitialize 产出的 10 槽环境对象
    bool Initialized = false;
};
```

- `kernel_startup`：`InitializeStaticEnvironmentElement` → `MainInitialize` → `InitiatorProcedureMain` → `ConstructEnvironmentMain`（等价 `MainCMDFunction` 前四步，但不进交互菜单）。
- `kernel_shutdown`：`MainRecycle` → `RecycleStaticEnvironmentElement`。
- 其余工具从 `Environment` 槽位（`EES`/`KRSPDZ`/`CoreKRSSuperIndex`/`IntentionalityManager`/`SystemSuperIndex`/`AddressCreater`）取资源。

## 6. 工具清单（对应 Fast_CMD 功能树）

### 6.1 内核生命周期

| 工具 | CMD 对应 | 底层 Map |
|---|---|---|
| `kernel_startup` | MainCMDFunction 前四步 | InitializeStatic / MainInitialize / InitiatorProcedureMain / ConstructEnvironmentMain |
| `kernel_shutdown` | MainCMDFunction 后两步 | MainRecycle / RecycleStaticEnvironmentElement |

### 6.2 意向性管理（IntentionalityCMD）

| 工具 | CMD 对应 | 参数 |
|---|---|---|
| `intentionality_login` | Login Intentionality Manager | 无（分配器自动选页选位） |
| `intentionality_logout` | Logout Intentionality Manager | `super_index` |
| `intentionality_select` | Select | `super_index` |
| `intentionality_show` | Show All Intentionality | 无 |
| `intentionality_update` | 退出写回 | 无 |

### 6.3 字典管理（DictionariesCMD）

| 工具 | CMD 对应 |
|---|---|
| `dictionaries_load` | Load Intentionality Super Index Dictionaries |
| `dictionaries_update` | Update Intentionality Super Index Dictionaries |
| `corekrs_load` / `corekrs_show` / `corekrs_login` / `corekrs_logout` / `corekrs_select` / `corekrs_update` | Core KRS Dictionaries CMD |

### 6.4 脚本语言（SolutionCMD）

| 工具 | CMD 对应 |
|---|---|
| `solution_language_load` | Load Solution Language Manager |
| `solution_language_update` | Update Solution Manager |
| `solution_execute` | Solution Execute（KRSPollingDrivenZeroRecursionMain） |
| `solution_single_*` | Solution Single Manage（Load/Add/Login/Logout/Show/Compile） |

### 6.5 Bootstrap 匹配与测试（TestCMD + Bootstrap_Base）

| 工具 | CMD 对应 |
|---|---|
| `bootstrap_test` | Bootstrap Base / SolutionMatch unit test |
| `bootstrap_create_knowledge` | CreateSolutionBootstrapKnowledge |
| `bootstrap_open_dictionaries` | OpenBootstrapIntentionalitySuperIndexDictionaries |
| `single_match` | SingleMatchMain（单节点匹配） |

### 6.6 工具框架元信息

| 工具 | 说明 |
|---|---|
| `mcp_echo` | 回显（连通性自检） |

> 每类工具的**完整参数 schema** 见 `MCP_Tools.cpp` 的注册表（`g_Tools`）。

## 7. 工具注册表（`g_Tools`）

每个工具：

```cpp
struct MCPTool {
    const char* Name;
    const char* Description;
    const char* InputSchema;   // JSON Schema（字符串字面量）
    bool (*Handler)(const JsonValue& args, JsonValue& result);
};
```

工具调用流程：`tools/call` → 按 name 查表 → 解析 `arguments` → `Handler` 执行内核 Map → 构造 `result`（`content` 数组 + `isError`）。

## 8. 安全考虑

- 所有**写操作工具**（login/logout/update/execute）默认 `isError=false` 但返回明确文本；Devin 侧通过 `permissions` 控制 `mcp__q_a__*` 的允许/询问。
- 内核异常（`throw ExcElement`）在工具处理器里 `try/catch`，转成 `isError=true` 的错误文本——MCP server 不因内核异常崩溃。
- 文件路径（`KRS_Base\*.txt`）沿用内核约定，MCP 层不新增路径逃逸。

## 9. Devin 集成

`devin mcp add q_a -- .\MCP\Q_A_MCP\x64\Release\Q_A_MCP.exe`

或 `.devin/mcp_config.json`：

```json
{
  "mcpServers": {
    "q_a": {
      "command": ".\\MCP\\Q_A_MCP\\x64\\Release\\Q_A_MCP.exe",
      "args": []
    }
  }
}
```

工具名空间：`mcp__q_a__kernel_startup`、`mcp__q_a__intentionality_login` 等。

## 10. 实现状态

| 模块 | 状态 |
|---|---|
| 设计案（本文档） | ✅ |
| `MCP_Json`（JSON 值/解析/序列化） | ✅ |
| `MCP_Server`（JSON-RPC/stdio 协议） | ✅ |
| `MCP_Tools`（注册表 + 会话 + 核心工具） | ✅ |
| `Q_A_MCP.vcxproj` + `Q_A.sln` 接入 | ✅ |
| `.devin/mcp_config.json` | ✅ |
| VS 编译验证 | ⏳ 待用户本地编译 |

## 11. 扩展指引

新增一个 CMD 功能工具：

1. 在 `MCP_Tools.cpp` 写 `static bool HandleXxx(const JsonValue& args, JsonValue& result)`——内部调用内核 Map，`try/catch` 包住。
2. 在 `g_Tools[]` 注册 `{ "xxx", "描述", schema, &HandleXxx }`。
3. 重新编译 `Q_A_MCP`，Devin 重启后 `tools/list` 自动发现新工具。