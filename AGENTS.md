# AGENTS.md













## 必须遵守的规则

- **问答流图渲染的强制口径（强制，未获明确覆盖前不得违反）**：前端"问答流图 /
  全部解决方案视图"只允许表现**经匹配启发性节点达成的替换关系**，并且必须
  表现成**上层指向下层**的上下关系：
  1. **关系口径（2026-11-22 修订：用户明确放开分支候选）**：允许两类关系——
     `rel='placeholder'`（父方案图2 里 label==子方案名 的启发占位节点，构建期由
     匹配替换）与 `rel='branch'`（分支候选：候选方案图1 的**启发性节点与父方案
     待消费的占位节点同构**，运行时按符号择一构建，例
     `CalcCompute --(+ - * / %)--> RealCalcToInt*`）。分支边必须有区别于替换边的
     配色（琥珀色）与符号标注，并在统计里单列条数。
     `rel='post'`（任务投递）、`rel='task'`（任务键投递）**仍一律不渲染**，
     也不得在该视图里恢复；指向不存在方案的断头边同样不画。
     **渲染路径也必须删净**（2026-11-22）：`paintSeg` 里不再有 post/task 的
     配色分支、不再画断头短杆，`scene` 也不再构建 `stubSegs`——视图只用
     "占位替换 + 分支候选"两种线表达全部问答流图结构。
  2. **方向唯一**：所有替换关系必须是 `layer(父) < layer(子)`（画面上父在上、
     子在下）。同层或反层的关系不得进入布局；分层用"分量折叠 + 层号松弛"，
     由布局保证单调向下。
  3. **口径一致**：统计/提示文案必须与画出来的内容同口径（隐藏了多少条
     投递/分支要写明），避免"显示 N 条关系却只画了十几条"的误导。
  4. 实现位置：`前端网页/app/web/js/solution-overview.js`（过滤 + 分层）、
     `js/app.js`（统计文案）、`js/flow-draw.js`（单方案流图，同样不得表现
     投递/分支）。新增任何流图渲染入口都要遵守本节，并在文件头注明。
  5. **生产-消费不变式（方案的本质）**：任何解决方案都是「**移除图1 前置
     问答流图节点（消费）+ 增加图2 后置问答流图节点（生产）**」，两头必须
     各有归属，不允许只消费不生产、也不允许凭空消费：
     - **顶层（画面上没有任何替换关系指向它）必须同时"前置流图为空"**
       （`.lan` 第一个 `{}` 为空）。这类是**源头方案**，职责就是抛出
       "最开始那个启发性问题"，其图2 单节点 = 目标方案图1 的逐字复制。
       实测口径：166 方案 / 42 条替换关系 + 5 条分支候选 / 顶层 7 个全部为源头。
     - **顶层若图1 非空 = 断链**（它消费的问题没有任何方案生产），必须补
       源头方案 `KRS/Data/KRS_Solution/<Stem>Source.{lan,pi}`：
       图1 空、图2 单节点 `(<目标方案名> <参数名…> <输出名> Pending)`。
       前端会把这类框标「◉ 源头」，把无入边但图1 非空的标「◇ 候选入口」。
     - **例外一（海报方案 / poster）**：图1 空、但图2 只声明内建算子
       （如 `RealCalc.lan` 的 `BootstrapInspireTask`）——它是"按名解析某个
       父问题键"的入口，**允许被指向**，不算源头、也不能按"源头被指向"判错。
     - **分界横线的绘制口径**：前置段存在 → 线画在两段之间、标「前置 ↑ / 后置 ↓」；
       前置段为**空**（源头/海报方案）→ **照样画线**（绿色虚线）并标
       「前置问答流图为空」，让"没有前置可移除"成为画面上的显式事实，
       不要靠读者猜。`dir='tb'` 的链式调试图不画（没有前置/后置语义）。
     - **高亮口径**：焦点是**顶层**（无入边）→ 沿关系向下取整棵子树（叶子
       必然在内）；焦点是**中间层** → **只一圈直连**（焦点 + 直接父 + 直接子 +
       直连边），不得向下 BFS 扩散，否则会点亮兄弟分支/下游无关方案
       （实证：SubAgentDispatchTask 旧口径多亮 SubAgentEnroll/Kick）。
     - **例外二（候选族）**：图1 消费父问题、父关系由**分支候选**边表达
       （如 `RealCalcToInt*` 消费 `RealCalc`）。2026-11-22 起 branch 边已放开
       渲染，所以候选族被父方案正常指向、不再是无入边的「候选入口」；
       它们与父问题的海报方案（`RealCalc`）同层并列。
       实测：放开后顶层 = 7 个且全部为源头，候选接入边 5 条（`+ - * / %`）。
     - **运行期入口**：系统调试可直接调用源头方案抛问题——
       `sandbox.task.register {name:"<父问题键>", stem:"<Stem>Source"}`
       → `sandbox.task.post {name:"<父问题键>"}`；内核侧
       `MaterializeSandboxSLM(0, Stem, …)` 直接从 `KRS\Data\KRS_Solution`
       编译该方案，`BootstrapPostInspireQuestion` 深拷贝它、把后图唯一节点的
       MI 改成任务键并置 `Pending|Inspire`，再 `Replace` 拼入图
       （日志指纹 `[MAT] name=<Stem> loaded=1` → `[PQ] built=1 … wb-done`）。













- **非自举家族不得依赖自举投递（强制）**：除自举构建（`BootstrapInspire*`）
  与其辅助组件（`*Post` 海报方案、`BootstrapCatch/Construct/Build/Rearm` 链）
  之外，**其他知识库的解决方案不得用 `BootstrapPostInspireQuestion` /
  `BootstrapPostIf` / `CalcPostKeyed*` 直接投递任务**，应优先用**启发占位节点**
  （图2 里 label==目标方案名、签名逐字复制目标图1 的节点）完成推进。
  理由：投递依赖自举的键表与 C++ 按键部署，跨库耦合、图上不可见；
  占位替换是"父抛出 → 子消费"的通用机制。
  例外：**带条件的投递**（`CalcPostKeyedIf`/`BootstrapPostIf` 由 Bool 决定抛不抛）
  无法用占位表达——保留条件节点，用 `.pi` 的 `InspireNext*KeyS` 声明其推进关系。
  落地实例（2026-11-22）：`CalculatorStart`、10 个 `Ui*` 回环方案共 13 处无条件
  投递改为占位；`CalcIntDiv/Mod`、`UiFrameA/B`、`UiLoopGate*`、`UiLoopTest` 等
  6 处条件投递保留并声明。

- **循环方案：启发占位必须与收尾步骤并行（强制）**：非自举家族的循环方案
  （`UiLoopSelf`、`UiLoopGate`、`UiLoopQ`、`UiFrameA/B`、`UiFrameSelf*`、
  `UiFrameLoop*`、`UiGateTick*`、`UiLoopOnce/Test` 等）图2 里"抛下一轮"的
  启发占位节点**不得排在收尾链之后**。串行写法会让占位的图内前驱包含
  `ImGuiDestroy/CopyElement/BootstrapSemRelease`，而对方又在等它 → 每轮新建的
  占位长期 `Untractable`（待前驱）堆积、阻断循环推进。
  正确形态：把「占位」与「本轮剩余步骤」放进同一个 `[ ]` 并行构造：
  ```
  ... ImGuiRender
  [ <占位：下一轮方案名> ][ ImGuiDestroy → CopyElement → BootstrapSemRelease ]
  ```
  占位只等真正必须先完成的前置（如 Render），收尾在另一分支并行收场。
  自指型（占位 label == 自身）同样适用。落地：16 个循环方案（2026-11-22）。

- **方案归属（强制口径）**：方案的"归属知识库"只由一张表裁决——
  `solutionOwnerTable()`，规则 `archive（库字典实际加载的档案对象）>
  descriptor（描述单元声明）→ 库角色优先级（OWNER_LIB_RANK）→ 库目录字典序`。
  禁止再引入"先到先得"的归属实现（扫描顺序一变归属就飘）；新增库要登记
  角色优先级。审阅入口 `GET /api/v1/solutions/owners`（每个 stem 的全部命中、
  裁决、跨库冲突、无归属、孤儿归属）。新增方案必须归档（`ws.sol.archive`
  显式带 `context`/`entry`/`kbFolder`/`kbOffset`），否则前端只能显示"未登记"。
  详见 `plugin-development`「方案归属：为什么归属会飘」。

- **长任务一次做完（强制）**：遇到明确的任务，**默认用一次长任务把它做完**，
  不要把同一个任务拆成多轮"先做前置、下轮继续"。具体要求：
  1. **先判总量再动手**：动手前把任务拆成"必须一起改完才算完成"的子项
     （引擎能力 → 数据/脚本改动 → 编译 → 沙盒回归 → 双环境验证 → 提交 →
     Skill 沉淀），一次会话内连续推进到验证通过为止。
  2. **禁止"半成品交接"当成果**：只在两种情况下才停手——① 验证确实失败且
     已把状态回退到可工作态（`git checkout` 后回归通过），并给出下一条要打的
     日志/断点；② 需要用户决策（方案取舍、是否接受行为变化）。
     「能力已备、尚未启用」「下一步从这里接」不作为交付形态。
  3. **不留不可验证的中间态**：任何一次改动结束，仓库必须处于"要么已证明
     可用、要么已完整回退"的状态；不允许把断在工作链中途的改动留在工作区。
  4. **验证口径一次定死**：为任务先写下可执行的判据（例如
     `Bootstrap_Base.exe filter` 全 PASS + 沙盒 `3+4=7/12/3=4/7%4=3/12-5=7`），
     收尾时逐条跑，不靠"看起来没问题"。
  5. **优先打通最小闭环**：宁可把一条投递的"捕获→筛选→构建"端到端跑通，
     也不要横向铺开一堆只改了一半的投递。

- **自己提出的"下轮动作"必须在本轮做完（强制）**：任何一次汇报里，凡是出现
  「下一步/下轮从这里接/需要先确认…/建议先加日志」这类**可执行**的动作，都必须
  **在本轮内直接执行**，不允许写出来就结束回合。具体要求：
  1. **先执行，再汇报**：想到一条可执行的下一步，立即去做（改代码/加日志/编译/跑验证），
     用执行结果取代"计划"。汇报里只允许出现已经跑过的动作与其结果。
  2. **禁止把"给出断点"当成完成**：定位不出根因时不许停在"下轮打这三行日志"，
     本轮就要把日志打上、跑一次、读结果、继续改，直到通过或证明必须改设计。
  3. **只允许一种交回**：确实需要用户决策（方案取舍、接受行为变化、授权高风险操作）
     时才停；停之前必须已经把**能自己做的部分全部做完**，并把他要决策的点压缩成
     一个是非题。
  4. **禁止"规则类改动"单独占一轮**：写规则/文档的同一轮里，必须同时推进被打断的
     主线任务，至少完成一次"改 → 编译 → 验证"闭环。
  5. **写不出可执行动作 = 没想清楚**：如果下一步只能写成"再研究一下"，说明还没定位，
     应继续用二分/指纹/最小复现定位，而不是结束。

- **每次改动必须提交 Git（强制）**：任何一个可独立说明的改动完成后（编译通过、
  行为已确认或明确只是阶段性保存），**立即 `git commit`**，不要攒到最后一次性提交。
  目的：保护代码、缩小操作事故的影响面。具体要求：
  1. **小步提交**：一次提交只做一件事（一个修复/一个功能/一次数据整理），
     提交信息写清「为什么改」，而不是只写「改了什么」。
  2. **提交前必查**：`git status` / `git diff` 确认改动范围符合预期；
     KRS 数据改动需额外确认没有 `LOST`（逐 `merged.txt` 比对
     `git cat-file -s HEAD:<path>`），避免把截断后的存储提交上去。
  3. **危险操作前先落到 Git**：准备做大范围编辑（尤其涉及上千行文件的
     重构、`git checkout`/`reset` 回退、批量删文件、动 KRS 存储）之前，
     **先提交一次**作为还原点——本轮曾因误删 `ServiceDaemon.cpp` 2642 行后
     回退到 HEAD，连带丢失上一轮未提交的改动（`archive_unreachable` 等），
     只能靠临时脚本重放恢复。
  4. **不要提交**：临时诊断脚本/日志、`_krs_bak/`、`dist/` 产物、构建中间物，
     以及任何含密钥的内容（见 `.gitignore`）；确需保留的备份放到仓库外或忽略目录。
  5. 任务结束时工作区应当是干净或仅有明确故意的未提交项，并在汇报中说明。

- **仓库已公开：默认不写 `master`，改动一律先落分支（强制）**：仓库已经对外
  公开，`master` 是对外呈现的主线，任何未经验证的改动直接进 `master` 都会
  被外部立刻看到。因此：
  1. **开工先切分支**：`git checkout -b <主题-日期>`（如 `fix-kb-gate-1203`），
     **不要**在 `master` 上直接改。分支名要能说明"在做什么"，不要用 `tmp/test`。
  2. **分支上跑完全部验证再合并**：编译通过 + 相关回归/闸门通过
     （见「每次任务结束必须沉淀经验到 Skill」与
     `tools/kb_selftest.py`）。**未验证的分支不得合并。**
  3. **合并前对账**：`git log --oneline master..HEAD` 确认只含本次要合的内容；
     `git diff --stat master...HEAD` 确认文件范围符合预期。
     合并用 `git merge --no-ff <分支>`（保留分支形状，便于回溯"这批改动是哪来的"）。
  4. **合并后立刻验证并留痕**：`master` 上重跑一次验证再推送；出现回退
     （实测：`README.md`/`README_DEV.md` 曾因合并被覆盖回旧版）要当场修复并
     单独提交一个恢复 commit，不要混在别的改动里。
  5. **`master` 只接受合并与文档/数据订正**：修一个错别字、补一条规则这类
     极小改动可以直接提交 `master`，但**任何涉及源码行为的改动都必须走分支**。
  6. 推送前 `git status` 确认没有把临时脚本、日志、`dist/` 产物带上去
     （见上一条第 4 点）。

- **任务投递不得直连自举构建（铁律）**：任何方案在需要抛出子任务时，
  **不允许**把需求直接投给构建器（`BootstrapBuildKeyedSolution`）让它照着键
  建一条链。必须走完整三段式：

  1. **多方案捕获**——把「这次要解决什么」写进候选字典（BEPD 条目：
     `SuperIndex / AllowLoad / SolutionInformation / KeyInformation`），
     让**所有**匹配的候选方案一起被捕获，候选登录即 `AllowLoad=false`（休眠）；
  2. **筛选确定最终匹配方案**——由**筛选服务**按判据放行唯一方案。
     分支控制属于这一段的判据来源：一个（或一组固定）节点有多个候选，
     **候选的父任务必须与抛出的父问题同构**（签名/槽位一致）才可放行；
     输入符号、异常分支等条件都只能参与这一段，不能提前在投递端定死；
  3. **构建**——只对筛选后仍 `AllowLoad=true` 的那一条执行构建/替换。

  为什么是铁律：直连构建等于**把匹配结果写死在投递方**，于是
  「谁抛出谁」散落在各方案的脚本里、无法审计，等价候选之间没有比较，
  一旦投递键写错/重复就没有任何一道关卡能拦住。
  纪律要点：
  - 投递端只提供**问题**（父任务签名 + 语境槽），不提供答案（目标方案名）；
  - 判据只能写在筛选段（`.pi` 声明 + 筛选服务的匹配规则），不能写在投递端；
  - 筛选必须**可回放**：给定同一个父问题与同一批候选，放行结果必须一致；
  - 现有 `/api/v1/solutions/graphs` 的 `rel='post'`（脚本里写死目标方案名）
    属于**待迁移**形态；`rel='branch'`（符号 → 候选表）是过渡形态，
    最终都应收敛到「候选表 + 筛选」。

- **双环境验证（强制）**：任何一个改动（前端 JS/插件/内核/脚本/工具）必须在
  **开发环境（仓库 `前端网页/app` + 根 `x64/Release`）和打包结果（`dist/
  Q_A_Service_<Ver>`）两处都实测通过**才算完成——只测一侧即交付属违规。
  打包侧验证前先同步文件/重打包，确保测的是新代码而非旧副本。

- **启动必须走 `start-all` 且 `verify-conn` 必须 PASS（强制）**：不许再手搓
  `Service_Base.exe --daemon` + `node server\server.js` 拼一个"能开页面"的
  环境。唯一入口是仓库根 `start-all.cmd`（= `tools\launch\start-all.ps1`，
  打包时整目录复制为包内 `scripts\`）。它的硬性语义：
  1. 先 `stop-all` 把 web 服务与内核 daemon **全部**杀掉，**并且证明杀干净**
     （退出码 0=真的没了，1=还有存活并列出 pid/端口）——杀不干净就中止启动，
     不允许"带着旧实例往下走"；
  2. 起内核 → 起 web → **跑 `verify-conn`**，PASS 才开浏览器；
     FAIL 直接中止并给出定位提示，绝不打开一个必然显示 OFFLINE 的页面。
  `verify-conn` 是"连接成功"的唯一判据（详见下文「启动与连通性」节），
  **端口在听、进程活着都不算连接成功**。任何改动后端/启动脚本的工作，
  收尾必须两棵树各 `verify-conn` PASS。

- **启动脚本只有一个来源（强制）**：`tools\launch\` 是唯一源头，
  `tools\package-service.ps1` 整目录按字节复制到 `scripts\`，并在打包校验里
  做逐文件 MD5 比对。**禁止再把启动脚本写成 here-string 内嵌进打包脚本**
  （历史事故：`Out-File -Encoding ascii` 把中文注释全变成 `?`，开发树里也无法
  试跑）。启动脚本一律 **ASCII-only**，不要往里写中文。






- **每次任务结束必须沉淀经验到 Skill（强制）**：任务完成后（无论成功、部分完成或有残留），必须把本次解决问题的经验与方法写入相关 Skill：
  1. 先找匹配的 Skill（`.devin/skills/<name>/SKILL.md`）按领域归档：`kernel-runtime-logic`（内核/引擎运行逻辑）、`kernel-service-protocol`（服务/交换协议）、`plugin-development`（插件/知识库/前端）、`solution-script-writing`（.lan/.pi 解法编写）。
  2. 没有合适 Skill 时，一律写入 **`problem-solving`**（`.devin/skills/problem-solving/SKILL.md`，即「问题解决」Skill）——按「症状 → 定位手法 → 根因 → 修复 → 验证」模板累积案例。
  3. 写入内容要求：可复用的**诊断手法**（日志在哪、探针怎么开、如何隔离变量、如何二分）、**根因结论**（因果链而非「试出来的」）、**验证配方**（可复制命令）、**残留与风险**。
  4. 同一坑重复踩到要**更新已有条目**而不是新增重复条目；条目注明日期/期号便于追溯。







## 构建













MSBuild 路径（Visual Studio 18 Community）：













```






"/c/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/MSBuild.exe"






