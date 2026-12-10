# Q_A 开发知识包

本包汇集 Q_A 项目的**开发侧知识资产**：Devin 技能（Skill）、智能体档案、任务交底、
项目规则、脱敏配置模板、MCP 服务端源码与部署包、技术手册。
供开发者/智能体快速获取项目上下文，配合 `Q_A_Service_*` 服务包使用。

```
Q_A_DevKit/
├── README.md              ← 本说明
├── skills/                ← Devin 技能（.devin/skills，5 个）
├── agents/                ← 智能体档案（.devin/agents + 仓库根 AGENTS.md）
├── tasks/                 ← 任务交底（.devin/tasks）
├── rules/                 ← 项目规则（.devin/rules，2 条）
├── config/                ← 脱敏后的 MCP 配置模板
├── mcp/
│   ├── Q_A_MCP_src/       ← MCP 服务端 C++ 源码（已剔除构建中间物）
│   └── q_a_mcp/           ← MCP 服务端可部署包
└── manuals/               ← 技术手册
    ├── Bootstrap_MD/      ← Bootstrap_Base 自举引擎手册（10 篇）
    ├── Doc_MD/            ← 内核全库参考手册 + 理论文档（已剔除 pdf/zip）
    ├── frontend_docs/     ← 前端网页手册（脚本语言/插件/术语）
    ├── 项目手册.md         ← 前端项目总手册
    └── README.md          ← 仓库根 README
```

---

## 1. skills/ —— Devin 技能（5 个）

每个目录一份 `SKILL.md`，是 Devin/智能体操作对应领域的**强制检查清单**。

| 目录 | 用途 |
|---|---|
| `kernel-runtime-logic/` | **内核运行逻辑**。内核启动与环境构造、EES 资源挂载、KRS 意向性对象存取与增删改同步、脚本编译/加载、零轮询机（KRSPDZ）启动与解决方案解释执行、意向性网络语义规则。改任何内核/服务代码前必读。 |
| `kernel-service-protocol/` | **服务协议**。服务交换层（Service_Exchange）的交换目录布局、TLV 类型包编码、请求/响应语义、原子认领与防重放规则。实现位于 `Service_Base/h.cpp`、`Service.cpp`。 |
| `plugin-development/` | **插件与知识库开发**。向内核注册插件知识库、191 个插件 `Map` 同模块转发、`SandboxDebug_KRS` 与 16 个 `<Domain>_Debug_KRS` 原生子图替换调试体系、意向性对象条目设计（含 `ConnInfo` 依赖对象直读）、方案归档结构与归属裁决（`solutionOwnerTable`）、前端系统调试/脚本调试对齐规范及双环境验证。 |
| `solution-script-writing/` | **脚本编写**。`.lan`/`.pi` 解决方案的节点语法、参数绑定与语境、状态词强制规则、A/P 边界、共享槽所有权、捕获-构建-收尾流水线、多轮替换链与任务细化设计规则。 |
| `problem-solving/` | **问题解决（经验沉淀库）**。Q_A 平台疑难问题的诊断手法、根因链与验证配方；任务结束时按「症状 → 定位手法 → 根因 → 修复 → 验证」把经验追加到这里（无其他 Skill 匹配时的默认落点）。 |

## 2. agents/ —— 智能体档案

| 文件 | 用途 |
|---|---|
| `AGENTS.md` | **仓库根总规则**（最高优先级）。含强制对齐标准（槽位/坐标系/单位/赋值语义/命名/容器不变式/时序/验证判据）、问答流图渲染口径（只画占位替换 + 分支候选，方向上层指向下层）、生产-消费不变式与源头方案、循环方案占位并行要求、方案归属裁决、长任务一次做完、每次改动必提交、先落分支再合并、任务投递三段式铁律，以及全部历史故障期的根因记录。 |
| `frontend-ui.md` | 前端界面子代理档案：视图/工作区/插件/流图/系统调试界面的实现与浏览器实测约定（零依赖 Node + 原生前端）。 |
| `kbase-dev.md` | 内核知识库子代理档案：KRS 插件库、私有偏移段、意向性对象条目、内核登记链、DLL/Map 原语、依赖图、示例脚本与双环境测试。 |

## 3. tasks/ —— 任务交底

| 文件 | 内容 |
|---|---|
| `ARCH_MIGRATION.md` | 架构迁移交底。 |
| `CASE_DEMO_HANDOFF.md` | 案例演示交接。 |
| `FORM_EMPTY_ISSUE.md` | 表单空值问题交底。 |
| `GUI_SCRIPT_MIGRATION.md` | GUI 脚本迁移交底。 |
| `LOGIN_FIRST_NODE_BIND.md` | 首节点登录绑定交底。 |

## 4. rules/ —— 项目规则（2 条）

| 文件 | 用途 |
|---|---|
| `alignment.md` | **强制对齐验算标准**。凡涉及结构槽位、坐标系、单位、赋值语义（`\|=` / `&=` / `Zero` / `Release`）、命名、容器不变式、时序、验证判据八类特征，动手改代码前必须先完成验算，验算不通过不允许修改。 |
| `packaging.md` | **版本打包规则**。小版本 `Q_A_Service_W<x.y>`（dist/ 留最新 3）与大版本 `A.B.C`（`dist/history/` 永久归档，须 `-Major -Confirm`）的语义与准入核验。 |

