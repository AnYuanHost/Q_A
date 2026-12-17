# Q_A

Q_A 是一个**问答 / 演绎推理平台**：内核（C++）解释「问答流图」，把问题拆成子问题、
按知识库里的解决方案逐步替换并执行，直到得出答案。

- 操作手册、设计文档、开发日志见 `Doc/`
- `Txt/` 存放各级**文本数据**，不放文档
- `Test` 库为测试库，生成测试程序；其余库均生成静态库

---

## 快速开始

```powershell
start-all.cmd          # 清场 -> 起内核 -> 起 web -> verify-conn -> 开浏览器
start-all.cmd --no-browser
stop-all.cmd
```

`start-all.cmd` 是**唯一支持的启动路径**（源头 `tools/launch/start-all.ps1`）。
它先证明上一轮实例已全部杀干净，再起内核与 web，最后跑 `verify-conn`——
**PASS 才开浏览器**。端口在听、进程活着都不算连接成功。

发布与合并前运行核心验证闸门：

```powershell
python -X utf8 tools/kb_selftest.py                                                   # 1) 知识库三层功能完备性（需内核在线）
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 12  # 2) 27 个专属调试库 75 条父子拆分回归（独立沙盒）
python -X utf8 tools/kb_lifecycle_e2e.py                                              # 3) 知识库动态加卸载/双源优先级反转/热更新离线全链路 E2E
python -X utf8 tools/kb_github_live_verify.py                                         # 4) GitHub (AnYuanHost/Q_A_KRS) 名单拉取/Release包同步/新库发布热更新实网 E2E
python -X utf8 tools/kb_lifecycle_web_e2e.py                                          # 5) Web 前端 <-> Node <-> 内核生命周期 HTTP 联机 E2E
python -X utf8 tools/map_overview_verify.py                                           # 6) 四类映射检索器 1018 映射概述与手册三元意向性网络完备性校验
python -X utf8 tools/solution_overview_verify.py                                      # 7) 全平台 438 套解决方案概述与脚本手册三元意向性网络完备性校验
python -X utf8 tools/sandbox_debug_audit.py                                           # 8) 沙盒协议三方对账（C++ == 知识库 == 前端 15 条）
node "前端网页/app/tools/check-all.js"                                                # 9) 前端生态 11 项全量自检
```

---

## 目录结构

| 目录 | 内容 |
|---|---|
| `*_Base/`、`Math/`、`Solution/` 等 | C++ 源码与 VS 工程（41 个 vcxproj；12 个插件 DLL 共 191 个导出 `Map` 已全量同模块薄转发） |
| `KRS/` | **140 个知识库**（`KRS_Base` + `65558.txt` **18 个静态种子库** + `KRS/Data/KB_Registry/kb_catalog.json` **121 个动态扩展库**，动态库已统一折叠为单文件 `merged.txt`）：含 8 个生命周期核心库、`CategoryService_KRS`、`MapOverview_KRS`（`0x5F0000`）+ **30 个 `<Provider>_MapOverview_KRS` 专属映射概述库**（`0x800000..0x9D0000`）、**`SolutionOverview_KRS`（`0x7B0000`）解决方案概述知识库**、`SandboxDebug_KRS`、27 个 `<Domain>_Debug_KRS` 及 `GitHubSyncDemo_KRS` |
| `KRS/Data/KRS_Solution/` 与 `KRS/*_KRS/solutions/` | **438 套解决方案源码（868 个方案条目）**：含正式方案、生命周期与映射/解决方案概述方案、分支筛选方案（`0x28102`）、示例方案及调试子图替换方案 `*_DbgReplace` |
| `前端网页/` | 零依赖 Node 服务端与工业终端风 Web 控制台（24 个内置扩展插件、知识库依赖图/范畴/生命周期管理面板、全部解决方案视图、**全部问答流图节点右侧及全景方案框头部的「概述」按钮与方案/映射双模态概述浮层**、系统调试与脚本语言调试） |
| `tools/` | 启动/打包（`tools/launch/`、`package-service.ps1`）、映射与解决方案概述库构建校验（`map_overview_tool.py` / `map_overview_verify.py` / `solution_overview_tool.py` / `solution_overview_verify.py`）、沙盒回归（`dbg_case_run.py`）、依赖审计（`kb_depend_audit.py`）与自检脚本 |
| `Doc/`、`Txt/` | 设计与 API 手册（含覆盖内核四大检索器全部 **1,018** 个映射的 `Doc/MD/Lib_Introduce/` 手册与 140 库《意向性对象手册.md》）、内核静态初始化文本表 |
| `.devin/`、`.agents/` | 智能体开发资产（5 个核心领域 `skills/`、`rules/`、MCP 配置，以及 `qa-project-atlas` 全仓资料直读导航） |
| `AGENTS.md` | 项目级强制规约（八类对齐标准、流图渲染口径、分支合并制度与历史排障档案） |