```













- 内核/自举：`Bootstrap_Base/Bootstrap_Base.vcxproj -p:Configuration=Release -p:Platform=x64`






- 服务：`Service_Base/Service_Base.vcxproj -p:Configuration=Release -p:Platform=x64`






- 构建产物在 `<项目>/x64/Release/`；**运行时目录是仓库根 `x64/Release/`**，需手工复制 exe。






- 链接失败多半是运行中的 `Service_Base.exe` 占用，先 `Stop-Process`。

## 启动与连通性（start-all / verify-conn）


- **入口**：仓库根 `start-all.cmd` / `stop-all.cmd` / `verify-conn.cmd`
  → `tools\launch\*.ps1`（唯一源头；打包成 `dist/Q_A_Service_<Ver>/scripts/`）。
  布局自动探测：脚本从自身目录向上找同时含 `KRS\` 与 `x64\Release\Service_Base.exe`
  的目录当根，web 目录优先 `webapp\app`，回退开发树的 `前端网页\app`——同一套脚本
  在两棵树都能直接跑。

- **`verify-conn` 的判据（三项全过才算连接成功）**：
  1. `data/server-port.txt` 里的端口真有监听；
  2. `GET /api/v1/health` → 200 且 `ok:true`（且载荷是 JSON，不是别的程序回的 404）；
  3. `GET /api/v1/status` → `mode:"service"`、`system` 含 `Q_A`、`kernelAlive:true`、
     `kernelReply:pong`，且 `Service_Base.exe` 进程在。
  第 3 项是一次真正的 `service.ping`：
  `HTTP → node server → KRS\Service_Exchange → Service_Base → 回程`。
  **端口在听、进程活着都不等于连上了**：内核初始化要 10-40s，这期间
  `/health` 一直是 200、`/status` 的 `kernelAlive` 还是 false。

- **踩过的坑（都已落在脚本里）**：
  - `Invoke-WebRequest` / `curl` 会走 `HTTP(S)_PROXY` 或系统代理；本机
    `localhost:7450` 的代理对 `/api/v1/*` 回 `404 (backend NotFound)`，
    看起来像"后端坏了"。脚本统一用 `HttpWebRequest` + `Proxy=$null`。
  - `/api/v1/*` 的载荷外包一层 `{ok, data}`，判据要读 `data.mode` /
    `data.kernelAlive`，读顶层永远读到空。
  - web 服务的 sandbox 保活每 ~10s 会**重启 Service_Base**，所以"杀一次"永远不
    够：`stop-all` 按「先 web 后内核 + 杀掉后连续 2s 无新增」的死线收敛，杀不干净
    返回 1 并打印存活 pid（`Win32_Process` 的 name/ppid/owner），不是刷一堆警告。
  - `Stop-Process` 对 detach/跨会话进程会**静默失败**，必须 `taskkill /F /T` →
    `Invoke-CimMethod Terminate` 三级兜底并复查存活。
  - 扫端口用 `netstat -ano` 解析 3789..3809；`Get-NetTCPConnection` 每次快照整张
    表，忙机器上要几秒。
  - start-all 起的 kernel / web 窗口**不带 `-NoExit`**：进程一退窗口自动消失。
    代价是错误信息会跟着窗口没，所以两边都把「命令行 + 退出码」追加到
    `webapp\app\data\kernel-run.log` / `server-run.log`——排障先看这两个文件，
    不要去等一个已经不存在的控制台。














## 服务运行与验证













```






cd x64/Release && ./Service_Base.exe --daemon






```













- 无参数运行是自检并退出；必须带 `--daemon`。






- `--daemon` 会把 stderr 重定向到 `x64/Release/daemon_err.log`（`ServiceTestMain.cpp` 里的 `_dup2`），stdout 走控制台。






- 客户端：`python tools/svc.py <op> '<json params>'`，走 `KRS/Service_Exchange` 文件交换。













常用 op：













| op | 参数 | 说明 |






| --- | --- | --- |






| `service.ping` | `{}` | 存活探针 |






| `math.ctx` | `{"entry":66055}` | 确保 Math 语境 |






| `math.attach` | `{}` | 直挂 Math 档案，返回真实挂接数（应为 18） |






| `kbase.list` | `{}` | 已登记知识库列表 |






| `ws.sol.list` | `{"context":36,"kbFolder":"..\\\\..\\\\KRS\\\\Math_KRS","kbOffset":2752512}` | 列档案 |






| `ws.sol.archive` | `{"context":36,"lan":..,"pi":..,"name":..,"kbFolder":..,"kbOffset":..}` | 编译+归档（archiveSI 省略则自动选空位） |






| `ws.route.register` | `{"op":..,"archiveSI":..,"flags":1}` | 写 `KRS/Service_KRS/524335.txt` 路由表（同 op 覆盖） |






| `sandbox.inspire.start` | `{}` | 沙盒内启动 `DbgInspireLoop` 启发循环（0xFF00 语境机件 + `DbgRoutes`） |






| `sandbox.task.register` | `{"name":..,"stem":..}` 或 `{"name":..,"archive":..}` | 注册任务键→解法 SLM 到 `DbgRoutes` |






| `sandbox.task.post` | `{"name":..,"count":1}` | 向启发循环投递 Pending 父任务 |






| `sandbox.step` | `{}` | 步进一轮四相位，返回 `vars/flow/qflow/allotted` 快照 |













## 关键约定（踩过的坑）













- 服务派发默认走宿主（`gEngineDriven=false`）。`Q_A_SVC_ENGINE=1` 才启用 ServiceLoop 脚本引擎；该脚本循环目前不领取请求，属未修复项。






- `Element` 的 `|=` 是浅绑定。从 EES/字典读取得到的对象是**视图**，只能 `ZeroElementFunction`，不能 `ReleaseElementFunction`，否则摘掉全局材料、二次调用即 0xC0000005。






- 归档时 `ArchiveSI`（根对象）与 `CursorSI`（15 个数据对象起点）不能同址，否则根覆盖前图数据、档案读不出来。






- `ws.sol.compile/archive` 接收的是**脚本内容流**，不是路径；宿主侧必须先读文件再传。






- `SolutionArchiveReadFromFolder(Folder, ISIOffset, ArchiveSI, SLM)` 的 `ISIOffset` 传段基（如 `0x2A0000`），函数内部自己加 `SA_*` 槽。






- Math 段：`0x2A0000`，字典对象 `OffU+0x8100`，键 `LibOffset+16+KI`（KI 0..17 对应 18 个运算），档案候选槽 `+40..+1023`。






- 文件编码：源码带 UTF-8 BOM + CRLF；丢失 BOM 会让 MSVC 按 GBK 误读中文注释并导致解析漂移。













## 沙盒系统调试（sandbox.task.* / DbgInspireLoop）













- `sandbox.task.post {name,count,dup}`：同键 Pending 默认去重（返回既有地址）；`dup=1` 或 `count>1` 跳过 `BootstrapPostInspireQuestion` 同名去重，可挂多个同键 Pending，各被 DbgRoutes 捕获替换。






- `DbgInspireLoop` = 3 节点捕获链 `DbgCatchKeyedPending→ServiceRouteDomain→BootstrapBuildKeyedSolution`，无引擎内续轮——多实例续代会踩并发替换竞态（node thread AV）。






- 循环保活走 drain 重部署：`sandbox.step` 泵循环中检测到引擎排空且仍有匹配路由的 Pending（`DbgPendingRouteHit`）→ 用 DbgRoutes[0] 的 SLM `SvcRearmDeployGuarded` 再部署一个捕获实例（上限 8 次）；`task.post` 在 `gSandboxStepFinished` 时也做同样重臂。






- `DbgCatchKeyedPendingFunction` 扫描主体拆为 `DbgCatchScanCore` + SEH 包装 `DbgCatchScanGuarded`，扫描中踩到被并发替换释放的节点时返回空/部分 BCR 而非崩掉节点线程。






- 已知残留：`BootstrapBuildKeyedSolutionFunction+0x28f` 等节点线程 AV 偶发杀死后续代构建（TwoIntAdd/PostInspireQuestion 同类 AV 为既有引擎层问题）——drain 重部署会重试捕获，但后续代替换可能失败，属引擎层遗留。




















## 状态词新标准与挂起链语义（期五）













- **新标准**：`.lan` 图1（前置问答流图）节点按「无前置→`Pending`、有前置→`Untractable`」；






  图2（后置问答流图）的启发性节点同规则；图2 工作节点维持 `Tractable`/`TraUntractable`。






  与旧约定（.lan 禁写 Pending）相反——新标准下 Pending 是合法入口态，由引擎挂起相位






  expand 成可执行节点。






- **挂起链两类节点**：`QN_Pending|QN_Inspire(0x100)` = 投递占位符（






  `BootstrapPostInspireQuestion`/`task.post`/`CalcPostKeyedTask` 统一补丁产出），






  由捕获链消费（SolutionReplace 经 RemoveNode 物理移除）；普通 `QN_Pending`（无 0x100）






  = 部署产物入口节点，由挂起相位展开、**不得被捕获**。






- **捕获/去重/重臂一律按 0x100 过滤**（已落码）：`DbgCatchScanCore`、`DbgPendingDictHit`、






  `BootstrapCatchInspire` 主扫描、`BuildKeyedSolution` heal-scan、






  `BootstrapPostInspireQuestion` 同键去重、`BootstrapInspireRearm`。否则部署即落挂起链






  的解法节点会被重新捕获，形成捕获-替换-再挂起无限循环（DEPL 风暴实证）。






- **图1节点从不实例化**：`SolutionFactoryConstructSecoundNodeOrder` 只把 `SL_SecoundMap`






  写进 QFMap 作 `Solution_AddNode`；图1 仅用于匹配/A-P 边界（`SL_FirstMapA/PNode` 索引






  `RemoveNode`）。因此图1 状态词运行期中性，仅标准一致性与档案内容相关。






- **rearm 代际门控**：`DbgCatchGenLive`（捕获头 `DbgCatchKeyedPending` 处于






  Tractable/Wait/Pending 即活代）抑制 drain-rearm 重部署——无门控时数十实例争抢






  `Engine/DbgRoutes` 共享语境项，全军覆没于 Wait（DEPL 78→4 实证）。下游






  Route/Build 残留节点不计入存活。






- **rearm 谓词必须路由+字典双查**：`DbgPendingDictHit` 只看 BSDM 字典键，






  `task.register` 注册的路由键（CalcCompute 等）不在字典中——新增






  `DbgPendingRouteHit`，两处 rearm 与 business-live/finished 判定均已按






  `dict OR route` 处理，否则路由键挂起被误判"无工作"提前闩停。






- **已解决（期六）**：该停滞根因是共享语境项砖化，详见下节。




















## 引擎层修复（期六：语境项砖化与多轮运行）













- **根因链**：`CalcPostKeyedTask` 投递后捕获链每轮空转——`DbgCatchKeyedPending`/






  `ServiceRouteDomain` 构造期 Get `BCR` 项恒得空 → 抛异常回退 Tractable →






  无限重试（`[PDD] empty-get` 指纹实证）。






- **null 写回砖化**：项的 occupy 标志是单项布尔，值槽在签出期间不腾空——






   destruct 把 null Range 写回项后，值空+标志空在 Get 侧与"被签出"不可






  区分 → 永久抛异常。两处 null 源：①`DbgCatchKeyedPending` 扫描 AV 时






  `CatchOrder` 未初始化（且 `UIntNewElementOrderFunction(0)` 物理上就是






  null 元素）——已改为 `NewOrderedPair` 空序兜底；②并发代下构造失败的






  PD 把他人持有的占用标志误清并写 null——`PDOccupyHeld` 只答"项被占"






  无法证明"本 PD 占"。






- **叶级持有登记 `PDHeldLeaves`**（PollingDriven_Base.cpp）：构造 Occupy






  成功按叶对 KeySpace 登记 {节点addr,MI}；析构 `PDHeldTakeRec` 判定






  仅对本 PD 真正持有的叶 relieve/put，非持有者一律跳过。






- **null 写回禁写**：析构 `Range` 为空时只 relieve、不 Put——occupy






  不腾值槽，跳过即保留签出前旧值；项永远不再出现空值（`NC` 键同类






  砖化同愈）。






- **重试计数键修复**：`PDRetryMap`/`PDZRetryForget` 由裸地址改为






  `(map,addr)` 复合键——机件图每轮回收同地址曾擦除业务图计数，






  使永久失败的节点无限重试而非驻 Wait。






- **回归**：沙盒 daemon 5 连发 Calculator 全过——3+4=7、7+8=15、






  12+30=42、9+1=10、5+5=10，每轮单输入表单+单结果表单。






- **保留指纹**（低频/失败路径）：`[PDD] empty-get`（空 Get 归因






  node/mi/occ/键字节）、`[RET] put-back`（写回值 null 判定+真实






  节点归因）、`[PDL] unbound-leaf`、`[RET] skip-notowned/null-put`。






- **注意**：`svc_engine_crash.log` 为追加写、跨运行累积；多轮运行






  时 `pend=3 CalculatorStart` 反复扫描+`heal-skip`+`[RMV] a=3 ok=1`






  属正常代际循环（同地址槽复用）。













## 递归锁孤儿与沙盒看门狗（期七）

- **锁孤儿**：MSVC `recursive_mutex` 内嵌 `_Mtx_internal_imp_t`（`_Thread_id`@+0x48、`_Count`@+0x4C、SRW@+0x10）。线程死于持锁/加锁半程且未经排水 → SRW 永占、等待者 WaitOnAddress 永久阻塞（WCT 只见 Blocked）。读法：dump/ReadProcessMemory 直接看字段；符号须用 `Service_Base/x64/Release/Service_Base.map`（根 x64/Release 下会陈旧）。
- **救援**：`RecursiveMutexRescueOrphan`/`RecursiveMutexRescuePoisoned`（QuestionNode_Base.h）——SRW!=0 前置、`id==-1&&Cnt!=0` 或 `owner 已死`（toolhelp 快照限本进程）、CAS 认领、`_Count=1` 后正常 unlock。看护线程（ServiceDaemonMain 内 spawn，500ms）巡视 QFM/KRSWrite/SolutionManagerMutex + `BootstrapWatchdogRescue()`（BsSem/BsDbgScope/HealBuilt/PosterSLM/PostSLMPrepare 五锁，命中发 `[WDR]` 指纹）+ `SvcSandboxVarBindRescue()`（gSandboxVarBindMtx）+ `gSandboxAllotTid` 死活复位 `gSandboxAllotBusy`。节点线程可达的静态互斥量必须入救援名单——否则持锁线程死于 AV 即 SRW 永占、teardown/捕获链/分发器全冻（实证：`sandbox.load` 请求滞留 requests/ 未被认领）。
- **plain→recursive 转换**：`std::mutex` 无法被救援（布局不同）——节点线程可达的 `HealBuiltMutex`/`PosterSLMMutex`/`PostSLMPrepareMutex`/`gSandboxVarBindMtx` 均已转 `std::recursive_mutex`（lock_guard 同步换类型）；函数内 static 提升到文件级才可被看门狗触达。
- **让位**：`SvcSandboxWaitYield` 按 `QuestionFlowMapHoldDepth` 全层释放/重锁（非派单线程持锁也放）；深度 >256 判异常退化纯 Sleep（负 `_Count` 转 unsigned 会成 42 亿次自旋）。
- **冻结签名**：`requests/<seq>.req` 存在（未认领）+ `served op=` 停更 = 分发器卡在上个 op 处理器内部；req 已删无响应 = 处理器内挂但已认领。
- **堆破坏型死亡（期八-续16/17）**：`assist.kb.load` 的 r7b 字典对象落盘时，`SelectIntentionalityObjectFunction` 以**腐化槽序**做二分算出 `-1` 索引 → 读 `0xFFFFFFFFFFFFFFFF` AV（被 SEH 壳吞）→ 残留状态撞坏块 → 进程以 `0xC0000374` 被 `NtTerminateProcess` 直杀：**无 `[FATAL]`、无 WER dump、`svc_engine_crash.log` 无 `[HEAP]`**。判读三步：① 父进程 `GetExitCodeProcess` 拿退出码（`0xC0000374`=堆破坏）；② `HeapValidate`/`_heapchk` 对此类「只坏载荷不坏块头」的破坏**全绿**，不可据此排除；③ 用魔数头分配器（`ServiceTestMain.cpp` 覆写全局 `new/new[]/delete/delete[]`，16 字节头 `{Magic,Size}`）抓 `[MF] bad-free` + 栈指纹，且首次释放清魔数使二次释放被拦截、进程存活。注意「已释放指针环形表」判双重释放会因地址复用产生海量假阳性（`[DF]` 6 万条实证），不可用。WER `HKCU\...\LocalDumps\<exe>` 对 `0xC0000374` 无效（默认 `DumpCount=10` 满了还会静默停写）。
- **形态防线（续17 修复）**：`CoreKRSEnsureSlot` 在 `Select` 前、`CoreKRSWriteDictionariesObject` 在 `CoreKRSReadObject` 后，都校验 `KeySpace != nullptr && Size >= sizeof(Element) && Size % sizeof(Element) == 0`（写侧另加 `IntentionalityObjectSetTest`），不合法即走「槽缺失 / 干净失败」——把「腐化后崩溃」变成「腐化后 `kb_load_failed`」。验证配方：同一二进制以 `QA_MEMPROBE=0`（纯 malloc，此前必崩）跑 `ping→inspire.start→assist.kb.load→ping×5`，存活即真修好。
- **守卫页 + VEH（续17 定位利器）**：诊断窗口内小分配（`N<=256`）用 `VirtualAlloc` 数据页+尾页 `PAGE_NOACCESS`，越界立即 AV；`AddVectoredExceptionHandler` 里 `CaptureStackBackTrace` 打 `[GV]`。**#0 帧是 VEH 自己**，真链从 #1 起；符号化用 `rva = addr - GetModuleHandle(NULL)` 再按 `0x140000000+rva` 查 map（ASLR 基址不同）。env：`QA_MEMPROBE`（魔数头分配器，默认开）/`QA_MEMQUAR`（隔离区+毒化扫描，默认关）/`QA_MEMGUARD`（守卫页，默认关）。
- **槽序腐化上游（续18 根因）**：`CoreKRSRebuildDictionariesBody`（每次 mount 都跑）对 `CoreKRSReadObject` 返回的 **EES 视图**误用三处：`CoreKRSEnsureSlot`（缺槽会 `Add` 写视图）、`GetIntentionalityObjectFunction`（`Range &= slot[1]` take 语义偷空槽材料且随写盘持久化）、`ReleaseElementFunction(StreamElem/Obj)`（`delete[]` EES 内存）——第一次 rebuild 偷槽+非法释放把 65558 槽序腐化，第二次读出炸序即 `Select` 越界 AV。已改只读视图语义：形态检查（顶层+`Obj[0]` 槽序合法性，**勿用 `IntentionalityObjectSetTest(Obj)`**——它只在槽数=2 时碰巧过）、`Select` 不补槽、材料视图引用不 take、`Zero` 不 `Release`。同路径修复：`assist.kb.load` engine 路由补「目录已登记」探测（folder basename 匹配复用 EntryU，不再重复登记孤儿项 → `kb_load_failed`）。
- **目录元素悬空型假死**：`ServiceDaemon` 主循环的 `DirC`/`FilterC` 是一次性 `MakeBytesE` 元素（KeySpace 与业务对象同处 EES 堆），堆一旦被破坏 → 目录串变垃圾 → `FindFirstFileA` 恒空 → 请求泵空转不认领（进程活着、`Sleep(10)` 烧少量 CPU、`served op=` 停更）。已改为每轮从栈上 `std::string ExchangeDir`/`DenyStr` 重绑 `DirCL`/`FilterCL`；新增 `[RNQ] idle miss=… dir=… reqfiles=…`（每 600 次空转）自证扫描目录与真实 `.req` 数。
- **残留**：`SolutionReplaceKRSQuestionFlowMapFunction+0x1304` 的节点线程 AV 本体未除（链级停滞由 BFB 墓碑预算兜底）；`gSandboxStepMtx` 未覆盖（分发器独占）；暖机二代链路完成延迟——非死锁，执行节奏问题；rebuild 三处视图误用已修（续18 根因），`OldDict &= NewDict` 顶层泄漏未动（递归释放会误杀继承视图）；`CoreKRSWriteDictionariesObject` 的 `IntentionalityObjectSetTest(Object)` 误用（槽数=2 才过）留待统一整改。

## 测试数据













- Math 解法脚本：`KRS/Data/KRS_Solution/Math*.lan|.pi`






- Math 知识库对象：`KRS/Math_KRS/<SI>.txt`






- 归档辅助脚本：`tools/math_archive_rest.py`、`tools/math_archive_uint.py`






- `sandbox.run` 直跑引擎的映射解析只覆盖 SvcPMapTable（Service*/Bootstrap*）与 UMS 已注册名；E_S_M 核心映射（`CopyElement`/`NewOrderedPair`/`PutPair*`）、Math 原语（`UIntAdd` 等）在该引擎内不解析，节点静默跳过、空转收敛（code=1 不代表执行）。宿主侧 `SvcUMSCall` 可解析 `WorkshopDebugOutput/Tail`（`ws.debug.output/tail` 已验证）。完整映射注册的执行环境是主内核引擎（CoreKRSConstructMapUMS 按库挂字典进 UMS），daemon 专用/沙盒引擎未做此注册——属引擎层遗留限制。






- 案例脚本（`KRS/Data/KRS_Solution/cases/`）按直载约定编写：首块 `{}` 空（无启发性父节点，仿 `ServiceInspireLoop`）、`.pi` 字面量/槽位 `Login` 自初始化、结果经 `WorkshopDebugOutput` 写调试环（前端调试区 `ws.debug.tail` 拉取）。













## 知识库登记项：启动信息数据化（KRIR 记录）













- 各知识库启动信息（名/文件夹/相对/字典SI/Dll/依赖/附属实例链）**不再经






  意向性对象**，统一为 KRIR 数据记录存登记字典 `CoreKRSD_StartupInfo` 槽






  （槽4，`CoreKRSD_OrderSize` 4→5），随 `CoreKRSDictionariesToData` 序列化进






  字典对象 65558 的 CannedData——**登记/注销/挂载/依赖更新只改字典持久化






  数据，不调整内核意向性网络**（仅 ISID/页末扩展做 SI 分配预留）。






- 字典流 v2：`[u32 n|0x80000000][页][扩][留]` 逐项 `[长,SI][长,KRIR记录]`；






  v0 纯 SI 列表读取兼容；KRIR 布局 `'KRIR' u8ver u8flags u16字段数` +






  `u8tag|u32len|payload`：0x01名 0x02文件夹 0x03相对 0x04字典SI 0x05Dll






  0x06依赖流 0x07附属实例链接。






- 唯一解析入口 `CoreKRSReadEntryInfo`：字典槽→入口CannedData→遗留链






  三级探测；写侧 `CoreKRSWriteEntryInfo`→`CoreKRSWriteDictionariesObject`。






- 附属实例对象（合并库符号表等）保留文件，记录 Aux 域存 {质性SI,实例SI} 链。






- 迁移工具 `tools/kb_reg_to_dict.py`（daemon 停止时跑）；






  备份 `tools/_backup/KRS_Base_pre_dict/`（链式 474 对象）。






- **序偶必须按质性 SI 升序**——`SelectIntentionalityObject` 二分查找。













## 知识库意向性对象手册













- 每个知识库目录下维护 `意向性对象手册.md`：`| SI | 名称 | 描述 |` 全量表，与库内对象一一对应（约定详见 `.devin/skills/plugin-development/SKILL.md` §3.19）。






- 对象增删改后重跑 `python tools/krs_manual_gen.py [--lib <dir>]` 重新对齐（在线走 daemon `kbase.objects`，`--offline` 用 `tools/_krs_objects.json` 缓存）。






- 人工修订描述前缀 `*` 锁定，未锁定行重生成时被规则刷新。






- 前端知识库页自动读取手册显示描述（`workspace-browse.js` 经 `/api/v1/files/read?scope=krs`）。













## 声明式知识库构建（epi_lib / st_kb_gen）













- 新领域知识库走 `tools/epi_lib.py <spec.json>` 声明式构建：`assist.kb.create` 建库登记挂载 → `kb.obj.create` 建对象 → `kb.obj.put` 写槽对 → display-zh(786464) 中文化名称槽；spec 重跑幂等（按 stable-id 匹配）。






- 通用质性复用 Epi_Schema 稳定 SI：`of-type=786462 / stable-id=786463 / display-zh=786464 / doc=786466`；跨库引用 `dataXref:"<entryId> <si>"`（被引库自动进 DependOrder）。






- 已建：`KRS/SetTheory_KRS` 基础集合论知识库（0x260000，entry 66080）与 `KRS/MiscSetTheory_KRS` 庞杂系统集合论知识库（0x270000，entry 66085，依赖前者）；内容表在 `tools/st_kb_gen.py`，改表后重跑 `st_kb_gen.py` 出 spec 再过 `epi_lib.py`。






- `KRS/DocManage_KRS` 文档管理知识库（0x280000，entry 66092）：**基础库，只提供 schema 与方法契约**（类型/质性/状态枚举/集合定义/12 个方法对象/登记表概念）——不含具体文档记录。spec 生成器 `tools/dm_kb_gen.py`。






- **记录分层**：`doc:<col>:<path>` 记录对象按集合落在专有类别管理库（`tools/dm_migrate.py` 建立，依赖 66092，质性/状态/集合经 xref 回指基础库）：内核 `DocKernel_KRS` 0x290000/66098、手册 `DocManual_KRS` 0x2B0000/66104、笔记 `DocNotes_KRS` 0x2C0000/66110、生态 `DocApp_KRS` 0x2D0000/66116、项目 `DocProject_KRS` 0x2E0000/66122、知识条目 `DocEntries_KRS` 0x2F0000/66128。各库含 `doc-registry` 登记表根对象。manifest `app/data/dm-manifest.json` 的 `collections` 表记录 entry/offset/registry——**语境 SI 动态分配，必须经 kbase.list 按名实时解析**。






- 管理方法实现层：`tools/doc_mgr.py`（CLI，按集合路由类别库：scan/check/register/rebaseline/deregister/prune/list/search/stats/locate/report，基线缓存 `tools/dm_records.json`）与前端插件 `doc-manager`（同语义，多库路由）。只读契约：管理方法只读文件系统、只写注册表。













## ShowStream 显示名（前端汉化）













- 对象显示名 = ShowStream 槽，质性 SI = **对象段基址+4**（`(si & 0xFFFF0000) + 4`），质料为名字节流。**已有名不改**——`MaterialType/UInt/...`、方案档案名（`ws.sol.list`/路由按名匹配）、`doc:*`/`epi:set:*` 均为按名匹配的键，改动会破坏脚本/工具（设计方案§4.1「不改动脚本需要的既有符号名」）。






- `tools/showstream_fill.py [--dry-run] [--dump] [--only <库名>]`：审计全库 unnamed 对象并按规则补名——库基址管理对象（base+0..5：管理者/第一存储页/CannedData质性/意向性字典/基础信息/依赖信息实例）、数学库档案部件（档案根 low0x27→SIM→SRPI/SLIPI/SRCI/SLOPI，前/后图→QAFMS*，名=`<方案名>·<角色>`）、引用者兜底、同库重名追加`[si低字hex]`。经 `kb.obj.put` 在线写（UTF-8）。






- **内核库例外**：内核库（ctx=2）无字典登记项，`kb.obj.*` 按设计不可写——走 `tools/patch_kernel_showstream.py` 离线补丁（**须先停 daemon**）：向 `KRS/KRS_Base/<si>.txt` 追加 `{ff05, GBK名\0}` 序偶（落盘约定 GBK），读 `_kernel_showstream_plan.json`。65558（CoreKRSDictionaries 本体）启动时内存重建，槽虽落盘但显示恒为空——预期行为。






- 库落盘形态两種：`merged.txt` 单文件（生成库）或 `<si>.txt` 逐文件（内核/Math 等）——kb.obj.put 两种都会更新。






- 变更后：`krs_manual_gen.py --lib <dir>` 重生成手册，受影响库目录+KRS_Base 同步 dist 包，dist daemon 需重启才读到补丁。













## 引擎层：语境项签出窗口修复（W4.08 期一）













- 根因：PD 参数解析是 "Occupy+EEGet 签出、destruct 归还" 协议。兄弟子图






  （dup 投递/并行分支）共享语境键时，第二个节点在持有者归还前 Get 到空






  槽位，解析出空元素仍被派发——map 解引用空域即节点线程 AV






  （TwoIntAdd+0xc、BootstrapBuildKeyedSolution+0x28f、DbgCatch+0x212、






  PostInspireQuestion+0x35a 指纹；am[0] sz=0 空域转储实证）。






- 修复：






  1. PollingDriven_Base.cpp 叶构造改为 Get 先于 Occupy——取到空元素即抛






     （未持槽不置占用标记，失败路径零副作用）。






  2. KRS_PollingDrivenZero.cpp AllotPD 构造失败回退：PDMainGuarded SEH






     包裹 + PDDestructGuarded 归还部分签出 + 节点退回 QN_Tractable 下轮






     重试；PDRetryMap 限 8 次，超限滞留 Wait（与原崩溃终态等效，可收敛）。






  3. Thread_Base.cpp PDExecProbe：map 执行前校验 AM/域/子叶缓冲可读性






     （stage1-5 野指针指纹）+ 空域/空叶跳过（stage6/7）；






     DumpAMDescriptors 在执体内 AV 时转储描述符到 svc_engine_crash.log。






- 语义：瞬时缺参（签出窗口）→ 重试至就绪；永久缺参 → 8 次后 Wait。






- 验证：dbg 沙盒 6 轮 dup post+step 连续 drain/redeploy，零新增 [TH] AV，






  仅 [PDP] stage6/7 跳过指纹（无操作数任务的合法空参场景）。













## 引擎层修复（期三：空域派发归因与收敛）













- `[PDP] stage=6/7` 归因（符号化+节点标注证实）：DbgLoop 三节点全叶 `{null,null}`——






  `DbgLoop` 键挂起被捕获后由 `BootstrapBuildInspireSolution` 走 SMPP 继承路径实例化，






  父挂起无参数可继承 → 全叶未绑定 → 空域派发。修复：`DbgCatchScanCore` 与






  `DbgPendingRouteHit` 跳过路由 0（DbgLoop 自键——循环实例仅由宿主重部署维护，






  不经挂起-替换通道构建）。






- `PollingDrivenMainFunction` 构造后校验 `Map.Domain` 集合测试：解析域不满足即抛异常，






  由 AllotPD 回退节点 Tractable→有界重试→Wait；无效 ActiveMap 不再进入派发。






- `PDExecProbe` stage=6 放行声明域集接受空域的 map（`NullElementSet` 域合法空参执行）。






- `PDRetryMap` 增加 `PDZRetryForget`，挂入 `RemoveQuestionFlowMapNodeFunction`——






  节点地址回收即清计数，防会话内累积/地址复用误计。






- 新增失败路径指纹（低频保留）：`[PDL]` 未绑定叶（node+mi）、`[BCR]` 捕获项、






  `[DEPL]` 工厂部署地址段、stage-6/7 日志附 `map=<符号>`。






- 遗留：Sandbox daemon 在长跑 step 序列中偶发停应答（requests 积压、svc TIMEOUT，






  与本次改动前一致，引擎级停滞待定位）；`[PDL]`/`[BCR]`/`[DEPL]` 探针暂留。













## 引擎层修复（期四：沙盒 catch→replace 全链路打通）













- **停应答真因**：daemon 进程死亡而非挂起。`sandbox.inspire.start` 经 `DbgInspireFetch`






  读 0xFF00 项 2（引擎）时，160B 引擎缓冲被 UTF-16 路径原位覆写 → InstallSvcPMapSet






  野写 → 崩。根因链：`ServiceEnginePrepareFunction`/`ServiceSandboxInspireStartFunction`






  栈局部 `Element Engine/BSDM/ACM` 持 EES 记录缓冲**视图**，中段任一 `throw` 展开时






  `~Element` 直接 `delete[]` 记录缓冲 → 悬空 → 重建时二次释放 → abort(0xC0000420)






  → req 文件不删每轮重演。修复：`ESM_Base.h` 加 `ElementViewGuard`（RAII，展开期






  只 Zero 不 delete），三处视图局部挂守卫。






- **定位手段**：`gESMWatchedBuf` 全局 delete/delete[] 钩子（ServiceTestMain.cpp）打






  栈帧，`[ENGREL]`/`[ENGVIEW]`/`[ENGREL-dtor]` 指纹 + `.map` 符号化（基址






  0x7FF78D530000 实测算术）。`Element::~Element` 内同步打视图释放指纹。






- **引擎形状自愈**：`BootstrapInspireEngineShapeTest`（真 KRSPDZ 结构校验）






  替代"非空即已注册"；`BootstrapEnsureInspireContext` 损坏即重建；引擎/ACM 注册






  `Login` 单独 try、`Sort`+`Put` 必执行覆写旧绑定。






- **`DeployLoopSolution` 尾段**：`&= Domain` 已掏空 `SolutionElement`，其后






  `[DEPL]` 指纹再 `GetEleOrder(SolutionElement,*)` = 空指针 SEH——指纹代码






  必须在 Login 前提取 AddNode 地址段。






- **共享语境项缺失**：`InitSandboxCommonVars` 的 `IsCommonVar` 排除出现在 Map 树






  中的参数名——`BCR`/`BKDom`/`Produced` 全是叶名从未注册，而






  `ServiceEnginePrepareFunction`（SvcSlotKeys 注册处）启动失败 → 叶解析抛






  Element → 派单-回退死循环。修复：`DbgCtxEnsureItem`（probe→Login+Sort→






  空则 Put 键名作初值），inspire.start 补三项。






- **`[BCR]` 探针自身 AV**：`GetUIntElement(Addr)` 在 `Addr` 被 `&=` 移空后






  求值 → 空指针 SEH → `DbgCatchScanGuarded` 吞掉 → CatchOrder 丢失 → BCR






  回写空 → 下游永远解析失败。教训：指纹代码读被移动的元素同样致命，






  需先存值再打印。






