# Q_A 开发知识包 0.0.0

本包汇集 Q_A 项目的**开发侧知识资产**：Devin 技能（Skill）、项目规则、MCP 服务端、技术手册。
供开发者/智能体快速获取项目上下文，配合 `Q_A_Service_*` 服务包使用。

```
Q_A_DevKit_0.0.0/
├── README.md              ← 本说明
├── skills/                ← Devin 技能（.devin/skills）
├── rules/                 ← 项目规则（.devin/rules）
├── config/                ← Devin 项目配置（.devin/*.json）
├── mcp/
│   ├── Q_A_MCP_src/       ← MCP 服务端 C++ 源码
│   └── q_a_mcp/           ← MCP 服务端可部署包（exe+KRS+安装脚本）
└── manuals/               ← 技术手册
    ├── Bootstrap_MD/      ← Bootstrap_Base 自举引擎手册（10 篇）
    ├── Doc_MD/            ← 内核全库参考手册 + 理论文档
    ├── frontend_docs/     ← 前端网页手册（脚本语言/插件/术语）
    ├── 项目手册.md         ← 前端项目总手册
    └── README.md          ← 仓库根 README
```

---

## 1. skills/ —— Devin 技能（4 个）

每个目录一份 `SKILL.md`，是 Devin/智能体操作对应领域的**强制检查清单**。

| 目录 | 用途 |
|---|---|
| `kernel-runtime-logic/` | **内核运行逻辑**。内核启动与环境构造、EES 资源挂载、KRS 意向性对象存取与增删改同步、脚本编译/加载、零轮询机（KRSPDZ）启动与解决方案解释执行、意向性网络语义规则。改任何内核/服务代码前必读。 |
| `kernel-service-protocol/` | **服务协议**。服务交换层（Service_Exchange）的请求/响应 wire 格式、op 路由、daemon 交互约定。调 `kbase.*`/`kb.obj.*`/`assist.*` 等 op 时对照。 |
| `plugin-development/` | **插件开发**。向内核注册插件知识库、公开映射最小导出原则、方案归档对象结构（ISID 槽 `+40..`）、提交流程。 |
| `solution-script-writing/` | **脚本编写**。`.lan`/`.pi` 解决方案的节点语法、状态词强制规则、A/P 边界、共享槽所有权、捕获-构建-收尾流水线、多轮替换链与任务细化设计规则。 |

## 2. rules/ —— 项目规则

| 文件 | 用途 |
|---|---|
| `packaging.md` | **版本打包规则**。小版本 `Q_A_Service_W<x.y>`（dist/ 留最新 3）与大版本 `A.B.C`（`dist/history/` 永久归档，须 `-Major -Confirm`）的语义与准入核验。 |

## 3. config/ —— Devin 项目配置

| 文件 | 用途 |
|---|---|
| `mcp_config.json` | MCP 服务器注册：`q_a` → `x64\MCPRun\Q_A_MCP.exe`（stdio）。 |
| `mcp_config.local.json` | 本地覆盖：指向 `x64\Debug\Q_A_MCP.exe`（调试构建）。 |
| `config.local.json` | Devin 工具权限白名单（msbuild/python/git 等 Exec 许可）。 |

## 4. mcp/ —— MCP 服务端

### `Q_A_MCP_src/` —— C++ 源码

| 文件 | 用途 |
|---|---|
| `MCP_Json.h/.cpp` | 无依赖的最小 JSON 值模型（object/array/string/number/bool/null），覆盖 MCP JSON-RPC 所需子集。 |
| `MCP_Server.h/.cpp` | JSON-RPC 服务循环：`HandleMessage` 单条处理、`RunOneLine` 行协议、initialize 元信息。 |
| `MCP_Tools.h/.cpp` | 工具注册表：`ListTools` 列出工具 + `HandleToolCall` 分派执行。 |
| `MCP_Kernel.h/.cpp` | **内核桥**：把工具调用转发给 Q_A 内核 Map——`KernelStartup/Shutdown`（环境初始化/回收）、`KernelBootstrapTest`、`KernelSingleMatch`、`KernelDictionariesLoad`、`KernelIntentionalityShow`。 |
| `MCP_Main.cpp` | 入口：启动服务循环。 |
| `Q_A_MCP.vcxproj` | VS 工程文件（含 `.user` 本地配置）。 |

### `q_a_mcp/` —— 可部署包（直接可装）

| 文件/目录 | 用途 |
|---|---|
| `x64/` | `Q_A_MCP.exe` + `Bootstrap_Base.dll` + VC++ 运行时。 |
| `KRS/` | 内核知识库数据（`KRS_Base` + `Data`）——**必须与 exe 保持相对位置**（`..\..\KRS\KRS_Base` 相对加载）。 |
| `install.bat` / `install.ps1` | 一键安装：生成绝对路径 `mcp_config.json` + 连通性验证。 |
| `mcp_config.json` | MCP 客户端配置模板（command 改绝对路径后合入客户端）。 |
| `README.md` | 部署说明（目录结构有严格要求）。 |

## 5. manuals/ —— 技术手册