---

## 想深入了解

新接手或要继续开发，**先读 [`README_DEV.md`](README_DEV.md)**，它包含：

1. 环境准备与目录命名约定（**目录名必须是 `Q_A` 且深度两层**，否则编译失败）
2. 编译（全量 / 单项目 / 产物放置 / 链接排查）
3. 启动与请求（`start-all`、服务 op 一览）
4. 知识库的组织方式（目录、方案、节点状态、`Login` vs `Common`）
5. 新增一个知识库的完整流程
6. 调试手段（日志、诊断开关、回归闸门）
7. 智能体开发资产
8. 版本打包与交付

规约性内容（合并规则、构建约定、历史踩坑）集中在 `AGENTS.md`；
领域经验沉淀在 `.devin/skills/`。

---

## 当前状态

- **内核种子解耦、8+8 生命周期生态与 GitHub 每库独立最新 Release 同步发布**：内核字典 `KRS/KRS_Base/65558.txt` 精简为 **18 个静态种子库**，其余 **121 个动态业务、概述、调试与演示知识库**解耦迁入 `KRS/Data/KB_Registry/kb_catalog.json`（连同 `KRS_Base` 全仓 **140** 个知识库，全部配备《意向性对象手册.md》、`ConnInfo` 与 `CategoryInfo`），并按 `Doc/项目资料/知识库包与远端同步发布标准.md`（v1.1）全量发布至 `https://github.com/AnYuanHost/Q_A_KRS`：源码直发 `src/<KBId>/`（其中定义存储元素、集合、映射的 DLL C++ 源码统一归档于 `src/<KBId>/h.cpp/` 直接由 Git 管理）与 `kb_catalog.remote.json`，编译打包产物按**每库独立最新版本**发布为 **121 个专属 GitHub Releases**（`kb-<KBId>-v<semver>-r<rev>`，版本推进自动淘汰旧 Release，双重 FIPS 180-4 SHA-256 完整性校验）。由 `KBEntry_KRS`、`KBLoadFlow_KRS`、`KBUnloadFlow_KRS`、`KBDepend_KRS`、`KBComm_KRS`、`KBSync_KRS`、`KBVersion_KRS`、`KBPublish_KRS`（`0x570000..0x5E0000`）及其 8 个专属调试库（`0x710000..0x780000`）承载自然语言特征指明、DAG 拓扑加载、逆依赖安全/级联卸载、GitHub Release 与服务器双源优先级反转拉取、线性版本戳在线热更新与源码+Release 自动发布，动态操作对 `KRS_Base` 保持零字节改写，详见 `Doc/项目资料/知识库动态加卸载与生态管理知识库群-设计方案.md`。
- **全内核映射概述与解决方案概述三元意向性网络及流图节点「概述」按钮**：
  - **映射概述体系**：针对登记至内核四大映射检索器（`KRSPollingDrivenZero_MapSearcher` 5 个、`KRSPDZ_PMapSet` 325 个、`KRSPDZ_UMapSet` 151 个、`ESM_Lib_Manage` 714 个，并集共 **1,018** 个在册 C++ `Map`）的所有映射，落地 `MapOverview_KRS`（`0x5F0000`）、`MapOverview_Debug_KRS`（`0x7A0000`）与 30 个专属 `<Provider>_MapOverview_KRS`（`0x800000..0x9D0000`），以 `mov:map:<Name> ↔ mov:ov:<Name> ↔ mov:doc:<Name>` 完整关联 **1,018/1,018** 篇 `Doc/MD` 手册（详见 `Doc/项目资料/映射概述知识库群-设计方案.md`）；
  - **解决方案概述体系**：构建 C++ 原语（`SolutionCatalogEnum`、`SolutionOverviewQuery`、`SolutionOverviewSync`、`SolutionOverviewAudit`）及 `SolutionOverview_KRS`（`0x7B0000`）与 `SolutionOverview_Debug_KRS`（`0x7C0000`），在意向性网络中以 `sov:sol:<Stem> ↔ sov:ov:<Stem> ↔ sov:doc:<Stem>` 三元互链对象收录全平台 **438/438** 套解决方案的角色分类（源头生产/子图替换/多分支筛选/调试替换/检验案例）、前后置参数元素契约（含 `.pi` 类型与 `Common`/`Login` 模式）、任务概述与后置图分层拆解链路；前端在「全部解决方案 · 视图演示」方案框头部、框内流图节点及全部通用问答流图节点右侧提供显式 **`[概述]`** 按钮，支持按节点身份智能打开「解决方案概述」或「映射概述」、点击芯片递归联查原子映射/子方案概述以及内联展开 `.lan`/`.pi`/手册阅读（详见 `Doc/项目资料/解决方案概述体系-设计方案.md`）。