- **stage-7 与稀疏域**：`PDExecProbe` stage-7 对域内任何空元素跳过 map——






  `ServiceRouteDomain` 原按路由槽原位写 `1+midI*2` 产 131 元素含 ~126 空槽






  的 BKDom → BuildKeyed 被静默跳过。修复：压实键对（只写有效






  {key,SLM}），BKDom 缩至 7 元素。






- **验证结果**：`[SCN] entry→pend→cmp hit=1→[BCR]→[BK] key=1 slmTest=1→






  claimed=1→built=1`——MathUIntAdd pending 被 UIntAdd 解法替换并执行，






  图收敛 finished。post 的 finished 重臂（SvcRearmDeployGuarded 重部署






  DbgLoop）已验证可再捕获新投递。






- **新诊断**：`QA_DIAG=1` 环境变量启用 `[PDM]`/`[PDD]`/`[PDR]` 叶解析探针






  （PollingDriven_Base.cpp，stdout→daemon_out.log）；`[SCN]`/`[BCR]`/`[RET]`






  无条件 stderr；`allotted` 字段在 step 响应里列本轮派单节点。






- **构建坑**：mspdbsrv.exe 会持久占用 `.pdb` 导致 LNK1201——taskkill






  mspdbsrv 或删 pdb 重建。






- **遗留**：重部署实例执行时偶发 `[AMD]` 空域 AV（引擎级，被 SEH 边界






  吞掉后节点空转）；`BootstrapSemRelease`（兄弟 ServiceLoop 图）因






  `SemRel` 等 SvcSlotKeys 缺失持续 construct 失败→Wait，属无害噪声——






  注册它们会让沙盒内 ServiceLoop 抢领请求，不宜修。













## 引擎层修复（期五：空域 AV 与未绑定叶归因清零）













- **`[AMD]` 空域 AV 归因**：新指纹符号化定位到






  `BootstrapBuildKeyedSolutionFunction`（Map 声明域集 `ElementOrderSet`）。






  `PDExecProbe` stage-6 原对"声明域集 TestFunction 通过"即放行——






  `ElementOrderSetTest` 是 `Size%16==0`，**空元素附带通过** →






  map 解引用空域叶即 AV。修复：stage-6 仅当声明域集为 `NullElementSet`






  （无操作数 map）才放行空域，其余按跳过处理（`[PDP] stage=6` 指纹）。






- **未绑定叶总根因——`DeepCopyElement` 丢叶描述符**：DomainTree 叶子的






  物理格式是 `{Size=0, KeySpace→{ctx, key} 2 槽对}`（Size==0 即叶标记）。






  DeepCopyElement 走 `ElementOrderSetTest`（Size%16==0）把它当成 0 元序，






  复制成 `{0,null}`——**每个经深拷贝的 SLM（路由 0 存储项、DbgRoutes






  语境项、BK 的 SLMCopy）的叶名全部丢失** → 部署/构建产物叶恒






  `{null,null}` → 构造产空域 → 派发即 AV/空转。修复：DeepCopyElement






  先判 `KeySpace!=null && Size==0` 按 2 槽对递归拷贝并保 Size=0 叶标记






  （ServiceEngine.cpp 与 SolutionBootstrap.cpp 两处副本同修）。






- **BK 浅拷贝**：`BootstrapBuildKeyedSolutionFunction` 的 SLMCopy 原用






  `CopyElementOrderFunction`（只拷前两级，孙级与路由 SLM 共享）——






  ConstructAPNodeOrder 就地改写经共享槽污染路由表 SLM。改 `DeepCopyElement`。






- **重部署 SLM 现场物化**：新增 `SvcRearmDeployFresh`——`sandbox.step`






  drain 重臂与 `task.post` 重臂改走 `MaterializeSandboxSLM(0,






  "DbgInspireLoop")` 现场编译（与 gen-1 同源），存储副本仅作回落。






- **`[AMD]` 转储增强**：记录 map 体/域集/Range 集/MapActive 指针，






  可经 .map 离线符号化（低 16 位即 RVA 低 16 位直接检索）。






- **验证**：主轮+3 轮重部署每轮 `count=2` 均 `[SCN]→[BCR]×2→[BK] built×2`；






  再投+多轮后 QFM pending=0；`UIntAdd` 叶正常绑定解析（`FE01+SI键`）；






  全程零 `[AMD]`/`[TH]`/`[PDL]`/stage 跳过；daemon 62s+ 长跑应答正常。






- **遗留**：`BootstrapSemRelease` 等兄弟 ServiceLoop 节点仍 Wait（SvcSlotKeys






  未注册，无害）；`svc_engine_crash.log` 可能被外部进程独占锁——`[SCN]`/






  `[BCR]`/`[RET]`/`[AMD]` 已镜像 stderr 规避。













## 回归修复（期六：视图/调试区/脚本执行）













- 全部解决方案视图自指判定恢复（`server/kernel-adapter.js`）：自指走 token 级






  精确签名（映射名+参数名全同）+ 实现图全部节点；跨方案边维持结构签名 +






  Pending 过滤——此前 Pending 限定误把实现侧 Tractable 抢拷贝节点排除，






  自指全部丢失（WorkshopDebugDemo/WorkshopDebugSolo/AssistRegister/






  AssistUnregister）。






- 调试区布局：`#debug-root` 改 flex 列容器（`.dbg-main{flex:1}` 生效，






  输出区沉底）；移除 `← 返回脚本` 工具栏（退出走编辑器标签）。






- 脚本不能执行归因与修复：






  - `PDExecProbe` stage-7 原把域内任何 `{0,null}` 叶一律跳过——`EmptyElement`






    字面量参数（`ServiceResponseMake (.. .. EmptyElement)` 等）同构被误杀；






    现仅 `Size>0 无缓冲` 畸形叶落野指针检查，`{0,null}` 放行执行。






  - 构造期 `DomOk` 门原硬绑声明域集——本库多处声明与实际操作数不符






    （`BootstrapSetBool/ClearBool` 声明 NullElementSet 吃 Bool 元素；






    `BootstrapInspireRearm` 声明 OrderedPairSet 吃 3 元序）全部误拒；






    现收窄为「整域 `{0,null}` 仅 NullElementSet 声明可过，否则抛回退」。






  - 注意：`{0,{null,null}}` 叶与 EmptyElement 字面量物理同构，构造期






    不可对其抛异常（否则空参数节点全灭）。













## 快速投递残留修复（W4.08 期七：捕获代保活）













- 症状：连点"投递 Pending"时多个任务滞留挂起、始终等不到解法匹配。






  实证：post+step 交替时序下 fin=True 且 4-5 个 pending 残留。






- 根因链（两处互锁 + 一处变体差异）：






  1. KRS 版 `KRSPollingDrivenZeroRecursionRecycleFunction` **从不置






     PDZ_End**（只清 Processed 链 + `Lazy==End` 早退）——沙盒引擎里






     `GuardEnd` 的 RecursionState 路径对仅剩 pending 的图永不成立。






  2. step 泵重部署门写成 `Drained && DbgPendingRouteHit`——






     `SandboxEngineDrained` 要求 `PendingF==UINT_MAX`，与 route-hit






     互斥，**死代码**；泵只能 512 空转停滞收尾。






  3. 投递落在上一代扫描之后即无人认领（代内只扫一次）。






- 修复（ServiceEngine.cpp `ServiceSandboxStepFunction`）：






  1. 新增 `SandboxDbgStarved` 饿死判定：PendingF 非空 + Tractable/






     Processed 空 + 无 in-flight + **无存活捕获代** → 视为终态进入






     重部署门（替代失效的 Drained 语义）。






  2. `DbgLoopNodeAlive` 判别存活代：`DbgCatchKeyedPending` 节点存在，






     或 route/build 节点的 AntecedentQuestionOrder 前驱可读为






     `DbgCatchKeyedPending`——防止并发两代捕获（替换竞态 AV）；






     ServiceLoop 死锁僵尸（前驱 `BootstrapCatchInspire`）与孤儿节点






     不计入，不阻塞重部署。






  3. 重部署门改 `!ExitRequested() && InFlight==0 && RouteHit`：






     Exit 布尔是硬停止；PDZ_End/排空/饿死均可被 route-hit 覆权重臂。






  4. 外层早退同样感知 route-hit（引擎在两次 step 间结束时不再






     直接判 finished）。






- 验证：post+step 交替 6 连投 x3 轮、3-6 连投 x10 轮、count=5 批量






  全部 `pend=[]` 收敛；零 [AMD]/[TH]/FATAL。













## 引擎层：PD 收割饥饿修复 + task.post 操作数注入（期四）













- `sandbox.task.post` 支持 `args:[u32,...]`：按解法首图 DomainTree spec






  叶序把 UInt 初值 Login+Put 进沙盒 0xFF00 语境项（`DbgSeedSandboxTaskVars`）；






  spec 叶 `{绑定值,名}` 的绑定值经 `DbgFixSpecLeafBinds` 按名回填






  `SLPD_BaseInformation`（声明项键 SI）——空绑定值会让部署叶 `{ctxSI,空键}`






  签出必败、节点永滞 Wait。同路径按 spec 树建 `{name,ctxSI,itemSI}`






  绑定入 `gSandboxVarBind`，`sandbox.vars`/`step.vars` 直接可读。






- Put 值元素必须 `&=` 捐赠（语境项存的是值元素视图），`|=`+释放






  会留下悬空缓冲（读回堆重用垃圾）。






- `KRSPollingDrivenZeroRecyclePD`（PD 完成收割）只随特殊图 Pending






  扩展链节点执行——任务 Pending 耗尽后收割停摆，已派发 PD 的完成






  标志无人读取：节点永滞 Wait、occupy 项不释放、结果不回写。






  修复：`sandbox.step` 泵循环每轮补调一次 RecyclePD；






  `SandboxEngineDrained` 增加 PDManager 活槽判定（四链全空但






  PD 未收割不算排空）。






- 已验证：`inspire.start → task.post{MathUIntAdd,args:[3,4]} → step`






  端到端：OperandA=3 OperandB=4 OperandResult=7，UIntAdd 内联执行






  +[RET] relieve/put 回写确认。






- 残留：二次投递的消化偶发卡 BootstrapSem* 信号量代际链（wait






  节点不再被误闩停但仍停滞）——引擎级遗留，与长跑停应答同源。




















## 引擎层：重复投递停滞双修复（期五）













- **PD 析构写回占用门控**（PollingDriven_Base.cpp）：PD 构造中途失败的






  destruct 原对每个绑定叶无条件 relieve+put——未签出叶的 Range 空槽把






  活项（引擎 SI2/BSDM/ACM/BCR 等共享项）写成空 → 后续全链签出抛异常






  → Catch/Construct 永久 construct-throw 停滞。修复：叶回写按






  `Range 非空（必已签出）OR 占用标志可读且置位` 复合门控；未占用叶






  跳过（`[RET] skip-unheld` 指纹）。空 Get→抛→重试的"签出窗口"语义






  不变：BCR 等消费态槽空值只令下游节点有界重试，不再级联毁项。






- **tractable 链重建逐出修复**（KRS_PollingDrivenZero.cpp AllotPD）：






  `PDZAllotted==0` 的链修复原只回挂 `QN_Tractable` 节点——把合法链






  成员 `QN_Wait`（在飞）与 `QN_Success`（待晋升）逐出链成孤儿：






  Success 永远到不了 Processed → 前驱释放不发生 → TraUntractable






  后继永久挂死、Pending 无人捕获。重建改为回挂






  {Tractable,Wait,Success} 全成员（RemoveNode default 判定同构）。






- 验证：dbg 沙盒连续三次 `task.post MathUIntAdd` ——






  args [3,4]→7、[10,20]→30、[100,200]→300，每次 Pending 均被






  捕获-匹配-构建-执行-回写，无新增 0xC0000005。






- 遗留：SemRelease/SemTryAcquire 对空 LoopSem 的 8 次重试仍产生






  周期性 construct-throw（无害但有噪声）；`[BMI]/[POST]/[PQ]/






  [BBI]/[INJ]/[IST]` 等诊断指纹待统一清理或 QA_DIAG 门控。













## 引擎层：ServiceInspireLoop 残链清除与诊断门控（期六）













- **沙盒服务循环僵尸链**（ServiceEngine.cpp）：daemon 启动的






  `ServiceEnginePrepare` 把 13 节点 `ServiceInspireLoop` 注册进共享






  引擎的 SolutionManager 并在启动时直接部署——该链在沙盒语境缺






  `SemRel`/`SemOk` 等共享槽（prepare 只登录空槽、仅 LoopSem/少数项






  有初值），首节点 `BootstrapSemRelease` 构造失败 8 次重试耗尽后






  滞留 `Wait`、后继 12 节点永久 `TraUntractable`。残链节点以 `|=`






  视图共享解法树——解法槽 64 轮 GC `LogoutKRSSolutionManager` 释放






  后视图悬空，是长跑 AV 的潜伏源。**不能补种槽让它活**：服务循环






  的 CatchInspire/ServiceRequestNext 会与 DbgInspireLoop 争捕获






  Pending、认领交换目录请求。修复 `SandboxPurgeServiceLoop` 于






  `inspire.start` 引擎取回后调用：






  1. SolutionManager 槽扫描：`Solution_AddNode` 任一节点的 MI 命中






     服务循环专名（ServiceRouteFilter/ServiceRequestNext/






     ServiceRouteMatch/ServiceRouteDomain——ServiceOrderItem 族在






     路由解法中复用，不作标记）即整槽 `LogoutKRSSolutionManager`，






     未部署槽不再注入。






  2. 已入图残链：标记节点起 BFS 遍历 Ante/PostQuestionOrder 收集






     连通分量整链 `RemoveQuestionFlowMapNode`；停滞 `QN_Wait` 头节点






     （重试耗尽、无在飞 PD）先改写 `QN_Untractable` 再走正常摘除，






     有在飞执行时整轮跳过。






- **共享引擎跨会话状态复位**：`inspire.start` 只 `|=` 视图绑定






  0xFF00 语境引擎（Owned=false），上一轮遗留的






  `RecursionState=PDZ_End`/`KRSPDZ_Exit` 会让首个 step 的 GuardEnd






  立即闩停——部署后复位两槽为运行态；同路径补 `gSandboxVarBind`






  重赋值前的 delete（原每次 inspire.start 泄漏一份绑定表）。






- **诊断指纹统一 QA_DIAG 门控**：`SvcDiagF`（`_dupenv_s QA_DIAG`






  一次性判定 + vfprintf）下沉到 SolutionMatch.cpp、Solution.cpp、






  ServiceEngine.cpp（置于 `namespace Q_A` 直层——嵌套在






  `ServiceEngine` 里下游调用点不可见）；`fprintf(stderr,"[TAG]`






  批量改 `SvcDiagF`：SMF/RM/LT/PTF/RPT/FLT（深匹配探针）、






  SLMLOGIN、DDE/IST/POST/SCN/HV、BBI/BCI/BDL/BMI/BRID/PQ/PREP-L/BK、






  CYC/ACT/AMN/UMJ；EES_Base.cpp `[PUT]` 语境写指纹加 `DiagPutOn()`






  门控。保留未门控：FATAL/ENGCORRUPT/ENG-PROBE/ENGWATCH/ENGVIEW/






  EGD/PDZ/DFG/REL/EXP/PUT-BAD/SWEEP/PB（AV/腐化/监护路径低频信号）






  与 [SvcRoute]/[REARM]/[ENG] 生命周期行。






- 验证（QA_DIAG 未设）：inspire.start→连续 6 轮 `task.post






  MathUIntAdd`（[3,4]→7、[10,20]→30、[100,200]→300、[1,2]→3、






  [7,8]→15、[5,6]→11）+ `count=2` 复投 + 二次 inspire.start——






  全部正确收敛 `finished=true`，daemon_err.log 从数千行降到






  ~240 行有效行，`[INJ]` 再无 13 节点服务循环，qflow 无






  SemRelease/TraUntractable 残链，svc_engine_crash.log 无 AV。






- 残留：主 daemon 上同款 ServiceInspireLoop 停滞仍存在但惰性






  （引擎线程 gated by `Q_A_SVC_ENGINE` 不驱动）——若启用引擎驱动






  需先补种 SemRel/SemOk 等共享槽初值；`gSandboxStepACM` 的






  teardown `delete Acm` 不释放 ACM 本体（每轮一次轻微泄漏）。













## 引擎层：Q_A_SVC_ENGINE 服务循环端到端修复（期七）













- **空输出槽 construct-throw**（ServiceEngine.cpp `LoginSvcStringKey`）：






  服务循环 Range 叶（SemRel/SvcNext/BCR/BKDom/Produced 等 40+ 共享槽）






  只 Login 为空槽，PD 构造 Get-first→空抛→8 次重试→Wait 死链。






  修：登录后探测空值即种"名=值"占位（与 LoopSem/assist.task 同






  惯例）——生产者在消费者构造前必覆写，占位值永不作真实输入。






- **BEPD `AllowLoad=false` 漏放行**（期七根因）：`LoginBootstrapEmpty






  ParentDictionaries` 默认 AllowLoad=false，生产 Startup.cpp 显式






  `SetBootstrapEmptyParentAllowLoad({0,true})` 而 `ServiceEngine






  Prepare` 漏调——CatchInspire 匹配恒空 → BCR 空 → BuildKeyed 不






  构建 → 自投/请求 Pending 永久滞留，链死 + 请求黑洞（引擎已认领






  删除 .req 但无响应）。修：登录后同位置补放行。






- **`SandboxPurgeServiceLoop` 门控**：inspire.start 的残链清理加






  `SvcEngineDrivenFlag()`（ServiceDaemon.cpp 导出，读匿名域






  `gEngineDriven && gSvcEngineP`）——引擎线程驱动时服务循环是活






  流量而非僵尸，跳过清除。






- **整树 DeepCopy 在路由 SLM 上 AV**（`BootstrapBuildKeyedSolution`）：






  路由 SLM 含 KRS 引用/叶对偶等异构槽，全树深拷贝遍历时 0xC0000005。






  `ConstructAPNodeOrder` 实际只改写 `SL_APNode` 四边界序槽——改






  浅拷贝顶层（`CopyElementFunction`），BBI 在 ConstructAP 前仅把






  `SL_APNode` 槽换为自有深拷贝，其余子树共享视图。`SvcRouteLoadSLM`






  的加载期整树深拷贝同步回退（同样 AV，且使路由表全部装载失败）。






- 验证（`Q_A_SVC_ENGINE=1` + QA_DIAG）：`service.ping → pong`






  （引擎路径，ServicePack/ResponseMake/Respond 节点执行）；






  `service.echo` 回显正常；30+ 代自投循环连续 `claimed=1/built=1`






  无中断；无 0xC0000005。残留探针 `[PREP] s*`/`[RL] s*`/`[PIF]`/






  `[CLM]`/`[BK] dc-*`（仅 QA_DIAG 输出，收尾可清）。






- 修正期六记录：`gSandboxStepACM` teardown 复核无泄漏——ACM 为






  `{QFM 视图}` 单元序，`delete` 经 ~Element 释放顶层缓冲即完整。




















## 扩展知识库（期八：表单/初始化/计算器）













- **三个新知识库**（assist.kb.create 建库登记挂载）：






  - `Form_KRS` 表单服务知识库 0xC0000/entry 66135/ctx46（依赖 Service_KRS）






  - `MathInit_KRS` 数字初始化辅助知识库 0xD0000/entry 66136/ctx47（依赖 Constant_KRS）






  - `Calc_KRS` 计算器知识库 0xE0000/entry 66139/ctx49（依赖前三者）






- **表单通道协议**（Form_KRS 载体，复用 Service_Exchange+TLV）：






  - `forms/<seq>.form`：内核→前端，`ServiceFormSubmit` 写入（.tmp→rename，seq=max+1）






  - `receipts/<seq>.rcpt`：前端→内核，`ServiceFormReceipt` 扫描认领即删（10ms 轮询）






  - 帧：8B 头 {magic,ver}+TLV；表单 magic 0x5146524D/"QFRM"，回执 0x51435250/"QCRP"






  - 表单内容 = {4,Order[2]{title{3}, fieldPkg{4,{name{3},label{3}}}}}；结果表单字段带 val；






    回执 = {4,Order[2]{seq{2},val{3}}}。**序偶作子元素必须 ServicePack(4,...) 再嵌套，否则 TLV 编码丢内容**






- **新映射**（SvcPMapTable 注册）：`ServiceFormSubmit`/`ServiceFormReceipt`（Service.cpp 导出）、






  `CalcParseExpr`（"a+b"→{a,opKey,b}，opKey=MathUIntAdd/Sub/Mul/Div/Mod 字典键）、






  `CalcPostKeyedTask`（{Engine,KeyStr}→DbgDictFindKey 取 spec+BootstrapPostInspireQuestion 动态投递）、






  `UIntFromStream`/`IntFromStream`/`DoubleFromStream`、`CalcUIntStr`（UInt→流）、






  `CalcWaitItem`（{Engine,ItemKey,TimeoutMs}→轮询项 Size==4 落地）






- **解法**（KRS_Solution）：






  - `MathUIntInit`/`MathIntInit`/`MathDoubleInit`/`MathUIntInitB`（归档 MathInit_KRS 852008-852011）：






    `XxxFromStream→ConstantLoginUInt(依赖常量库注册命名常量)→CopyElement` 初始化数字






  - `CalculatorStart`（30 节点）：表单包构建→ServiceFormSubmit→ServiceFormReceipt→解析→






    A/B/Op 写 SI 共享项（917520-22）→CalcPostKeyedTask("CalcCompute")






  - `CalcCompute`（14 节点）：清槽→CalcPostKeyedTask 投 MathUIntInit/B→CalcWaitItem 等结果→






    写 OperandA/B(2752560-61)→投算子任务(动态 opKey)+CalcResultForm






  - `CalcResultForm`（26 节点）：CalcWaitItem 等 2752562→CalcUIntStr→结果表单→ServiceFormSubmit






  - 跨段数据走 SI 键共享项：917520-22（A/B/Op 入参）、2752560-62（Math 操作数槽）






- **单图 32 节点上限**：编译期 parse2 对 >32 节点的图抛异常——大解法须拆链式 Pending 段






- **前端**：`plugins/form-bridge/`（plugin.json+main.js+ui.js）——1.5s 轮询主/沙盒






  forms/ 目录，解码 QFRM→面板渲染，提交编码 QCRP 写 receipts/，SSE `form-incoming`






- **挂接**：inspire.start 增 MathInit(66136/0xD0000)+Calc(66139/0xE0000) 挂接，






  独立 `DbgAttachLibGuarded` SEH 壳（__try 不能与对象展开共存 C2712）；段表






  FilterSegFolder/SandboxSegFolder 已加 0xC0000/0xD0000/0xE0000






- **遗留**：






  - `BootstrapAttachInspireSolutionsFunction` 对 Calc_KRS(66138/66139) 挂接 AV






    （MathInit 正常；Calc 解法已临时另归档 MathInit_KRS 852012-852014 兜底；根因未定位，






    疑似 Calc 档案某处理路径——待排：档案对象格式/多节点图/SMPP）






  - 兜底挂接 AV 后 `[ENG-PROBE]` 处二次 0xC0000005——SEH 壳保住进程但字典/引擎






    可能留了不一致状态，inspire.start 仍返回失败码；沙盒端到端尚未走通






  - `svc.py` 已加 `SVC_EXCHANGE_DIR` 环境变量支持沙盒目录













## 引擎层修复（期九：脚本叶绑定与字面量约定）













- **`.pi` 声明语义**：`Name Type Init Flags` 中 `Init` 是**语境项键**不是字面量值。






  `SuperIndex <si>`→SI 键语境项；`String <k>`→名键语境项（内容=所需值）；






  `EmptyElement` 型参数名须写作字面 `EmptyElement` 哨兵（走空叶快路，BIType=Empty_Type






  不参与语境字典）；**`UInt <n>` 不产生字面量叶**——叶键是裸 UInt 字节，语境无此项→






  PD 构造抛 Element（construct-throw）。小整数/超时值一律 `SuperIndex` 指向预置语境项：






  已预置 164173=0/164174=1/164194=2/164180=3/164181=4/164179=true/164170=SvcDir






  /164171=1000；新增 164195=300000/164196=60000/65280=SI(65280)自指（DefCtxSI）。






- **挂起-替换链参数传递**：父解法 Login 输出写 SI 键语境项（如 917520-917522、2752560-62），






  子解法 Common `SuperIndex <同SI>` 读取——跨段 SI 键共享项约定。String Login 输出写名键项。






- **键控投递**：`CalcPostKeyedTask(Engine,KeyStr)` 查 BSDM 字典得 spec 对挂起；






  `CalcWaitItem(Engine,KeyStr,Ms)` 轮询 {0xFF00,KeyStr} 至 4B UInt 落地。






- **dbg 沙盒节点链**：task.post→海报节点(Pending|Inspire)→DbgCatch 捕获→






  BuildKeyedSolution 构建→体图 TraUntractable 链逐代推进（每代约 1 节点，






  全程 ~80 节点需数百 step）；finished=True 仅为"本轮泵完"非引擎终态。






- **表单协议**：`forms/<seq>.form`(QFRM) 内核→前端；`receipts/<seq>.rcpt`(QCRP)






  前端→内核，TLV 为 u8 tag+payload（UINT=u32/STREAM=u32len+bytes/ORDER=u32n+子）。






  驱动脚本 `tools/_calc_drive.py` 可自动泵步+见 form 即写 rcpt。













## 沙盒计算器端到端：已验证链路与遗留缺陷（W4.09 期）













- **完整链路已跑通（结构）**：`sandbox.task.post CalculatorStart` → 字典捕获






  `[BSL] hit dsi=950528 solsi=917544 send=30` → `[RPL]` 应用 → 30 节点入业务图






  → `[ALOT]`/`[PDM]` 逐节点派发 → `ServiceFormSubmit` 产出 `forms/N.form`






  → 前端回执 `receipts/N.rcpt` → `ServiceFormReceipt` 消费 → `CalcParseExpr`






  → `CalcPostKeyedTask` 投递后续任务 → `MathUIntInit`/`MathUIntInitB` 捕获执行






  → `UIntFromStream`/`ConstantLoginUInt` → `MathUIntAdd`(UIntAdd) → `CalcResultForm`






  → 结果表单 `CalcResult/result/Answer` → `CalcDone`="Done"，`finished=True`。






