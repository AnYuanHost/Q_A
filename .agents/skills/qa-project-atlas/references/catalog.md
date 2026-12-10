# Q_A 项目全量可用资料台账（Verified Catalog）

本文档记录 Q_A 仓库内所有经实测盘点确认的资料、手册、规则、知识库文档、工具脚本与工程源码位置，供 `qa-project-atlas` 按需展开查阅。所有路径均相对于仓库根 `<Q_A_ROOT>`。

---

## 1. 顶层入口与智能体规约资产

### 1.1 仓库根文档
| 路径 | 体量 | 定位与核心内容 |
|---|---|---|
| `AGENTS.md` | ~203 KB / 9635 行 | **最高优先级本地协作总规约**（在 `.gitignore` 中保持本地不入远端库）。含强制对齐标准、问答流图渲染口径、生产-消费不变式、循环方案占位并行、方案归属裁决、长任务闭环、Git 分支/提交铁律、任务投递三段式铁律、启动连通性判据，以及各期引擎/前端排障实录。 |
| `README.md` | ~3 KB / 78 行 | 项目一页纸总览：快速启动（`start-all.cmd`）、三层完备性闸门（`tools/kb_selftest.py`）、目录速览与当前能力基线。 |
| `README_DEV.md` | ~25 KB / 702 行 | **开发者交接主手册**：环境要求、`..\..\Q_A` 两层父目录命名硬约束、MSBuild 全量与单项目编译、产物复制（`x64/Release/`）、`tools/svc.py` 文件交换请求、知识库组织、新增知识库 SOP、诊断开关与打包流程。 |

### 1.2 `.devin/` 智能体资产（已通过 `.agents/skills.json` 桥接至 Antigravity）
| 分类 | 路径 | 说明 |
|---|---|---|
| 总说明 | `.devin/DEVKIT_README.md` | DevKit 开发知识包目录结构与打包脱敏说明。 |
| 规则契约 | `.devin/rules/alignment.md` | **强制对齐标准**：槽位、页/行/扁平槽坐标、字节 vs 元素个数、`\|=`/`&=`/`Zero`/`Release` 赋值语义、参数名 vs 语境名、容器不变式、登录时序、验证判据八项验算。 |
| 规则契约 | `.devin/rules/packaging.md` | **版本打包规则**：小版本 `Q_A_Service_W<x.y>` 与大版本 `A.B.C` 准入核验。 |
| 领域 Skill | `.devin/skills/kernel-runtime-logic/SKILL.md` | 内核启动序列、Environment 构造、SubEES 挂载、KRS 意向性对象读写、脚本编译加载、零轮询机（KRSPDZ）解释执行（13662 行）。 |
| 领域 Skill | `.devin/skills/kernel-service-protocol/SKILL.md` | `KRS/Service_Exchange` 交换目录、TLV 类型包编码、请求/响应语义、原子认领与防重放规则（3264 行）。 |
| 领域 Skill | `.devin/skills/plugin-development/SKILL.md` | 插件知识库注册、质性/质料模型、私有偏移段、方案归档对象、`solutionOwnerTable` 归属裁决、双环境验证（5276 行）。 |
| 领域 Skill | `.devin/skills/solution-script-writing/SKILL.md` | `.lan`/`.pi` 语法、状态词硬约束（`Tractable`/`Pending`/`Untractable`/`TraUntractable`）、A/P 边界、无 BOM 铁律、捕获-构建-收尾流水线（3505 行）。 |
| 领域 Skill | `.devin/skills/problem-solving/SKILL.md` | 平台疑难问题经验沉淀库（通用诊断顺序 + 历次根因链与验证配方，5059 行）。 |
| 角色档案 | `.devin/agents/frontend-ui.md` | 前端界面开发约束（零依赖 Node + 原生前端）与 5 条自动化自检配方。 |
| 角色档案 | `.devin/agents/kbase-dev.md` | 内核知识库开发约束、已占用偏移段/超索引清单（新库严禁冲突）与构建配方。 |
| 专项交底 | `.devin/tasks/ARCH_MIGRATION.md` | 代码逻辑下沉为链接库能力 + 方案承载运行逻辑的 SOP 与路线图。 |
| 专项交底 | `.devin/tasks/GUI_SCRIPT_MIGRATION.md` | C++ GUI 向脚本语言移植方案与帧循环实证。 |
| 专项交底 | `.devin/tasks/CASE_DEMO_HANDOFF.md` | 三段论范式案例改造交接与诊断指纹速查。 |
| 专项交底 | `.devin/tasks/FORM_EMPTY_ISSUE.md` | 表单内容为空问题档案与复现实验记录。 |
| 专项交底 | `.devin/tasks/LOGIN_FIRST_NODE_BIND.md` | 首节点读到未初始化绑定（Login 槽字典序）定位档案。 |

---