### `Bootstrap_MD/` —— 自举匹配引擎手册（10 篇，`Bootstrap_Base/MD`）

`README.md` 是目录索引。按编号读：

| 文件 | 内容 |
|---|---|
| `00-项目概述` | 定位、架构分层、与内核关系 |
| `01-数据结构参考` | 全部 `*_Struct` 槽位常量与 Set 测试约定 |
| `02-SolutionMatch-复杂父任务匹配` | 分层子图匹配引擎 SMIO/SMMO/SMMAO/SLMIO/SMFRM 全链 |
| `03-SingleMatch-单节点匹配` | 轻量单节点匹配器 SM/SMR + RPTF 复用 |
| `04-SolutionBootstrap-字典与捕获` | BSDM/BCD/BSDMLD 字典管理器 + CatchInspire/ConstructSolution |
| `05-IntentionalityCreater-自举知识库` | 32 个 `CreateIntentionality_*` + 知识库构造 |
| `06-InformationCreater-上下文词典` | ContextDictionaries / ContextActiveDictionaries |
| `07-测试指南` | Code_Test 测试 Map、BootstrapTestMain 入口、用例清单 |
| `08-已知问题与风险` | 旧超索引体系、定长数组、异常约定、修复遗留 |
| `09-自举构建流水线-脚本化设计` | 挂起→捕获→匹配→替换流水线的脚本化设计 |

### `Doc_MD/` —— 内核全库参考手册（`Doc/MD`）

| 文件/目录 | 用途 |
|---|---|
| `MainMarkDown.md` / `MainMarkDown.pdf` | **主手册**：全库索引与总览（pdf 为编译版）。 |
| `Review_Report.md` | 库级评审报告。 |
| `TextualMaterial/` | **理论文档**：BasicTheory（非公理思想/意向性网络/问答理论/智能体模型）+ FrameworkTheory——理解 Q_A 设计哲学的入口。 |
| `Lib_Introduce/` | **逐 API 参考手册**（~840 篇，一函数一文档）。`Q_A_Lib_Introduce.md` 为索引。按工程分目录： |

`Lib_Introduce` 各目录对照：

| 目录 | 对应库 | 内容 |
|---|---|---|
| `Math-Project` | Math | UInt/SuperIndex 算术与比较 |
| `Language-Project` | Language | Stream/String 元素操作 |
| `Language_IO-Project` | Language_IO | WinFile 流式读写 |
| `I_O-Project` | I_O | Fstream 文件流（元素线读写） |
| `E_S_M-Project` | E_S_M | Element/序偶/元素结构基础 |
| `ESM_Manage-Project` | ESM_Manage | EES 环境检索器、SubEES 挂载 |
| `Intentionality-Project` | Intentionality | 意向性对象读写/序偶操作 |
| `KRS_Base-Project` | KRS_Base | KRS 基础（零轮询机等） |
| `KRS_Lib-Project` | KRS_Lib | CoreKRS 管理器/字典/符号表/元素表 |
| `MapSearcher-Project` | MapSearcher | 映射检索器 |
| `Polling_Base-Project` | Polling_Base | 轮询驱动原语 |
| `Question_Answer-Project` | Question_Answer | 问答流图节点 |
| `SandBox-Project` | SandBox | 沙箱 |
| `Solution-Project` | Solution | 脚本语言/解决方案工厂/管理器 |
| `Thread_Base-Project` | Thread_Base | 线程/锁/并发原语 |

### `frontend_docs/` —— 前端手册（`前端网页/app/docs`）

| 文件 | 用途 |
|---|---|
| `文档索引.md` | 文档总目录入口。 |
| `脚本语言手册.md` | **`.lan`/`.pi` 语法完整手册**（节点/参数/状态词/并行构造）。 |
| `术语表.md` | 意向性/质性/质料/EES/ISID 等术语定义。 |
| `能力目录.md` | 前端与内核能力清单。 |
| `常数扩展提案.md` | 常数库扩展设计提案。 |
| `插件/` | 各前端插件独立文档（kbase-manager、kbase-write、script-*、lint-plus、plugin-dev、通信协议、常数插件案例等）。 |
| `插件示例/` | `Solution.lan`/`.pi` 可运行示例。 |

### 顶层两份

| 文件 | 用途 |
|---|---|
| `项目手册.md` | 前端网页项目总手册（架构/目录/开发约定）。 |
| `README.md` | 仓库根 README：Q_A 系统总览。 |

---

## 使用建议

- **接入 Devin/智能体**：把 `skills/` 合入目标项目 `.devin/skills/`，`config/mcp_config.json` 的 `q_a` 条目合入 MCP 客户端配置。
- **部署 MCP**：直接用 `mcp/q_a_mcp/`（内含 exe+KRS+安装脚本），源码仅作参考/二次开发。
- **查 API**：`Doc_MD/MainMarkDown` 总览 → `Lib_Introduce/<工程>/` 查单函数。
- **写脚本**：先看 `frontend_docs/脚本语言手册.md` + `skills/solution-script-writing`。
- **懂原理**：`Doc_MD/TextualMaterial`（理论）+ `Bootstrap_MD/`（匹配引擎实现）。