- **原生子图替换调试、自定义分支筛选与 75 例父子拆分闭环**：自举构建支持 `0x28102`（`branch_filters.txt`）知识库专属分支筛选解决方案；通过 `SandboxDebug_KRS`（`0x550000`）与 **27** 个 `<Domain>_Debug_KRS` 协同，利用原生捕获-筛选-构建-`SolutionReplace` 将父方案后置图中的 `Untractable` 启发性子任务替换为 `*_DbgReplace` 确定性模拟方案，**75/75** 条父子拆分检验案例全部稳定收敛通过。
- **Web 控制台与双沙盒调试对齐**：
  - 知识库视图集成「**图谱 / 单元表 / 范畴 / 生命周期**」四大页签与「**依赖视图**」：依赖图直读 105 库 `ConnInfo`（`66170/66171/66223/66224`）；范畴页签直读 105 库 `CategoryInfo` 并对接 `category.check` 三值界限裁决（详见 `Doc/项目资料/范畴服务知识库-设计方案.md`）；生命周期页签对接 `/api/v1/kbases/lifecycle` 支持名录检索、指明拓扑加载、级联卸载、双源同步、版本检测热更新与发布登记；
  - 「全部解决方案 · 视图演示」完整呈现全仓正式方案、分支筛选方案与调试替换方案（`rel='placeholder'` 占位替换 + `rel='branch'` 分支候选，满足生产-消费不变式）；
  - **系统调试（`dbg` 沙盒）** 与 **脚本语言调试（`script` 沙盒）** 统一对齐沙盒调试八段式模型，支持单波次精确单步推进、`Common`/`Login` 变量生命周期分离、具名参数绑定、`*_DbgReplace` 子图替换开关与返回值注入、QFM 链式替换可视化、实时 `simTrace` 轨迹与一键 `sandbox.dbg.case` 闭环断言。

已知的内核使用注意（已在工具与适配层内规避，详见 `README_DEV.md` 6.3 与 `AGENTS.md`）：
`ws.sol.list` 高频累计调用或超大对象库扫描需分批/走磁盘 `merged.txt` 索引；所有直接读写 `KRS/Service_Exchange` 的离线维护工具须在 `stop-all.cmd` 后独占守护进程执行，避免与 Web 服务并发抢占交换目录。