- **沙盒泵相位**：`sandbox.step` 必须显式跑 `KRSPollingDrivenZeroAllotPDFunction`






  （业务图派单）与 `KRSPollingDrivenZeroReplaceFunction`（解法槽应用）——启发挂起






  带 0x100 标记被挂起链扩展跳过，正常引擎靠扩展出的相位节点跑它们。






- **完成闩停**：`SandboxBusinessLive(Eng)` 检查业务图 tractable/untractable 链头，






  两处闩停点（入口与泵内）都要查，否则注入的业务节点未完成即 `finished=true`。






- **陈旧捕获项自愈**：BCR/BKDom 语境项会出现"写入落地但读取恒为旧值"的






  陈旧快照（`crks`/`dmn ks` 地址恒定、`[BK] it=0 null-node` 重复）。修复：






  `BootstrapBuildKeyedSolutionFunction` 尾部在 `Range==0` 时**重扫实时挂起链**






  （`FirstPendingQuestionFlowMapFunction` + `SvcBSDMFindSLM` + settle + build），






  不依赖 BCR 通道；指纹 `[BK] heal-scan` / `[BK] heal-built`。






- **Map Range 尺寸陷阱**：往**已被签出预填**的 Range 槽写值时，`GetUIntElement(Range)=V`






  不更新 Size（保留占位字节数），下游读到错误尺寸。必须用






  `DbgMakeBytesE((const char*)&V, sizeof(V), Range)`（resize+copy）。






  已修 `UIntFromStreamFn`、`ConstantLoginUIntFn`。






- **占位初值**：`DbgCtxEnsureItem` 以"键名"作初值（`"InitResult\0"` 11B 等），






  `CalcWaitItem` 以 `Size==sizeof(unsigned int)` 判就绪可正确跳过占位。






- **遗留缺陷（未修）**：语境项**读取陈旧快照**——`InitResult` 等 Login 项即使收到






  正确 4B 写入（`[PUT] ksz=11 vsz=4`），后续叶子解析仍读回 11B 占位






  （`CopyElement InitResult→OperandA` 拷到占位 → `UIntAdd` 得 "0"）。






  对照：懒创建的 `NumVal`（未预注册）读写均新鲜。疑似 Login 项在部署/预注册时






  建立了不随 Put 更新的读快照；修复需在 EES 读路径或 LoginOut 构造处定位。






  表现：结果表单 `Answer` 恒为 "0"，链路其余部分正常。













- **占位覆盖守卫（已部署，低频）**：destruct 写回前若 Range 值 == 叶键名






  （占位签名）且槽内已有非占位新值，则丢弃本 PD 陈旧副本（`[RET] skip-placeholder`）。






  实测仅触发 1 次——说明占位覆盖不是主要成因，遗留缺陷仍未闭环。













## 诊断基建：构建"假成功"陷阱与沙盒副本（重要）













- **`getenv` 在本仓库直接编译失败**：项目把警告当错误，`getenv` 触发






  `error C4996`。若只在 ESM_Manage 里编译失败，`Service_Base` 仍会用**旧






  `ESM_Manage.lib`** 链接成功 → 表面"构建成功"、指纹却永不触发。






  验证方法：比对 `ESM_Manage/x64/Release/ESM_Manage.lib` 与






  `Service_Base/x64/Release/Service_Base.exe` 的 mtime；改 ESM 后必须






  重编 ESM_Manage **再**重编 Service_Base 才生效。诊断开关一律用






  `_dupenv_s` 封装的 `DiagPutOn()`/`EnvDiagOn()`，不要用 `getenv`。






- **沙盒有独立的 KRS 树**：daemon 的 CWD 是






  `前端网页/app/data/sandbox/dbg/x64/Release`，脚本/知识库走






  `../../KRS/...`（= `.../dbg/KRS/...`）。仓库根的






  `KRS/Data/KRS_Solution/*.lan|.pi` **不是**沙盒用的那份，改脚本必须同步






  到 `前端网页/app/data/sandbox/dbg/KRS/Data/KRS_Solution/`。






- **`ws.sol.archive` 的路径必须是相对路径**（相对 daemon CWD）；传绝对路径






  会以 `stage_lan` / `firstNodes=0 secondNodes=0` 静默失败。






- **`ws.sol.archive` 必须带 `kbFolder` + `kbOffset`**（`kbOffset != 0` 且低






  16 位为 0），否则 `context_not_mounted`。沙盒三库：`Math_KRS` 0x2A0000、






  `MathInit_KRS` 0xD0000、`Calc_KRS` 0xE0000（字典 SI = offset + 0x8100）。






- **原位重归档**：省略 `archiveSI` 会自动挑一个**空槽**，档案落到新 SI 而






  字典名映射不一定跟着改（实测第一次改、第二次不改）→ 改脚本后必须






  「删掉字典当前指向的档案根文件 → `ws.sol.archive(archiveSI=该SI)`」，






  档案与字典映射才一致。工具：`tools/_calc_archive_inplace.py`。













## 引擎层：EES 读写一致性（实测结论，推翻旧假设）













- 参数叶**读**走 `ReadElementEnvironmentSearcherFunction`（`EEReadElement`，






  非破坏性 `Range |= slot`）；**写**走 `PutElementEnvironmentSearcherFunction`






  （`EEPutElement`，`slot &= value`）。`GetElementEnvironmentSearcherFunction`






  （签出 `Range &= slot`）在业务链上**零调用**。






- 实测 `[EES] put/read` 序列证明：同一 SubEES（ssi=51）、同一键、同一






  `KeySpace` 指针，写入 4B 后紧接着的读取立刻返回 4B —— **EES 层读写是新鲜






  一致的**，不存在"写落地读陈旧"。之前"读陈旧"的判断是误诊。






- 指纹：`[EES] put/read ssi=%u k=<键名转义> vsz/outsz=%u vks/ks=%p`、






  `[EEP]/[EER] addr=%u env=%p order=%p oldsz/newsz/outsz=%u`。






  键格式化 `DbgFmtKey`（不可打印字节转 `\xNN`）；SuperIndex 键是二进制






  （`UIntToSuperIndexFunction` 编码，如 65280→`FE 01`、2752560→`28 FF 32`）。













## 计算器链路：跨解法传参必须用 String 型参数













- `.pi` 参数类型决定存取位置：`String <值>` 型参数按**名字**读写共享语境






  EES 项（`InitResult`/`NumVal` 即此类，可跨解法实例共享）；






  `SuperIndex <SI>` 型参数**不落在共享 EES**（实测 `OperandA/B/OperandResult`






  的 SI 键 `28 FF 32/33/34` 全程零读写）→ 跨解法传参完全断裂，






  `UIntAdd` 读到空值 → `Answer` 恒为 "0"。






- 已改：`MathUIntAdd.pi` / `CalcCompute.pi` 的 `OperandA/B/OperandResult`






  与 `CalcResultForm.pi` 的 `OpWatchSI`/`OperandResult` 全部改为






  `String <同名> Unlimited <Login|Common>`。改后 `OperandA/B/OperandResult`






  确实出现在共享 EES（`ssi=51`）。






- `CalcWaitItem` 轮询的是 `{0xFF00, ItemKey}` 项，`ItemKey` 必须传**项名**






  （String 型参数）；传 `SuperIndex` 会拿 SI 字节当键，永远等不到。













## 计算器链路：当前剩余缺陷













- `MathUIntInitB` 两次投递均正确（`[POST] name=MathUIntInitB solsi=852011`），






  但构建端两次都命中 `[BSL] hit dsi=884992 solsi=852008`（=MathUIntInit），






  `[INJ] mi=MathUIntInitB` 时有时无 → `InitResultB` 一直是 12B 占位 →






  `OperandB` 拷到占位 → 结果仍为 "0"。偶发（某次运行 852011 能构建成功）。






- 已排除：字典条目错（`sandbox.task.list` 显示 MathUIntInit=852008、






  MathUIntInitB=852011 各自独立）、投递端键名错（`[POST] name=` 指纹正确）、






  EES 读写不一致。






- 下一步：查 `BootstrapBuildKeyedSolutionFunction` 里 `MI` 的来源——怀疑






  一次捕获只消费挂起链上**第一条**匹配项，两个 `MathUIntInitB` 挂起被






  `MathUIntInit` 抢先，而 drain-redeploy 闩停后不再重试。






- 本轮又排除一项：`SandboxBusinessLive` 已加入「挂起链上仍有可匹配字典键的






  挂起即算活」（`DbgPendingDictHit` + 伪造 Env），`finished` 不再提前闩停，






  但 `MathUIntInitB` 挂起**仍未被构建**——说明瓶颈不在 finished 闩停，而在






  捕获/构建通道本身（`[INJ] mi=MathUIntInitB` 只出现 1 次、`[SCN]` 能看到该






  挂起、`[BSL]` 从不命中 852011）。下一步查 `DbgCatchScanCore` 的路由匹配






  （`[SCN] cmp r=%u misz=%u rsz=%u hit=%d`）为何对 852011 不命中。













## 本轮（续）：遗留缺陷已打通到"数值贯通"，剩重复构建竞态













### 已修复（本轮，均已构建验证）













1. **`MathUIntInitB` 从不被构建** → 构建端读到的 BCR 项是陈旧快照（MI 滞后






   一拍：`[BCR] mi=MathUIntInitB` 之后 `[BSL] hit solsi=852008`）。






   修复：`BootstrapBuildKeyedSolutionFunction` 尾部的**自愈重扫改为无条件执行**






   （原先只在 `Range==0` 触发）。实时扫挂起链 + `SvcBSDMFindSLM` + Settle 认领






   + 构建。修复后 `[BSL] hit dsi=884992 solsi=852011` 出现，`InitResultB` 拿到 4B。






2. **`Bootstrap_Base.exe` 链接失败（LNK2001 SvcBSDMFindSLM）** → 自愈段引用






   宿主函数。修复：改为**可注入函数指针**（`BootstrapSetBSDMFindSLM` +






   静态转发 `SvcBSDMFindSLM`），`ServiceSandboxInspireStartFunction` 里注入。






3. **heal 段重复构建**（Settle 对仍 Pending 的挂起恒返回 true）→ 加






   会话级 `HealDoneSet`（`std::set<unsigned int>`）去重，`inspire.start` 时






   `BootstrapResetHealDone()` 清空；BCR 通道成功构建后也插入该集合。






4. **`UIntAdd` 输出尺寸陷阱** → 输出槽被 Login 参数实例化预填占位（14B），






   `GetUIntElement(Range)=V` 不改 Size。修复：`Math_Base.cpp` 加






   `MathMakeUIntRange`（尺寸不符则 Zero+NewUInt），`UIntAddFunction` 调用它。






   修复后 `OperandResult` 从 14B 占位变 **4B 真值**。













### 已实测达成（一次完整运行）













`3+4=7` 全链路数值贯通：`InitResult=4B`、`InitResultB=4B`、`OperandA=4B`、






`OperandB=4B`、`OperandResult=4B`、`Answer="7"`，且只产出 1 个计算器表单






+ 1 个结果表单。













### 剩余缺陷：重复构建导致结果不稳定













- 同一运行里 `[BSL] hit dsi=950528 solsi=917544 send=30` 出现 **2 次**






  （CalculatorStart 建 2 次）→ CalcCompute 建 2~3 次 → **MathUIntInit 建 4 次**。






- 多个 MathUIntInit 实例**并发写同一共享语境槽**（`NumVal`/`InitResult`）






  → 值串掉，`Answer` 变成指针样的垃圾（如 `906133138`）。






- 已试过"BCR 通道也按地址去重"（`already-built`）：拦截过激（326 次），






  链路退化为 `Answer="0"`，**已回退**。






- 下一步方向：






  1. 查 `ServiceSandboxTaskPostFunction` / `BootstrapPostInspireQuestionFunction`






     的同键去重为何对 `CalculatorStart` 失效（应只留 1 个挂起）；






  2. 或让 `CalcPostKeyedTask` 投递前检查同键挂起是否已存在；






  3. 或在 `BootstrapBuildKeyedSolutionFunction` 里用"挂起地址 → 已构建"






     映射，但需与节点回收（地址复用）配合，不能简单永久去重。













### 工具













- `tools/_calc_archive_inplace.py`：按字典当前 SI 原位重归档（备份 .bak）。






- `tools/_calc_archive_all.py` / `_calc_rearchive.py`：批量归档（自动选槽，






  会改字典名映射，慎用）。






- `tools/_calc_compile_test.py`：`ws.sol.compile` 需 `kbFolder+kbOffset`。













## 计算器链路：数值贯通已达成（当前状态）













### 结果













`3+4=7` **已可复现**（多次运行中 2 次得到 `Answer="7"`，结果表单






`forms/N.form` 中 `Answer` 字段 = `"7\0"`）。













生效的改动组合（当前代码状态，勿再叠加去重）：






1. `BootstrapBuildKeyedSolutionFunction` 尾部自愈重扫**无条件执行**






   （实时扫挂起链 + `SvcBSDMFindSLM` + Settle 认领 + 构建）；






2. `SvcBSDMFindSLM` 改为宿主注入函数指针（`BootstrapSetBSDMFindSLM`），






   在 `ServiceSandboxInspireStartFunction` 注入；






3. `Math_Base.cpp` 的 `MathMakeUIntRange`（`UIntAddFunction` 用），






   修输出槽预填占位的尺寸陷阱；






4. `.pi` 里 `OperandA/B/OperandResult`/`OpWatchSI` 用 String 型。













### 已试但**回退**的方案（会造成退化，勿重复尝试）













- **heal 段按挂起地址去重**（`HealDoneSet`）：去重后 `Answer` 变成指针样






  垃圾值（`906133138`）——去重会掐掉"同一挂起需要被重建才能推进"的场景。






- **BCR 通道也按地址去重**（`already-built`）：拦截 326 次，链路退化






  `Answer="0"`、结果表单缺失。






- **构建成功后把挂起节点从 `QN_Pending` 改为 `QN_Processed`**：`settled-processed`






  5 次，但 `MathUIntInitB` 再也不会被 heal 补建（Settle 对非 Pending 返回






  Claimed=false），`Answer` 变垃圾值。






  结论：**挂起的消费必须由 `SolutionReplace` 的 `RemoveNode` 完成，不能在






  构建端提前改状态或永久去重。**













### 剩余不稳定项（已知、未修）













- `[BK] heal-built a=0 ok=1` 会出现 5 次（同一挂起地址被 heal 反复构建），






  `ServiceFormSubmit` INJ 15 次 → 会产出**重复的计算器表单**（`1.form`/`2.form`






  内容相同），偶发链路跑不完（无结果表单）。






- 根因是"挂起在 Replace 的 RemoveNode 生效前仍可被再次认领"。正确修法应






  在 `KRSPollingDrivenZeroReplaceFunction`/`RemoveQuestionFlowMapNodeFunction`






  侧确认 RemoveNode 是否真的执行，而不是在 `BootstrapBuildKeyedSolutionFunction`






  里打补丁（后者已验证会破坏链路）。






- 排查入口：`[RPL] res=1` 后该挂起地址是否从 pending 链消失（`[SCN] pend=`






  是否还在打印同一地址）。













## 计算器链路：不稳定项已修复（重复构建 / 连续投递卡死）













### 达成状态













同一 daemon 连续投递 5 次 `3+4`，**5/5 全部成功**，每次恰好






**1 个输入表单 + 1 个结果表单**，`Answer="7"`，无重复表单、无垃圾值：













```






run1: 1.form INPUT / 2.form RESULT Answer=7   (step 17 / 66)






run2..5: 3..10.form 同形                        (step 18 / 76)






POST 计数：每个任务恰好 1 次（5 run × 6 任务 = 30）






根挂起：30 个，每个任务 6 个，无重复






```













### 三个真正的根因与修法













1. **BCR 项里的 MI 是捕获时写入的浅绑定视图**，并发捕获轮次下被后续挂起






   覆写（滞后一拍）——按它匹配会构建出**上一个挂起的解法**（实测






   `MathUIntInit` 挂起被建成 `CalcCompute` 实例，于是 `CalcCompute` 执行两遍、






   `MathUIntInit` 重复投递）。修法：`BootstrapBuildKeyedSolutionFunction` 的






   路由匹配与字典回退一律改用**实时节点 MI**（`GetEleOrder(Node, MapInformation)`），






   不再读 `Item.BCR_MapInformation`。






2. **挂起在 RemoveNode 生效前可被再次认领**（每轮泵重建一次，产出多份同源






   解法并发写同一共享 EES 槽）。修法：构建端短期去重






   （`BootstrapHealBuiltNote/Hit`），三重条件缺一不可：






   - **节点实例指纹**（MI + `Node.KeySpace` + `Size` + 前驱序指针/尺寸）——






     纯地址或纯 MI 都不行：QFMap 地址会被新挂起复用，同 MI 会被误判成






     "已构建"而永久跳过（链路卡死）；






   - **活跃解法校验**（`BootstrapHasLiveSolutionFor`：SolutionManager 中存在






     RemoveNode 含该地址且状态非 `Solution_Complate` 的解法）——指针也可能






     被分配器复用，这一条是语义上的兜底；






   - **prune**（`BootstrapHealBuiltPrune`：地址不再出现在挂起链即清记录）+






     **heal-force 上限 12**（长期滞留的孤儿挂起强制重建一次，避免永久跳过）。






3. **捕获链实例耗尽后不再重臂**（`sandbox.step` 泵循环提前 `break`，且






   `sandbox.task.post` 只在 `WasEnd` 时重部署）——第一个任务跑完后捕获实例






   全部退出，后续投递的挂起无人认领（表现为：输入表单出了、回执也写了，






   但结果表单永远不出现）。修法：






   - `sandbox.task.post` **无条件**重部署一个捕获实例；






   - `sandbox.step` 在"本轮无推进（`PDZAllotSeq == Baseline`）且仍有可匹配






     字典的挂起"时也补部署一次（不再直接 `finished=true`）。













### 诊断指纹（低频保留）













`[BK] already-built a=` / `[BK] heal-skip a=` / `[BK] heal-force a= n=` /






`[RMV] n= a= ok=` / `[RMVF] a= del st=` / `[RMVF] a= skip=null|wait|range`。






`[RMV]`/`[RMVF]` 用于确认 RemoveNode 是否真的执行与删除成功






（`SolutionReplaceKRSQuestionFlowMapFunction` 的 RemoveNode 循环 →






`SafeRemoveQFMNode` → `RemoveQuestionFlowMapNodeFunction`）。













### 遗留缺陷（未修）：表达式参数化













现象：`3+4` → `7`（正确），但 `7+8` → `7`、`12+30` → `7`（应 15/42）。













**已排除**（本轮实证）：






- 回执解析正常：`[EES] put k=ExprStr vsz=3`（`"7+8"`）、`AStr vsz=2`（`"7"`）、






  `BStr vsz=2`（`"8"`）、`OpKeyS vsz=12` 全部落地且内容正确 ——






  `ServiceFormReceipt → ServiceOrderItem×3 → CalcParseExpr` 链路无误。






- 回执编码（是否 NUL 结尾）不影响：两种写法结果一致。













**真实断点**：`CalculatorStart.pi` 的 `AOutS/BOutS/OpOutS` 是






`SuperIndex 917520/521/522 … Login`，`CalcCompute.pi` 的 `AInS/BInS/OpInS`






是同 SI 的 `… Common`。SuperIndex 参数不落在按名读写的共享 EES，且






`Login` 侧是解法私有槽 → 跨解法传参断裂，`CalcCompute` 读到空/旧值






（残留的 `3`/`4` 让 `3+4` 看起来正常，换表达式即暴露）。













**修复方案（脚本层，待归档环境可用后实施）**：






把 `CalcCompute.pi` 的 `AInS/BInS/OpInS` 换成按名 String 参数直接读






`CalculatorStart` 已写出的 `AStr/BStr/OpKeyS`（这三个 String 项在 EES 里






已验证有正确值），并同步 `.lan` 节点引用；或在 `.lan` 里加 3 个






`CopyElement AStr→AInS / BStr→BInS / OpKeyS→OpInS` 搬运节点。













**当前阻塞**：对 `KRS/Calc_KRS` 的解法重归档一律报






`compile_failed / error=stage_lan`（`CalculatorStart` 与 `CalcCompute` 都是，






**即使脚本内容完全回退到原样也失败**）——说明不是脚本内容问题，而是






`Calc_KRS` 段的归档环境/槽状态已损坏（多次重归档 + 一个重复的






`CalcCompute` 条目 SI 917547 与 917545 并存）。













**恢复经验（重要）**：`ws.sol.archive` 会先删档案根文件（`<SI>.txt`），






编译失败后不会重建 —— 每次尝试前必须备份 `KRS/Calc_KRS/917544.txt`






`917545.txt`，失败后立即 `cp *.txt.bak *.txt` 恢复，否则






`CalculatorStart` 直接无档案、链路完全不出表单。






`tools/_calc_archive_expr.py` 即按此流程（备份 → 删 → 归档），但失败时需手工回滚。













下一步建议：清理重复的 `CalcCompute` 字典条目（917547）并重建






`Calc_KRS` 段（或用 `ws.sol.archive` 自动选新槽 + 同步字典名映射），






确认能对任意解法成功归档后，再实施上面的参数改造。













## Calculator 端到端闭环（参数化 + 连续多轮稳定，已达成）













**结论**：`3+4=7`、`7+8=15`、`12+30=42`、`9+1=10`、`5+5=10`、






`100+200=300`、`42+58=100` 在同一 daemon 连续 8 轮全部正确，每轮恰好






1 个输入表单 + 1 个结果表单、每任务恰好 1 次 POST、`heal-built=0`






（无重复构建）。干净重启后 5/5 仍全对。













### 1. 归档 `stage_lan` 失败的真因 = 脚本 BOM（不是环境损坏）













`CalculatorStart.lan/.pi`、`CalcCompute.lan/.pi` 曾被写成 **UTF-8 BOM**；






`FstreamConstructSolutionLanguageExplainManagerMapFunction` 把 BOM 当垃圾字符






（daemon stdout 的编译转储里可见 `��{`）→ 编译失败，`ws.sol.archive` 报






`stage_lan`。**回退内容但保留 BOM 一样失败**，所以曾被误判为"归档环境损坏"。






修法：脚本一律 `efbbbf` 开头即删 + CRLF→LF。校验：













```






head -c 3 <脚本> | xxd -p     # 必须是 7b0a09 / 45.. 而不是 efbbbf






```













（能正常归档的 `MathUInt*`/`CalcResultForm` 都是无 BOM 的。）













### 2. `.lan` 编译的两个隐性约束（都曾静默失败）













- **块首节点的 Domain 不能写裸名**：`CopyElement\nTitleExpr\nInitResult\nTractable`






  编译失败；改成 `CopyElement\n( TitleExpr )\nInitResult\nTractable` 即通过。






- **后图节点数 33 起编译失败**（32 成功、33 失败）：节点表 `SLPD_PageSize=16`，






  跨到第 3 页即失败（分页扩展缺陷）。给 `CalculatorStart` 加节点会撞上，






  所以"每轮清零"放在节点少的 `CalcCompute`（7 节点）。













### 3. heal 段把地址读成 0（功能性 bug，非探针）













`BootstrapBuildKeyedSolutionFunction` 自愈段里 `GetEleOrder(SPair,0) |= SAddr`






是**移动语义**（掏空 `SAddr`），之后所有 `GetUIntElement(SAddr)` 读到 0 →






`heal-skip a=0` 把每个新挂起都误判"已构建"、`heal-built a=0` 用地址 0 构建。






修法：循环开头 `unsigned int CurAddr = GetUIntElement(SAddr);` 全程用 `CurAddr`；






Settle/Build 用独立 `SCurU`（每次 `NewUIntElementFunction` 重建，因为






`SettleDomain[2] |=` 也会把它移空）。修好后每轮 6 个解法都能被构建。













### 4. `CalcWaitItem` 的两个坑（曾让结果恒为旧值 / 恒为 0）













- **完成条件只是"项尺寸==4"**：第 2 轮起 `InitResult`/`InitResultB`/






  `OperandResult` 已是上轮的 4B 值 → 等待立即通过 → 拷到**上轮操作数**






  （`7+8` 用上轮 `3+4` 得 7）。修法：`CalcCompute` 后图首三节点






  `CopyElement (InitKeyS/InitKeySB/ResultKeyS) → InitResult/InitResultB/OperandResult`






  每轮把结果槽重置为非 4B 占位，等待才真正等本轮写入。






- **嵌套泵在 PD 内联执行期间推不动被投递任务** → 等待必然超时（清零后暴露，






  结果恒 0）。**根本修法：改成全链式 post，取消所有阻塞等待**：






  `CalculatorStart → CalcCompute → MathUIntInit → MathUIntInitB → MathUIntAdd → CalcResultForm`，






  每个解法在写完自己那步后 `CalcPostKeyedTask` 投下一步；`CalcResultForm`






  的 `CalcWaitItem` 此时立即命中（`OperandResult` 已 4B）。






  超时上限也从 5000ms 放宽到 30000ms（`ServiceEngine.cpp` CalcWaitItemFn）。













### 5. 新增 Common 参数不生效，必须 `Login`













给 `MathUIntInitB` 加 `AddKeyS String MathUIntAdd Unlimited Common` 后，






尾部 `CalcPostKeyedTask ( Engine AddKeyS )` **永不派发**（对照实验：把该节点






Domain 换成已存在的 `InitKeySB` 立刻执行）。改成 `... Unlimited Login` 后






正常。新增语境参数一律用 `Login`。













### 6. 档案优先于源脚本：改脚本必须原位重归档 + 重启 daemon













`[BSL] hit ... send=N` 的 N 来自**档案**（`SolutionArchiveReadFromFolder`），






不是源文件。只改 `.lan/.pi` 而不归档，运行行为不变（曾据此误判"参数化无效"）。






归档用 `tools/_calc_arch.py <解法名...>`（备份 `<SI>.txt` → 删 → 






`ws.sol.archive(archiveSI=字典SI, kbFolder, kbOffset)`），各解法的库与段基：













| 解法 | 库 | 段基 |






| --- | --- | --- |






| CalculatorStart / CalcCompute / CalcResultForm | `KRS/Calc_KRS` | `0x0E0000` |






| MathUIntInit / MathUIntInitB | `KRS/MathInit_KRS` | `0x0D0000` |






| MathUIntAdd | `KRS/Math_KRS` | `0x2A0000` |













改脚本要**同时更新仓库副本与沙盒副本**（`KRS/Data/KRS_Solution/` 与






`前端网页/app/data/sandbox/dbg/KRS/Data/KRS_Solution/`），归档后**重启 daemon**。













### 7. 回归工具













