# Q_A MCP Server

Q_A 系统内核的 MCP（Model Context Protocol）服务端，暴露内核启动、知识库（KRS）意向性对象查询、Bootstrap 单元测试等工具。

## 目录结构（请勿改动，路径有严格要求）

```
q_a_mcp/
├── x64/
│   └── Release/
│       ├── Q_A_MCP.exe          # 主程序（Release x64）
│       ├── MSVCP140.dll         # 已附带的 VC++ 运行时（x64）
│       ├── VCRUNTIME140.dll
│       └── VCRUNTIME140_1.dll
├── KRS/                         # 内核知识库数据（必须与 exe 保持此相对位置）
│   ├── KRS_Base/
│   └── Data/
├── install.bat                  # 一键安装入口（双击运行）
├── install.ps1                  # 一键安装脚本（生成绝对路径配置 + 连通性验证）
├── mcp_config.json              # MCP 客户端配置模板
└── README.md
```

**重要**：`Q_A_MCP.exe` 必须位于 `x64\Release\` 下（即包根向下两层）。
内核启动时按 `..\..\KRS\KRS_Base\<超索引>.txt` 相对路径加载知识库，
exe 已自动把工作目录锚定到自身所在目录，因此只要保持上述结构即可在任意位置运行。

## 部署步骤

### 方式一：一键安装（推荐）

1. 把 `q_a_mcp` 整个目录解压/复制到目标机器（Windows x64）。
2. 双击运行 `install.bat`（或右键 `install.ps1` → "使用 PowerShell 运行"）。
   脚本会自动：①生成**绝对路径**的 `mcp_config.json`；②对 exe 做一次连通性测试并打印结果。
3. 把脚本输出的 `q_a` 配置合并进你的 MCP 客户端（例如 Devin 的 `mcpServers`）。

### 方式二：手动配置

1. 编辑 `mcp_config.json`，把 `command` 改为 `Q_A_MCP.exe` 的**绝对路径**。

   例如，若解压到 `D:\tools\q_a_mcp`，则：

   ```json
   {
     "mcpServers": {
       "q_a": {
         "command": "D:\\tools\\q_a_mcp\\x64\\Release\\Q_A_MCP.exe",
         "args": []
       }
     }
   }
   ```

2. 把这段配置合并进 MCP 客户端配置。

> 模板默认 `command` 是相对路径 `x64\\Release\\Q_A_MCP.exe`，少数客户端支持；为稳妥起见推荐用**方式一**生成绝对路径版本。

## 运行时依赖

- 已随包附带 `MSVCP140.dll` / `VCRUNTIME140.dll` / `VCRUNTIME140_1.dll`（放在 exe 同目录，Windows 会优先加载）。
- 其余 `api-ms-win-crt-*.dll`（Universal CRT）为 Windows 10 及更高版本的系统自带组件，无需额外安装。
- 目标机器需为 **Windows 10/11 x64**（或已安装 UCRT 的 Windows 7/8 x64）。

## 提供的工具

| 工具 | 说明 |
|---|---|
| `mcp_echo` | 回显文本，用于 MCP 连通性自检 |
| `kernel_startup` | 初始化内核环境（静态环境 → MainInitialize → KRS 恢复 → 环境构造） |
| `kernel_shutdown` | 回收内核环境（MainRecycle + RecycleStatic） |
| `bootstrap_test` | 运行 Bootstrap_Base 的 SolutionMatch + SingleMatch 单元测试 |
| `single_match` | 单节点匹配边界自检（NodeAddress=UINT_MAX） |
| `dictionaries_load` | 加载意向性超索引字典（需先 kernel_startup） |
| `intentionality_show` | 列出所有意向性对象（需内核会话） |

## 验证

启动后可先调用 `mcp_echo`（回显）确认连通，再调用 `kernel_startup`（应返回 `kernel initialized`），
最后调用 `intentionality_show`（应返回 47 个意向性对象及其中文显示名）。