## 5. config/ —— 脱敏配置模板

| 文件 | 用途 |
|---|---|
| `mcp_config.json` | MCP 服务器注册模板：`q_a` → `<Q_A_ROOT>\x64\MCPRun\Q_A_MCP.exe`（stdio）。原机器绝对路径已替换为占位符 `<Q_A_ROOT>`，合入前改成自己的仓库根。 |

> 说明：`.devin/*.local.json`（`config.local.json` 工具权限白名单、`mcp_config.local.json`
> 调试构建覆盖）属**本机配置**，含机器相关路径与本地权限，**不随包分发**。

## 6. mcp/ —— MCP 服务端

### `Q_A_MCP_src/` —— C++ 源码（已剔除 `*.iobj`/`*.ipdb`/`*.pdb` 等构建中间物）

| 文件 | 用途 |
|---|---|
| `MCP_Json.h/.cpp` | 无依赖的最小 JSON 值模型（object/array/string/number/bool/null），覆盖 MCP JSON-RPC 所需子集。 |
| `MCP_Server.h/.cpp` | JSON-RPC 服务循环：`HandleMessage` 单条处理、`RunOneLine` 行协议、initialize 元信息。 |
| `MCP_Tools.h/.cpp` | 工具注册表：`ListTools` 列出工具 + `HandleToolCall` 分派执行。 |
| `MCP_Kernel.h/.cpp` | **内核桥**：把工具调用转发给 Q_A 内核 Map——`KernelStartup/Shutdown`（环境初始化/回收）、`KernelBootstrapTest`、`KernelSingleMatch`、`KernelDictionariesLoad`、`KernelIntentionalityShow`。 |
| `MCP_Main.cpp` | 入口：启动服务循环。 |
| `Q_A_MCP.vcxproj` | VS 工程文件。 |

### `q_a_mcp/` —— 可部署包

| 文件/目录 | 用途 |
|---|---|
| `KRS/` | 内核知识库数据（`KRS_Base` + `Data`）——**必须与 exe 保持相对位置**（`..\..\KRS\KRS_Base` 相对加载）。 |
| `install.bat` / `install.ps1` | 一键安装：生成绝对路径 `mcp_config.json` + 连通性验证。 |
| `mcp_config.json` | MCP 客户端配置模板（command 改绝对路径后合入客户端）。 |
| `README.md` | 部署说明（目录结构有严格要求）。 |

> 二进制（`*.exe`/`*.dll`）按瘦身口径不入包，部署请用服务包内的运行目录或自行编译。

## 7. manuals/ —— 技术手册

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
| `MainMarkDown.md` | **主手册**：全库索引与总览。 |
| `Review_Report.md` | 库级评审报告。 |
| `TextualMaterial/` | **理论文档**：BasicTheory（非公理思想/意向性网络/问答理论/智能体模型）+ FrameworkTheory——理解 Q_A 设计哲学的入口。 |
| `Lib_Introduce/` | **逐 API 参考手册**（约 840 篇，一函数一文档）。`Q_A_Lib_Introduce.md` 为索引。按工程分目录： |

`Lib_Introduce` 各目录对照：

| 目录 | 对应库 | 内容 |
|---|---|---|
| `Math-Project` | Math | UInt/SuperIndex 算术与比较 |
| `Language-Project` | Language | Stream/String 元素操作 |
| `Language_IO-Project` | Language_IO | WinFile 流式读写 |
| `I_O-Project` | I_O | Fstream 文件流（元素线读写） |
| `E_S_M-Project` | E_S_M | Element/序偶/元素结构基础（含 `\|=`/`&=` 赋值语义） |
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

- **接入 Devin/智能体**：把 `skills/` 合入目标项目 `.devin/skills/`，`agents/AGENTS.md`
  放到仓库根或 `.devin/rules/`，`rules/` 合入 `.devin/rules/`；
  `config/mcp_config.json` 的 `q_a` 条目（先把 `<Q_A_ROOT>` 换成实际仓库根）合入 MCP 客户端配置。
- **部署 MCP**：用 `mcp/q_a_mcp/`（含安装脚本），源码仅作参考/二次开发。
- **查 API**：`Doc_MD/MainMarkDown` 总览 → `Lib_Introduce/<工程>/` 查单函数。
- **写脚本**：先看 `frontend_docs/脚本语言手册.md` + `skills/solution-script-writing`。
- **懂原理**：`Doc_MD/TextualMaterial`（理论）+ `Bootstrap_MD/`（匹配引擎实现）。
- **开工前**：读 `agents/AGENTS.md` 与 `rules/alignment.md`——改动前必须完成对齐验算。

---

## 打包口径（安全）

- 不含 `.devin/*.local.json`（本机配置/权限/路径）。
- 不含密钥、凭据、机器绝对路径（`mcp_config.json` 已替换为 `<Q_A_ROOT>`）。
- 不含可执行/调试产物与构建中间物：`.exe .dll .pdb .ilk .obj .lib .exp .iobj .ipdb .idb
  .tlog .recipe .lastbuildstate .log .bin .res .sbr .bsc`。
- 不含大体积二进制/存档手册：`.pdf .docx .zip .rar .7z`。
- 生成脚本：`tools/build-devkit.py`（`python tools/build-devkit.py <版本号>`）。