`tools/_calc_verify.py <表达式...>`：注册全部 6 个任务键 → 逐轮清空交换目录 →






投递 → 泵步 → 自动写回执 → 解析结果表单，输出 `表达式 -> Answer=.. inputs/results`。






判定 `OK` 需 `Answer` 等于真实和且 `inputs=results=1`。













## 工作区脚本调试（sandbox.load/step）修复













- **布局**：`问题/输出` 底部面板 `.ide-bottom` 从 `.ide-editor[data-tab="script"]`






  内移到 `.ide-main`（`#ide-editors` 与 `#ide-status` 之间）——跨标签常驻，






  调试覆盖层展开时仍可见。`Workbench.showBottom` 在写入时自动展开收起态。






- **workbench.js 隐性 bug**：`show()` 收起分支曾写成 `11746('.ide-act')`






  （把数字当函数调）——点已激活活动图标折叠侧边栏即抛 TypeError。已改回 `$$`。






- **调试出错根因（MathAdd 案例）**：`sandbox.load` 走"Login 不初始化"标准——






  `ClearSandboxLoginVarContents` 在初始化轮后把 Login 参数项内容写空。叶绑定






  `EEGet` 对空项返回空元素→构造代码照抛→节点在






  `KRSPollingDrivenZeroRecursionActive` 内被静默标记 QN_Success→Processed→






  `RemoveQuestionFlowMapNode` 回收，引擎空转不收敛。**已删除该调用+函数**：






  Login 字面量保留为初值（`RestoreSandboxVarInit`/`CaptureSandboxVarInit`






  已处理旧结果回写）。






- **参数语义**：Common 参数项键=字面量本身（自键常量，`OperandA UInt 6` 的






  叶是 `{ctxSI=FE01, key=uint6}`）；`InitSandboxCommonVars.IsCommonVar` 只物化






  `String` 型且不出现于 Map 树的参数。**输入字面量必须声明 `Login`**（部署期






  SolutionLoginOut 物化 `{字面量→字面量}` 项）；`MathCase_UIntAdd.pi` 曾错用






  `Common`，已对齐其他案例改 `Login`。






- 验证：dbg 沙盒 `sandbox.load(name=_debug_draft)`+`sandbox.step`——






  `MathCase_UIntAdd` OperandA=6/OperandB=7→Result1=13；ChainAddMul (6+7)*5→65；






  ParallelDivMod 17/5→商3余2；ServiceCalc 正常 finished。此前全部案例在 load 后






  空转（业务节点部署即被回收，只剩引擎内务节点轮转）。













## 节点状态标准修订：启发性节点 Pending → Untractable【已被期六新标准取代】













> **历史记录，勿再遵循**：本节是 Pending 引入 0x100 过滤**之前**的权宜约定——






> 当时普通 Pending 会被捕获链无差别消费，`.lan` 禁写 Pending 是防止






> "部署→再捕获"自旋的唯一手段。期六起挂起链已分






> `QN_Pending|QN_Inspire(0x100)`（投递占位符，捕获唯一对象）与普通






> `QN_Pending`（部署产物，不被捕获）两层，现行标准见上方






> 「状态词新标准与挂起链语义」节：前置图头/占位节点写 `Pending`，






> 工作入口写 `Tractable`，有前置写 `Untractable`/`TraUntractable`。






> 下方仅保留当时的迁移与验证记录。













- 当时的标准：`.lan` 启发性节点一律 `Untractable`，`Pending` 仅保留给






  运行期投递节点；已改全部 84 个 `.lan` 并重归档 Calculator 链。






- 当时验证：`_calc_verify.py` → `3+4=7 / 7+8=15 / 12+30=42`，`inputs=1






  results=1`。






- skills 当时已按旧约定修订，期六已再次按新标准改写（`Pending` 恢复为






  合法入口态，0x100 捕获契约写入 §1/§4/§5/§7）。













## 知识库单文件持久化 + 打包瘦身（W4.11）













- 库落盘两形态：`<SI>.txt` 逐文件 / `merged.txt` 单文件（记录 = `E{SI}` + `[u32对数][{质性,质料}×n]`，






  对象体与单文件格式逐字节同构）。登记项 Relative 指 `merged.txt` + DictSI 非空即合并库。






- **加载**：合并库挂载只读 `merged.txt`（`CoreKRSMountKRSMerged` 逐记录登录语境）；散文件对挂载不可见。






- **归档读**：`SolutionArchiveReadFromFolder` 是 `<SI>.txt` 优先、`merged.txt` 兜底——合并库中归档照常可读；






  `ws.sol.archive`/seed 写侧仍直写 `<SI>.txt`（最新数据），由定期再合并（`kbase.merge` 或 `tools/krs_fold_si.py`）回收。






- **合并**：daemon `kbase.merge {entry}` 按 ISID 收集语境对象写 `merged.txt` 并只删 ISID 覆盖的数字文件






  （边车如 `524335.txt` 路由表保留）。已合并项跳过——残留散文件用 `tools/krs_fold_si.py` 离线回叠：






  同 SI 冲突取较新者、同段孤儿回叠、段外残留删除、直读边车（Service 524288-524293/524335、






  Assist 720897/720899、Context 589824-589829）保留为文件。






- **KRS_Base 不能合并**：引导代码 `BootstrapKRSLoadTest`/`Intentionality_Manager` 按 `<si>.txt` 逐文件直读，无 merged 通道。






- 现状：49 个登记库全部 merged=1；每库仅剩 merged.txt + 手册.md/_version.txt/边车；内核库逐文件保留 221 个。






- ServiceDaemon 新增 merged 感知助手（`SvcWsMergedScan/SvcWsMergedSISet/SvcWsLibHasObject/






  SvcWsLibReadObject/SvcWsMergedRecordRaw`），改造点：`ws.sol.list`/`ws.sol.pack`/`ws.sol.archive` 槽位、






  `SvcWsArchiveName`/`SvcWsArchiveObjects`/`SvcWsIsidFromFile`/ISID restore 读、`kb.create`/`kb.register`/






  `kbase.dirs`/`kb.type.info` 的段占用与 MinSI 扫描——此前一律按 `*.txt` 文件名枚举，merged 库上漏判。






- 备份：合并前快照 `tools/_backup/krs_merge_20261109/`（199M，可删）。






- 打包：`tools/package-service.ps1` webapp 已排除 `data/sandbox`（运行期重建 ~1.3G）、cpp/tools/验收截图






  （未进复制列表）、`*.log`/pid/port。`data/` 仅 dm-manifest.json 等运行期输入。






- 结果：`dist/Q_A_Service_W4.11` = 677 文件 / 101M（W4.10 为 5045 文件 / 754M）；包内 daemon 49/49 挂载，






  `ws.sol.list` 对 Calc/Math/Filter merged 库正常枚举档案。













## 脚本调试界面修订 + 空叶归还根因修复（W4.11 后）













- **调试视图布局**：新增 `← 返回`（`#dbg-back`）于下一步左侧（`.dbg-sep`






  20px 间隔），行为=`Workbench.selectTab('script')`+派发 `qa-debug-exit`






  （注销注册语境项）；`#debug-root` 补 `flex:1`——此前无 `flex:1`，






  内容多高它就多高，输出区下方留白而非沉底。






- **空叶归还根因（释放结果不显示垃圾→空）**：`PDOccupyHeld` 的






  `Element Flag` 未初始化 bool 即传给 `GetOccupyElementEnvironmentSearcher`






  ——SubEES `GetOccupy` 直写 `GetBoolElement(Range)`（`*(bool*)KeySpace`






  裸写），空元素必 AV→SEH 吞掉→`Held` 恒 false→**所有空 Range 叶






  一律 `[RET] skip-unheld` 跳过 relieve+put**。`ReleaseElement`/产空 map






  的语境项因此保留 `{悬空指针,size}` 旧记录→变量面板显示随机字节。






  修复：`PDOccupyHeld` 先 `NewBoolElementFunction` 再 GetOccupy——占用






  叶空结果正确 relieve+put 空元素（项→`{null,0}`），未占用叶仍跳过






  （门控语义保留）。指纹由 `skip-unheld` 变 `relieve rsz=0 → [PUT] vsz=0`。






  同步收益：占用标记此前跳过后**永远滞留 true**，现已正常归还。






- **空写回的语义边界**：`Put` 存空元素而非删记录；此后读该项得空→






  下游 `leaf get` 空→construct 抛→有界重试→Wait（如 ServiceCalc 的






  `CopyElement RoundVal`——`ServiceOrderItem` 合法产空，旧行为靠






  陈旧字面量蒙混，新行为暴露真实空值）。占位符防覆盖守卫不受影响。






- **前端"已完成"跨快照追踪**：`NewUIntElement` 等首批节点在 load






  初始化轮即派单（`wait`）、首个 step 前完成摘除——`allotted`（seq≤






  基线）与 qflow（已移除）都捕不到，旧逻辑回退显示 `.lan` 声明的






  `Tractable` 初态。新增 `dbg.doneAddr`：相邻快照间活动态节点






  （wait/tractable/pending/untractable/success/processed）自 QFM 摘除






  → 槽位记完成 → `renderDbgFlow` 在 qflow/execSet 之后判 `doneAddr`






  → 显示"已完成"。变量空数据显示"（空）"（区别于未转储）。






- 验证：`MathCase_UIntAdd` 沙盒 load+4 step：6+7=13、6-7=0xFFFFFFFF，






  ReleaseElement 后 Result1/Result2 `sz=0 addr=0`（此前为随机字节），






  `finished=True`。






## 全部解决方案视图：指向边发现 + 结构一致性校验 + 蓝系着色（W4.13）













- **指向边发现放宽**：`listSolutionGraphs` 后置图占位节点状态域由仅






  `Pending` 扩为 `{Pending, Untractable}`——全部 25 个静态占位（T 系列）






  均为 `Untractable` 声明，原逻辑一条启发边都发现不了；现产出 13 条边






  （T1/T3–T16 → MathUIntInit）。`Pending` 后置图节点仅剩 poster 的






  `BootstrapInspireTask` 投递模板（图1为空，不参与被指向匹配）。






- **结构一致性校验 `checkMatch`（kernel-adapter.js）**：每条边校验






  被指向方前置图（graphs[0]）与发起方后置图（graphs[1:]）匹配部分






  诱导子图同构——映射名一致、参数结构一致（只看数量不看名）、两侧






  状态都须 ∈ {Pending,Untractable}（不要求相等）、图1内部边一一对应。






  分级诊断：无对应节点 / 状态越界 / 边结构不对应；边附






  `check:{ok,problems,matched}`，自指附 `selfRefCheck`。






- **着色**：`Pending`→深蓝 #2b63d9、`Untractable`→浅蓝 #9fd4ff






  （flow-draw.js / solution-overview.js 同步）；`stateKey()` 归一 .lan






  大写声明态到小写键（顺带修复 .lan 源图节点全灰的既有 bug）。






- **渲染**：失配边红色虚线 + ⚠标签，悬停显示首条失配原因；失配自指






  环红虚线；框标题 ⚠N 计数；stat 行追加「· N 处结构不符」。






- **实测**：100 方案 13 边全 ok；4 个服务方案自指检出真实违例






  （图1 CopyElement Pending ↔ 后置图 Tractable 抢包首节点，状态越界）。






- **打包**：`dist/Q_A_Service_W4.13` + zip（5.2MB）；按"留最新 3"






  规则清理 W4.10，现余 W4.11/W4.12/W4.13。













## 前端修复（期七：调试输出沉底 + 系统调试字典自愈）













- **调试输出移出覆盖层**：`#ide-debug-out` 作为 .ide-main 底部常驻面板






  （`.ide-bottom` 同槽位，150px 通栏），`:has(#ws-debug)` CSS 联动显隐；






  输出窗底边紧贴页面底部，.dbg-main 流图/变量拿回被吃掉的高度。






- **系统调试「字典无可用任务」**：BSDM 字典是 inspire.start 装入的内存






  结构——daemon 换代（warm respawn）后 st.started 陈旧为真导致列表恒空。






  sys-debug.js：refreshTasks 空列表即幂等重跑 inspireStart 再取；






  autoStart 经 inspect 的 pid 对账 daemon 代数，每次进标签都执行。






- **Calc_KRS 字典递交验证正常**：dict 950528 含 CalculatorStart/CalcCompute/






  CalcResultForm×2；全库 28 任务键（Math 20 + MathInit 4 + Calc 4）；






  task.post CalculatorStart 冒烟全链通过（捕获→字典匹配→替换→执行）。






- **打包 W4.14**：dist/Q_A_Service_W4.14 + zip（5.2MB）；按「留最新 3」






  清理 W4.11，现余 W4.12/W4.13/W4.14。注：package-service.ps1 不自增






  版本号，须显式 -PkgName Q_A_Service_W4.NN。






### 期七续：Calc/MathInit 库汉化与重复登记清理













- **重复登记根因**：`KRS/KRS_Base/65558.txt` 登记字典中 `Calc_KRS`






  有 3 条字节相同的 KRIR 记录（SI 66137/66138/66139）——`assist.kb.create`






  →`CoreKRSRegisterServiceFunction` 无按名幂等检查，重复建库即重复登记，






  启动时同一文件夹被挂载 3 次（context 48/49/50）。已离线去重保留 66139






  （`DbgAttachLibGuarded` 常量所引），四处拷贝同改：仓库 + dev 沙盒 +






  dist W4.14 主/沙盒。备份 `tools/_backup/KRS_Base_pre_calcdedup/`。






- **汉化补齐**：`showstream_fill.py --only` 在线补名——Calc_KRS 348、






  MathInit_KRS 288 个 ShowStream；`krs_manual_gen.py --lib` 生成






  《意向性对象手册.md》（Calc 445 行/MathInit 373 行，unnamed=0）。






- **遗留冗余**：Calc 三解法在 MathInit_KRS 内还有一套档案（852012-14），






  Calc_KRS 内 CalcResultForm 档案重复（917546/917548）——均未被字典






  登记消费，属无害冗余，清理需另行确认。






- 注意：showstream 写入走仓库根 daemon（已重启于 x64/Release）；






  沙盒/dist 拷贝的 merged.txt 仍是旧数据，下次打包/沙盒重建刷新。






### 期七续二：Calc 重复解法/档案清理













- **重复解法**：`kb.obj.remove` 删 `CalcResultForm` 重复 SIM 条目 917548






  （仓库+沙盒）与 MathInit_KRS 内 3 个错位 Calc SIM（852012-14，仅仓库有）。






  沙盒再删槽文件 917548.txt → `sandbox.inspire.start` 经






  `DbgAttachLibGuarded` 全量重建 SMIMD → `task.list` 27 条，






  Calc dict 950528 剩 3 个唯一条目。






- **重复档案**：dup 档案物化子图用 `kbase.object` si-refs BFS 精确切分






  （`reach(917802) − ∪reach(合法根 917952/917967/917982)` = 15 对象






  917792-917806，无共享）→ 仓库+沙盒 `kb.obj.remove` 全删 + 沙盒槽文件






  清理；`.bak` 归档备份文件同步清除。






- **遗留**：MathInit 内 stray 档案物化部件未能无歧义定位（300 候选与






  合法 init 档案部件混杂，已删对象 refs 不可考）——惰性孤儿、不挂






  字典、不影响匹配，暂不盲删。






- 手册已重生成对齐（Calc 429 / MathInit 370 对象，删除项入「已注销」区）。






  dist W4.14 包内仍是清理前数据，下次打包刷新。






- **打包 W4.15**：dist/Q_A_Service_W4.15 + zip（5.2MB）；含 Calc 去重






  （登记 1 条/对象 429）、MathInit stray 清理、两库手册、sys-debug






  字典自愈、调试输出沉底面板、dbg-back 返回钮。剪 W4.12，






  现余 W4.13/W4.14/W4.15。













## 期八：merged.txt 截断事故与逐文件恢复（W4.16）













- **事故**：`KRS/Calc_KRS` 与 `KRS/MathInit_KRS` 的 merged.txt 被覆写为 420B 空桩






  （仅 6 个基础对象），W4.15 包随坏。`Form_KRS` 420B 为正常（本就 6 对象）。






- **恢复**：从 dev 沙盒逐文件副本（post-dedup 完好态）克隆全量对象到






  仓库 / dist W4.15+ / dist 沙盒三处：Calc 528、MathInit 424、Math 762。






- **关键坑**：`BootstrapAttachInspireSolutions` 的 `HasArchiveRoot` 只探测






  `<si>.txt` 逐文件字节（不回落 merged）——merged-only 库永远 attach 不到档案。






  这就是 Math 任务在 merged 布局沙盒中缺席的原因。






- **mock 陷阱**：3789 上的 dev server 为 mock 模式不加载插件，sandbox.* 全不通，






  前端恒显「字典无可用任务」；工作前端必须走 service 模式（W4.16 :3790）。






- **app.js `wsView`**：切视图时显式 hidden `ws-plugin`/`ws-doc`——否则残留层






  flex:1 占位挤掉调试三栏高度，并露出其工具栏「← 返回」按钮（用户截图现象）。






- **验证**：W4.15 沙盒 inspireStart → taskList 27 条（Calc 3 + Math/MathInit 24），






  taskPost CalculatorStart → step → solution=CalculatorStart 全链路通。













## 期九：数学库重建事故根因与按手册一一对应重建













- **干扰实查**：非数学库 merged.txt 与 W4.14 字节一致未污染；污染集中在三数学库






  的克隆散文件——混入沙盒运行时物化对象（字典条目/部署语境/UMS 注册物）。






- **Math 两代档案**：Gen-A(2752512-2765，缺 UIntMul/Div/Mod/Pow/IntAdd 的残缺旧代，






  为 01:32 merged 收录的 ISID 覆盖集)与 Gen-B(2752845-3178，完整 18 运算，手册记载)






  混存 → attach 探到两代重复档案。规范集 = Gen-B。






- **克隆体槽引用腐化**：dev 沙盒逐文件对象的槽被运行时重指向运行时物化 SI






  （如 917544→918057），规范体源只能是 W4.14 merged（445/373 自洽像）。






- **merged 截断元凶坐实**：`CoreKRSBuildMergedRecords` 按 ISID 区间收集对象；






  Calc/MathInit 的 ISID(base+3)只覆盖 [base,+36] → 任何 kb.obj.put 写回都把






  merged 重写成 6 对象桩（15:07 事故即此机理）。修复：扩 ISID 区间至






  [917504,917986]/[851968,852375]。






- **Math 档案根不在 ISID**（手册亦不列）：2753051/2753083-2753163 根文件须以






  <si>.txt 存在供 HasArchiveRoot 探测；MathUIntAdd 根 2753067 从未存在，按兄弟






  根同构补建（ShowStream+SIM→InfoSI 2753078）。






- **现状**：Calc 429 / MathInit 370 / Math 340（332+7根+2753067）逐文件+merged






  双写，与手册一一对应；Math 手册已过期（Gen-B 之后新增根），下次手册重生成






  对齐。W4.16 沙盒验证：task.list=25、CalculatorStart 投递→step 全通。






- **遗留**：`HasArchiveRoot` 仍只探 <si>.txt——数学库必须保留逐文件散件；






  其余 49 库维持 merged-only。写回截断已随 ISID 扩域根治，但任何新入库对象






  若越过 ISID 端点仍会被写回丢弃——扩 ISID 区间或修写回收集口径是长期项。













## 期十：W4.17 打包













- `tools/package-service.ps1 -PkgName Q_A_Service_W4.17` → `dist/Q_A_Service_W4.17/`






  + `Q_A_Service_W4.17-20261109-1641.zip`（5.5MB）；按"留最新 3"剪掉 W4.14，






  现余 W4.15/W4.16/W4.17。






- 包内容验证：Calc 429 / MathInit 370 / Math 340 逐文件 + merged（check 工具






  sorted、元素全消耗、min/max 与 ISID 区间一致）；MathUIntAdd 根 2753067 在包；






  前端 wsView 兄弟层收起、sys-debug 空表重试、dbg-back 均在包。













## 期十一：沙盒常量缺失 + 回执格式修复；MathUIntAdd 末跳残留













- **手册对齐**：`krs_manual_gen.py`（SVC_EXCHANGE_DIR 指向 W4.16 主 daemon 交换目录，






  其挂载库与仓库同源）重生成三手册——Calc 429 / MathInit 370 / Math 340，






  MathUIntAdd 根 2753067 已收录。






- **沙盒 SI 常量缺失（已修）**：`sandbox.inspire.start` 路径不经






  `ServiceEnginePrepareFunction`，0xFF00 语境缺全部 SI 键常量——






  `.pi SuperIndex 164195`（WaitMs）解析为空 → `ServiceFormReceipt` 判定






  `Size!=4` → TimeoutMs=0 → 回执节点单扫即返回，CalculatorStart 链在






  FormSubmit 后必死。修复：`ServiceEngine.cpp` 新增 `DbgCtxPutSIConst`/






  `Str`/`UInt`/`Bool`（PutSvcItem 同语义的 probe→Login→Put），在






  `ServiceSandboxInspireStartFunction` 的 DbgCtxEnsureItem 块后注册






  164170-164196 全表 + 65280 自指项。SvcDir "..\..\KRS\Service_Exchange"






  相对沙盒 CWD 解析正确。






- **回执格式契约（已修前端）**：`CalculatorStart.lan` 按






  `pkg[1]→val, val[1]→{label,val}, [1]→text` 取表达式——回执 val 必须是






  字段包 `{name{3},{label{3},value{3}}}`；form-bridge 原写裸字符串 →






  ExprStr 恒空。已改 `plugins/form-bridge/main.js` submit 取 pending 表单






  字段名/标签构造字段包；同步 dist W4.16/W4.17。






- **链路实测进展**：嵌套回执下 relay 打通五跳——






  917544 CalculatorStart →（表单+回执+解析）→ 917545 CalcCompute →






  852008 MathUIntInit → 852011 MathUIntInitB → 2753067 MathUIntAdd，






  全部经重建档案 BSL 命中部署。






- **残留（引擎层）**：MathUIntAdd 代的 `UIntAdd` 节点 PD 构造 put-back






  （SI 叶 2752560/61/62 签出后归还 = 域校验失败回退），`CalcPostKeyedTask`






  未入 → CalcResultForm 从不投递 → 无结果表单。与期三"父挂起无参数可继承






  →叶未绑定→域不满足"同一族；另有 `[PDL] unbound-leaf mi=CalcPostKeyedTask






  l1null=1`（AddKeyS 签出空窗，重试机制可恢复）与一次 `[FATAL] 0xC0000005`






  后 ENGWATCH 重建。键控挂起的参数继承（SpecPair/SMPP）需引擎层继续定位。






- **打包状态**：W4.17 目录已含新 exe + form-bridge，但 zip 早于本改动——






  链路验证后需重打 W4.18。






## 调试视图与案例常量判定（期十三）



- **坑（已修）**：兄弟视图收起代码最初写在 `if (!dbg.ready)` 里——只在首次初始化执行。

  调试视图已初始化过、之后再打开文档/插件视图，兄弟视图会以 flex:1 占位，把三栏

  挤到半高并在底部透出它们的「← 返回」工具栏按钮。现改为 `ensureDebug` 每次调用

  都收起 `ws-plugin`/`ws-doc`/`ws-flow`，并加 CSS 兜底

  `#ws-overlay:has(#ws-debug:not([hidden])) > #ws-plugin/#ws-doc { display:none }`。

- **工具栏**：保留「← 返回」在「下一步」左侧（返回 = 回到脚本标签），底部不再有游离返回按钮。

- **常量语义（关键）**：常量 = 状态 `Common` 且未被前置流图指明（不限类型），

  部署期物化初值；`Login` 参数**只注册不初始化**——原注释写了"载入后清空"但代码没实现，

  导致 Login 参数被 SolutionLoginOut 的字面值常量初始化。新增 `ClearSandboxLoginValues`：

  load 泵完四相位后、`CaptureSandboxVarInit` 前把 Login 项值写成空元素（项保留，Occupy 仍命中）。

- 验证（W4.20 包内实测）：`sandbox.load cases/MathCase_UIntAdd` →

  OperandA=6 / OperandB=7（Common 常量），Result1/Result2 空（Login 未初始化）；

- **释放可见性（期十四）**：`ReleaseElement` 释放后叶值变空，而 null 写回被 `skip-null-put` 跳过，
  语境项保留已释放的悬空指针 → 变量面板读到野值，永远看不到"完全释放"。
  修复：put-back 对 `Held.MI=="ReleaseElement"` 放行空值写回（语境项归零）。
- **Login 槽占位**：把 Login 项置成"真空"会让 `NewUIntElement` 等 Range 叶签出失败
  （`[PDL] unbound-leaf` → 整图停摆）。故 Login 占位用**空序对**（非空可签出），
  `DumpSandboxVars` 把"两子皆空的有序对"渲染为未初始化（size=0/data 空）。
- 验证（W4.21 包内实测，cases/MathCase_UIntAdd）：
  load → Result1/2 空、OperandA=6/OperandB=7；step1 → 13/0；step2 → 13/0xFFFFFFFF；
  step3 → 空（完全释放，快照可见）。
  步进 Result1=13（6+7）、Result2=0xFFFFFFFF（UIntSub 下溢）。






- **调试视图界面**：移除工具栏「← 返回」按钮（退出调试 = 点编辑器标签，与




  app.js 注释一致）；`ensureDebug` 进入时强制收起覆盖层兄弟视图




  （`ws-plugin`/`ws-doc`/`ws-flow`）——残留兄弟视图以 flex:1 占位会挤掉三栏




  高度、并在底部透出自己的工具栏按钮。三栏（节点列表/流图/变量）随




  `#debug-root(flex:1)→.dbg-main(flex:1)` 撑到输出面板顶部。




- **常量判定修正**：`InitSandboxCommonVars.IsCommonVar` 原带




  `BIType==String_Type` 限制，把 UInt/Bool 常量输入排除在外。现按标准：




  **状态 Common 且未被前置流图指明（名字不在 SL_FirstMap 规格树）**，




  不限类型——UInt 常量（数学案例操作数）同样物化初值进语境项。




  Login 态仍只由部署注册（`CollectSandboxLoginKeys` 记录键），不物化常量。




- **案例参数表重排**（`KRS/Data/KRS_Solution/cases/*.pi`）：常量输入




  （操作数/类型串/标签串/EmptyElement）一律 `Common`；被图节点写入的槽




  （Range 位：结果/中间量/Pair*/DbgOut）一律 `Login`。四案例：




  UIntAdd / ChainAddMul / ParallelDivMod / ServiceCalc。