## 2. 内核理论、全库 API 手册与自举引擎专册

### 2.1 自举引擎手册（`Bootstrap_Base/MD/`，共 12 篇）
- `README.md`：阅读顺序索引
- `00-项目概述.md`：自举层定位与内核关系
- `01-数据结构参考.md`：`*_Struct` 槽位常量与测试约定
- `02-SolutionMatch-复杂父任务匹配.md`：分层子图匹配引擎（SMIO / SMMO / SMMAO / SLMIO / SMFRM）
- `03-SingleMatch-单节点匹配.md`：轻量单节点匹配器 SM / SMR
- `04-SolutionBootstrap-字典与捕获.md`：BSDM / BCD / BSDMLD 字典管理与 `CatchInspire` / `ConstructSolution`
- `05-IntentionalityCreater-自举知识库.md`：32 个 `CreateIntentionality_*` 构造器
- `06-InformationCreater-上下文词典.md`：`ContextDictionaries` / `ContextActiveDictionaries`
- `07-测试指南.md`：`Code_Test` 测试 Map 与 `BootstrapTestMain`
- `08-已知问题与风险.md`：旧超索引体系、定长数组与异常约定
- `09-自举构建流水线-脚本化设计.md`：挂起→捕获→匹配→替换流水线脚本化
- `09-KRSPDZ引擎稳定性修复方案.md`：零轮询机稳定性修复专题

### 2.2 内核参考主手册与理论文献（`Doc/MD/`）
- **总入口**：
  - `Doc/MD/MainMarkDown.md`（全库索引）
  - `Doc/MD/Review_Report.md`（库级评审报告）
  - `Doc/MD/Solution_Language_Manual.md`（内核侧解决方案语言详尽手册，48 KB）
- **基础哲学与智能体理论（`Doc/MD/TextualMaterial/`，22 篇 Markdown + 1 篇 `.docx`）**：
  - `BasicTheory/PhilosophyIdea/NonAxion/`：非公理推理思想（`Various_Aspects_Of_Non-Axiomatic.md` + 辩证重构 `.docx`）
  - `BasicTheory/PhilosophyIdea/IntentionalityNetwork/`：意向性基本模式、意向性网络与工具（4 篇）
  - `BasicTheory/PhilosophyIdea/SetTheory_And_Process/`：变集定义与应用、过程引论（3 篇）
  - `BasicTheory/PhilosophyIdea/Question_And_Answer/`：问答普遍性、理想与现实问题、解决方案（4 篇）
  - `BasicTheory/Intelligent_Agent_Model/`：单智能体（语境与 EES、轮询驱动与零轮询机 ZPD）及智能体群模型
  - `FrameworkTheory/Catalogue.md`：框架理论目录
- **逐函数 API 参考手册（`Doc/MD/Lib_Introduce/`，共 816 篇 Markdown）**：
  - 总索引：`Doc/MD/Lib_Introduce/Q_A_Lib_Introduce.md`
  - 覆盖 15 个核心基础工程：
    `E_S_M-Project`（Element/序偶/元素结构与赋值语义）、`ESM_Manage-Project`（EES/SubEES）、`Math-Project`、`Language-Project`、`Language_IO-Project`、`I_O-Project`、`Intentionality-Project`（115 篇）、`KRS_Base-Project`（39 篇）、`KRS_Lib-Project`（103 篇）、`MapSearcher-Project`、`Polling_Base-Project`（81 篇）、`Question_Answer-Project`、`SandBox-Project`、`Solution-Project`（171 篇）、`Thread_Base-Project`

---

## 3. 知识库（`KRS/`）与静态数据表（`Txt/`）

