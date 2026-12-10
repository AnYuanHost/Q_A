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

发布与合并前运行四项核心验证闸门：

```powershell
python -X utf8 tools/kb_selftest.py                                                  # 1) 知识库三层功能完备性（需内核在线）
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8  # 2) 16 个专属调试库 61 条父子拆分回归（独立沙盒）
python -X utf8 tools/sandbox_debug_audit.py                                          # 3) 沙盒协议三方对账（C++ == 知识库 == 前端 13 条）
node "前端网页/app/tools/check-all.js"                                                # 4) 前端生态 11 项全量自检
```

---

## 目录结构

| 目录 | 内容 |
|---|---|
| `*_Base/`、`Math/`、`Solution/` 等 | C++ 源码与 VS 工程（41 个 vcxproj；12 个插件 DLL 共 191 个导出 `Map` 已全量同模块薄转发） |
| `KRS/` | **87 个已挂载知识库**：本体业务/基础库 + `SandboxDebug_KRS`（沙盒调试库）+ 16 个 `<Domain>_Debug_KRS`（专属领域调试库），合计超索引对象 **12,813** 条 |
| `KRS/Data/KRS_Solution/` 与 `KRS/*_Debug_KRS/solutions/` | **316 套解决方案**（632 份 `.lan`/`.pi` 源码：含正式方案、示例方案及 105 套调试/子图替换方案 `*_DbgReplace`） |
| `前端网页/` | 零依赖 Node 服务端与工业终端风 Web 控制台（24 个内置扩展插件、知识库依赖图、全部解决方案视图、系统调试与脚本语言调试） |
| `tools/` | 启动/打包（`tools/launch/`、`package-service.ps1`）、沙盒回归（`dbg_case_run.py`）、依赖审计（`kb_depend_audit.py`）与自检脚本 |
| `Doc/`、`Txt/` | 设计与 API 手册（含 233 篇插件/内核映射详单与各库《意向性对象手册.md》）、内核静态初始化文本表 |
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

- **知识库与映射完备性**：全仓 **87** 个知识库已挂载并生成《意向性对象手册.md》，**316** 套 `.lan`/`.pi` 解决方案全量归档并由 `solutionOwnerTable` 唯一归属裁决；12 个插件 DLL 导出的 **191** 个 `Map` 全部完成 `SvcUmsFwdTable` 同模块转发并补齐 233 篇映射规格文档。
- **原生子图替换调试与 61 例父子拆分闭环**：通过 `SandboxDebug_KRS`（`0x550000`）与 16 个 `<Domain>_Debug_KRS`（`0x600000..0x6F0000`）协同，利用内核原生捕获-筛选-构建-`SolutionReplace` 将父方案后置图中的 `Untractable` 启发性子任务替换为 `*_DbgReplace` 确定性模拟方案，`DbgInspireLoop` 流水线与 **61/61** 条父子拆分检验案例全部稳定收敛通过。
- **Web 控制台与双沙盒调试对齐**：
  - 知识库依赖视图直接从各库 `ConnInfo`（`连接信息`，`66170/66171/66223/66224`）意向性对象解码渲染意向性依赖与脚本语言依赖（89 库）；
   - **范畴服务知识库（`CategoryService_KRS`，0x560000）**：全仓 89 库均持有 `CategoryInfo`（`范畴信息`）自身范畴认识对象（范畴域 / 概念疆界 / 服务能力 / 界限契约 / 核定标记），`category.inspect/check/register/audit` 提供三值界限裁决（受理 / 委派 / 越界）与漂移审计，详见 `Doc/项目资料/范畴服务知识库-设计方案.md`；
  - 「全部解决方案 · 视图演示」完整呈现 316 套正式方案与调试替换方案（`rel='placeholder'` 占位替换 + `rel='branch'` 分支候选，满足生产-消费不变式）；
  - **系统调试（`dbg` 沙盒）** 与 **脚本语言调试（`script` 沙盒）** 统一对齐沙盒调试八段式模型，支持具名参数（`args`）绑定、`*_DbgReplace` 子图替换开关与返回值注入、QFM 链式替换可视化、实时 `simTrace` 轨迹、一键 `sandbox.dbg.case` 闭环断言与分库批量回归。

已知的内核使用注意（已在工具与适配层内规避，详见 `README_DEV.md` 6.3 与 `AGENTS.md`）：
`ws.sol.list` 高频累计调用或超大对象库扫描需分批/走磁盘 `merged.txt` 索引；所有直接读写 `KRS/Service_Exchange` 的离线维护工具须在 `stop-all.cmd` 后独占守护进程执行，避免与 Web 服务并发抢占交换目录。