- **验证**：`sandbox.load {name:"cases/MathCase_UIntAdd"}` 后




  OperandA=UInt6、OperandB=UInt7 为 Common 常量物化（si 键形态），




  Result1/Result2 为 Login 占位（"Result1"/"Result2"）；步进




  Result1=13（6+7）、Result2=0xFFFFFFFF（UIntSub 下溢）。




  ChainAddMul 全链 MidSum=13→OperandResult=65。




- 已同步：exe 到仓库 x64 + W4.16 沙盒 + dev 沙盒；`ide-panels.js` 到




  dist W4.15/16/17；`.pi` 到 dev 沙盒与三个 dist 包（含沙盒 dbg 副本）。




- 打包脚本加固（`tools/package-service.ps1`）：前端源优先取 `前端网页`（回退：


  首个含 `app\server\server.js` 的目录，跳过 dist）；zip 前做内容校验——


  前端关键脚本/exe/案例 .pi 与源 MD5 不一致即抛错。背景事故：W4.16/W4.17 的


  zip 早于前端修复（目录已同步但 zip 未重建），误当成"包未生效"。


- 最终包 `Q_A_Service_W4.19`（校验 OK），现余 W4.17/18/19；W4.16 目录因运行中


  daemon 占用 exe 未能剪除，`stop-all` 后可再清。


- 打包：`Q_A_Service_W4.18`（含新 exe、无 dbg-back 的前端、Common 常量参数表），



  按「留最新 3」剪掉 W4.15，现余 W4.16/17/18。



- **注意**：同一交换目录出现重复沙盒 daemon（dev 沙盒 ×2、W4.16 沙盒 ×2、



  W4.17 沙盒 ×1）会互相抢 `.req`，是「偶发停应答」的高概率成因——



  换包前先 `scripts\stop-all.cmd` 再 `start-all.cmd`。


- **端口固定 3789（期十五）**：`start-all.cmd` 先 `stop-all` 清场（pid 文件 +
  node `server/server.js` 命令行 + 3789..3809 监听者三路全杀），再 `PORT=3789`
  严格绑定——端口被占即报错不开浏览器，不再顺延到 3790+ 打开旧页面；
  换端口先 `set PORT=xxxx` 再跑脚本。








## 引擎层：计算器全链路贯通（期十二）











- **MathUIntAdd 末跳修复**：字典里 MathUIntAdd 键绑定的旧档案（根 2753067）是





  CalcPostKeyedTask 节点加入之前的编译产物，后置图仅 1 节点 → 永远不发





  CalcResultForm。按现行 .lan/.pi `ws.sol.archive` 重归档（新根 2752552，后置图





  2 节点 UIntAdd+CalcPostKeyedTask），删旧档 2753067-2753082 并重建 merged。





- **回执格式契约修正**：`DecodeInto` 把每个元素包成 `{tag,content}` 序偶，





  脚本 `ServiceOrderItem[x,1]` 逐跳取 content。CalculatorStart 的 4 跳解包





  要求回执 = `Order[seq{2}, val{3,用户文本}]`（裸流）；上一轮误改为嵌套





  字段包 `{name,{label,value}}` 使 ExprStr 落到序上 → CalcStreamStr 取字节





  → 解析失败 → 操作数恒 0。已还原 form-bridge 为裸流格式（与文件头注释





  契约一致），同步 dist W4.15/16/17。





- **值探针**：`[RET] put-back` 追加 `v=` 前 8 字节值转储





  （PollingDriven_Base.cpp），定位 0 值链实证：





  ExprStr=序→Parsed空→InitSource=00→OperandA/B=0→Result=0。





- **端到端验证**：`post CalculatorStart` → 1.form 输入表单 → 回执 "3+4" →





  CalcParseExpr 解析 → CalcCompute→MathUIntInit→MathUIntInitB→MathUIntAdd





  （全部 keyed 捕获+archive 部署）→ UIntAdd 3+4=7 写 OperandResult →





  CalcResultForm → 2.form `CalcResult/Answer=7`。





- **遗留**：沙盒 daemon 偶发停应答（requests 积压后自愈/被重启）仍在；





  CalculatorStart 挂起曾被重复捕获产生重复输入表单（本轮未复现，继续观察）；





  T11-T13 等 5 跳解包脚本与 4 跳 CalculatorStart 的回执格式不一致，属脚本层





  契约不统一——回执生产侧只有一份格式，业务脚本须按 `{seq,流}` 契约对齐；





  W4.17 zip 早于本轮 exe/插件改动，验证稳定后重打 W4.18。


















## Calc/MathInit 知识库单文件化收尾 + 持久化规则（期十五）













- **现状厘清**：Calc_KRS(entry 66139)/MathInit_KRS(entry 66136) 早在 W4.11 已






  merged=1 登记（相对地址→merged.txt），但库目录残留全部 <SI>.txt 散文件——






  按读路径「散文件优先、merged 兜底」，残留文件是遮蔽 merged 记录的陈旧影子。






- **本次操作**：逐条比对 merged 记录与散文件（Calc 429/429、MathInit 370/370






  SI 全覆盖且记录体逐字节一致）后，删除两库全部数字 .txt，保留 merged.txt /






  _version.txt / 意向性对象手册.md。同步删除 8 处副本（dev 沙盒 + dist






  W4.19/20/21 的 KRS 与 webapp 沙盒各一份）。备份 tools/_backup/pre_merge_20261109/。






- **验证**：冷重启 daemon → kbase.dirs mounted=1 merged=1、对象数 429/370 精确；






  ws.sol.list 枚举 CalculatorStart/CalcCompute/CalcResultForm 与






  MathUIntInit/IntInit/DoubleInit/UIntInitB 正常；sandbox.task.register






  archive=917544 → code:1（SLM 经 SolutionArchiveReadFromFolder→ReadMergedRecord






  从 merged.txt 物化成功）。






- **规则固化**：plugin-development SKILL.md 新增 §3.20「merged.txt 单文件合并






  模式（第一优先级）」——新建库第一优先级走合并单文件；§3.1 落盘约定加交叉






  引用。要点：ws.sol.archive/seed 直写侧仍会产 <SI>.txt（最新数据），残留散






  文件须先核对 merged 一致性/更新再删，定期 kbase.merge 或 krs_fold_si.py 回收。






- **排查旁证**：dev 沙盒 task.post 报 sandbox_task_failed（SvcRearmDeployFresh






  段异常）+一次 FATAL 0xC0000005@BuildKeyedSolution s5——恢复 .txt 后同样复现，






  确认与单文件化无关，属期六/期十一记录的引擎层既有竞态。













- **期十五补**：Math_KRS(entry 66055) 同法完成单文件化——merged 340/340






  全覆盖且逐字节一致，删除 8 处副本散文件（dev 沙盒副本残留 2 个 .txt.bak






  边车保留）。冷重启验证 mounted objects=340，ws.sol.list 枚举






  MathUIntAdd(2752552)/MathAttachInspire 正常；math.attach 返回 0 属启动






  已挂接的正常计数。备份同目录 Math_KRS/。