### 3.1 `KRS/` 权威知识库资产
- **70+ 个 `*_KRS`（及 `KRS_Base`）知识库目录**：
  - 66 个知识库配有 UTF-8 可直读的 **`KRS/<库目录>/意向性对象手册.md`**（记录该库所有对象的 SuperIndex、ShowStream、质性槽位与语义；其中 `DocKernel_KRS` 221 KB、`Math_KRS` 75 KB、`Calc_KRS` 53 KB、`MathInit_KRS` 45 KB、`Bootstrap_KRS` 41 KB）。
  - 数据载体：`merged.txt`（GBK + TLV 二进制挂载通道）与 `_version.txt`。
  - 主要知识库族：
    - 核心与自举：`KRS_Base`、`Bootstrap_KRS`、`Filter_KRS`、`Context_KRS`、`Constant_KRS`、`MaterialType_KRS`、`Service_KRS`、`Assist_KRS`、`Workshop_KRS`、`QuestionFlowMaintain_KRS`、`SandboxDebug_KRS`
    - 零轮询与多智能体：`ZeroPolling_KRS`、`ZeroPollingRun_KRS`、`SubAgent_KRS`、`Monitor_KRS`
    - 数学与集合论：`Math_KRS`、`MathInit_KRS`、`Calc_KRS`、`Calc_Service_KRS`、`SetTheory_KRS`、`MiscSetTheory_KRS`
    - 逻辑与管理范式：`Logic_Term_KRS`、`Logic_Categorical_KRS`、`Logic_Syllogism_KRS`、`Logic_Deduction_KRS`、`Paradigm_Core_KRS`、`Paradigm_Registry_KRS`、`Paradigm_Dispatch_KRS`、`Paradigm_Syllogism_KRS`、`Paradigm_Conclusion_KRS`、`Paradigm_SyllogismCase_KRS`、`Paradigm_SyllogismView_KRS`、`CaseFixture_KRS`
    - 认识论群（25 个 `Epi_*_KRS`）：涵盖概念、论证、信念修正、知识来源、辩护、经验论、唯理论、康德、中国古典、正理派、佛教量论、自然化认识论等
    - 界面与表单：`Form_KRS`、`ImGui_KRS`、`ImGuiCore_KRS`、`ImGuiWidget_KRS`、`ImGuiTheme_KRS`、`UiFrame_KRS`、`UiRender_KRS`
    - 文档知识库群（7 个 `Doc*_KRS`）：`DocKernel_KRS`、`DocManual_KRS`、`DocNotes_KRS`、`DocManage_KRS`、`DocApp_KRS`、`DocProject_KRS`、`DocEntries_KRS`
- **解决方案脚本源码（`KRS/Data/KRS_Solution/`）**：
  - 共 **223 对 `.lan` + `.pi`** 无 BOM 源码文件（问答流图替换规则与参数绑定声明）。
- **胡塞尔意向性 / 解决方案域概念图谱（`KRS/Data/Obsidian/Q_A/`）**：
  - 共 **93 篇 Obsidian 双链 Markdown**，分为 `解决方案域/` 与 `胡塞尔知识图谱域/`，用 `质性：[[X]] 质料：[[Y]]` 描述内核元模型。

### 3.2 `Txt/` 内核静态表与测试文本（33 个 `.txt`）
- `Txt/ESM_LibManage/`：`ESM_Manage.txt`、`ESM_Name.txt`、`ESM_Table.txt`（底层 Element/Set/Map 注册名表）
- `Txt/Bootstrap_LibManage/Bootstrap_Manage.txt`：自举算子名表
- `Txt/SolutionBootstrap/*.txt`（23 个）：自举初始化与释放节点配置表
- `Txt/SolutionLanguage/` 与 `Txt/Test_Txt/`：脚本语言与表达式测试样本

---

## 4. 项目专题设计方案、历史日志与 Office/图纸档案（`Doc/`）

### 4.1 `Doc/项目资料/`（18 篇 Markdown 设计案 + 计划书附件）
- **核心架构与知识库群设计方案（可直接 `read_file`）**：
  - `零轮询机知识库群-设计方案.md`、`零轮询机知识库群-设计增补案一-子智能体独立性.md`、`零轮询机知识库群-交付报告.md`
  - `Daemon监控智能体-设计方案.md`
  - `管理范式知识库群-设计方案.md`
  - `演绎推理知识库群-设计方案.md`
  - `认识论知识库群-建设计划.md`、`意向性认识论知识库群-扩展设计方案.md`
  - `界面知识库群-设计方案.md`、`imgui知识库设计方案.md`
  - `知识库辅助库-设计方案.md`、`知识库分离标准与规程.md`
  - `问答流图渲染模式重构方案.md`
  - `操作工具生态计划案.md`、`分发包组件开发能力评估标准.md`
  - `ShowStream汉化检查报告.md`、`kbase.list内存净增问题记录.md`、`路演PPT大纲.md`
- **计划书与合规附件（`Doc/项目资料/计划书附件/`）**：
  - `00_附件清单.md`、`B_技术证据与验证.md`、`C_市场与客户测算.md`、`E_团队与AI协作.md`、`F_知识产权与合规.md`、`F_LICENSE_LGPL-2.1.txt`、`G_演示与部署说明.md`、`H_待补材料清单.md`
  - 同名 `.docx`/`.pdf`、`A_2.1行业背景.{docx,pdf}`、`D_财务预测与资金用途.xlsx` 及上层 `项目计划书.docx`

### 4.2 `Doc/` 下的 Excel / Word / Draw.io 档案（通过 `qa_docs.py` 直读）
- **总索引表**：`Doc/文档一览.xlsx`（53 行，编号索引早期开发日志与接口表）
- **接口文档（`Doc/接口文档/`）**：
  - `主程序/Q_A_Table.xlsx`（1029 条 `ESM_Manage` Element/Set/Map 全表）
  - `主程序/Q_A.docx`（主程序接口说明文档）
  - `知识库/意向性超索引.xlsx`（34 项核心 ISID 编号、代码与英文全称对照）与 `意向性超索引（旧）.xlsx`