- **期十五补2（包体积分析）**：dist 包目录「占用空间≈5×大小」根因 =






  D: exFAT 128KB 分配单元 × 包内 ~1100 个 <4K 小文件（KRS_Base 220×2、






  KRS_Solution 脚本 200×2 等）；webapp/app/data/sandbox 为运行期 warmDbg






  播种产物（zip 内不含）。优化已落地：package-service.ps1 zip 前清运行期






  残留（exchange 请求/sandbox/port/pid/*.log）+ 输出小文件统计行；






  完整成因与分层方案写入 .devin/rules/packaging.md，plugin-development






  §3.20 补簇浪费交叉引用。

## 期十六：系统调试「字典无可用任务」根因与计算器全链路打通

- **症状**：前端系统调试下拉恒显示「（字典无可用任务）」；`sandbox.task.list`
  报 `task_list_failed`（首次）或抛 AV 被派发层 /EHa 吞成失败。
- **根因一（merged-only 库挂接不到档案）**：`BootstrapAttachInspireSolutionsFunction`
  的 `HasArchiveRoot` 只 `fopen(<SI>.txt)`，文件不存在即 false——三数学库
  单文件化后所有档案槽位被跳过，SMIMD 恒空。修复：加 merged.txt 兜底——
  懒解析记录索引（`E{SI}+E{u32对数}+逐序偶`，记录体与 `<si>.txt` 逐字节同构），
  按 SI 定位对象体后做同样的 `SA_SolutionInformationManager` 字节扫描。
  实测 `[NLB] attach 66136 -> 1 / 66139 -> 1`，task.list 25 键（Math 18 +
  MathInit 4 + Calc 3，与 W4.16 基线一致）。
- **根因二（Common 常量播种覆盖固定语境项）**：`DbgInspireLoop.pi` 的
  `Engine SuperIndex 2 / BSDM SuperIndex 1 / ACM SuperIndex 3` 三参数是
  **部署期绑定**的 0xFF00 固定项（KRSPDZSI/DictionariesManagerSI/
  AddressCreaterSI），却因「Common + 不在前置图」被 `InitSandboxCommonVars`
  当常量播种——其"初值"就是键元素自身，Put 把语境本体覆盖成键字节
  （`[CVM] nm=BSDM ksz=1 k=01 bsdm=0` 指纹），BSDM 项变 Size=0 悬空元素，
  随后 task.list 读参数槽 AV、task.post/step 各种异常同源。
  修复：`InitSandboxCommonVars` 新增 `IsReservedCtxKey`，SI 1/2/3 一律排除。
- **诊断手段（保留，QA_DIAG=1 门控）**：`[TLS] s1..s3`（task.list 分段）、
  `[BST] pre-attach/post-*/pre-return`（inspire.start 各阶段 BSDM 项健康）、
  `[CVM] nm=.. ksz=.. k=..`（Common 播种逐项 BSDM 健康）。
- **端到端回归（tools/calc_e2e_run.py）**：
  ```
  post CalculatorStart → code=1
  step×17 → 1.form (Calculator/expr) → 回执 "3+4"
  → CalcParseExpr → CalcCompute → MathUIntInit/B → MathUIntAdd
  → CalcPostKeyedTask(CalcResultForm) → step×79 → 2.form Answer=7
  ```
  连续三轮 3+4=7 / 5+6=11 / 12+30=42 全部通过；前端路径
  （`POST /api/v1/plugins/sandbox/command {inspireStart,taskList,taskPost,step}`）
  同样返回 25 键并产出 1.form。
- **构建注意**：`SolutionBootstrap.cpp` 同时编进 `Bootstrap_Lib`（Service_Base
  链接）与 `Bootstrap_Base.exe`——改它必须重建 **Bootstrap_Lib →
  Bootstrap_Base → Service_Base** 三者，只建 Service_Base 会链接旧 obj。
- **部署**：新 exe 已同步仓库 x64/Release、webapp 沙盒 dbg、dist W4.20/21/22
  （含各自 webapp 沙盒布局）。

## 期十七：表单通道重构（插件面板 → 核心弹窗）与 Form_KRS 重写

- **目标**：表单不再由 `form-bridge` 插件管理，改为核心前端直接弹窗，填写后
  直接提交后端；同时重写表单相关知识库功能与解法契约。
- **服务端（新）**：`app/server/forms.js` 托管表单通道——扫描主交换目录与全部
  沙盒交换目录，解析 QFRM（kind 推断：显式第三子元素优先，缺省「带值=result /
  有字段=input / 无字段=confirm」），提供 `list/submit/cancel/dismiss` 与
  `incoming` 事件。`server.js` 新增 `GET /api/v1/forms`、
  `POST /api/v1/forms/{submit,cancel,dismiss}`、`GET /api/v1/forms/events`（SSE）。
- **前端（新）**：`app/web/js/form-modal.js` 全局弹窗——SSE 订阅 + 2s 轮询兜底，
  新表单直接弹出（输入框自动聚焦、回车提交、Esc 取消），队列化多表单；
  结果表单只读 + 「关闭」（不写回执）。样式见 `style.css` 的 `.fm-*`。
- **插件下线**：`app/plugins/form-bridge` 移到 `tools/_deprecated/`，dist 三包
  同步删除；`/api/v1/plugins` 清单已无该插件。
- **取消语义**：取消/确认写**空值回执**，内核立即结束等待（不再挂等 5 分钟）。
- **解法契约（真实缺陷修复）**：`ServiceFormReceipt` 原本按目录取**第一条**回执，
  多表单/乱序时会吞掉别的表单回执。现支持可选 `Domain[2] = seq`，只消费同 seq
  回执，其它原样保留；`CalculatorStart.lan` 的参数改为
  `( SvcDir WaitMs SeqF )` 并已原位重归档（SI 917544 不变，25 键 task.list 正常）。
- **原位重归档要点（merged-only 库）**：`ws.sol.archive` 拒绝已存在对象的 SI
  （`archive_si_unavailable`）。做法：先 `tools/krs_merged_edit.py drop <lib> <si>`
  从 merged.txt 删根记录 → 归档（写 `<SI>.txt` 散件，根 ArchSI + 数据从
  `ISIOffset+48` 起，跳过档案槽段，不会覆盖邻居解法根）→
  `krs_merged_edit.py fold <lib>` 折回 merged 并删散件。
  `krs_merged_edit.py` 的 SI 编解码必须是 **bijective-256**（`si_dec/si_enc`），
  按大端直读会读错段。
- **Form_KRS 重写**：由 6 个前言对象扩为 22 个（+16 功能对象）——表单概念/通道/
  种类（input·result·confirm）/字段/回执语义（submit·cancel·dismiss）/序号/
  弹窗通道/服务接口/内核原语（提交·回执），声明式构建
  `tools/form_kb_spec.json`（`python -X utf8 tools/epi_lib.py tools/form_kb_spec.json`
  幂等）。手册已生成（`--docs` 读取 doc 槽 786466 作为描述，见下）。
- **手册生成器增强**：`krs_manual_gen.py` 新增 `--docs`——为 `--lib` 指定库的
  命名对象读取 doc 质性 786466 并优先用作描述（未指定 `--lib` 时全库抓取会退化为
  数千次对象读取，慎用）。
- **验证**：`tools/calc_e2e_http.py "3+4"`（HTTP 表单通道版）→ 输入表单提交 →
  `Answer=7`；9+1=10 复测通过；前端 `/js/form-modal.js` 200、`/api/v1/forms` 200、
  插件清单无 form-bridge。
- **注意**：`kb.obj.remove` 实测会连带丢同段相邻对象（本次删空的 786542 时
  786543「表单序号」一并消失）——删对象后必须重跑 `kbase.objects` 核对，
  必要时重建（本次重建为 786548）。

## 期十八：`sandbox.step` 超时（表单长轮询阻塞泵）与重复链治理

- **症状**：系统调试投递 CalculatorStart 后，前端报
  `service timeout: sandbox.step (seq=…)`，此前刚提交过输入表单（如 1+1）。
- **根因一（泵内阻塞等待）**：`ServiceFormReceipt` 是**阻塞长轮询**
  （`WaitMs` 原为 300000），而 `sandbox.step` 是同步泵——表单写出后，
  下一次 step 会卡在回执节点里，前端 15s 超时即报错；daemon 日志停在
  `[MAP] FormReceipt enter`。
- **根因二（重复链）**：调试捕获链会把同一 CalculatorStart 挂起重复捕获
  （实测一次投递产生 ~26 条链），每条链都会 `ServiceFormSubmit` 一个输入
  表单；旧实现「取目录第一条回执」让先到的链吞掉回执，其余链空等 5 分钟。
- **修复（本期落地）**：
  1. `ServiceFormReceipt`：保留长轮询，但把等待常量 **164195: 300000 → 60000**；
     沙盒插件 `sandbox.step` 客户端超时 **15s → 75s**（> 等待常量），
     等待表单不再被误报为失败。
  2. 回执**幂等重放**：消费时把 `<seq>.rcpt` 改名为 `<seq>.rcpt.done`（不再删除）；
     同 seq 的重复链读到 `.done` 时**重放同一份回执**，得到一致结果，
     不再空算成 0。
  3. `ServiceFormSubmit` **同名去重**：同标题已有未回执表单 → 复用其 seq
     （不再堆表单）；同标题**最近 3 秒内已答** → 复用该 seq 重放
     （收敛同一次投递被重复捕获出的链，避免回执一答完就新建下一个输入表单）。
- **验证**：dev 沙盒与 W4.24 包（:3790）各跑 `1+1` → 输入表单 → 提交 →
  结果表单 `Answer=2`；`tools/calc_e2e_http.py` 退出码 0。
- **已知残留**：重复捕获链仍存在（引擎层捕获-替换行为），因此等待表单期间
  偶有单次 step 阻塞到 60s 上限（现在只表现为「慢」而非失败）；根治需在
  捕获端按任务键做「在飞抑制」（`DbgCatchScanCore` 目前只有代际门控
  `DbgCatchGenLive`），列为后续项。
- **注意**：`.rcpt.done` 会留在 receipts/ 目录（用于重放与去重判定），
  清理运行期残留时应连同 `.rcpt.done` 一起清。

## 在飞信号量门控（期十九：链尾释放闭环 + 三个硬坑）

用户需求：同一任务键的启发链**在飞期间不得重复抛出**——筛选节点检测信号量、
抛链置忙、**链尾解法节点置闲**。已端到端闭环（沙盒 `1+1=2`、`5+6=11`、
6 acquire / 6 release、在飞重复投递被 `catch-skip busy` 抑制、释放后可立即再投）。

**机制（已落地）**
- 引擎：`BsSemTable`（`{Count,Tick}` + 180s 看门狗）在 `SolutionBootstrap.cpp`；
  `BootstrapInspireSemGateSet/On`、`Busy/Acquire/Release/ResetAll`。
- 捕获筛选：`DbgCatchScanCore` 命中路由/字典键后 `Busy` → `catch-skip busy`，
  挂起占位保留待后轮；门控仅 `sandbox.inspire.start` 开启（主流水线不变）。
- 抛链置忙：`BootstrapBuildKeyedSolutionFunction` 三条路径（路由/字典兜底/自愈直扫）
  认领前原子 `Acquire`；认领失败/已构建/构建失败均释放。
- 链尾置闲：25 个任务解法的 `BootstrapSemRelease` 节点（**倒数第二**，
  在 `CopyElement Done→<Done>` 之前），`[SEM] release-node` + `[SEM] release key=`
  成对出现即闭环。

**三个硬坑（都踩过，务必记住）**

1. **Common 参数叶子按【键值】取项**：`.pi` 里 `Common` 参数的 DomainTree 叶子键是
   **参数值**（不是参数名）。PD 构造期用它在语境 `0xFF00` 里 Get 项；项不存在 →
   构造抛异常 → 重试 8 次耗尽 → 节点**滞留 Wait（僵尸）**，map 体永不执行
   （`BootstrapSemRelease` 曾因此零日志）。验证手法：`QA_DIAG=1` 看
   `[PDM] enter mi=... → construct-throw-element` 与 `[PDD] ctx-subEES` 键表。
   **修复**：引擎在捕获命中时**幂等播种**该项（`SeedInspireSemKeyItem`，
   `ServiceEngine.cpp`，键=值=任务键字节）；解法侧 `SemK<任务名>` 保持 `Common`。
2. **不要把 SemK 改 `Login`**：Login 项按初始值建项，值=任务键会与既有同名项
   冲突，部署 loginout 中途失败 → 后续 Login 项（如 `TitlePkg`）全不建 →
   链首 `ServicePack` 构造失败 → 整链不跑（实测表单永不出现）。
3. **归档必须组内降序**：`ws.sol.archive` 把根写 `archiveSI`、数据从 `maxSI+1`
   连续写 ~22 个 SI。相邻 root（如 Calc 917544/545/546、MathInit 852008-011）
   若**升序**归档，先写解法的数据会盖掉后一个解法的**根对象**（实测冲掉
   CalculatorStart 的 loginout 字典 → 同坑 2 的现象）。工具：`tools/_sem_rearchive_all.py`
   （按组降序 + drop/fold）。

**诊断可见性**
- web 服务 spawn daemon 用 `stdio:'ignore'`，**stderr 全丢**；`[SEM]` 已镜像到
  `svc_engine_crash.log`（`BsSemLog`/`SvcSemLog`）。该日志**跨运行累积**——
  排查前先删（需先停 daemon，否则文件被占）。
- 判闭环只看 `[SEM] acquire` / `[SEM] release key=` 计数是否相等；
  `stale-reset` 出现说明链异常未释放（看门狗兜底，非正常路径）。

**沙盒状态污染**
- 反复 `exit/inspire.start` + 多 daemon 竞争后，`sandbox.task.post` 的名称→MI
  映射会错位（投 `CalculatorStart` 建出 `MI=CalcResultForm` 的挂起节点），
  表现为「表单永远不出现」。**恢复**：用干净布局重建沙盒 `KRS`
  （实测以包内 W4.24 沙盒布局为基线最稳），并确保同一交换目录**只有一个 daemon**。

**验证配方**
```
python tools/_sem_rearchive_all.py            # 组内降序重归档 25 解法
# 重启沙盒 daemon -> sandbox.inspire.start -> post CalculatorStart
python tools/calc_e2e_run.py "1+1"            # 退出码 0，Answer=2
grep -c "\[SEM\] acquire" svc_engine_crash.log   # 与 release key= 计数相等
```

## 系统调试步进语义重构（期二十：只跟踪投递任务链）

**需求**：系统调试的步进应与脚本语言调试同构——只关注**投递任务对应的问答流图**，
以及由该任务中启发性问题**启发抛出的新问答流图**；参数快照也只显示这些流图涉及的参数。

**实现（沙盒引擎）**
- `SolutionBootstrap.cpp` 新增调试作用域表（`BootstrapDbgScope*`）：
  - `Keys`：投递键集合（`sandbox.task.post` 登记，`inspire.start` 复位）；
  - `Builds`：每次构建记录 `{key, [start,end), params[]}`——BK 三处构建点
    （路由/字典兜底/自愈直扫）用 `BsDbgQfmEnd()` 取构建前后 `QFM_End` 得到新增节点区间，
    并从 SLM 参数表收集参数名。
- `ServiceEngine.cpp` 新增 `DbgScopeCollect`（不动点）：
  1. 键在作用域的构建区间内节点；2. `MI ∈ Keys` 的挂起占位；3. 前驱全在作用域内的节点。
  看到新挂起即把其 `MI` 加入 `Keys` → **启发抛出的新链自动纳入**。
- `FillSandboxQMap` 把允许地址序作为 `Domain[1]` 传给 `ServiceInspectQFlowFunction`；
  该函数按地址过滤**节点/边/前驱**（空序 = 全图，`inspect.*` 等旧调用行为不变）。
- `DumpSandboxVars` 增加名称过滤：只输出作用域内构建的参数名 + 键名。

**实测（dbg 沙盒）**
```
post CalculatorStart → step: 22 节点 / 2 参数（无 KRSPollingDrivenZero* 机件、无陈旧链）
链路推进中节点随完成回收（39→23→14→11），启发链（MathUIntInit 的 ConstantLoginUInt）自动出现
calc_e2e_run.py "5+6" → Answer=11（功能未回归）
```

**注意**
- 作用域为空（未投递任何任务）时 `qflow/vars` 为空——这是预期；前端调试页应先投递任务。
- `BootstrapBuildKeyedSolution` 等构建机件可能因前驱关系短暂进入作用域（可接受）。
- 作用域按 **`inspire.start` 生命周期**累积；要换任务观察请 `exit` + `inspire.start`。

## 系统调试三修复（期二十一）

- **qflow 过滤落点**：作用域过滤必须接 `FillSandboxQMap`（Range[6]=业务 QuestionMap），不是 `FillSandboxSnap`（Range[5]=RecursionMap 机件图）——两者地址空间不同。`sandbox.load` 部署区间要 `BootstrapDbgScopeNoteBuild` 登记（脚本调试兼容）。`DbgScopeCollect` 排除 `KRSPollingDrivenZero*`/捕获链/自举机件名。
- **结果表单关不掉**：`form-modal.js` 的 `onSubmit` 置 `btn.disabled` 后 `render()` 不复位——重开须显式 `disabled=false`。
- **步进卡顿**：PD 内联执行（`NewAndActiveThreadFunction`）使等待节点（ServiceFormReceipt≤60s/CalcWaitItem≤30s）在 step 线程同步阻塞并持 `gSandboxStepMtx`+QFM。修复=异步派发（`SandboxAllotAsync` 工作线程+busy）+等待让位（`SvcSandboxWaitYield` 释放 QFM 最内层，`gInSandboxAllot` 线程本地判定）+`gSandboxWaitAbort` 中止。`[RET]` 指纹改常驻 FILE*（原每叶 fopen/fclose 是热点）。残留：深层嵌套只让一层、偶发单步 ~30s。

## 机件图 AllotPD 内联派发修复（期二十二：60s 卡顿真因）

- **根因**：业务派单有**两条路径**——step 泵的 `SandboxAllotAsync`（工作线程）与机件图内 MI=`KRSPollingDrivenZeroAllotPD` 的机件节点。`KRSPollingDrivenZeroRecursionActiveFunction` 泵机件图时把该节点内联跑在 **step 请求线程**上，等待型 PD（ServiceFormReceipt 60s）同步烧满超时，持 `gSandboxStepMtx`+QFM → 全部 op 超时（实测 step=60109ms、ping 连超 5s）。**异步化某路径时必须 grep 该函数的全部调用者（含经机件图节点的间接调用）。**
- **修复**：`thread_local PDZInSandboxStepPump`（KRS_PollingDrivenZero.cpp）+ step 泵 RAII 置位；`RecursionActive` 遇 `ActiveFn==KRSPollingDrivenZeroAllotPDFunction` 且标志置位时跳过执行体（节点仍走 Wait→Success）。非沙盒/工作线程（CalcWaitItem 嵌套泵）不受影响。
- **伴随修复（提前闩停回归）**：异步派发后等待 PD 在飞、本轮无新派单时，尾部 `!ReDeployed→gSandboxStepFinished=true` 会在表单等待窗口锁死会话；补 `QuestionFlowExecInFlight!=0` 时不闩停。
- **注意**：`QuestionFlowExecInFlight` 仅在 `ThreadFunctionFunction` 节点体执行期计数（构造期不计）——凡依赖它做 finished/早退判定的，先确认目标阶段的实际取值。
- **验证**：19+ 连续 step 全 ≤205ms，ping 全程不超时；calc_e2e_run "3+4"=7 无卡顿（输入表单 step11、结果表单 step211）。
- **残留**：`sandbox.load` 初始化泵仍同步调用 `AllotPDFunction`（初始化需派单物化，载入含等待节点的 .lan 会阻塞）；CalcWaitItem 嵌套泵内若派到等待型 PD，让位只弹一层递归锁仍堵 step（当前流程未观测到该组合）。


## 遗留问题攻坚（期二十三：链冻死三修法 + 洪峰门控）

- **重试时间窗**：PD 构造失败重试由 8 次计数改为 **90s 时间窗 + 512 次保险丝**——占用竞争窗口可长达等待型 PD 整段超时（60s），计数上限必耗尽致节点僵死 Wait、链冻结。`PDRetryMap` 值改 `{Count, FirstMs}`。
- **闩停守卫**：step 泵尾 `PDZAllotSeq==Baseline` 闩停须同时满足 `InFlight==0 && !SandboxBusinessLive`——worker busy/PD 间隙期 InF 可为 0 而 Tractable 仍在，单看 InF 会提前锁存 finished 冻死链。
- **load 泵异步化**：`sandbox.load` 初始化泵同步 `AllotPDFunction` 会把 load 堵到等待节点超时（60s）——改 `SandboxAllotAsync` + 1.5s 有界排空（Login 物化照常），并同步置 `PDZInSandboxStepPump`（机件 AllotPD 不内联）。
- **洪峰门控**：`[RMVF]`（每节点移除 2 行）接 `QN_DiagOn()` 于 `QuestionNode_Base.cpp`——此前占 daemon_err 85%，曾冲 717MB。
- **文件坑**：`QuestionNode_Base.cpp`/`KRS_PollingDrivenZero.cpp` 的 C 字符串内嵌真实换行字节（非 
 转义）且混用 CRLF/LF——字节级编辑必须按实际字节锚定；exec heredoc 会折叠 `\`。
- **验证**：dbg e2e 5+6=11 全程通过（265 步无卡顿），包/dbg 的偶发链冻死修复。
## 系统调试追踪语义修正（期二十四：空作用域不再回退全图）

- **根因**：`ServiceInspectQFlowFunction` 把 `Domain[1]` 空序解释为"无过滤"→空作用域回退全图；`FillSandboxVars` 同名集合为空时传 nullptr →变量全量。未投递/链回收后恒空作用域→用户看到的就是全图全变量。
- **语义定版**（对齐脚本调试）：`Domain[1]` 槽存在即过滤开启，**空序=空集=什么都不显示**；缺省该槽才回退全图（inspect 旧路径兼容）。vars 同理，调试会话内过滤常开。
- **变更点**：`Service.cpp` inspect 作用域判定；`DbgScopeFillIDom` 空集也写空序；`FillSandboxVars` 恒传名集；`DumpSandboxVars` 过滤开启时空名行也跳过；`BsDbgScopeBuilds` 封顶 128 防陈旧区间误命中复用槽位。
- **验证**：未投递 qnodes=0/vars=0；投递后纯业务链随执行收缩；干净 e2e 3+4=7。
- **运维**：沙盒 daemon 必须 `--sandbox --daemon`（少 `--sandbox` 则 `sandbox.*` 全 `unknown_op`）；`svc.py` 请求为二进制包，勿手写 JSON .req。

## 系统调试链式流图（期二十五：按任务链出图替代整图过滤）

- **语义**（对齐脚本调试）：qflow 输出 `chains:[{key,state,nodes,edges}]`——投递任务被捕获构建时每条链一图；挂起占位单节点 pending 链；无存活节点的链（执行完回收）从渲染剔除；地址归属最后覆盖它的构建（防槽位复用误命中）。
- **实现**：`ServiceSandboxChainFlowFunction`（Service.cpp，Domain={Engine视图,KeysOrd,BuildsOrd}）；`FillSandboxQMap` 组装作用域记录调用之；`BsDbgScopeBuilds` 封顶 128；varnames 只取存活链参数；前端 `sys-debug.js` 用 `qflow.chains` 每链一带渲染，`flow-draw.js` 标签取 `gr.label`。
- **兼容**：`qflow.nodes/edges` 仍输出合并视图；`ServiceInspectQFlowFunction` 原语义不变（inspect 旧调用全图）。


## 引擎层修复（期二十六：SEH 持锁泄漏死锁 + 调试快照恒赋值）

- **死锁根因**：`__except` 吞 AV 不做 C++ 展开 → `lock_guard<recursive_mutex>`
  析构跳过 → QFM 锁深度永久泄漏（零 CPU、请求堆积）。`QuestionNode_Base.h`
  提供 `QuestionFlowMapDrainSelf()`（`_Mtx_internal_imp_t` 读 `_Thread_id/_Count`
  排干本线程残余深度），已注入全部 SEH 边界（SandboxPhaseSafe/op 派发/引擎
  驱动/各扫描守卫，幂等）。
- **前端**：`sys-debug.js` step 的 `st.qflow`/`st.vars` 恒赋值（缺省→空），
  旧帧不再残留；`sandbox.vars` 与 step 同口径作用域过滤。
- **daemon 启动清理**：`PurgeExchangeDir` 覆盖 `forms/*.form` 与 `receipts/*`
  （跨会话幽灵表单曾致新链吃到陈旧 .rcpt）。
- **构建**：改 `QuestionNode_Base.h` 需全量重建（unity include 链）；
  `_Mtx_internal_imp_t` 依赖 MSVC STL 内部布局（`_Thread_id`/`_Count`），
  升级 STL 版本时需复核。


## 调试链渲染（期二十七：全图骨架 + SLM 全参数绑定）

- **渲染语义**：链=构建时全图骨架（`BsDbgScopeSnapNodes` 于 NoteBuild 即时
  快照 {Addr,MI,Ante}），存活节点显示实时态、已回收=`done`"已完成"、
  链无存活节点剔除——不再是"当前存活节点快照"，而是该解决方案的完整
  问答流图上做步进。
- **vars**：`gDbgScopeVarBind`=存活链 SLM 参数行全量绑定
  （ctx=0xFF00，项键=SLPD_BaseInformation 深拷贝），优先于 spec 种子绑定——
  CalculatorStart 显示 42 个参数（`Engine`~`SemRelCalculatorStart`）。
- **守卫铁律**：采集/快照类新代码一律 `__declspec(noinline) __try/__except`
  （带析构对象的函数内禁 __try→拆守卫函数），逐行再套行级守卫——
  `DeepCopyElement(SLPD_BaseInformation)` 在个别行上会 AV，不守卫则
  AV 上抛击穿 BK 调用方、信号量泄漏致链夭折。
- **marshal**：`BootstrapDbgScopeBuildRec` 跨 TU 经 Domain 序元素传递
  （Service.cpp 无 Bootstrap 头）——build 行 4 槽 {key,start,end,nodesOrd}。

## 沙盒系统调试（期二十八补充）

- 调试链渲染 = 投递父节点（pending→done 链头）+ 构建时快照骨架（存活实时态/回收 done）+ 子任务递归链；`BootstrapDbgScopeNoteBuild` 收 `Solution_AddNode` 地址表，槽位复用构建不再丢记录。
- `CalcWaitItem` 键双形态（见 problem-solving 案例011）；`CalcResultForm.pi` 的 `OpWatchSI` 已改 `Login`（字面量键约定），但运行库走 BSDM 字典→旧档案 SI，须 `ws.sol.archive` 原位同 SI 重归档或 daemon 代码层双形态兼容（已做）。

## 启发性节点串联（期二十九/三十一修订）

- `.lan` 图2 `Untractable` 节点 = 声明式启发占位符：部署为 `QN_Untractable|QN_Inspire`
  （**先落不可行链**，`SolutionFactorySecoundNodeStateConstruct` 改写），
  `BackPushQuestionFlowMap` 在全部图内前驱 `Processed/Success/Zero` 后晋升为
  `QN_Pending|QN_Inspire`（晋升写状态**必须保 0x100**——`BackPush` 两处
  `SetQuestionNodeState` 已改 `| (old & ~0x7)`），再由捕获-构建-替换原地展开为
  以节点名为键的子任务链；尾部不再声明即链终止。
- **前驱门控（期三十一，修 9+6=垃圾值竞态）**：早期版本部署即 `Pending|Inspire`
  直挂挂起链 → 前驱 `CopyElement` 写共享项**之前**就被捕获替换，子链读到 Login
  初值=键叶（SI 编码如 `'DP8S'`=`UIntToSuperIndex(917520)`——**勿误诊为引用叶**）。
  现走 BackPush 原生前驱门控；`DbgCatchScanCore` 与 BuildKeyed heal-scan 另补同款
  ante 落定检查作纵深防御（投递占位符无前驱直接放行）。
- CalculatorStart 案例已改为启发串联：Start→CalcCompute→MathUIntInit→MathUIntInitB→
  MathUIntAdd→CalcResultForm（9+6=15 端到端验证）；原 `CalcPostKeyedTask` 命令式
  投递仍兼容。
- 改 .lan/.pi 后须原位重归档（BSDM 字典按 SolSI 解析，`task.register` 不改字典）。

## 系统调试渲染：完成链保留与替换点可视化（期三十）

- `BootstrapDbgScopeNodeSnap.Flags` 记录构建时 `MapActiveState` 全值（含 `QN_Inspire` 0x100），IDom 节点行 4 槽透传；
- `ServiceSandboxChainFlowFunction`：`LiveCnt==0` 不剔除，发 `state='done'` 链（空骨架补占位节点 `0xFF000000+bi`）；含 live 启发节点标 `waiting`；节点 id 加链前缀 `c<bi>_`/`p<pi>_`/`u_` 防同地址跨链 id 撞车；`links` 输出父链启发点→子链入口的跨链替换边；
- `DbgScopeCollect` BLive 放宽：凡有 snap 骨架的构建都贡献 vars（完成链终值可查）；
- 前端：inspire 节点紫色虚线框 + `·启发/·已展开` 角标，pending/untractable 虚线框，`kind==='replace'` 紫色虚线边，链按构建序纵向堆带（新解法在下方）。
- **归档槽位**：`MathUIntInitB` 字典 SI=852010 在 merged.txt；散文件 `852011.txt` 是另一槽位——**原位重归档必须用字典 SI**（先 `krs_merged_edit.py drop` 腾位）。
- **已解（期三十一）**：`InitSource='DP8S'` 实为**前驱未写完的 Login 初值键叶**——启发节点早捕获竞态，已由 `Untractable|Inspire`+BackPush 前驱晋升修复（见上节），9+6=15 验证通过。

## 期三十二：脚本语言工作区单脚本调试适配启发流水线（loadTask）

- **需求**：脚本语言工作区「调试」页签的单个脚本调试无法连接沙盒——
  要求从 `sandbox.load` 专用步进引擎适配到现行沙盒机制（与系统调试同源）。
- **机制**：新增沙盒插件命令 `loadTask`（`plugins/sandbox/main.js`）——
  草稿 .lan/.pi 写入沙盒 `KRS/Data/KRS_Solution/_debug_draft.*` →
  `sandbox.inspire.start`（重臂 DbgInspireLoop、TeardownSandboxStepEngine
  有界拆除旧引擎、`SandboxResetQuestionMap` 清业务图、清路由表）→
  `sandbox.task.register {name,stem}`（物化 SLM 入 DbgRoutes）→
  `sandbox.task.post {name,count:1}` → 首帧 `sandbox.step` 快照。
  仍在独立 `script` 沙盒（与系统调试 `dbg` 沙盒并存互不影响）。
- **前端适配（ide-panels.js）**：
  - `loadDebug`/`dbgDoReset` 由 `sandbox load` 切 `loadTask`；`dbg.solution`
    固定草稿名（step payload.solution='DbgInspireLoop' 机件名不覆盖）。
  - 任务模式 `allotted` 只含机件节点（DbgCatch* 等）——波次改由
    `qflow.chains` 主链（key=草稿名）实时状态推导：
    `wait/tractable`=在飞琥珀、`success/processed/done`=已完成、
    `pending/untractable` 挂起不动；`allotted` 业务节点仍按旧路并集。
  - `dbgApplyQflow` 摘除追踪 doneAddr 双路记（原槽位+解析出的静态 id）；
    `renderDbgFlow` 快照映射由 addr 直查改 `dbgNodeIdByAddr`
    （槽位+label 校验→标签回退）——任务模式 QFM 槽位与静态下标错位。
  - 超时恢复：`loadTask`/step/reset 的内部 op 超时（ok:false+timeout）
    与调用层超时（!r）统一走 dbgRestartSandbox 重启+重试。
  - qflow 缺省时清空旧帧（对齐系统调试恒赋值语义）。
- **验证**：干净 daemon 两轮连续 loadTask 均收敛（pending→waiting→done→
  finished，vars=OperandA/B/Result1=13）；exit→loadTask 重载正常；
  debug-console tail/output `{id:'script'}` 输出环路由正确；
  `sandbox load` 旧命令保留未动（向后兼容）。
- **注意**：`--daemon` 把 stderr 重定向到 `<cwd>/daemon_err.log`——
  `[TDN]/[IST]/[REG]/[PQ]` 指纹在 err log，`[PDD]/[PDM]` 类 stdout 指纹
  在 spawn 重定向文件；诊断沙盒 daemon 须 QA_DIAG=1 且两个文件都看。
- **残留**：`sandbox.load` daemon op 仍在但 UI 不再使用；
  `qflow.chains` 派生启发链暂不在单脚本调试图着色（只染主链）。

## 期三十三：Login 槽释放跨代砖化修复（SeedSandboxLoginVars）+ 变量最后有效值

- **症状**：MathCase_UIntAdd（链尾 ReleaseElement×2）在 script 沙盒
  loadTask 链路下首代正常收敛，**第二代起业务节点永久 tractable/wait**；
  前端表现「调试无法捕获变量」（Result 槽恒空）。
- **根因**：`ReleaseElement` 析构把空元素写回 0xFF00 共享语境项
  （期六为防悬空指针特意保留的 ForceZero）；下一代 PD 构造叶
  Read→空视图→`empty-get` 抛 `ExcElement`→回 tractable 无限重试。
  `.pi` Login 槽字面量占位仅首代部署物化，无跨代重置。
- **细节坑**：
  - 沙盒 PD 的 `EESGetMap`=`KRSPDZ_EES_Map[1]`=**Read**（`|=` 视图），
    非 `GetElementEnvironmentSearcher`——`[EES] get` 指纹恒空，
    `read` 才真实。
  - `Unlimited` 语境项「键即值自指」：`OperandA UInt 6` 的项键是
    4 字节 UInt 6（`k=\x06\x00\x00\x00` 非腐化）；值=键副本。
  - `EmptyElement` 参数叶键为空元素→未绑定叶分支豁免 empty-get。
- **修复**：`ServiceEngine.cpp` 新增 `SeedSandboxLoginVarsGuarded`——
  `task.register`/`inspire.start` 对 SLM `.pi` Login 参数逐项：
  项缺失补建（SubEES 兜底）/值空回填字面量占位/占用标志复位；
  非空项不动（不重置存活值）。SEH 壳同 InitSandboxCommonVarsGuarded。
- **前端**：`ide-panels.js` `dbgCaptureVars`/`dbgVarDisplay`——按名保留
  变量最后非空数据，当前空槽显示「已释放·最后有效值」而非空串。
- **验证**：干净 daemon 6 轮 MathCase 5 轮收敛（中段 Result1=13、
  Result2=0xFFFFFFFF 下溢、终态释放为空属正常）；dbg 沙盒 Calculator
  `3+4=7`/`7+8=15`/`9+9=18` 连续回归正常。
- **残留**：`success` 态暖机推进迟缓（期七节奏残留）偶见 run2 驻留；
  `SuperIndex` 键 Login 槽未纳入重播种；register 时点在任务投递前
  无业务 PD 在飞，RelieveOccupy 误清风险仅限在飞重复 register 场景。

## 期三十四：script 沙盒纳入服务启动预热（warmSandbox）

- **问题**：打包实例单脚本调试冷启动 ~20s——`warmDbg` 只预热 `dbg`
  沙盒，`script` 沙盒 daemon 懒拉起，内核字典加载全额落在首次调试上。
- **修复**（`plugins/sandbox/main.js`）：`warmSandbox(id)` 泛化，
  `warmTargets=['dbg','script']`；daemon 存活后再异步发一次
  `sandbox.inspire.start`（`noSpawn`）预部署启发循环，把首次冷部署
  前置到 server 启动期（`listening` 时已 `host.activate('sandbox')`）。
- **实测**：热 daemon 上 loadTask 3.6s + step×9 收敛；各 op 计时
  ping/register/post/step≈0.2s、inspire.start 重臂≈3.2s（固有）。

## 期三十五：stop-all 可重复化（Write-Host + post-sweep）

- **两处复发根因**：①`Stop-QAProcess` 的 Write-Output 被调用方
  `| Out-Null` 连 bool 一起吞掉——杀成功却零输出；改 Write-Host。
  ②web server 沙盒 keepalive(~10s)会重拉已杀 daemon——杀序必须
  先 server 后 daemon，尾部加 11s post-sweep 清重生。
- **模板唯一源**：`tools/package-service.ps1` here-string；dist 各包
  `scripts/stop-all.ps1` 手工同步（W4.51/52 已刷）。验证：连续两次
  stop 幂等、start→stop 全循环 svc=0/listeners=0 无重生。

## 期三十六：启动脚本提速 + dbg 沙盒启动即连接

- **stop-all 提速**：post-sweep 11s 固定休眠 → 条件 4s（仅见过 server
  才等重生）；监听扫描 Get-NetTCPConnection → `netstat -ano` 正则
  （秒级→亚秒）。全杀 6.5s、空跑 1.2s。模板=package-service.ps1，
  W4.51/52/53 scripts 已同步。
- **dbg 启动即连接**：`sys-debug.js` `armBoot`——DOMContentLoaded 后
  live 就绪即 autoStart（与页签内同一连接序列），5s 重试至 started。
  node mock 验证：仓库版与 W4.53 打包版均 list→inspect→inspireStart。
- **新规则**：双环境验证（强制）已写入「必须遵守的规则」——改动须在
  仓库开发环境与 dist 打包结果两处实测通过。

## 期三十七：qflow JSON null 打断 loadDebug（下一步/播放无反应根因）

- **症状**：脚本调试「下一步/播放」点了没反应、变量面板恒空；无任何提示。
- **根因**：`ServiceSandboxChainFlowFunction` 里 `SvcArrPkg` 的 `&=`
  take 语义搬空 `Ns` 元素，之后 `MergedN.push_back` 复制到空副本 →
  合并 `nodes` 序列化成 `[null]` → JS `dbgApplyQflow` 读 `.addr` 抛
  TypeError → `loadDebug` 中断 → `dbg.loaded` 永不置位。
- **修复**：C++ 合并数组打包前过滤 `E.KeySpace != nullptr`；前端
  `dbgQflowNodes()` 清洗 + `dbgMainChainNodes`/`dbgApplyWave`/
  `dbgCaptureVars` 滤 null + `dbg.loaded` 先落位再渲染 + 渲染包
  try/catch（兼容旧 daemon）。
- **复现法**：Playwright headless 真实 UI + `pageerror` 堆栈 +
  拦截命令响应统计 null（详见 plugin-development 续5）。
- **验证**：双环境（仓库树 / W4.54 打包）下一步逐轮推进、变量
  占位→0→13→4294967295、播放收敛并显示「已释放·最后有效值」。

## 期三十八：升级后调试仍失效——静态缓存 + server 静默死亡

- **根因①**：`server.js` 静态文件无 Cache-Control → 浏览器启发式缓存
  旧 `ide-panels.js`，升级包无效。修复：静态响应
  `no-store, no-cache, must-revalidate`。
- **根因②**：Node 15+ unhandledRejection 默认退出，server 无进程级兜底
  → 任一异步异常静默杀死 web server（沙盒 daemon detached 存活成孤儿，
  前端 offline，调试无法推进/变量空，无 dump 可查）。修复：
  `unhandledRejection`/`uncaughtException` 记 `data/server-error.log`
  并存活；`sendJSON` 防二次抛。
- **判读指纹**：`:3789` 无监听 + 沙盒 daemon 仍活 = server 已死。
- **验证**：W4.55 打包实例 Playwright 压力 6 轮 + 3 次刷新全收敛、
  server 存活。用户升级后需 Ctrl+F5 一次清旧缓存。

## 期三十九：重置即时重绘流图

- `dbgDoReset` 开头同步清执行痕迹（execSet/waveSet/doneAddr/qflow/
  游标/step/finished）+ `_flowRefit`，立刻 `applyStep()`——不再等
  loadTask 返回才刷新，重置瞬间节点回初态。验证：画布绿色像素
  308→86、stat 已执行 8-12 轮→0 轮（双环境）。

## 期四十：调试轮次与问答流图绑定 + 播放降载

- **根因**：UI 直接显示引擎泵计数 `p.step`——引擎一轮泵含捕获/构建空转，
  业务图不变化，造成「点了跑多轮图不动」；且每泵都全量渲染（列表
  innerHTML + 画布重绘）→ 播放卡顿。
- **修复**：`dbgChainSig()`（主链状态集+finished）变化才计一轮；
  `dbgPumpOnce`（不渲染）+ `dbgDoStep` 泵到一次可见推进再统一渲染；
  `renderDebug`/`renderDbgFlow` 按签名跳过 DOM/画布重绘。
- **验证**：载入 0 轮、一次点击=1 轮+游标前进、播放 4-6 泵收敛
  （轮次=图步数），双环境一致。

## 期四十一：脚本调试载入/重置卡顿——`inspire.start` 增加 `attach` 开关

- **症状**：开始调试/重置每次等 3.4-3.7s；无 >120ms 长帧（不是主线程
  卡顿，是纯等待）。拆 op 后 `sandbox.loadTask` 独占 2.7-3.0s；再拆
  `loadTask` 后 `sandbox.inspire.start` 独占 2.6-3.0s；用 daemon_err.log
  阶段指纹采样（`[TDN]`→`[FAT] s5*`）确认 **2.8s 全在解法档案字典挂接**
  （36 个档案槽 × 40-80ms，每次重臂全量重挂，注释所谓「幂等」不成立）。
- **关键认知**：脚本调试的 SLM 由 `task.register {stem}` 现场物化、执行走
  Math 运算字典，**不需要**档案解法 SMIMD；只有系统调试的 archive 路由需要。
- **修复**：`sandbox.inspire.start {attach:0|1}`（默认 1，向后兼容）；
  `ServiceSandboxInspireStartFunction` 里 `DoAttach` 为 0 跳过挂接块 +
  字典 reload。插件 `loadTask` 默认 0、`warmSandbox` 按沙盒区分（script 0 /
  dbg 1）；前端 `dbg.attach` 贯穿 loadDebug/dbgDoReset，并在「首次点击
  24 泵无推进」时一次性回退 `attach=1` 重载（覆盖脚本引用档案解法的场景）。
- **实测**：`attach=1` 3277-3877ms / `attach=0` 157-160ms；UI 首次进入
  3625→1051ms、重置 3.4-3.7s→0.35-0.4s；开发树 / W4.57 / W4.58 各 6 轮
  压力全收敛，变量 `6/7 → 0 → 13 → 4294967295 → 释放` 与 attach=1 一致。
- **诊断工具**：`dbg_lag_probe.js`（页面内包 `QAPluginHost.call` 计时 +
  rAF 长帧）、`probe_stage.py`（采样 `sandbox/<id>/x64/Release/daemon_err.log`
  的 `[` 行做阶段时间轴）。注意 `--daemon` 的 stderr 在 exe 目录的
  `daemon_err.log`，不在 `daemon.log`。

## 期四十二：`sandbox.loadTask` 合并 op + 档案挂接懒兜底

- **合并 op**：新增 `sandbox.loadTask {name, stem, attach, count}`，一次请求内跑
  inspire.start → task.register → task.post → 首帧 step，payload 带 `name`。
  实测 159-163ms（四步 ~290ms），UI 请求数 4→1（W4.59 重置 86-131ms）。
  插件遇旧内核 `unknown_op` 自动回退四步序列。
- **必须补的一步**：合并 op 的 post 前要 `BootstrapDbgScopeAddKeyEl(name)`，
  否则 step 的变量快照被作用域过滤成空（vars 全空实测）。
- **坑**：合并请求内**没有**请求循环的锁孤儿救援（`QuestionFlowMapRescueOrphan` /
  `RecursiveMutexRescueOrphan` / `BootstrapWatchdogRescue` / `SvcSandboxVarBindRescue`），
  某步留下孤儿锁就整请求卡死（120s 超时，daemon 仍能 ping、CPU 4% 空转）。
  但**也不能在请求内手动补跑这套 rescue**——实测会把在飞的派工标志/线程号复位，
  造成「第一次成功、第二次必卡」。正确做法是合并后不做 rescue。
- **懒挂接**：`SvcArchiveAttachBlock(Env)`（从 inspire.start 抽出的档案挂接块）；
  attach=0 时置 skipped，step 内「有挂起却整轮无派单/无在飞/无业务活」连续 2 次
  才置 pending，handler 在 step 返回后调 `SvcSandboxLazyAttachIfPending(Env)`
  补一次（锁序：step 持 gSandboxStepMtx，挂接要 QFMLock，不能就地调）。
  验证 `[LZA]` 计数 0（不误触发）；触发条件偏窄，脚本引用档案复合解法时仍主要靠
  前端一次性回退。彻底方案（SMIMD 跨 inspire.start 复用）未做。
- **诊断**：合并 op 有 `[LTM] s1 inspire / s2 register / s2b scope-key / s3 post /
  s4 step` 阶段指纹；svc.py 传空 `SVC_EXCHANGE_DIR` 会回落到主内核目录，
  请求变 unknown_op 并挂到超时，别误判成「合并 op 卡死」。

## 期四十三：知识库创建链路四项内核缺陷 + 四逻辑库建成

**背景**：为亚里士多德三段论建四个演绎推理知识库（L01 词项 / L02 直言命题 /
L03 三段论 / L04 演绎推理），建库时撞到四个独立内核缺陷，且一度因探测写盘
损坏既有库存储（Math 595→442 对象、DocManual 等被清空）。

### 1) `kb.obj.create` 同库第二次必失败（Login 非幂等）
- `CoreKRSContextPutElement` 里 `LoginElementEnvironmentSearcherFunction` 在对象
  已存在时抛 C++ 异常（`0xE06D7363`）冒泡到 SEH 外层 → `kb_obj_failed`。
- 修复：`CoreKRSLoginProbe()` 独立 `__declspec(noinline)` 薄壳用 `__try/__except`
  包 Login，异常视为「已登录」继续 Put。**MSVC 陷阱**：`__try` 不能与需析构的
  对象共存于同一函数（C2712），必须抽薄壳。
- 验证：Math/Calc/MathInit/Epi_Schema/Epi_Sources 各连续 3 次 create 全 True。

### 2) 合并库写盘有损 → 会清空既有库（最危险）
- `CoreKRSSnapshotMergedIfNeeded` 的快照取自语境「已登录对象」，库未完整挂载时
  快照为空/残缺，`CoreKRSWriteRecordsToFile` 是 `ios::trunc` → 直接清库。
- 修复：写盘前比较文件既有记录数与新快照，`Op != 2（删除）` 且 `NewN < OldN`
  时拒绝写盘并打印 `[MPS] skip-shrink old=.. new=..`。
- **纪律**：任何 KRS 探测前确认 `git status KRS` 干净；受灾可
  `git checkout HEAD -- <path>` 一键恢复（用 `git cat-file -s HEAD:<p>` 对比大小判断 LOST）。

### 3) 依赖（DependOrder）不持久化 → 重启后 `depends=[]`
- 三层原因：① `assist.kb.create`/`ws.kb.create` 都没有 depends 参数，登记函数
  只读 Range[0..3]；② 参数解析必须用 `SvcWsParam`（`TPType`/`TPContent` 取，
  数组 `TPType==4`），**`SvcField` 用于类型包不适用于已解包的 op 参数**；
  ③ 依赖有两条独立通道：内存态 `LoginCoreKRSDependFunction`（写 `CoreKRSD_DependOrder`
  槽，`kbase.list` 读这里）与持久化 `KRIR 0x06` 字段（`CoreKRSDependOrderToInformation`
  编进登记记录），**只写内存态重启即丢**。
- 修复：`assist.kb.create` 增加 `depends`（UInt 数组）→ Range[5] → 登记函数两侧都写。
  坑：`CoreKRSDependOrderToInformation` 调用前要 `ZeroElementFunction`；
  构造超索引的临时 UInt 元素不能在循环里提前 Release（use-after-free →
  `[GV] av=addr=0 write=1` + `[FATAL] 0xC0000005`）。
- 验证：新建探测库 → 重启 → `depends` 完整保留；四逻辑库重启后 depends 全对。

### 4) 清库/建库顺序
- 残留登记项（无目录）占住 offset → `offset_collide`；`epi_lib.ensure_lib` 按名
  找到残留项会直接复用，表现为「对象数翻倍」或「put 失败在固定 SI」。
- 正确顺序：`assist.kb.unregister {entry}` → 确认 `kbase.list` 无该名 →
  `rm -rf KRS/<dir>` → 删 manifest → 再建。备份目录**必须移出 `KRS/`**
  （offset_collide 扫描 `KRS/*` 下所有 `*.txt`）。
- 口径：`kbase.list` 的 `objects` 是累计值（含历史空洞）；
  `kbase.objects {context}` 条数才是当前真实对象数。

### 5) 脚本 32 节点硬限制
- `.lan` 每块最多 **32 节点**、只认**两个块**；超限时 `ws.sol.compile` 返回
  `compile_failed {'error':'','firstNodes':0,'secondNodes':0}`、日志停在
  `[LAN] parse2 enter` 无 done。详见 `solution-script-writing` §7。
- 三段论判定拆为 `SyllogismStage1`（27）+ `SyllogismStage2`（32），
  24 个经典有效式全对（校验器 `tools/logic_lan_eval.py` + `tools/logic_ref.py`）。

### 交付状态
- 四库建成并重启持久：L01 63 / L02 64 / L03 91 / L04 48 对象，depends 全正确。
- 24 个经典有效式（含 AEO-4 扩展式）入库，mood 编码 `c1*16+c2*4+c3`（A=3 E=2 I=1 O=0）。
- 三方案编译+归档：archiveSI 3276891/3276907/3276923（开发树重启后可用）。
- **残留：`ws.sol.archive` 对 merged 库不持久化 ISID 末端** → 归档在**另一实例/重启后**
  不可达。根因是三处串联（**不是**"op 分支没写回登记项"）：
  ① `WorkshopSolutionArchiveFunction` 的 `<Off+1>.txt`/`<Off+3>.txt` 扩区对 merged 库
  是静默 no-op（`ExtendObjectRanges` 读不到文件直接 false）；
  ② `CoreKRSExtendContextObjectEnd` 的 merged 分支只改内存 ISID 槽、**从不写盘**；
  ③ 即便重写 merged 快照也装不进归档对象——`CoreKRSBuildMergedRecords` 枚举的是
  **已登录语境**的对象，而归档只写 `<SI>.txt` 文件、不登录语境。
  - **已落地防线**：归档写入后用 `ServiceKBaseObjectFunction` 校验可达性，不可达返回
    `err=archive_unreachable` + `[ARC] unreachable ctx=.. arch=.. endSI=.. pairs=0`。
    改动前该场景**静默返回 ok=True**——这是最该先做的一步。
  - **试过并回退**：新增 `kb.obj` `Op=5`（只推进 ISID 末端，单调不打洞）内存扩区有效
    （`[ISE] top=.. end=.. ok`），但落盘受 ② 限制；修 ② 立刻触发
    `[OPAV] kbobj code=0xC0000005`（作用域内只有 ISID **视图** `Object`，与
    `CoreKRSBuildMergedRecords` 所有权冲突）→ 已回退，`Op=5` 改默认关闭、需
    `isidExtend=1` 显式开启。
  - **当前对策**：把 `.lan/.pi` 随包分发，**每个目标实例各归档一次**。
  - **操作纪律**：动这块每轮实验后立刻 `git status --short KRS` + 逐 `merged.txt`
    比对 `git cat-file -s HEAD:<path>`；本轮两次触发大库截断（Math 595→437 等）
    均靠 `git checkout HEAD --` 恢复。现有 `[MPS] skip-shrink` 护栏**有未覆盖的写路径**
    （截断发生时日志既无 `[MPS]` 也无 `[ISE]`），不可假定够用。
  - 详见 `problem-solving`「ws.sol.archive 归档后 ISID 未持久化」案例、
    `kernel-runtime-logic`「merged 库的 ISID 与归档对象」、
    `kernel-service-protocol` 的 `archive_unreachable` 小节。

## 期四十四：解决方案审查与一致化（测试方案清理 / 归档对账 / 手册对齐）

**审查结论口径（重要）**：`ws.sol.list {context}` 会把该库 SI 段 `offset+40..1023` 内
**所有有名对象**都列出来——本轮全库扫描得 1643 条，其中绝大多数是普通知识库对象
（24 个三段论式名、范畴名等）。**不能直接当"方案清单"**。
真方案以散文件为准：`KRS/Data/KRS_Solution/*.lan|*.pi`（含 `cases/` 子目录）。

### 一、已移除的测试方案（38 文件 / 19 个方案）

`T1`–`T16`、`TmpMin`、`WorkshopDebugMin` 的 `.lan`+`.pi`，主目录与两个沙盒副本
（`前端网页/app/data/sandbox/{dbg,script}/KRS/Data/KRS_Solution/`）一并清理。
方案数 108→90。原文备份在 `_krs_bak/solution_test_cleanup_20261114/`。

**保留判定依据**（勿再误删）：
- `cases/`（`MathCase_UIntAdd/ChainAddMul/ParallelDivMod/ServiceCalc`）是**正式案例**，
  有 `index.json` 登记，且 `tools/dbg_lag_probe.js` 与多个 SKILL 直接按路径引用。
- `LoopPost/HeuristicAPost/HeuristicBPost/ContextConstructPost/ConstructPost/CleanupAPost/
  CleanupBPost/LogoutAPost/LogoutBPost/InspireTaskPost` 是**poster 模板**，
  `BootstrapKRSArchive.cpp:339 PosterNames[10]` 启动期逐个归档，且代码按名引用。
- `CalcInt*`、`EpiContractFallback`、`ServicePost`、`SolutionBootstrap`、`ServiceInspectContexts`
  是**开发回落散文件**（按 §1"归档管理"约定，`.lan/.pi` 仅作回落），未归档属正常。

### 二、清除 SyllogismDecode 的 9 份重复归档

该名曾归档 10 次（3276923/…/3277067，步长 16），是早前反复归档实验留下的。
**只删 `<SI>.txt` 文件**（不动语境），保留最新一份 3277067，清掉 144 个文件。
备份在 `_krs_bak/decode_dups_20261114/`。清理后 `L03`：Decode 1 份 + Stage1（3276891）
+ Stage2（3276907），各一份不重复。

### 三、平台库的历史重复归档：**评估后决定不动**

`WorkshopDebugDemo`(5)、`AssistKBOp`/`AssistPost`(各2)、`FilterAttachInspire`/
`FilterSelectPost`(各2)、`MathAttachInspire`(3) 共 10 个重复根。
**尝试用 `kb.obj.remove` 清理时，截断了 Assist/Filter/Math 三个库的 merged.txt**
（Filter 14465→509），已 `git checkout HEAD --` 全部恢复。
原因：这四个库**全是 merged 存储**（`ls KRS/<lib>/*.txt` 只有 `merged.txt`/`_version.txt`），
删除路径（Op==2）**显式绕过 `[MPS] skip-shrink` 护栏**，快照收缩即 `trunc` 缩水。
→ **结论：不要用 `kb.obj.remove` 清理归档对象；merged 库的重复归档暂不清理。**
详见 `problem-solving` 同名案例。

### 四、一致化结果

- `Logic_Syllogism_KRS/意向性对象手册.md` 原记 91、实际 92（差 1）→ 已重生成。
  四库手册现为 63/64/92/48，与 `kbase.list` **完全一致**。
- 新增审计工具：`tools/sol_inventory.py`（散文件↔归档对账）、`tools/sol_dups.py`
  （重复归档统计）、`tools/sol_doc_audit.py`（文档↔散文件↔手册三方核对）、
  `tools/sol_prune.py`（重复根清理，**慎用，见三**）。
- `Doc/项目资料/知识库辅助库-设计方案.md` 顶部补「实现状态」标注：§2/§3 的
  `AssistKb*/AssistDeps*/AssistTrack*/AssistTest*/AssistReport` 共 13 个方案名
  **属规划项、尚无 `.lan/.pi` 文件**，并列出该库当前实际可用的 6 个方案，
  避免把规划清单误读为已实现。
- 其余"文档提到但文件不存在"的项（`SandboxRun`、`WsCommit*`、`<Name>Post`）经核实
  均为文档中的**示例/占位命名**，已自带"示例""未实现"措辞，无需改动。

### 五、双环境验证

开发树：51 库、字典正常、Math 595、四逻辑库 63/64/92/48、三方案编译
（27/32/15 节点）通过、无测试方案归档残留。
**W4.61 打包**（文件 908→728）：内容与开发树一致（90 个 `.lan`、测试项 0、`cases/` 4 个）、
`pong` 正常、字典正常、四库对象数一致、三方案编译通过、`OPAV/FATAL` 计数 0。

## 期四十五：ShowStream 汉化审查 + 内核库测试登记残留清理

### 一、审查结论：汉化已完成，无需补做

- **判据**：`ShowStream` = 库段基址 +4（前端显示名）；中文源 = 质性 `786464`。
  `kbase.objects {context}` 的 `name` 字段**就是 ShowStream**，一次调用拿全库。
- **清理后统计（4908 对象）**：无显示名 1380 / 含中文 **2470** / 纯 ASCII 1058
  → **有显示名者汉化率 70.0%**。
- **`--deep` 逐对象比对 786464，只查出 10 个"有中文源但未写入"，全部是 `epi:set:*`
  集合键**（如 `epi:set:epi:cap:justification:786493` ↦ `justification·多值集合`）——
  按项目约定**保留英文键不汉化**（`tools/showstream_fill.py` 文件头明确此约定）。
- **纯 ASCII 的 1058 个全是约定保留项**：`doc:*` 文档路径键 858、`epi:set:*` 31、
  方案档案名/Map 名 92（`MathAttachInspire`、`BootstrapInspireLoop`、`Barbara（AAA-1）` 等）。
  **统计汉化率时必须剔除这些，否则会误判为"汉化率很低"。**

### 二、顺带清理：内核库测试登记残留 93 个

`ctx2`（KRS_Base）中 **SI 连续区间 65644..65742 共 93 个对象**全是历次建库测试的
库登记记录（`TestKb_/FeKb_/AutoKb_/WsKb_/FixKb_/LanKb_/DbgKb_/RmKb_/CnKb_/XrefKb_KRS`，
各带"启动信息/文件夹地址/相对地址"子对象）。

- **清理判据**（可复用）：① `min/max SI` 看是否连续成段；② 段内无任何非测试对象；
  ③ `65558.txt` 中 `struct.pack('<I', si)` 不存在（未被登记表引用）。
- **安全前提**：`KRS_Base` 是**逐文件形态**（221 个 `<SI>.txt`），**只删文件即可**，
  绝不调 `kb.obj.remove`（merged 库删除会截断整库）。
- **结果**：内核库对象 **217→116**；重启后 51 库全在、`kbase.list` 有 `context`
  （非兜底）、Math 595 / Filter 150 / 四逻辑库 63-64-92-48 不变、三方案编译通过
  （27/32/15）、`LOST count = 0`。
- 备份：`_krs_bak/kernel_test_regs_20261114/`（93 个）、`_krs_bak/test_objs_20261114/`（8 个）。

### 三、未清理项（有意保留）

13 个探测残留（`_kbo_p_*` / `_v_*` / `_c_*` / `_t`）位于 **merged 存储**库
（Assist / Epi_Sources / Epi_Concepts / SetTheory / Form / MathInit / Calc / Logic_Term /
Logic_Syllogism），**不能用 `kb.obj.remove` 删**（会触发快照收缩截断整库）。
它们只在 `kbase.objects` 列表与手册中出现，不影响功能。彻底清理需先修 merged 库
对象删除路径，见 `problem-solving` 对应案例。

### 四、工具与报告

- `tools/showstream_audit.py`：普查 / `--deep`（逐对象比对 786464）/ `--lib` / `--fix`。
- 报告：`Doc/项目资料/ShowStream汉化检查报告.md`（含 10 个待汉化明细、
  清理动作与前后对照）。

## 期四十六：依赖关系判定（意向性依赖 / 脚本语言依赖）+ 连接信息对象

### 一、概念落位（内核知识库 ctx2）

| 概念 | SI | 质性 |
|---|---|---|
| 意向性依赖类型 `IntentionalDependencyType` | 66170 | 786463 稳定标识 / 786464 中文名 / 786466 文档 |
| 脚本语言依赖类型 `ScriptLanguageDependencyType` | 66171 | 同上 |
| 连接信息 `ConnInfo`（内核库自身） | 66172 | 同上 |

判定语义：**满足任一即视为依赖**。
意向性依赖 = 本库对象引用了他库对象（`refs` 跨库）；脚本语言依赖 = 本库方案
（`.lan`）节点映射名命中他库已归档方案名。落位：每库一个「连接信息」对象，
满足哪类就写 `q=66170`/`q=66171` + **布尔质料 true**；**不满足不写槽**，
读取时未见即默认 false。

### 二、内核库写入能力（本轮新增）

内核库（entry=2）无登记项、不在 `kbase.dirs`，`kb.obj.*` 原本无法写（`kb_obj_failed`）。
新增：`kb.obj.create/put` 支持可选 `context` 参数 →
`CoreKRSObjectOpServiceFunction` **Op=6**（内核库建对象，`CoreKRSBaseTopSI` →
`CoreKRSExtendBaseObjectEnd`×2 → `CoreKRSWriteObjectToFolder` → `CoreKRSContextPutObject`）
与 **Op=7**（内核库写槽，支持 Bool/UInt/SI/字节流四种质料）。

**改代码须注意**：`ServiceDaemon.cpp` 有**两处** `kb.obj.*` 分支，
生效的是 `ParamsOut` 那处（约 4668 行起）；改另一处等于没改。

### 三、三个必须记住的判定/协议坑

1. **不能用段基址判库归属**：`Form_KRS` 与 `Epi_Schema` 段重叠（同为 `0xC0000`，
   共占 29 个 SI）。必须用「精确 SI → 库」映射，共占时取 `size>0` 一方，
   仍并列判歧义、不计依赖。否则会出现「系统内核库依赖 Form_KRS」这类假依赖。
2. **`dataBool` 参数**：`svc.py` 把 Python `True` 编成 **bool 标签**，而
   `SvcWsUIntParam` 只认 UInt 标签 → 取默认 0，**写 true 实为 false**。
   已加 `SvcWsBoolParam` 兼容两种标签。
3. **布尔质料读回**：`kbase.object` 只有 `si`/`bytes` 两分类，布尔存为 1 字节 0/1
   （`\x01`=true）。判真按「1 字节且首字节非 0」，不要死等 `t=="bool"`。

### 四、`[MPS]` 护栏判据修正（重要回归修复）

原判据「新快照记录数 < 文件记录数即拒写」过粗：语境暂缺对象时
（Math 快照 438 / 文件 595）会把**新增一个对象的正常写盘也永久拒绝**，
表现为「create 成功但重启即丢」。已改为**逐 SI 比对：允许新增，文件已有 SI 不得消失**
（`lost>0` 才拒写，指纹 `[MPS] skip-shrink old=.. new=.. lost=..`；
正常写盘打印 `[MPS] write old=.. new=.. added=..`）。

### 五、当前结果

- 全库判定：**51 库，意向性依赖 35，脚本语言依赖 4，两者皆有 2**。
- 连接信息对象：**46 库已正确落盘**（重启后仍在，判定↔读回零不一致）。
- **残留 5 库未落盘**：`服务 / 工作坊 / 意向性探究方法 / 筛选辅助 / 数学`。
  其 merged 快照只覆盖部分语境对象（Math 438/595，SI 含 4 段空洞共 327），
  新增 ConnInfo 会触发 `lost=157`，被护栏正确拦住 → 对象仅在内存、重启即失。
  根因是归档/建对象后 **ISID 区间与语境对象集不一致**（既有存储问题），
  修它需改 merged 快照枚举逻辑，风险高未做。
- 工具：`tools/kb_depend_audit.py`（判定/`--apply`）、
  `tools/kb_depend_verify.py`（一致性校验）、`tools/kernel_depend_types.py`（建类型）。

### 六、本轮操作事故（记录）

改 `ServiceDaemon.cpp` 时误删 2642 行，`git checkout HEAD --` 回退连带清掉了上一轮的
`archive_unreachable`/`SvcWsFolderToEntry`/`isidExtend` 等改动；已用
`/tmp/patch_*.py` 按序重放恢复并重新构建（新 exe 内 `[ARC]`/`[ISE]`/`[KGC]` 指纹齐全）。
**教训**：大文件改动优先用精确 `edit`（带唯一 old_string），不要用「按索引切片删除」。

## 期四十七：stop-all 杀不掉 web server（端口无法重新绑定）

**报告现象**：`stop-all` 打印 `could not kill pid <N> (listener on Q_A port) - try an
elevated shell.` + `ports still listening: 3789 - web server will fail to bind.`，
之后 `start-all` 绑不上端口。

**真凶**：`node server.js`（裸起的 web server，父进程 bash）——不是 Q_A 的
`start-web.cmd` 拉的（那个是 `node server\server.js`）。

**两个叠加缺陷**（均在 `tools/package-service.ps1`）：

1. **正则写错**：`'server[\/]server\.js'` —— .NET 正则字符类里 `\/` 就是 `/`，
   所以 **`[\/]` 只等于 `/`**，Windows 反斜杠路径与裸 `server.js` 全部漏掉。
   必须写 `server[\/]server\.js`。验证：`'node server\server.js' -match
   'server[\/]server\.js'` → True。
2. **兜底不兜**：listener 扫描抓到 pid 后，`Stop-QAProcess` 只试
   `Stop-Process` + `taskkill` 就放弃；实测这两步偶发同时失败（当前 shell 是
   elevated，**不是权限问题**，别被提示语带偏）。

**修复**：
- 匹配加 `[\/]`；另加**裸 `server.js` 分支**，但仅在「该 pid 确实监听
  3789-3809」时才认，避免误杀其他 node 项目；
- `Stop-QAProcess` 增加最后手段 `Invoke-CimMethod -MethodName Terminate`；
- 失败时打印 `name/ppid/owner/me` 供诊断，而非只提示开管理员 shell。

**验证（双环境）**：造裸 `node server.js` 占用 3789 → `stop-all` 成功杀
（`killed stray web server pid N`，`3789=0 node=0`）；`start-all`（监听 + 3 daemon
+ HTTP 200）→ `stop-all`（全清）→ **再 `start-all` 端口能重新绑定（HTTP 200）**；
空跑 2s、连停幂等、15s 无重生。W4.66 已打包，W4.64/W4.65 的 `scripts/stop-all.ps1`
已同步为修复版。

## 期四十八：知识库分离审计（依赖服务知识库）——阶段一

### 判定前提
`.lan` 里的 `ServicePack/ServiceFormSubmit/ServiceOrderItem/ServiceRespond/
ServiceRouteDomain/ServiceGateMark/ServiceInspectQFlow` 等是**引擎内建映射**
（`SvcPMapTable`，`ServiceEngine.cpp`），**不构成依赖服务知识库**。
只有名称命中**服务知识库(65623)已归档方案**（`ServicePing/ServiceEcho/
ServiceShutdown/ServiceDefault/ServicePost/ServiceInspireLoop/SvcLoopPost`）才算。

### 标准（`Doc/项目资料/知识库分离标准与规程.md`）
- **通用**：三层 L1基础/L2交互/L3执行；触发判据 C1职责混杂、C2变更频率、
  C3依赖方向、C4复用边界；禁止拆分 N1纯L1、N2单一服务库、N3 poster、N4小库；
  7 步规程（盘层→定界→建库→迁脚本→连依赖→补契约→验证）。
- **服务分离特殊**：S1 服务执行归位；S2 三层归位表（L1留原库、L2/L3迁服务库）；
  S3 依赖单向（主库→服务库）；**S4 投递—捕获契约**（主库 `Untractable` 投递
  任务键 → 服务库注册同名键捕获 → 自举构建配 SLM；须固定**任务键名/输入槽名/
  输出槽名**三项）；S5 缺失即失败（服务库未安装时主库必须卡在投递点）。

### 审计结果（51 库）
仅 `Calc_KRS` 有 L3：`CalculatorStart` + `CalcResultForm`（`CalcCompute` 是 L1）；
`认识论概念知识库` 存有同方案错位副本；其余全 L1；**全库 L2 为 0**（大型任务
尚未采用投递—捕获）。

### 已完成的分离（阶段一）
- 建 **`Calc_Service_KRS` 计算器前后端服务知识库**：entry **66175**，ctx **53**，
  offset `0x340000`，`depends=[66139, 65623]`；L3 归档 32 文件。
- **dbg 沙盒挂接**：`SvcArchiveAttachBlock` 的 `NewLibs[][2]` 加入
  `{66175, 0x340000}` 并排首位；**改内核后必须同步沙盒 exe 副本**
  （`前端网页/app/data/sandbox/{dbg,script}/x64/Release/Service_Base.exe`）。
  验证 `[NLB] attach 66175 -> 1`。
- `ws.sol.archive` 增显式 `entry` 参数（新建库上按文件夹反查恒为 0 → `[ISE] entry=0`）。
- **系统调试区投递 `CalculatorStart` 端到端通过**：31 节点 / 30 边 / 48 变量。

### 未完成（下轮）
从 `Calc_KRS` 摘除 L3。**本轮曾误删**：三个归档根是**连续档案槽**
`917544/917545/917546`（base+40/+41/+42），我误按「每根占 16 槽」删
`range(root,root+16)`，把夹在中间的 `CalcCompute` 一起删掉；已用
`_krs_bak/Calc_merged_before_sep.txt` 完整回滚（`LOST=0`，三方案全在）。
**红线**：删归档前必须 ① `ws.sol.list` 取真实 archiveSI 列表 ② 备份 merged.txt
③ 记 `git cat-file -s HEAD:<path>` 基线 ④ 删后立刻核对保留方案仍在。
**不要假定归档根间隔为 16**。

## 期四十九：服务库分离完成（两处硬编码白名单是拦路虎）

**症状**：新建 `Calc_Service_KRS`(0x340000) 归档成功、`[NLB] attach 66175 -> 1`
也返回成功，但 `sandbox.task.list` 里没有它的方案；删掉原库同名归档后任务键**消失**。

**根因（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`，两处硬编码，均无报错）**：