- **错误排查日志（`Doc/错误日志/`，3 篇 `.docx`）**：
  - `核心代码错误日志/总元素环境检索器错误排查日志.docx`
  - `核心代码错误日志/字典序子环境检索器错误排查日志.docx`
  - `Old/错误检查文档.docx`
- **主程序与问答机开发日志（`Doc/开发日志/`）**：
  - `主程序开发日志/问答机开发日志/*.docx`（39 篇开发演进记录）+ `旧日志工作总结.docx` + `Old/{Math,模型建构}.docx`
  - `主程序开发日志/问答机开发日志/所用图/`（34 张 `.drawio` 源文件、17 张 `.png`、6 张 `.svg`）

---

## 5. 前端网页、MCP 与运维工具链

### 5.1 前端网页与插件文档（`前端网页/`）
- **总纲**：`前端网页/项目手册.md`（45 KB）、`前端网页/README.md`、`前端网页/CONTRIBUTING.md`、`前端网页/app/README.md`
- **应用内文档中心（`前端网页/app/docs/`）**：
  - `文档索引.md`（90 KB 聚合索引）、`脚本语言手册.md`、`术语表.md`、`能力目录.md`、`常数扩展提案.md`
  - `插件/`（22 篇）：`README.md`、`通信协议.md`、`案例_常数插件.md` 及 19 个插件独立说明（`kbase-manager`、`kbase-write`、`flow-preview`、`intentionality`、`script-runner`、`lint-plus` 等）
- **辅助子项目**：`前端网页/app/cpp/`（CLI/插件 C++ 示例）、`前端网页/vscode-q_a-lan/README.md`（VS Code `.lan` 语法插件）、`前端网页/交付/*.md`（6 份交付与计划文档）

### 5.2 MCP 服务端（`MCP/` 与 `q_a_mcp/`）
- `MCP/README.md` + `MCP/Q_A_MCP/`（C++ stdio JSON-RPC 服务端源码：`MCP_Kernel.cpp`、`MCP_Tools.cpp`、`MCP_Server.cpp`）
- `q_a_mcp/README.md` + `install.ps1`（独立部署模板）

### 5.3 运维、构建、验证与诊断工具（`tools/` 与根启动器）
- **唯一支持启动/停机/验活入口**：
  - 仓库根 `start-all.cmd`、`stop-all.cmd`、`verify-conn.cmd` → 调用唯一源头 `tools/launch/*.ps1`（`qa-common.ps1`、`start-all.ps1`、`stop-all.ps1`、`verify-conn.ps1`）
- **核心运维与验证脚本（`tools/`）**：
  - `tools/svc.py`：向 `KRS/Service_Exchange` 发送任意内核服务 op（如 `service.ping`、`kbase.list`、`inspect.flow`）
  - `tools/kb_selftest.py`：三层功能完备性发布闸门（库枚举 / 归档齐备 / 方案可编译）
  - `tools/align_check.py`：对齐标准静态检查辅助
  - `tools/lan_check.py`、`tools/placeholder_audit.py`、`tools/pi_si_type_audit.py`：`.lan`/`.pi` 语法与占位审计
  - `tools/sandbox_debug_audit.py`、`tools/dbg_case_run.py`、`tools/calc_e2e_run.py`、`tools/paradigm_sandbox_e2e.py`：沙盒与端到端回归
  - `tools/package-service.ps1`、`tools/build-devkit.py`、`tools/build-source-kit.py`：服务包、开发知识包与源码交接包构建器

### 5.4 C++ 工程全景（43 个 `.vcxproj`）
- **内核底层与数据结构**：`E_S_M`、`ESM_Manage`、`Math`、`Language`、`Language_IO`、`I_O`、`Thread_Base`、`MapSearcher`
- **意向性、知识库与问答引擎**：`Intentionality`、`Question_Answer`、`Polling_Base`、`KRS_Base`、`KRS_Lib`、`DL_KRS`、`Solution`、`SandBox`
- **自举、服务宿主与控制台**：`Bootstrap_Lib`、`Bootstrap_Base`、`Service_Base`、`Fast_CMD`、`CMD_Base`、`Q_A_Start`、`Interpreter`、`Interpreter_IO`、`Expression_Win`、`DebugTool`、`Test`、`CCodeTest`、`MCP/Q_A_MCP`
- **模块化插件知识库工程**：`Constant_Base`、`Context_Base`、`Workshop_Base`、`ZeroPolling_Base`、`ZeroPollingRun_Base`、`SubAgent_Base`、`Monitor_Base`、`ImGuiVendored`、`ImGuiCore_Base`、`ImGuiWidget_Base`、`ImGuiTheme_Base`、`UiFrame_Base`、`UiRender_Base`、`QaGui`