1. **`FilterSegFolder(Seg)`** 是段→文件夹 `switch` 白名单，未登记段返回 `nullptr`，
   调用处 `if (SegFolder == nullptr) { ...; return true; }` —— **返回 true 却不做事**。
2. **`WideSlotScan`** 同为硬编码段表；窄扫描 `SlotBegin = 41u`、`SlotEnd = 44u`，
   **漏掉槽 40**。故新库首个归档（槽 40）被跳过，第二个（槽 41）能挂上。

**修复**：两处都加 `0x340000`。**新建任何需在沙盒挂接归档的库，这两处必须同时登记。**

**验证唯一可靠判据**：`sandbox.task.list` 里同名方案的 **`si` 与 `dict` 属于新库**
（新库 dict 是另一个 SI，如 `3440896` vs 旧库 `950528`）。`[NLB] attach -> 1`
**不代表**纳入。

**正确执行顺序**（颠倒就得到“功能消失”而非“分离完成”）：
① 打通挂接 → ② 确认新库方案出现在 `task.list` 且 si/dict 正确 →
③ 再删原库同名归档根（`kb.obj.remove` 删根即可，无需碰 15 个伴随对象）→
④ 复验 `task.list` + 端到端。

**沙盒是独立副本**：改内核 exe 或 KRS 后必须同步
`webapp/app/data/sandbox/{dbg,script}/`（KRS `merged.txt` 大小与仓库不同即未同步）。

### 分离结果（实测双环境一致）

| | 分离前 | 分离后 |
|---|---|---|
| `CalculatorStart` | `@917544`（Calc_KRS） | **`@3407912`（服务库 dict 3440896）** |
| `CalcResultForm` | `@917546`（Calc_KRS） | **`@3407913`（服务库）** |
| `CalcCompute`（L1） | `@917545` | `@917545` 留在 Calc_KRS |
| 对象数 | Calc_KRS 433 | Calc_KRS **431** / Calc_Service_KRS **9** |

依赖：`Calc_Service_KRS depends = [66139, 65623]`。
端到端：开发树与 **W4.67 打包**均投递 `CalculatorStart` 通过
（31 节点 / 30 边 / 48 变量）。手册已重生成对齐。
