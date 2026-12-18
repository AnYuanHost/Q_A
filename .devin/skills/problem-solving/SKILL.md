---
name: problem-solving
description: 问题解决（经验沉淀库）——Q_A 平台疑难问题的诊断手法、根因链与验证配方；任务结束时把本次经验按模板追加到这里（无其他 Skill 匹配时的默认落点）
triggers:
  - user
  - model
allowed-tools:
  - read
  - grep
  - glob
---

> **强制前置**：本 Skill 涉及结构槽位、坐标系、单位、赋值语义、命名、
> 容器不变式、时序、验证判据中任意一类时，**先过
> `.devin/rules/alignment.md` 的验算清单**。该文件是跨领域契约，
> 本文件是领域机制与实例；两者冲突时以契约为准。

# 问题解决（经验沉淀库）

**强制约定（AGENTS.md「必须遵守的规则」）**：每次任务结束——无论成功、部分完成或有残留——
必须把本次经验写入 Skill。匹配到领域 Skill 就写那里（`kernel-runtime-logic` /
`kernel-service-protocol` / `plugin-development` / `solution-script-writing`），
否则写本文件。重复踩同一个坑要**更新已有条目**，不要新增重复条目。

## 1. 通用诊断手法（先按顺序走，能省掉一半时间）

1. **先确认「症状的观测手段」是否可信**
   - 日志到底写到哪？`--daemon` 进程会 `_dup2` 重定向 stderr；web 服务 spawn 的 daemon
     用 `stdio:'ignore'`（**stderr 全丢**）。关键诊断必须**镜像到文件**
     （本项目惯例：`fprintf(stderr,...)` + `fopen_s("svc_engine_crash.log","a")`）。
   - 文件是否**跨运行累积**（`svc_engine_crash.log`/`daemon.log` 都是追加写）——
     排查前先停 daemon 再删，否则会把上一轮的日志当本轮证据。
   - 「零日志」不等于「没执行」：可能 stderr 丢失、可能 map 体根本没跑（构造期就抛了）。

2. **建最小可复现环境**
   - 不要在原沙盒/原 daemon 上硬调：复制一份布局到独立目录
     （`cp -r <pkg>/webapp/app/data/sandbox/dbg _semtest2`），自己起 daemon，
     **保证同一交换目录只有一个 daemon**（web 看门狗会杀多余实例、并会重拉）。
   - 复制 KRS 会连「持久化挂起任务」一起复制——遇到诡异状态先用干净布局重建 KRS。

3. **隔离变量做控制实验**
   - 老 exe + 新归档 / 新 exe + 老归档 / 老 exe + 老归档——三组一比，
     立刻知道是二进制还是数据的问题。
   - 改动多时用**二分**：只加 A 不加 B，看是否恢复（本项目靠这招把「SemK 改 Login」
     从「SemRel 改唯一名」里摘出来）。

4. **开探针而不是猜**
   - 本项目 `QA_DIAG=1` 打开 `[PDM]/[PDD]/[PDR]/[PDT]/[ALOT]` 等 PD 生命周期探针；
     `[SCN]/[BCR]/[BK]/[RET]/[AMD]/[SEM]` 无条件镜像到 `svc_engine_crash.log`。
   - 判「节点是否真执行」：在 map 函数**入口**打印（能区分「没派发」「构造抛异常」「执行了」）。

5. **从状态词反推阶段**
   - `tractable`（等派发）/ `wait`（PD 在飞 **或僵尸**）/ `tra-untractable`（等前驱）/
     `pending`（挂起占位）/ `success`。
   - `wait` 且**无 `[PDM] enter`**、只有 `[RET] put-back` 反复 = **构造失败重试耗尽**
     （`PDRetryMap` 上限 8，之后永久驻 Wait，map 体永不执行）。

6. **序列化/归档类问题的通用怀疑点**
   - 「写区间重叠」：写入器用 `maxSI+1` 连续写 N 个对象时，若目标区间与既有对象相邻，
     升序写会覆盖邻居（本项目归档即此坑）。**写多组相邻槽位时一律降序**。
   - 覆盖后症状往往**不在被覆盖的对象上**，而在「邻居的字典/参数表」缺失 →
     表现为完全不相干的节点构造失败。

## 2. 案例模板（新增条目照抄这个结构）

```
### 案例 NNN（期号/日期）：<一句话症状>
- 症状：可观察到的现象（含关键日志行）
- 定位：用了哪些手法、看到什么指纹、排除了什么
- 根因：因果链（A→B→C），不是「试出来的」
- 修复：改了哪个文件/哪类数据，为什么这样改
- 验证：可复制的命令与期望输出
- 残留/风险：还没解决的部分、需要注意的边界
```

## 3. 已沉淀案例

### 案例 001（期十九 / 2026-11-10）：解法链尾 `BootstrapSemRelease` 永不执行，信号量只能等 180s 看门狗

- **症状**：`[SEM] acquire key=<任务>` 有，`[SEM] release-node` / `[SEM] release key=` 永远为零；
  节点在 qflow 里停在 `wait`，后继 `tra-untractable`；同键再投递被 `catch-skip busy` 抑制，
  只能等看门狗 stale-reset。
- **定位**：
  1. `QA_DIAG=1` 后看到 `[PDM] enter mi=BootstrapSemRelease` → `[PDM] construct-throw-element`，
     **map 体从未进入**（入口探针不打印）。
  2. `[PDD]` 明细显示 Domain 第 0 项（`Engine`，`l1=02`）解析成功，
     第 1 项（`SemK`，`l1="CalculatorStart"`）`leaf get` 后直接抛——`ctx-subEES` 键表里没有该项。
  3. 对照 `InitSandboxCommonVars` 源码确认：**`Common` 参数的叶子键 = 参数值**，
     构造期要在 `0xFF00` 语境按该值 Get 项；项无人创建 → 抛异常 → 重试 8 次 → 僵尸 Wait。
  4. 试过把 `SemK` 改 `Login`（按名建项）——反而更糟：Login 项按初始值建项，值=任务键
     与既有同名项冲突 → 部署 loginout 中断 → 后续 Login 项（`TitlePkg`）全不建 → 链首构造失败。
     用「只加 `SemRel` 不加 `SemK`」的二分确认了这一点。
- **根因**：`SemK`（Common）叶子按值取项，而没有任何机制创建该 EES 项 →
  PD 构造抛异常 → 重试耗尽 → 节点僵尸 Wait → 链尾永不执行 → 信号量不释放。
- **修复**：
  - `SemK<任务名>` 保持 `Common`；引擎在**捕获命中时幂等播种**该项
    （`SeedInspireSemKeyItem`，`ServiceEngine.cpp`：Read 探测要求 `Size>0` 才算已存在，
    Login 失败也照写 Put；键=值=任务键字节）。
  - `SemRel` 改**每解法唯一名** `SemRel<任务名>` + `Login`（避免并发占用同一输出槽）。
  - 释放节点放**倒数第二位**（在收尾 `CopyElement` 之前）。
- **验证**：
  ```
  python tools/_sem_rearchive_all.py           # 组内降序重归档 25 解法
  python tools/calc_e2e_run.py "1+1"           # 退出码 0，Answer=2
  grep -c "\[SEM\] acquire" svc_engine_crash.log
  grep -c "\[SEM\] release key=" svc_engine_crash.log   # 两者相等 = 闭环
  ```
  实测 6 acquire / 6 release；在飞重复投递只出 1 个输入表单（`catch-skip busy`）；
  释放后立即重投可跑。
- **残留/风险**：
  - 沙盒反复 `exit/inspire.start` + 多 daemon 竞争后会残留陈旧挂起
    （表现为 `task.post` 名称→MI 错位、表单不出）——用干净布局重建沙盒 KRS 恢复。
  - `BootstrapBuildKeyedSolutionFunction` 仍偶发 AV（既有时序问题）；一旦 AV，
    已 acquire 的信号量不会被释放，只能靠看门狗。给「构建失败释放」加 SEH 级兜底是后续项。

### 案例 002（期十九 / 2026-11-10）：归档后整条解法链静默不跑（表单永不出现）

- **症状**：`sandbox.task.post` 成功、`[BK]` 也建了，但链首节点永远 `tractable` 不派发；
  `[RET] put-back node=N mi=ServicePack ... k1=02` 反复出现（只有 Engine 叶被占用）。
- **定位**：`[PDD]` 显示 Domain 解析正常，**Range 叶子**（`TitlePkg`）在 `ctx-subEES` 里找不到项 →
  构造抛异常。`TitlePkg` 是 `Login` 参数，正常应由部署期 loginout 建项 —— 说明**部署期 loginout 没跑完**。
  对照实验：用包内原始 `.lan/.pi` 归档同一套管线 → 正常；说明问题在归档产物而非 exe。
- **根因**：`ws.sol.archive` 根写 `archiveSI`、数据从 `maxSI+1` 起连续写 ~22 个 SI；
  同组相邻 root（Calc 917544/545/546、MathInit 852008–011）若**升序**归档，
  先写解法的数据会盖掉后一个解法的**根对象**（loginout 字典被冲掉）→ Login 项不建 → 链首构造失败。
- **修复**：归档改**组内降序**（`tools/_sem_rearchive_all.py`：drop → archive 降序 → fold）。
- **验证**：归档返回的 `cursorSI/endSI` 区间不得与同组其它 root 重叠；
  重归档后 `calc_e2e_run.py` 通过、`task.list` 仍 25 键。
- **残留/风险**：以后新增解法槽位时，若与既有 root 相邻，同样必须降序或先抬高 `maxSI`。

### 案例 003（期二十 / 2026-11-10）：系统调试快照里混着机件图与陈旧链，看不清本次任务

- **症状**：`sandbox.step` 的 `qflow` 一次返回几十上百个节点，混着 `KRSPollingDrivenZero*`
  机件节点、历史残留链（陈旧 `CalcResultForm` 等），变量快照也只有零星几项。
- **定位**：`FillSandboxQMap` 直接把整个 `KRSPDZ_QuestionMap` 交给
  `ServiceInspectQFlowFunction` 全量序列化；`vars` 来自 `gSandboxVarBind`（最近部署解法的绑定），
  与"本次投递的链"无关联。
- **根因**：调试快照缺少"作用域"概念——引擎里所有链（本次的、历史的、机件的）共用同一张问答流图。
- **修复**：引入调试作用域（`BootstrapDbgScope*` + `DbgScopeCollect` 不动点）：
  投递键 + 构建区间 + 前驱传递 + 看到新挂起即扩键；`ServiceInspectQFlowFunction`
  增加可选 `Domain[1]` 地址序过滤（节点/边/前驱），`DumpSandboxVars` 增加参数名过滤。
- **验证**：投递 `CalculatorStart` 后 `qflow` 只剩该链（无 `KRSPollingDrivenZero*`），
  参数只剩该链参数；链路推进时节点随完成回收、启发链自动进入视野；`calc_e2e_run.py "5+6"` 仍为 11。
- **坑**：`ServiceInspectQFlowFunction` 的 `Domain` 是**定长序**——要把过滤序塞进 `Domain[1]`，
  必须把 `IDom` 建成 2 槽（`UIntNewElementOrderFunction(2, IDom)`），否则 `GetEleOrder(IDom,1)`
  越界、过滤静默失效（表现为 `qflow` 恒空）。
- **残留**：构建机件（`BootstrapBuildKeyedSolution`）可能因前驱关系短暂入域；
  作用域按 `inspire.start` 生命周期累积，换任务观察需 `exit` + `inspire.start`。

### 案例 004（期二十一 / 2026-11-10）：系统调试三问题——过滤落空、结果表单关不掉、运行长卡顿

- **症状**：①系统调试仍显示全部问答流图节点；②结果表单"关闭"按钮点击无效；③运行中出现 30~60s 卡顿，task.post 超时。
- **定位**：
  1. 过滤：`FillSandboxSnap`（Range[5]=递归机件图）接了作用域过滤，`FillSandboxQMap`（Range[6]=业务 QuestionMap=前端 qflow）**没接**——且用 QuestionMap 地址过滤 RecursionMap 是错位过滤。
  2. 表单：`onSubmit` 把 `btn.disabled=true` 防连点，`render()` 从不复位——第一张提交后，后续表单的按钮永远禁用。
  3. 卡顿：`NewAndActiveThreadFunction` 被刻意改为**引擎线程内联执行**（注释：worker 线程疑似持锁死锁），故 PD 在 step 请求线程同步执行——`ServiceFormReceipt`（WaitMs≈60s）/`CalcWaitItem`（≤30s 嵌套泵）在泵内阻塞，持 `gSandboxStepMtx`+QFM 递归锁，**一切沙盒 op 排队**。实测 step 单次 60280ms/30496ms；另有 `[RET] put-back` **每叶一行 fopen+fclose** 的文件开关热点。
- **修复**：
  - `FillSandboxQMap` 接作用域过滤（Domain[1] 允许地址序，IDom 必须 2 槽）；`FillSandboxSnap` 恢复全图；`sandbox.load` 部署区间登记进作用域（脚本调试兼容）；`DbgScopeCollect` 排除 `KRSPollingDrivenZero*`/捕获链/自举基础设施机件名。
  - `form-modal.js render()` 复位 `okBtn.disabled=false`。
  - **异步派发**：step 泵的 AllotPD 上工作线程（`SandboxAllotAsync`+busy 防并发）；PD 在飞且无新派单时泵 6 轮早退。
  - **等待让位**：`SvcSandboxWaitYield()`——等待型节点轮询间隙释放 QFM 最内层锁（线程本地 `gInSandboxAllot` 标记判定，主流水线退化为纯 Sleep）；`gSandboxWaitAbort` 在 teardown 置位，等待循环检查即提前返回。
  - `[RET]` 指纹改常驻 FILE* + 互斥（消除每行 fopen/fclose）。
- **验证**：`task.post` 由 >60s 超时降为 ~156ms；多数 step ~160ms；qflow 过滤生效（3 节点而非全图）。
- **残留**：
  - qflow 在快速测试中偶见空——挂起占位节点可能不被 inspect 序列化，或短链构建/回收快于快照；需进一步验证占位节点可见性。
  - ~~偶发单个 step 仍 ~30s~~ → 已由案例 005 根治（机件图 AllotPD 在 step 线程内联派单）。
  - 深层嵌套让位仍只释最内层：CalcWaitItem 嵌套泵内若再派到等待型 PD，其 SvcSandboxWaitYield 只弹一层递归锁，step 仍会被嵌套等待堵住（当前流程未观测到该组合）。
  - `SolutionFactory.cpp` 的 `[RIF]` 门控未落地（文件为拼接结构，helper 落点破坏命名空间边界，已回滚——stderr 洪峰仍在，仅崩溃日志路径已优化）。
  - `sandbox.load` 的初始化泵仍在请求线程上同步调用 `AllotPDFunction`——载入含等待节点的 .lan 会阻塞 load；属既有语义（初始化需要派单物化），未改。

### 案例 005（期二十二 / 2026-11-10）：60s 卡顿真凶——机件图 AllotPD 节点在 step 线程内联执行

- **症状**：异步派发（案例 004）上线后，投递回执链跑到 `ServiceFormReceipt` 时仍单次 step 精确阻塞 ~60109ms；期间 `service.ping` 等**全部 op 超时**（整个 daemon 静默）。
- **定位**：pd 的派发有**两条路径**——①step 泵 `SandboxAllotAsync`（工作线程，正确）；②**机件图（RecursionMap）里有一个 MI=`KRSPollingDrivenZeroAllotPD` 的机件节点**，`KRSPollingDrivenZeroRecursionActiveFunction` 泵机件图时把它 `ActiveMapExecuteFunction` **内联跑在 step 请求线程上**→ 该函数内部对业务 QuestionMap 全量派单 + `PDMainGuarded` 内联执行 PD 体 → `ServiceFormReceipt` 的 60s 等待落在 step 线程（`gInSandboxAllot=false` → `SvcSandboxWaitYield` 退化为纯 Sleep），持 `gSandboxStepMtx`+QFM 锁 → daemon 全哑。**教训：异步化一条路径时，先 grep 同一函数的全部调用者（直接调用 + 经机件图节点的间接调用）。**
- **修复**：
  1. `thread_local bool PDZInSandboxStepPump`（KRS_PollingDrivenZero.cpp），`ServiceSandboxStepFunction` 泵段用 RAII 置位；`RecursionActive` 执行机件节点前判 `ActiveFn == KRSPollingDrivenZeroAllotPDFunction && PDZInSandboxStepPump` → 跳过执行体，节点仍走 Wait→Success 机件生命周期。非沙盒线程/工作线程（CalcWaitItem 嵌套泵）标志恒 false，行为不变。
  2. **提前闩停回归**：异步派发后等待 PD 在飞时 `PDZAllotSeq==Baseline` → 尾部 `!ReDeployed → gSandboxStepFinished=true` 会把调试会话在表单等待窗口内锁死（回执到了泵也不再转）。补 `QuestionFlowExecInFlight(Eng)!=0` 时不闩停。
- **验证**：连续 19+ 步全 ≤205ms（原 60s）；期间 ping 不再超时；calc_e2e_run "3+4"=7 全程无卡顿（输入表单 step11 提交、结果表单 step211 返回）。
- **注意**：`QuestionFlowExecInFlight` 只在 `ThreadFunctionFunction`（节点体执行期）计 Enter/Leave——PD 构造期不计入；finished 判定与早退逻辑都依赖它，改执行模型时先看它在目标阶段的实际取值。
  - `SolutionFactory.cpp` 的 `[RIF]` 门控未落地（文件为拼接结构，helper 落点破坏命名空间边界，已回滚——stderr 洪峰仍在，仅崩溃日志路径已优化）。

### 案例 006（期二十二 / 2026-11-10）：链中途死亡三修法——重试时间窗 / BusinessLive 守卫 / 洪峰门控

- **症状**：异步派发上线后偶发"链建完但业务节点再不执行"（finished=True、inflight=0、无表单）；包内 3 次复现 2 次。另有 daemon_err.log 因 [RMVF] 无门控冲到 GB 级。
- **定位**：
  1. **重试上限击穿**：PD 构造失败回退 `Tractable` 重试 **≤8 次**——而占用竞争窗口可长达一个等待型 PD 的整段超时（receipt 60s / CalcWaitItem 30s），8 次 ≈1.2s 必耗尽 → 节点僵死 Wait → 链冻结。
  2. **闩停守卫缺口**：泵尾 `PDZAllotSeq==Baseline` 时旧逻辑仅看 `InFlight==0` 即闩停——worker busy/PD 间隙期 InF 可为 0 而业务 Tractable 仍在 → finished 提前锁存 → 泵永久停转。
  3. `[RMVF]` 每节点移除 2 行无条件 fprintf（占日志 85%）。
- **修复**：
  - `PDRetryMap` 值改 `{Count, FirstMs}`：**90s 时间窗内重试 + 512 次保险丝**（覆盖最长持项窗口，防确定性失败空转）。
  - 闩停条件补 `!SandboxBusinessLive(Eng)`——业务未停不闩停（Tractable/Untractable/可匹配挂起都算存活）。
  - `sandbox.load` 初始化泵：同步 `AllotPDFunction` → `SandboxAllotAsync` + 1.5s 有界排空（Login 物化照常，等待型 PD 不堵 load）；`PDZInSandboxStepPump` 在 load 泵同步置位（机件 AllotPD 不内联）。
  - `[RMVF]` 4 处输出接 `QN_DiagOn()`（QA_DIAG 门控；非诊断静默）。**编辑坑：该文件 C 字符串内嵌的是真实换行字节而非 
 转义；且 exec 通道会折叠 `\`——按字节构造匹配串。**
- **验证**：dbg e2e 5+6=11 全程通过（265 步无卡顿）；`1.form` 与 `FormReceipt enter` 正常。

### 案例 007（期二十四 / 2026-11-10）：调试追踪仍显全图——「空作用域」语义反转成「全图」

- **症状**：系统调试的 qflow/变量快照仍显示整个系统问答流图与全部变量，作用域过滤看似未生效。
- **定位**：过滤链路本身正确（`task.post`→`BootstrapDbgScopeAddKeyEl` 登记键，BK 构建→`NoteBuild` 记录区间，`DbgScopeCollect` 不动点收集）——但两个「空值回退」把语义反转：
  1. `ServiceInspectQFlowFunction`：`Domain[1]` 为空序时 `ScopeOn=false` → **回退全图**。而未投递/链回收完/键未匹配时 `ScopeAddrs` 恒为空 → 用户绝大多数时间看到的就是全图。
  2. `FillSandboxVars`：`gDbgScopeVarNames.empty()` 时传 `nullptr` → `DumpSandboxVars` 无过滤 → 全变量。且 `if (!RowName.empty() && !count)` 的写法让空名行恒穿过滤。
  - **教训：设计"可选过滤参数"时，「参数缺失」与「过滤结果为空」必须用不同编码**——本例改为「槽存在即开过滤、空序=空集」，缺省槽才回退全图（inspect 旧调用兼容）。
- **修复**：
  - `ServiceInspectQFlowFunction`：`ElementOrderSetTest(Domain[1])` 即 `ScopeOn=true`（空序=空集，什么都不显示）。
  - `DbgScopeFillIDom`：删除 `if (Addrs.empty()) return;`——空集也写空序，保证过滤开启。
  - `FillSandboxVars`：`NF` 恒传 `&gDbgScopeVarNames`（调试会话内过滤常开）；`DumpSandboxVars` 改 `RowName.empty() || !count` 跳过空名行。
  - `BsDbgScopeBuilds` 封顶 128 条——节点槽位复用时陈旧 `[Start,End)` 区间会误命中无关节点。
- **验证**：未投递 step → `qnodes=0 vars=0`（原全图）；投递后 31→23 个纯业务节点随执行收缩，无 `KRSPollingDrivenZero*`/捕获链；vars=2（`Engine/CalcDone` 链参数）；干净 e2e `3+4=7`。
- **运维坑**：`Service_Base.exe` 沙盒 op（`sandbox.*`）需要 `--sandbox --daemon` 双标志——只带 `--daemon` 起的是服务模式，`sandbox.*` 全报 `unknown_op`。
- **工具坑**：`svc.py` 请求是**二进制包**（MAGIC_REQ + pkg 编码），手写 JSON `.req` 会被改名 `.req.bad`；测试脚本须复用 `svc.encode_req/decode_rsp`。
- **既有残留**（非本次引入）：捕获偶发双链（同一 Pending 被构建两次→共享语境项竞争→结果串扰，`1.rcpt.done` 重放可保计算但表单/变量会混杂）；`BootstrapBuildKeyedSolution` 偶发节点线程 AV 可达进程级 UEF 杀死 daemon（看门狗重拉后调试会话状态全失）。

### 案例 008（期二十五 / 2026-11-10）：系统调试改链式渲染——按"任务链"出图而非整图过滤

- **背景**：整图+作用域过滤方案两次修正后用户仍不满（空作用域语义、机件泄漏、陈旧区间等边角多），改按脚本调试工序重做：**每条被捕获构建的任务链独立成一张问答流图，完成后从渲染剔除**。
- **实现**：
  - 数据侧复用作用域登记：`task.post`→`BootstrapDbgScopeAddKeyEl`（键集合）；BK 构建→`BootstrapDbgScopeNoteBuild`（{Key,Start,End,Params}）。`BsDbgScopeBuilds` 封顶 128。
  - **新函数 `ServiceSandboxChainFlowFunction`（Service.cpp）**：Domain={Engine视图,KeysOrd,BuildsOrd}——把键/构建记录**经 Domain 传入**（Service.cpp 不含 Bootstrap 头，避免 ODR/拼接结构坑）；输出 `{source,chains:[{key,state:'running'|'pending',nodes,edges}],nodes,edges,counts}`。规则：①地址归属**最后覆盖它的构建**（槽位复用防陈旧命中）；②无存活节点的链直接不 emit（=剔除）；③state==3(pending) 且 MI∈跟踪键 的占位节点→单节点 pending 链；④机件 MI 排除表同 DbgScopeCollect。
  - `FillSandboxQMap` 改为组装 KeysOrd/BuildsOrd 调新函数（不再走 inspect 全图过滤）；`DbgScopeCollect` varnames 只取 **BLive**（Addrs∩构建区间非空）链的参数。
  - 前端 `sys-debug.js flowGraph`：用 `qflow.chains` 每链一图（`graphs:[{label:key,layers}]`），无 chains 回退旧合并图；`flow-draw.js` 图标签优先 `gr.label`（显示任务键名而非"图 N"）。
- **坑**：
  - `SvcObjPkg` 等 pkg 助手在 Service.cpp **匿名命名空间**内——链式序列化必须放 Service.cpp，范围数据由 ServiceEngine 经 Domain 传入；
  - `namespace ServiceEngine` 内的 `namespace Q_A { ... }` 前置声明会变成 `Q_A::ServiceEngine::Q_A::X`——外部函数声明须放 `namespace ServiceEngine` **之前**（Q_A 层）；
  - `UIntNewElementFunction(U, dst)` 不存在——向已存在槽写 UInt 用 `GetUIntElement(U)=v; CopyElementFunction(U, dst)`；
  - exec 通道折叠 `\`→`\`：python bytes 里 `\n` 会变成真实换行落进 C 字符串字面量→C2001；用 `chr(92)` 构造；
  - `getenv` 在本工程是 C4996 error——用 `_dupenv_s`（`QN_DiagOn` 同款）；
  - 回执文件是**二进制 pkg 编码**非文本——手写 `.rcpt` 会被改名 `.rcpt.bad` 且链原地等待。
- **验证**：投递后 `CalculatorStart[running]` 25→22 节点随回收收缩、无一条机件/捕获链；vars=2；未投递=空图；干净 e2e 7+8=15。
- **残留**：pending 占位链窗口短（捕获快于步进时看不到）；引擎层偶发双链/AV 仍在（既有问题，与本功能无关）。


## 案例 009：系统调试"仍显示全图"实为冻结帧 + daemon 递归锁遗弃死锁

**症状**：用户报告投递 CalculatorStart 后系统调试仍显示"全部解决方案的问答流图"、变量快照未收窄。

**排查路径**：
- 干净沙盒逐步录制证明新代码正确（仅 1 条链 26 节点、vars 仅 Engine/CalcDone）；
- 用户实际会话（W4.31 包 dbg）daemon_err.log 显示链正常启发执行后 **19:14 起 4 个 .req 堆积未消费、daemon_err 停笔、零 CPU** = 死锁；
- minidump（MiniDumpWriteDump + python-minidump 解析 3 线程栈）+ Service_Base.map 定位：请求线程阻塞在互斥锁等待，工作线程已消亡；
- **根因**：`__except (EXCEPTION_EXECUTE_HANDLER)` 捕获 SEH 时 **不做 C++ 展开** → `lock_guard<recursive_mutex>` 析构被跳过 → 本线程持锁深度永久 +N（存活线程持锁 = 其它线程 EnterCS 永久阻塞）。AV 源是 BK/PD 路径偶发 `0xC0000005`（CalcWaitItem 嵌套泵内 null-item 扫描期）。

**修复**：
- `QuestionNode_Base.h` 新增 `RecursiveMutexDrainSelf/QuestionFlowMapDrainSelf`：`recursive_mutex` 无 vptr、唯一成员 `_Mtx_internal_imp_t{ _Type, CS, _Thread_id, _Count }`（MSVC 14.51），对象地址即存储地址，读 `_Thread_id==GetCurrentThreadId() && _Count>0` 循环 `unlock()` 排干；
- 注入全部吞 AV 的 `__except` 站点：SandboxPhaseSafe（沙盒泵总入口）、SvcSehGuardCall（op 派发）、引擎驱动循环 filter、CalcWaitReadGuarded、SolutionBootstrap 扫描守卫、KRS_PollingDrivenZero 各相位守卫（共 ~20 处，幂等无害）；
- 前端 `sys-debug.js`：`st.qflow`/`st.vars` **恒赋值**（坏载荷→空），杜绝"引擎已空但画面冻结在最后一帧（可能为旧全图）"；
- `sandbox.vars` op 与 step 同口径应用 `gDbgScopeVarNames` 过滤（脚本调试面板调用此 op，此前为全量）；
- daemon 启动 `PurgeExchangeDir` 补清 `forms/*.form`、`receipts/*`（跨会话幽灵表单/回执曾导致新链吃到陈旧 .rcpt/.form）。

**教训**：C++ RAII 锁与 SEH 天然不兼容（/EHsc 下 __except 不展开）；任何吞 AV 的 except 都必须做资源排干，否则"偶发 AV"→"必然死锁"。诊断死锁先分辨 0-CPU 死锁 vs 高 CPU 活锁，minidump+map 文件可在无 cdb 环境定位。

### 案例 010（期二十七 / 2026-11-10）：链式渲染仍是"存活快照"——改构建时全图骨架 + SLM 全参数绑定

- **症状**：按链渲染后，用户仍报告"显示的是截取的系统流图快照"（节点在执行中被回收、图缺块），且 vars 只显示 spec 接口参数（Engine/CalcDone）而非任务实际参数。
- **根因**：① `ServiceSandboxChainFlowFunction` 按构建 `[Start,End)` 区间扫**当前仍存活的节点**出图——节点回收即从图中消失，看起来像"快照残缺"；② `DbgSeedSandboxTaskVars` 只绑 spec 参数树叶（接口参数），而脚本调试工序（`CaptureVarBindings`/`InitSandboxCommonVars`）绑的是 SLM 参数表全量。
- **修复**：
  - `BootstrapDbgScopeBuildRec` 增 `Nodes`（构建时全图骨架 {Addr,MI,Ante}）与 `Vars`（SLM 参数行 {Name,项键深拷贝 shared_ptr}）；`BootstrapDbgScopeNoteBuild` 加 `Element& QFM` 参数，构建成功后即时快照。
  - 渲染改**快照骨架**：链=快照节点全集（存活=实时态，回收=`done` 灰绿"已完成"），边=快照 ante∩快照集；槽位复用判 `OwnerOf+MI一致`；链无存活节点剔除；无快照回退旧区间扫描；`counts` 扩 9 态。
  - vars：存活链的 `Vars` 行合并进 `gDbgScopeVarBind`（ctx=0xFF00 固定语境），`FillSandboxVars`/`sandbox.vars` 优先用它——投递 CalculatorStart 后显示全部 42 个参数而非 2 个。
  - 前端 `flow-draw.js` 补 `done` 态映射（色 `done:'#3d6e57'`、文"已完成"）。
- **坑（新代码自身引入的 AV）**：`BsDbgScopeCollectVarRows` 在第 ~29/42 行 `DeepCopyElement(SLPD_BaseInformation)` 上 AV（该行 BaseInformation 为复合/悬空元素）——曾被 AMD 包进 BK 调用上报为 `BootstrapBuildKeyedSolutionFunction` AV、信号量泄漏致链夭折。**教训：采集类新代码必须用 `__declspec(noinline) __try/__except` 守卫**（C2712：带析构对象的函数内不能直接 __try → 拆守卫函数）；每行再套 `BsDbgScopeVarKeyGuarded` 单行守卫，坏行跳过。
- **编辑坑（本轮三次中招）**：①exec 通道折叠 `\`→`\`：`b'\xe5'` 变真字节、`"\n"` 变真换行进 C 字面量→C2001/C1075——一律 `bytes([92])` 构造；②python `b.find` 返回 -1 未断言就 `b[:i]+new+b[i+len:]` → `-1` 当索引拼接，把近全文复制一遍插进尾部——**find 必须 assert**；③该文件 CRLF/LF 混合，替换串先探测换行符。

## 案例011：调试链"投递父节点→替换→子任务递归分解→结果表单"全可视（期二十八）

- **投递记录**：`BootstrapPostInspireQuestionFunction`（task.post/CalcPostKeyedTask/Rearm 三路汇聚点）成功挂 pending 时登记 `DbgScopePostRec{key,addr,tick}`，经 `IDom[3]` 传 `ChainFlow`；父节点做成链头节点连到骨架根，未匹配投递单独出 pending 链——pending→被替换过程可视。
- **槽位复用构建**：衍生解法复用已释放 QFM 槽位时 `QFM_End` 不涨，`End<=Start` 早退丢构建记录。**必须从 `SolView.Solution_AddNode` 取真实新增地址表拍骨架**（`BootstrapBuildInspireSolution` 出参 `SolutionOut`），`OwnerOf`/`DbgScopeCollect` 归属判定=区间∪快照地址集。
- **CalcWaitItem 双形态键**：`.pi OpWatchSI String X Common` 按名绑到**既有语境项叶子**（值载体，非名字串）——`{0xFF00,leaf}` 读恒 miss 死等。修法：可打印字节→名字路径读项；非打印叶子→叶子非空即"项已发布"。`sandbox.task.register` 只更新 DbgRoutes，**BSDM 字典路由不同步**——改 .pi 后须原位重归档同 SI 才生效。
- **SEH 探针坑**：`fprintf` 内 `\n` 会被工具通道折叠成真换行混进源码——诊断一律 `fputc(10,stderr)`，且清理探针用整块删除别按行正则。

## 案例 012：完成链保留渲染 + 跨链替换边（子图替换点可视化）

**需求**：已完成的解决方案不移出渲染区；等待启发子任务的链也要留；每个新解法带渲染在上一个下方；Untractable/Pending 节点专门渲染以标记子图替换位置。

**实现**：
- `BootstrapDbgScopeNodeSnap` 加 `Flags`（构建时 `MapActiveState` 全值，含 `QN_Inspire` 0x100）；`BsDbgScopeSnapOne` 记录；IDom 节点行 3→4 槽透传。
- `ServiceSandboxChainFlowFunction`：节点 pkg 加 `inspire` 字段（`Raw & 0x100`）；节点 id 加链前缀 `c<bi>_`/`p<pi>_`/`u_`（**修掉同地址跨链 id 冲突**——旧实现同 addr 的 done/live 节点在 merged nodes 里撞 id）；`LiveCnt==0` 不再剔除，改发 `state='done'` 链（空骨架补单 done 占位节点 `0xFF000000+bi`）；含 live 启发节点的链标 `waiting`；投递未捕获 post 去掉 8 秒夭折窗口（保留 done 占位）；新增 `links` 数组——父链 snap 中 `Flags&0x100 && MI==子键` 的节点→子链入口（`PostAddr` 或首个无 in-set ante 节点）。
- `DbgScopeCollect`：`BLive` 放宽——凡有 snap 骨架的构建都贡献 vars（完成链终值如 OperandResult 仍可查）。
- 前端 `flow-draw.js`：`COLORS.inspire` 紫色；inspire/pending/untractable 节点虚线边框+inspire 状态行追加「·启发/·已展开」；`edge.kind==='replace'` 紫色虚线跨链边；`graphs` 按 chains 顺序纵排（天然满足"新解法在下方"）。`sys-debug.js`：传 `inspire`/链 state 标签后缀（[完成]/[等待启发]/[挂起]），合 `q.links` 进 edges。
- **归档坑（再发）**：`MathUIntInitB` 字典指 `solsi=852010`（merged.txt 记录），误归档到散文件 `852011.txt` 不生效——必须 `krs_merged_edit.py drop <dir> <字典SI>` 后 `ws.sol.archive archiveSI=<字典SI>`。**散文件与 merged 记录是两套槽位，字典 SI 决定归档目标**。

**验证**：dbg 沙盒端到端——5 链全留（CalculatorStart→…→CalcResultForm），5 条紫色 LINK（c0_n33→c1_n3 … c4_n5→c5_n2）标记每处启发替换点，完成链 done 骨架不消失。

**遗留已解（见案例 013）**：表象相同但真因不是浅绑定——是启发节点**前驱未落定即被捕获**的竞态：
图内 `Untractable` 启发节点部署为 `Pending|Inspire` 直接进挂起链，在 `CopyElement AStr→AOutS`
（父解法写共享项）执行**之前**就被捕获构建，子链读到的是 Login 初值=键叶（SI 编码 'DP8S'）。

## 案例 013：启发链参数乱值（9+6=3838501022）——图内启发节点"前驱未落定即捕获"竞态

- **现象**：`9+6` 算得垃圾值；vars 显示 `InitSource`/`InitSourceB` 为 3 字节叶 `0C FF 12/13`（=`UIntToSuperIndex(917520/917521)`），`InitResult=0`、`OperandA/B=0`、`OperandResult` 未初始化。
- **误诊**：初判"Common 浅绑定+CopyElement 不穿透引用叶"——实为**时序竞态**：那 3 字节正是 Login 项的**初值=键叶**（`SolutionLoginOutKRSElementEnvironmentSearcher` DoInit 把 `{ctx,key}` 项初值 Put 成键本身）。
- **根因链**：图2 `Untractable` 启发节点被 `SolutionFactorySecoundNodeStateConstruct` 改写成 `QN_Pending|QN_Inspire` → **部署即进挂起链** → `DbgCatchScanCore`/`BuildKeyed` heal-scan 只查 0x100 不看 `AntecedentQuestionOrder` → 前驱 `CopyElement AStr→AOutS`/`AInS→InitSource` 未跑，启发节点已被捕获替换 → 子链读到初值键叶。
- **修复（引擎原生语义，Design B）**：
  - 工厂改写 `Untractable → QN_Untractable|QN_Inspire`（不再直接 Pending）——入**不可行链**；
  - `BackPushQuestionFlowMap`（PDZ Push 相位每轮跑）本就检查"全部前驱 Processed/Success/Zero/死槽→晋升"——`QN_Untractable`→Pending 链、`QN_TraUntractable`→Tractable 链；**两处晋升写 `QN_Pending/QN_Tractable` 会丢 0x100** → 改 `| (old & ~0x7)` 保留标志；
  - 晋升后= `QN_Pending|QN_Inspire` 被捕获-构建-替换，**保证子链读到的共享项已被前驱写完**。
  - 纵深防御：`DbgCatchScanCore` 与 `BuildKeyed` heal-scan 各补同样前驱门控（ante 全落成才放行；投递占位符无前驱直接过）。
- **要点**：① 挂起链 `SandboxBusinessLive` 看 `QFM_UntractableF`——等待中的启发节点不会误判 finished；② `OrderAdd`/`Replace` 一律按 `state&0x7` 选链，高位标志位兼容；③ 判断"项值是引用叶"先查是不是 **Login 初值=键叶**——'DP8S' 形态 `UIntToSuperIndex(SI)` 不一定是引用，可能只是没写到的项。
- **验证**：dbg 沙盒 `9+6`→输入表单→`CalcResult Answer='15'`；`SCN` 见 `pend` 启发节点按 ante 序逐层被捕获/构建。

## 案例 014：新渲染功能"未生效"实为视野未随图增长重适配（画布外渲染）

- **现象**：派生链缩进、replace 虚折线、Untractable 蓝色三项前端改动全部部署且数据正确，用户反复报告"看不到"——排查历经文件 md5/服务端口/KRS 档案/解码器全链路核验，最终定位为**视口问题而非缓存/部署问题**。
- **根因**：`FlowDraw.draw` 只在 `view.inited==false`（首次绘制）或调用方传 `refit` 时 `fitView`。系统调试首绘发生在投递后首轮 step（图上仅 1 个 pending 占位节点），按 1 节点小图定标 scale=1；此后链增长到 12 带 ~3400px 高、派生链向右缩进——**新链、折线、底部链的蓝/紫节点全部画在视口外**（实测 122 节点仅 9 个可见）。用户看到左上角最初那点图，三项新特性一个都看不到。
- **修复**：`sys-debug.js draw()` 算结构签名 `graphs.length:nodes.length:replaceEdges`，签名变化即传 `refit:true`——新链/节点/links 出现时视野自动适配全图；仅状态变化时保留用户平移缩放。退出调试时重置签名。
- **教训**：① "功能不生效"要先区分**没渲染**与**渲染了但不可见**——canvas 世界坐标越界是最易被忽视的层；② 自动适配型视图必须把"内容 bbox 增长"当变更事件处理，首帧 fit 是一次性的；③ 排查顺序——文件→服务→数据→代码→视口，本例走完全程才发现最后一环。
- **验证**：同 canvas stub 复现两阶段——无 refit 时 122 节点仅 9 可见；refit 后 122/122 可见，scale 0.169。


## 案例 015：递归锁孤儿 + 泵持锁睡眠 + 派单 busy 卡死——暖机二代 daemon 假死/空转三连根因

- **现象**：第二轮 `task.post` 后 daemon 零 CPU/请求堆积（或 RMV n=0 空转高 CPU），全链构建成功但节点永不执行。
- **根因链（三把刀，实证于 minidump+ReadProcessMemory 活读）**：
  1. **MSVC recursive_mutex 孤儿**：`_Mtx_internal_imp_t` 内嵌于对象（`_Type`@0、`_Critical_section._M_srw_lock`@+0x10、`_Thread_id`@+0x48、`_Count`@+0x4C）。两形态——**半程持锁**（线程死于 `_Mtx_lock` 内：SRW 已拿、`_Count=1`、`_Thread_id` 未写=-1）与**死持锁**（`tid=死线程,count!=0`，未经任何排水路径）。SEH 排水 `RecursiveMutexDrainSelf` 按 `id==Tid` 判不到两者 → SRW 永占，所有等待者永久堵于 `WaitOnAddress`（WCT 只能报 "Blocked"，解不出 owner）。
  2. **泵线程持锁睡眠**：`SvcSandboxWaitYield` 原按 `gInSandboxAllot` 判定——非派单线程（泵/请求）持 QFM 内联执行等待型节点时纯 Sleep 不放锁 → AllotPD 在 `Recycle` 的 QFM 获取点永久饿死。
  3. **`gSandboxAllotBusy` 死忙**：工作线程死于 busy=1 期间 → 后续 `SandboxAllotAsync` 永远 `exchange(true)` 早退 → 链建好无人执行。
- **修复**：
  - `RecursiveMutexRescueOrphan`（QuestionNode_Base.h）：三次观测+SRW!=nullptr 前置（**对未持锁调 unlock 是 UB**）→ `id==-1&&Cnt!=0` / `id!=-1&&Cnt!=0&&owner死`（toolhelp 快照限本进程判死）→ `InterlockedCompareExchange` 认领 id→`_Count=1`→正常 unlock 放 SRW。与正常加锁瞬态竞争由 CAS+双观测收敛。
  - **看护线程**（ServiceDaemonMain 启动时 spawn）：500ms 巡视 QFM/KRSWrite/SLM 三递归锁 + AllotTid 死活（`gSandboxAllotTid` 登记，死则复位 busy）。**必须由永不取这些锁的自由线程执行**——被堵线程自己救不了自己，轮次间救援点在请求循环堵住后同样失效。
  - `SvcSandboxWaitYield` 改按**持锁深度**让位（非派单线程也全层释放），并加 `YieldDepth>256` 异常钳制——负 `_Count` 转 unsigned 会膨胀成 42 亿次 unlock/lock 自旋。
  - `TeardownSandboxStepEngine` 等 busy 归零防 UAF。
- **验证**：`9+6=15` 连续两轮通过 + 三代投递全部执行（残留：暖机代完成延迟>400 步窗口，答案延迟落到下一代窗口——非死锁，是执行节奏）。
- **要点**：① 递归锁"持有者死"是 WaitOnAddress 型死锁，WCT/minidump 只能看到 Blocked——直接 `ReadProcessMemory` 读 `_Mtx_internal_imp_t` 字段是定案手段（map 文件得用**构建目录那份**，x64/Release 下会陈旧）；② `Element&` 视图在字典遍历的 SEH 壳（DbgDictEachCore/SvcBSDMFindSLM）与 detached 线程 try/catch 是既有收敛层，崩死后残留的是锁簿记而非进程；③ `fprintf %u`→`%zu`（size_t）；④ 保活脚本会自重启 daemon——排进程时先数实例别误认测试副本。

## 案例 016：前端缩进/蓝色启发渲染消失——`qflow.links` 为空的三层断点

- **症状**：源前端与包内 `sys-debug.js`/`flow-draw.js` MD5 一致，但系统调试只平铺链路，缺父子缩进、replace 虚折线、蓝色启发节点；`sandbox.step` 返回 `qflow.links=0`。
- **定位链**：
  1. `[CHF]` 证明构建链都在，但 `posts=1`：只有用户 `task.post CalculatorStart`，动态子任务没有投递记录。
  2. `[MAP] PostKeyed` 证明 `CalcPostKeyedTaskFn` 已按正确键调用 `BootstrapPostInspireQuestionFunction`，返回 `ret=1 addr=0 poster=<节点>`。`[SCN] pend=0`/`[BCR] pending=0` 进一步证明 **QFM 地址 0 是合法 Pending 占位地址**，不是无效值。
  3. `PostR` 读端却把 `P.Addr==0` 过滤掉；修掉后 `posts=6`，但 `poster=0`——`Domain[3]` 仍按 3 槽 `{key,addr,tick}` 序列化，未传第 4 槽 `Poster`。
  4. Poster 传入后又暴露槽位复用：动态占位反复落 `addr=0`，投递登记只按 `Addr` 去重会把后续键全部合并/写错；`OwnerOf(addr)` 也会把投递者错归到最新覆盖该槽的构建。
- **修复**：
  - `BootstrapDbgScopePostRec` 增 `Poster`；`BsDbgScopeNoteKeyedPost(Key,Addr,Poster)` 按 `{Key,Addr}` 去重；`CalcPostKeyedTaskFn` 成功投递后登记 `PDZDiagLastAllotNode()`。
  - `DbgScopeFillIDom` 的 PostR 行宽 3→4；`Service.cpp` 兼容旧 3 槽，同时允许 `Addr=0`，用 `ChainBuild.HasPost` 区分“无投递记录”与“合法地址 0”。
  - 链接归属先按 `{child.Key,child.PostAddr}` 取 Poster，再在**早于该子链的构建快照**中找同地址 `CalcPostKeyedTask`；失败时退而取最近前置 `CalcPostKeyedTask`，最后才用 `OwnerOf` 兜底。`PDZDiagLastAllotNode` 偶发误报（如 MathUIntInit poster=1）由这层兜底修正。
- **验证**：`Service_Base.exe --sandbox --daemon` + `sandbox.inspire.start` + `tools/calc_e2e_run.py 9+6` 得 `Answer='15'`；`sandbox.step` 返回 `chains=6`、`links=5`：`CalculatorStart→CalcCompute→MathUIntInit→MathUIntInitB→MathUIntAdd→CalcResultForm`。
- **要点**：QFM 地址 0 可以是合法节点；凡是“地址判有效”的过滤必须用独立 presence flag。槽位复用下任何 `{addr}` 单键登记/归属都不可靠，至少要 `{key,addr}`，父链归属还要限制在子链之前的构建快照内。

### 案例 016：暖机代"慢一拍"= 链态节点孤儿化致链尾信号量泄漏（2026-11-11）

**症状**：第一代 116-204 步完成正常；第二代起每代必卡——同键任务被 `catch-skip busy`
挡在捕获门外 180s（sem 看门狗），step 烧满 512 轮预算、客户端 20s 超时。

**根因链**（自底向上）：
1. 解法链尾 `BootstrapSemRelease`/`CopyElement` 节点实例化后状态对（TraUntractable）
   但**不在任何 FE 链上**——`BusinessLive` 报 `finished`（TractableF/UntractableF
   头皆空）实证。孤儿成因：`SolutionReplace` 的 `SafeOrderAddQFM` 静默吞异常 +
   `Addr >= QFM_End` 跳过 + 摘除竞态断链。
2. 释放节点永不派发 → `acquire key` 无配对 `release` → 同键信号量永久置忙。
3. 下一代同键任务全被 `catch-skip`/`bk-dict-skip` 拦 → 等到 180s 看门狗复位 = "慢一拍"。

**修法**：`SandboxChainHeal`（ServiceEngine.cpp）——全页扫描 QFM，找"状态为
Tractable/Pending/Untractable/TraUntractable 但不可达于对应 FE 链"的孤儿，经
`OrderAddQuestionFlowMapFunction` 按当前状态补回链尾。泵循环每 16 轮一次 +
finished 闩停重开判定前一次。**Wait 态不占四链（在 PDManager），补链会双重派单，
必须排除**；锁用 `try_lock` 抢不到即跳过，补链绝不成为新阻塞点。

**验证**：`[SEM] acquire/release key=` 全键配对（含此前必泄漏的 CalculatorStart/
CalcCompute）；连续两代 116/130 步、答案全对，二代不再等看门狗。

**排障手法**：
- `qflow.chains[].nodes[].ante/anteAll` 直读节点前驱与状态（anteAll 为本次加的
  不过滤诊断字段，保留可用）；
- `finished=true + inflight=0` 而快照仍有 tractable/tra-untractable 节点 = FE 链
  头空、节点孤儿化的铁证；
- `SvcDiagF` 门控日志要在脚本内写成 `"%u" "
"` 或 chr(92)+n 形式，否则 exec
  通道会把 `
` 转成字面换行打坏字符串字面量（C2001）。

### 案例 017：daemon CPU=0 冻结（解锁半程死）+ 跨代答案串味（陈旧占位）（2026-11-11）

**症状 A**：第三代起 `sandbox.step` 全挂、daemon CPU 恒 0、仅剩 2 线程
（主线程 Wait/Unknown + 看护 Sleep）。

**定位手法**：PowerShell + ReadProcessMemory 直读活进程锁字段——`.map`
拿全局量符号地址 + 模块基址（`Get-Process.Modules[0].BaseAddress`）换算
运行时地址。MSVC `std::recursive_mutex` **内嵌** `_Mtx_internal_imp_t`：
`type@+0、SRW@+0x10、_Thread_id@+0x48、_Count@+0x4C`（无 impl 指针间跳）。
现场：QFM `SRW=0x31FFD5A43F（挂等待链）、owner=-1、Cnt=0`，StepMtx
被活着的主线程持有——主线程等 QFM 孤儿 SRW 永久阻塞。

**根因 A**：节点线程死于 `recursive_mutex::unlock` 尾部——`_Count` 已
减到 0、`_Thread_id` 已置 -1、`ReleaseSRWLockExclusive` 未及执行，
SRW 永久持锁。`RecursiveMutexOrphanSuspect` 旧判据 `Id==-1 → Cnt!=0`
漏判此型（只覆盖"加锁半程死"）。看护线程在跑但判据永远不匹配。

**修法 A**：`Id==-1` 即判孤儿（SRW!=0 前置已有），不管 Cnt——合法
中途态只存于纳秒窗口，`Sleep(40)` 双探针滤除。认领路径不变
（CAS 抢 `_Thread_id` → `_Count=1` → 正常 unlock 释放 SRW 唤醒等待者）。
顺手把 `[FATAL]` 日志加 `mod=<模块>+0x<偏移>`（GetModuleHandleEx
FROM_ADDRESS 反查），定位 0xC0000005 肇事模块。

**症状 B**：第三代答案 `11+22→'30'`（恰为上一代 21+9 的结果），
`AStr/BStr` 语境槽残留上一代值。

**根因 B**：`BootstrapPostInspireQuestionFunction` 同键去重命中旧
Pending 占位时**直接返回旧地址**——占位绑定语境属上一代投递（父链
Login 槽值在占位生成时已绑定），陈旧占位被捕获后按旧参数建链。
每代遗留 ~5 个未消费占位（双投递/忙门控漏摘），去重扫描按 Pending
链序返回首个匹配 = 最旧 = 最陈旧。

**修法 B**：去重命中不再复用——`RemoveQuestionFlowMapNodeFunction`
摘除陈旧占位（QN_Wait 免疫内建），落到新建路径产出本代绑定占位；
摘除失败回落旧行为（返回既有地址），语义不破。`[PQ] dedup-stale rmv=`
诊断观察命中。

**验证**：6 连代全对（10/12/10/12/11/20）；手动双投 CalculatorStart
触发 `dedup-stale rmv=1`（摘除 a=5 复用同槽重投）；日志尾部无残留
pend= 扫描。

**注意**：`tools/svc.py` 默认走根 `KRS/Service_Exchange`——沙盒
daemon 必须 `SVC_EXCHANGE_DIR=<dbg>/KRS/Service_Exchange` 才通；
`sandbox.step` 返回是 Element tuple `[tag,val]`（tag 3=stream/4=order），
递归解码再按"首元素为 str 的序偶表→dict"还原。

## 案例：stop-all 报「killed listener」但端口仍占用——Stop-Process 静默失败

### 症状
- `stop-all.cmd` 输出 `killed listener pid <pid> on a Q_A port`，随后
  `WARNING: Service_Base.exe still running` + `ports still listening: 3789`，
  `start-all.cmd` 的 web server 因 3789 被占无法绑定（严格端口模式）。

### 定位手法
- `netstat -ano | grep :3789` 拿 OwningProcess，`Get-CimInstance Win32_Process`
  确认进程仍活——脚本声称已杀的 pid 实际存活，说明 `Stop-Process -Force
  -ErrorAction SilentlyContinue` **吞掉了失败**，而 Write-Output 无条件打印
  「killed」。
- 残留源排查：`Get-CimInstance` 列全部 node.exe/Service_Base.exe 的
  ExecutablePath+CommandLine——确认是**调试会话从仓库开发树手动 spawn 的
  分离进程**（repo `前端网页/app` server + repo 沙盒 daemon），不在 dist 包
  pid 文件管辖内，且分离进程偶发让 Stop-Process 失败。

### 根因
- 脚本 kill 路径全用 `Stop-Process -ErrorAction SilentlyContinue`，失败无回退、
  无校验，输出误导性成功消息；
- 模板与 dist 漂移：`tools/package-service.ps1` 内嵌 here-string 模板即唯一
  真相源，改 dist 副本不改模板则下次打包回退（反之亦然）。

### 修复
- `tools/package-service.ps1` 的 stop-all 模板改加固版：新增
  `Stop-QAProcess(pid,why)`——`Get-Process` 验活 → `Stop-Process` → 300ms
  后仍活则 `taskkill /F /T /PID` 兜底 → 再验，仍活才打 WARNING；
  pid 文件/stray server/cmd 窗口/端口监听四处 kill 点全部走该函数；
  内核重试环内追加 `taskkill /F /T /IM Service_Base.exe` 兜底。
- 同步到 `dist/Q_A_Service_W4.50|W4.51/scripts/stop-all.ps1`（同一字节内容）。

### 验证配方
- 提取模板 here-string 写临时 ps1，
  `[System.Management.Automation.Language.Parser]::ParseFile` 语法校验；
- 对运行中的 W4.51 实例跑 `scripts\stop-all.cmd` → 全进程清零、3789 无
  LISTEN（TIME_WAIT 不阻塞绑定）→ `start-all.cmd` → kernel ping pong、
  web 200、dbg/script 沙盒 daemon 被 web 端 warmDbg 自动拉起。

### 残留与风险
- `taskkill /T` 杀进程树——若监听者是被无关进程附着的 PID 会连带杀子进程
  （Q_A 场景无此形态）；
- 手动从开发树 spawn 的 daemon/server 仍是 stop-all 的清扫对象——调试收尾
  应主动清理，否则用户跑 start-all 会踩同一坑。

#### 二轮复发（期三十五）：「可重复 stop」还需修两处

- **输出被吞**：`Stop-QAProcess` 的 `Write-Output` 与 bool 返回值同走
  success 流，调用方 `| Out-Null` 弃返回值时把「killed/WARNING」一并吞掉
  ——脚本实际杀了但零痕迹，用户误判失败。**函数内消息一律 `Write-Host`**
  （不受输出流抑制影响），返回值仍走管道。
- **保活重生**：web server 的沙盒 keepalive（~10s 定时）会在 daemon 被
  杀后重拉——若 server 漏杀（pid 文件缺失+cmdline 不匹配+监听块静默
  异常），stop-all 离场后 daemon 又回来。脚本顺序因此必须是
  **先杀 server 再杀 daemon**，并在 daemon 重试环后追加
  `Start-Sleep 11s` 的 post-sweep（跨过 keepalive 一个 tick）清掉重生者。
- **验证配方**：start-all → stop-all → 等 15s 查 `svc=0/listeners=0`
  → 立刻再跑一次 stop-all（幂等）→ 完整 start/stop 循环确认
  cmd /k 窗口也被关（`start window` kill 行）。实测两次连续 stop +
  start-all→stop-all 全循环均清零无重生。

#### 三轮优化（期三十六）：stop-all 提速 + dbg 启动即连接

- **卡顿根因**：post-sweep 的 `Start-Sleep 11s` **无条件执行**——干净机器
  也白等 11s；`Get-NetTCPConnection` 全系统快照两次各数秒。
- **修复**：①post-sweep 改条件执行——仅当本轮真的见过 web server
  （`$serverSeen`：pid 文件存活/stray 匹配/监听命中任一）才等，且 11s→4s
  （重生只能来自杀 server 瞬间已在飞的 keepalive tick，spawn 落点 <1s，
  4s 足够）；②监听扫描改 `netstat -ano` 正则解析（<1s）。
  实测：全杀 6.5s（原 ~15-18s）、空跑 1.2s。
- **dbg 连接前移**：`sys-debug.js` 新增 `armBoot`——DOMContentLoaded 后
  待 `QAPluginHost`+`DataSource.mode==='live'` 就绪即跑 `autoStart`
  （ensureSandbox→inspect→inspireStart→refreshTasks 同页签内序列），
  未连上每 5s 重试（≤60 次）。`#sysdbg-root` 常驻 DOM，`bindOnce` 提前
  绑定无副作用；`st.connecting` 防重入。
- **验证（双环境，新规则首次执行）**：node mock 驱动 setTimeout 队列，
  仓库版与 W4.53 打包版 sys-debug.js 均触发 `list→inspect→inspireStart`；
  W4.53 实测 start-all 拉起 3 daemon+web，stop-all 6.5s 全杀无重生。
- **规则**：AGENTS.md 新增「双环境验证（强制）」——任何改动须同时在
  开发环境（仓库）与打包结果（dist）实测通过。

---

## 案例 018（期四十一 / 2026-11-14）：脚本调试「开始调试 / 重置」每次卡 3~4 秒——`sandbox.inspire.start` 全量解法档案挂接

### 症状
脚本语言工作区点「开始调试」或「重置」后，状态栏停在「载入部署中…」约 3.5s；
前端无长帧（无 >120ms 的 rAF 间隔），即**不是主线程卡顿，而是纯等待**。
每点一次重置都重复付这笔钱，体感「卡」。

### 定位手法（关键：拆 op + 拆阶段）
1. **拆 op**：在页面里包 `QAPluginHost.call` 计时（Playwright `addInitScript`），
   打点全部插件调用。实测：
   - 进入调试 / 重置 ≈ 3.4-3.7s，其中 `sandbox.loadTask` 独占 2.7-3.0s；
   - `script-runner.run` 18-42ms、`sandbox.list` 31-54ms、`debug-console.tail` 48-95ms；
   - 单次 `sandbox.step` 76-116ms。→ 瓶颈唯一：`loadTask`。
2. **拆 loadTask**：用 `tools/svc.py` 对沙盒交换目录逐 op 计时
   （`SVC_EXCHANGE_DIR=<sandbox>/KRS/Service_Exchange`）：
   `ping 153ms`(含 100ms 轮询粒度) / `inspire.start 2570-2969ms` /
   `task.register 153ms` / `task.post 153ms` / `step 154ms`。
   → 96% 时间在 `inspire.start`。
3. **拆 inspire.start 阶段**：`--daemon` 的 stderr 落在
   `<sandbox>/x64/Release/daemon_err.log`（**不是** `daemon.log`，那是 stdout）。
   写一个采样线程每 10ms 读该文件新增的 `[` 开头行，与 op 起始对齐，
   得到阶段时间轴：
   - `[TDN] stage=1..3`（teardown/作用域/变量绑定复位）→ 0-35ms；
   - `[IST] qmap-reset` → 35ms；
   - `[FAT] s5slm/s5o/s5r/s5q/s5c/s5d/s5e/s5f` 逐 slot 刷屏 → 226ms 起到 3068ms 结束，
     36 个档案槽 × ~40-80ms = **2.8s 全在解法档案字典挂接**；
   - `[NLB] attach` + `[ENG-PROBE]` 收尾。
   → 结论：`BootstrapAttachInspireSolutionsFunction`（Math_KRS 66055/0x2A0000
   宽扫 slot 40..1023 + MathInit_KRS/Calc_KRS 两库）每次重臂都**全量重建**。

### 根因
`ServiceSandboxInspireStartFunction` 每次调用都无条件执行「解法档案挂接块」：
逐槽 `SolutionArchiveReadFromFolder` → 建 SMIM → `Login`/`Select`/`Put` 进 SMIMD。
注释写的「幂等：已持久化字典的库仅走 Login 探测」并未生效——SMIMD 每轮重建
（`[FAT] s5e addr=` 从 0 重新递增可证），所以 36 个库全部重读重挂。

而**脚本调试根本不需要这些档案解法**：`sandbox.task.register {name, stem}`
用 `.lan/.pi` 脚本 stem 现场物化 SLM 注入 DbgRoutes，执行走 Math **运算字典**
（`math.attach` 直挂的 18 个 UIntAdd/UIntSub…），与档案解法 SMIMD 无关。
系统调试（dbg 沙盒的 archive 路由）才需要它。

### 修复
1. **内核**（`ServiceDaemon.cpp` + `ServiceEngine.cpp`）：`sandbox.inspire.start`
   新增 `params.attach`（默认 1，**向后兼容**），经 `Domain[1]` 传入；
   `ServiceSandboxInspireStartFunction` 读 `DoAttach`，为 0 时整块跳过
   （Math_KRS/MathInit_KRS/Calc_KRS 挂接 + 字典 reload）。
2. **插件**（`plugins/sandbox/main.js`）：`loadTask` 默认 `attach:0`（可用参数
   覆盖）；`warmSandbox` 按沙盒区分——`script` 传 0、`dbg` 传 1。
3. **前端**（`web/js/ide-panels.js`）：`dbg.attach` 会话内保持；`loadDebug`/
   `dbgDoReset` 均带 `attach` 下发；新增**一次性回退**——首次点「下一步」
   24 泵无推进且 `step===0 && attach===0` 时自动切 `attach=1` 重载一次
   （`dbg._attachTried` 防循环），覆盖「脚本引用档案复合解法」的场景。

### 验证配方（双环境）
- 内核层（svc.py 直测）：`attach=1` 3277ms / `attach=0` **160ms**；
  两种模式各跑 2 轮 `inspire.start→register→post→step×8` 全收敛，
  变量序列 `6/7 → 0 → 13 → 4294967295 → 释放` 完全一致。
- 兼容性：dbg 沙盒 `inspire.start {}` / `{"attach":1}` 均 3877ms（完整挂接），
  `{"attach":0}` 157ms —— 默认值未变。
- UI 层（Playwright 真实点击 + op 计时）：
  首次进入调试 3625ms → **1051ms**（loadTask 285ms）；
  重置 3654/3380/3747ms → **~1000ms 含探针 600ms 固定 sleep，实际 ~350-400ms**
  （loadTask 256-290ms）；无 >120ms 长帧。
- 压力：开发树 + W4.57 + W4.58 三处各 6 轮「重置→下一步×4→播放」全收敛，
  终态变量 `13（已释放·最后有效值）`/`4294967295（已释放·最后有效值）`。

### 残留与风险
- `attach=0` 下脚本若引用**档案里的复合解法**（非运算字典）会匹配不上，
  由前端一次性回退兜底；回退后本次会话固定 `attach=1`。
- 系统调试（dbg 沙盒）首次连接仍需 3.9s 完整挂接（后台 boot-connect 完成，
  不阻塞 UI）；若后续也要提速，需按「本次路由涉及库」限定挂接范围。
- 剩余 ~300ms 由 4 次文件交换往返（inspire.start/register/post/step）构成，
  可合并成单个内核 op 再省 ~150ms（未做）。

#### 续（期四十二）：合并 op 落地 + 懒挂接兜底 + 三个踩坑

- **合并 op**：内核新增 `sandbox.loadTask {name, stem, attach, count}`，一次请求内
  依次跑 inspire.start → task.register → task.post → 首帧 step，
  `SvcPackStepRange(ROut, PayPkg, ExtraName)` 把 step 快照 + 任务名一并下发。
  实测 loadTask 159-163ms（四步序列 ~290ms），UI 侧请求数 4→1，
  W4.59 打包实例重置时 86-131ms。
- **坑 1（必须记住）：合并请求里没有主循环的锁孤儿救援**。请求循环每轮会跑
  `QuestionFlowMapRescueOrphan / RecursiveMutexRescueOrphan(KRSWriteMutex) /
  BootstrapWatchdogRescue / SvcSandboxVarBindRescue`；四步序列每次 op 之间都有
  这个空档，合并成一请求后没有——某步留下孤儿锁就整请求卡死（实测 120s 超时，
  日志停在 `[IST] qmap-reset` 之后，daemon 仍能 ping，CPU 4% 空转）。
- **坑 2：不要在请求内手动补跑这套 rescue**。试过在每步前调
  `SvcSandboxVarBindRescue()` 等，结果**第一次能成功、第二次必卡**——
  它会把正在使用的派工标志/线程号复位，破坏在飞状态。正确做法是**保持四步的
  语义边界**：要么不合并，要么合并后**不做** rescue（实测不 rescue 时连续 5 次
  loadTask 全部 153-162ms 正常）。
- **坑 3：诊断脚本传空参数会打到主内核**。`svc.call` 的交换目录取
  `os.environ['SVC_EXCHANGE_DIR'] or 默认`——传 `""` 是 falsy，会回落到仓库主内核
  目录，请求变成 unknown_op 并挂到超时，极易误判成「合并 op 卡死」。定位这类
  问题先 `ls <sandbox>/KRS/Service_Exchange/requests` 与 daemon_err.log 的
  `[LTM]` 阶段指纹（s1 inspire / s2 register / s2b scope-key / s3 post / s4 step）。
- **懒挂接（匹配不上兜底）**：`SvcArchiveAttachBlock(Env)` 把原 inspire.start 的
  档案挂接块抽成独立函数；attach=0 时置 `gSandboxAttachSkipped`，
  step 内「有挂起（dict/route hit）却整轮无派单、无在飞、无业务活」连续 2 次
  才置 `gSandboxLazyAttachPending`，由 handler 在 step 返回后（锁已释放）调
  `SvcSandboxLazyAttachIfPending(Environment)` 补挂接一次并置 done。
  **只置标志不在 step 内直接挂接**——step 持 `gSandboxStepMtx`，挂接要取
  QFMLock，就地调用有锁序风险。
- **验证**：MathCase 3 轮全收敛（loadTask 159-163ms，变量
  `6/7 → 0 → 13 → 4294967295 → 释放`）；开发树 / W4.58 / W4.59 各 6 轮 UI 压力
  全绿；`[LZA]` 计数 0（不误触发）。**残留**：懒挂接的触发条件偏窄
  （Math_KRS 的档案解法与运算字典重叠，构造不出「只在档案里」的用例），
  脚本引用档案复合解法时仍主要靠前端一次性回退（重载 attach=1）。
  彻底方案是让 SMIMD 跨 inspire.start 复用（注释所称「幂等」目前不成立，
  每轮 `[FAT] s5e addr=` 都从 0 重新递增），风险较高未做。

---

## 案例：kb.obj.create 长期失败 + 登记/依赖持久化丢失（期四十三，2026-11-14）

**背景**：为亚里士多德三段论建四个新逻辑知识库，`kb.obj.create` 在 Math /
MathInit / Calc / 新建库上随机报 `kb_obj_failed`，`[OPAV] kbobj code=0xE06D7363`；
新库 `kbase.list` 显示 `context=65281`（未挂载哨兵）；重启后新登记项消失。

**四项独立根因（必须一起修，缺一仍失败）**

### 1. Login 非幂等 → 同库第二次 create 必失败

- **症状**：同一库第一次 create 成功、第二次起必 `kb_obj_failed`；`[KBO] s2`
  打印后无 `s3 put-ok`，即失败在 `CoreKRSContextPutElement`。
- **定位手法**：在 create 分支插入阶段指纹 `[KBO] s1/s2/s2a/s2b/s2c/s2d/s3/s4/s5`，
  把 `LoginElementEnvironmentSearcherFunction` 单独包 SEH 薄壳打印 `[KBO] s2a-av
  code=...`。结果：`s2a login-in` → `s2a-av code=0xE06D7363`（C++ 异常，非 AV）
  → `s2b login=0` → `s2c put-in` → `s2d put-done` → `s3 put-ok`。**Login 抛异常
  但 Put 成功，create 就成功**——说明之前是 Login 抛异常直接冒泡到 SEH 外层被
  判失败。根因是「对象已存在时 Login 抛重复登录异常」。
- **修复**：`CoreKRSLoginProbe()`（`__declspec(noinline)`，`__try/__except` 包
  Login），异常视为"已登录"继续 Put。**MSVC 陷阱：`__try` 不能与需要析构的对象
  共存于同一函数（C2712）——必须抽独立薄壳函数**。
- **验证**：Math / Calc / MathInit / Epi_Schema / Epi_Sources 各连续 3 次 create
  全部 True。

### 2. 合并库写盘有损 → 对象大批丢失（最危险，会损坏既有库）

- **症状**：`kb.obj.create` 成功后 `merged.txt` 被 trunc 重写，对象数骤降
  （Math 595→442、DocManual 16674→43 字节、Epi_Arguments/Filter 几乎清空）。
- **定位手法**：`git status --short KRS` + 逐文件对比 `git cat-file -s HEAD:<path>`
  与当前大小，`LOST` 标记即受灾文件。**任何 KRS 探测前先确认 git 干净，可一键
  `git checkout HEAD -- <path>` 恢复**。
- **根因**：合并库持久化走 `CoreKRSSnapshotMergedIfNeeded` → 快照取自语境
  "已登录对象"全量重建（`CoreKRSBuildMergedRecords` 按 ISID 区间枚举）。库未完整
  挂载 / ISID 区间有洞 / 对象在语境外时，快照为空或残缺，`CoreKRSWriteRecordsToFile`
  是 `ios::trunc` 写 → 直接清空整库。
- **修复**：写盘前比对文件既有记录数与新快照记录数，`Op != 2（删除）` 且
  `NewN < OldN` 时**拒绝写盘**并打印 `[MPS] skip-shrink old=.. new=..`。
- **验证**：Math 保持 87635 字节不被截断，`[MPS] skip-shrink` 正常触发 3 次；
  正常增长（新增对象）不受影响。

### 3. 依赖（DependOrder）不持久化 → 重启后 `depends=[]`

- **症状**：`assist.kb.create` 建库后内存里 `depends=[65791,65913]` 正确，重启全变
  `[]`；L04 更严重（旧登记项残留导致 offset 冲突、put 失败）。
- **定位手法**：`kbase.list` 对比重启前后 `depends`；`[REG] top=.. entry=..`
  确认登记项分配。
- **根因**（三层）：
  1. `assist.kb.create` / `ws.kb.create` **都不支持依赖参数**，`CoreKRSRegisterServiceFunction`
     只读 Range[0..3]（名/文件夹/相对地址/Dll），从不读依赖；
  2. 参数解析用错 API——`SvcField()` 期望**类型包**，而 op 层拿到的是**已解包序**，
     必须用 `SvcWsParam()`（`TPType`/`TPContent` 取）+ `TPType==4`（TagOrder）遍历；
  3. 依赖有**两条独立通道**：内存态 `LoginCoreKRSDependFunction`（写
     `CoreKRSD_DependOrder` 槽，`kbase.list` 读这里）与持久化 `KRIR 0x06 字段`
     （`CoreKRSDependOrderToInformation` 编码进登记记录）。**只写内存态重启即丢**。
- **修复**：`assist.kb.create` 增加 `depends`（`SvcWsParam` 解析 UInt 数组）→
  Range[5] → 登记函数两侧都写：`LoginCoreKRSDependFunction`（内存）+ `EInfo.Depend`
  经 `CoreKRSDependOrderToInformation`（KRIR 持久化）。
- **坑**：`CoreKRSDependOrderToInformation` 直接写 `Information.KeySpace`，调用前必须
  `ZeroElementFunction`；且构造超索引用的临时 UInt 元素**不能在循环里提前 Release**
  （use-after-free → `[GV] av=addr=0 write=1` + `[FATAL] code=0xC0000005`）。
- **验证**：新建探测库 → 重启 → `depends=[65791, 65913]` 完整保留；四逻辑库重启后
  `depends` 全部正确。

### 4. 建库/清库顺序陷阱

- 残留登记项（无目录）会占住 offset 段 → `assist.kb.create` 报 `offset_collide`；
  且 `epi_lib.ensure_lib` 若按名字找到残留项会**直接复用**（不重建），表现为
  "对象数翻倍"或 "put 失败在固定 SI"。
- **正确清库顺序**：`assist.kb.unregister {entry}` → 确认 `kbase.list` 无该名 →
  `rm -rf KRS/<dir>` → 删 manifest → 再建。备份目录**必须移出 `KRS/`**（`offset_collide`
  扫描 `KRS/*` 下所有 `*.txt`，`KRS/_bak_*` 会误判冲突）。
- **状态口径**：`kbase.list` 的 `objects` 是累计口径（含历史空洞），
  `kbase.objects {context}` 的条数才是当前真实对象数。

**沉淀的可复用诊断顺序**：① `[KBO] s1/s2` 有 `s3` 才算 Put 成功 → ② 无 s3 查 Login
（SEH 薄壳） → ③ `[MPS] skip-shrink` 查写盘防丢 → ④ `git status KRS` + `git cat-file -s`
查数据损失 → ⑤ 重启对照 `depends`/`context` 查持久化 → ⑥ `[REG] top/entry` 查 offset 冲突。

### 5. 「同一实例连续 create/remove 会把字典读坏」——既有缺陷，先撇清责任再排查

- **症状**：`kb.obj.create` 开始报 `kb_obj_failed`，随后 `kbase.list` **字段退化**为
  `{id,name,kind,objects,path}`（**无 `context`/`mounted`/`depends`/`totalSize`**）——
  这是走了 `BuildKbaseList` **目录扫描兜底**的指纹，说明 `ServiceKBaseListFunction`
  读内核字典失败。日志对应 `[OPAV] kbobj code=0xC0000005` / `0xE06D7363`。
- **触发**：同一 daemon 实例内**连续**做 create / remove（尤其叠加 archive）后出现；
  **重启即恢复**，干净启动后的首次操作各库都成功。
- **关键排查手法（本轮用来撇清"是不是我改坏的"）**：
  ```
  git stash push -- <改动的 cpp>            # 暂存本轮全部改动
  MSBuild Service_Base.vcxproj -p:Configuration=Release -p:Platform=x64
  cp <构建产物> x64/Release/ && 重启 daemon && 跑同一批 create/remove
  git stash pop                             # 恢复
  ```
  HEAD 版 exe 复现出**完全相同**的失败 → 与本次改动无关，是数据/既有状态问题。
  **不这么做就无法区分"我引入的回归"和"既有的脏状态"，容易白改一通。**
- **配套纪律**：每次实验后 `git status --short KRS` + 逐 merged.txt 比对
  `git cat-file -s HEAD:<path>` 判 LOST；发现 LOST 立即
  `git checkout HEAD -- KRS/<lib>/merged.txt`（本轮两次靠此恢复 Math/DocManual 等）。
  另：`kbase.list` 掉兜底时**不要**把它当作"库没了"，先重启再判。

## 案例：ws.sol.archive 归档后 ISID 未持久化 → 重启/换实例即不可达（期四十三）

- **症状**：`ws.sol.archive` 返回成功（含 `archiveSI/cursorSI/endSI`），同进程内
  `ws.sol.list` 显示 `hasLan=1 hasPi=1`；但**另一实例或重启后**同一 archiveSI 查不到
  （`hasLan=0`）、`kbase.object {context,si}` 返回 `pairs=0`。
- **定位手法**：① 两边比对归档产物文件（`KRS/<lib>/*.txt` 48 个文件 md5 全一致）→
  排除文件同步问题；② `kbase.objects {context}` 取 `max(si)`，看是否覆盖 archiveSI——
  未覆盖即 ISID 区间末端未扩展；③ 比对 `KRS/KRS_Base/65558.txt` 两边 hash 一致 → 排除登记表。
- **根因（三处串联，2026-11-14 深挖后修正）**：早先记录的「op 分支没写回登记项」
  不准确——`WorkshopSolutionArchiveFunction`（`Workshop_Base/h.cpp/Workshop.cpp`
  成功分支）**本来就写了扩区代码**，真正的断点在三处：
  1. **扩区对 merged 库是静默 no-op**：它调
     `Ws5Detail::ExtendObjectRanges(Folder+"\\"+(Off+1)+".txt", CQ, 1, BeginSI, EndSI)`
     与 `+(Off+3)+".txt"`，而 `ExtendObjectRanges` 第一行 `ReadObjectFile(Path, Obj)`
     读不到就 `return false`（无日志）。merged 库目录里只有 `merged.txt` +
     `_version.txt` + 归档 `<SI>.txt`，**根本没有 `<Off+1>.txt`/`<Off+3>.txt`**。
     判断手法：`ls KRS/<lib>/ | grep -E '^(<Off+1>|<Off+3>)\.txt$'`。
  2. **`CoreKRSExtendContextObjectEnd` 的 merged 分支空转**（`Fast_CMD/h.cpp/
     Dictionaries_CMD.cpp`，`ReadKRSMergedFileDictionariesFunction(ContextSuperIndex,
     MInfoE)` 命中后）：只 `Ok = true;` 放了 MInfoE 两个槽，**从不写盘**。
     它上一行 `PutIntentionalityObjectFunction` 改的只是**内存 ISID 槽**——所以
     同进程内 `ws.sol.list` 立刻能读到（`hasLan=1`），重启即回落。
  3. **即便重写 merged 快照也装不进归档对象**：`CoreKRSBuildMergedRecords` 按 ISID
     区间枚举「**已登录语境**」的对象，而归档只把 `<SI>.txt` 写进文件夹、**不登录语境**，
     快照里没有它们。这是「归档对象 ≠ KRS 常规对象」的语义鸿沟，也是彻底修复的真正门槛。
  另一处易误判：`SolutionArchiveReadFromFolder` **读的是文件**（`ReadObjectFile(Dir+
  <SI>+".txt")`）不经语境——所以归档对象不需要登录语境就能被读，缺的只是 ISID 覆盖。
- **临时对策（当前采用）**：在**每个目标实例内各自 archive 一次**（dist 实例内归档得
  archiveSI 3276939 并在本进程可用）；把方案源文件 `.lan/.pi` 随包分发，
  首次运行或部署脚本里执行一次归档。
- **已落地的零风险防线（务必保留）**：`ws.sol.archive` 归档写入后立刻用
  `ServiceKBaseObjectFunction` 读归档根 SI 校验可达性，不可达即
  `err=archive_unreachable` + `[ARC] unreachable ctx=.. arch=.. endSI=.. pairs=0`。
  **改动前该场景静默返回 `ok=True`**，只有重启后才发现不可达——这是最值得先做的一步。
- **后续尝试与失败教训（`kb.obj` `Op=5`）**：新增“只推进 ISID 末端”的 Op（复用
  `CoreKRSIsidExtendEnd`+`CoreKRSExtendContextObjectEnd`，单调前进不打洞），由 op 侧
  `SvcWsFolderToEntry(LI.Folder)` 反查 entry 后调用。
  - 内存扩区**成功**（`[ISE] top=3276890 end=3277034`），但重启回落 → 印证根因 2。
  - 修根因 2（merged 分支改为 `CoreKRSBuildMergedRecords`+`CoreKRSWriteRecordsToFile`
    写盘）立刻触发 **`[OPAV] kbobj code=0xC0000005`**：该函数作用域内只有 ISID 的
    **视图** `Object`，与 `CoreKRSBuildMergedRecords` 的元素所有权/释放语义冲突。
    **已回退该改动**，并把 `Op=5` 改为默认关闭、需显式 `isidExtend=1` 才启用
    （保留能力、不默认冒险）。
  - 结论：**不要在 op 侧给 merged 库拼 ISID 落盘**；正确方向是让归档对象也走
    「登录语境 + 常规对象持久化」（即把归档序列化拆成 KRS 对象），或让
    `CoreKRSBuildMergedRecords` 能覆盖归档 SI 区段。两者都是存储语义级改动。
- **未做（记录）**：上述语义级修复。若要做，验证矩阵至少包含：归档→重启→
  `ws.sol.list`/`kbase.object` 双查→重复归档幂等→删除方案→非 merged 老库归档→
  启动自举链（`BootstrapKRSArchive` 也走同一 archive 函数）→ 开发树+dist 双环境。
- **判读要点**：`ws.sol.list` 的 `hasLan/hasPi` 反映的是**该实例内存 ISID 内可达的**
  归档内容，不是文件是否存在——排查时务必先确认 `max(si) >= archiveSI`。
- **操作纪律（血泪）**：动这块时**每轮实验后立刻 `git status --short KRS` +
  逐 `merged.txt` 比对 `git cat-file -s HEAD:<path>`**。本轮两次触发大库截断
  （Math 595→437、merged 87635→64747；DocManual/Epi_Arguments/Filter 同类），
  均靠 `git checkout HEAD -- KRS/<lib>/merged.txt` 恢复（最终 `LOST count 0`）。
  现有 `[MPS] skip-shrink` 护栏**未覆盖全部写盘路径**——实测截断发生时日志里
  既无 `[MPS]` 也无 `[ISE]`，说明另有写路径绕过它，不可假定护栏够用。

## 案例：清理"测试方案/重复归档"时用 kb.obj.remove 删除归档根 → 截断 merged 库（期四十四）

- **症状**：用 `kb.obj.remove {entry, si}` 逐个删除归档根及其 15 个伴随对象（清理重复归档），
  操作全部返回 `ok=True`，但随后 `git status KRS` 比对发现
  **Assist 14140→12171、Filter 14465→509（几乎清空）、Math 87635→59430** 三个库被截断。
  且**日志里没有 `[MPS] skip-shrink`**——护栏完全没介入。
- **根因**：`kb.obj.remove`（Op=2）走 `CoreKRSContextLogoutObject` 摘对象，随后 merged 库
  走快照重写；快照按"已登录语境"枚举，删完对象后语境变小，`trunc` 重写即缩水。
  之前加的 `[MPS] skip-shrink` 只覆盖 `CoreKRSObjectOpServiceFunction` 里
  `PersistOp != 2` 的分支——**删除路径（Op==2）被显式豁免**，因此护栏失效。
- **致命点**：**平台自带的四个库（Workshop_KRS/Assist_KRS/Filter_KRS/Math_KRS）
  全部是 merged 存储**（目录里只有 `merged.txt`，没有任何独立 `<SI>.txt`），
  一旦截断没有逐文件副本可回退，只能靠 git。
- **恢复**：`git checkout HEAD -- KRS/<lib>/merged.txt` 立即还原（本轮三库全恢复）。
- **正确结论：不要用 `kb.obj.remove` 清理归档对象。** 原因有二：
  ① 删除路径绕过写盘护栏，会截断 merged 库；
  ② 归档对象本来就"不登录语境"（只写 `<SI>.txt`），删除却去摘语境，语义不匹配。
  对**新建库**（如 Logic_*，有 git 兜底且对象数少）若确要清理，可行做法是
  **只删 `<SI>.txt` 文件**（`ws.sol.list` 按文件扫描），不动语境。
- **判定"某个库是不是 merged"**（决定能否安全动它）：
  `ls KRS/<lib>/*.txt` —— 只有 `merged.txt`/`_version.txt` 即 merged；
  有大量 `<SI>.txt` 才是逐文件形态。
- **审查项目的正确顺序**（本轮验证有效）：
  ① 用 `ws.sol.list {context}` 全库扫描会列出**该段所有有名对象**（本轮 1643 个，
  绝大多数是普通知识库对象）——**不能直接当方案清单**；
  ② 真方案以散文件为准：`KRS/Data/KRS_Solution/*.lan|*.pi`（+ `cases/` 子目录）；
  ③ 与归档对账时按"名字在散文件集合内"过滤，才能得出真实的归档/未归档/重复。
- **报告工具**（已入库，可复用）：`tools/sol_inventory.py`（散文件↔归档对账）、
  `tools/sol_dups.py`（重复归档根统计）、`tools/sol_doc_audit.py`（文档↔文件↔手册三方核对）。

## 案例：ShowStream 汉化审查 + 内核库测试登记残留清理（期四十五）

- **审查口径（关键，别用错判据）**：`ShowStream` = 库段基址 +4 槽，即前端显示名；
  中文源 = 质性 **786464**。`kbase.objects {context}` 返回的 `name` 字段**就是
  ShowStream 值**——一次调用拿全库（0.16s），不必逐对象查 `kbase.object`（那样 5008
  个对象要跑几分钟）。`--deep` 才逐对象比对 786464。
- **必须排除的"按名匹配键"（汉化率统计要剔除，否则严重低估）**：
  - `doc:*` 文档路径键（858 个，如 `doc:kernel:Doc/MD/xxx.md`）
  - `epi:set:*` 集合对象键（31 个，`epi_lib` 按名匹配）
  - 方案档案名 / Map 名（92 个，如 `MathAttachInspire`、`BootstrapInspireLoop`）
  - 无显示名的结构对象（1380 个，本来无 ShowStream）
  这些**按项目约定保留原文**（见 `tools/showstream_fill.py` 文件头）。
- **实测结论（2026-11-14，清理后 4908 对象）**：
  无显示名 1380 / 含中文 2470 / 纯 ASCII 1058 → **有显示名者汉化率 70.0%**。
  **`--deep` 只查出 10 个"有中文源但未写入"的，全是 `epi:set:*` 集合键——
  属于约定保留，不是缺陷。即：该汉化的都已汉化。**
- **顺带挖出的真问题——内核库测试登记残留**：`ctx2`（KRS_Base）里 **93 个对象集中在
  连续 SI 区间 65644..65742**，全是历次建库测试留下的库登记记录
  （`TestKb_KRS`/`FeKb_KRS`/`AutoKb_KRS`/`WsKb_KRS`/`FixKb_KRS`/`LanKb_KRS`/`DbgKb_KRS`/
  `RmKb_KRS`/`CnKb_KRS`/`XrefKb_KRS`，各带"启动信息/文件夹地址/相对地址"子对象）。
  - **判据**：`min/max SI` 看是否连续成段，再确认段内**没有非测试对象**、且
    `65558.txt` 中 `struct.pack('<I',si)` 不存在（未被登记表引用）→ 整段可删。
  - **KRS_Base 是逐文件形态**（221 个 `<SI>.txt`），**只删文件是安全的**，
    不必调 `kb.obj.remove`（那会触发 merged 快照重写）。
  - 结果：内核库对象 217→**116**，重启后 51 库全在、`kbase.list` 有 `context` 字段
    （非兜底）、四逻辑库与 Math/Filter 对象数不变、三方案编译通过、`LOST count = 0`。
- **反例教训**：探测残留（`_kbo_p_*`/`_v_*`/`_c_*`/`_t`，共 13 个）位于
  **merged 存储**库（Assist/Epi_*/SetTheory/Form/MathInit/Calc/Logic_*），
  **不能删**——`kb.obj.remove` 会截断 merged 库（见上一条案例）。宁可留着。
- **工具**：`tools/showstream_audit.py`（普查 / `--deep` / `--lib` / `--fix`）、
  `tools/showstream_fill.py`（官方补名工具，只补 unnamed、不动已有名）。

## 案例：依赖判定需区分两类 + 连接信息对象落布尔类型（期四十六）

- **需求口径**：依赖 = 「意向性依赖」OR「脚本语言依赖」。
  - 意向性依赖：本库意向性对象引用了其他库的对象。
  - 脚本语言依赖：本库解决方案（.lan）使用了其他库提供的映射。
  - 落位：每库一个「连接信息」对象（`ConnInfo`/`连接信息`），满足哪类就写
    `q=66170`/`q=66171` + 布尔质料 true；**不满足则不写槽**，读取时未见即 false。
- **判定实现要点**：
  1. `kbase.objects {context}` 返回的 `refs` 字段**已含跨库引用**（如 `0xf0006`
     指向 Epi_Justification 段），不必逐对象调 `kbase.object`——后者 5008 对象要跑几分钟。
  2. **不能用「SI 段基址」判归属**：实测 `Form_KRS` 与 `Epi_Schema` **段重叠**
     （同为 `0xC0000`，共占 29 个 SI），按段判定会把 Epi_Schema 的引用误记成 Form_KRS。
     必须用「精确 SI → 库」映射，共占时取该 SI「size>0」的一方，仍并列则判歧义不计依赖。
  3. 脚本依赖：`方案节点映射名 ∈ 其他库已归档方案名`，并剔除平台原生映射黑名单
     （`CopyElement`/`ServicePack`/`Bootstrap*` 等），否则会误报。
- **内核库无法用 `kb.obj.*` 写**：内核库（entry=2）不在 `kbase.dirs`，没有登记项，
  `CoreKRSObjectOpServiceFunction` 的 `EntryFromEntryU` 解析失败 → `kb_obj_failed`。
  **修法**：给 `kb.obj.create/put` 加可选 `context` 参数，走新增的
  `Op=6`（内核库建对象：`CoreKRSBaseTopSI` → `CoreKRSExtendBaseObjectEnd`×2 →
  `CoreKRSWriteObjectToFolder` → `CoreKRSContextPutObject`）与
  `Op=7`（内核库写槽，含类型化质料 Bool/UInt/SI 与字节流）。
  注意 `ServiceDaemon.cpp` 里有**两处** `kb.obj.*` 分支（旧的无用、`ParamsOut` 版生效），
  改错那处会「改了没生效」。
- **布尔质料的坑**：`svc.py` 的 Python `True` 被编成 **bool 标签**，而服务端原用
  `SvcWsUIntParam` 读取（只认 UInt 标签）→ 取到默认 0，**写 true 实为 false**。
  必须加 `SvcWsBoolParam`（兼容 bool/UInt 两种标签）。
- **读回类型**：`kbase.object` 只有 `si`/`bytes` 两分类，布尔质料存为 1 字节 0/1
  （`\x01`=true）。判真应按「1 字节且首字节非 0」，不要死等 `t=="bool"`。
- **`[MPS]` 护栏判据必须逐 SI**：原「新快照记录数 < 文件记录数就拒写」过粗——
  语境暂缺对象时（Math 快照 438 / 文件 595）会把「新增一个对象」的正常写盘也永久拒绝，
  表现为「create 成功但重启即丢」。改为**逐 SI 比对：允许新增，文件已有的 SI 不得消失**
  （`lost>0` 才拒写，并打印 `[MPS] skip-shrink old=.. new=.. lost=..`）。
- **残留（未解决）**：`服务/工作坊/意向性探究方法/筛选辅助/数学` 5 个库的 merged 快照
  只覆盖部分语境对象（Math 438/595，SI 有 4 段空洞共 327），新增 ConnInfo 无法安全落盘
  （`lost=157` 被护栏正确拦住）。这些库的 ConnInfo 只在内存、重启即失。
  根因是**归档/建对象后 ISID 区间与语境对象集不一致**，属既有存储问题，
  修它需要动 merged 快照枚举逻辑，风险高，未做。其余 **46 个库已正确落盘**。
- **工具**：`tools/kb_depend_audit.py`（判定 + `--apply` 写连接信息）、
  `tools/kb_depend_verify.py`（判定↔读回一致性校验）、
  `tools/kernel_depend_types.py`（建两个类型对象）。

## 案例：stop-all 杀不掉 web server（`could not kill pid ... listener on Q_A port`）

- **症状**：`stop-all` 打印
  `WARNING: could not kill pid <N> (listener on Q_A port) - try an elevated shell.`，
  随后 `ports still listening: 3789 - web server will fail to bind.`，
  导致再次 `start-all` 时 web server 绑不上端口。
- **第一件事：先查那个 pid 是谁**（不要直接按提示去开管理员 shell）：
  ```powershell
  Get-CimInstance Win32_Process -Filter 'ProcessId=<N>' | Select ProcessId,ParentProcessId,Name,CommandLine
  ```
  本轮真凶是 **`node server.js`**（手工/脚本裸起的 web server，父进程是 bash）。
  这类进程有两个特征让旧脚本完全失明：
  1. **cmdline 是裸 `server.js`**，不含 `server\server.js`；
  2. 启动脚本/手工方式常带**反斜杠路径**。
- **根因（两个叠加）**：
  1. **正则写错**：`'server[\/]server\.js'` —— .NET 正则里字符类的 `\/` 就是转义的
     `/`，**`[\/]` 只等于 `/`**，所以 `server\server.js`（Windows 反斜杠）和
     `node server.js`（裸）**全都不匹配**。必须写 `[\/]`。
     验证配方：`'node server\server.js' -match 'server[\/]server\.js'` → True；
     用旧写法 → False。
  2. **兜底没兜住**：listener 扫描虽然抓到了 pid，但 `Stop-QAProcess` 只试
     `Stop-Process` + `taskkill` 两步就放弃；某些时刻这两步都会静默失败
     （本次实测同一条命令在另一时刻又能成功——属偶发，不是权限问题，
     当前 shell 是 elevated，拷问权限会走错方向）。
- **修复**（`tools/package-service.ps1`，唯一真相源，改完重新打包分发）：
  1. 匹配改 `server[\/]server\.js`；
     另加**裸 `server.js` 分支**——但只在「该 pid 确实监听 Q_A 端口(3789-3809)」
     时才认（`$listenerPids -contains $pid`），避免误杀别的 node 项目。
  2. `Stop-QAProcess` 增加**最后手段** `Invoke-CimMethod -MethodName Terminate`
     （Win32_TerminateProcess，对 Stop-Process 失败的进程常有效）。
  3. 失败时打印可诊断信息 `name/ppid/owner/me`，而不是只让人去开管理员 shell。
- **验证（双环境）**：
  - 造场景：`cd 前端网页/app/server && node server.js`（裸形态）→ 确认 3789 被它占用；
  - `stop-all` → `[stop-all] killed stray web server pid <N>.`，`3789=0 node=0`；
  - 完整循环：`start-all`（3789 监听 + 3 daemon + HTTP 200）→ `stop-all`
    （全清，无残留）→ **再 `start-all`（端口能重新绑定，HTTP 200）**；
  - 幂等：空跑 `stop-all` 2s 返回；连停两次不报错；15s 后无重生。
- **教训**：看到「could not kill … try an elevated shell」不要照单全收——先确认
  pid 身份与 cmdline，再看是**匹配漏了**还是**终止手段不够**，两者都修才不复发。

## 案例：知识库分离审计——「依赖服务知识库」的判定与服务库分离（期四十八）

- **最易踩的坑：两类 `Service*` 必须分清**
  `.lan` 里出现的 `ServicePack / ServiceFormSubmit / ServiceFormReceipt /
  ServiceOrderItem / ServiceRespond / ServiceResponseMake / ServiceRouteDomain /
  ServiceGateMark / ServiceInspectQFlow ...` **不是服务知识库提供的映射**，而是
  引擎内建（`SvcPMapTable`，`Service_Base/h.cpp/ServiceEngine.cpp`），任何脚本都能用，
  等同 `CopyElement`。只有「名称命中服务知识库(entry 65623)已归档方案」才算
  **依赖服务知识库**（`ServicePing/ServiceEcho/ServiceShutdown/ServiceDefault/
  ServicePost/ServiceInspireLoop/SvcLoopPost`）。
  不先分清这一点，会把「用了表单提交」误判成「依赖服务库」，结论全错。
- **分层判定手法**（`tools/sep_audit.py`）：解析 `.lan` **第二块（后置图）**，
  取节点映射名与状态词：
  - 含 `ServiceFormSubmit`+`ServiceFormReceipt` 或 `ServiceRoute*` → **L3 执行**
  - 含 `Untractable` 但无上述链 → **L2 交互**（等待外部）
  - 其余 → **L1 基础**
- **实测结论**：51 库中只有 `Calc_KRS` 的 2 个方案是 L3
  （`CalculatorStart`/`CalcResultForm`），`CalcCompute` 是 L1；
  `认识论概念知识库` 存有同方案的**错位副本**（引用 917520 等 Calc 段 SI）；
  **全库 L2 为 0**——说明现有大型任务尚未采用「投递—捕获」模式。
- **分离执行的两个硬点**：
  1. **dbg 沙盒的档案挂接是硬编码列表**（`SvcArchiveAttachBlock` 里
     `NewLibs[][2]`）。新服务库不加进这个列表，其方案在 dbg 沙盒里**永远不被挂接**，
     投递的任务键就仍指向旧库副本。加完要**同步沙盒的 exe 副本**
     （`前端网页/app/data/sandbox/{dbg,script}/x64/Release/Service_Base.exe`，
     否则跑的还是旧二进制）。验证看 `[NLB] attach <entry> -> 1`。
  2. **同名方案并存时后挂接者覆盖先挂接者**：把服务库排到列表首位**不够**
     （实测 `task.list` 仍返回旧 SI 917544）。必须真正从原库摘除。
- **致命教训：归档对象不是等距 16 槽**。
  我按「每个归档根占 16 槽」的假设删 `range(root, root+16)`，
  实际 `Calc_KRS` 的三个归档根是**连续档案槽** `917544 / 917545 / 917546`
  （base+40/+41/+42），于是把夹在中间的 `CalcCompute` 一起删了。
  **正确做法**：先用 `ws.sol.list {context}` 拿到**每个方案的真实 archiveSI 列表**，
  再只删「该方案自己的那一组」（每组 = 根 + 其伴随对象，跨度**从相邻根的差值推断**，
  不要假定 16）。删除前必须：
  - `cp merged.txt _krs_bak/<lib>_merged_before_sep.txt`
  - 记下 `git cat-file -s HEAD:<path>` 作为基线
  - 删后立即 `ws.sol.list` 核对**保留下来的方案仍在**
- **恢复配方**：`cp _krs_bak/..._before_sep.txt KRS/<lib>/merged.txt` → 重启 daemon
  → `ws.sol.list` 核对三个方案全部回归 → 比对字节数与 HEAD 一致。
  本轮靠此完整回滚（`LOST=0`，`CalculatorStart/CalcCompute/CalcResultForm` 全在）。
- **`ws.sol.archive` 的 entry 参数**：按文件夹 basename 反查登记项在**新建库**上
  恒返回 0（`[ISE] entry=0`），导致 `isidExtend` 不生效、归档返回
  `archive_unreachable`。已给该 op 加显式 `entry` 参数（优先用参数，回退反查）。
  另：`archive_unreachable` **不代表归档不可用**——`SolutionArchiveReadFromFolder`
  直接读 `<SI>.txt` 文件，不经语境，重启后 `ws.sol.list` 仍能看到归档。

## 案例：新建服务库的归档不被挂接——两处硬编码白名单（期四十九）

- **症状**：新建 `Calc_Service_KRS`（offset `0x340000`）并成功归档 L3 方案后，
  `[NLB] attach 66175 -> 1` 显示挂接成功，但沙盒 `sandbox.task.list` 里
  **没有**该库的方案；把原库同名方案删掉后，任务键**直接消失**（不是切换到新库）。
- **两个根因（都在 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`，均无任何错误提示）**：
  1. **`FilterSegFolder(Seg)` 是段→文件夹硬编码白名单**（`switch` 返回 KRS 目录名）。
     未登记的段返回 `nullptr`，`BootstrapAttachInspireSolutionsFunction` 里
     `if (SegFolder == nullptr) { ...; return true; }` ——**返回 true 但什么都不做**。
     新建库不登记这里，等于永远不被挂接。
  2. **`WideSlotScan` 也是硬编码段表**：
     ```cpp
     const bool WideSlotScan = (OffU == 0x2A0000u || OffU == 0xC0000u ||
                                OffU == 0xD0000u || OffU == 0xE0000u);
     const unsigned int SlotBegin = WideSlotScan ? 40u : 41u;
     const unsigned int SlotEnd   = WideSlotScan ? 1023u : 44u;
     ```
     窄扫描**从槽 41 开始**，只到 44。新库的首个归档在**槽 40**时被完全跳过——
     表现为「同一库里第二个归档挂上了、第一个没挂上」（我这边 `CalcResultForm`
     在槽 41 挂上了，`CalculatorStart` 在槽 40 被漏掉）。
- **修复**：两处都加 `0x340000 -> Calc_Service_KRS` / `0x340000u`。
- **验证配方**（缺一不可）：
  1. `sandbox.inspire.start` → 看 `[NLB] attach <entry> -> 1`（只代表调用返回，**不代表**纳入）
  2. `sandbox.task.list` → 检查方案名是否出现，且 **`si` 与 `dict` 属于新库**
     （新库的 `dict` 是另一个 SI，如 `3440896` vs 旧库 `950528`——这是区分同名方案
     到底来自哪个库的唯一可靠方法）
  3. 删原库同名归档后再查 `task.list`：任务键应**仍在**且 `si` 指向新库
- **同类陷阱**：沙盒是**独立副本**（`webapp/app/data/sandbox/{dbg,script}/`），
  仓库改了内核 exe 与 KRS **必须同步两份副本**，否则测的是旧环境。
  沙盒 KRS 常是几天前的快照，`merged.txt` 大小与仓库不同即为未同步。
- **有效的执行顺序**（本轮终于跑通）：
  ① 先打通挂接（两处白名单）→ ② 验证新库方案出现在 `task.list` 且 si/dict 正确
  → ③ 才删原库同名归档（`kb.obj.remove` 删**根对象**即可，不必碰 15 个伴随对象）
  → ④ 再验证 `task.list` 仍能查到、端到端跑通。
  **顺序颠倒就会得到「功能消失」而不是「分离完成」。**

---

## 源码交付包：`git ls-files` 不够用（源码包 ≠ 追踪清单）

### 症状

按 `git ls-files` 导出源码包，交给另一台机器解压后**编译失败**：

```
DebugTool\h.cpp\Debug_BaseTool.h(2,9): error C1083:
  无法打开包括文件: "All_H.h"
```

但该文件在原作者工作区里明明存在。

### 定位手法

1. **先看体积比**：工作区 5 GB，而 `git ls-files | xargs du -ch` 只有 16 MB。
   说明绝大多数体积是构建产物/日志/实验副本，不该进包；但也提示
   "追踪清单可能不等于必需清单"。
2. **构建验证要放到干净副本里**，不要在原仓库里验证（原仓库有残留产物会
   掩盖缺失文件）。
3. 缺失时用 `git status --ignored --short` 对照：

```powershell
git status --ignored --short | Select-String '\.(h|cpp|vcxproj)$'
```

   `!!` 开头的行就是"被忽略但存在"的文件。

### 根因

`.gitignore` 用的是 **Visual Studio 官方模板**。模板里的
`[Dd]ebug/`、`[Rr]elease/`、`x64/` 等规则是给普通工程用的，而本项目的
源码里确实存在名为 `All_H.h` 这类**恰好命中模板规则**的文件，于是被静默
忽略、从未提交。

同类受害者：
- `DebugTool/h.cpp/All_H.h` —— 编译必需
- `.devin/config.local.json`、`.devin/mcp_config.local.json` —— 智能体资产
  （`*.local.json` 也常被模板忽略）

### 修复

打包清单改为三重：

```
追踪文件(git ls-files) + 忽略扫描(源码目录里被忽略的代码文件) + 显式补充清单
```

忽略扫描的目录**要限定在源码目录**（`DebugTool/`、`Math/`、`Service_Base/` 等），
**不要把 `tools/` 和 `_semtest*/` 纳进来** —— 那些是一次性探针脚本和实验
副本，混进来会污染交付包。

实现见 `tools/build-source-kit.py`。

### 验证

**必须解压到干净目录后从零构建**：

```
MSBuild Q_A.sln -p:Configuration=Release -p:Platform=x64 -m
```

判据：`error ` 计数为 0，且 8 个 exe 全部生成；再启动
`Service_Base.exe --daemon` 用 `service.ping` 确认能跑，用 `kbase.list`
确认知识库能被加载。

### 附带发现的强约束：目录名与深度

56 处 `.vcxproj` 的 `AdditionalIncludeDirectories` 写死 `..\..\Q_A`，
另有 4 处写死 `D:../../Q_A`。因此：

> **仓库目录必须叫 `Q_A`，且位于两层父目录之下。**

反例（编译必失败）：
- `D:\work\Q_A\`（只一层）
- `D:\work\Q_A_Source_Kit\`（名字不对）

这条必须写进交付文档，否则接手人会卡在第一个 `C1083` 上而不知为何。

### 残留与风险

- 那 4 处写死 `D:../../Q_A` 的工程对盘符有硬依赖，跨盘部署会失败；彻底
  修复需要把这些 `AdditionalIncludeDirectories` 改成相对路径或
  `$(ProjectDir)` 变量。
- 忽略扫描目前只覆盖源码目录；若将来在其他目录新增必需文件，需要扩展
  `SCAN_DIRS`。

---

## W4.xx 打包前置检查：根目录二进制可能比源码旧

### 症状

准备打正式版本包（`tools/package-service.ps1 -Ver W4.xx`）时，如果直接跑脚本，
打出来的可能是**旧代码**，而且脚本自己的 `Verify package content vs source`
检查**发现不了** —— 它比对的是「包内容 vs 仓库根 exe」，两边都是旧的，
自然一致，于是照常打印 `verify OK`。

### 定位手法

打包前对比三方时间戳，缺一不可：

```powershell
ls -l --time-style=+%m-%d\ %H:%M x64/Release/*.exe          # 运行时二进制
ls -l --time-style=+%m-%d\ %H:%M Service_Base/h.cpp/*.cpp   # 源码
ls -l --time-style=+%m-%d\ %H:%M Service_Base/x64/Release/*.exe  # 项目输出
```

实测踩到的状态：

```
x64/Release/Bootstrap_Base.exe      11-15 16:34   ← 旧
Bootstrap_Base/h.cpp/*.cpp          11-16 04:27   ← 源码更新
Bootstrap_Base/x64/Release/*.exe    11-16 04:27   ← 项目输出是新的
```

也就是说**项目输出已经重新构建，但没复制到运行时目录**，而打包脚本取的正是
运行时目录。这是"改了代码、编译了，但包是旧的"的典型形态。

### 根因

单项目构建（`MSBuild Service_Base\Service_Base.vcxproj ...`）输出到
`<项目>\x64\Release\`，**不会**自动进仓库根 `x64\Release\`。而
`package-service.ps1` 只从仓库根 `x64\Release\` 取 exe。日常调试时手工复制过
一次就忘了下一次。

### 修复（打包前的标准动作）

**改用 solution 级构建**，它会把产物直接输出到仓库根 `x64\Release\`：

```
MSBuild Q_A.sln -p:Configuration=Release -p:Platform=x64 -m
```

然后**核对时间戳**：所有 exe 的时间必须晚于最晚的源码时间。再打包。

### 验证

1. 包内二进制与仓库根逐文件比对 md5（必须全 OK）：

```powershell
md5sum x64/Release/Service_Base.exe dist/Q_A_Service_W4.71/x64/Release/Service_Base.exe
```

2. 打包环境回归（**不是**只看开发环境）：

```powershell
$env:S4_PKG='Q_A_Service_W4.71'; $env:S4_STEPS='900'
$env:S4_CASES='7+2:9,8-3:5,6*4:24,8/2:4,8%3:2'
python tools/s4_regress_pkg.py
```

### 附带注意：新包里没有开发沙盒

`package-service.ps1` 有意排除 `webapp/app/data/sandbox/`（开发期残留）。
所以新版本目录一开始**跑不了** `s4_regress_pkg.py`，会报：

```
FileNotFoundError: ...sandbox\dbg\x64\Release\daemon_out.log
```

需要手工搭沙盒骨架（从上一个版本复制结构与 KRS，再放入新 exe）：

```
dist/<新版本>/webapp/app/data/sandbox/dbg/
  x64/Release/Service_Base.exe        ← 放入本次构建的 exe
  KRS/                                ← 可从上一版复制
  sandbox.json
```

这是**预期行为**，不是打包缺陷。但要注意：把 exe 放进去后，包目录里的
`sandbox/dbg/x64/Release/Service_Base.exe` 就与 zip 内容不同了 —— 如果之后
重新打同版本号，记得它会被脚本清空重建。

### 顺带确认：zip 里的 `plugins/sandbox/` 不是开发沙盒

打包后 `unzip -l | grep sandbox` 会命中 3 个文件，它们位于
`webapp/app/plugins/sandbox/`（前端沙盒插件：`main.js`/`plugin.json`/`ui.js`），
是**功能代码**，应当包含在包里。不要误删。

## 案例：为图形界面开发建专用子代理（期七十四，2026-11-16）

### 症状

前端（`前端网页/app`）开发需要与内核调试**完全不同的上下文**：零依赖原生 JS、
无构建步骤、24 个插件、5 视图 + IDE 工作台，而内核侧的 C++/SEH/信号量/探针经验
对前端是纯噪声。混在一个会话里两头都被截断。

### 定位手法（Devin CLI 自定义子代理的配置位置与格式）

- 定义目录：**项目级 `.devin/agents/`**（也支持 `.agents/agents/`），
  文件布局二选一——扁平 `agents/<name>.md`，或目录 `agents/<name>/AGENT.md`。
  文件名（去扩展名）即 profile 标识，frontmatter 的 `name:` 可覆盖。
- 全局位置：Windows `%APPDATA%\devin\agents\`，Linux/macOS `~/.config/devin/agents/`。
- frontmatter 字段：`name` / `description` / `model` / `allowed-tools` / `max-nesting`。
  - `model` 不填 → 走**默认子代理模型**（服务端 router 选），**不是**父代理的模型；
    只有内置 `subagent_general` 才继承父模型（且因此按父模型计费）。
  - `allowed-tools` 不能授予 `ask_user_question`（对子代理永远屏蔽）。
  - `max-nesting` 才能让子代理再开子代理（默认禁止嵌套）。
  - 与内置 profile 同名（`subagent_explore` / `subagent_general`）会被**跳过并告警**。
- 新建配置一律放 `.devin/`，不要写 `.claude/`、`.cursor/`（那些只被读取，不作为写入目标）。

### 根因

子代理**不继承父会话历史**，因此 profile 的系统提示必须**自包含**：
路径地图、技术硬约束、验证配方、报告格式缺一不可。只写"你是前端专家"必然跑偏。

### 修复（本项目落地：`.devin/agents/frontend-ui.md`）

profile 内容要点（可复用模板）：

1. **路径地图表**：层 / 路径 / 说明，把 `web/js`、`server`、`plugins`、`tools`、
   `docs/插件` 各自职责与行数量级写清，并标注哪个文件是**生成物禁改**。
2. **技术硬约束**：零依赖、无构建、IIFE + `window.QAxxx`、`esc()` 转义、
   插件 `contributes` 契约、向后兼容、编码与换行。
3. **验证配方**：`check-all.js`（退出码 0 才算过）+ `test-lan-toolkit.js` +
   `tools/tests/ui-*.test.js` + 3789 实时后端 + 3790 纯静态两模式，
   且交互改动必须真浏览器验证，不接受"看起来没问题"。
4. **禁区**：不碰 `Bootstrap_Base`/`Service_Base`/`KRS`；不改生成物；不 `git commit`；
   daemon 未起导致的"投递无响应"是环境问题，先确认 daemon 再怀疑前端。
5. **收尾沉淀**：写 `plugin-development/SKILL.md`（前端/插件类归属）。

### 验证

启动即验证配置可用：给一个**只读基线勘察**任务（视图结构 / 路由机制 / 插件清单 /
通信链路 / 跑一次 `check-all.js` / 现状判断 + 方向建议）。能完整回报即配置正确；
若 `Subagent failed to start`，先排除**模型限流**（表现为紧接着的有模型调用报
"Reached free model rate limit"），再回头查 frontmatter 语法与 profile 同名冲突。

首次勘察实测暴露出 3 项 FAIL（引擎副本漂移、仓库外参考资料缺失、
**live vs offline 超索引数 1713 vs 221 不一致**），其中第三项是待办真问题。

### 残留与风险

- 子代理每次启动都是独立计费会话，且**后台模式会拒绝未预授权的工具**——
  写文件/跑命令类任务优先用前台，或先在本会话把相关命令批准一遍。
- 自定义子代理仍是 **experimental**，frontmatter 格式后续可能变。

## 案例：自定义子代理「已加载但无法启动」——profile 不热加载（期七十五，2026-11-16）

### 症状

新建 `.devin/agents/kbase-dev.md` 后 `devin doctor` 明确显示
`1 profile(s) loaded`（或 `2 profile(s) loaded: frontend-ui, kbase-dev`），
但 `run_subagent` 传 `profile: kbase-dev` **每次都 `Subagent failed to start`**，
而 `subagent_explore` / `frontend-ui` 同样调用却能成功。同一个极简任务换 profile
就能复现，说明不是任务内容或长度的问题。

### 定位手法

**日志才是真相源**，一定看 `%APPDATA%\devin\cli\logs\devin_*.log`（取最新一个）：

```bash
cd "C:/Users/AnYuanHost/AppData/Roaming/devin/cli/logs" && ls -t | head -3
grep -i "kbase-dev\|Unknown subagent profile" <最新日志>
```

决定性一行：

```
ERROR toolbox_core::tools::subagent: parent_id=root agent_id=... profile=kbase-dev
  error=Unknown subagent profile 'kbase-dev'.
  Available: ["subagent_general", "subagent_explore", "frontend-ui"]
```

`Available` 列表里只有**会话启动时已存在**的 profile。`frontend-ui` 建得早所以在内，
`kbase-dev` 建得晚所以不在——**运行中的会话不会重扫 `agents/` 目录**。

对照组判据（很有用）：`devin doctor` 每次**读盘**，所以它报 "2 profiles loaded" 是
正确的；但 `run_subagent` 用的是**会话启动时的快照**。两者不一致本身就是
「profile 不热加载」的指纹。

### 根因

agent profile 与 skills 不同：**skills 有热加载**（日志里每 15 秒一次
`chisel_agent::skills_loading: skills discovery: ... loaded=8`），
**agents 只在会话初始化时扫描一次**。

### 修复

三条路，按顺序试：

1. **立即绕过**：用 `subagent_general` 代替，任务第一句要求它
   「先完整读 `.devin/agents/<name>.md`，当作系统提示严格照做」。
   profile 正文自包含时效果等同（本次实测有效）。
2. **让新 profile 生效**：重开会话（`/clear` 或重启），新会话启动时就会扫到。
3. **根因级**：把 profile 在会话启动**之前**建好。

### 验证

- `devin doctor` 显示 profile 数正确 = **文件与 frontmatter 合法**（能排除语法错误）。
- 日志 `Available: [...]` 里有该名字 = **本会话可见**。
- 两者都成立仍失败 → 查是否与内置 profile 同名（`subagent_explore` /
  `subagent_general` 会被跳过并告警）。

### 附带教训：长文档让子代理「写文件」而不是「回复里输出」

同一轮里两次派发「补完设计文档 C/D/E/F」，子代理的回复都被截断：
一次回复为空、一次只回了「开始写入 C 节」就结束，**文件一个字没改**。

可靠做法：

1. 任务里明确写「**必须真的调用 write/edit 工具修改文件**，不要只在回复里描述」，
   并给出目标文件绝对路径 + 当前行数。
2. 回复只要 3 行摘要（改了哪几节 / 修正了什么 / 待决策项），**禁止长篇输出**。
3. 派发后**由父代理自己 `wc -l` 核对文件是否真的变了**——不要相信「completed
   successfully」。本次两次都是 `completed successfully` 但文件未变。
4. 长文档（400+ 行）最终由父代理自己写更可控；子代理更适合产出「要点清单」
   而不是成品文档。

### 残留与风险

- profile 快照机制意味着**新增 profile 后本会话永久不可用**，只能重开会话。
- 子代理「completed successfully」不代表任务完成，必须核对产物。

## 案例：第三方库 vendored 进 MSVC 工程——imgui 1.93 的七个坑（期七十五，2026-11-16）

### 症状

把 imgui-master 源码 vendored 到 `ThirdParty/imgui/` 并建静态库工程后，依次撞到：
编译期中文乱码、`LNK2019` 一堆 `ImFontAtlas::*` 符号找不到、运行期
`atlas->TexIsBuilt` 断言失败、`GetIO(ctx)` 编译不过、`CmdListsCount` 不存在、
以及最迷惑的**「编译全过了、链接也过了、运行也不崩，但顶点数恒为 0」**。

### 定位手法（按这个顺序排查，能一次走完）

1. **先单独建静态库工程并编译，不急着写调用方。**
   `ConfigurationType=StaticLibrary`，只放 imgui 核心 + 两个后端 + `imgui_stdlib`。
   编译过 = 源码可用；这一步不牵扯任何 Q_A 代码，纯粹验证第三方库本身。

2. **链接失败时先怀疑「宏不一致」而不是「库没编进去」。**
   `LNK2019: ImFontAtlas::Build` 的真相是：库编译时定义了
   `IMGUI_DISABLE_OBSOLETE_FUNCTIONS`（obsolete 成员被 `#ifdef` 摘掉），
   而调用方没定义 → **同一个头文件在两个 TU 里展开出两个不同的类定义**。
   修法：调用方 `/D` 同一宏。判据：报错符号全是「本该存在」的成员函数。

3. **运行期断言要读断言文本，它自带答案。**
   `atlas->TexIsBuilt ... Backend does not support ImGuiBackendFlags_RendererHasTextures`
   → headless 模式必须显式声明 `io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures`，
   否则 imgui 拒绝隐式建字体图集。

4. **「数全过了但结果是 0」用最小程序打帧序列定位。**
   写一个 10 行程序，循环 6 帧打印 `TotalVtxCount`，一眼看出规律：
   ```
   frame0 vtx=0  frame1 vtx=62  frame2 vtx=68  frame3 vtx=68 ...
   ```
   **规律是「每个窗口首帧不出数据」，不是「第一个帧不出数据」。**
   这个区分至关重要——我一开始按「首帧」理解，加了预热帧仍失败；
   换成「用同一个窗口名连跑两帧」才对。

### 根因

imgui 1.93 的窗口首次布居（window->首次 Begin 建立 DC/状态）与字体纹理建立
都发生在首帧，而**首帧本身不产出绘制数据**。这是设计行为，不是 bug。

### 修复（七条，全部已落码）

| # | 坑 | 修法 |
| --- | --- | --- |
| 1 | 中文乱码/字符串越界（`C4819` + `C2001`） | 源文件加 **UTF-8 BOM**；MSVC 默认按代码页 936 读无 BOM 文件 |
| 2 | `LNK2019` 一批 `ImFontAtlas::*` | 调用方定义与库**相同**的宏 `IMGUI_DISABLE_OBSOLETE_FUNCTIONS` |
| 3 | `atlas->TexIsBuilt` 断言 | `io.BackendFlags \|= ImGuiBackendFlags_RendererHasTextures` |
| 4 | `GetIO(ctx)` 编译失败 | 1.93 起 `GetIO()` 无参；多实例用 `SetCurrentContext(ctx)` 切换 |
| 5 | `ImDrawData::CmdListsCount` 不存在 | 改 `CmdLists.Size` |
| 6 | 顶点数恒为 0 | 断言针对**该窗口的第 2 帧**；预热必须用同一窗口名 |
| 7 | 产物跑到 `ThirdParty/imgui/ThirdParty/imgui/x64/...` | 单工程构建时 `$(SolutionDir)` 为空，改用 `$(ProjectDir)` |

### 验证配方（可复制）

```bash
# 一键：建库 + 建测试 + 跑
cd /d/AGI/Q_A/AI0001/Q_A && cmd //c "ThirdParty\imgui\build_smoke_test.bat"
# 期望：---- 结果: 15 PASS / 0 FAIL ----  且 exit code 0
```

自测覆盖：空帧 / 文本帧（含首帧无数据的显式断言）/ 按钮跨帧点击 /
复选框 / 10 帧稳定 / 双 Context 独立 / 10 次 Init/Destroy 往返。

### 附带教训：批处理文件不要用 Python 三引号带反斜杠

用 `new = '''...C:\Program Files\...'''` 写 `.bat`，`\1` `\B` `\K` 被 Python
当转义解释，写入控制字符（`^A` `^K`），导致 `MSBuild.exe` 路径损坏、报
「文件名、目录名或卷标语法不正确」。**写路径含反斜杠的批处理必须用
`r'''...'''` 原始字符串**，或直接用 `write` 工具。

批处理里的中文在代码页 936 下输出为乱码且 `iconv` 无法转换——**批处理的
日志文案一律用 ASCII**，中文留在 `SKILL.md` 与 `.cpp` 注释里。

### 残留与风险

- 静态库为 `MultiByte` 字符集，与 Q_A 其余工程一致；若将来改 `Unicode`
  需全链路同步，否则 imgui 窗口标题中文会出问题。
- `ImGuiVendored.lib` 5.9 MB，随仓库体积增长；已在 `.gitignore` 排除
  `x64/ obj/ *.lib`，只提交源码与工程文件（21 个文件）。

## 案例：新库在 kbase.list 里完全不出现——65558 登记表已是 KRIR v2 流，旧生成器写的是 v0（期七十五·二期，2026-11-17）

### 症状

新建 `ImGuiCore_Base` 库、生成器跑完六个基础对象全部落盘成功、
`KRS/ImGuiCore_KRS/` 目录里文件俱全，`kbase.list` 里却**一条 ImGui 记录都没有**；
`entries` 数与改动前一样（52，含内核条目）。daemon 日志无异常、无崩溃。

### 定位手法（按顺序，15 分钟锁定）

1. **先分清「目录扫描兜底」与「内核登记」两条路径**。
   `ServiceDaemon.cpp::kbase.list` 先走 `ServiceKBaseListFunction`
   （读内核态管理器 + 字典），只有它 `throw`/非序载荷时才回退
   `BuildKbaseList`（`..\..\KRS\*` 目录扫描）。
   所以「目录里有文件但列表里没有」= 内核态路径**成功**了但**没有你这一项**，
   不是扫描问题，别去查 `CountTxt`。
2. **验证客户端解码无误**。`tools/svc.py` 的 `show()` 把流按 UTF-8 解，
   GBK 中文名会变成替换字符甚至让 `ast.literal_eval` 抛
   `surrogates not allowed`。**不要用 stdout 文本判断有没有这一项**，
   直接 `import svc; ok,pay=svc.call('kbase.list',{},quiet=True)` 拿载荷，
   自定义 `walk()` 按 `tag==3` 做 `try utf-8 except gbk` 解码，
   再打印每条的 `id`。这一步排除了「其实有、只是看不到」。
3. **解析 65558.txt 看 count 与末项**。Python 解顶层序列表 →
   取质性 `65538`（CannedData）的质料 → 读首字：
   - `0x80000033`（高位为 1）= **v2 流**，count=51；
   - `0x00000033` = v0 流（旧格式）。
   若生成器写完仍是 51 / 首字无高位，说明追加根本没进 v2 结构。
4. **比对 v2 与 v0 的字段差异**（这是根因所在）：
   v2 = `[count|0x80000000][页][扩][留]` + 逐项 `[SIlen,SI][reclen,rec]`；
   v0 = `[count]` + 逐项 `[SIlen,SI]`。**v0 没有版本位，也没有记录槽**。

### 根因

`Constant_Base` / `Workshop_Base` 的生成器末段（"追加登记项到 65558"）
是**历史 v0 写法**：

```cpp
*(unsigned int*)NewMat.KeySpace = *(unsigned int*)Mat.KeySpace + 1; // count+1
char* Cur = NewMat.KeySpace + OldSize;
*(unsigned int*)Cur = EntrySIEle.Size; Cur += 4;
memcpy_s(Cur, EntrySIEle.Size, EntrySIEle.KeySpace, EntrySIEle.Size);
```

它假定流尾就是 `[{len,SI}...]` 的延伸。但现行消费侧
`CoreKRSDictionariesToData` / `DataToCoreKRSDictionaries` 早已改成 v2：
首字高位是版本标记、其后紧跟页/扩/留三元组、每项多一个 `[len, record]`。
按 v0 追加 = 把新 SI 塞在最后一条记录的**中间语义位置**；
反序列化时 count 仍读到旧的 51（因为 v0 写法只在 `count` 上加 1，
而 v2 的 count 需要保留 `0x80000000`），于是新项**永远不被遍历**——
表现就是「登记看起来写了、内核看不见」。若高位被写成 `0x34`，
`0x34 & 0x80000000 == 0`，整张表会被当 v0 解析，登记项全体错位。

> 这两个旧生成器在当前仓库里已不再被调用（存量库的登记项早已迁完），
> 所以坑一直没暴露；新建库照抄就会踩。

### 修复

新库的追加必须写 v2（`ImGuiCoreKRSData.cpp::AppendDictEntryV2`）：

1. `ObjectReadSlot(CannedData)` 取流；
2. **前置校验** `*(u32*)Base & 0x80000000` 为真，否则 `return false`
   并回传原因（"is not v2"）——宁可失败，绝不猜格式写坏；
3. 幂等探测按 v2 步长走（`4 + SIlen` 再 `4 + reclen`），命中即返回；
4. 追加 `[SIlen, SI][reclen, KRIR记录]`，首字改 `(count+1)|0x80000000`；
5. `ObjectPutSlot` + `WriteObjectFile`。

KRIR 记录体必须与 `Dictionaries_CMD.cpp::CoreKRSBuildEntryRecord` 逐字节兼容：
`'KRIR' | ver=1 | flags=0 | u16字段数 | (u8 tag, u32 len, payload)*`。

### 验证配方（可复制）

```bash
# 1) 生成
cd /d/AGI/Q_A/AI0001/Q_A/x64/Release && ./ImGuiCore_Base.exe
# 期望末三行：
#   ImGuiCore: merged.txt written (6 records)
#   ImGuiCore: kernel ISID/first-page end -> 66176
#   ImGuiCore: dict entry 66176 -> appended (record 143B)

# 2) Python 解包校验（关键：offset 走完必须等于流长）
python - <<'PY'
import struct
buf=open('KRS/KRS_Base/65558.txt','rb').read()
# 顶层序列表 → 取质性 65538 的质料 ds，读 (n,page,exp,ret)=struct.unpack('<IIII',ds[:16])
# 断言 n&0x80000000 为真；逐项走完后 offset == len(ds)；66176 存在；SI 升序
PY

# 3) 幂等：再跑一次，文件哈希不变
md5sum KRS/ImGuiCore_KRS/* KRS/KRS_Base/65558.txt KRS/KRS_Base/65539.txt KRS/KRS_Base/65537.txt > /tmp/a.md5
./ImGuiCore_Base.exe   # 期望打印 "already generated and registered; skipped."
md5sum -c /tmp/a.md5   # 全部 OK

# 4) 内核侧真看见（必须重启 daemon，字典只在启动时装载一次）
#    LoadCoreKRSDictionariesCMD 有幂等保护：End != 0 直接 return，
#    所以改完 65558 必须杀掉 daemon 重起，热加载不会生效。
python - <<'PY'
import importlib.util
spec=importlib.util.spec_from_file_location('svc','tools/svc.py')
svc=importlib.util.module_from_spec(spec); spec.loader.exec_module(svc)
ok,pay=svc.call('kbase.list',{},quiet=True)   # walk() 按 tag==3 解码
PY
# 期望出现 {'id': 66176, 'name': 'ImGui核心知识库', 'mounted': True,
#           'context': 54, 'objects': 6, 'depends': [65595, 65633]}

# 5) 最硬的证据：dll 真的被内核 LoadLibrary 了
powershell -NoProfile -Command "(Get-Process -Id <daemonPid>).Modules | ? {$_.ModuleName -like 'ImGui*'}"
# 期望 ImGuiCore_Base.dll  <abs path>d\Debug\ImGuiCore_Base.dll

# 6) 对象内容核验
python tools/svc.py kbase.objects '{"context":54}'
# 期望 6 条，且 3473412 的 refs 含 [3473413]（基础信息 → MapTable）
```

### 残留与风险

- **`65539.txt`（ISID）/`65537.txt`（首页）末元素改写有编码长度陷阱**：
  末元素是区间端点，目标 SI 与旧末元素编码长度不同（如 65611 是 2 字节
  `ff4c`、66176 是 3 字节 `000182`）时，**不能原地 memcpy**——必须整体
  重建流再 `ObjectPutSlot` 覆写。同时必须先解码比对，`>=` 目标则跳过，
  否则会把其他插件已推进的端点回缩。
- **改完 KRS_Base 必须冷启 daemon**：`LoadCoreKRSDictionariesCMD` 首行
  幂等保护（`CoreKRSD_End != 0` 即 return），热重载无效。
- 旧生成器（Constant/Workshop 末段 v0 追加）目前无人调用，但**仍是活的
  代码**；若将来有人重新运行这两个 exe，会把 v2 流再改坏。修复建议：
  给它们的追加段加 v2 前置校验（与本例同款），或直接改成调用共用函数。
- 挂载成功不代表 Map 桥接成功：`CoreKRSBridgeKRSMaps` 对"无 Dll/无映射
  符号表"是**静默略过**的合法形态。要确认符号真解析了，看
  `Modules` 里有 dll + `dumpbin -exports` 有未修饰名两条都成立。

## 案例：前端「状态节点没渲染成指定颜色」——配色值对了但被半透明洗灰（期七十五，2026-11-17）

### 症状

系统调试界面投递启发任务后，`Untractable` 状态的节点看起来不是蓝色而是黄色/灰色。
用户明确指出「Untractable 应设为蓝色与其他节点区分」。

### 定位手法（关键：不要只看配色表，要算真实渲染色）

1. **先查配色表** —— 发现 `untractable` 早就配了浅蓝 `#9fd4ff`。**这一步会误导你**：
   值存在 ≠ 显示得出来。
2. **再查数据链路** —— 内核 `PackNode` 输出 `StateName[4]="untractable"`、
   前端 `stateKey()` 归一正确、`COLORS[sk]` 正确命中。**整条链路都对**。
3. **转折点：去翻真实现场快照** `前端网页/app/data/sandbox/dbg/qflow.json`
   （注意是 **GBK** 编码 + 嵌套序偶表格式，需递归 depair 才能解析）：

   ```
   done             x20
   tra-untractable  x7     ← 橙黄 #f2a93b，数量最多
   untractable      x3     ← 浅蓝，但只有 3 个
   wait             x1
   ```

4. **决定性一步：算「状态色按 alpha 叠在深底上」的最终像素值**

   ```python
   def blend(fg, a, bg='#10141a'):
       f=[int(fg[1:][i:i+2],16) for i in (0,2,4)]
       b=[int(bg[1:][i:i+2],16) for i in (0,2,4)]
       return '#%02x%02x%02x' % tuple(int(f[i]*a+b[i]*(1-a)) for i in range(3))
   blend('#9fd4ff', 0.30)   # -> #3a4d5e  灰蓝！
   ```

### 根因（两层）

**第一层：半透明洗色。** 卡片是「状态色 × 30% 铺底 + 同色描边」，而描边仅
1.5px 虚线。`#9fd4ff` 这种很浅的天蓝按 30% 叠到 `#10141a` 深底上会被压成
`#3a4d5e`——一个**灰蓝色**，在 31 节点的密集图里与 `zero` 灰态难分。
同一机制下 `pending #2b63d9` 被洗成 `#182b53`（近黑）、
`tra-untractable #f2a93b` 被洗成 `#534023`（土黄）。

**第二层：语义归属错位。** 用户要区分的是「不可执行家族」，
而内核把 `QN_Untractable(4)` 与 `QN_TraUntractable(7)` **归入同一挂起链**
（`QuestionNode_Base.cpp:1401`，`QFM_UntractableF..E`）。前端却把 7 配成橙黄
`#f2a93b`，且数量（7 个）远多于 4（3 个）——**橙黄在视觉上完全盖过蓝色**。
用户说「看起来是黄色」，指的其实是这批 tra-untractable。

### 修复

```js
// flow-draw.js
untractable: '#3ea8ff',        // 亮蓝（原 #9fd4ff 太浅，会被洗灰）
'tra-untractable': '#6f8fe8',  // 靛蓝（原 #f2a93b 橙黄，抢占注意力）
const PEND_FAMILY = new Set(['pending', 'untractable', 'tra-untractable']);
const PEND_FILL_ALPHA = 0.50;  // 原 0.30
ctx.lineWidth = on ? 2.5 : (pendFamily ? 2.5 : ...);  // 蓝色家族描边加粗
```

修复后：`untractable` 填充 `#275e8c`（B−R=102，明确蓝调）、
`tra-untractable` 填充 `#405281`（B−R 显著为正）。
现场 31 节点图里 **10 个蓝、2 个灰、1 个黄**，黄色不再抢占注意力。

### 验证配方

写一个从源码**提取配色表**再核算真实渲染色的脚本（不要硬编码颜色，
否则改了源码测不出来）：

```js
const src = fs.readFileSync('web/js/flow-draw.js', 'utf8');
const COLORS = {};
/const COLORS = \{([\s\S]*?)\};/.exec(src)[1]
  .replace(/(?:'([\w-]+)'|([\w]+)):\s*'([^']+)'/g, (_, q, bare, v) => { COLORS[q||bare] = v; });
```

**关键正则坑**：键名含连字符（`'tra-untractable'`）时必须是
`(?:'([\w-]+)'|([\w]+))`，只写 `[\w-]+` 会漏掉带引号的键，导致该态
显示 `undefined` 而误判为「配色缺失」。

断言三个层次：
1. 8 个状态名（内核 `StateName[8]`）**全部**在配色表里；
2. `untractable` / `tra-untractable` 的 `B−R` 都 > 阈值（证明是蓝调）；
3. 两者配色不相等（可区分）。

### 附带教训

- **同一个前端可能有多份配色表**。本项目 `flow-draw.js` 与
  `solution-overview.js` 各自定义了一份 `COLORS`，改一处不会同步另一处。
  定位时务必 `grep -rn "const COLORS"` 全量找。
- **状态名有两套写法**：`.lan` 声明态大写（`Pending`/`Untractable`/
  `TraUntractable`），运行时快照小写连字符（`tra-untractable`）。
  `stateKey()` 负责归一，测试脚本断言时要用**小写连字符**。
- **深色主题下 30% 半透明铺底几乎等于没有**。凡「靠底色传达状态」的设计，
  透明度 ≥ 45%，或改用高饱和原色 + 加粗描边。

### 残留与风险

- `tra-untractable` 改成蓝色是**按用户语义判断**（内核同挂起链），
  若将来要区分「纯等待」与「待前驱」的强弱，可改为同色系不同明度
  （现 `#3ea8ff` vs `#6f8fe8` 已是明度差）。
- 真窗口下的实际观感需人眼确认；程序化验证只能保证配色值与叠加结果正确。

## 案例：知识库插件三期落地——KRIR v2 守卫、元素序语义、指令层划算性（期七十七，2026-11-17）

### 症状

为 Q_A 新增 `ImGuiCore_Base` / `ImGuiWidget_Base` 两个插件知识库，过程中撞到四类问题：
旧生成器可能写坏 v2 字典、`65537` 语义不明、`UIntNewElementOrderFunction` 读出的值
是原始字节而非数值、编码器最后一条指令参数数恒为 0。

### 定位手法

1. **别信「重跑会写坏」，先真跑一次。**
   实测 `Constant_Base.exe` / `Workshop_Base.exe` 在 v2 字典上都有
   `StreamContainsElement` 幂等保护，**正确跳过**（`65558.txt` md5 前后一致）。
   判据：跑前跑后 `md5sum KRS/KRS_Base/65558.txt` 相同。
   → 风险是「潜在」而非「已发生」，修法应为**加守卫**而非重写。

2. **判断某对象该不该随 ISID 推进，去 grep 既有库的同类代码。**
   `65537.txt`（首页）语义存疑时，`grep -rn "65537" Constant_Base/ Service_Base/ Math/`
   发现三个既有库的注释都是「ISID(65539) / 首页(65537) 末区间尾扩展到 N」——
   **既有约定即权威**，跟随即可，不必从内核源码反推。
   字节级对比：`git show HEAD:<path>` + 逐字节 diff，定位到 `0x81 → 0x82`（65611 → 66176）。

3. **`UIntNewElementOrderFunction` 建的是「元素序」，不是「UInt 数组」。**
   症状：写入 1 读到 192、写入 4 读到 171 —— 读出的不是数值而是**原始字节**。
   ```cpp
   // 错：槽是元素，|= 搬运的是元素本身
   GetUIntElement(A) = Dec.CmdCount();
   GetEleOrder(Range, 0) |= A;            // 读回 GetUIntElement 得到垃圾
   // 对：把槽改成 4 字节，直接 memcpy 数值
   GetUIntElement(U4) = sizeof(unsigned int);
   ResizeElementFunction(U4, GetEleOrder(Range, 0));
   memcpy_s(GetEleOrder(Range, 0).KeySpace, 4, &OutCount, 4);
   ```
   判据：读回值恰好是十六进制的可打印片段或明显不合理的数（192/171），
   而不是你写入的小整数。

4. **编码器的「最后一条」永远不完整。**
   `NextCmd` 里回填「上一条」的参数个数 —— 那最后一条谁来填？没人。
   修法：加 `FlushParams()`，并在 `Data()` / `Size()` / `CmdCount()` 内部都调用它。
   诊断手法：单指令往返测试必失败、多指令往返的前 N-1 条却正常 → 就是这个 bug。

### 根因

- KRIR v2 字典流（`[count|0x80000000][页][扩][留]` + 逐项 `[SI][KRIR记录]`）与旧 v0
  （`[count][{SI}]`）不兼容；旧生成器的追加代码遇到 v2 会清掉版本位并错位整表。
- `Element` 的序（Order）与元素（Element）是两种语义容器，`|=` 是**元素搬运**
  而非数值赋值。跨用途复用时必须显式 `ResizeElementFunction` 改变载荷类型。

### 修复（四条，全部落码）

| # | 坑 | 修法 |
| --- | --- | --- |
| 1 | 旧 v0 追加段遇到 v2 会写坏 | 加格式守卫：检测 `0x80000000` 位即拒绝并 `return false` |
| 2 | `65537` 是否该推进 | 跟随既有约定（与 65539 一起推进），二期改动保留 |
| 3 | 元素序读值得到原始字节 | `ResizeElementFunction` 改槽为 4 字节 + `memcpy` 数值 |
| 4 | 编码器末条指令参数数为 0 | `FlushParams()`，在 `Data/Size/CmdCount` 内部调用 |

### 验证配方

```bash
MSB="/c/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/MSBuild.exe"
"$MSB" ImGuiCore_Base/ImGuiCore_Base.vcxproj -p:Configuration=Release -p:Platform=x64
"$MSB" ImGuiWidget_Base/ImGuiWidget_Base.vcxproj -p:Configuration=Release -p:Platform=x64
cd x64/Release && ./ImGuiCore_Base.exe        # 32 PASS / 0 FAIL
./ImGuiWidget_Base.exe                        # 25 PASS / 0 FAIL
./ImGuiCore_Base.exe --smoke 20               # drew 20/20 frames
python ../../tools/svc.py kbase.list '{}'     # 53 库，含 66176 + 66181
```

### 残留与风险

- **指令层性价比实测偏低**：直调 imgui 1 行 vs 指令层构造 4 行 + 消费 6 行 + 一次性 ~290 行。
  仅当需要跨进程/跨库传递 UI 描述或把 UI 结构落盘为知识库对象时才划算。
- `ImGuiCore` 的 `ImGuiInit` 在真窗口建后端失败时**静默回退 headless**（只打 stderr），
  调用方无法从 Range 区分「真窗口」与「降级」。四期建议在 Range 里带出后端种类。
- `ImGuiWidget` 零 imgui 依赖的代价是类型靠长度猜（4B→UInt、8B→Double、其余→String），
  无法区分 UInt/Int/Bool。四期若要精确类型，需在指令块里显式带类型码或在编码侧强制 API。

## 案例：主题库编码器与 .lan/.pi 示例校验（期七十七-四期，2026-11-17）

### 症状

新增 `ImGuiTheme_Base`（零 imgui 依赖的主题数据层）时，编解码测试首轮报
`C2001 字符串字面量中的换行符`；示例 `.lan`/`.pi` 校验脚本则**假阳性**——
明明 `.lan` 里有 `WinHandle`，`new RegExp('\bWinHandle\b').test(lan)` 却返回 false。

### 定位手法

1. **`C2001 字符串字面量中的换行符` 八成是缺 UTF-8 BOM，不是真换行。**
   本仓库约定源码须 UTF-8 BOM + CRLF；用 `write` 工具或 Python 脚本新建的文件
   **不会自动带 BOM**，MSVC 按代码页 936 读中文就会把中文字节错切进字符串字面量。
   ```bash
   # 判据
   head -c 3 file.cpp | xxd    # 应为 efbbbf
   # 批量补
   for f in *.cpp *.h; do python -c "
   p='$f'; d=open(p,'rb').read()
   if not d.startswith(b'\xef\xbb\xbf'): open(p,'wb').write(b'\xef\xbb\xbf'+d)"; done
   ```
   同一期在 `ImGuiTheme.cpp` / `ImGuiThemeTestMain.cpp` / `ImGuiTheme.h` /
   `ImGuiThemeIntentionalitySuperIndex.h` 四个文件上**同时**命中。

2. **`\b` 词边界在 CRLF 文件上会失效。**
   `new RegExp('\bWinHandle\b').test(lan)` 返回 false 的真因：文件是 CRLF，
   `\b` 在 `e` 与 `\r` 之间、`\r` 与 `\n` 之间的判定与直觉不符，
   实测 `lan.includes('WinHandle')===true` 但正则 test 为 false。
   **修法：先 `txt.replace(/\r/g,'')` 再匹配，或直接用 `includes`。**

3. **校验脚本本身要先自证。**
   第一版 `.pi` 校验把全部 12 个变量都报「未引用」—— 这明显不合理，
   说明**是校验器错了不是被检文件错了**。判据：当「全部失败」时要先怀疑工具。
   确认 `includes` 为 true / 正则为 false 后，立刻定位到 CRLF。

### 根因

- 新建源文件缺 BOM → MSVC 按本地代码页解析中文 → 字符串字面量边界错乱。
- 正则 `\b` 对 CRLF 的行尾锚定行为与 LF 不同；本仓库源码统一 CRLF。

### 修复

| 坑 | 修法 |
| --- | --- |
| 缺 BOM 导致 C2001 | 新建/改写的源文件一律补 `EF BB BF`；建工程时把「补 BOM」当作必要步骤 |
| `\b` 在 CRLF 失效 | 校验脚本先 `replace(/\r/g,'')`，或改用 `includes` |
| 校验器假阳性 | 出现「全部失败」时先自证校验器 |

### 验证配方

```bash
# 三库全绿（开发树与打包环境各跑一遍）
cd x64/Release && ./ImGuiCore_Base.exe    # 32 PASS / 0 FAIL
./ImGuiWidget_Base.exe                    # 25 PASS / 0 FAIL
./ImGuiTheme_Base.exe                     # 44 PASS / 0 FAIL
./ImGuiCore_Base.exe --smoke 10           # drew 10/10 frames

# 示例脚本结构校验（自己写的 node 脚本要能自证）
node <校验脚本>   # .lan 块数/节点行数÷4/状态名；.pi 变量全被引用且无重复
```

### 残留与风险

- 示例 `.lan`/`.pi` 目前只是**结构合法**，尚未能被内核解释执行：
  三库 Map 未进内核符号表、脚本变量未播种、帧驱动未定。这些是五期任务，
  文档里已如实标注，不要误当成「已跑通」。
- 零 imgui 依赖的 Widget/Theme 两库，其类型靠长度推断（4B→UInt、8B→Double、
  其余→String），无法区分 UInt/Int/Bool。需要精确类型时必须在指令块里显式带类型码。

## 案例：dll 明明导出了符号，内核按名调用却找不到（期七十七-五期，2026-11-17）

### 症状

`ImGuiCore_Base.dll` 用 `dumpbin /EXPORTS` 确认有 22 个未修饰符号，
库也成功挂载（`kbase.list` 可见、`mounted=true`），但新增诊断 op
`imgui.probe` 逐条探测全局 UMSO 时：**12 个可解析、16 个缺失**，
且缺失的 16 个**恰好全是最新一批新增的**，老的一批全部正常。

### 定位手法

1. **先分清「三个不同的可见性」**，这是本类问题的核心：
   - dll 导出（`dumpbin /EXPORTS` 能列）—— 编译器层面
   - 知识库登记（`kbase.list` 能列、`mounted=true`）—— 挂载层面
   - **按名可调用（UMSO 里能 Select 到）** —— 桥接层面
   
   三者任一断了，表现都是「看起来装好了但调不动」。
   诊断必须落到第三层：写一个 op 用 `SelectUniversalMapSearcherOrderFunction`
   按名查 UMSO，返回 `{name, found}`。

2. **「新增的那批全缺失、老的都正常」是决定性线索** —— 说明符号表实例
   没被更新，而不是 dll 或登记链的问题。

3. **查符号表内容**：`Names[]` 数组（生成器里）是否与 dll 实际导出**完全一致**。
   本项目 `ImGuiCoreKRSData.cpp` 的 `Names[]` 只列了期二的 6 条，
   期三新增的 16 条从没加进去。

### 根因（两处叠加，缺一不成）

1. **符号表内容没同步**：内核按名 `GetProcAddress` 装配，
   **表里没列的符号即使 dll 导出了也无法按名调用**。
2. **幂等判据漏检**：生成器检查「六个基础对象齐备」时写成
   `for (unsigned int I = 0; I < 5; I++)` —— **漏了 +5 = MapTable**。
   于是 MapTable 缺失时仍判「已齐」→ 直接 return true → 拒绝重建 →
   符号表永远停在旧版本。

两处叠加的表现极具误导性：**dll 是对的、库能挂载、kbase.list 也在，
但按名调用就是找不到**。只修任何一处都不够。

### 修复

```cpp
// 1) 符号表补齐（与 dumpbin 导出一一对应）
const char* Names[] = { "ImGuiCoreVersion", /* ... 共 22 条 ... */ };

// 2) 幂等判据覆盖全部六个对象（+0..+5，含 MapTable +5）
for (unsigned int I = 0; I <= 5; I++) { ... }
```

修复后 `imgui.probe` → **28/28 全部可解析**。

### 验证配方

```bash
# ① 桥接层：28 个符号逐个可解析
python tools/_probe_imgui.py       # names=28 founds=28  可解析 28 / 缺失 0

# ② 调用层：按名调用原语跑完整帧循环（headless + 真窗口）
python tools/_smoke_imgui.py       # 总判定: PASS

# ③ 语言层：示例脚本能被内核解析
python tools/_val_examples.py      # 四个 .lan 全 PASS
```

### 附带：`ws.sol.compile` 的参数语义与直觉相反

- `lan` / `pi` 传的是**相对仓库根的文件路径**，**不是脚本内容流**；
- 还需 `kbFolder` + `kbOffset` 指定归档目标。

先按「传内容」试会得到 `stage_lan` + 两侧节点数全 0，极易误判成「脚本语法错」。
**判据：拿一个已知能用的既有脚本（如 AssistEcho）一起测，它也失败就说明是参数错不是脚本错。**

### 附带：`.pi` 的两条硬规则（二分实证）

| 类型 | 值必须是 | 反例 | 正例 |
| --- | --- | --- | --- |
| `UInt` | 数字字面量 | `WinHandle UInt WinHandle` ✗ | `WinHandle UInt 0` ✓ |
| `SuperIndex` | 数字 | `ImGuiEngine SuperIndex ImGuiEngine` ✗ | `MapSearcher SuperIndex 2` ✓ |
| `String` | 任意标识符 | — | `Title String Title` ✓ |

二分手法：固定 `.lan` 不动，只逐行加 `.pi`，观察 `stage_pi` 何时出现。

### 残留与风险

- 五期打通的是「按名调用原语 → imgui」这一段。
  「读 `.lan` 脚本 → 真正解释执行」仍需宿主侧变量播种，留待六期。
  **不要因为 `imgui.smoke` 通过就认为脚本已能执行** —— 那是 C++ 侧硬编码的同构编排。
- `Service_Base` 的魔数分配器（`QA_MEMPROBE`）会报 `bad-free`，
  headless 路径也有（约 20 次/轮），功能正常不崩，属既有诊断噪声。

## 案例：模板 bug 复制到多个库 → 字典项数翻倍、版本位丢失（期七十七-六期，2026-11-17）

### 症状

五期已修好 Core 生成器的幂等判据（`for (I = 0; I < 5; I++)` 漏检 MapTable，
改成 `I <= 5`），桥接 28/28 正常。六期做 runscript 验收时，
**桥接突然从 28/28 掉到 0/28**，查 `65558.txt` 发现：

```
count = 108（原本 54，正好翻倍）
v2 = False（0x80000000 版本位丢失）
```

### 定位手法

1. **「整体能力突然归零」先怀疑数据被写坏，而不是代码回归。**
   桥接 0/28 说明内核解析不到任何符号，第一步就去看 `65558.txt` 的
   `count` 与 v2 版本位，一眼看到 108/False。

2. **项数「正好翻倍」是重复追加的指纹。** 54 → 108 而不是别的数值，
   说明追加路径被执行了整整一轮。于是去查各库生成器的幂等判据。

3. **`grep` 所有复制过该模板的库**：
   ```bash
   grep -n "for (unsigned int I = 0; I < 5\|I <= 5" \
     ImGuiCore_Base/h.cpp/*KRSData.cpp \
     ImGuiWidget_Base/h.cpp/*KRSData.cpp \
     ImGuiTheme_Base/h.cpp/*KRSData.cpp
   ```
   结果：Core 是 `I <= 5`（已修），**Widget 与 Theme 仍是 `I < 5`**。

### 根因

Widget/Theme 的生成器是**从 Core 复制模板**得到的，五期修 Core 时
**没有回头检查副本**，bug 一并复制。后果链：

```
MapTable(+5) 缺失
  → 幂等判据只查 +0..+4，误判「未齐」
  → 走追加路径，往字典再追加一轮登记项
  → count 翻倍、v2 版本位被覆盖丢失
  → 内核整表解析失败 → 桥接 0/28
```

### 修复

```cpp
// 三个库统一为覆盖全部六个对象
for (unsigned int I = 0; I <= 5; I++) { ... }
```

并从 `tools/_backup/phase5/` 还原三个 KRS_Base 文件（65537/65539/65558）。

### 验证

```bash
# 三个生成器都应打印 skipped，且字典 md5 不变
cd x64/Release && ./ImGuiCore_Base.exe   # already generated and registered; skipped.
./ImGuiWidget_Base.exe                   # 同
./ImGuiTheme_Base.exe                    # 同
md5sum ../../KRS/KRS_Base/65558.txt      # 跑前跑后一致
# 断言 count=54, v2=True
python tools/imgui_probe.py              # 可解析 28 / 缺失 0
```

### 教训（可推广）

1. **修一处模板 bug 必须 `grep` 所有复制过该模板的文件。**
   本项目的生成器是「一个库一份拷贝」而非共享函数，
   修一处等于只修了 1/3。
2. **「项数翻倍」「版本位丢失」是幂等判据失效的典型指纹** ——
   判据误判 → 重复执行副作用。
3. **改 KRS_Base 前必须先备份**（本次靠 `tools/_backup/phase5/` 五分钟内恢复）。

## 案例：解析自定义脚本格式的两个陷阱（BOM 与「输出槽名冒充映射名」）

### 症状

`imgui.runscript` 解析 `.lan` 时，四个示例全部 `__no_nodes_parsed__`
或调用被跳过、`ImGuiRender` 抛异常。

### 两个独立根因

**① UTF-8 BOM 让块计数错位**

`.lan` 开头带 `EF BB BF`，首行变成 `\xEF\xBB\xBF{` 而不等于 `{`，
块深度计数从 0 开始就错位，第二块永远进不去 → 解析出 0 节点。

修法两头做：文件去掉 BOM **且**解析器容忍 BOM：
```cpp
if (Text.size() >= 3 && (unsigned char)Text[0] == 0xEF &&
    (unsigned char)Text[1] == 0xBB && (unsigned char)Text[2] == 0xBF)
    Text.erase(0, 3);
```

**② 「字母开头且无括号」不足以识别映射名**

`.lan` 每个节点固定 4 行：映射名 / 参数 / 输出槽 / 状态名。
按「字母开头且无括号」扫，会把**输出槽名**（`WinHandle`、`FrameA`）
误当成映射名：

```
[RUNSCRIPT] step map=ImGuiInit
[RUNSCRIPT] step map=WinHandle      ← 输出槽名被当成映射名
[RUNSCRIPT] step map=ImGuiNewFrame
[RUNSCRIPT] step map=WinHandle
...
```

后果：真正该调的 `ImGuiEnd` 没调，窗口栈不平衡，
`ImGui::Render()` 直接抛异常。

**修法：按 4 行一组、只取每组第 1 行**，并排除四种状态名与纯数字行：
```cpp
for (size_t bi = 0; bi + 3 < Body.size(); bi += 4) {
    const std::string& Head = Body[bi];
    if (Head.find('(') != std::string::npos) continue;
    if (Head == "Tractable" || Head == "Pending" ||
        Head == "Untractable" || Head == "TraUntractable") continue;
    if (Head[0] >= '0' && Head[0] <= '9') continue;
    MapSeq.push_back(Head);
}
```

实测 `body=32 maps=8` —— 与 CounterWindow 的 8 个节点精确吻合。

### 验证配方

```bash
python tools/imgui_runscript_check.py
# 期望：四个脚本 8/9/12/16 步全 PASS，总判定 PASS
```

### 附带：`Element` 的 `|=` 是移动语义，同一元素只能移动一次

```cpp
Element Cap; MakeUIntE(64, Cap);
GetEleOrder(Pr, 1) |= Cap;    // 第一次移动，Cap 被清空
GetEleOrder(Dom, 2) |= Cap;   // 第二次移动 —— 源已空，堆破坏型 bad-free
```

判据：daemon 在某个原语调用后崩溃、日志里出现 `bad-free`，
而该分支内有同名元素被 `|=` 两次。

### 附带：`QA_MEMPROBE=0` 不能用来隔离堆问题

本项目实测：关掉魔数分配器后桥接从 28/28 掉到 **0/28** ——
说明魔数分配器是桥接链路的必要条件，关闭它会让整个能力归零。
**不能把它当「排除堆问题」的对照实验**，否则会得到「关闭后更糟」的误判。

## 案例：修好 bug 后误判功能固有缺陷，多绕一期（期七十七-七期，2026-11-17）

### 症状

六期时发现 `ImGuiInputText` 在脚本驱动路径下调用会让 daemon 崩溃，
判定为「需要输入事件源（键盘/焦点模拟）」，于是跳过不调，
在文档里记为「等接入输入事件源后再启用」。

七期重新实测：**直接调用完全正常**（返回 val=2、daemon 存活、四个脚本全 PASS）。

### 定位手法

七期先做「最小调用」实验：不注入任何字符，只传句柄 + 标签 + 初值 + 上限。
结果不崩。这说明崩溃与「有没有输入事件」无关。

回查六期的修复记录：崩溃当时**同时存在**两个问题
1. 待启用的 InputText 分支里有二次移动 bug（同一 `Cap` 元素被 `|=` 两次）
2. InputText 在无输入时的行为未知

六期修掉了 ①，但**沿用了修 ① 之前的诊断结论**去解释 ②。

### 根因

把「修 bug 前的崩溃」当成了「该功能的固有缺陷」。

`Element` 的 `|=` 是移动语义，同一元素被 `|=` 两次会让源被清空、
触发堆破坏型 `bad-free` —— 这个 bug 与 InputText 本身毫无关系，
只是恰好长在 InputText 那个分支里。

### 修复

直接调用即可，无需事件源：

```cpp
Element Dom; /* 句柄, 标签, 初值, 上限 */
SvcUMSCall("ImGuiInputText", Dom, Rng);   // 无输入时返回 false，内容不变，不崩
```

### 教训（重要）

**修完一个 bug 后，要把当初因它而放弃/绕过的功能重新验证一遍，不要沿用旧结论。**

具体到本项目的判据：
- 某个功能「崩溃」时，先确认崩溃点是否在**该功能自身的逻辑**里。
  若崩溃在通用的数据操作（元素移动、内存释放），大概率是通用 bug，
  修完通用 bug 后功能往往自动可用。
- 「需要额外输入源/额外环境」这类结论，必须有**排除法证据**才能下
  （例如：注入事件后行为改变、不注入则必然崩）。仅凭一次崩溃不够。

### 附带：脚本参数化的实现要点

`.lan` 节点是 4 行一组：映射名 / **参数行** / 输出槽 / 状态名。

```cpp
struct ScriptNode { std::string Map; std::vector<std::string> Args; };
// 参数行 "( 640 400 Title )" -> 去括号后按空格切 -> ["640","400","Title"]
```

取值时区分「数字」与「变量名」：
```cpp
auto ArgUInt = [](const std::vector<std::string>& A, size_t i, unsigned d) {
    if (i >= A.size()) return d;
    for (char c : A[i]) if (c < '0' || c > '9') return d;   // Title 等回退默认
    return (unsigned)std::stoul(A[i]);
};
```

**验证方式**：改脚本参数行的宽高，看日志里 `Init size=WxH` 是否随之变化
——「参数被解析出来」不等于「参数被消费」，必须看到下游真的用了它。

### 残留与风险

- `ArgUInt` 只支持数字；字符串参数（窗口标题、控件标签）仍用固定值。
- 映射名分发仍是 C++ 侧 switch，尚未下沉到语言层。

## 案例：两次重构「通用原语分派」均失败 —— 大改动缺分级验证（期七十八，2026-11-17）

### 症状

目标：把 `imgui.runscript` 里 200 行「按映射名逐原语硬编码」的分支改成通用分派，
让新增原语不必再改 C++。

两次尝试都是「编译通过、运行失败」：

- **第一次**（按「数字/非数字」推断参数类型）：LayoutDemo 先失败；
  修掉句柄占位符问题后 **daemon 直接崩溃**，验收脚本超时。
- **第二次**（改用显式签名表 `kSigs`，标注每位 u/d/s 类型）：
  编译零错误，但 **daemon 卡死** —— 进程存活、`service.ping` 不通、
  `requests/` 有滞留文件、`served op=imgui.runscript` 计数为 0。

两次都靠 `git checkout -- <file>` / `git stash` 回退，基线 4/4 PASS 可恢复。

### 定位手法（复盘：本该怎么查）

失败后回看，正确的排查顺序是：

1. **先只迁一个原语**。例如只把 `ImGuiSeparator`（零参数）走通用路径，
   其余仍走 switch；跑一次冒烟。零参原语不涉及类型绑定，是**最小风险切入点**。
2. **加「分派决策日志」**：每次调用前打印
   `map=ImGuiSetNextSize begin=1 siglen=2 use=2 kinds=uu`
   —— 一眼看出参数起止与类型序列是否符合预期。
3. **崩溃时先判断是「参数错」还是「状态错」**：
   参数错通常表现为 imgui 断言或越界读（进程死掉）；
   状态错（窗口栈不平衡、帧序错乱）表现为**卡死**——
   第二次失败就是卡死，说明某个原语没被正确推进或阻塞了泵。

### 根因（两次都是同一个方法论问题）

**一次性替换 200 行逻辑，编译通过就直接跑全量验收。**

- 编译通过 ≠ 语义正确。参数类型/位置错了，C++ 编译器完全看不出来。
- 四个脚本一次全跑，失败时无法定位是哪个原语的哪种绑定出错。
- 第一次失败后没有停下来分析，而是「猜一个点继续修」，
  结果从「局部错」变成「整体崩」。

具体技术点（第二次仍失败的原因，尚未完全定位）：
签名表覆盖了 17 个原语，但 `ImGuiInit` 特殊（无句柄前缀 + Range 出句柄）、
`Tree/TreePop` 有展开状态耦合、`Separator` 在脚本里是**裸 `WinHandle` 无括号**
（参数行不是 `( ... )` 形态，解析阶段可能没进 Args）。
裸 token 这种非常规写法是最可疑的遗漏点。

### 修复（本期）

**回退，不硬扛**。两次失败后选择 `git checkout` 恢复七期基线：

- `imgui.runscript` 保留 200 行逐原语 switch
- 三库回归 32/25/44 = 101 PASS
- runscript 四脚本 8/9/12/16 步全 PASS
- 工作区干净、stash 已清空

### 教训（可推广）

1. **重构分发/绑定类逻辑必须逐原语迁移 + 每步冒烟**，
   禁止「一次性替换 + 全量验收」。
2. **零参数/单参数原语先迁**，把框架跑通再迁复杂签名。
3. **失败两次即回退**，不要在不确定的状态上叠加更多修改。
   本期第二次失败时我已无法从日志区分「哪个原语导致卡死」——
   这就是该停手的信号。
4. **重构前先把「当前行为」固化成可重复的断言**
   （本项目已有 `imgui_runscript_check.py`，这点做对了，
   所以两次都能快速确认回退后基线正确）。

### 残留与风险

- 八期目标（下沉分派到语言层）**未完成**。
  `imgui.runscript` 仍是逐原语 switch，新增原语需改 C++。
- 若要重做，建议先做一件事：**打印并人工核对四个脚本每个节点的
  `{map, args[]}`**，特别是 `ImGuiSeparator` 这类裸 token 节点，
  确认解析器对「无括号参数行」的实际产出，再设计绑定规则。

## 案例：八期重试成功破案 —— 解析器剥空格致参数粘连（期七十八，2026-11-17）

### 背景

八期前两次尝试「通用分派」都失败（一次崩溃、一次卡死），已回退。
本期重试按复盘结论先做**零风险调查**，再动手改。

### 决定性手法：改 C++ 之前先用脚本复刻解析逻辑

不改代码、不编译、不起 daemon，用 Python 复刻 `.lan` 解析器（含「剥空格」
这一步），打印四个脚本的真实产出，并做 A/B 对照：

```
A 现状(剥空格)   ImGuiInit args=['(640400Title)']       <- 只有一个 token
B 修正(保留空格) ImGuiInit args=['640', '400', 'Title']  <- 三个 token
```

一眼看到根因。**这一步省掉了后续所有盲目试错。**

### 根因

C++ 解析器在建 `Body` 时把所有行的空格/TAB 剥掉：

```cpp
for (... ) if (C != 32 && C != 9 && C != 13) L.push_back(C);   // 剥空格
Body.push_back(L);
```

参数行 `"( 640 400 Title )"` 因此变成 `"(640400Title)"`，
后续按空格切只能得到 1 个 token → 签名表按位绑定只能绑到第 1 位 →
其余参数全缺（如 InputText 的缓冲区大小变 0）→ imgui 越界 → 崩溃或卡死。

### 修复

`Body` 保留**原始行**（仅去首尾空白），结构判定用去空白版本：

```cpp
std::string Trim;  // 仅用于判断 "{ }" 与空行
std::string Keep = L0;  // 实际存放，保留内部空格
```

### 重要教训：七期的「参数化成功」是假阳性

七期验证「参数生效」时只跑了 CounterWindow，而它的参数 `640 400`
**恰好等于默认值** —— 所以「日志显示 640x400」根本不能证明参数被消费。

八期用 LayoutDemo（`720 480`）做对照才暴露：

```
CounterWindow: InitArgs n=3 W=640 H=400    <- 与默认相同，无区分力
LayoutDemo:    InitArgs n=3 W=720 H=480    <- 参数真正生效
```

**验证参数化必须用「不等于默认值」的样本。**

### 渐进迁移的边界（本期实测）

| 步骤 | 内容 | 结果 |
| --- | --- | --- |
| 解析器修复 | Body 保留空格 | ✅ 4/4 PASS，已提交 |
| 第 1 步 | 零参数原语（NewFrame/Render/End/Destroy/Separator/TreePop） | ✅ 4/4 PASS，已提交 |
| 第 2 步 | 单 String 原语（Begin/Text/Tree） | ❌ 卡死，已回退 |

第 2 步失败原因未完全定位（疑与 `ImGuiBegin` 走通用路径后
`Tree`/`Text` 的调用顺序或 Range 语义有关）。
按既定原则「失败即回退」，回到第 1 步的已验证状态。

### 可推广结论

- **重构分发/绑定逻辑前，先用脚本复刻并打印中间产物做 A/B 对照**，
  比直接改 C++ 再跑崩溃要快一个数量级。
- **零参数原语适合作为渐进迁移的第一批**：不涉及类型绑定，纯状态推进。
- **一旦引入 String 参数，就涉及「变量名 vs 字面量」和 Range 返回语义**，
  复杂度陡增 —— 这一层要单独设计并单独验证。

## 案例：String 参数层可分性边界 —— Text 可迁，Begin/Tree 不可（期七十八，2026-11-17）

### 结论（实测）

在相同代码路径、相同绑定逻辑下，逐个添加 String 参数原语：

| 原语 | 结果 |
| --- | --- |
| `ImGuiText` | ✅ 4/4 PASS，daemon 稳定 |
| `ImGuiText` + `ImGuiBegin` + `ImGuiTree` | ❌ 卡死（EXIT=124，daemon 存活但 ping 不通） |

两者用的是**同一段通用分派代码**（只把 `M == "ImGuiText"` 扩成
`M == "ImGuiText" || M == "ImGuiBegin" || M == "ImGuiTree"`，
调用名由 `M` 决定），因此差异不在绑定逻辑，而在**原语自身属性**。

### 为什么 Text 能迁、Begin/Tree 不能

- `ImGuiText`：**叶级原语**，不改变 imgui 内部栈状态。
  调用失败也只是少画一段文字，不会让后续帧失效。
- `ImGuiBegin`：**改变窗口栈**。成功后必须配对 `ImGuiEnd`；
  若 `Begin` 走了通用路径而 `End` 走另一条路径（或反之），
  窗口栈失衡 → `ImGui::Render()` 抛异常 / 泵卡死。
- `ImGuiTree`：同样改变内部缩进/展开状态，必须与 `TreePop` 配对。

**判据：凡是「会改变 imgui 内部成对状态」的原语，不能与叶级原语混在同一批迁移**
——它们必须与其配对原语（End/TreePop）**成对迁移并成对验证**。

### 本条边界的用法

渐进迁移的正确分批方式应是**按「状态配对组」而非按「参数类型」**：

1. 叶级无状态：`Text` / `Separator` / `Slider*` / `Checkbox`（可单独迁）
2. 成对组：`Begin`+`End`、`Tree`+`TreePop`（必须同时迁、同时验）
3. 帧级：`NewFrame`+`Render`（成对）
4. 生命周期：`Init`+`Destroy`（成对）

本期按「参数类型（零参 / 单 String）」分批，第 1 批（零参）恰好跨越了
`End`/`Render`/`Destroy` 等成对原语的**一半**，只是因为这些原语走
`CallNoArg` 且配对方也在同一批，才侥幸没暴露问题。
一旦 `Begin`/`Tree` 单独进入而配对方留在 switch，失衡立即出现。

### 残留

`ImGuiBegin`/`ImGuiTree` 仍走原 switch。若要迁移，须与
`ImGuiEnd`/`ImGuiTreePop` 作为一组同时迁移。

---

## 期八·参数层下沉完成（2026-11-17）：类型不匹配是"静默失效"

### 症状

- 原语调用返回成功（`ok=1`）、步数判定通过、daemon 存活，
  **但参数根本没生效** —— 只有打印实际消费值才能发现。
- 更隐蔽的一种：整组原语迁移后**数量看起来对**，实则把不该无效的也无效了。

### 定位手法

1. **先做零风险调查**：用 Python 复刻解析器，A/B 对照打印真实产出。
   本次正是靠这个发现"剥空格致参数粘连"（`['(640400Title)']` vs `['640','400','Title']`），
   一轮就定位了两次整体重构失败的真因。
2. **证据必须与默认值可区分**。七期用 CounterWindow 的 640x400 证明参数化成功，
   但 640x400 **恰好等于默认值**，属假阳性；必须用 LayoutDemo 的 720x480。
   每步迁移都在 `< 原默认值>` 之上取一个不同值实测。
3. **读原语侧取值实现，而不是相信签名注释**。`DomainDouble` 的实现是：
   ```cpp
   if (E.KeySpace == nullptr || E.Size != sizeof(double)) return Default;
   ```
   即**尺寸不符就当缺失**，不报错、不抛异常。

### 根因（本轮实际踩到的两处）

1. **Double 参数被按 UInt 绑定**：`SameLine`/`Indent` 取 `DomainDouble`，
   但用 `MakeUIntE`（4 字节）绑定 → `Size != sizeof(double)` → 判缺失 → 恒返回默认值
   （SameLine 得 -1、Indent 得 0），参数静默失效。
   修复：新增 `MakeDoubleE` 构造 8 字节元素。
   证据：LayoutDemo 给 `Indent=16` 而旧硬编码是 8，
   实测 `ImGuiIndent val=16.000 double` 才证明生效（若仍是 UInt 绑定会得 0）。
2. **参数槽不足**：`Checkbox`/`SliderInt`/`SliderFloat` 只填了 2 个槽，
   实际签名要 3 / 5 个。多出的槽缺失 → `Domain*` 取默认 →
   Checkbox 初值恒 false、Slider 恒 0/0/100，**功能看似可用实则参数全废**。

### 插入 if/else 链的陷阱

把独立 `if` 块插进 `else if` 链**中途**，会把它断成两段，
链尾的 `else { (skipped) }` 于是把后续所有未匹配原语记成跳过。
指纹：**步数整体变多**（8/9/12/16 → 9/11/14/18），而不是变少。
看到"步数多了"先查 if/else 链是否被截断，别怀疑到原语逻辑上。

### 迁移纪律（本轮验证有效）

- 每次只迁**一个原语或一组自洽的状态配对**，编译后单独跑该脚本。
- 通用分支一律 `continue` 收尾；迁移完成后删除永久不可达的旧分支（本次 -77 行），
  否则将来误读成"两条路径都在生效"。
- 成对依据：叶级（Text/Separator/Button/Slider/Checkbox）可单独迁；
  `Begin`+`End`、`Tree`+`TreePop`、`NewFrame`+`Render`、`Init`+`Destroy` 必须成组迁。

### 验证配方

```bash
# 编译（先停 daemon，否则占用链接产物）
taskkill //F //IM Service_Base.exe
MSBuild.exe Service_Base/Service_Base.vcxproj -p:Configuration=Release -p:Platform=x64

# 起 daemon（cwd 必须 x64/Release，内核用相对路径 ..\..\KRS）
cd x64/Release && ./Service_Base.exe --daemon

# 五脚本回归（含期八新增 WidgetsDemo）
python tools/imgui_runscript_check.py     # 期望 8/9/12/16/9 步全 PASS

# 三库回归（cwd 必须是仓库根 x64/Release，否则会假 FAIL）
cd x64/Release && ./ImGuiCore_Base.exe    # 32 PASS
                   ./ImGuiWidget_Base.exe # 25 PASS
                   ./ImGuiTheme_Base.exe  # 44 PASS

# 打包环境用 SVC_EXCHANGE_DIR 指过去，无需在包里放 tools/
SVC_EXCHANGE_DIR=".../dist/Q_A_Service_W4.85/KRS/Service_Exchange" python tools/svc.py service.ping '{}'
```

**三库回归必须从仓库根 `x64/Release` 运行**。在各自项目的 `x64/Release` 下跑
会因拿不到 `..\..\KRS` 而假 FAIL（Core 掉到 30/2、Widget 24/1、Theme 43/1）。
这是环境错误，不是代码回归 —— 别据此回退代码。

### 残留与风险

- `SameLine`/`Indent` 的 Double 元素由 `ResizeElementFunction` 分配 8 字节，
  依赖 `Size` 字段被正确写入；若将来换分配路径需重新验证 `DomainDouble` 能读到。
- 参数绑定仍按**脚本 token 位置**推断，未引入 `.pi` 里的原语签名声明。
  当前五脚本形态固定，可满足；若脚本写法变化（如省略句柄占位符），
  需改为显式签名表。
- `ImGuiInit` 的参数行**无句柄占位符**，与其余原语不同，绑定从索引 0 起，
  代码里单独处理 —— 新增原语时不要照搬"跳过首个变量 token"的规则。

---

## 期九（2026-11-17）：签名表绑定 + 控件交互闭环

### 症状

1. 期八是「每个原语一份手写绑定」，同类错误逐个复制：
   Double 按 UInt 绑、参数槽不足 —— 修一处，另一处照旧犯。
2. 所有控件验证只到「调用成功、参数对了」，**Range 永远只反映初值**。
   headless 没有输入事件源，点击/勾选/拖动在脚本路径下完全无法验证。

### 定位手法

- **一张签名表 + 单一绑定器**替代逐原语手写：`u=UInt(4B) i=Int(4B) b=Bool(4B)
  d=Double(8B) s=String`。类型严格对齐原语侧 `Domain*` 的校验，不靠数值猜类型。
  净减 145 行，且同类错误不再能重复出现。
- 验证绑定是否生效：临时打印每个槽的**实际类型与值**（`u:720 s:Title d:8.0`），
  而不是只看步骤 ok。类型错了原语侧不报错、直接回落默认值 —— 静默失效。

### 根因（三处，全部是「静默失效」）

1. **`DomainBool` 要求 4 字节**：实现是 `if (E.Size != sizeof(unsigned int))
   return Default;`，按 UInt 读，**不是** `sizeof(bool)=1`。
   而 `MakeBoolE` 产出 1 字节 → Checkbox 初值一直被判定缺失、恒回落 false，
   即「设了勾选态却永远不生效」。绑定时改用 4 字节 UInt。
2. **`|=` 是浅指针拷贝**（`Size/KeySpace` 直接赋），不是移动语义。
   槽与源共享同一块内存，而 `~Element()` 会 `delete[]` 它。
   移入后必须立刻 `ZeroElementFunction(源)`，否则二次释放。
3. **`GetEleOrder` 是原址映射** `((Element*)KeySpace)[i]`，
   `ReleaseElementFunction(Dom)` 只 `delete[]` 数组本身，**不调用各槽析构** ——
   槽内内存必须逐槽显式释放，否则全部泄漏。

### 交互闭环的三个必要条件是**串联**的，缺一即「位置对、按下对、hovered 仍为 0」

1. **窗口尺寸必须固定**。`Begin` 未设尺寸时窗口按内容自适应，实测收缩到
   `32x35`，而控件布局矩形 `(68,87)-(188,117)` 已落在窗口外 →
   `FindHoveredWindowEx` 命中失败。改为按 `DisplaySize*0.6` 设
   `SetNextWindowSize(cond=Appearing)`。**诊断指纹**：打印
   `GetWindowWidth/Height` 与 `GetItemRectMin/Max`，若窗口尺寸远小于
   item 矩形，就是这个原因。
2. **必须关 `ConfigInputTrickleEventQueue`**。默认 true 会把「移动」与
   「按下」拆到**不同帧**分派，同一帧内永远凑不齐一次点击。
3. **点击跨两帧**：imgui 的点击 = 上一帧按下 + 本帧松开。所以顺序必须是
   `InjectClick → NewFrame/Button/End/Render → InjectRelease →
   NewFrame/Button/End/Render`。单帧注入永远 `clicked=0`。

### 可观测性设计

`AddStep` 的 `val` 保留句柄语义，**bit30 = 本次控件返回态**。
这样脚本层就能看出「点击是否成立」，而不只是「调用是否成功」：
实测第二条 `ImGuiButton val=1073741831`（bit30 置位）即点击成立。

### 验证配方

```bash
# 1) 符号表重建：删 MapTable 对象触发（生成器在对象齐全时会 skip）
rm -f KRS/ImGuiCore_KRS/3473413.txt
cd x64/Release && ./ImGuiCore_Base.exe      # 期望 32 PASS，且重建符号表

# 2) **务必确认 DLL 也重新编译**：内核桥接用的是 x64/Debug/ImGuiCore_Base.dll，
#    不是 Release exe。只编 Release 会表现为 found=0（符号表有名字却解析不到）。
MSBuild ImGuiCore_Base.vcxproj -p:Configuration=Debug -p:Platform=x64
cp ImGuiCore_Base/x64/Debug/ImGuiCore_Base.dll x64/Debug/

# 3) 桥接探针（imgui.probe 的名单是硬编码的，新增符号要同步加进去）
python tools/imgui_probe.py                 # 期望 names=N founds=N 全 1

# 4) 交互闭环
python tools/imgui_interact_check.py        # 期望 Button Range 为真: True
```

### 残留与风险

- `imgui.probe` 的符号名单是**硬编码**在 ServiceDaemon 里的，新增原语必须
  三处同步：Core 导出、`ImGuiCoreKRSData.cpp` 的 `Names[]`、probe 名单。
  漏掉任一处表现为 `found=0` 或 probe 里根本看不到。
- 交互注入只验证了 Button 的点击。Checkbox/Slider 的拖动交互虽已具备
  （注入能力与原语齐备），但尚未写端到端用例。
- `daemon_err.log` 的 `[MF] bad-free` 在期八基线同样存在（单脚本约 8 条），
  属既有问题；期九改为逐槽显式释放后未进一步恶化，但根因未彻底定位。

---

## 期九·续（2026-11-17）：bad-free 真凶与控件交互的两处语义陷阱

### 一、`[MF] bad-free` 每节点一条 —— 视图被 Release

**症状**

`imgui.runscript` 每执行一个节点就在 `daemon_err.log` 留一条
`[MF] bad-free`。不崩溃、功能正常，只是日志污染。极简 `Init+Destroy`
脚本恰好 2 条 = 节点数，说明与具体原语无关，在通用路径上。

**定位手法（可复用）**

给魔数分配器加一张「活跃指针哈希表」：
- 分配时登记、正常释放时移除；
- 释放时若命不中表 → 打印 `kind=FOREIGN(not from new/new[])`；
  命中表 → `kind=DOUBLE-FREE(ours)`。

这一步把「两种修法完全不同的故障」区分开了。实测全部是 `FOREIGN`，
且 `alloc_from`/`size` 是 `0x4` / `4294967296` 这类垃圾值 ——
说明这块"头"根本不是本分配器的，指针指向别处。
若无此分类，会误判成双重释放去改 Element 所有权，方向全错。

**根因**

`SvcUMSCall` 把 `Rng` 填成**引擎写入的视图**（KeySpace 指向引擎内部
材料/缓存，不是本函数 `new[]` 的）。随后 `ReleaseElementFunction(Rng)`
`delete[]` 了别人的内存。正是 AGENTS.md 那条：

> 从 EES/字典读取得到的对象是视图，只能 `ZeroElementFunction`，
> 不能 `ReleaseElementFunction`。

**修复**：所有 `Rng` 改 `ZeroElementFunction`（9 处，runscript + smoke 两条
路径都踩了）。`Dom` 及其槽是自己 `new[]` 的，仍用 `Release` —— 不能一刀切。

**验证**：干净 daemon 上 `ping`+`kbase.list` 为 0 条；修复后八脚本全跑 0 条。

### 二、控件状态必须跨帧持久，否则「命中了但永不翻转」

**症状**：Checkbox 点击时 `hov=1`、`rel=1`（命中与松开都正确），
但返回值恒等于初值。Slider 同理，值永远不动。

**根因**：imgui 的 Checkbox/Slider 靠「调用方持有的持久变量」维持状态。
脚本每帧都从 Domain 重新取初值，用栈上临时变量就被每帧重置。

**修复**：在 `ContextEntry` 里按 (类型, 标签) 记住上一帧结果，
等价于调用方持有持久变量。

### 三、`PutInt` 把「要输出的值」当成了长度

```cpp
// 错：ResizeElementFunction 的 Domain 是**长度**，Range.Size = 该值并分配同等字节
GetUIntElement(U) = (unsigned int)Value;   // 输出 53 → 分配 53 字节，Size=53
ResizeElementFunction(U, Range);
```

后果：调用方按 `Size == sizeof(int)` 判类型时全部落空，
表现为「Slider 的值永远读不出来」。修复：填 `sizeof(int)`。
**推广判据**：凡 `ResizeElementFunction` 前给 U 赋值的，那个值必须是**字节数**，
不是业务值。同类函数（`PutBool`/`PutDouble`/`MakeBytesE`）都要照此检查。

### 四、`val` 编码冲突 —— 症状是「读出的值是编码本身」

先用 bit31 标记「有数值」并把值放高 16 位，但 bit30 已被「返回真」占用，
两者互相覆盖，Slider 读出 `49205`（= 编码）而不是 `53`。

最终约定：
```
低 16 位   = 句柄（既有语义）
bit30      = 控件返回真
bit29      = 本步有数值返回
位 20..27  = 数值低 8 位（SliderInt 范围 0..100，够用）
```

### 五、交互脚本的正确帧结构（三个交互都靠它）

第 1 帧**不要放控件**，只 `Begin/End/Render` 把窗口与布局立起来；
之后每个交互动作占一帧：

```
帧1  Begin/End/Render                    （立布局）
    InjectClick(x,y)                     （帧前注入按下）
帧2  Begin → 控件 → End → Render          （按下帧：active 置起）
    InjectRelease(x,y)                   （帧前注入松开）
帧3  Begin → 控件 → End → Render          （松开帧：返回值翻转）
```

若第 1 帧就放控件，布局时序变化会让后续坐标对不上（实测 `y` 偏出矩形）。

`SetNextWindowSize` 用 `Once` 不用 `Appearing`：Appearing 在窗口每次
重新出现时都会再设一次，会打断连续的点击判定期。

### 验证配方

```bash
python tools/imgui_runscript_check.py    # 八脚本 8/9/12/16/9/18/18/23 步全 PASS
python tools/imgui_interact_check.py     # Button/Checkbox/Slider 三项全 PASS
grep -c bad-free x64/Release/daemon_err.log   # 期望 0
```

### 残留与风险

- Slider 的数值通道只有 8 位（0..255）。若滑块范围超出，需扩位或改协议。
- 交互用例依赖硬编码坐标（如 Checkbox 中心 93,96）。窗口尺寸/样式一变
  就会失效；更稳妥的做法是先读 `GetItemRectMin/Max` 反推坐标，
  但这需要额外原语暴露矩形。

---

## 期九·再续（2026-11-17）：Bool 宽度规范错配 + 「误释放 vs 漏释放」量化

### 一、`DomainBool` 是唯一按 4 字节读 bool 的地方

**症状**：按引擎规范产出的 1 字节 Bool 传给 Checkbox，初值被静默忽略、恒为 false。

**定位手法（关键：先数清约定，再判谁是异类）**

```bash
grep -rn "DomainBool" --include=*.cpp --include=*.h . | grep -v x64   # 只 1 处消费
grep -rn "&BoolSet"  --include=*.cpp --include=*.h . | grep -v x64   # 81 处
grep -rn "NewBoolElementFunction\|MakeBoolE\|GetBoolElement" ...     # 1130 处
```

`BoolSetTest` 的判据就是 `Domain.Size == sizeof(bool)`（1 字节）。
**消费方 1 处 vs 生产方 1130 处** → 异类是 `DomainBool` 的 4 字节要求
（应是从 `DomainUInt` 复制时漏改）。这个「数约数」的动作比读代码更快定性。

**修法**：同时接受 1 与 4 字节——先认规范（1 字节），再认既有的 UInt 写法。
**不能**直接改成只认 1 字节：那会让既有按 `MakeUIntE(1)` 传值的调用方失效。

**教训**：期九前半段我是「在绑定层绕开」（Checkbox 改按 4 字节 UInt 绑），
那是**绕过不是修复** —— 其他按规范传 1 字节的调用方仍会踩。

### 二、把「误释放」与「漏释放」变成可量化

修 bad-free 时最容易犯的错：把 `Release` 一刀切成 `Zero`，
bad-free 消失了，但自有内存不再释放 —— 问题从「崩」变成「慢慢涨」。

三个工具：
- `MemProbeLiveQuery(P)`：某指针是否真属本分配器 → **该 Release 还是该 Zero 的权威判据**
- `MemProbeLiveStats()` + op `mem.stats`：活跃指针数/字节数，前后取差值
- `tools/imgui_leak_check.py`：跑 N 轮看净增长

**实测得到的结论（必须记）**：只发 `service.ping` + `kbase.list`
（完全不碰 imgui/runscript）也每轮稳定 **+9032 个对象**；
runscript 每轮 **+643**。两者都是**请求分发公共路径的既有泄漏**，
与 imgui 无关，也与本次改动无关 —— 不要误记到 imgui 账上。

判据：**用一个「最简 op」做对照**。若最简 op 也涨，泄漏就在框架层，
再去翻业务代码是白费力气。

### 三、给 Core 测试加「双向断言」才能防住宽度类回归

宽度错配这类问题，只测一种形态会漏。本次新增两条：
```
P3 Checkbox 接受 1 字节 Bool 初值    ← 规范形态生效
P3 Checkbox 接受 4 字节 Bool 初值    ← 既有调用方不受影响
```
Core 断言 32 → 34 PASS。

**模式**：当一个字段存在「规范形态」与「历史形态」两种编码时，
两种都要有断言，否则「修好一边、弄坏另一边」不会被发现。

### 验证配方

```bash
MSBuild ImGuiCore_Base.vcxproj -p:Configuration=Release -p:Platform=x64
cd x64/Release && ./ImGuiCore_Base.exe        # 期望 34 PASS
python tools/imgui_runscript_check.py         # 八脚本全 PASS
python tools/imgui_interact_check.py          # Button/Checkbox/Slider 三项 PASS
python tools/imgui_leak_check.py ping 3       # 对照：最简 op 的净增长（既有量）
grep -c bad-free x64/Release/daemon_err.log   # 期望 0
```

### 残留与风险

- **框架层泄漏未修**：`ping`/`kbase.list` 每轮 +9032 对象。属分发公共路径，
  影响所有 op。daemon 长时间运行会持续涨内存，需要单独一轮排查
  （建议从 `ServiceDaemonMain` 的请求/响应 Element 生命周期入手）。
- runscript 自身仍有每轮 +643 的净增长（其中既有引擎缓存，也可能含我未发现的漏点）。
  在框架层泄漏修掉之前，无法把这两部分干净分离。

---

## 期九·收尾（2026-11-17）：框架层泄漏的定位顺序与「深释放」的正确写法

### 定位顺序（这个顺序很关键，颠倒了会白费很多力气）

1. **先按 op 拆**：`tools/svc_leak_by_op.py` 分别量 `ping` / `kbase.list`。
   结果 `ping 108/轮`、`kbase.list 8996/轮` —— 立刻知道是两个不同来源，
   不是同一个 bug。若只看总数会以为是一个大问题。
2. **再在分支内按阶段打点**：`ping.enter → after.make → after.pack →
   after.release → pre.respond → after.relNx → after.tail`。
   得到 `SvcRespond +18`、`下一轮读请求 +15`。
3. **最后做「空闲对照」**：完全不发请求等 6 秒，实测 **+27**。
   这一步排除了「剩余增长是请求泄漏」的误判 —— 后台线程本来就在分配。

### 根因：`ReleaseElementFunction` 不递归

```cpp
bool ReleaseElementFunction(Element& Domain, Element& Range)
{
    if (Range.Size != 0 && Range.KeySpace != nullptr) delete[] Range.KeySpace;
    Range.Size = 0; Range.KeySpace = nullptr;
}
```

它只删**外层数组**。而 `Pack` / `ServicePackFunction` / `DecodeInto`
产出的都是嵌套序（`CopyElementFunction` 深拷贝，每个槽各持一段独立
`new[]`）。一次响应根 = `{类型, Order[4]}`，Order 每项又是序偶，
十几个元素全被漏掉 —— 与节点数无关，是**固定每轮十几个**。

### 深释放的两个必经点

**① 递归判据必须双重**，只用 `Size % sizeof(Element) == 0` 会崩：

```cpp
if (E.Size % sizeof(Element) == 0) {          // 形状像序
    for (每个槽) {
        if (子指针 && MemProbeLiveQuery(子指针)) // 且确实属于本分配器
            ReleaseOrderDeep(子);
        else Zero(子);                        // 视图/字节流里的假指针，跳过
    }
}
ReleaseElementFunction(EmptyElement, E);       // 外层照常释放
```

**实测教训**：只判形状就递归，会把「16 字节的字节流」当成 1 个 Element
读，取出垃圾指针去 `free` → **直接段错误**。`MemProbeLiveQuery` 这一条
守卫是必须的，不是可选的保险。

**② `|=` 浅拷贝 + 先 Zero 后 Release = 静默泄漏**：

```cpp
// 错：Zero 已把 NameC 的 KeySpace 置空，后面 Release 变成空操作
GetEleOrder(FDomain, 1) |= NameC;   // 槽与 NameC 共享同一指针
...
ZeroElementFunction(GetEleOrder(FDomain, 1));
ZeroElementFunction(EmptyElement, NameC);
ReleaseElementFunction(EmptyElement, NameC);   // ← 漏了这块内存

// 对：释放槽，不再碰 NameC
ReleaseElementFunction(EmptyElement, GetEleOrder(FDomain, 1));
ReleaseElementFunction(EmptyElement, FDomain);
ZeroElementFunction(EmptyElement, NameC);
```

**判据**：凡 `|=` 之后既 `Zero` 了槽又 `Release` 了源，必有一块漏掉。
这个模式在 `SvcField` 里存在了很久，靠量化和逐个函数核对才抓到。

### 效果与边界（如实）

| op | 修复前 | 修复后 |
|---|---|---|
| `service.ping` | 108/轮 | **36/轮**（-67%） |
| `kbase.list` | 8996/轮 | **4532/轮**（-50%） |

**没有归零，是如实结果**。剩余部分含后台线程的持续分配：
完全不发请求、空闲 6 秒也 +27，说明这部分与请求处理无关，属轮询/
看门狗的既有分配，不在本轮范围。

### 验证配方

```bash
python tools/svc_leak_by_op.py 3        # 按 op 量净增长
python tools/imgui_runscript_check.py   # 八脚本全 PASS
python tools/imgui_interact_check.py    # 交互三项 PASS
grep -c bad-free x64/Release/daemon_err.log   # 期望 0
```

**改释放逻辑后必须同时看三件事**：功能是否仍 PASS、bad-free 是否仍为 0、
净增长是否下降。只盯着其中一项会漏掉「从泄漏变成崩溃」或反过来。

### 残留与风险

- 深释放依赖 `MemProbeLiveQuery`。若将来关闭魔数分配器（`QA_MEMPROBE=0`），
  该函数恒返回 0，深释放会退化成「只放外层 + 槽置空」= 回到浅释放状态。
  这不是回归（不会崩），但泄漏会回来。要长期解决应改成显式的
  「哪些槽持有所有权」标记，而不是靠分配器反查。
- `kbase.list` 的 4532/轮未拆开，可能仍含引擎侧（`ServiceKBaseListFunction`）
  的分配。要继续压，下一步应在这个函数内按阶段打点。

---

## 期九·kbase.list 泄漏：三条路都试过，结论是「不可安全回收」

`kbase.list` 每轮 +4535 个对象，是框架里剩余的最大一项。这一轮把它按三条路
各试了一遍，全部失败，记录如下以免重走。

### 已探明的事实

- 泄漏量稳定线性：`[4535, 4538, 4521]`，不回落。
- 两次调用返回的 payload **完全相同**（23644 字节，逐字节相等）。
- 定位到 `ServiceKBaseListFunction` 末尾：`SvcPack(4, List, Range)` 把 `List`
  深拷贝进 `Range`，随后 `ReleaseElementFunction(List)` 是**浅释放**，
  丢掉 `List` 全部槽（每槽一个 `Entry`，每条目又是多层嵌套序）。

### 三条失败路径

| 方案 | 结果 |
|---|---|
| 递归深释放 `List` | 栈溢出 `0xC00000FD`（数百条目 × 多层） |
| 改成迭代 BFS + 逆序释放 | 段错误 |
| 深度限制到 1 或 2 | 仍段错误 |

**关键结论**：`List` 槽内的缓冲虽然由 `new[]` 分配（`MemProbeLiveQuery`
返回真），但它们**与引擎内部状态共享**——释放后引擎仍在使用，随即崩溃。
所以「指针属于本分配器」**不等于**「本函数拥有它」。这是我这一轮最重要的
认知修正：`MemProbeLiveQuery` 只能排除外来指针，**不能判定所有权**。

对比：`ServiceRespondFunction` 的 `Root` 是**纯本函数自建、无外部共享**，
深释放安全且有效（108→36）。同一个 helper 用在两处，一处成功一处崩溃，
差别就在「是否与引擎共享」。

### 一个曾误导自己的现象

把 daemon 侧 helper 从「无限递归」改成「深度 2」后，ping 反而从 36 退回 94。
说明**深度限制并非越保守越安全**——`ping` 那棵树恰好需要递归到底才能回收干净，
砍到 2 层反而提前停止、留下泄漏。两个场景需要不同策略，不能共用一个参数。

### 为什么不缓存（虽然结果可复现）

两次返回完全相同，看起来可以直接缓存。**没做**，理由：知识库在运行期会变
（挂载/卸载、`assist.kb.load`），而 `ServiceKBaseListFunction` 没有任何
失效通知机制。加了缓存就要同时设计失效，否则前端会显示过期的知识库列表
——这是**正确性风险**，比内存增长更严重。内存增长是线性且可预期的，
过期数据是静默错误，二者不能互换。

### 若将来要真正解决

应按「设计层」而不是「释放层」入手，二选一：

1. **复用 `List`**：把列表对象缓存在服务侧，仅在知识库变更时重建
   （需要 `LoadCoreKRSManagement` / 挂载路径发出失效信号）。
2. **流式生成**：`SvcPack` 前就把条目直接编码进 `Range`，不构造完整 `List`
   中间态（改造面较大，但能一次性消掉这 4535）。

两条都超出「修释放逻辑」的范围，属下一轮的工作。

### 残留（如实）

- `kbase.list`：+4535/轮，**未修**。功能正确、不崩溃、线性增长。
- `service.ping`：+36/轮（其中含空闲期也存在的后台分配 +27）。
- 两者都远低于最初的 9032/8996，但**都不是零**。

---

## 期九·流式生成 kbase.list：改造未完成，但把结构摸清了

目标是让 `kbase.list` 不构造完整 `List` 元素树（55 条 × 多层 = 4500+ 临时对象），
改为逐条编码成字节。**本轮未完成，已全部回退**，但过程中确认了几件有长期价值的事实。

### 已证实的事实（可直接复用，不必重查）

实测诊断输出：
```
[LIST] slots=55 Count=54 End=54
[ADD]  idx=0 size=32 type=4 bytes=5
[ADD]  idx=1 size=32 type=4 bytes=229
[FIN]  count=55 bytes=11978
```

- 内核登记表 `End = 54`，`Count = 54`，`List` 槽数 `= Count+1 = 55`
  （第 0 槽是"系统内核知识库"条目）。三个数自洽，**基线没有 off-by-one**。
- 响应 wire 格式：`MAGIC(4) VER(4) [TagOrder][count=4][seqPkg][okPkg][payloadPkg][errPkg]`，
  其中 `payloadPkg = [TagOrder][count=55][entry...]`。
- `KRS/*_KRS` 目录有 55 个，但登记表只认 54 项 —— **不要拿目录数推断条目数**。

### 改造卡在哪：payload 需要"绕过类型包"才能省对象

`OrderAccum` 逐条 `EncodeInto` 是对的（实测 `count=55 bytes=11978` 与基线吻合），
问题出在**响应层**：`SvcRespond` → `ServiceRespondFunction` 会用
`CopyTypedPackage` 把 payload 深拷贝进 `Root` 再 `EncodeInto`。
只要 payload 还是个 Element，这一层深拷贝就会把省下的对象全部重建回来。

要真正省，必须让响应函数直接拼字节（我写了 `ServiceRespondRawFunction`），
随之带来两个必须一起改的点：

1. **分流依据不能靠 `TPType(PayPkg)==3`**。`Finish` 造的裸字节不是标准包，
   `TPType` 返回 `UINT_MAX`；而把它包成 `TagStream` 又会让 payload 多一层。
   试过的两种写法分别导致 `count` 变 56（多补空槽）和多一层嵌套，wire 不一致。
2. **`SvcRespond` 里槽位与 `PayPkg` 是浅拷贝共享**，原地覆盖后必须 detach，
   否则外层 `ReleaseOrderDeep(PayPkg)` 会二次释放。

### 判断：这件事的改造面被低估了

原以为是"函数内换个累积方式"，实际牵动 `SvcRespond` 的分流契约、
`ServiceRespondFunction` 的 payload 语义、以及 `TPType` 这条贯穿全 op 的判断。
在没有 golden 字节回归保护之前继续改，风险是把**所有 op** 的响应格式搞坏。

**已产出但未落地的资产**：`tools/svc_raw_bytes.py`（取 op 的原始响应字节并做
逐字节 diff）。它正是这类改造需要的护栏 —— 只测 `ok=True` 发现不了
"payload 少一层嵌套"这种问题（我这次就靠它定位到 `count` 差 1、`system` 字段丢失）。

### 下次接手的最小可行路径

1. 先用 `svc_raw_bytes.py kbase.list base.bin` 存 golden（多次调用确认字节稳定）。
2. 只改 `ServiceKBaseListFunction` 的累积方式，**保持 `SvcPack(4, List, Range)` 不变**，
   让 `OrderAccum` 产出的字节经一次 `DecodeInto` 变回元素 —— 这样格式绝对一致，
   但对象数不会降（只是把构造换成了解码）。
3. 真要降对象数，必须**同时**改 `SvcRespond` 分流 + `ServiceRespondFunction` 的
   payload 契约，并用 golden diff 覆盖全部 op 的响应，而不是只测 `kbase.list`。

### 残留（如实）

- `kbase.list` 仍为 +4535/轮，**本轮未修**。
- 基线状态：`service.ping +36/轮`、`kbase.list +4535/轮`、bad-free 0、八脚本与交互三项全 PASS。

---

## 期九·续（2026-11-17）：kbase.list 泄漏点已精确定位，但三条解法都失败

### 已精确定位的结论（可直接引用，不必重测）

在 daemon 的 `kbase.list` 分支三处打点（函数前 / 函数后 / 分支后）：

```
[KB] before func  leaks=370104
[KB] after  func  leaks=374551 done=1     <- +4447
[KB] after  branch leaks=374551           <- +0
```

**泄漏 100% 在 `ServiceKBaseListFunction` 内部，响应路径一个对象都不漏**。
这否掉了我此前两个猜测：不是 `SvcRespond`、也不是 `PayPkg` 的释放。

### 根因：`Pack` 是字节拷贝，造成所有权别名

```cpp
bool ServicePackFunction(Element& Domain, Element& Range)
{
    NewOrderedPairFunction(EmptyElement, Range);
    CopyElementFunction(...);   // 逐字节拷贝，不是递归深拷贝
    CopyElementFunction(...);
}
```

`CopyElementFunction` 只是 `new char[Size]` + `memcpy`。当内容是 Element 序时，
拷贝出的 **子 Element 结构体里仍是原指针** —— Range 与源共享同一批内层缓冲。

于是形成死结：
- 浅释放源 → 内层全漏（就是这 4535）
- 深释放源 → 释放了副本仍在用的内存 → 段错误

**这也解释了为什么之前深释放 `List` 必崩**：不是"所有权判定错了"，
而是 Pack 之后两边本来就在共享。

### 试过并失败的第三条路：把 Pack 改成真深拷贝

想法是让两边独立，然后各自深释放。实测**明确回归**：

| 指标 | 基线 | 深拷贝版 |
|---|---|---|
| `kbase.list` | 4535/轮 | **12183/轮** |
| `service.ping` | 36/轮 | **66/轮** |

原因：深拷贝新增一整棵树，而各处的释放点仍然是浅释放，净增反而翻倍。
**结论：改 Pack 的拷贝语义不是解法** —— 它只把"共享"变成"多一份"，没解决释放。

关键判据：`snapshot.py check` 13 项全 PASS（字节格式没变，说明改动本身没破坏协议），
但泄漏翻倍，所以是纯粹的负收益，已回退。

### 下次要动的正确位置

必须**同时**改「拷贝语义」和「所有释放点」，二者缺一即失败：

1. Pack 改深拷贝（已验证可行、格式不变）
2. 与此同步，把 `ServiceKBaseListFunction` 里 17 处 `ReleaseElementFunction`
   全部换成深释放 —— 我这次只改了 `List` 一处，所以净增翻倍。
3. 用 `snapshot.py` 保证 13 项响应字节不变，用 `svc_leak_by_op.py` 保证净增下降。

不要只改一边。这轮两次失败（第一次流式、这次深拷贝）都是"改了一边"。

### 本轮交付

- `tools/svc_raw_bytes.py`：单 op 原始响应字节 + 逐字节 diff
- `tools/svc_snapshot.py`：13 个只读 op 的基线快照（save/check），已实测可复现
- 已剔除不可复现项：`ws.sol.list`（参数不吻合会阻塞）、`inspect.machine`
  （内容每次不同）、`mem.stats`（数值持续变化）

### 残留（如实）

- `kbase.list` +4535/轮、`service.ping` +36/轮，**均未修**。
- 基线其余全绿：八脚本 / 交互三项 / 三库 103 断言 / 快照 13 项 / bad-free 0。
- 曾观察到一次 `[MF] bad-free kind=DOUBLE-FREE` 后无法复现（连续多轮全 0）；
  当时二进制与基线源码逐字节相同，非本轮引入。

---

## 期九·完整方案也失败（2026-11-17）：Pack 深拷贝方向被证伪

上一轮结论是"必须同时改拷贝语义与全部释放点"。这一轮**严格照做了**，结果仍失败。
结论要修正：**改 Pack 的拷贝语义本身是错的方向**，不是"配合不够"。

### 实测数据（三次尝试，同一基线）

| 配置 | `service.ping` | `kbase.list` | 崩溃 |
|---|---|---|---|
| 基线 | 36/轮 | 4535/轮 | 否 |
| Pack 深拷贝 + 只深放 `List` | **66/轮** | **12183/轮** | 否 |
| Pack 深拷贝 + 深放 `List` + 17 处字段包 | — | — | **AV 0xC0000005** |
| Pack 深拷贝 + 深放 `List`（字段包浅放） | **66/轮** | **12220/轮** | 否 |

关键读法：**只要 Pack 改深拷贝，`ping` 就从 36 涨到 66** —— `ping` 的 payload
只有 "pong" 四个字节，根本没有嵌套结构，却也翻倍。这证明深拷贝本身在
**每一层 Pack 调用上**都新增一份完整副本，而净增是按 Pack 调用次数累积的，
不是按内容大小。`kbase.list` 翻到 12k 同理（55 条 × 9 字段 × 每字段一次 Pack）。

### 为什么"同时改"也救不回来

即使把 18 处释放点全改成深释放，仍会 AV 崩溃。原因：

`CopyTypedPackage` 只对 `TagOrder` 内容递归，其余类型走 `CopyElementFunction`
（字节拷贝）。所以**混合结构里仍有共享缓冲**：Order 层独立了、叶子层还在别名。
于是"深释放叶子"必然释放到别人仍在用的内存 → AV。

也就是说：深拷贝**不是彻底的**，它只解决了 Order 层的别名，叶子层没解决。
在部分独立的图上做深释放，比全共享更危险（全共享时浅释放只是漏，部分共享时会崩）。

### 这轮唯一确认为正收益的改动

`ReleaseOrderDeep` 从**无界递归**改成**深度上限 12**。这不是修泄漏，是修
「为什么会栈溢出 0xC00000FD」：字节拷贝造成的别名可以形成环，无界递归遇环
就是无限深。加了上限后这条崩溃路径被彻底堵死，与泄漏无关但独立有价值。

### 判断：这条路该放弃了

四次尝试全失败（递归深放 / 迭代 / 流式 / Pack 深拷贝，含一次"同时改"）。
共同点是都在**释放侧**或**拷贝侧**做局部修补，而真正的病根是：

> `Element` 只有 `Size` + `KeySpace` 两个字段，**没有所有权语义**。
> 同一个指针可能是自建、可能是视图、可能是浅拷贝别名，三者无法区分。

只要这个模型不变，任何基于"猜所有权"的释放策略都是不可靠的。
要真正解决，只能从数据模型层入手（例如给 Element 加所有者标记/引用计数），
那是跨模块的大改，不该在"修一个 op 的泄漏"名义下动。

### 建议的替代方向（风险可控）

1. **接受现状**：4535/轮是线性、可预测的，daemon 长时间运行才显著。
   若前端有重启机制，影响可控。
2. **降调用频率**：前端对 `kbase.list` 加缓存 + 知识库变更时失效。
   这不动引擎，只改调用方；代价是要设计失效信号（我此前因"过期数据是静默错误"
   而否决过纯缓存，但**带失效的缓存**是可行的）。
3. 真要动引擎，先补 `Element` 的所有权标记，再谈释放策略。

### 残留（如实）

- `kbase.list` +4535/轮、`service.ping` +36/轮，**未修**。
- 基线全绿：八脚本 / 交互三项 / 三库 103 断言 / 快照 13 项 / bad-free 0。

---

## 期九·收尾（2026-11-17）：放弃引擎侧修复，改用「降频 + 带失效的缓存」

四条引擎侧修复路径实测全失败后，改从**调用方**解决。这不是妥协的托词 ——
前提是先算清代价：4535 对象/轮 × 单对象几十字节 ≈ 每次调用几百 KB，
而 `kbase.list` 在前端每次打开知识库面板/依赖图都会打一次。降频即线性见效。

### 落地位置

`前端网页/app/server/kernel-adapter.js` 的 `serviceCall()` —— 这是前端到内核的
**唯一入口**，所有 `kbase.list` 调用都汇到这里（前端 5 处调用点分散在
app.js / workspace-browse.js / doc-manager / sandbox 插件 / kernel-adapter 自身）。

```js
if (op === 'kbase.list' && !KBASE_LIST_OFF) {
  if (hit && now - at < TTL) return hit;        // 15s 内复用
  if (inflight) return inflight;                 // 并发复用同一次请求
  inflight = (async () => { ... })();
}
```

三个要点：
1. **TTL 复用**（默认 15s，`QA_KBASE_LIST_TTL_MS` 可调，`QA_NO_KBASE_LIST_CACHE=1` 关闭）
2. **in-flight 复用**：并发调用共用一次内核请求，避免抖动期重复打
3. **写操作主动失效**：这是与「纯缓存」的关键区别，没有它就会显示过期知识库列表

### 失效判定必须用显式清单，不能用前缀正则

我第一版写成 `/^(kb\.obj\.|assist\.kb\.|kbase\.merge|kbase\.unreg|...)/`，
其中两处会误伤只读 op：

| op | 性质 | 误伤原因 |
| --- | --- | --- |
| `kb.type.info` / `kb.obj.materialtype` | 只读查询 | 被 `kb.type.` / `kb.obj.` 前缀命中 |
| `kbase.merged` | 只读查询 | 被 `kbase.merge` 前缀命中 |

**误伤的后果不是报错，而是让降频形同虚设** —— 查一次类型信息就把缓存冲掉，
`kbase.list` 又打一次内核。这类问题不会出现在任何报错里，只能靠逐个核对 op 语义发现。

改用 `KBASE_MUTATING_OPS` 显式 Set + `assist.kb.*` 前缀（其子类还会增长）。

### 一个容易踩的验证陷阱

前端 `tools/check-all.js` 报 **7 PASS / 3 FAIL**，看着像被我改坏了。用
`git stash` 回退后再跑，**同样是 7 PASS / 3 FAIL** —— 三项都是既有环境缺失
（参考资料文档、`Q_A_Test-master` 目录、live/offline 超索引数不一致）。

**做法**：看到 FAIL 先回退再跑一次，确认基线是否本来就红。
否则会花时间去修一个跟自己无关的问题。

### 验证配方

```bash
node --check 前端网页/app/server/kernel-adapter.js     # 语法
node -e "...a.serviceCall('kbase.list') × 3..."        # 三次返回同一对象
#   只读 op 后仍命中；invalidate() 后重新取数（三项都要测）
```

打包后必须**直接读 zip 里的文件**确认含降频代码，不能只看解压目录：
```python
z = zipfile.ZipFile('dist/Q_A_Service_W4.90-*.zip')
d = z.read('.../webapp/app/server/kernel-adapter.js')
assert 'KBASE_LIST_CACHE' in d and 'kbaseMutating' in d
```

### 残留

- 内核侧 `kbase.list` +4535/轮**未修**，只是被降频掩盖。若前端有高频轮询或
  多用户并发，仍会累积。彻底解决需给 `Element` 补所有权语义（见上一条记录）。
- 完整问题记录在 `Doc/项目资料/kbase.list内存净增问题记录.md`。

## 收尾轮检查清单（交付前逐条走，防「报告与事实不符」）

任何功能模块宣告完成前，按下表过一遍。每一条都对应过一次真实翻车。

| # | 检查项 | 查法 | 踩过的坑 |
| --- | --- | --- | --- |
| 1 | **导出 / 符号表 / probe 名单 / 断言四处对齐** | `dumpbin -exports` + grep `merged.txt` + grep probe 名单 + grep `Check\(` | 原语打通了但 daemon 报失败，`lasterror=0` 说明没进函数体 → 符号表缺项 |
| 2 | **生成物是否存在**（手册/merged/版本文件） | `for d in KRS/*_KRS; do [ -f "$d/意向性对象手册.md" ] || echo MISS $d; done` | 一个「新增原语」的提交顺手把整篇手册删了，无人察觉 |
| 3 | **文档状态表与代码实况是否一致** | 文档写「未实现」→ 去代码里找函数体/导出/断言三件套 | 增补案写「独立 EES 未启用」，实际早已实现并通过断言 |
| 4 | **自检标签文案是否随槽数变化** | grep `Check("` 里的数字与常量定义比对 | `Check("Status returns 8 slots")` 而实际比较 `SZSO_OrderNumber`（=11） |
| 5 | **新增测试是否真的进过执行路径** | 看自检输出条数与 `Check(` 数量是否一致 | 断言写了但被 `if` 挡住，实际从未跑 |
| 6 | **指标数字是否与实际跑出来的一致** | 手工数 `Check\(` 条数，与自检输出的 PASS+FAIL 数比 | 报告写 26 条，实际应为 24 条（早期阶段） |
| 7 | **告警是否本轮引入** | `git show HEAD~N:<path> > <path>` 编对照版跑同一测试 | 21 条 bad-free 里只有 2 条是本轮新增，其余 19 条是既有 |
| 8 | **双环境都跑过** | 打包后用 `SVC_EXCHANGE_DIR` 指向包内交换目录再跑全套；**并用「只属于该环境的状态」证明**：包内库 maxSI / archiveSI 落点 / 包内 exe md5 | 只换 `D.SRC` 和交换目录，daemon 仍启动开发版、归档仍写开发库 → `--dist` 报 PASS 却全在测开发端（期五十六·补二） |
| 9 | **打包内容与源码一致** | `cmp` 逐个比对 DLL / exe / merged.txt | 打包脚本复制的是 `x64/Debug` 的 DLL，改了源码忘重编就打包 |
| 10 | **工作区干净 / 残留已说明** | `git status --short`；`git stash list` 逐条说明 | stash 里躺着已作废的 WIP，没人知道能不能删 |
| 11 | **验证脚本本身是绿的** | 故意让它失败一次（改断言/改阈值），确认它真会报 FAIL | 断言写成永真（`v[0]==1 and v[1]==1` 里 `v[1]` 不存在却因短路没炸），功能全对却一直打 FAIL |

### 报告写作的三条底线

1. **「已实现」必须附判据或证据**，不能只写状态词。写「已实现 + 断言名 + 实测输出」，
   读者才能自己复核。
2. **语义边界要写在最显眼处**。例：「`MountKRS` 只建空语境，不搬库内对象」——
   不写这句，下一个人会以为「挂上了就有对象」，然后在别处排查半天。
3. **残留要写明「为什么不能这样修」**，不只是「还没修」。前者能让下一个人少走一轮
   （如「深释放会破坏共享视图，实测 daemon 卡死 / 响应变空」），后者等于没信息。

## 案例（期五十六·补 / 2026-11-20）：数据全对、断言全错——「验证脚本撒谎」的两种形态

### 症状

```
[verify] 全部完成于第 155 步
[verify] FINAL {'UiAppRun': (1,1), 'UiPageDash': (1,1), 'UiPageKbase': (1,1), ...}
[verify] 各页数据字节数 {'DashStatText':229, 'KbDataText':366, 'SolsDataText':369, 'WorkDataText':369}
[verify] FAIL
```

功能侧一切正常（6 条链全 done、四个页面数据字节完全符合设计），但脚本判 FAIL。
上一轮就是卡在这一步，一度怀疑是并发/共享槽污染。

### 定位手法

**把复合断言拆成分量分别打印**，再看是哪一项不满足：

```python
print('[verify] all_done=%s 4pages=%s(=%d) diff=%s' % (ok_all, ok_pages, len(sizes), ok_diff))
```

拆开立刻看到 `all_done=False`，而 FINAL 打印的 `(1,1)` 全部「看起来对」——
矛盾点就锁在这一行。

### 根因

`D.chains(pay)` 返回 **`{链键: [链状态字符串]}`**（每个键通常一条链），
判据却写成：

```python
ok_all = all(v[0] == 1 and v[1] == 1 for v in (last or {}).values())
```

`v` 是 `['done']` —— `v[0]` 是字符串 `'done'`（`!= 1`），`v[1]` 根本不存在。
`and` 短路让第二项从未被求值，所以**不报 IndexError、只是恒为 False**。
于是「永远 FAIL」。

同一个函数里还有第二处更隐蔽的：先写成

```python
ok_all = all(n_ > 0 and cnt == n_ for cnt, n_ in (last or {}).values())
```

把 `sig`（二元组）的解包套用到了 `last`（一元列表）上 → `ValueError`。
**两处错误的共同点是「把打印用的派生值 sig 和原始值 last 混用了」。**

### 修复

只保留一个谓词，停止条件和 PASS 判定共用它，避免两份逻辑漂移：

```python
all_done = lambda ch: (bool(ch) and len(ch) == len(PAGES)
                       and all(v and v.count('done') == len(v) for v in ch.values()))
...
if all_done(last): break          # 停止条件
...
ok_all = all_done(last)           # 判定
```

### 验证

```
[verify] 全部完成于第 154 步
[verify] all_done=True 4pages=True(=4) diff=True
[verify] PASS
```

dist/W5.40 侧第 153 步 PASS，四页字节数与开发侧逐项相同。

### 教训（可复用）

1. **「数据对但判定错」= 先怀疑断言**。功能侧的证据（链状态、输出字节、日志指纹）
   与断言不一致时，先花五分钟读断言，别去查并发。
2. **`and` 短路会让越界错误静默**。`a[k] and a[k+1]` 形式的断言，前项为假时
   后项永不执行——写成 `len(a) > k+1 and ...` 才安全。
3. **停止条件和 PASS 判定必须同源**。两份独立写的「完成」逻辑，改一处忘另一处
   就会出现「明明全做完了却 FAIL」或反之（本轮之前还发生过「25 步无变化就停，
   还剩两条链没跑完」，也是同一类）。
4. **给验证脚本做反向测试**：故意传一个错值，确认它真会 FAIL。永真的断言比没有
   断言更危险——它给人「已验证」的错觉。

### 同轮附带的第二个坑：库满的判据不是「槽数」

现象：段内占用只有 895/984（还有 89 空槽），归档却一律报
`archive_si_unavailable`。

根因：`ws.sol.archive` 里「自动选槽」扫 `offset+40..+1023`，
但「数据对象游标」取全库 `SvcWsMaxSI+1` —— 反复归档把游标推过段末之后，
数据对象落到段外，整次归档按 `BadSI` 失败。**判「库满」要看游标是否越过段末，
不是看段内计数。**

修法：显式传 `archiveSI` 落到段内空槽（`tools/ui_sandbox_drive.py: lib_free_slots`），
`archive_retry` 失败优先改投空槽，只有段内真空了才重启 daemon。
细节见 `solution-script-writing` 期五十四·补。

## 案例（期五十六·补二 / 2026-11-20）：「双端验证通过」其实只测了开发端

### 症状

`python tools/verify_ui_pages.py --dist W5.40` 输出 PASS，四页字节与开发端
逐项相同，看起来双端一致。**但它根本没有启动包内 daemon**，
包内 exe / DLL / KRS 库一次都没被执行过。

### 定位手法

看归档返回的 `archiveSI` 是否**接着上一次在同一棵树里的值递增**：

```
[开发轮] UiPageDashOne si=3932286  cursorSI=3934518
[dist轮] UiAppRun      si=3932302  cursorSI=3934533   ← 紧接着开发轮 +16/+15
```

若 dist 轮的 SI 紧接开发轮，说明写的是同一个库。正确形态是 dist 轮从**包内
库自己的** `maxSI` 起：

```
[dist轮] UiAppRun si=3932302 cursorSI=3934533   # 包内库 maxSI 是 3934532
```

再用两侧 `maxSI` 变化做闭环核对（这一条最有说服力）：

|  | 验证前 maxSI | 验证后 maxSI | 差 |
| --- | --- | --- | --- |
| 包内库 | 3934532 | 3934622 | **+90**（6 项 × 15 槽） |
| 开发库 | 3934712 | 3934712 | 0 |

### 根因（三处叠加，每一处单独都能让验证假通过）

```python
# 原实现
if '--dist' in sys.argv:
    base = os.path.join(D.ROOT, 'dist', 'Q_A_Service_' + ver)
    os.environ['SVC_EXCHANGE_DIR'] = os.path.join(base, 'KRS', 'Service_Exchange')
    D.SRC = os.path.join(base, 'KRS', 'Data', 'KRS_Solution')

cold_start()      # ← 启动的仍是 D.ROOT/x64/Release/Service_Base.exe
```

1. **`svc.EX` 是模块级常量**（`svc.py` 第 9 行 `EX = os.environ.get(...) or ...`），
   在 import 期就定值。脚本在 `import ui_sandbox_drive` 之后才设环境变量，
   `svc.EX` 永远指向开发交换目录 → 请求发给了开发 daemon。
2. **`D.SRC` 换了，`D.ROOT` 没换**。`archive()` 传的是绝对路径，daemon 读得到
   包内脚本，但归档目标库由 daemon 的 cwd 决定 → 写进开发库。
3. **`cold_start()` 硬编码 `D.ROOT`** → 启动开发版二进制，包内 exe/DLL 未参与。

三者合起来的表象是「脚本源用了包里的、其余全用开发树的」，
而**所有可见输出（链状态、数据字节）都来自开发 daemon**，所以完全看不出破绽。

### 修复

```python
# 1. 环境变量必须在 import 之前设
DIST = sys.argv[sys.argv.index('--dist') + 1] if '--dist' in sys.argv else None
BASE = os.path.join(REPO, 'dist', 'Q_A_Service_' + DIST) if DIST else REPO
os.environ['SVC_EXCHANGE_DIR'] = os.path.join(BASE, 'KRS', 'Service_Exchange')
import ui_sandbox_drive as D          # 之后才 import

# 2. 二进制、cwd、源目录三件一起换
D.ROOT = BASE
D.SRC  = os.path.join(BASE, 'KRS', 'Data', 'KRS_Solution')
# cold_start() 用 BASE/x64/Release/Service_Base.exe，-WorkingDirectory 取 BASE/x64/Release

# 3. 打印实际验的是哪一份
print('[cold] base=%s ping ok=%s' % (BASE, ok))
```

### 验证

修正后 dist 轮 PASS，且包内库 maxSI +90、开发库 +0。

### 教训（可复用）

1. **「双环境验证」要能证明验的是哪一份**。只看 PASS 不够——必须有一个
   **只属于该环境的状态**作为判据（这里用库内 maxSI / archiveSI 落点）。
   文档里那句「确保测的是新代码而非旧副本」，落地形式就是这个。
2. **凡是靠环境变量切换环境，先确认目标模块是 import 期定值还是调用期读取**。
   `X = os.environ.get(...)` 写在模块顶层 = import 期定值，之后再设无效。
3. **换环境要换「一棵树的全部」**：二进制、cwd、数据目录、交换目录。
   只换其中几件，会得到一个「半开发半打包」的混合体，比完全不换更难发现。
4. 这属于收尾清单第 8 条的失效场景，已同步补充该条判据。

---

## 案例（期七十 / 2026-11-20）：页面显示 OFFLINE，可后端明明活着

### 症状

`start-all.cmd` 起完，前端显示 `MODE: OFFLINE`（离线快照）。但
`curl /api/v1/status` 返回 `kernelAlive: true, kernelReply: pong`。
「后端是好的」这句话把人带偏——它活着，但**答不出话**。

### 定位手法

1. 先分清「没在跑」与「答不出」：`netstat` 看监听 + `curl /api/v1/health`。
   ⚠️ 本机有 `HTTP_PROXY=http://localhost:7450`（AnyBridge）时，`curl localhost`
   会被代理截走并返回 `response 404 (backend NotFound)` —— **必须 `--noproxy '*'`**，
   否则把代理的 404 当成后端故障。
2. **量探活的耗时分布**，不看单次成败：`tools/probe_eventloop_lag.js <port> 45`。
   前端探活超时即判离线，所以「health 是否超过探活阈值」是唯一有意义的判据。
3. **对重接口单独计时**：`curl -m 180 -w '%{time_total}'` →
   `/api/v1/solutions` 实测 **149s**，期间 health 10s 无响应。
4. **CPU profile 指认函数**：`node --cpu-prof -e "require(...).listSolutions()"` +
   `tools/cpuprofile_top.js` / `cpuprofile_tree.js` → `stat` 70s、`open` 12s，
   全在 `scanKrs` 的 `walk` 里。
5. **区分「主线程被堵」与「IO 饱和」**：`tools/diag_scan_block.js` 同进程测
   事件循环延迟，个位数 ms → 不是同步阻塞，是**完成回调洪水把 timer/IO 饿死**
   （8s 的等待上限被拖到 60s，6s 的探活同样被拖掉）。

### 根因（四条叠加）

1. `listDaemons()` 用 `execFileSync('powershell', Get-Process)` **同步**枚举进程，
   空闲 1.4-1.7s，`stop-all` 刚杀完进程时 **20s**。
2. `kbaseFiles()` 每次 `scanKrs(KRS_DIR)` 全树扫，`unitObjects` 每库一次、
   两个归属图各遍历全部库 → O(库数×文件数) 次全量 stat。
3. 逐个 `readFileSync` `.txt`（`UiFrame_KRS` 一个库 2363 个对象文件），冷启动 46s。
4. 前端 offline 后的重探挂在 `get()` 里，用户不操作就**永不重探** → 永久离线。

### 修复（可复用规则）

- **同步路径绝不重扫/重新枚举**，只读缓存 + 踢异步预热。
- **TTL 必须远大于单次构建耗时**：第一版 TTL 30s 而单次扫描 80s，缓存
  「刚填好就过期」，每个调用方各重扫一次，反而更糟（60s 内 11 次尖峰）。
  变化靠显式 `invalidate()` 收敛，不靠 TTL。
- **扫描不做 stat**：`readdir(withFileTypes)` 已给名字，size/mtime 按需补。
- **首屏等待必须有上限**（`Promise.race`），超时走**零新增 IO** 的降级路径
  （第一版在降级里又扫了一遍，等于没降级）；降级结果不进长 TTL 缓存，
  且删除要在 `asyncTtlCache` 返回之后（它在 producer 返回后才写缓存）。
- **「看不见」≠「不存在」**：枚举降级时存活判定取保守侧（宁可漏判也不重复
  拉起 daemon 抢同一交换目录）；别给 pid 列表造哨兵（会被 `stopDaemon` 杀掉）。
- **前端必须有独立重探器**（不依赖 `get()` 被调用），探活超时放宽到 6s 并带
  退避重试——1-2s 会把「后端在忙」误判成「后端没了」。

### 验证

`tools/verify_frontend_backend.js <port>`，判据分两类：**硬失败**（连不上/
非 200/载荷 `ok!==true`）与**慢**（只 WARN——数据接口前端没有超时，只有探活有）。
核心段是「重活期间按前端真实逻辑探活」。

W5.45 全新解压冷启动结果：

```
重活耗时 427ms；前端式探活 5 轮，最差单次 12ms，OFFLINE 轮次 0/5
11 项首屏接口全 PASS（health 1ms / kbases 138ms / solutions 1ms / names 1ms）
```

修复前同一场景：`/solutions` 149s、health 20s 无响应、冷启动首开必 OFFLINE。

### 教训

1. **「服务活着」不等于「服务能答」**。判定要用**用户实际走的那条路径**
   （探活的超时阈值），不是 `curl -v` 看到 200 就完事。
2. **性能退化的方向会被缓存掩盖**，也会被「加缓存」放大。先量分布，再改。
3. **降级路径本身不能是重活**，否则等于没降级——这条在两次尝试里都踩到。
4. 详细版（含代码模板）见 `plugin-development` 的「期七十」。

## 案例（期七十二 / 2026-11-20）：调试图上「有个挂起的父任务，却没有任何任务指向他」

### 症状

前端「系统调试」流图里，一个**挂起（pending）的父任务节点**孤零零悬着，图上没有任何
节点/边指向它；子任务（`CalcIntInit` / `CalcIntInitB` / `CalcCompute`）全部停在
`untractable`，链永远不推进。

### 定位手法（按顺序，每步都能否掉一半假设）

1. **先看 qflow 的原始 JSON，不要先读渲染代码**。`sandbox.step` 返回
   `{step, finished, solution, flow, qflow}`；`qflow` 才是流图数据源，形如
   `{source, chains:[{key,state,nodes:[{id,label,state,addr,ante,inspire}],edges}],
   nodes, edges, links, counts, catalog:[{key,state,parent}]}`。
   **`chains` 是每条任务链单独成图**，跨链关系在 `links[]`（`{from,to,kind}`），
   不是 `edges[]`。只数顶层 `nodes/edges` 会误判成「空图」。
2. **判「没数据」还是「算错」**：`chains[].nodes` 有内容但 `edges=0` → 是关系没算/没记；
   连 `nodes` 都空 → 是没构建。本例是后者：整条链只有 1 个 pending 节点。
3. **量「pending 窗口」有多长**：连泵 N 步打印 `nodes/edges` 曲线。若 `n=1 e=0`
   一直不变 → 占位从未被捕获；若几拍就长到 30+ 节点 → 只是正常等待窗口。
4. **抓捕获链指纹**：`[SCN] routes n=…`、`[BCR] push a=N ordks=…`、
   `[BK] it=i null-item`。`ordks=0` 或连续 null-item 就是「捕获到了但没交付给 BK」。
5. **区分「捕获不到」与「构建不出」**：前者 `routes` 里没有匹配键；后者 `[BCR]`
   有项但 `[BK]` 全是 null 项。

### 根因（两条独立缺陷叠加）

1. **空序 ≠ 空容器**。本框架里 0 长度 `Element` 物理上就是 null 元素
   （`KeySpace == nullptr`），对 null 序 `PushElementOrderFunction` **静默无效**。
   `DbgCatchScanCore` 的 `CatchOrder` 起始为空序 → 首次扫描捕获到的占位项全部丢失
   → 下游 `BootstrapBuildKeyedSolution` 只看得到兜底的两个 null 项 → 一个子任务也不建
   → 挂起父任务永远没人指向。
   修法：扫描开始前先 `NewOrderedPairFunction(EmptyElement, CatchOrder)` 垫一对 null
   子元素（BK/SRD 的项测试会跳过它们）。
2. **`catalog[].parent` 写死成 `""`**。链与链之间的「谁投递了谁」只存在于 `links[]`，
   一旦候选还没被构建（`idle`）或只存在 catalog 内，它就是**一个没有任何东西指向的
   节点**——视觉上正是「有个挂起的父任务却没人指向他」。
   修法：`ChainBuild` 增加 `ParentKey`，在既有的 Poster 归属（`Posts[].Poster` →
   `OwnerOf` → 同键启发节点兜底）两条路径上回填，`catalog` 输出真实 parent；
   前端把 catalog 候选按 parent 并回父任务带，从分支锚点（投递器节点，缺失时取带
   末层末节点）引一条 `replace` 边。

### 「分支控制」的正确判据（用户语义）

- 分支控制针对**一个节点或一组固定节点**，有**多个匹配任务**；
- 这些匹配方案的**父任务必须与抛出的父问题同构**。
- 因此「候选父任务与抛出父问题同构」不是可选项，而是**分支成立的前提**：
  只要同构成立，被抛出的父问题身上就必然存在一个能匹配的候选，
  「挂起父任务无人指向」在语义上就是不可能的——出现即说明匹配/构建链坏了，
  要往捕获扫描与构建交付上看，而不是去怀疑候选集合写错。

### 验证配方

```python
# 投递 → 泵步 → 自动答表单 → 断链图
python %TEMP%/qa_branch_e2e.py "3+4"        # 打印 catalog[].parent / links / chains
python %TEMP%/qa_chain_pump.py 30           # 逐步打印节点状态，找停滞点
python %TEMP%/qa_sbx_up.py                  # 启动期 AV 是既有偶发：反复拉起直到 ping 通
```

离线验前端布局（不依赖浏览器）：

```bash
node qa_sysdebug_check.js <qflow.json>      # 抽出 flowGraph 在 Node 里算，断言候选都有父可指
```

`qa_sysdebug_check.js` 的关键手法：把 `sys-debug.js` 里
`function layersOf(` … `/* 节点/边总量` 这段源码切出来 `new Function` 求值，
拿到纯函数 `flowGraph`；再把交换载荷里的 `[[键,值],…]` 递归还原成对象。

实测（W5.54 包内，投 `CalculatorStart`，3+4=7）：

```
CalculatorStart posted parent=""
CalcCompute     built  parent=CalculatorStart
CalcIntInit/B   built  parent=CalculatorStart
CalcIntAdd      posted parent=CalcCompute
CalcResultForm  built  parent=CalcIntAdd
chains 6 条 · nodes 107 · edges 85 · 候选无父可指 0
```

### 教训

1. **「图上没人指向他」先怀疑数据里根本没这条关系**，再怀疑绘制。
   `parent` 这种字段写死成 `""` 时，前端永远画不出父子边，而代码看着「完全正常」。
2. **空容器在这个框架里可能退化成 null 元素**：`Push` 静默丢、`Get` 抛异常。
   凡是要 `Push` 的序，先确认它有有效键空间。
3. **`chains` 与 `links` 是两个口径**（链内边 vs 跨链派生边），统计/断言必须分开；
   只对 `edges` 做断言会漏掉全部父子关系。
4. **沙盒 `.lan/.pi` 与仓库会漂移**：调试图一片空时，先比文件大小/时间戳，
   把仓库方案同步进 `前端网页/app/data/sandbox/dbg/KRS/Data/KRS_Solution/` 再断言。

## 案例 019（期七十七 / 2026-11-22）：视图里的「双线 / 绿环 / 断口」——三种假故障，根因都在关系建模

### 症状（用户三次报障，形状不同、根因同源）

1. `UiLoopSelf → UiLoopSelf2` 同时有**蓝色占位线**和**绿色「⇢ 启发」线**；
2. `UiFramePage` 等 9 个自指方案，环是**青绿色**（应为占位蓝）；
3. 所有 `*Post` 海报方案抛出的 `BootstrapInspireTask` **没有任何方案接住**，
   图上是"抛出却无人消费"的断口。

### 定位手法（先分层，再二分）

1. **先证伪"渲染问题"**：拉 `/api/v1/solutions/graphs`，按 `from` 过滤该方案
   打印全部出边（`rel` / `key` / `cond` / `via`）。
   - 若数据里只有一条 `placeholder` → 渲染层或旧包；
   - 若数据里有 `placeholder` **和** `inspire` 两条同向边 → 数据层重复。
2. **查旧包**：`md5sum` 比对源码与 `dist/Q_A_Service_*/web/js/*.js`，
   并核对 `KRS/Data/KRS_Solution/<Stem>.pi` 是否残留 `InspireNext*KeyS`。
   本轮实锤：源码与 W5.68 的 `.pi` 都是 0 条，**报障者打开的是 W5.67**。
3. **断口反过来查"谁该消费"**：把所有方案图2 的 label 收成集合，再筛
   「不是方案名」的那些 —— 它们天然不会出现在任何方案的图1 匹配里。

### 根因（三条，都是"同一关系被表达了两次/一次都没表达"）

| 现象 | 根因 |
|---|---|
| 蓝+绿双线 | 投递改占位时补过 `InspireNext*KeyS`，改完占位后声明成了重复关系 |
| 绿环 | 自指环按 `rel` 取色；只要残留一条 `inspire` 自指就变绿；`via` 字段也在误导 |
| 断口 | `BootstrapInspireTask` 是**语义签名**不是方案名，普通占位匹配接不住 |

### 修复

- adapter：按 `(from,to)` 丢弃与占位同向的 `inspire`；
- 前端：`kind==='self'` **恒占位蓝**，不跟随 `rel`/`via`；
- 补消费者方案 `InspireTaskConsumer`（图1 = `BootstrapInspireTask` 单节点），
  adapter 按签名两段扫描连边（生产者：图2 含该签名；消费者：图1 以它为入口）。

### 验证

```
graphs.json → {placeholder 76, self 9, inspire 16, branch 5, task 4}，post 0
UiLoopSelf 出边：仅 placeholder → UiLoopSelf2
9 条自指：全部 rel='self'，无 inspire/post 型
断口：InspireTaskConsumer 入边 15 条（AssistTaskPost…SvcLoopPost）
双环境（W5.70/W5.72）逐项一致，包内 JS md5 与源码相同
```

### 教训

1. **"我修好了"和"用户看到了"之间还隔着旧包与缓存**——汇报时必须给包号，
   并主动提供 `md5` 对照；三次报障里有两次是旧包。
2. **凡"某形状只有一种合法来源"，颜色/样式就写死**，别让它随 `rel` 漂——
   数据一迁移，配色就成了第二个 bug 源（`via` 字段最终只留作诊断）。
3. **关系重复是脚本迁移的高频副作用**：迁移一个投递节点时，"节点改占位"
   与"删声明的 `InspireNext`"必须成对做，否则视图永远多一根线。
4. **语义签名 ≠ 方案名**：这类节点不会出现在方案名匹配里，必须在适配层显式
   建边，否则图上表现为"抛出无人接"，而运行期其实工作正常。

## 案例 020（期七十八 / 2026-11-22）：报「没看到双色线」——渲染是对的，数据里一条都没有

**症状**：用户两次反馈"两种依赖都满足的部分看不到连线的双色替换"。而渲染代码里
确实有 `kinds.length >= 2` 分支（同一 `d` 画两遍 + dash 相位错开）。

**定位（三步，十分钟内可复现）**：

1. 拉接口按 kinds 数直方图：`edges` 98 条 = intent 94 + script 4，
   **kinds 长度 ≥2 的是 0 条**；
2. 再看库级：`hasIntent && hasScript` 的库 2 个（认识论来源知识库、认识论概念知识库）；
3. 打印这两个库的明细：意向性 → 认识论模式知识库、脚本 → `MathInit_KRS` / `Calc_KRS`
   —— **两类恰好指向不同库**，边级兼有在这个数据上不可能出现。

**根因**：用户说的"满足两种依赖的部分"是那两个**库**，而它们各自的两条出边各只有一类。
把"库级兼有"误当成"边级兼有"，就会去找一个根本不存在的渲染 bug。

**交付（不是造数据，而是让事实可读）**：

- 渲染侧只做加固：`stroke-dasharray="9 9"` + 第 i 条 `dashoffset=i*9`（整周期错开）、
  每条 path 各带 `data-c`、新增 `data-both="1"`；正确性交给合成用例断言；
- **把事实显式化**：`stats.bothEdges` 进图例「两类兼有 → 间隔双色（边 0 / 库 2）」；
- 用户决策：保持严格边判定，不把库级兼有投射到出边，也不放宽脚本判定。

**教训**：

- **"没看到"先分三类**：没数据 / 没渲染 / 没生效（旧包或缓存）。最快分辨法是
  **数直方图**，不是盯着渲染代码读——本轮两次都是数据侧为 0。
- 把"数据里没有"变成界面上的一个数字，比在汇报里解释一百句有用。
- 同一类信息别用两种媒介表达：库节点原本用蓝/琥珀描边表示依赖类型，连线也表达依赖，
  看图的人会以为框色=依赖类型。节点回归统一绿色，信息只留一个出口。

## 案例 021（期七十八 / 2026-11-22）：移除一类关系，要在“建边”处删，不要在渲染处藏

**症状**：要求把「登记依赖（`DependOrder` 声明、两类判定都没命中）」这类线从依赖图移除。

**肤浅做法（错）**：前端 `if (kind === 'registered') continue;` 或 `display:none`。
为什么错：接口仍下发 126 条边（含 28 条仅登记）、`stats.registeredEdges` 仍在、图例仍在，
第二个消费方（审阅脚本 / 另一套前端）拿到的还是"116 条登记依赖"。

**正确做法**：把白名单下沉到 adapter 的建边函数——`KB_DEP_KINDS = ['intent','script']`，
`bump()` 遇到其他 kind 直接 `return`；`kinds` 元数据与 `stats` 同步删掉相关键，
空出来的统计位改成 `bothEdges`（边级兼有）。`items[].depends` 保留（登记信息有用），
只是不再驱动画线。

**验证清单**：`edges` 126 → 98；`Object.keys(stats)` 无 `/registered/i`；
`edges.every(e => e.kinds.length > 0)`；SVG 里 `stroke-dasharray="3 4"` 计数为 0；
开发树与包内两侧数字一致。


## 案例 022（期七十九 / 2026-11-22）：沙盒"跑通"不等于"数值对"——三条不同结论要分清

**背景**：新建三库（范式本体/登记/调度）+ 8 个脚本解法，需要证明"能被执行"。

**第一步（有效）：把库同步进沙盒**
`POST /api/v1/plugins/sandbox/command {command:"reset", args:{id:"dbg"}}`
＝停 → 整份重拷仓库 KRS → 起。实测沙盒 `kbase.list` 51 → **64 库**，
三库 entry/偏移/depends/归档 SI 与开发树逐项一致。**这一步是可验证的真结论。**

**第二步（部分有效）：投递确实产生了挂起链**
`sandbox.task.post` 后 `qflow.chains` 出现 `key=ParadigmArithStep`、`state=pending`、
节点 `inspire=1` —— 说明 `.lan` 被解析、poster 语义生效。

**第三步（失败，且不能算通过）：三种"看起来成功"要分开**
1. `sandbox.task.register {name, stem}` 对新 stem 返回 `code=1`，
   但 `task.list` 里 `si=0/dict=0`（对照 `MathUIntAdd` 的 `si=2752552`）；
   于是节点**永远 pending**，`step` 多次 `vars` 为空。→ 注册"返回成功"≠"拿到 SLM"。
2. `sandbox.run {name, archive}` 能跑（ticks=4/5、`timeout=False`），
   但**这些 op 不支持参数绑定**：`OperandA/B` 是未绑定的 `SuperIndex` 参数，
   转储读到的其实是参数名字符串（`0x7265704F` = "Oper"）。
   连已存在的 `MathUIntAdd` 也一样 —— 所以"跑起来了"≠"数值对"。
3. 按 archive 注册后再 `inspire.start` 会 **HTTP 504**（重臂 + attach 长操作），
   此后 `inspect` 也拿不到 status。→ 长操作要用插件 `loadTask`（它内部串好顺序），
   不要手工拼 inspire.start/register/post。

**教训**

- **验收要写死"哪一层"**：数据层（可枚举/依赖/归档 SI）、执行层（能注册/能投递/引擎
  能泵）、语义层（数值正确）是三个不同结论，前两层通过**不能推出**第三层。
- 判定"注册成功"要看 `task.list` 的 `si/dict`，不要看 `code`。
- 想验数值，必须有一条**能带参投递**的通道（`imgui.runscript` 或给宿主加
  `sandbox.task.post {params}`）；否则只能验结构。


## 案例 023（期八十 / 2026-11-23）：`kbase.list` 一直超时——交换队列里的残留请求把 daemon 卡住

**症状**：连续归档/写入若干次后，`kbase.list`、`assist.kb.create` 全部 timeout，
`verify-conn` 报 `service.ping` 超时（但端口在听、进程活着）。

**定位**：`KRS/Service_Exchange/requests` 里躺着**上一轮超时没被取走**的请求文件。
daemon 按文件顺序处理，一个长请求卡住，后面全排队；客户端早已超时退出，请求还留着。
清空 requests/responses 后重启，立刻恢复（`ping pong`、`kbase.list` 65 库 0.2s）。

**处置**：
```
stop-all
mv KRS/Service_Exchange/requests/*  /tmp/qstale/
mv KRS/Service_Exchange/responses/* /tmp/qstale/
start-all
```
**预防**：批量写（几百次 `kb.obj.put`）之后先 `service.ping` 探一下；确认 daemon 有余量
再继续下一批；归档/建库这类长操作不要和 `kbase.list` 抢同一个队列。

**顺带记一个稳定坑**：知识库的 `context` **每次重启会变**（本轮 63/64/65/66/67 都挪过）。
工具、脚本、验证命令一律按 `kbase.list` 的 `id → context` 现查，硬编码 ctx 必然错位。


## 案例 024（期八十一 / 2026-11-23）：沙盒 daemon 起不来 / 反复 respawn——先查布局里的 exe 版本

**症状**：`sandbox start` 返回 500「沙盒 daemon 启动超时」；`daemon.log` 每 10 秒一条
`[warm] respawn dbg daemon pid=...`（崩溃-重启循环）；`inspect` 报 `sandbox.status` 超时。
早前还有一个更迷惑的表象：`sandbox.task.register {stem}` 返回 `code=1`，
但 `task.list` 里 `si=0/dict=0`、投递出的链永远 pending。

**定位**：插件 `spawnDaemon()` 固定 spawn `dir/x64/Release/Service_Base.exe`。
查看该文件时间戳 —— **11-13 的旧 exe**，而仓库 `x64/Release` 已是新构建。
旧 daemon 读不了含新库（68 条登记项）的 KRS → 初始化失败退出 → warm 定时器再拉起。

**修复**：
```
stop-all                                   # 先释放占用（否则 copy 报 Device busy）
cp x64/Release/Service_Base.exe <sandbox>/x64/Release/
cp x64/Debug/*.dll              <sandbox>/x64/Debug/
start-all；sandbox start；inspect → running=true
```
**注意**：复制到沙盒**根目录无效**——必须进 `x64/Release/`，那是插件的 spawn 路径。

**教训**：
- 沙盒是"KRS 副本 + exe 副本"两层版本，两者会各自过期；排查先比 exe 时间戳，
  再看 KRS。
- `code=1` 只代表 op 被接受，不代表物化成功；判据是 `task.list` 的 `si/dict`。
- 物化成功 ≠ 捕获/构建成功：这两个要分开验（本轮把前者修好，后者仍待收口）。


## 案例 025（期八十二 / 2026-11-23）：`task.register` 返回 0——先看返回码定义，别猜"物化失败"

**症状**：沙盒里 `sandbox.inspire.start` 返回 `code=1`，紧接着
`sandbox.task.register {stem}` 返回 `{"code":0,"value":0}`，`task.list` 空，
投递出的链永远 `pending`。

**定位（一次读完返回码定义，省掉多轮试探）**：`ServiceSandboxTaskRegisterFunction`
的 `SetSandboxCode` 只有四处：

| code | 条件 |
|---|---|
| 0 | `gDbgRoutesEl == nullptr`（路由表未建） |
| 1 | 成功，`value` = 槽号 |
| 3 | `MaterializeSandboxSLM` 失败 |
| 4 | 路由表满（64 槽） |

实测是 **0**，即"表没建"，与物化无关。再看 `sandbox.inspect` → `engine:false`；
而 `sandbox.run`（走归档 SI）能 `ticks=5`。结论：`inspire.start` 回 1 但引擎没起。

**教训**

1. **先查码表，再猜原因**：`code` 是分层判据（表/物化/容量），一眼分清。
2. **"返回成功"要看它的成功条件**：`inspire.start` 只报"op 完成"，不保证引擎运行；
   这类 op 要用 `inspect.engine` 复验。
3. 物化 ≠ 注册 ≠ 捕获，三段各有独立判据：`si/dict`（注册）、`qflow` 状态迁移（捕获）。


## 案例 026（期八十三 / 2026-11-23）：内核"被劫持"——进程名枚举 PASS，交换目录却属于别人家的 daemon

**症状**：打包版 `start-all` 之后，内核窗口日志停在
`served op=kbase.list (total 4)` 不再前进；页面数据时有时无；但 `verify-conn` 仍 PASS。

**根因（两层）**：

1. daemon 的单实例闸门用的是**按交换目录命名的互斥量**，它只保证"同一目录只有一个
   daemon"，**丝毫不说明是谁占了目录**。开发树（或旧实例、误指的 KRS）先起，
   打包树的 daemon 就会静默 `return 0` —— 窗口里只剩启动横幅，看起来"启动了"。
2. `verify-conn` 的 `KernelPid` 来自 `Get-Process -Name Service_Base`，
   **只要系统里还有任何一个 Service_Base.exe 就 PASS**。于是"别的树的内核"替它
   通过了体检，真实请求却发给了不在这棵树上的内核 → 表现为"后端卡住/答不出"。

**修复（双向）**：

- daemon 启动时把宿主身份写入交换目录 `owner.txt`：`<pid>
<exe 全路径>
<是否沙盒>
`
  （`[OWN] exchange owner pid=... sandbox=...` 指纹）；
- `verify-conn` 新增 `Test-QAExchangeOwner`：owner 必须①pid 存活 ②exe 路径等于本树
  `x64/Release/Service_Base.exe` ③不是沙盒 daemon；任一不满足即 FAIL 并说明是谁占了目录。

**实测三种拒绝**（都带原因，不再是"看起来正常"）：

```
pid 已死        → exchange owner.txt points to pid=999999 which is not alive (stale owner)
pid 活但异地     → exchange hijacked by foreign kernel pid=7560: <pkg>d\Release\Service_Base.exe
                  (this tree expects <repo>d\Release\Service_Base.exe)
沙盒 daemon 占着 → exchange is owned by a SANDBOX daemon pid=...; run scripts\stop-all.cmd
真实状态        → PASS kernelPid=7560
```

**教训**

- **"单实例"不等于"归属正确"**：互斥量解决并发，归属要靠**身份公告 + 路径比对**。
- **体检指标要能被冒名顶替就别用**：按进程名枚举 = 任何同名进程都能替你过关；
  要按"它是不是持有这个交换目录的那一个"来判。
- 这类问题的现场特征是"日志停在某条 op 之后、窗口还开着"——先把
  `Service_Exchange/owner.txt` 的 pid/exe 与本树 exe 路径对一遍，再谈内核逻辑。


## 案例 027（期八十四 / 2026-11-23）：`register` 返回 0 的自愈——表丢了就重建，但"建表"不等于"能跑"

**症状**：`inspire.start` 回 `code=1`，紧接着 `task.register` 回 `code=0`（= `gDbgRoutesEl==nullptr`）。
两者之间 daemon 换代（崩溃/重启）会把进程级全局路由表清空。

**自愈改法**（`ServiceSandboxTaskRegisterFunction` 开头）：检测到 `gDbgRoutesEl==nullptr`
不再回 0，而是就地重建 64 槽空表、写回语境项 `DbgRoutes`、`gDbgRoutesCount=0`，
打印 `[REG] self-heal routes table (was null)`，然后**继续登记**。

**实测**：改前 `register → {code:0}`；改后 `register → {code:1, value:15}`，`post → code:1`。

**但仍有下一层**：投递出的链依旧是 `pending`、`vars` 为空——说明"表在、键在，
**启发循环没在泵**"（`inspect.engine=false`）。所以判据必须分层：

```
register code=1        ← 表/键就绪（本轮已达成）
task.list si/dict≠0    ← 字典侧（BSDM）就绪（未达成）
qflow 迁 tractable     ← 循环在泵（未达成）
vars 出现业务槽         ← 构建+执行完成（未达成）
```

**教训**：自愈只能修"状态丢失"，修不了"循环没起"。报告进度时必须说清
到哪一层，不要把 `register code=1` 说成"能用了"。


## 案例 028（期八十五 / 2026-11-23）：`step` 恒 0 的根因是"步进引擎没绑定"，绑上后暴露下一层（BSDM 空）

**链路**：系统调试走 `inspire.start → task.register → task.post → step`。

**第一层（已修）**：`ServiceSandboxStepFunction` 第一句
`if (gSandboxStepEngine == nullptr) return code=0;`，而这个指针**只有
`sandbox.load/loadTask` 会赋值**。所以调试流程里 `step` 从来没泵过。
修法：`inspire.start` 部署 `DbgInspireLoop` 成功后，按与 load 相同的复位方式把
`Engine/ACM` 绑到 `gSandboxStepEngine/gSandboxStepACM`，打 `[IST] step-engine bound`。

**验证到什么**：新实例 `case1` 的 `daemon_err.log` 里出现了 `[IST] step-engine bound`
与 `[AUTO] route+ ... [CAND] calc chain routes=13`；`task.register → code=1,value=15`；
`step` 不再直接返回，而是进入泵并打 `[STPF] exit crumb=3(step-init) allot=0(idle)`。

**第二层（新暴露）**：`task.list → items=0`（BSDM 空）、`task.post → 空回包`、
`loadTask attach=1 → inspire_start_failed`。日志里有一条具体失败：

```
[SvcRoute] math.attach si=2752830 LOAD-FAILED folder=..\..\KRS\Math_KRS[FAT] s6 attach begin attached=18 / attach end
```

即**档案挂接部分失败**（Math_KRS 那条），BSDM 缺条目 → post 解析不到 → 链仍然搭不起来。
下一步就在这条 LOAD-FAILED 上：对比 case1 与开发树里 Math_KRS 的目录/文件、以及
`math.attach` 的路径拼接（尾随反斜杠 vs 实际目录名）。

**教训**：
- 修好一层**必须重测下一层的判据**，否则会把"进入泵"误报成"跑通"。
- 沙盒实例用**新建**（`sandbox.create`）比在老实例上修补可靠：老实例会混入
  旧 exe/旧 KRS/残留 exchange，日志里全是历史噪声。


## 案例 029（期八十六 / 2026-11-23）：`allot=0(idle)` 的真因是**步进引擎被绑定两次**（后一次别名到已被搬空的引擎）

**症状**：`inspire.start → code=1`、`register/post → code=1`，`step` 也进入泵，
但永远 `[STPF] exit crumb=3(step-init) allot=0(idle)`，`qflow` 链一直 `pending`。

**定位手法**：
1. 读 `Element` 的三套赋值语义（`E_S_M/h.cpp/E_S_M.cpp`）：
   `&=` = **转移**（搬走后源置空）、`|=` = **别名**、`=` = 深拷贝。
2. `grep -n gSandboxStepEngine` 看到 `inspire.start` 末尾**有两处发布**：
   先 `*gSandboxStepEngine &= Engine`（转移），再
   `*gSandboxStepEngine |= Engine`（别名）——第二次别名的是**已被搬空**的 Engine。
3. 于是 `gSandboxStepEngine` 是一个 `Size=0` 的空元素：`step` 一进来
   `GuardEnd()` 立刻为真 → 闩停、零派单。**不是**"引擎没绑定"。

**根因**：两个改动各自"补绑定"，叠加后互相覆盖。

**修复**：一个函数只留**一处**发布点，且必须是 `&=` + `Owned=true`：
```
gSandboxStepEngine = new Element();
*gSandboxStepEngine &= Engine;   // 转移
gSandboxStepACM    = new Element();
*gSandboxStepACM    &= ACM;
gSandboxStepEngineOwned = true;
fprintf(stderr, "[IST] step-engine bound sz=%u ordsz=%u\n",
        gSandboxStepEngine->Size, GetEleOrderSize(*gSandboxStepEngine));
```
验证判据就印在上面：`sz=160 ordsz=10`（非 0 才是真绑上）。

**教训**：
- 看到 `allot=0(idle)` 先怀疑"泵的对象是空元素"，而不是"没驱动者"。
- 给同一个全局指针补第二个赋值点之前，先 `grep` 还有谁写它。

## 案例 030（期八十六 / 2026-11-23）：捕获链头用错原语 —— 路由驱动的沙盒却挂了"档案匹配"的捕获器

**症状**：`step` 泵起来了，`qflow` 里投递键一直 `pending`；`[CHF] keys=1 builds=0 posts=1`；
开 `QA_DIAG=1` 后看到 `[CT] pending=8` → `[BCI] pre-match mi=0..5` → `[JUD] catch mi=<键> end=1/5`
→ 然后**没有任何匹配结果**，`BuildKeyed` 从未执行。

**定位手法**：把链路里每个节点的 `mi=` 与实现对齐：
- `[BIZ] a=0 raw=0x2 mi=BootstrapCatchInspire` → 链头是 `BootstrapCatchInspire`；
- 该函数（`SolutionBootstrap.cpp`）是**档案字典驱动**：必须先在 BSDM 的 SMIM 里
  匹配出候选方案才会产出 `BCR`；
- 而整个沙盒机件（`DbgCatchGenLive`、`ServiceRouteDomain`、`BootstrapBuildKeyedSolution`、
  `DbgCatchScanGuarded`）全部是按 **`DbgCatchKeyedPending`（路由驱动）** 写的——
  `ServiceEngine.cpp` 的注释直接写着
  `(DbgCatchKeyedPending->ServiceRouteDomain->BootstrapBuildKeyedSolution)`。

**根因**：`KRS/Data/KRS_Solution/DbgInspireLoop.lan` 的链头与机件语义不一致，
于是"路由里明明有这个键"却永远匹配不上。

**修复**（脚本，无需重编）：
```
DbgCatchKeyedPending
( Engine DbgRoutes )     # 原来是 BootstrapCatchInspire ( Engine BSDM )
BCR
Tractable
```
**验证**：投递 `CalculatorStart` 后链从 1 个 pending 节点长到 **31 节点**、
`ParadigmSyllogismCaseView` 长到 **6 节点**，`vars` 从 0 涨到 26~80；`[SCN] routes n=..`
能看到路由表内容。

**教训**：
- `.lan` 里"链头用哪个原语"必须与机件注释对齐，改脚本前先读那段注释。
- `QA_DIAG=1` 是沙盒排查的**总开关**（`SvcDiagF` 全在它后面）；没有它时
  `[CT]/[BCI]/[JUD]/[FLT]` 一条都看不到，只能靠猜。
  注意：用 `Popen(..., creationflags=DETACHED_PROCESS)` 拉起 daemon 时环境变量
  可能不生效；改用不带 creationflags 的 `Popen` 就能拿到诊断日志。

## 案例 031（期八十六 / 2026-11-23）：前端把"慢 op"当"daemon 退出"，`start` 又拿"枚举降级"当"在跑"——两个方向都错

**症状 A**：`sandbox.inspire.start` 回 `502 daemon exited during sandbox.inspire.start`，
而进程明明活着；`start` 报「沙盒 daemon 启动超时」却只等 3 秒。

**症状 B**：`stop-all` 之后 `start` 立刻 `ok`（35ms），随后每个 op 干等到 504。

**定位手法**：
- 症状 A 在 `service-exchange.js:requestOnce`：超过 2.5s 后用 `daemonAlive()` 定罪，
  而它依赖**进程枚举缓存**（45000ms 刷新）——刚 spawn 的沙盒 pid 还没进缓存 →
  判死 → 抛 502。**daemon 是"慢"，不是"死"**。
- 症状 B 在 `daemonRunning()`：`daemonPids().length > 0 || enumDegraded()`，
  而 `invalidateDaemonList()` 会把缓存时间戳置 0 → `enumDegraded()` 恒真 →
  保守判"在跑" → `startSandbox` 跳过 spawn。

**修复**：
1. `requestOnce` 加**认领证据**：daemon 取请求是"先读后删"，请求文件消失即证明它
   正在处理，此时任何存活判定都不许打断。
2. `daemonRunning()` 增加 `ownerAlive()`：读交换目录的 `owner.txt`，**pid 存活且
   exe 路径等于本布局的 exe** 才算在跑（与 `verify-conn` 同口径）。
3. `startSandbox` 改成**一律先 ping**，ping 不通才 spawn（内核有单实例闸门，
   重复 spawn 安全），再轮询到 90s；失败时把 `daemon_err.log` 尾部带回错误里。
4. `inspireStart` 超时 30s→90s（冷启动装 1.1G KRS 字典 + 重臂会超过 30s）。

**教训**：
- "进程在不在"和"能不能应答"是两件事；判活优先用**应答证据**（pong、请求被认领），
  进程枚举只当辅助。
- 任何"保守判活"的分支都会让 `start` 变空操作，必须有一条 `ping` 兜住。

## 案例 032（期八十六 / 2026-11-23）：`reset`/首次拷贝把源树的 `owner.txt` 带进沙盒 → 归属认错宿主

**症状**：`sandbox.create/reset` 之后 `start` 成功，但 `inspire.start` 恒 504；
`inspect` 里 exchange 指向沙盒，ping 却谁都不答。

**定位手法**：读**沙盒目录里**的 `KRS/Service_Exchange/owner.txt`，第一行 pid 是
**开发树 daemon** 的 pid，第二行 exe 是开发树路径 —— 沙盒"公告"着别人的内核。

**根因**：`copyLayout` 整份复制 `KRS`（只清 `requests/responses`），`owner.txt`
是运行时产物被一起带过来；而存活判定只看 pid 存活 → 误判"沙盒在跑"。

**修复**：
1. `copyLayout` 末尾 `unlink KRS/Service_Exchange/owner.txt`（让沙盒 daemon 自己写）；
2. 存活/归属判定同时校验 exe 路径（`path.resolve` 后小写比对）。

**教训**：交换目录里的运行时产物（`owner.txt`、`requests/`、`responses/`）一律
**不许随布局复制**；凡是"归属/身份"文件，判定时必须核对**路径**而不只是 pid。

## 案例 033（期八十六 / 2026-11-23）：沙盒内核对"失败部署"会永久毒化实例——验证前先重置

**症状**：`inspire.start` 一次 `code=4`（部署失败）之后，随后任意 op（含
`sandbox.task.register`）开始 120s+ 超时；再 `inspire.start` 也超时，只能杀进程。

**定位手法**：`daemon_err.log` 里部署失败后不再有任何 `[IST]` 进展，`service.ping`
（宿主直答 op）也不回 —— 说明**服务线程**被卡住，不是某一个 op 的问题。
把同一份 `.lan` 放到**全新 daemon** 上跑，部署立刻 `code=1` —— 证明是状态中毒，
不是脚本错误。

**处置纪律**：
- 每次改动 `.lan`/`.pi` 或内核后，验证前先 `sandbox.reset`（停 + 重拷 KRS + 起），
  不要在"上一轮失败过"的实例上继续；
- 失败后先 `kill` 掉沙盒 daemon 再重启，避免单实例互斥把新实例挡在门外
  （日志指纹 `[INST] another daemon already owns ... -- exit`）；
- 判断 daemon 是真死还是僵尸，用进程快照/toolhelp 而不是 `OpenProcess`：父进程
  仍持有句柄时 pid 会"看得见但杀不掉"（`taskkill` 报"没有此进程的实例"）。

## 案例 034（期八十七 / 2026-11-23）：占位节点写成 `TraUntractable` 会被当成本地算子执行——链因此永不推进

**症状**：`ParadigmSyllogismCaseView` 的链能建出来（6~7 节点），但第一个占位
（`ParadigmSyllogismCaseQuery`）在 `tractable` / `wait` 之间反复跳，`bend` 不变、
`vars` 不涨。

**根因**：图2 里"label == 另一个方案名"的节点是**启发占位**，不能执行；
写成 `TraUntractable`（待前驱）会让引擎在前驱就绪后把它提升为 `Tractable`，
再按算子名去找实现——找不到就退回重试，形成活锁。

**修复**：这类节点一律 `Untractable`（惰性、可被捕获），只有真正的本地算子
（如尾部的 `BootstrapSemRelease`）才用 `TraUntractable`。

**验证（关键指纹）**：改完后再步进，链的状态序列变成
```
CaseView:done  Query:pending  Run:untractable  Form:untractable  ...  SemRelease:tra-untractable
```
即"根已答、首个占位待捕获、其余惰性"。随后 Query 被捕获 → 子链
`UIntDiv/UIntAdd/UIntMod` 全 `done` → `Run` 转 `pending` → 子链
`CaseGenerate/ParadigmSyllogismRun/CaseCheck` 建出并执行，`vars` 0→33。

**顺带发现**：占位签名必须**逐字复制**目标方案图1。此文件里两处写错
（`One` 应为 `IndexPresent`、`FormFields` 应为 `FieldMask`），签名不一致的
占位永远匹配不上，表现为该占位恒为 `untractable`。

## 案例 035（期八十七 / 2026-11-23）：一次 HTTP 里补齐所有"被引用方案"会 504——daemon 的 op 是串行的

**症状**：在 `taskRegister` 里顺手把所有被引用方案逐个 `sandbox.task.register`，
整条命令 36s 后 504，随后 `post` 也 502。

**根因**：每条 register 都要物化一个 SLM（0.2~1.5s），而 daemon **串行**处理 op；
一次调用排 20 条就把队列堵满，后续请求全部超时。直连交换单独发同样的
register 只要 0.1s——所以不是"register 慢"，是"一次排太多"。

**修法**：register 只把名单**入队**，每次 `step` 顺带登记一条（成本摊到用户
的步进操作上）。判据：`register` 命令的耗时回到百毫秒级，链上占位随步进
逐个转为 `done`。

**教训**：给"串行 op 队列"设计的接口，任何"批量补齐"都必须摊薄或分页。
另外，`sandbox.task.post` 内部也会先 register 一次（走 `SvcAutoRegisterRouteKey`，
进程内、毫秒级），所以 post 通常比单独 register 更快更可靠。

## 案例 036（期八十七 / 2026-11-23）：补了源头方案仍要"路由驱动"——注册 Source 到问题键会自环

**症状**：新增 `ParadigmSyllogismCaseViewSource`（图1 空、图2 单 Pending 节点）后，
用 `register {name: CaseView, stem: CaseViewSource}` + `post` 投递，链只长到
2 节点就停（两个同名节点，一个 done 一个 tractable），`vars` 只有 4 项。

**根因**：`sandbox.task.*` 的 SLM 是**按问题键**取（路由优先），把 Source
注册到问题键上之后，捕获器（路由驱动）把 Source 当成答案反复构建同一条
单节点链——问题与答案同名自环。

**正确口径**：
- 路由里放**回答者**（签名与问题相同的真方案）：`register {name: key, stem: key}`；
- Source 方案的作用是**声明问题**（图1 空、图2 单 Pending 节点），供人/前端
  知道"这个问题的入口长什么样"；不要把它注册到问题键上。
- 要让父链里的占位被替换，**每个占位名都要有自己的路由**（见案例 035 的摊薄办法）。

## 案例 037（期八十八 / 2026-11-23）：链尾释放属于"生命周期"，不该写进被迭代的方案里

**症状**：103 个方案的图2 末尾都重复同样四行
`BootstrapSemRelease ( Engine SemK<Stem> ) SemRel<Stem> TraUntractable`，
外加 `.pi` 里两个专用参数（`SemK<Stem>` / `SemRel<Stem>`）。
- 漏写 → 该键一直 busy，直到看门狗（180s）才清；
- 参数名/槽序写错 → 构造期抛异常、节点僵尸 Wait，链永远不结束；
- 每个新方案还要记得抄这段样板。

**根因**：信号量是「同键只允许一条活跃链」的在飞闸门，acquire 在自举构建里，
release 却由脚本承担——**生命周期被拆到了两端**，而脚本并不知道"我的链什么时候算完"。

**修法（逻辑转移）**：
1. 构建成功即登记"本链节点地址表 + 父问题键"（`BootstrapSemWatchChain`）；
   两条构建路径都要接：捕获路径用 `BCR_MapInformation` 当键，
   路由路径用节点 MI 当键（并复用它已收集的 `Added1`）。
2. 引擎每轮泵尾（recycle 之后）扫一遍：**全部节点落定**（Zero/Processed/Success
   或已移除）→ 释放该键（`BootstrapSemSweepReleases`）。
3. `inspire.start` 重臂时清空在册链。
4. 脚本侧用 `tools/strip_semrelease_tail.py` 批量剥离节点与专用参数（103 个，
   带括号配平与"无残留"自检）。

**两个必须记住的坑**：
- **不要在构建函数里回读父节点 MI 来取键**：那是 QFM 读，处在 `BsBuildInspireGuarded`
  的 SEH 壳里，一次 AV 就被归一化成 `Built=false`（实测 builds=0、链停在 pending）。
  键必须由调用方传进去。
- 扫描会碰到已回收地址，必须 `__try/__except` 包住 + `Addr < QFM_End` 校验；
  否则 AV 让 `sandbox.step` 直接返回失败。

**验证指纹**：
```
[REL] watch key=MathUIntAdd nodes=1 tbl=1
[SEM] chain-done release key=MathUIntAdd     ← 链 done 的同一轮释放
```
`CalculatorStart`（29 节点，含表单等待）保持 busy 不释放 —— 语义正确：任务确实还在飞。

**顺带记一条归档纪律**：想"批量重归档"这批改动时，逐条 `ws.sol.archive` 会在不同 SI 上
留下**同名多组归档对象**（Calc_KRS 实测出现 15 组重名）。必须走
「清归档区（`kb.obj.remove` + 删 `<SI>.txt`）→ 一次性归档 → 重启内核」，
参见 `tools/paradigm_kb_reset_archive.py` 注释。

## 案例 038（期八十九 / 2026-11-23）：`archive_si_unavailable` = 归档槽窗口满了，不是"名字不合法"

**症状**：批量重归档时大量方案返回 `archive_si_unavailable`，同一个库里的个别方案却能成功。

**定位手法**：读 `ServiceDaemon.cpp` 的 `ws.sol.archive` 分支——
```
for (S = LI.Offset + 40; S <= LI.Offset + 1023; S++)
    if (!SvcWsLibHasObject(LI.Folder, S, &MSet)) { Arch = S; break; }
if (Arch == 0 || BadSI) { Err = "archive_si_unavailable"; }
```
即：**每个库只有 984 个根对象槽**（offset+40 … offset+1023），全占就再也归档不进去。

**为什么会占满**：`ws.sol.archive` 是**新增**一组对象（新 SI），不是覆盖；反复归档同一方案
会在不同 SI 上留下同名多组对象，把窗口吃光（Calc_KRS 实测 15 组重名）。

**处置**：
1. 先 `ws.sol.list{context}` 找出同名多组，`kb.obj.remove {entry, si}` + 删 `KRS/<lib>/<si>.txt`，
   每组只留一个（保留最大 SI = 最近归档的那份）；
2. 再去归档——窗口腾出来才能成功；
3. 窗口仍满说明历史归档把槽吃透了，只能走「清归档区（reset）→ 一次性归档 → 重启」。

**别做的事**：不要"逐条重归档"当批量刷新手段，它会制造同名对象并最终把库写满。

## 案例 039（期八十九 / 2026-11-23）：给 sandbox op 加早退分支，必须顺手把 `Range[1]` 落成 UInt

**症状**：给 `sandbox.task.post` 加"未登记入口直接拒绝"的早退后，投递变成 90s 超时，
daemon 像被打死；日志里没有任何 `[ENTRY]` 之外的线索。

**根因**：`InitSandboxStepRange(Range)` 只给 `Range[1]` 建了**空序**（Size=0/KeySpace=null），
而宿主打包回参是无条件的：
```
UIntPkg(GetUIntElement(GetEleOrder(ROut, 0)), CP);
UIntPkg(GetUIntElement(GetEleOrder(ROut, 1)), VP);   // ← 空指针解引用
```
早退路径没走"末尾 `GetEleOrder(Range,1) &= U` 覆盖成 UInt"那一步 → AV → 请求永不回复。

**修法**：任何早退分支都要先
```
SetSandboxCode(Range, 6);
Element ZU; NewUIntElementFunction(EmptyElement, ZU);
GetEleOrder(Range, 1) &= ZU;   // 落成 UInt 0
ReleaseElementFunction(EmptyElement, ZU);
return true;
```
（`register` 的自愈分支早就有同样的教训，只是 post 这条是新加的。）

## 案例 040（期八十九 / 2026-11-23）：把"可投递任务"做成 KB 字典 + 同步产物的模式

**需求形态**：某类操作只允许"登记过"的对象，登记表要用知识库（对象/质性/功能）管理。

**可行落法（本轮实测）**：
1. KB 侧：在目标库（此处工作坊知识库 65633）建
   `类型 + 质性(entry-*) + 功能对象(gate-*) + 每条登记一个对象`，
   由生成器（`tools/inspire_entry_gen.py`）用 `epi_lib` 落库，**幂等**可重跑；
2. 同步产物：生成器同时写一份极简 TSV（`KRS/<lib>/<name>.txt`），供内核读取——
   KB 是权威、文件是构建产物，避免内核去解 KRS 对象结构；
3. 内核：首次使用时懒加载该文件成 `map<string,string>`，提供
   `sandbox.entry.list`（下拉数据源）+ 在 post/register 处门控（未登记 → `code=6`）；
4. 前端：下拉 = `entry.list ∪ task.list`，并**删掉**"按全部方案名兜底"——
   兜底会让 300+ 方案涌进下拉，投递必然被内核拒绝。

## 案例 041（期九十 / 2026-11-23）：每库 984 个归档槽是**硬编码窗口**，不是容量

**症状**：某库归档到一定数量后，所有新归档永久 `archive_si_unavailable`；重启、清缓存都无效。

**定位手法**：读 `ws.sol.archive` 分支，槽位搜索是
```cpp
for (S = LI.Offset + 40; S <= LI.Offset + 1023; S++)
    if (!SvcWsLibHasObject(LI.Folder, S, &MSet)) { Arch = S; break; }
bool BadSI = Arch < LI.Offset + 40 || Arch > LI.Offset + 1023 || SvcWsLibHasObject(...);
```
`1023 - 40 + 1 = 984`。三处相同窗口：归档选槽 / `ws.sol.list` / `ws.sol.pack`。

**根因**：库段本身宽 **0x10000**（相邻库 offset 相差 0x10000），窗口 984 纯属历史保守值；
再叠加 `ws.sol.archive` 是"新增一组对象"而非覆盖，反复归档会在不同 SI 上留下同名对象，
把窗口吃满 → 新归档无处可放（并表现为库里同名多条）。

**修复**：窗口按库段计算（`SvcWsRootSpan()`）——默认 `0xFFC0`（段尾，留 16 槽给紧邻的
15 个数据对象），`QA_SOL_ROOT_SPAN` 可收紧，启动打 `[ARCH] root span=N slots`；
三处扫描与 `BadSI` 共用同一窗口。

**验证**：此前必失败的 Calc 家族归档 3/3 成功；`ws.sol.list{ctx48}` 24 条、重名 0；
全量 103 个方案失败 0。

**教训**：`archive_si_unavailable` 先看窗口边界，不要先怀疑"名字不合法/库满了"；
`[NORM]` 只扫 `Cursor..CursorAfter`（15 个数据对象），放宽根槽窗口不会拖慢归档。

## 案例 042（期九十一 / 2026-11-23）：占位节点的判据要"同名 .lan 且不是原生算子"

**症状**：`ParadigmSyllogismRun` 图2 的 6 个跨方案占位写成 `TraUntractable`，
链走到该子链就停；改成 `Untractable` 后同样的链路逐段推进。

**为什么**：`TraUntractable` = "待前驱"，前驱一满足引擎就提升为 `Tractable`
并按**算子名**找实现；占位没有实现 → 原地重试。`Untractable` = 本地不可执行，
只等占位替换。

**可机械判定的判据（写成了 `tools/normalize_placeholder_state.py`）**：
1. 图2 节点的名字在 `KRS/Data/KRS_Solution/` 下有**同名 .lan** → 方案占位；
2. **但要盖过例外**：该名字同时出现在宿主原生算子表（`ServiceEngine.cpp` 的
   `SvcPMapTable`，形如 `{ "X", &X }`）时按**算子**处理，不改状态。
   反例：`ServiceInspectContexts` 既是方案名又是原生路由算子。
3. 首节点（图2 第一个）通常是 `Pending`（Ask），不要动；原生算子保持原状。

全库扫描结果：只有 2 个方案 / 9 个节点违规（`ParadigmSyllogismRun`、
`ParadigmSyllogismCaseRun`），其余早已合规。

## 案例 043（期九十一 / 2026-11-23）：入口字典门控只能加在"投递"，不能加在"登记"

**症状**：给"入口字典"加门控后，`CaseView` 链停在 `Query:pending` 不动，
且给子方案（CaseQuery/CaseRun/…）`register` 全部返回 code=6。

**根因**：`sandbox.task.register` 是**内部机制**——它把"某键的 SLM"放进
`DbgRoutes`，父链里的占位要靠这条路由才能被捕获并替换。把入口门控也加在
register 上，等于把子链的路由全掐了：占位永远没有可解析的 SLM。

**口径**：入口限制只作用在 `sandbox.task.post`（外部投递）；
`register` 放行任意键；`sandbox.task.list` 仍按字典过滤（下拉只显示可投递入口）。
判据：子方案 register 返回 code=1，父链占位能由 `untractable→pending→done` 推进。

## 案例 044（期九十二 / 2026-11-23）：沙盒深链"随机卡死"——先分清是语言层还是系统层

**症状**：系统调试跑深链，前几步正常，随后 `sandbox.step` 突然 40~240s 超时；
换一次运行，卡住的步数又不同（所以看起来"随机不稳定"）。

**定位手法（关键）**：
1. 加**无锁**看门狗指纹，`[STALL-RAW] ms=.. crumb=..(相位名) allot=..(派单相位)`。
   为什么必须无锁：卡住时泵通常正持 `QuestionFlowMapMutex`，任何"读 QFM 取节点 MI"
   的探针都会跟着阻塞——实测带锁探针一条都打不出来；只读 volatile 全局才落得了盘。
2. 再补带锁详细版 `[STALL] node=.. mi=.. native=0/1`：
   `native=1`（MI 在 `SvcPMapTable`）= 宿主原生算子 → 系统层；
   `native=0` = 方案占位/脚本层。
3. 归因三问：
   - 脚本层异常？看 `ws.sol.compile` 是否通过、`[BK] item=.. built=1`、`[PD]`/异常日志；
   - 进程崩溃？看 `svc_engine_crash.log`（AV 会有 `[FATAL] 0xC0000005`）；
   - 都没问题 → 通道/锁/信号量。

**本轮实测指纹**：`[STALL-RAW] ms=20375 crumb=62(zombie-done) allot=201(allot-enter)`
—— 卡在**派单入口 AllotPD**，不是脚本解释。同时 `[SEM] acquire key=...` 反复出现、
`chain-done release` 一条都没有、`[SEM] bk-skip busy` 持续 → 信号量永不释放。

**根因（自举层，已修一处）**：`BootstrapSemSweepReleases` 原来要求"本链所有节点终态"，
但链里有两类永远到不了终态的节点：
  · 占位（MI 非原生算子，等替换）；
  · 下游原生节点（上游没产出，永远停在 `Untractable`）。
于是键永久 busy，同键后续构建全被 `bk-skip busy` 跳过——表现就是"链走到某个占位就不动"。
判据改为：**只有活跃态（Tractable/Pending/Wait）算"还在飞"**；占位判定用
"`KRS_Solution` 下有无同名 `.lan`"（原生算子没有 `.lan`）。

**结论口径**：这类"不稳定"不等于脚本语言错误。判定顺序是
① 编译/构建是否成功 → ② 有没有崩溃指纹 → ③ 有没有卡在锁/派单相位。
本轮结论：**语言层无异常证据，落在自举构建/沙盒泵层**。

## 复杂运行时「随机卡死」的定位次序（2026-11-23，Q_A 深链实证）

随机卡死最耗人的地方不是修，而是**归因**：同一个"step 超时"可能是锁、
是线程死亡、是脚本语法、是构建失败、是地址耗尽。下面这个次序实测有效，
每一步都只依赖**已有日志/无锁全局**，不引入新的阻塞面。

### 第 0 步：把"随机"变成"可复现的同一序列"

固化成脚本（boot → inspire → register/post → N 次 step，逐轮打印
qflow/vars/耗时）。人手点按钮永远复现不了，也永远说不清"第几次开始不行"。

### 第 1 步：区分「工具误判」与「内核卡死」

- 交换目录读响应要**重试**：杀软/索引器会短暂持有 `.rsp` 句柄，
  直接 open 得到 `PermissionError`，看起来像内核超时（本轮真踩到）。
- 判活只认 `ping`，不认进程枚举（枚举缓存会把新实例报成不存在）。

### 第 2 步：无锁指纹优先，带锁探针靠不住

卡住的线程往往正持有那把锁，任何 `try_lock`/`lock` 的探针都会一起卡住
（实测带锁版一条都打不出来）。看门狗只读 volatile 计数与 SRW 簿记
（`_Thread_id` / `_Count`），输出"谁持锁、深度多少、各阶段停在哪、当前派单节点"。

### 第 3 步：按阶段 crumb 收窄，而不是猜

给每个长阻塞函数加**阶段号**（入口/取锁/构造参数/执行/收尾），跨模块时
各自定义 `volatile` + 导出 getter（反向依赖会破坏库分层）。一次就能把
"卡在派单入口"收窄成"卡在 BK 的算子执行里"。

### 第 4 步：先证明"这一步到底有没有生效"

"构建成功"不等于"占位被消费"：本轮 `built=1 added=5` 但 anchor 仍 `alive=1
st=0x103`，于是同一层被反复重建。凡是"构建/替换/释放"三步，都要为每一步
留一条"结果事实"（地址、状态字、集合大小），而不是只打"成功"。

### 第 5 步：显示层不能骗自己

诊断信息如果取自**快照**（构建当时的 flags），会把"已经推进"显示成"还停在原地"，
直接误导排查方向。看状态的接口要按地址**回读实时值**。

### 第 6 步：把修好的判据写成可与实现对照的不变式

例：占位消费不变式 = 构建成功后 anchor 必须不在图上；不满足即补移除（幂等）。
不变式比"再调一次参数"可靠：它同时给出**修复**和**回归判据**。

### 常见误判清单

- 把 `archive_unreachable` / `context_not_mounted` 归因于"槽位上限"（不同问题）；
- 把 `[SEM] bk-skip busy` 当成锁问题（实际是"同键已有活跃链"，语义正确）；
- `svc_engine_crash.log` 为空就断言"不是崩溃" —— 也可能是死锁/活锁；
- 看到 `pump=<tid>` 就以为是泵线程（那个全局存的是"最近一次相位调用的线程"）。

## 「改了看不见」的三类运行副本（2026-11-23）

改了配置/字典/内核，界面上毫无变化时，先问一句：**运行期到底在读哪一份**。
实测过的三类：

| 层 | 副本来源 | 判据 |
|---|---|---|
| 内核二进制 | 沙盒 `x64\Release\Service_Base.exe`（reset 不更新） | 比对 size/mtime；`Device or resource busy` = 老进程还占着 |
| 数据产物（如入口字典） | 沙盒 `KRS\...` 创建时复制 | 直接 diff 仓库与沙盒同名文件 |
| 前端 JS | 浏览器缓存 | 换硬刷新后行为变化即命中 |

对应修法都是"启动时同步 + 幂等覆盖"，而不是"再改一遍源代码"。

另一条同源经验：**"杀不掉"要区分三层语义**。
`taskkill /F` 与 `Stop-Process -Force` 成功返回 ≠ 进程消失；
内核态阻塞（死在锁/IO 上）的进程只有 WMI `Terminate` 实测能杀。
判据不要看命令回包，要看进程表里还在不在。

### 补：第四类运行副本——方案源码目录

| 层 | 副本 | 判据 |
|---|---|---|
| 方案源码 `KRS/Data/KRS_Solution` | 沙盒创建时复制 | 直接 `diff` 沙盒与仓库的同名 `.lan`；老副本会让"机件版本对不上" |

实测形态：沙盒里 `DbgInspireLoop.lan` 还是 `BootstrapCatchInspire (Engine BSDM)`，
仓库已是 `DbgCatchKeyedPending (Engine DbgRoutes)`。于是系统调试能投递
（`code=1`）、但 `[CHF] builds=0`、链只有 1 个 pending 节点。

**一条通用判读**：投递类功能"返回成功但看不出效果"时，先按
`[ALOTH] ... mi=<机件名>` 确认跑的是不是当前那代机件 —— 名字对不上就是副本问题，
不必去翻渲染代码。

## 「投递不成功 / 链卡住」的自检顺序（2026-11-23）

先分清三种完全不同的表现，再动手：

| 表现 | 判据 | 常见根因 |
|---|---|---|
| post 直接失败（code≠1 / 超时） | `[STPF] exit crumb=3 allot=0` | 引擎为空：拆解死等 / 重臂风暴 |
| post 成功但链只有 1 个 pending 节点 | `[ALOTH] mi=<机件名>`、`[CHF] builds=0` | 沙盒机件源码是旧版 |
| 链长出来但停在某个节点 | 该节点 `wait` = 等待型（表单/回执） | 等用户在前端弹窗填写 |

第三种最容易被误判成 bug。判定方法：看沙盒交换目录
`KRS/Service_Exchange/forms/*.form` 是否产出、`/api/v1/forms` 能否列出、
用 `/api/v1/forms/submit` 回填后链是否继续推进。三条都通，说明"停在表单"
是设计内等待，不是卡死。

**反例教训**：本轮先怀疑前端渲染、再怀疑字典、再怀疑占位状态，都不对；
真正的两个原因分别是"后台预热每 10s 重臂"和"拆解路径无界等锁"，都属于
"谁在动引擎"这一类问题。查这类问题先数日志：
`grep -c "step-engine bound"` 超过 2 位数就是重臂风暴。

## 排查环境陷阱：本机代理、pid 文件复用、沙盒内核换代（2026-11-24）

这三条都会伪装成"服务端坏了/修复没生效"，不先排除就会在错误方向上查很久。

### 一、`HTTP_PROXY` 会让"127.0.0.1 上的服务"返回别人的 404

本机装了本地代理（`HTTP_PROXY=http://localhost:7450`）时：

```
curl http://127.0.0.1:3789/api/v1/status
→ response 404 (backend NotFound), service rules for the path non-existent
```

这**不是**"3789 被别的程序占了"，而是 curl / urllib 走了代理。判据：
`curl --noproxy '*' …` 一次就正常。

纪律：所有本机探针都要**显式禁用代理**
（PowerShell 用 `HttpWebRequest` + `Proxy=$null`，Python 用
`build_opener(ProxyHandler({}))`），否则会把代理的 404 当成服务故障。

### 二、`stop-all` 不能按"pid 文件里的号"直接杀

`data/server-pid.txt` 跨重启残留，pid 号会被任何程序复用（实测：代理的
`node.exe server\server.js` 继承了旧 web pid，stop-all 直接把它杀了）。

归属判定要两条**证据**之一：
1. 该 pid 监听的端口能返回 Q_A `/api/v1/health` 的 JSON（带 `mode` 字段）；
2. 进程启动时间落在 pid 文件 mtime 的 ±120s 窗口内（复用 pid 的进程启动得早得多）。

端口同理：`3789..3809` 上的外来监听者**只提示不杀**，`start-all` 发现目标端口
被外来程序占用时顺延到区间内空闲端口（否则 EADDRINUSE 变成"web 起不来"）。

### 三、沙盒跑的是**副本**：内核 exe 与方案源码都可能落后

三层副本都要跟仓库走，缺一层就表现为"改了没效果"：

| 层 | 何时同步 | 失效表现 |
|---|---|---|
| `KRS/Data/KRS_Solution` 的 `.lan/.pi` | 每次 `start`（materialize 才读，运行中也安全） | 投递成功但 `builds=0`，链只有 1 个节点 |
| `x64/Release/Service_Base.exe` | **只能在 daemon 未运行时**拷 | 内核修复全部无效（沙盒仍跑上一版） |
| `Workshop_KRS/inspire_entries.txt` | 每次 `start` | 系统调试下拉是旧入口 |

坑：预热（每 10s `warmSandbox`）常抢先 `spawn` 旧 exe，于是 `start` 走
"ping 成功"分支、整段跳过二进制同步。修法：
- `spawnDaemon()` 里**spawn 前无条件同步一次**；
- `start` 时若 `kernelBinaryStale()` 就 `stop → sync → spawn`；
- 落后判据用**内容哈希**（size+mtime 在增量编译后经常相同，判不出来）。

### 四、验证前先确认"你测的是哪棵树"

`verify-conn` 只证明"端口上有一个能 ping 通内核的 Q_A 服务"，不证明它是
**你要测的那棵树**。切换开发树/包之前先 `stop-all`，必要时核对
`Get-Process Service_Base | Select Path` 与 `sandbox/dbg/x64/Release` 的 exe 哈希。

---

## 案例 010：sandbox.step 稳定 20s 超时——SEH 外壳跳过 lock_guard 析构，泵每轮泄漏一层 QFM 锁

### 症状（可复现的指纹）

```
[STALL-RAW] ms=20000 crumb=19(drained-calc) allot=201(allot-enter)
            qfm=<pump_tid>/8 allotTid=<allot_tid> allotBusy=1 stg=22/6/6
            mi=KRSPollingDrivenZeroAllotPD
```

- `sandbox.step` 稳定 20s 超时，`sandbox.inspect` 也卡住；
- **全新沙盒 + 任何方案**都复现（有无阶段表单、是否回退内核修复都一样）；
- `qfm` 的持有者是**泵线程**而非 `allotTid` → 派单线程不是在等自己，而是在等泵；
- 深度恒为 **8**，且换一次运行还是 8（不是随机值，是"跑满了"）。

### 定位手法（三步，缺一不可）

**第一步：区分"阻塞在锁"和"每轮泄漏"**

不要一上来就怀疑 ABBA。先看 `qfm` 的持有者：
- `qfm == allotTid` → 派单线程自己持锁走不出去（ABBA 或锁序反转）；
- `qfm != allotTid` 且深度是个**稳定的小整数** → 另一方在**累积**持锁层数。

**第二步：给泵循环加"逐段深度采样"，把泄漏钉到某一段**

在每轮泵开头记 `RoundBaseDepth = QuestionFlowMapHoldDepth()`，然后在每个
`gSvcPumpCrumb = N` 之后调一次 `QMARK()`（比较前后深度，涨了就打印
`[QPH] from=<旧crumb> to=<新crumb> a->b`）。一次就能定位到具体那一段——本例：
`[QPH] from=17(rearm-deploy) to=20 0->1`，即 `BootstrapSemSweepReleases`。

**注**：`crumb` 文本是反查表，19 显示成 `drained-calc` 是历史命名，
不代表实际位置——**只信数值与 `[QPH]` 的段标对应关系**，不要按文本判断。

**第三步：查这一段里有没有"`__try` 内持有 C++ RAII 锁"**

```cpp
void BootstrapSemSweepReleases(Element& Engine)
{
    __try { BsSemSweepCore(Engine); }     // ← 内部 std::lock_guard QFM
    __except (EXCEPTION_EXECUTE_HANDLER) {}   // ← 命中也什么都不做
}
```

**这就是根因**：SEH 不展开 C++ 栈，`__except` 一旦命中，`lock_guard` 的析构
被跳过，QFM 层数永久 +1。泵每轮都调 → 逐轮累积 → 到 8 层后 `_Count` 再也
归不了零 → `SRW` 永占 → 所有等待 QFM 的线程（派单线程）饿死。

### 根因（三条同族缺陷，缺一条都修不好）

| # | 缺陷 | 后果 |
|---|---|---|
| 1 | `__try` 内的 `lock_guard` 在 `__except` 路径不解锁 | 泵每轮 +1 层，累积后全进程饿死 |
| 2 | `BsSemSweepCore` 持 `BsRelMutex` 去 `ReadQuestionFlowMapFunction` 读图；派单线程却是 `QFM → BsRelMutex` | ABBA 死锁（修好 #1 后暴露出来） |
| 3 | `PDMainGuarded` 的 `__except` 里额外 `DrainSelf`；`AllotPD` 的 drain/relock 只补 lock 不清理残留 | `_Count` 单向漂高 / 变负 |

### 修复

1. **SEH 外壳按"进入深度"补解**（与 `SandboxPhaseSafe`/`PDZPhaseSafe` 同构）：
   ```cpp
   unsigned int EntryDepth = QuestionFlowMapHoldDepth();
   __try { BsSemSweepCore(Engine); }
   __except (EXCEPTION_EXECUTE_HANDLER) {
       unsigned int Now = QuestionFlowMapHoldDepth();
       while (Now > EntryDepth) { QuestionFlowMapMutex.unlock(); Now--; }
   }
   ```
   只能解到 `EntryDepth`——**全解会把调用者自己的层一起解掉**，其 `lock_guard`
   随后 `unlock` 一次就让 `_Count` 变负、`SRW` 永占（[WD] qfm=<tid>/-1 实证）。

2. **锁序统一为 `QFM → BsRelMutex`**：`BsSemSweepCore` 先把每个在册键的节点
   状态快照到局部 `vector<pair<string,bool>>`（此时持 QFM，保证读图安全），
   彻底释放 QFM 后再拿 `BsRelMutex` 处理 `BsRelTable`。顺带修掉"不持 QFM 读图"
   的未定义行为。

3. **drain/relock 精确配平**：
   ```cpp
   unsigned int DrainN = 0;
   { unsigned int H = QuestionFlowMapHoldDepth();
     if (H > 0) DrainN = QuestionFlowMapDrainSelfCount(); }
   try { PDMOk = PDMainGuarded(PDElement); } catch (...) { PDMOk = 0; }
   // 先清 PDMain 遗留层（最多 64 层保险），再精确重锁 DrainN 层
   for (unsigned int Cl = 0; Cl < 64; Cl++) {
       if (QuestionFlowMapHoldDepth() <= DrainN) break;
       QuestionFlowMapMutex.unlock();
   }
   for (unsigned int Lk = 0; Lk < DrainN; Lk++) QuestionFlowMapMutex.lock();
   ```
   并且 `RecursiveMutexDrainSelfCount` **不得**再调 `RescueOrphan`——那个函数
   会给"疑似孤儿"的**其它线程**认领所有权并 unlock，等于替别人放锁；别人的
   `lock_guard` 再 unlock 一次就把 `_Count` 打成负数。孤儿/中毒回收只交给看护线程。

### 验证

- `Bootstrap_Base.exe filter` 全 PASS；
- 全新沙盒 `CaseView` 链 **20/20 步成功**，单步 178–1428ms（原 45s 超时）；
- 链完整推进 `CaseView(36) → CaseQuery(8) → Run(8) → CaseForm(6)
  → CaseCheck(3) → CaseReport(4)`，每层占位都 `built=1 … [BKF] reap ok=1`；
- `AMD=0`、`FATAL=0`、最近一次运行零 `STALL-RAW`、零锁泄漏。

### 教训（可迁移）

- **凡是 `__try` 里出现 `lock_guard`/`unique_lock` 的地方，都必须视为缺陷**，
  除非 `__except` 按 `EntryDepth` 补解。全仓有 63 处 `__try`，改动后要扫一遍：
  用脚本找"`__try` 块内含 `lock_guard` 且 `__except` 尾部没有 `EntryDepth`"的组合。
- **`crumb` 是数值，不是语义**。反查表的文本名会误导判断；定位用"数值 + 段标
  对应的深度采样"，不要靠字符串。
- **"稳定 8 层"是泄漏的典型特征**：不是竞争，是确定性的单向前进。
  一旦看到恒定的非 1 深度，直接去找"每轮都执行且加了锁的路径"。
- 修完 #1 之后 #2 才暴露——**死锁常常是分层的**，第一层挡住第二层。
  每修一层就重新取一次 `[STALL-RAW]`，不要假设"修好就完事"。

---

## 长链路"永远卡在同一个症状"时：先用独立探针把基础层钉死

### 症状

同一个故障（例如"叶子两半全空"）连续修了四轮都不动。
每轮都是"改一处 → 起内核 → sandbox.step → 读日志 → 再改"。

### 为什么这条路走不通

- 一次 daemon 往返 20~60s（`step` 超时按 60s 设计），一个下午只够试十几次；
- 链路有 6~7 层（解析 → 拷贝 → 工厂 → 写回 → PD → EES），
  **任何一层出错都表现为同一个"空"**，日志分不清是哪层；
- 诊断探针插在业务代码里，容易自己踩到同一批坏数据而 AV，
  于是"探针崩了"和"业务崩了"混在一起；
- 崩溃默认只有一行 `std::terminate`，连地址都没有。

### 有效的分析方案（本轮实测可复用）

**第一步：把"数据形态"从"执行行为"里切出来。**

建一个**独立探针工程**，直接链接已构建的静态库，不碰 daemon：

```
call "…\VC\Auxiliary\Build\vcvars64.bat"
cl /nologo /EHsc /std:c++17 /MD /O2 /I "<repo root>" probe.cpp ^
   /link /LIBPATH:"<repo>\x64\Release" E_S_M.lib Language.lib I_O.lib Math.lib
```

在探针里只做一件事：**构造出解析器真实会产出的元素，然后逐条验证假设**。
例如：

```
leaf(parser)  Size=0 KeySpace=1 Size/sizeof(Element)=0
slot0 null=1  slot1 stream='Engine' sz=7
=> 叶子对偶的槽数不是从 Size 推出来的（恒为 0），任何
   "GetEleOrderSize(...) >= 2" 形式的判据都永远不会成立
```

一次 3 秒，可以把"判据对不对""拷贝有没有丢""别名还是独占"全部证完。
本轮正是靠它一次否掉了三个错误判据。

**第二步：让崩溃自己说话。**

给所有"静默死亡"的出口加**故障地址 + 符号化栈**：

- `_set_se_translator`：打印 `code / addr / tid`，再
  `SymInitialize` + `SymFromAddr` 打出 24 帧；
- `std::set_terminate`：打印 `std::current_exception()->what()` + 同样的栈；
- 自建 dump（`[AMD]` 之类）：打印**结构体各槽的 Size/KeySpace**，不只是指针。

没有这一步，AV 会被包成 `std::runtime_error("SEH in service op")`，
最后只剩一行 `std::terminate`，回头查是纯猜。

**第三步：只拿"行为"回 daemon 验证。**

拿探针确认过的结论回去改代码，daemon 只跑一次，看**业务指纹**是否变化
（`[PDLS]` 条数、`row0 sz/n/namesz`、`post code`）。不再用 daemon 做二分。

### 教训

- **诊断探针必须自己校验边界**。本轮有两次是探针自己 AV：
  一次 `%.*s` 打流缓冲、一次按"行号"索引页。探针崩了会污染结论。
- **`.log` 是追加且被进程独占的**。旧实例不退，你看到的是上一轮的数据。
  每次测量前 `stop-all` + 删日志 + 确认 `daemon_err.log` 时间戳是新的。
- **符号化栈是性价比最高的一次性投入**：加上之后，一个 `std::terminate`
  直接把根因指到 `RecursionSolutionFactoryConstructRealityInformation`
  的具体分支，省掉一整轮猜测。

## 案例：ConnInfo 补齐 25 个库——以及为什么 4 个库注定补不上（2026-11-22）

### 症状
`kb_depend_verify.py` 报「缺失 ConnInfo 25」。这 25 个库里既有老库
（服务/工作坊/监控/子智能体），也有新建的库（测试样例/沙盒调试），
看起来像是"后来的库忘了补"。

### 定位手法

**第一步：先确认这 25 个库有没有登记项。**
`kb_depend_audit.py --apply` 对内核库（entry=2）会 `skip(no-entry)`
——内核库不在 `kbase.dirs`，`EntryFromEntryU` 解析不了。
实测这 25 个全是普通库（id 66050–66206），所以不是这个原因。

**第二步：分清"没写"和"写了但读不到"。**
逐个 `kbase.objects {context}` 找名为 `ConnInfo`/`连接信息` 的对象。
全都没有 → 是真的没写，不是读取问题。

**第三步（关键）：先跑一次 `--apply`，然后**重启**再查。**
只有重启后还在的才算落盘。这一步是整件事的分水岭：
第一次跑完 71 个库**内存里全都有**，重启后**只剩 67 个**。

### 根因（两层）

**层一：工具层面——全量扫描必然把自己跑死。**
`kb_depend_audit.py` 对全部 71 个库调 `ws.sol.list` 做脚本依赖判定。
实测累计 **39 次**就把内核推到不可应答（比历史记录的 70 次更早）。
于是「补齐 ConnInfo」这件事被「建全库方案表」拖垮，来回重启五轮。

对策（已落地 `kb_conninfo_fill.py`）：
- 方案表、SI 归属索引、ConnInfo 存在性**三份缓存全部落盘**，每批 20 库；
- 脚本依赖改成**纯本地计算**（`_kb_prov_cache.json` 已有每库方案名，
  `.lan` 映射名本地解析），不再逐库调 `ws.sol.list`；
- 意图依赖只用 `kbase.objects` 的 `refs` 字段，不必逐对象查详情。

**层二：存储层面——4 个库的 ISID 元数据与对象分布不符。**
`Workshop / Epi_InquiryMethods / Filter / Math` 这 4 个库的对象散落在
4–10 个**不连续** SI 区间里，而 ISID 只登记了第一段：

```
筛选辅助 语境 150 个对象：7 段 [0x250000,0x250005] [0x250028,0x250030] ...
          ISID 质料：01000000 ... → 只有 1 个区间
数学     语境 595 个对象：5 段         ISID：0a000000 → 10 个区间（更乱）
```

合并库写盘走 `CoreKRSBuildMergedRecords`，**只遍历 ISID 区间**，
所以快照只有第一段那几个，`[MPS] skip-shrink old=150 new=7 lost=144`
正确拒绝写盘 —— 放行就等于删掉 144 个对象。

尝试过的修法（都只推进内存、重启即回退）：
1. `kb.obj.resync {entry,endSI}` → 走 `CoreKRSObjectOpServiceFunction` Op=5，
   日志 `[ISE] top=... end=... ok` 看起来成功，但下次读 top 还是旧值；
2. 补一次 ISID 对象本体写回（`isid-wrote=1`）——仍不生效。

**结论：这不是 ConnInfo 的问题，是这 4 个库的 ISID 区间自建立起就不完整。**
修它要动 merged 快照枚举与 ISID 落盘路径，风险很高（历史上有
`[OPAV] kb.obj code=0xC0000005`）。所以**保持现状并明确记录**，
不要为了让数字变好看去放宽 `[MPS]` 护栏。

### 修复（已落地）
- `tools/kb_conninfo_fill.py`：补齐 71 个库的 ConnInfo，三份缓存、分批、可续跑；
- `tools/kb_isid_resync.py`：把 ISID 末端推到库内真实最高 SI（对多数库有效）；
- `kb.obj.resync` op：暴露 Op=5，只前移末端、不删对象；
- `kb_depend_verify.py`：新增 `UNREAD` 状态，区分「内核不可应答」与「真的缺失」，
  并把期望值基准改为 `kb_conninfo_truth.json`（写入即落盘），
  **不再对照 11 月的 `_kb_depend_result.json`**——那份不含新库，
  会让刚写进去的布尔槽一律判成"不一致"（实测 8 个库全红，而槽里就是 \x01）。

### 验证
```
重启后存活 67/71，缺失 4：
  工作坊知识库 / 意向性探究方法知识库 / 筛选辅助知识库 / 数学知识库
```
另外逐文件比对了全部 24 个 `merged.txt` 与 HEAD 的 blob 大小，**无一截断**。

### 两条可复用的教训
1. **"写成功"不等于"落盘"。** KRS 有内存态与文件态，任何涉及新建对象的
   结论都必须**重启后再验一次**；只看当次 `kbase.objects` 会把内存态当成果。
2. **护栏拒写时，先看它拦的是什么。** `[MPS] skip-shrink lost=N` 的 N 就是
   放行会丢掉的对象数。让它通过的最坏做法是放宽判据；正确做法是让快照真的
   覆盖全部对象（扩 ISID），做不到就如实记录为已知缺陷。

## 案例：收敛失败被误判成死锁——其实是异常展开吃掉了整轮（2026-11-22）

### 症状
一个 `3+4` 的算术用例，每轮 `sandbox.step` 稳定 16 秒且 `finished` 永远 false。
`[STALL-RAW]` 指向 `crumb=19(drained-calc)` + `allotBusy=1` + `mi=KRSPollingDrivenZeroReplace`，
看起来就是死锁。第 2 轮更是 180 秒超时。

### 定位手法

**第一步：先量化，不要先猜。**
写 `tools/dbg_converge_probe.py`：逐轮计 step 耗时、标出超阈值的轮、
统计"什么都没变"的空转轮。之前只有一个"整次调用 195s"的黑箱，
什么都看不出来；拆开后立刻看到 **空转轮占比** 才是真问题。

**第二步：分开"慢"和"卡"。**
16 秒一轮但能返回 = 慢；180 秒不回 = 卡。两者根因不同，
混在一起查会一直改错地方。

**第三步：看异常次数，不只看崩溃。**
`grep -c "\[GV\] av="` 数出来 **每轮 236 次** SEH。
异常展开本身几毫秒一次，236 次就是十几秒——**这就是那 16 秒**。

### 根因（两个，互相独立）

**一、`_Count < 0` 的三把锁从来没接上中毒救援。**
`RecursiveMutexRescueOrphan` 的判据是 `Cnt != 0 && !OwnerAlive(Id)`，
**持有者还活着就不救**。而 `_Count` 被打成负数时，持有者往往正在等别的东西，
于是这条永远为 false，锁永不释放。
`RecursiveMutexRescuePoisoned` 本来就写了 `Cnt < 0` 这一档，
Bootstrap 的几个锁都接上了——**QFM / KRSWrite / SolutionManager 这三把没有**。
指纹：`qfm=29736/-2`（负数计数）+ `stg=20`（派单线程卡在 AllotPD 入口，还没拿到锁）。
修法：看护线程补三行 `RescuePoisoned`。

**二、参数页按 `(I % Page) * SLPD_OrderSize` 取槽，不校验页容量。**
`Element& E = GetEleOrder(E, O + 字段)` 返回**引用**——
越界时异常发生在**绑定那一刻**，外面包着的 `try/catch` 接不住
（或者接住了但每次都要完整展开）。
两处：`InitSandboxCommonVarsInner` 的 `IsCommonVar`、`SeedSandboxLoginVarsInner` 的播种循环。
修法：取槽前先 `ElementOrderSetTest(E) && GetEleOrderSize(E) >= PNeeded`，
其中 `PNeeded = ((I % Page) + 1) * SLPD_OrderSize`。
效果：236 次 → 16 次；第 1 轮从 180s 超时降到 16.0s 稳定返回。

### 一个反直觉的教训

**在这个函数里"跳过坏行"和"不能跳过"要分清。**
`InitSandboxCommonVarsInner` 的注释明确写着"不能直接 return，会让后续拿到
未初始化绑定（bend 69→20、qfm 打成 -1）"。
所以守卫不能写成"整函数早退"，必须写成**逐行的形状判否**
（`IsCommonVar` 返回 false 等价于"这一行没有可播种项"），
让 `AddN` 计数自然为 0 再走已有的早退分支。

我第一版写成在播种循环里 `continue`，结果**启动就崩**——
因为启动期 `SvcAutoRegisterRouteKey` 也走这条路径，跳过一行就少一个绑定。

### 验证
```
round 0  15.4s -> 18.9s     round 1  180s(超时) -> 16.0s
[GV] 异常  236次/轮 -> 16次/轮
```

### 残留（如实记录）
`finished` 仍为 false，第 2 轮仍会闩停；崩溃点从"每轮"降到"第 2 轮一次"。
所以这次修掉的是**开销**，不是收敛本身。下一步要查的是
`InitSandboxCommonVarsInner+0xFC9` 剩下那 16 次异常里到底哪一次穿透了 SEH 壳。

## 案例：用崩溃现场的锁快照判定"并发"还是"数据形状"（2026-11-22）

### 要回答的问题
SEH 反复抛出（`[GV] av=addr=0`），是**多个可处理节点竞争同一个参数**，
还是**沙盒调试读数据本身需要加锁**？两者都能解释"跑不通"，但修法完全相反。

### 定位手法（关键：别读代码猜，去问崩溃现场）

在 VEH（`MemGuardVeh`）里、打印栈之后，补一段**无锁**锁簿记快照：

```
[GV] locks qfm=<tid>/<cnt> krsw=<tid>/<cnt> slm=<tid>/<cnt> varb=<tid>/<cnt> tid=<当前tid>
```

三条硬约束：

1. **VEH 里绝不能取锁。** 它运行在刚刚发生异常的那个线程上，该线程可能
   正持有其中任意一把。取锁 = 自己等自己，进程立刻静默消失。
   只能读 SRW 的 `_Thread_id` / `_Count` 两个簿记字段
   （`RecursiveMutexRawSnap` 就是为此写的）。
2. **文件作用域声明才有外部链接。** 把 `extern void F(...)` 写在函数体内，
   C++ 下不产生外部链接，链接期报 `LNK2001`。而且 `ServiceEngine.cpp`
   整个在 `namespace Q_A {` 里，声明处也必须带同一个命名空间，
   否则解析的是全局 `::F`。
3. **别复用"已存在的 rescue 函数"当探针**——那些函数会改状态。

### 结论（实测 16/16 次一致）

```
[GV] locks qfm=-1/0 krsw=-1/0 slm=-1/0 varb=-1/0
```

`holder=-1`（无人持）、`count=0`（无递归深度）、且全部同一个 tid。
**四把锁全干净**。所以：

- **不是**多节点竞争同一参数——竞争会在锁上留下别人持有/递增的深度；
- **不是**沙盒调试读取需要加锁——那时正持有锁的应该是读取方自己。

**是纯数据形状导致的空指针解引用，在完全无锁的状态下发生。**

### 顺带确认的结构读数（证明"形状合法"本身也要测）

```
SLM: 7 槽    SL_MapParameter=2 → 2 槽页
SLPD_Parameter=1 → 3 槽头
SLPD_Order=0  SLPD_End=1  SLPD_PageSize=0  SLPD_OrderSize=7
```

`PageSize=0` → 已有的 `if (Page == 0 || End == 0) return;` 直接返回，
**所以播种循环一次都没进**（这也是为什么 `[LVS]` 探针从来没打印）。
教训：加了守卫却没生效时，先确认**循环到底进没进**，
否则会一直改一个根本没执行的代码块。

### 可复用的判据表

| 崩溃时锁状态 | 归属 |
|---|---|
| 某锁 `count < 0` 或 `holder` 已死 | 并发/中毒 → 补 `RescuePoisoned` |
| 某锁 `holder` 是**别的活线程** | 真竞争 → 查谁在抢同一资源 |
| 全部 `-1/0` | **数据形状** → 查越界/空指针，与加锁无关 |

第三条正是本例。有这张表，"要不要加锁"这种争论可以直接用一次实验结束。

---

## 链路断在"最后一环"时，先确认上游是否真的执行过

### 症状

反复修同一处（`[RTD] bcr-in sz=0` / `[RT] valid=0` / `[BKC] bcr n=0`），
改一次看不到变化，就换下一个假设，几轮下来修了六七个地方仍然"没变化"。

### 定位手法

把链路写成一条**显式的因果链**，每一环配一个**常开**指纹（不是 `SvcDiagF`）：

```
冷启动 prepare 成功？      [PREP] s11
  → 被测方案的 SLM 物化？   [MAT] name=X loaded=1
  → 常量播种执行完？        [CVM] enter end=N addn=M
  → 具体那一行被播种？      [CVM] seed i=K
  → 语境项有内容？          [KEYX] named=4096
  → 脚本读到？              [RTD] bcr-in sz=N
  → 路由表有效？            [RT] valid=N
  → 捕获到？                [CATCH] anyhit=1
```

**从最上游开始逐环确认**，第一个"没有指纹"的环就是要修的地方。
本轮的错误是：直接从最下游（`[RTD] sz=0`）开始改，
而真正断掉的第 1 环是"冷启动 7/8 失败"，第 2 环是"常量播种从未执行"。

### 根因类型（本轮命中的）

1. **偶发失败** = 有写者 → 用只读哨兵 + map 反查抓写者，而不是继续读代码。
2. **`try/catch` 在接 SEH** → 全部换成 `noinline` + `__try` 壳。
3. **形状判据误伤合法状态** → 参数字典的"未实化行" `{0,nullptr}` 是合法的，
   不该当成损坏；把"跳过"和"报错"分开。
4. **scope/session 类开关因空集合而静默全过滤** →
   `ScopeOn = true` 必须有 `!ScopeAddrs.empty()` 兜底，否则 `nodes=[]`。

### 验证

修完必须能贴出**上游每一环的指纹**，而不是只贴最后一环变好。
本轮：`[PREP] s11` → `[CVM] enter end=8 addn=1` → `[CVM] seed i=7` → ...

### 教训

**"没变化"有两种：改错了地方，和改的地方根本没执行。**
不改日志通道（常开 + 文件位置）就无法区分这两者，
而区分不了就会陷入"改一处、跑一次、看不到变化、换假设"的循环。

---

## 复合域交付：一条链上七个断点连续踩（捕获→路由→构建）

**症状**：沙盒 `ParadigmArithStep` 永远 `finished=False / OperandResult present=False`，
而每一层日志看起来"都正常"：`[RTD] out1 bcr=128 n=544` 有值、
`[BK] enter pairs=16 bcr=8` 参数齐、`[BKD] matched key=ParadigmArithStep` 匹配成功。
**匹配成功 ≠ 构建成功 ≠ 节点执行** —— 这三件事各自有独立断点，必须逐个建判据。

**定位手法（按上游→下游逐环确认，第一个"没有指纹"的环就是要修的）**：
```
[PDG] node=N k1=<hex> got sz=?      ← EES 真的给出了值吗
[BKE] expand compact pksz=? n=?     ← 压缩域展开出几组对
[BK] enter pairs=? bcr=?            ← 参数树走到构建段时的规模
[BKD] matched k=? key=?             ← 键比对命中
[BKC5] item=N a=? claimed=?         ← 认领（0 = 后面全不执行）
[BBS] t7-factory / [BBI] remnode    ← 工厂与地址分配
[BKC] a=? built=? added=?           ← 构建结果
[BL] trhead a=? st=0x? mi=?         ← 建出来的节点落在哪条链
```

**本轮七个根因（每个都会让整链静默停摆，且掩盖下一个）**：

1. **压缩域形状判据写反**。交付布局 `1(BCR)+2N(键对)+1(Engine)` 是 `2N+2`（偶数），
   判据要求"奇数 >= 3"，于是 `n=34` 被判掉 → `PairNumber=(2-3)/2` **无符号下溢**
   成 `2147483647`。教训：形状判据必须由**生产侧布局公式**推出奇偶，不能凭印象。
   生产侧加了 ACM 后变成 `2N+3`（奇数）——**同一个判据两种布局都要能表达**。

2. **捕获扫描漏一条链**。`DbgCatchScanCore` 只扫 Pending 链与 Untractable 链，
   但被 BackPush 晋升过的占位落在 **Tractable 链**（`0x102`）。
   表现为 `[CATCH] anyhit=0 rsz=4` —— 信箱永久为空。加了第三条链，
   靠已有的 `IsInspire` 判定挡住普通业务节点。

3. **认领漏一种状态**。`SettleCatchItem` 的 `Claimable` 只认 `0x103`/`0x104`，
   不认 `0x102`，于是"匹配成功但 claimed=0"，构建一次都不发生。
   **凡是"扫描可命中"的状态集，认领必须用同一集合**，两处分散写必然漂移。

4. **门控语义把"还没跑"当成"已经好了"**。原判据只拦"前驱本轮已落定"，
   于是前驱本轮还没跑也算放行，消费者读到初值字面量
   （`[RTD] bcr-in sz=0` → `bcr=4`）并把它写回，共享槽被砖化。
   正确判据要三层：①`PdZRoundHit`（本轮刚落定）②状态不是
   Processed/Success/Tractable/Zero ③`!PdZRoundKeyReady`（从未写回过）。

5. **`WorkDomain` 与 `Domain` 混用**。展开成功后仍从原始 `Domain` 取解法槽，
   索引 2 元素域 → `slmks=0x20 slmsz=1297109583`。
   **展开后所有取槽必须走同一个 `WorkDomain` 变量**；审计方法是
   在函数体内 grep `GetEleOrder(Domain,`，逐处确认是否该是 `WorkDomain`。

6. **压缩域不带地址分配器**。`BsBuildInspireGuarded` 在 `[BBS] askaddr` 之后
   立刻 `[BBI] guarded-fail code=0xC0000005` —— AV 而非报错。
   生产侧必须把 ACM 一并深拷贝进复合元素；消费侧展开时补进 ACM 槽。

7. **被替换的占位永不写回**。占位地址被 Replace 消费后再没有输出写回，
   `rdy` 恒为 0，所有以它为前驱的下游被永久拦住。
   在 `SolutionReplaceKRSPollingDrivenFunction` 里对 `Solution_RemoveNode`
   的每个地址补 `PdZRoundMarkKeyReady`。
   另外**机件节点（`KRSPollingDrivenZero*`）不是数据生产者**：它常驻 `0x7`
   永不结算，必须从 `[PROM]` 与门控里排除，否则
   `[PROM] blk a=0 ante=9 ast=0x7 ami=KRSPollingDrivenZeroRecycle` 每轮重复。

**验证**：每修一环都要能贴出该环的新指纹，且**下一环立刻暴露**——
"修完就通过"是可疑的，"修完暴露出下一个更下游的断点"才是正常的。

---

## 沙盒单案例跑通的最后一环：路由表必须包含子方案名

`[RT] valid=16:` 这条路由表印刷是判断"捕获器能不能匹配到某个方案"的
唯一依据。本轮跑到最后卡在：

```
[RT] valid=16: DbgLoop CalcCompute ... CalcResultForm [s1/k1] ParadigmArithStep ParadigmArithStep
                  ↑ 有 16 条，但其中一条键是空的，且 MathUIntAdd 根本不在列表里
[STALL] node=0 mi=MathUIntAdd. misz=12 native=0 inflight=0 live=1
[BL] trhead a=0 st=0x5 mi=MathUIntAdd
```

含义很精确：`MathUIntAdd` 这个节点**已经被建出来并被派单**（`0x5` = Wait），
但它的 MI 还是方案名（`misz=12`），说明它仍是 `Pending` 占位——
因为捕获扫描是**拿 MI 去路由表里匹配**，而路由表里没有 `MathUIntAdd`
（只有入口方案 `ParadigmArithStep`），所以它永远匹配不上、永远不会被替换成
真正的算子 `UIntAdd`。

**结论**：`sandbox.dbg.case` 的注册路径只登记了**入口 stem**。
一个方案图2 里引用的**子方案名**（本轮的 `MathUIntAdd`）也必须在
`DbgRoutes` 里有条目，否则链只能推进到"子方案占位"这一步。

排查顺序（每一环都能独立证伪）：
1. `[RT] valid=N:` 里有没有目标名 → 没有就是路由注册缺失；
2. `[CATCH] anyhit` → 0 说明扫描没命中（键不匹配）；
3. `[BL] trhead a=? st=0x? mi=?` 与 `misz` → `0x5` + `mi=方案名`
   就是"已派单但仍是占位"。

---

## 最贵的教训：诊断代码本身可能就是被查的那个崩溃

本轮花了十几轮追一个 `[PDMX] seh code=0xC0000005`（派单时的访问违例）。
尝试过在业务路径上加**三处**形状守卫（`Range[PD_QuestionNode]` 的二级解引用、
`Domain[1]` 的 `PD_Map/PD_EES_Map` 三级链、叶分支的 `EESGetMap` 空 Map），
每次都是"守卫一次未命中 + `built=1` 归零"——**因为守卫根本不在崩溃路径上**。

最后靠**语句级整数标记**定位到：
```
[PDMX] seh code=0xC0000005 pdms=99 live=2 cst=53
```
`cst=53` 不在任何业务路径上，它是 `[PDLS] tree` 那条诊断打印。该块里

```cpp
Element& _It = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
fprintf(stderr, "... it(%uB) l0(%uB) l1(%uB)", _It.Size,
        GetEleOrder(_It, 0).Size, GetEleOrder(_It, 1).Size);   // ← 崩这里
```

没有形状校验，而 `_It` 可能是**叶子对偶**（`Size == 0`，内容在
`KeySpace` 指向的两个槽里）。两次 `GetEleOrder(_It, N)` 就是野指针。
**诊断代码跑在被诊断的业务代码之前**，所以它一崩，后面的守卫永远执行不到。

修复后：`0xC0000005` **完全消失**（1026 次只剩良性的 `0xE06D7363`
参数未就绪重试），`built=1` 与 `[RMRK] n=1: 4` 都保持。

### 依赖注入式诊断的三条铁律

1. **诊断代码必须和业务代码一样做形状校验。** "我只是打印"不是豁免理由——
   打印要解引用，解引用就会崩。
2. **看到"守卫不触发"时，第一反应必须是"崩溃点在别处"**，
   而不是继续换位置加守卫。守卫不触发 = 那段代码没被执行。
3. **要区分"业务崩"与"诊断崩"，只有语句级整数标记能做到。**
   在可疑函数体内按语句插 `gPDStep = N;`（纯整数赋值、无副作用、
   无函数调用），在 `__except` 里读这个 volatile。
   本轮正是靠 `cst=53` 一步定位，而此前十几轮全部走偏。

### 附带记牢

`__except` 的过滤表达式里**只能读纯数据**：
调跨模块函数（哪怕是 `PollingDrivenMainStageGet()`）会让整趟运行提前截断、
`built=1` 归零。必须先在 `__try` 体内读到文件级 volatile，过滤器只读那个。

---

## 案例：DevKit 打包「体积虚胖 + 配置非法 JSON」——复制路径漏传过滤器 + `re.sub` 二次转义

### 症状

`dist/Q_A_DevKit_<ver>` 手工组装、不可复现；改成脚本按当前工作区生成后出现两个问题：

1. zip 约 2.6MB，但 `manuals/` 单独报 **148MB**（`du` 读数），
   而包内实际只有几百个 md；
2. 生成的 `config/mcp_config.json` **不是合法 JSON**，
   拿到包的人复制配置后直接解析失败。

### 定位手法

1. **体积**：不看 `du`，用 Python 逐文件累加字节：
   ```python
   sum(p.stat().st_size for p in root.rglob('*') if p.is_file())
   ```
   `du` 在 Windows 报的是**分配块**，且会把修复前的旧目录读数带进来，
   与 zip 内容完全不一致。判据只能是「zip 解压后的实际字节数」。
2. **找胖源**：按目录分组统计，立刻锁定 `manuals/`、`MCP/`、`Doc/MD/`。
   逐个看扩展名分布，`MCP/` 82MB 里 27MB 是 `.iobj/.ipdb` 构建产物，
   `Doc/MD/` 107MB 里是 `MainMarkDown.pdf` + `Lib_Introduce.zip`。
3. **JSON**：`json.load` 报 `Invalid \escape`。把文件里那段打出来，
   看到 `<Q_A_ROOT>\x64\MCPRun`——`\x` 是非法转义。
4. **反推生成代码**：脱敏用的是
   `re.sub(pat, "<Q_A_ROOT>\\x64\\MCPRun", ...)`，
   **`re.sub` 的 replacement 串本身还会再解释一层反斜杠**，
   `\\` 被解析成 `\`，写进文件就变成单反斜杠 + `x64` → `\x64`。

### 根因

两条，互不相关：

1. **过滤器只在部分复制路径上生效**。生成器对 `skills/rules/agents/tasks`
   调 `copy_tree(..., skip=SKIP_EXT)`，但对 `manuals/`、`mcp/` 的
   `copy_tree` **没传同一个 `SKIP_EXT`**，于是 PDF、zip、
   `Lib_Introduce.zip` 全被收进来。黑名单本身也不全，缺
   `.iobj/.ipdb/.ilk/.idb/.pdb/.obj/.tlog/.recipe/.lastbuildstate/.pdf`。
2. **`re.sub` 的 replacement string 有第二次转义**。
   想写「一个反斜杠」，替换串里必须写四个，且**用字符串替换时极易数错**；
   一旦数错就是静默的格式损坏（JSON 非法、路径不可用），
   而且 `json` 报错只指到位置，不看原文很难想到是生成器的问题。

### 修复

1. `copy_tree` **统一签名**，所有调用点都必须传同一个 `SKIP_EXT`；
   黑名单补齐上列构建产物扩展名。新增复制路径时**必须**传 `skip`，
   否则先跑一次体积统计再合并。
2. 脱敏替换改用 **lambda**，彻底绕开 replacement 的转义解析：
   ```python
   re.sub(pat, lambda m: "<Q_A_ROOT>" + "\x64\MCPRun\Q_A_MCP.exe", text)
   ```
   lambda 的返回值**不做任何转义解释**，写什么就是什么。
   替换**任何含反斜杠的 Windows 路径**时，一律用 lambda。
3. 生成后加一条硬校验，写进生成器而不是靠人眼看：
   ```python
   json.loads(Path(out/"config/mcp_config.json").read_text(encoding="utf-8"))
   ```

### 验证

一次性可查的四条：

| 项 | 期望 |
|---|---|
| 排除类型残留 | `rglob` 扫黑名单扩展名，**0 命中** |
| 顶层目录 | `README.md agents config manuals mcp rules skills tasks` |
| `config/mcp_config.json` | `json.loads` 通过，解出的路径是**单反斜杠** |
| 体积 | Python 字节数 ≈ zip 内容量级（本轮 3.7MB / zip 1.9MB） |

### 教训

- **「体积异常」先换度量口径，再谈优化**。`du` 报 148MB 而 zip 只有 1.9MB 时，
  正确的是怀疑度量本身（分配块/旧目录），不是去删文件。
  本轮如果照着 `du` 删，会把正常内容删掉。
- **过滤器「部分生效」比「完全没生效」更危险**——它让前几次抽样看起来是对的。
  正确做法是让 `copy_tree` 的 `skip` 成为**必填参数**，而不是有默认值的可选参数。
- **生成器产出的格式错误必须在生成器里校验**，不要靠交付时人工打开看一眼。
  `json.loads` 一行成本极低，漏掉的代价是对方拿到包第一步就失败。

---

## 续：DevKit 绝对路径脱敏——三类漏网 + 审计器必须先做阳性对照

### 症状

上面两条修完后重建，包体积/JSON 都正常，但**交付物里仍带原工作站的绝对路径**，
共三类表现，抽样只看到一类：

1. `manuals/项目手册.md` 里写 `` `D:\AGI\Q_A\AI0001\...` ``（**省略号截断**），
   `ROOT_RE` 要求匹配到完整根 `...\Q_A`，少一段就**静默不匹配**；
2. `MCP_Json.cpp.obj.dt.d.json` —— `x64/Debug` 下的 MSVC 构建中间物，
   最终扩展名是 `.json`，`SKIP_EXT` 按**最终扩展名**判，拦不住；
3. `C:/Users/AnYuanHost/...`、`C:/Users/ANYUAN~1/...` —— 用户目录示例，
   完全在「仓库根」替换范围之外。

### 定位手法

1. **按路径形态分类扫，而不是一条万能正则**。先用一条过宽的正则，
   立刻出现假阳性：`http://` 会命中 `[A-Za-z]:[\\/]`，中文正文里的「AGI」
   也会命中。**过宽的正则比不扫描更坏**——它让人误判为"处处是泄漏"。
   收敛成两类真实谓词：仓库根形态（`D:\AGI\Q_A\AI0001\Q_A` 及其 `/` 与
   `/d/`、`f:/` 变体）与用户目录形态（`[A-Za-z]:[\\/]Users[\\/]<user>`）。
2. **阳性对照是必要条件**。审计脚本对生成包报 0，只说明"可能干净"，
   也可能说明**规则本身失效**。所以同一脚本必须再跑一遍**源仓库**：
   ```text
   scanned files: 68871
   CONTROL root hits: 20054  (must be > 0)
   CONTROL home hits:  535    (must be > 0)
   ```
   控制组为 0 = 扫描器坏了，此时包里的 0 毫无意义。
3. **文件名在 GBK 控制台必然乱码**，靠肉眼看输出会误判成"另一个文件"。
   用脚本内部处理、只输出计数与分类，不依赖控制台渲染文件名。
4. **不要用黑名单猜构建中间物**：`*.obj.dt.d.json` 这种"中间物 + 普通扩展名"
   组合必须靠**目录**排除（`x64/Debug`/`x64/Release` 整棵剪掉），
   单靠扩展名一定会漏。

### 根因

脱敏与排除是**两套独立的白名单式判断，各自都只覆盖了"完整形态"**：

- `ROOT_RE` 假设路径一定完整结尾于 `\Q_A` —— 文档里被截断的示例逃逸；
- `SKIP_EXT` 假设构建产物一定带 `.obj/.pdb` 之类后缀 ——
  带普通后缀的中间物逃逸；
- 脱敏只看仓库根 —— 用户主目录示例根本没进替换表。
- 并且脱敏函数**在 UTF-8 解码失败时静默 return 原文**，
  于是 GBK 编码的文本文件、KRS 的 TLV 二进制整体跳过（不报错、不留痕）。

### 修复

1. **放宽到「前缀即可判」**：仓库根正则改为匹配
   `D:\AGI\Q_A\AI0001`（不含末尾 `\Q_A` 也命中），覆盖全部被截断写法；
   同时补 `/<盘符>/<两段根>`、`<盘符>:/<两段根>` 等盘符/斜杠变体（不写真实盘符与真实根名）。
2. **按目录剪枝排除构建产物**，扩展名黑名单只作第二道防线。
3. **用户目录替换为中性占位** `<USER_HOME>`，不保留任何真实用户名。
4. **脱敏按字节做，不按"解码成功才处理"**：
   - 文本文件：UTF-8 失败则回落 GBK，再失败按 `latin-1`（无损往返）处理；
   - KRS/TLV 等二进制：直接在 `bytes` 上做等长替换，
     `<Q_A_ROOT>` 与原文长度不同会破坏 TLV 长度前缀 ——
     **替换后必须校验长度字段自洽**；
   - 文件名/目录名同样要脱敏。
5. 替换含反斜杠的内容**一律用 `lambda`**（承接上一条教训）。

### 验证

生成包（1177 文件 / 3.87MB，zip 1.90MB）三类残留全 0：

| 类别 | 生成包 | 源仓库（阳性对照） |
|---|---|---|
| 仓库根路径 | **0** | 20054 |
| 用户目录路径 | **0** | 535 |
| 构建中间物 | **0** | — |

外加两条结构校验（不能只看"无泄漏"）：

- `config/*.json` 全部 `json.loads` 通过（17/17），路径是**单反斜杠**；
- 被替换过的 KRS 记录**声明的长度 == 实际载荷长度**。
  注意：`ff 05 <len>` 后面可以再嵌 `ff 03` 子记录，
  把载荷当纯字符串算长度会误报「3 条不自洽」——
  **先与源文件逐字节对照**（`identical=True`）再下结论，
  否则会把源数据本来的嵌套结构误判成构建写坏。

### 教训

- **"扫出 0 命中"不是结论，"对照组不为 0"才是结论**。
  任何泄漏审计都必须自带一个"必然命中"的对照组，
  否则修复与规则失效在输出上完全一样。
- **白名单式判断的漏洞永远出在"形态假设"上**：
  假设完整结尾、假设特定后缀、假设一定是文本。
  凡是要"识别一类东西"，先枚举它**可能被截断/变体/编码成什么样**。
- **静默跳过 = 最坏的失败模式**。`except: return text` 让 GBK 文件、
  二进制文件全部"看起来处理过"。脱敏这类"不做也能跑"的逻辑，
  失败必须可见（计数），否则永远发现不了。

---

## 案例：Markdown Skill 含裸 `\x00` 被文本读取器拒读 & Antigravity 未挂载 `.devin/skills`（2026-12-08）

### 症状

1. 调用文本读取工具（`read_file`）读取 `.devin/skills/kernel-service-protocol/SKILL.md` 时报错：
   `appears to be a binary file (text/plain; charset=utf-8, 176370 bytes) and cannot be read as text`。
2. 在 Antigravity 会话中，仓库既有的 `.devin/skills/*` 五个领域 Skill 未出现在已发现的 `<skills>` 列表中。

### 定位手法

1. 按字节扫描 `SKILL.md` 中的控制字符（`b == 0 or b < 9 or 13 < b < 32`），直接定位到 L1171–L1172 两处 TLV 字符串解码示例写入了真实 NUL 字节（`"7\x00"`、`"3\x00"`，偏移 75700 与 75758），触发 MIME 二进制嗅探拦截。
2. 对照 Antigravity 自定义发现规范（`.agents/skills/*/SKILL.md` 与 `.agents/skills.json`）逐一核查 `.devin/skills/*/SKILL.md` 的 YAML Frontmatter，发现：① `.devin/skills` 不在默认扫描目录 `.agents/` 下；② `plugin-development/SKILL.md` 缺少首部 `--- name / description ---` YAML 块。

### 根因

1. 记录 C 字符串带结尾零字节的日志示例时，脚本把转义符 `\0` 插值成了裸字节 `0x00` 落盘，污染了 UTF-8 Markdown。
2. 不同智能体宿主目录约定不同（Devin 读 `.devin/`，Antigravity 读 `.agents/` 且强制要求 `SKILL.md` 含 `name` + `description` Frontmatter）。

### 修复

1. 将 `.devin/skills/kernel-service-protocol/SKILL.md` 中的 2 个裸 `0x00` 字节替换为字面量 `\0`。
2. 为 `.devin/skills/plugin-development/SKILL.md` 补齐标准 YAML Frontmatter。
3. 新增 `.agents/skills.json`（声明 `{"entries": [{"path": ".devin/skills"}]}`）桥接既有领域 Skill，并新建 `.agents/skills/qa-project-atlas/`（含全量资料路由表、台账 `references/catalog.md` 与跨格式直读脚本 `scripts/qa_docs.py`，覆盖超长 MD 目录定位、`.docx`/`.xlsx`/`.drawio` 免依赖解析及沙盒副本过滤）。

### 验证

```powershell
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py overview
```
6 个 `SKILL.md` 全部输出 `OK`（`frontmatter=True, nuls=0`），且 `read_file` 可直接分段读取 `kernel-service-protocol/SKILL.md`。

---

## 案例：沙盒调试知识库（`SandboxDebug_KRS`）收敛失真、16B 键静默丢弃、坐标越界与热路径慢轮根治（2026-12-08）

### 症状

1. **多跳算术沙盒用例计算结果恒为 0 或超时卡死**：`tools/dbg_case_run.py --case tools/dbg_cases.default.json`（`ParadigmArithStep: 3+4=7, 12+5=17`）在 15s–34.5s 内无法写回 `OperandResult`，或 `OperandResult` 停在初值 `0`；`Bootstrap_Base.exe filter` 报 `[SRT!] null-row` 或退出码 `0xC0000409`（Stack Buffer Overrun）。
2. **`Service_Base.exe` 中堆块起点校验 100% 误判**：`SafeIsHeapBlockStart` 对所有由全局重载 `operator new` 分配的 `Element.KeySpace` 返回 `false`，导致 `OrderChildCopyable` 误判 16B/32B/48B 扁平字节缓冲区为悬空序结构而拒绝深拷贝。
3. **沙盒单步与守护进程启动极慢**：单轮 `ParadigmArithStep` 耗时长达 34.5s+，`verify-conn` 等待内核就绪需 10–40s，`sandbox.dbg.starved` 饥饿诊断始终读不到业务问答流图节点。
4. **沙盒调试知识库审计缺口**：`tools/sandbox_debug_audit.py` 发现第 13 个调试算子 `sandbox.dbg.case` 已在 `ServiceDaemon.cpp` 实现但未登记到 `SandboxDebug_KRS` 规格与归档（12 vs 13），且 `manifest.json` 含嵌套 `{"si": ...}` 字典导致生成器二次运行时报类型错误。

### 定位手法

1. **先跑静态对齐闸门与最小单测隔离容器层**：先执行 `python -X utf8 tools/align_check.py` 与 `Bootstrap_Base.exe filter`，将 `BEPD_Order` / `SLPD_Order` 容器层越界与业务流图执行拆开定位。
2. **`QA_DIAG=1` 生命周期探针抓叶绑定现场**：开启 `QA_DIAG=1` 跑 2 轮最小用例，从日志抓到两条决定性指纹：
   - `[PDLS] mi=UIntAdd Range leaf unbound: l0(0B) l1(4B)`——证明输入参数绑定成功，唯独输出参数 `"OperandResult#0\0"`（恰为 **16 字节**）的语境键在深拷贝后变成了 `0B`！
   - `[SCN] cmp r=16 misz=17 rsz=18 hit=0`——证明 `BEPD_KeyInformation` 写入了无结尾 `\0` 的 17B 名字，而 `DbgRoutes` 存的是带 `\0` 的 18B C 串，差 1 字节导致启发占位匹配恒 miss。
3. **审查全局 `operator new` 与 Win32 `HeapValidate` 指针偏移**：对照 `ServiceTestMain.cpp` 的 `MemProbeAlloc` 实现，确认每次分配在返回给调用方的指针前加了 32 字节 `MemProbeHeader`——传用户指针给 `HeapValidate(GetProcessHeap(), 0, p)` 必然因不是堆块首地址而返回 `0`。
4. **统计热路径 I/O 频次**：统计单次沙盒用例的 `stderr`/`stdout` 行数，发现热路径无门控的 `fprintf`/`fflush`/`std::cout` 单轮高达 ~40,000 行，且 `ServiceRouteDomainFunction` 每次路由都对活 `Engine` 单例做深拷贝。

### 根因

1. **`MemProbeHeader` 偏移与表墓碑退化**：`Service_Base.exe` 重载 `operator new` 前置 32B `MemProbeHeader`，使 `Polling_Base` 的 `HeapValidate` 恒失败；同时 `MemProbeLive` 开放寻址哈希表只置墓碑不重哈希，长跑后探测链退化为 $O(N)$ 且缺少并发锁。
2. **`CopyOwned` 的 16 字节整数倍误杀雷区（`SolutionFactory.cpp`）**：`if (Src.Size % sizeof(Element) == 0 && GetEleOrderSize(Src) > 0) return;` 把一切长度恰好是 `sizeof(Element)`（16B）整数倍的扁平字节串（如 `"OperandResult#0\0"` = 16B）当成非空 `Element` 序直接丢弃，导致 `UIntAdd` 的 `RangeTree` 输出叶变成 `{l0=0B, l1=4B}`，计算完成后跳过写回。
3. **两级行容器（`SLPD_Order` 7 槽 / `BEPD_Order` 4 槽）扁平下标混用与所有权错误**：
   - `SLPD`（`Page[(I % PageSize) * 7]` 下挂 7 槽 `Row`）和 `BEPD`（`Page[(I % Stride) * 4]` 下挂 4 槽 `Row`）多处读写端混用了扁平 `+ Field` 与两级 `GetEleOrder(Row, Field)`，读到行间空槽；
   - `BepdRow` 使用 `Row |= Shape`（浅覆盖后 `Shape` 析构立即释放 `Row.KeySpace` 造成 UAF），`SortBootstrapEmptyParentDictionariesFunction` 用 `std::vector<SortEntry>` 持有裸 `Element` 触发扩容双重释放，且用 2 槽 `NewOrderedPair` 考入 4 槽行引发栈缓冲区越界（`0xC0000409`）；
   - `BootstrapPostInspireQuestionFunction` 未校验 `CandidateSLM` 是否为源头/海报模板（`FEnd1 == 0 && SEnd2 == 1`），误拿普通消费型方案当模板投递，且 `ServiceSandboxTaskPostFunction` 未初始化 `Addr = UINT_MAX`（误删地址 0 节点）；`SvcRegisterPostKeyAsCandidate` 少写末尾 `\0`（17B vs 18B）且 `DbgFetchBSDM` 缺少 `ElementViewGuard` 导致释放 `0xFF00` 活 `BSDM`。
4. **饥饿探针看错流图 & 热路径无门控日志/深拷贝**：`SandboxDbgStarved` 检查了机件图 `KRSPDZ_RecursionMap` 而非业务图 `KRSPDZ_QuestionMap`；`ESM_Base` / `Solution_Language` / `PollingDriven_Base` / `KRS_PollingDrivenZero` / `Service.cpp` 热路径大量无门控日志与 `Engine` 深拷贝拖慢单步与启动数十倍。

### 修复

1. **内存探针线程安全与真实堆块识别**：
   - `ServiceTestMain.cpp`：为 `MemProbeLive` 加 `SRWLOCK` 与 `MemProbeLiveRehashLocked()` 墓碑压缩重哈希，并导出 `extern "C" __declspec(dllexport) int MemProbeLiveQuery(const void*)`；
   - `QuestionNode_Base.cpp`：`SafeIsHeapBlockStart` 通过 `GetProcAddress(GetModuleHandleA(nullptr), "MemProbeLiveQuery")` 动态识别带探针头的活跃块，修复 `OrderChildCopyable` 对 16B/32B/48B 扁平缓冲区的拷贝判定。
2. **修复 16B 键拷贝与多跳参数继承**：
   - `SolutionFactory.cpp`：移除 `CopyOwned` 中误杀 16B 倍数字节串的早退分支，`CopyTreeOwning` 叶对分支统一走 `CopyOwned`；
   - `SolutionBootstrap.cpp` & `ServiceEngine.cpp`：统一 `SLPD_Order` 两级行访问，新增 `BsBindParentNodeParameters` / `BsBindTreeLeavesToParamDict` 支持多跳 `!UseSMRP` 参数绑定，并在 `BootstrapFillUnboundParameterInformation` 同步 `SLPD_Information -> SLPD_BaseInformation`。
3. **统一 `BEPD` 坐标/所有权/海报门控与生命周期守卫**：
   - `SolutionBootstrap.h/.cpp`、`BootstrapTestMain.cpp`、`ServiceEngine.cpp`：`BepdRow` 改为 `Row &= Shape`；排序改用 `std::string KeyBytes` + 4 槽 POD 描述符置换；全部 `BEPD_Order` 读写统一走 `BepdSlot`/`BepdEntrySlot`；
   - `BootstrapPostInspireQuestionFunction` 仅接受 `FEnd1 == 0 && SEnd2 == 1` 的源头/海报模板，守护 `Range != UINT_MAX`；`SvcRegisterPostKeyAsCandidate` 写入 `Nm.size() + 1`（含 `\0`）；`DbgFetchBSDM` 调用方统一加 `ElementViewGuard`；修复 `BsSemSweepCore` 先读 `MapInformation` 后 `ZeroElementFunction(Node)`。
4. **性能热路径瘦身与 `SandboxDebug_KRS` 补全**：
   - `SandboxDbgStarved` 改为检查 `KRSPDZ_QuestionMap`；`SvcAutoRegisterRouteKey` 增加 256 槽去重/负缓存；`ServiceRouteDomainFunction` 改为浅视图传递活 `Engine`；热路径日志统一收口至 `QA_DIAG` / `SvcRouteDiagOn()`；
   - `tools/epi_lib.py` 兼容解包嵌套 `{"si": ...}` manifest；在 `tools/sandbox_debug_kb.spec.json` 登记第 13 个算子 `sandbox.dbg.case`（`SI=5570618`，`'案例断言跑'`），写入 `KRS/SandboxDebug_KRS/merged.txt` 并重生成 `KRS/SandboxDebug_KRS/意向性对象手册.md`。

### 验证

```powershell
python -X utf8 tools/align_check.py                                     # 退出码 0（WARN 0）
x64\Release\Bootstrap_Base.exe filter                                   # FilterAllowLoad(9/9) / BranchCandidateSelect(7/7) / CandidateJudge(5/5) 全 PASS
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.default.json # RESULT: PASS (2/2 用例通过: 3+4=7 1.1s, 12+5=17 0.8s, rounds=1)
python -X utf8 tools/dbg_converge_probe.py --stem ParadigmArithStep --arg OperandA=3 --arg OperandB=4 --rounds 8 # 轮数=8 慢轮=0 空转轮=0 最慢=0.9s
python -X utf8 tools/sandbox_debug_audit.py --verbose                   # RESULT: PASS 实现 == 声明 == 调用（13 条）
```
双环境（开发树与 `dist\Q_A_Service_W6.32`）均经 `start-all.ps1 -NoBrowser` + `verify-conn.ps1` 验证 `PASS`（连通耗时由 10–40s 降至 **0.2s–0.3s**）且 `sandbox_debug_audit.py --verbose` 13/13 全绿；`KRS/SandboxDebug_KRS/merged.txt` 字节数由 `15555` 增至 `16115`（零 `LOST` 截断）。

### 残留/风险

- 任何新增 C++ 侧自定义分配器包装若改变用户指针偏移，必须同步维护 `MemProbeLiveQuery` 或同等堆起点谓词，严禁直接对偏移后指针裸调 `HeapValidate`。
- 凡长度为 16B 倍数的 C 字符串（含末尾 `\0` 为 16/32/48 字节的参数名或任务键）都是检验「扁平字节流 vs `Element` 序」判据的边界样本，回归用例中应始终保留 15B（16B 含 `\0`）参数名覆盖。

---

## 案例：原生子图替换父子分解 61 用例全量打通——QFM 节点地址复用中毒、`Bool 1 Login` 撞毁 `BSDM`、自别名释放 UAF 与同毫秒防重放丢包（2026-12-09）

### 症状

1. **多子串行父方案在第二个子图替换前抢跑后继节点**：`ParadigmCaseRun`、`ParadigmCaseVerdict`、`ContextMaintainSelfTest`、`ContextMaintainBootstrap`、`FilterVerifyParent`、`ZeroPollingVerifyParent` 等多跳父方案中，第 1 个启发子节点替换完成后，父方案末尾的收敛节点（`CopyElement` / `UIntSub`）在第 2、3 个子节点**尚未执行**时就提前触发，读到 `0` 或初值哨兵。
2. **`UiAppRun` 一执行 `ImGuiNewFrame` 即死锁，或编译含 `Bool ... Login` 的 `.pi` 偶发崩溃**：`UiAppRun` 在第 2 轮调用 `ImGuiNewFrame` 后，`DbgCatchKeyedPending` 再也抓不到任何 `UiPage*` 子节点，`[CANDREG]` 报 `BSDM` 尺寸变为 `1` 字节；`ws.sol.archive` 编译 `CaseFixtureExpect` 时 `Service_Base.exe` 进程直接退出。
3. **`CalcIntAdd..ModBody`、`MathUIntSub..Mod` 与 `RealCalcToInt*` 输出槽读回异常**：`CalcIntAdd` 与 `MathUIntMod` 报 `OperandResult present=False`（`vsz=32`），`RealCalcToIntAdd` 子替换桩执行了但结果未写回父方案的 `OperandResult`。
4. **批量知识库建库/审计脚本（4,200+ 次 IPC）中途静默挂起**：`domain_debug_kbs_gen.py --apply` 跑完 16 库归档后，在 `kb_depend_audit.py --apply` 高速连发 `ws.sol.list` 时请求文件长期滞留 `KRS\Service_Exchange\requests\*.req` 不被认领。

### 定位手法

1. **用 `--only` 最小子集 + `QA_SVC_DIAG=1` / `QA_PD_PROBE=1` 单例隔离**：在 `tools/dbg_case_run.py` 增加 `--only` 过滤，把 61 用例缩到 1 个 3 轮复现（`<5s`），对比 `[INJ] addr=... last=... next=...` 与 `[MKRDY]`，一眼定位到新插入的子图节点复用了上一轮已被回收的 `addr=0`。
2. **盯住 `0xFF00` 机件槽的字节长度指纹**：当捕获器突然失明时，打印 `0xFF00` 下 `SuperIndex(1..3)` 的 `Size`——发现 `BSDM`（`SuperIndex(1)`，`[0x01]`）从 48B 结构变成了 1B `[0x00]`，反查 `.pi` 中是否存在键字节同为 `[0x01]` 的 `Bool 1 ... Login` 行。
3. **跨配置二进制时间戳三方核对**：`ws.sol.archive` 崩溃而沙盒测试通过时，立即比对 `x64\Release\Service_Base.exe` 与 **`x64\Debug\*.dll`** 时间戳——发现 `CoreKRSBridgeKRSMaps` 加载的是 `x64\Debug\Workshop_Base.dll`（早于 `Solution_Language.cpp` 修复 20 分钟的旧 DLL）。
4. **直接解码滞留 `.req` 包头与前序 `served op=` 计数**：读取 `requests\11028980.req` 二进制载荷，结合 `ws.sol.list` `<0.5ms` 的响应耗时，定位到 `int(time.time() * 1000)` 在同一毫秒内生成了重复 `seq`。

### 根因

1. **三处子图替换生命周期与地址复用缺陷**：
   - `SolutionBootstrap.cpp` 的 `[BKF] reap` 在 `SolutionReplace` 执行前提前调用 `RemoveQuestionFlowMapNodeFunction` 删掉了父占位节点，且 `Solution.cpp` 的 `SolutionReplace` 误拿 `AAdd`/`PAdd` 而非 `ARemove`/`PRemove` 重连前后驱、`SandboxChainHeal` 误把尚未替换的 `Solution_Pending` 方案的后置节点当孤儿唤醒；
   - `PollingDriven_Zero_Base.cpp` 的 `gPDZConsumedAddr` / `gPDZRoundWrittenAddr` 按 QFM 整数槽号永久标记已消费节点，而 `SolutionFactory` 在后续子图替换时会**复用已释放的槽号（如 `addr=0`）**，导致新插入的第 2 个子节点刚落位就被当作"已完成并写回"，下游收敛节点前驱被直接清空抢跑！
2. **`Bool 1 Login` 1 字节键碰撞 + `PutBaseInformation` 自别名释放 UAF**：
   - `.pi` 中 `Bool 1 Unlimited Login` 的 `BaseInformation` 为 1 字节 `[0x01]`，与 `{0xFF00, SuperIndex(1)}`（`BSDM`）逐字节相等，算子写回即摧毁 `BSDM`；
   - `PutBaseInformationSolutionLanguageParameterDictionariesFunction`（`Solution_Language.cpp:1009`）先 `ReleaseElementFunction(Row[SLPD_BaseInformation])` 再 `&= Domain[1]`，当调用方以浅拷贝自别名就地回写时（如 `UInt_Type` 槽号写回），`Release` 直接释放了 `Domain[1].KeySpace` 自身造成 UAF（违反 `AGENTS.md` 对齐标准第 4 条）。
3. **算子输出槽尺寸失配与叶绑定歧义**：
   - `DbgSeedSandboxTaskVars` 对非 1B/4B 的输出槽写入 32B `OrderedPair` 空哨兵，而 `Math_Base.cpp` 中 `TwoIntAdd..IntMod` 与 `UIntSub..UIntPow` 未调 `MathMakeUIntRange(Range)` 规范化为 4B，直接在 32B 缓冲区首 4B 原地写值（留下 `Size=32` 导致 `IntSetTest` 与 `ReadAt` 拒收），且 `return GetUIntElement(Range) = ...` 在算术结果为 `0` 时误返 `false`；
   - `BsBindTreeLeavesToParamDict` 仅按 `AL[1] == ParamName` 排除顶层回显，误伤了 `OperandResult String OperandResult`（EES 键名恰好等于参数名）的子图部署叶 `{0xFF00, "OperandResult"}`；`DbgSeedSandboxTaskVars` 在 `NamedMode` 下误跳过了知识库归档方案的无名 `SpecPair` 叶（`LP[1] == nullptr`）。
4. **IPC 客户端同毫秒 `seq` 碰撞与双端抢占交换目录**：
   - `tools/epi.py` 用 `int(time.time() * 1000) % 100000000 + 1` 生成 `seq`，当 `SvcWsSrcNamesCached` 命中使单次 `ws.sol.list` 缩短至 `<1ms` 时，相邻两次调用产生相同 `seq`，被内核 `seq <= LastSeq` 防重放规则静默忽略；
   - 在 Node `server.js` 运行期间同时跑大批量 `epi.py` 脚本，会与 Web 服务的启动期 `kbSnapshot` / 看门狗争抢同一个 `KRS\Service_Exchange`。

### 修复

1. **子图替换与地址复用闭环**：
   - `SolutionBootstrap.cpp` / `Solution.cpp` / `ServiceEngine.cpp`：`[BKF]` 改用 `BsTombstonePendingGuarded`（`0x101`）保留拓扑至 `SolutionReplace` 按 `ARemove`/`PRemove` 完成前后驱嫁接；`SandboxChainHeal` 将 `Solution_Pending` 的 `AddNode`/`RemoveNode` 纳入可达集；
   - `PollingDriven_Zero_Base.cpp` / `Solution.cpp` / `SolutionFactory.cpp`：新增 `PdZUnmarkConsumed(AddAddr)`（新节点分配/复用到某 QFM 地址时立即清除该地址的历史已消费/已写回位）及每用例重置 `PdZResetConsumedAll()`。
2. **参数字典安全隔离与双配置构建同步**：
   - `Solution_Language.cpp` & `ServiceEngine.cpp`：非 `Common` 的 `Bool` 行统一分配 `[0x40000, 0x80000)` 独立 4B `UInt` 键并播种 1B `Bool` 初值；`PutBaseInformation` 增加 `Row[SLPD_BaseInformation].KeySpace != Domain[1].KeySpace` 自别名保护；`SvcStallFingerprint` 读 QFM 加 `try_to_lock`；沙盒默认注入 `QI_GUI_HEADLESS=1`；
   - 同步重编 `Debug|x64` 并更新 `x64\Debug\{Bootstrap,Workshop,Service}_Base.dll`。
3. **算子 4B 输出规范化与精确叶绑定**：
   - `Math/h.cpp/Math_Base.cpp`：`TwoIntAdd..IntPow` 与 `UIntAdd..UIntPow` 统一前置 `MathMakeUIntRange(Range)` 并显式 `return true;`；
   - `SolutionBootstrap.cpp`：`BsBindTreeLeavesToParamDict` 改为先查目标行 `BaseSlot`，仅当 `BaseSlot == Ctx0xFF00 && AL[1] == ParamName`（顶层 `CtxSI SuperIndex 65280` 常量）时排除，其余 `{0xFF00, Key}` 部署叶一律准确绑至 `AL[1]`；`BsDbgScopeCollectParams/VarRows` 修正两级 `Row` 解引用；
   - `ServiceEngine.cpp` & `ServiceDaemon.cpp`：`DbgSeedSandboxTaskVars` 仅对具名叶（`HasLeafName`）启用严格按名过滤，归档无名叶回退位置注入；有穷值断言链统一等待 `Finished == true` 自然收敛。
4. **单调递增 IPC `seq` 与独占维护态迁移**：
   - `tools/epi.py`：引入进程内 `_LAST_SEQ` 单调递增发生器（`if s <= _LAST_SEQ: s = _LAST_SEQ + 1`）；
   - 大批量知识库建库/归档/合并统一在 `stop-all` 后由独占 `Service_Base.exe --daemon` 完成后再走 `start-all` + `verify-conn` 在线核验。

### 验证

```powershell
python -X utf8 tools/align_check.py                                                  # exit 0
x64\Release\Bootstrap_Base.exe filter                                                # 全 PASS
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8  # RESULT: PASS (61/61 用例通过)
python -X utf8 tools/sandbox_debug_audit.py                                          # RESULT: PASS 实现 == 声明 == 调用（13 条）
node "前端网页/app/tools/check-all.js"                                                # 11 PASS / 0 FAIL
# 开发环境与 dist/Q_A_Service_W6.34 双环境各执行 start-all.ps1 -NoBrowser -> verify-conn.cmd -> kb-dep-graph.test.js --live 3789 -> stop-all.cmd 全绿（87 库、owners.missing=0、dbgLeak=0）
```

### 残留/风险

- 新增任何 C++ 数值/布尔算子时，严禁假设 `Range` 已被预置为目标字节宽度（Login 槽可能携带字符串占位或 32B 空序对哨兵），也不得写 `return GetUIntElement(Range) = expr;`（结果为 `0` 会误报算子失败），必须先规范化 `Range` 尺寸再显式 `return true;`。
- 任何直接读写 `KRS\Service_Exchange` 的 Python/CLI 批处理工具均不得在 `server.js` 运行期间与其并发抢占同一交换目录，且序号发生器必须保证同毫秒内严格单调递增。

---

## 案例：前端调试知识库依赖关系失真与调试解决方案未登记/流图缺失（2026-12-09）

### 症状

1. **前端知识库依赖视图未从意向性对象取准依赖关系**：16 个专属调试知识库（`66207..66222`）在 `kbase.list` 中 `depends: []`；`管理范式调试知识库` 缺少指向 `范式三段论案例展示知识库`（`66203`）的意向性依赖边；`计算/子智能体/ImGui/界面框架调试知识库` 出现指向 `认识论概念知识库` 或 `监控知识库` 的伪脚本依赖边；且前端 `KB_SNAP` 预热后脚本依赖计数被重复翻倍。
2. **前端解决方案列表与「全部解决方案 · 视图演示」看不到调试解决方案**：冷启动首屏 `/api/v1/solutions` 漏掉全部 `KRS/*_Debug_KRS/solutions/*.{lan,pi}`，前端侧栏首次加载后不再重拉；`GET /api/v1/solutions/graphs` 中完全没有调试解决方案；且 Git 跟踪的 `KRS/*_Debug_KRS/merged.txt` 中缺失全部方案档案根对象（`Arch`）。

### 定位手法

1. **逐字节对照 C++ `SuperIndexToUIntFunction` 与前端 `decodeSIBytes`**：拿 `66170`（`IntentionalDependencyType`）、`66207`、`919553` 的落盘紧凑 SI 字节喂给 `kernel-adapter.js:decodeSIBytes()`，发现凡段内偏移 `>= +254` 的 SI 因第 2 字节不再是 `0xff` 一律返回 `null`。
2. **比对 `merged.txt` 已解析 SI 集合与目录散落 `<SI>.txt`**：统计 `KRS/*_Debug_KRS/merged.txt` 中的 `0x27` 档案根数量为 `0`，全部档案根仅存在于被 `.gitignore` 忽略的 `<Arch>.txt` 散文件中，反查 `ServiceDaemon.cpp` 的 `ws.sol.archive` `[NORM]` 循环起点为 `Cursor` 而跳过了 `Arch`。
3. **审查段重叠（`0x0d0000`/`0x0e0000`/`0x440000`）与 `ws.sol.list` 串库**：对比 `kb_depend.json` 中 `认识论概念知识库`（`0x0e0000`）与 `Calc_KRS`（`0x0e0000`）、`Paradigm_SyllogismView_KRS`（`0x440000`，`..4456740`）与 `CaseFixture_KRS`（`0x440000`，`..4456780`），确认：① `ws.sol.list` 按偏移段扫描会把同段库与 `0x0c` 描述单元串入；② `Paradigm_SyllogismView_KRS` 全段被 `CaseFixture_KRS` 覆盖导致无独占锚点 SI；③ `SubAgent*`（11 个）与 `ImGui*`（7 个）正式方案仅在 `Monitor_KRS` 有 `0x27` 档案。

### 根因

1. **前端 SI 解码器残缺 + 未直读 `ConnInfo` 意向性对象**：
   - `kernel-adapter.js:decodeSIBytes()` 误把双射 base-256 写成 `b[0]===0xff` / `b[1]===0xff` 窄特例，导致高偏移对象、`66170`/`66171` 依赖质性槽及 `65558.txt` 高位登记项无法解码；
   - `ConnInfo` 仅存两个 1B 布尔标志而未存目标库映射，前端完全依赖静态 `kb_depend.json` 并在 `_buildKbDependGraph()` 中将 `snapDeps.script` 与 `localScript` 重复累加；
   - `ServiceDaemon.cpp` 的两处 `assist.kb.create` 硬编码 5 槽参数，丢弃了 `params.depends`。
2. **归档根漏收编 + 冷启动归属扫描慢与显式过滤**：
   - `ws.sol.archive` 只对伴随对象 `[Cursor, CursorAfter2)` 执行 `Op=9` 收编，漏掉档案根 `Arch`；
   - `_unitObjectsUncachedAsync` 在已有 `merged.txt` 时仍逐个打开目录内 9,000+ 个历史散 `.txt`（冷启动 ~40s），致使 `listSolutions()` 首屏 `ownerMap === null` 时触发 `if (!c.inStd && !base) continue;` 丢弃全部非标准目录调试方案；
   - `_buildSolutionGraphs()` 曾显式过滤 `/_DbgReplace$/i` 与 `/_Debug_KRS/`。

### 修复

1. **内核登记依赖持久化与归档根完整收编**：
   - `Dictionaries_CMD.{h,cpp}` & `ServiceDaemon.cpp`：新增 `CoreKRSSetDependServiceFunction` 与 `assist.kb.depend`，修复两处 `assist.kb.create` 透传第 6 槽 `depends` 并持久化写入 `65558.txt`（`KRIR 0x06`）；修复 `ws.sol.archive` 将 `{Arch} ∪ [Cursor, CursorAfter2)` 全部收编进 `SubEES` 与 `merged.txt`；对既有库散落 `<Arch>.txt` 执行 `kb.obj.adopt` + `kbase.merge`（68 个 `merged.txt` 校验 `LOST=0`）。
2. **权威依赖判定与 `ConnInfo` 目标槽落盘 + 前端直读**：
   - 为 `Paradigm_SyllogismView_KRS` 扩区创建独占锚点 SI 并绑定至 `Paradigm_Debug_KRS`；将 11 个 `SubAgent*` 与 7 个 `ImGui*` 正式方案补归档至 `SubAgent_KRS` / `ImGuiCore_KRS`；
   - `tools/kb_depend_audit.py` 改为直接按 `65558.txt` `KRIR` 目录扫描各库自身 `0x27` 档案并按 `OWNER_LIB_RANK` 唯一归属裁决，在 `KRS_Base` 创建 `IntentionalDependencyTargets`（`66223`）与 `ScriptLanguageDependencyTargets`（`66224`）（注意 `git add -f` 纳入版本控制），同步写回全部 87 库 `ConnInfo`；
   - `kernel-adapter.js` 替换为 1..4B 双射 base-256 `decodeSIBytes()` + `knownUnitSis()` 质料判别，新增 `registeredKbEntryTable()`（直解 `65558.txt` `KRIR`）与 `readIntentionalityDependObjects()`（直读每库 `ConnInfo` 意向性对象与跨库对象引用，杜绝重复累加）。
3. **105 个调试解决方案全量登记与流图同构接入**：
   - `_unitObjectsUncachedAsync` 优先解析 `merged.txt` 并跳过已覆盖的 `<SI>.txt`（全量归属表构建由 ~40s 降至 `~150ms`），`listSolutions()` 冷启动直接等待 `solutionOwnerTable()`（5s 上限兜底）并在 `app.js` 补 `pending` 自动重拉；
   - 为 8 个基础设施调试库补齐 `*VerifyParentSource.{lan,pi}` 源头方案并归档（调试方案总计 `105` 个）；移除 `_buildSolutionGraphs()` 对 `*_Debug_KRS` 的过滤，将 `*_DbgReplace` 按前置图与父方案后置图启发槽同构建模为 `rel='branch'`（`symbol='DBG'`）分支候选边。

### 验证

```powershell
python -X utf8 tools/kb_depend_verify.py                                             # 库 87，缺失 ConnInfo 0，判定与读取不一致 0
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                # 11 PASS / 0 FAIL（方案 632 · 知识库 87）
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8  # RESULT: PASS (61/61 用例通过)
# 发布包 dist/Q_A_Service_W6.35 与开发树双环境各执行：
# start-all.ps1 -NoBrowser -> verify-conn.cmd -> 冷启动 /solutions(632, dbg=210) & /solutions/graphs(316, dbg=105, dbgBranch=96) & /kbases/depend(87 库, 152 边, 14 双色边) & kb-dep-graph.test.js --live -> stop-all.cmd (exit 0)
```

### 残留/风险

- `KRS/KRS_Base/<数字>.txt` 默认受 `.gitignore` 中数值 `.txt` 规则影响，凡在系统内核库（`context=2`）新建元质性/类型对象（如 `66223.txt`、`66224.txt`），提交时必须检查 `KRS/KRS_Base/` 未跟踪文件并显式 `git add -f`。
- 新增任何知识库归档方案都必须确认档案根 `Arch` 已写入 `merged.txt`（而不仅留在散落 `<SI>.txt`），否则全新克隆或纯 `merged.txt` 分发环境会出现方案归属丢失。

---

## 案例：前端系统调试与脚本语言调试对齐沙盒调试模式中的首帧断图、源头自投死循环与 LTCG 虚拟内存耗尽（2026-12-10）

### 症状

1. **脚本语言调试首帧无流图/无变量且链式模式下节点不着色**：`ide-panels.js` 调用 `sandbox.loadTask` 后，`p.qflow` 为 `undefined`、`Number(p.step)` 为 `NaN`；步进后 `qflow.chains` 已有状态推进，但 `dbgApplyWave` 仍不更新主图节点的琥珀/绿色状态。
2. **源头方案（`*Source.lan`）与含 `Untractable` 子节点的父脚本在工作区调试卡死**：编辑区打开 `*Source.lan`（前置图 `{}` 为空）点调试时，若将草稿自身注册为目标问题键的路由，捕获-构建会反复物化单节点链形成无限自投；普通父方案（如 `CalcIntAdd`、`ParadigmCaseRun`）后置图的 `Untractable` 子任务在单脚本调试中缺乏 `*_DbgReplace` 子图替换路由而长期停滞或阻塞在表单回执。
3. **存量沙盒缺 `*_DbgReplace` 脚本、发布包缺 61 例检验集**：已创建的 `app/data/sandbox/{dbg,script}` 在启动时只同步了 `KRS/Data/KRS_Solution`，未同步 `KRS/*_Debug_KRS/solutions/*.{lan,pi}`；打包产物 `dist/` 不含 `tools/dbg_cases.all.json`。
4. **编译 `Service_Base.vcxproj` 时连续出现 `MSB4166` 子节点退出、`C1002` 编译器第 2 遍堆空间不足与 `System.OutOfMemoryException`**：即便切到 `amd64\MSBuild.exe` 也在链接阶段抛 `OutOfMemoryException`。

### 定位手法

1. **核对 C++ `SvcPackStepRange` 与前端消费字段**：对比 `ServiceDaemon.cpp` 中 `Op == "sandbox.step"`（直接写入顶层 `PayPkg`）与 `Op == "sandbox.loadTask"`（外包 `{code, name, step: StepPkg}`），确认前端 `ide-panels.js` 按扁平 `p.vars`/`p.qflow`/`p.step` 读取导致首帧全空。
2. **检查链式流图省略空 `nodes` 时的分支条件**：核查 `ide-panels.js:dbgApplyWave` 的 `if (dbg.qflow && Array.isArray(dbg.qflow.nodes))`，确认后端在 `chains[]` 模式下省略空顶层 `nodes` 键会导致整个波次状态推导分支失效。
3. **查主机虚拟提交内存（Commit Limit）而非只看物理内存（WorkingSet）**：
   ```powershell
   $os = Get-CimInstance Win32_OperatingSystem
   "FreePhys={0:N1}GB FreeVirtual={1:N1}GB" -f ($os.FreePhysicalMemory/1MB), ($os.FreeVirtualMemory/1MB)
   Get-Process | Sort-Object PagedMemorySize64 -Descending | Select-Object -First 10 Name, Id, @{N='PM_MB';E={[math]::Round($_.PagedMemorySize64/1MB,1)}}
   ```
   实测物理空闲仍有 `2.8GB`，但 `FreeVirtual` 仅剩 `0.7GB`——一个后台残留的 `Service_Base.exe` 单进程占用了 **`38.7GB` PagedMemorySize64（虚拟提交内存）**，吃光系统 `63.7GB` 提交上限，直接导致 LTCG `link.exe` 堆分配失败。执行 `cmd /c stop-all.cmd` 清理残留进程后 `FreeVirtual` 立即恢复至 `12.6GB`，`amd64\MSBuild.exe /p:PreferredToolArchitecture=x64` 一次编译链接通过。

### 根因

1. **交互式沙盒 op 与 `sandbox.dbg.case` 载荷/能力分叉**：旧 `sandbox.loadTask` 载荷多套一层 `step`，且 `loadTask`/`task.post` 不接受具名 `args`、`stubs` 子图替换表与 `simTrace`，`task.post` 默认 `AllowAny=false` 拦截非顶层父方案拆分检验。
2. **草稿任务键与源头方案路由语义失配**：`loadTask` 旧实现默认以 `_debug_draft` 同时作为 `name` 与 `stem`，既与草稿图 1 真实任务头（如 `CalcIntAdd`）失配，也会在图 1 为空的 `*Source` 草稿上造成源头自投死循环。
3. **审计正则扫描全文件（含注释）**：`tools/sandbox_debug_audit.py` 用 `re.findall(r'sandbox\.[A-Za-z.]+', src)` 提取 `main.js` 的调用集合，任何注释里若写出非内核 op 的 `sandbox.xxx` 都会破坏 13 条精确相等判据。
4. **残留内核进程耗尽系统虚拟提交内存 + 32 位宿主工具链地址空间上限**：LTCG 代码生成需要数 GB 连续虚拟内存，残留 `Service_Base.exe` 占满系统 Commit Limit 时任何编译配置均会 OOM。
5. **`Math_Base.cpp::IntOperandIsValue` 可打印字符谓词写反导致 `32..126` 整数被拒算**：`TwoIntAdd..TwoIntDiv` 用于识别未初始化字符串占位（如 `"OperandA"` 首 4 字节全在 `[0x20, 0x7F)`）的函数误写为“**任一字节**落在 `[0x20, 0x7F)` 即返回 `false`”，导致 `50 + 25`（`50 == 0x32 == '2'`）等所有含 `0x20..0x7E` 字节的合法 32 位整数被误判为 `[OPND] not-ready` 而跳过运算；修复为仅当 `V == 0xDEADBEEFu` 或**全部 4 字节**均在 `[0x20, 0x7F)` 时才判未就绪。

### 修复

1. **C++ 交互式沙盒协议统一（`Service_Base/h.cpp/ServiceDaemon.cpp`）**：
   - `SvcPackStepRange` 统一输出扁平 `{code[,name],step,finished,inflight,vars,solution,flow,qflow,allotted,simTrace}`；
   - `sandbox.inspire.start`、`sandbox.task.post`、`sandbox.loadTask`、`sandbox.exit` 全面对齐 `sandbox.dbg.case`（支持 `attach`、具名 `args`、`stubs` 预登记与 `SvcDbgSimConfigSet`、未打桩 `refs` 预登记、`allowAny=true` 及退出时清空 `SvcDbgSim*`/`NamedArgs`）。
2. **Node 沙盒插件升级（`前端网页/app/plugins/sandbox/{plugin.json, main.js, ui.js}`）**：
   - `syncSolutionSources` 扩展同步 `KRS/*_Debug_KRS/solutions`、`cases`、`ImGui_KRS/examples`；`domain_debug_kbs_gen.py` 双写 `前端网页/app/server/data/dbg_cases.all.json`；
   - 新增 `debugCatalog`（16 个专属调试库、61 条案例、81+ 个 `*_DbgReplace` 替换桩与 `.lan/.pi` 图 1 形参/图 2 启发子任务静态透视，含 `*Source` 自动穿透目标真方案）与 `dbgCase`（调用 `sandbox.dbg.case`，使三方 `sandbox.*` 审计集合精确为 13 条）；`warmAll` 启动定时器加 `.unref()` 防止 CLI 脚本加载模块时意外拉起守护进程。
3. **前端系统调试与脚本语言调试重构（`sys-debug.js`、`ide-panels.js`、`style.css`）**：
   - `sys-debug.js` 支持 16 库 61 例选择与分库批量检验、顶层入口及任意解决方案的具名 `args` 编辑、`*_DbgReplace` 子图替换勾选与 `out` 注入、链式流图替换带展示、实时 `simTrace` 与一键 `dbg.case` 断言报告；
   - `ide-panels.js` 修复 `Array.isArray(qflow.nodes) || Array.isArray(qflow.chains)` 波次判据与 `simTrace` 替换完成着色，自动解析工作区草稿形参并默认启用非自环 `Untractable` 子任务的 `*_DbgReplace` 替换桩，支持参数/桩热重载与草稿一键 `dbg.case` 闭环断言。

### 验证

```powershell
cmd /c stop-all.cmd
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8  # RESULT: PASS (61/61 用例通过)
# 独占 daemon 下：
python -X utf8 tools/sandbox_debug_audit.py                                          # RESULT: PASS 实现 == 声明 == 调用（13 条）
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                # 11 PASS / 0 FAIL
# 开发环境与 dist/Q_A_Service_W6.36 双环境各执行：
# start-all.ps1 -NoBrowser -> verify-conn.cmd -> sandbox debugCatalog/dbg/script 交互步进与 dbgCase E2E -> stop-all.cmd (exit 0)
```

### 残留/风险

- 编译 `Service_Base.vcxproj` 前务必先执行 `cmd /c stop-all.cmd`（确保存活 `Service_Base.exe` 清零且系统 `FreeVirtual` 充足），并优先使用 `MSBuild\Current\Bin\amd64\MSBuild.exe /p:PreferredToolArchitecture=x64` 避免 32 位 `HostX86\x64\link.exe` 在 LTCG 阶段触碰 2GB 堆上限。
- 修改 `前端网页/app/plugins/sandbox/main.js` 时（包括注释文本），不得写入不在 `SandboxDebug_KRS` 13 条登记表内的 `sandbox.<xxx>` 字符串，改后必跑 `tools/sandbox_debug_audit.py`。


## 案例：范畴服务知识库与全仓 89 库「自身范畴认识」——Op=1 覆盖既有对象、`.pi` UInt 0 共享槽、单库 merge 中间态（2026-12-10）

### 背景

新建 `CategoryService_KRS`（0x560000）/ `CategoryService_Debug_KRS`（0x700000），C++ 原语 `CategoryProbe/BoundaryCheck/Sync/Audit` + `category.inspect/check/register/audit` 四个 op，并为全仓 89 库写入 `CategoryInfo`（范畴信息）对象。设计见 `Doc/项目资料/范畴服务知识库-设计方案.md`。

### 根因链与修复

1. **`kb.obj.create`（Op=1）按「ISID 末端 + 1」分配，会覆盖落在末端之外的既有对象**：`Constant_KRS` 的 ConnInfo=458758 而 ISID 末端=458757，新建 `CategoryInfo` 恰好拿到 458758，ConnInfo 整个被替换（`kb_depend_verify.py` 报 `MISSING`）。修复：`SvcCategorySyncImpl` 新建前先 `Op=5 resync` 把末端推到语境真实 `MaxSI`，并在 `CatSI <= MaxSI` 时拒绝（`category_si_collision`）。**任何脚本新建对象前都应先 resync 到 max(si)**。排查法：比对 master 的 merged.txt，看新对象 SI 是否在旧记录集内。
2. **`.pi` 里 `IdxZero UInt 0 Login` 与别的 `UInt 0` 字面量共享存储**（已知坑再现）：`ServiceOrderItemKeep (Order IdxZero)` 实际读到槽 1（得到 entry 65623 而非 ok=1）。修复：索引一律用独特初值占位 + 链首 `UIntFromStream ( ZeroTextDef )` 写入真实 0（`ZeroTextDef String 0 Common`）。
3. **单库 `category.register(merge=true)` 后个别库磁盘仍为中间态**（Epi_Concepts/SubAgent/Monitor_Debug 只有名称槽，运行期审计却全绿，重启即 `driftCode=2`）。修复：全部写完后对每个非内核库再统一 `kbase.merge` 一轮，并以 `kb_category_verify.py --disk-only` 直读磁盘复核——**运行期 audit 通过不代表已落盘**。
4. **`Math_KRS` ConnInfo 一直无法落盘**：其 SIIDI(0x2A0003) 有 10 段区间，挂载只载入 438/595 条，`[MPS] skip-shrink`。`kb_category_fill.py --fix-isid-offline` 离线把区间归并为 `[Offset, MaxSI]` 并把缺失的散落 `<SI>.txt` 无损折入 merged.txt（仅限白名单 `ISID_FIX_TARGETS`；首版对 9 个库全改，已回滚——单区间库不要动）。
5. **零拓扑污染**：`CategoryInfo` 的槽质性用 KRS_Base 元质性 66226..66230（质性不计 refs），质料全是文本/JSON/Bool，因此 89 库写入后依赖图零新增边。
6. PowerShell `Get-Content | Set-Content` 会按 GBK 读 UTF-8 源文件造成不可逆乱码——**改 .py/.md 只用 Python 或编辑工具**。

### 验证

```powershell
cmd /c stop-all.cmd
python -X utf8 tools/category_service_kb_gen.py --apply     # 独占 daemon 下
python -X utf8 tools/kb_category_fill.py --apply             # 独占 daemon 下；89/89 passed, drifted=0
python -X utf8 tools/kb_category_verify.py                   # 重启后：disk 89/89 + live audit + 10 条三值裁决断言
python -X utf8 tools/kb_depend_verify.py                     # 89 库 ConnInfo 缺失 0
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8   # 63/63
node "前端网页/app/tools/check-all.js"                        # 11 PASS
```


## 案例：脚本调试与系统调试按步前进跳步 + `Login` 变量误判常量——QFM 级联晋升、离链误补链跨链误删、重复挂载与常量规则对齐（2026-12-15）

### 症状

1. 前端「脚本语言调试」与「系统调试」点击「下一步 / 步进一轮」时并未严格按每一步拓扑波次推进，而是一次点击连跳多层甚至直接跑完整条链（如 `UIntAdd_Case` / `MathCase_UIntAdd` 四层拓扑 `NewUIntElement×2 → UIntAdd → UIntSub → ReleaseElement×2` 一次跑完，或 `UIntAdd` 未执行却显示 `done` 且 `Result1` 仍为 `0`）。
2. `MathCase_UIntAdd.pi` 中的 `Result1 String Result1 Unlimited Login`、`Result2 String Result2 Unlimited Login` 在调试载入时被识别并物化为 8B 字符串常量 `"Result1\0"` / `"Result2\0"`，而非待运行期由 `NewUIntElement` 构造为 `UInt`、经算术操作后再由 `ReleaseElement` 释放的运行期变量。

### 根因链与修复

1. **`BackPushQuestionFlowMapFunction` 串行级联晋升 + 错链头巡检导致 `Recycle` 跨链误删（`Polling_Base/h.cpp/QuestionNode_Base.cpp`、`KRS_Base/h.cpp/KRS_PollingDrivenZero.cpp`）**：
   - **级联晋升**：`BackPushQuestionFlowMapFunction` 原有前驱判据写了 `AntState != QN_Tractable`，将尚未派发执行的 `QN_Tractable` 前驱当作“已满足”，单次 `BackPush` 循环即把图 2 全部 `TraUntractable` 串行层一次性级联晋升为 `QN_Tractable`。修复：仅允许已落定（`QN_Processed` / `QN_Success` / `QN_Zero` / `PdZIsConsumed`）前驱满足后继晋升。
   - **错链头重挂与跨链误删**：`BackPush` 修复遍历对 `ST2 == QN_Tractable` 节点错误沿 `QFM_UntractableF`（而非 `QFM_TractableF`）判定在链性，把已在 `Tractable` 链上的首层节点误判离链并重挂到 `TractableE`，污染链头 `LastAddress != UINT_MAX`；下一轮该节点转 `Processed` 时未更新 `QFM_TractableF/E`，新晋升的 `UIntAdd`（`st=2`）被拼接到 `Processed` 链尾，随后被 `KRSPollingDrivenZeroRecycle` 顺 `NextAddress` 误删（`[RMVF] a=2 del st=2`）。修复：按 `ST2` 匹配对应 `QFM_TractableF`/`QFM_UntractableF` 判在链；摘链以 `QFM_*F/E == Addr` 为准校准头尾指针；`KRSPollingDrivenZeroRecycle` 增 `(MapActiveState & 0x7) == QN_Processed` 守卫。
2. **步进泵单波停步闸门位置与 `DeployLoopSolution` 待替换队列竞态（`Service_Base/h.cpp/ServiceEngine.cpp`）**：
   - `ServiceSandboxStepBody` 原将 `if (GuardEnd() || Drained || Starved) { if (SandboxBusinessLive(Eng)) continue; }` 置于新落定统计之前，当 `DbgInspireLoop` 机件图排空而业务图尚存后继层时直接 `continue` 绕过停步 break，单次 `sandbox.step` 连跑全链。修复：基于本步入口 `BizLive` 基线差分的 `SandboxCollectNewDone` 移至 `GuardEnd` 分支之前，派单后给快原语短窗口收割并晋升紧邻下一层后立即 break；引擎拆解/换代统一清空轮次状态。
   - `DeployLoopSolution` 将 `DbgInspireLoop` 挂入 `KRSPDZ_SolutionManager`（待首轮 `Replace` 入 `QFM`），紧随其后的 `task.post` 调 `DbgCatchGenLive` 只扫 `QFM` 误判无存活捕获代，二次挂载第 2 套 `DbgInspireLoop`。修复：新增 `gDbgLoopDeployQueued` 原子闩，部署置位、`KRSPollingDrivenZeroReplaceFunction` 消费及引擎拆解时复位，`DbgCatchGenLive`/`DbgLoopNodeAlive` 据此识别待入图代。
3. **前端脚本调试器 24 连泵盲区与槽位别名（`前端网页/app/web/js/ide-panels.js`）**：
   - `dbgDoStep` 原执行 `for (let i = 0; i < 24; i++)` 且签名仅看 `chains[0]`，子链推进时单次点击连发 24 次 `step`；`dbgApplyQflow` 在 `chains` 模式下将 QFM 槽号压入 `doneAddr` 误命中 `g.nodes[idx]`。修复：收敛为单波步进（仅在纯机件过渡帧最多补 1 步），签名覆盖全链/变量/`simTrace`/`finished`，严格隔离已完成 `execSet` 与待执行 `tractable`。
4. **常量规则与自命名 `Login` 变量空序偶哨兵对齐（`ServiceEngine.cpp`、`SolutionBootstrap.cpp`、`ide-panels.js`、`sys-debug.js`）**：
   - 依内核常量规则（`kernel-runtime-logic §8`），`Common` 参数为载入期物化常量；`X String X Unlimited Login`（及 `Empty` 型 `Login`）的 `BaseInformation` 仅作语境注册键名而非字符串初值。`SeedSandboxLoginVarsInner` 与 `BootstrapSeedCommonLiteralItems` 改为对此类未初始化 `Login` 槽种入 `{null, null}` 空序偶哨兵（`0 B`），使前端区分展示 `常量`（`Common`）与 `变量`（`Login`：`0 B · 待构造` → `4 B · uint` 运行期值 → `0 B · 已释放` + 最后有效值）。

### 验证

```powershell
python -X utf8 tools/align_check.py                                                    # 0 WARN, exit 0
python -X utf8 tools/sandbox_step_verify.py                                            # MathCase_UIntAdd 4步逐波+Login生命周期 & CalcIntAdd 多方案单步 PASS
python -X utf8 tools/dbg_case_run.py --reset --case tools/dbg_cases.all.json --batch-size 8  # RESULT: PASS (63/63)
# 独占 daemon 下：
python -X utf8 tools/sandbox_debug_audit.py                                            # RESULT: PASS（13 条）
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
# 开发环境与 dist/Q_A_Service_W6.38 双环境 HTTP 端到端单步核验（script + dbg）并 stop-all.cmd 干净退出
```


## 案例：`UIntAdd` 案例单步调试中 `UIntSub` 结果未捕获与流图失步——空 `BSDM` 误判致 `SIS` 损坏、`attach=1` 异构深拷贝崩溃、QFM 地址映射与断言快跑释放前快照（2026-12-16）

### 症状

1. 前端脚本调试器首次载入 `MathCase_UIntAdd`（在 `warmAll` 预热 `sandbox.inspire.start({ attach: 0 })` 后）或切至 `attach=1`（含系统调试器）时，`loadTask` / 首步推进异常或触发后端 SEH `0xC0000005` 崩溃，导致变量面板无法正常捕获 `Result2`。
2. 按步推进到第 3 步 `UIntSub` 时：快原语偶发未在当步完成 `RecyclePD` 写回 `EES`，或流图画布中 `UIntSub`（QFM `addr=5`）进入 `execSet` 后丢失静态节点映射、两个 `ReleaseElement`（`addr=6, 7`）碰撞到同一节点 `'1-4'`，使 `UIntSub` 下方的 `'1-5'`（`ReleaseElement → Result2`）卡在橙色 `待前驱`；点击「断言快跑」（`sandbox.dbg.case`）则因末尾 `ReleaseElement` 释放槽位导致 `Result1` / `Result2` 回退为 `0 B · 待构造`。

### 根因链与修复

1. **空 `BSDM` 形状误判 + `0xFF00` 上调 `LogoutElementEnvironmentSearcher` 破坏 `SIS` 二分有序性（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`、`Service_Base/h.cpp/ServiceEngine.cpp`）**：
   - `warmAll` 以 `attach=0` 初始化的空 `BSDM` 满足 `BSDM_End == 0` 且 `BSDM_Order.KeySpace == nullptr`；`BsdmShapeOk` / `BsdmHealthy` 原判 `Ord.KeySpace == nullptr` 为损坏并调用 `LogoutElementEnvironmentSearcherFunction` 注销 `0xFF00:1`。`SuperIndexSubEES` 采用惰性删除槽，重登排序后破坏二分索引，使同域 `Engine`（`SI=2`）被错读到 1 字节布尔槽（`[CATCH] bad-domain engsz=1`）。
   - 修复：认可 `End == 0` 的空 `BSDM` 为合法形状；严禁在 `0xFF00` 机件域调用 `Logout`，统一用 `PutElementEnvironmentSearcherFunction` 原地覆写，并在 `SeedSandboxLoginVarsInner` 中显式跳过 `0xFF00` 保留键 `SI ∈ {1, 2, 3}`。
2. **`attach=1` 异构 `BSDM` 禁用 `DeepCopyElementFunction` + `SvcAutoRegisterRouteKey` `SLM` 所有权直转（`SolutionBootstrap.cpp`、`ServiceEngine.cpp`）**：
   - `ElementOrderSetTest` 仅按 `Size % 16 == 0` 判序偶数组，对含 `DictionariesMap` 函数指针表或 16B 字符串叶子的异构树调 `DeepCopyElementFunction` 必触发 `0xC0000005`。`BootstrapLoadInspireDictionariesFunction` 在 `ExistingPages > 0`（`attach=1`）时改为 `BSDMWork |= InspireDictionaries;` 原地浅绑定并跳过递归深拷贝；`ExistingPages == 0`（`attach=0`）保持 `EES` 内 `BSDM` 为空以免归档 `SMIMD` 遮蔽 `DbgRoutes` 桩；`SvcArchiveAttachBlock` 改为进程级幂等（`gSandboxAttachDone`）。
   - `SvcAutoRegisterRouteKey` 改为 `GetEleOrder(Ent, 1) &= SLM;` 直接转移 `SLM` 所有权（不再浅拷贝后调 `ReleaseSolutionLanguageExplainManagerFunction` 提前释放参数名缓冲区），退休表容器改为 `std::deque<Element>` 防止扩容拷贝描述符；`DeployLoopSolution` 释放 `Factory` 前清零借用槽。
   - **系统调试（`attach=1`）`task.post` 候选页崩溃**：`SortBootstrapSolutionDictionariesManagerFunction` 原将冒泡早退 `if (SwapState) break;` 误放在内层 `midJ` 循环体内，导致向已升序的 `[65600, 164161, 196650, 262190]` 尾部追加 `164162` 后首对比较不交换即提前退出排序、二分重查返回 `UINT_MAX`，紧接着 `SvcRegisterPostKeyAsCandidate` 在未清零 `D[0]`（`DictSI`）与 `D[1]`（`BSDM`）浅别名的情况下调 `ReleaseElementFunction(EmptyElement, D)` 直接释放活跃 `BSDM` 并二次释放 `DictSI`。修复：`if (SwapState) break;` 移至内层循环外；`SvcRegisterPostKeyAsCandidate` 释放 `D`/`Entry` 前一律清零借用槽，复用既有 `164162` 候选页并以 `&=` 移交 `SLM`；`task.post`/`task.register` 统一预置 `Range[1]` UInt 并在宿主侧判空；`MaterializeSandboxSLM` 补齐裸 `stem` 对 `KRS/Data/KRS_Solution/cases/` 与 `KRS/ImGui_KRS/examples/` 子目录的回退探测。
3. **快原语当步内联收割与 `sandbox.dbg.case` 释放前纯 POD 快照（`ServiceEngine.cpp`、`ServiceDaemon.cpp`）**：
   - `ServiceSandboxStepBody` 对本次新派发波次（`!WasBusyBeforeAllot`）开放 `AllotWaitEnd`/`ExecWaitEnd` 短等待窗口，确保 `UIntAdd` / `UIntSub` 在当步完成 `RecyclePD` 并将 `Result1=13`、`Result2=4294967295`（`6u - 7u` 无符号下溢原语语义）写回 `EES`。
   - `sandbox.dbg.case` 每步以纯 C++ POD `DbgCaseVarPod` 记录非空快照，在末尾 `ReleaseElement` 清零后仍通过 `"lastGoodVars"` 返回释放前最后有效值并参与 `expect` 断言。
4. **前端 QFM 地址→静态流图节点 1-to-1 确定性配对（`前端网页/app/web/js/ide-panels.js`、`sys-debug.js`）**：
   - `ide-panels.js` 新增 `dbgSyncAddrNodeMap()`，按 `SolutionFactory` 顺序将主业务链节点与静态 `g.nodes` 建立固定双射 `_addrToNodeId`（不受 `dbg.execSet` 变化影响），并将 `'processed' | 'success' | 'done'` 归一为 `已完成`；载入完成时清空旧 `varLastGood`，`dbgDoRunCase` / `sys-debug.js::doRunCase` 同步注入 `lastGoodVars`；`sys-debug.js` 勾选 `cleanPost` 时先发 `exit` 再 `inspireStart`。

### 验证

```powershell
python -X utf8 tools/align_check.py                                                    # 0 WARN, exit 0
python -X utf8 tools/sandbox_step_verify.py                                            # 4 suites (warm+attach=0 4步UIntSub捕获 / attach=1 / dbg.case lastGoodVars / CalcIntAdd) ALL PASS
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8    # RESULT: PASS (63/63)
# 独占 daemon 下（开发环境 + dist/Q_A_Service_W6.39 打包环境）：
python -X utf8 tools/sandbox_debug_audit.py                                            # RESULT: PASS（13 条）
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
# 浏览器实机逐点 UIntAdd_Case 4 步 + 断言快跑：第 3 步 UIntSub Result2=4294967295、双 ReleaseElement 同转可执行，stop-all.cmd 干净退出
```


## 案例：脚本调试冷热加载性能优化——前端瀑布流收敛、目录联接/exFAT 精简副本、内核 1ms 轮询与 `attach=0` 编译减负及退出死锁修复（2026-12-16）

### 症状

1. **冷启动极慢（新发行包或首次进入调试）**：`sandbox.create` 全量逐个串行复制 13,107 个 `KRS` 小文件，在 `exFAT` 卷上耗时 **`50,012.9 ms`**（`script` + `dbg` 双沙盒合计超 **100s**）；`sandbox.stop` 无条件双发 `service.shutdown` 超时并拉起 PowerShell WMI 强杀，单次停止耗时 **`5,331.2 ms`**。
2. **热加载 / 重载 / 重置延迟高**：每次点击「调试 / 应用并重载 / 重置」耗时 **`851 – 1,098 ms`**，由三层瓶颈叠加造成：
   - **浏览器两级串行 HTTP 瀑布流**：`ide-panels.js::loadDebug` 先并发 `script-runner` + `debugCatalog` + `sandbox.list`，收齐后再串行发 `sandbox.loadTask`；
   - **Node 侧每次全盘同步扫描（~450 ms）**：`loadTask` 每次执行 `syncSolutionSources`（1,400+ 次 `fs.statSync`）与 `buildRepoSolutionCatalog`（700+ 次 `readdirSync/existsSync` + `JSON.parse`），且 `kernelBinaryStale` 无缓存反复对 `Service_Base.exe` 计算 MD5；
   - **C++ 内核侧每次重编 13 套计算链 + 15.6ms 定时器量化 + 每次重建引擎（~450 ms）**：`ServiceSandboxInspireStartFunction(attach=0)` 每次重编全部 13 个 `CalcChainKeys`（`.lan` + `.pi`）并播种 ~325 个语境项 + 28 个固定 SI 常量；`Op == "sandbox.loadTask"` 在 `attach=0` 下仍调用 `SvcRegisterPostKeyAsCandidate` 二次物化父方案；Windows 默认 15.625ms 调度粒度使 `ServiceRequestNextFunction` 的 `Sleep(10)` 与 `ServiceSandboxStepBody` 的 `Sleep(1)` 产生数十至上百毫秒空转等待；`gSandboxStepEngineOwned = true` 使每次重臂都在 `Teardown` 时销毁并重建 `0xFF00` 共享 `KRSPollingDrivenZero`（且在预热后执行 `exit -> inspire.start` 时令 EES 内 `ACM` 持有的 `QuestionMap` 视图悬空触发 `0xC0000005`）。

### 根因链与修复

1. **沙盒冷构建加速（NTFS 目录联接 + exFAT 合并存储精简副本 + 32 并发拷贝，`前端网页/app/plugins/sandbox/main.js`）**：
   - 对只读调试沙盒（`script` / `dbg`，排除 `Data`、`Workshop_KRS`、`Service_Exchange` 及 `dbg` 可写库）优先尝试 `fs.promises.symlink(..., 'junction')`（NTFS 下 `<0.6s`），并按盘符根缓存联接能力（`_junctionUnsupportedRoots`，避免 `exFAT` 卷上 89 次失败重试白耗 `1.57s`）。
   - 非 NTFS（如 `exFAT`）自动回退 32 并发 `copyDirIncrementalAsync`：对含非空 `merged.txt` 的已合并知识库启用 `slimMergedKrsFilter`（保留 `merged.txt`、`_version.txt`、`*.md`、子目录及 `(SI & 0xFFFF) < 16` 的基础管理对象，跳过已打包在 `merged.txt` 内的 11,700+ 个冗余散落 `<SI>.txt`），将复制文件数从 **13,163 降至 1,432**，冷创建耗时从 **`50.0s` 降至 `8.2–9.3s`**（89/89 知识库完整挂载；若后续调 `applyDraft` 写提交则由 `materializeJunctionsForMutationAsync` 自动补齐物理副本）。
   - `warmTargets` 调整为 `['script', 'dbg']`（`400ms` 首轮启动，进程就绪后立即串联 `ping -> inspire.start`），并补齐 `_warmInflight` / `_lifecycleBusy` / `_manuallyDestroyed` 互斥护栏、`destroy` 原子改名隔离（`._del_*` 异步回收）与 `exit` 的 `markUserEngaged` 标记。
2. **守护进程秒退与 Windows `kill(pid, 0)` 假死陷阱修复（`ServiceDaemon.cpp`、`sandbox/main.js`）**：
   - `ServiceDaemonMain` 内含多个 `detach` 常驻后台线程并挂载 89 个插件 DLL，收到 `service.shutdown` 后若走 `return 0` 触发 CRT `exit -> LdrShutdownProcess`，会在 PEB Loader Lock 上与后台线程死锁；此时进程退出码已变 `0`，Node `process.kill(pid, 0)` 立即返回 `ESRCH`（误判已退出），但内核进程对象与 `daemon.log` / `Service_Base.exe` 文件句柄长期悬留。
   - 修复：`ServiceDaemonMain` 在写完 `"bye"` 响应并删除 `owner.txt` 后直接调 `TerminateProcess(GetCurrentProcess(), 0)` 由内核态无死锁终止进程；Node `stopSandbox` 增加 `isExeImageReleased(exeFile)`（`fs.openSync(exe, 'r+')` 写锁探针）复核句柄真释放，仅在未自退时走批量 `forceTerminatePids`（WMI `Terminate` + `Get-Process` 轮询），使 `stop` / `destroy` 从 **`5,331.2 ms` 降至 `95 – 183 ms`**。
3. **前端单阶段并行加载与 Node 目录/同步缓存（`ide-panels.js`、`sandbox/main.js`、`service-exchange.js`）**：
   - `ide-panels.js::loadDebug` 收敛为单波并发 `Promise.all([script-runner, loadTask({ autoDefaults })])`（未改脚本重载时直接复用静态图，仅发 **1 次 `loadTask` 请求**）；`loadTask` 服务端内聚 `ensureSandboxRunning`、`autoDefaults` 默认参数/替换桩推导并返回 `inspection`，同时仅在同一脚本会话（`sameSessionScript`）下继承 `lastLoadSession` 的 `args/stubs`，杜绝跨脚本切换参数串染。
   - `buildRepoSolutionCatalog` 与 `syncSolutionSources` 增加 5s TTL 缓存，`fileMd5` 增加 `(size, mtimeMs)` 命中缓存；`service-exchange.js::requestOnce` 前 120ms 采用 `2ms` 自适应快轮询。
4. **内核 1ms 定时器精度、自旋让出、`attach=0` 编译减负与共享引擎原地复用（`Service.cpp`、`ServiceDaemon.cpp`、`ServiceEngine.cpp`）**：
   - `ServiceDaemonMain` 启动调 `timeBeginPeriod(1)`，`ServiceRequestNextFunction` 轮询改为 `Sleep(2)`；`ServiceSandboxStepBody` 在 `Sleep(1)` 前增加 256 次 `SwitchToThread()` 微秒级自旋快路径。
   - `ServiceSandboxInspireStartFunction` 仅在 `DoAttach`（`attach=1`）时预编译 13 个 `CalcChainKeys`，固定 SI 常量（`164170..164196, 65280`）按 `EES.KeySpace` 仅播种一次；`Op == "sandbox.loadTask"` 在 `attach=0` 时跳过重复 `SvcRegisterPostKeyAsCandidate`。
   - `0xFF00` 共享 `Engine/ACM` 借用视图置 `gSandboxStepEngineOwned = false`，跨会话原地复用并在 `SandboxResetQuestionMap` 中同步重置 `KRSPDZ_SolutionManager` 与 `KRSPDZ_PDManager`，既消除 `ACM` 悬空 `0xC0000005` 又省去每次重载重建零轮询机的开销。

### 优化前后实测对比（同一 `exFAT` 工作盘）

| 指标 | 优化前基线 | 优化后实测 | 提升幅度 |
| --- | --- | --- | --- |
| `sandbox.create(script)` 冷布局构建 | `50,012.9 ms` | `8,222 – 9,303 ms`（NTFS `<600 ms`） | **5.4x – 6.1x** |
| `sandbox.stop(script)` / `destroy(script)` | `5,331.2 ms` | `94.7 – 183.4 ms` | **29x – 56x** |
| `loadDebug` 新脚本载入（前端完整并行波） | `851 – 1,098 ms` | `107.3 – 217.3 ms`（稳态 `~108 ms`） | **8.0x – 9.5x** |
| `loadDebug` 同脚本重载 / 重置（单次 HTTP） | `851 – 1,098 ms` | `76.9 – 174.8 ms`（稳态 `~105 ms`） | **8.5x – 11x** |
| `dbg_cases.all.json` 63 案例单案例耗时 | `1.1 – 1.8 s` | `0.3 – 0.5 s` | **~3.5x** |

### 验证

```powershell
python -X utf8 tools/align_check.py                                                    # 0 WARN, exit 0
python -X utf8 tools/sandbox_step_verify.py                                            # 4/4 suites PASS
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8    # RESULT: PASS (63/63)
# 开发环境 + dist/Q_A_Service_W6.40 发行包双环境：
python -X utf8 tools/sandbox_debug_audit.py                                            # RESULT: PASS（13 条）
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
# 浏览器实测 UIntAdd_Case 4 步 + 重置 + CalcIntAdd 自动布桩单步（0 console error），stop-all.cmd 零残留退出
```


## 案例：自举构建解决方案匹配与多分支专属筛选解决方案闭环修复（2026-12-16）

### 症状

1. 多分支父问题（如 `Calc_KRS` 的 `RealCalc` 含 `+ - * / %` 5 条候选分支 `RealCalcToIntAdd..Mod`）在未挂载 `RealCalc_DbgReplace` 桩时无法按运行期实参选路：要么被同名空壳海报方案 `RealCalc.lan` 截流，要么 `attach=1` 下恒命中 `SMIMD` 第 0 条归档分支（`RealCalcToIntAdd`），要么在 `DbgCatchScanCore` 因 `9B` 问题键 `"RealCalc\0"` 与 `BEPD` `32B` 复合键序 `{"RealCalc", {"OpInS", "-"}}` 直接调 `ElementEqual` 恒假而全部漏捕。
2. 标准自举匹配器 `BootstrapMatchInspireFunction` 的 `SMIMD` 分支在 `SolutionMatchFactoryMain` 成功后丢弃了携带参数与语境绑定的 `SMF_Result`（`SMRP`）；`BsJudgeParameterValue` 仅按字面量叶 `{Value, ParamName}` 比对，无法读取已部署流图节点 `{CtxSI(0xFF00), ItemKey}` 在 `EES` 中的实时参数值。
3. 新建或扩展知识库无法在不改 C++ 硬编码表（原 `ServiceEnginePrepareFunction` 240 行 `BranchCandidateRow[]` 及 `BootstrapAttachInspireSolutionsFunction` 硬编码 `FilterSegFolder` 段白名单）的前提下注册多分支候选及专属筛选解决方案。

### 定位与根因链

1. **五重匹配/筛选断路**：
   - **路由抢占**：`SandboxPrefetchRoutes` 扫描到父图中的 `RealCalc` 后编译同名 1 节点空壳 `RealCalc.lan` 写入 `1:1` `DbgRoutes`，由于 `SvcRouteOwnsKey` 优先于 `BSDM`，候选字典被完全旁路；
   - **复合键未解包**：`DbgDictEachCore` 的 `BEPD` 分支把整棵 `{ProblemKey, Predicate}` 序作为键交给捕获比对，与节点 `MapInformation` 字节不等；
   - **`SMIMD` 遮蔽 `BEPD`**：`SvcBSDMFindSLMInner` 先扫 `SMIMD` 再扫 `BEPD`，`attach=1` 时已挂接知识库在 `SMIMD` 中的同键首条方案恒抢先命中；
   - **门控与 `PollingDriven` 签出窗口冲突**：在 `DbgCatchKeyedPending`（`PollingDriven` 已签出 `0xFF00:DbgRoutes`）回调内调 `SvcAutoRegisterRouteKey` 写 `EES` 的 `DbgRoutes`，PD 返回回写旧 `Routes` 副本会抹掉新登记的 `FilterKey`，造成 `*gDbgRoutesEl` 与 `EES` 失步；
   - **生命周期细节**：① `BootstrapPostInspireQuestionFunction` 纯新投递占位复用 `ACM` 已回收地址时未调 `BootstrapBuiltBlacklistForget`，导致筛选占位落到旧地址 `a=4` 被 `BootstrapIsConstructing` 跳过；② 等待筛选期间已被 `PushBack` 晋升至 `0x102`（`Tractable|Inspire`）的父问题节点若留在 `TractableF`，下一轮会被 `AllotPD` 当原语摘成脱链 `0x105`（`Wait|Inspire`）；③ `BootstrapBuildKeyedSolution` 的 `BSDM` 字典构建分支（`Added2`/`Added3`）缺少 `BootstrapSemWatchChain`，首次执行后父问题信号量不释放；④ `CalcPostKeyedIf` 传入未置 `UINT_MAX` 的 `Addr(0)` 误触发 `RemoveNode=0` 自删首槽占位；⑤ `SandboxResetQuestionMap` 清零 `QFM_End` 时未同步清零 `QFM_LazyNumber`，导致 `QuestionFlowMaintain` 整理流图时 `QFM_End - QFM_LazyNumber` 无符号下溢。

### 修复

1. **声明式 + 动态多知识库分支筛选协议（`BootstrapIntentionalitySuperIndex.h`、`SolutionBootstrap.h/.cpp`、`ServiceDaemon.cpp`）**：
   - 新增质性 `BootstrapInspireBranchFilter = 0x8102`（`SI = 164098`）、自动磁盘扫描 `KRS/*/branch_filters.txt` 及运行时 `sandbox.branch.register` / `sandbox.branch.clear` 接口；移除 `ServiceEngine.cpp` 全部硬编码 `BranchCandidateRow[]`，并将 `FilterSegFolder` 升级为动态扫描 `KRS/*/` 的 `FilterSegFolderDynamic`。
   - 为每个分支问题分配独立 `BEPD` 页 `0x28400 + slot`（初始 `AllowLoad = false`，`CandSLM` 以 `&=` 直转所有权，旧页入退休队列），`SvcBSDMFindSLMInner` 与 `BootstrapMatchInspire` 对已登记分支问题优先走专属 `BEPD` 页，保留 `SMIMD` 的 `SMRP` 匹配结果包并补齐 `BsJudgeParameterValueWithContext` 实时 `EES` 参数求值与 `BsIsSafeElementOrder` 指针校验。
   - 增强既有 `FilterApplyAllowLoad`（`Mode 4`）：`DictRef` 支持直接传入 `ProblemKey` 字符串流自动解析专属 `BEPD` 页超索引，兼容去尾 `\0` 字符串比对与 `{ParamName, ExpectedValue}` 嵌套判据对（零新增 DLL 导出符号）。
2. **两阶段条件启发筛选门控与引擎生命周期加固（`SolutionBootstrap.cpp`、`ServiceEngine.cpp`）**：
   - 实现 `BootstrapBranchFilterGateNode`：首次命中就绪多分支节点时复位其 `BEPD` 页 `AllowLoad=false`，以 `AllowDup=1` 投递 `FilterKey` 并深拷贝继承父节点 `DomainTree`，同时通过 `BsParkGatedNodeOnPendingChain` 将 `0x102`/`0x105` 父节点安全停靠回 `Pending` 链（`0x103`）；路由预热统一交由 PD 派单外的 `SandboxPrefetchRoutes` 执行；筛选落定后放行构建（无命中时按 `§3.18` 回退静态判据/首条防死锁），补齐 `BootstrapBuiltBlacklistForget`、`BootstrapSemWatchChain`（`Added2`/`Added3`）、`Addr = UINT_MAX` 初始化及 `SandboxResetQuestionMap` 中 `QFM_LazyNumber = 0` 同步复位。
3. **跨知识库专属筛选方案落地**：
   - `KRS/Calc_KRS/branch_filters.txt` + `KRS/Data/KRS_Solution/CalcRealCalcFilter{.lan,.pi}`（5 算符 `RealCalc` 动态选路）；
   - `KRS/Filter_KRS/branch_filters.txt`；
   - `KRS/CategoryService_KRS/branch_filters.txt` + `KRS/CategoryService_KRS/solutions/CategoryRouteFilter` / `CategoryRouteInScope` / `CategoryRouteOutOfScope` / `CategoryRouteCaller`（调用 `CategoryBoundaryCheck` 探测符号范畴归属后驱动 `FilterApplyAllowLoad` 选路）；所有筛选方案 `.pi` 的 `Login` 槽统一采用自命名 `String <VarName> Unlimited Login` 防键碰撞。

### 验证

```powershell
python -X utf8 tools/align_check.py                                                    # 0 WARN, exit 0
Push-Location x64\Release; .\Bootstrap_Base.exe filter; Pop-Location                   # FilterAllowLoad / BranchCandidateSelect / CandidateJudge 20/20 PASS
python -X utf8 tools/branch_filter_verify.py                                           # RealCalc(+ - * / % 无桩 19/11/60/3/3) + CategoryRouteFilter(111/222) + 新知识库动态阈值筛选(6/115) 9/9 PASS
python -X utf8 tools/sandbox_step_verify.py                                            # 4/4 suites PASS
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.default.json               # RESULT: PASS (2/2)
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8    # RESULT: PASS (63/63)
```


## 案例：知识库加载卸载生命周期解耦（8 核心库 + 8 调试库）与自举流图/语境机件加固（2026-12-17）

### 背景与架构落地

将动态知识库的加载、卸载、依赖图拓扑分析、Git 稀疏子目录 / 服务器双源本地化拉取、线性版本戳校验及新库发布锚点分配从系统内核知识库（`KRS/KRS_Base/65558.txt`）抽离为 **8 个核心生命周期种子知识库 + 8 个配套 `*_Debug_KRS` 调试知识库**：
- **内核种子边界**：`KRS/KRS_Base/65558.txt` 仅保留 **18 个静态种子库**（10 个基础引擎/筛选/范畴库 + 8 个生命周期核心库 `KBEntry_KRS` `0x570000`、`KBLoadFlow_KRS` `0x580000`、`KBDepend_KRS` `0x590000`、`KBComm_KRS` `0x5A0000`、`KBSync_KRS` `0x5B0000`、`KBVersion_KRS` `0x5C0000`、`KBPublish_KRS` `0x5D0000`、`KBUnloadFlow_KRS` `0x5E0000`）；其余 **86 个动态业务与调试知识库** 全部移入扩展名录 `KRS/Data/KB_Registry/kb_catalog.json`（总计 104 条名录 + `KRS_Base` = 105 库），运行期增删改同步绝不写盘污染 `KRS_Base/65558.txt`、`65537.txt`、`65539.txt`。
- **8 个配套调试库**：`KBEntry_Debug_KRS`..`KBPublish_Debug_KRS`（`0x710000..0x780000`）均位于扩展名录并登记至 `tools/dbg_cases.all.json`（全量扩展至 71 个声明式拆解案例）。

### 定位与根因链（系统集成中暴露的五项深层引擎隐患）

1. **`*_Debug_KRS` 全局 `BSDM` 同键遮蔽正式方案**：
   - `BootstrapReadInspireDictionariesFunction` / `BootstrapAttachInspireSolutionsFunction` 全库挂载时若把 `*_Debug_KRS` 归档的 `*_DbgReplace` 一并灌入全局 `BSDM`，模拟桩会在生产/E2E 模式下抢占正式子方案。
   - 修复：全局启发字典扫描显式跳过 `*_Debug_KRS`（调试桩仅由沙盒 `stubs` 路由按需注入），并新增 `BootstrapDetachInspireSolutions` 支持卸载时按归档 SI 区间干净摘除方案条目。
2. **问答流图 `OrderAdd` 尾指针断链与 `SolutionReplace` 前抢跑晋升**：
   - 嵌套子方案与分支筛选连续替换时，`BsTombstonePendingGuarded` 消费父占位后若其后继 `PANode` 在 `SolutionReplace` 重接四边界前即被 `BackPushQuestionFlowMap` 晋升入 `Pending`，会造成子图尚未落地后继已提前就绪；且 `FE[TailSlot]` 指向已摘除/断裂槽位时，`OrderAddQuestionFlowMapFunction` 直接往孤立尾槽追加会使新 `Untractable` 节点脱离 `FE[HeadSlot]` 主链（表现为 Step 12 停摆）。
   - 修复：墓碑态引入 `0x200u`（等待 `SolutionReplace` 完成位）门控 `BackPushQuestionFlowMap` 与 `SandboxBusinessLive`；重写 `OrderAddQuestionFlowMapFunction` 从 `FE[HeadSlot]` 实走可达链、幂等防重并自动修复断裂 `FE[TailSlot]`，`SandboxChainHeal` 同步回写 `FE[Tails[H]] = LastValidA`。
3. **`PDExecProbe` 误杀 `>= 16B` 字符串拷贝 + 嵌套工作区 `.git/config` 写限制**：
   - `Thread_Base.cpp::PDExecProbe` 原先将一切 `Dom.Size >= sizeof(Element)`（如 `"Epi_Questions_KRS\0"` `18B` 传给 `CopyElement(&UniversalSet, &UniversalSet)`）当作 `ElementOrder` 解引用槽位指针并报 `[PDP] stage=3` 拒绝执行；同时在主仓库子目录内执行 `git sparse-checkout` 会写嵌套 `.git/config` 并受 `core.autocrlf` 影响改变清单 SHA-256。
   - 修复：`PDExecProbe` 仅在 `Dom.Size % sizeof(Element) == 0 && DomSet != &UniversalSet` 时才按 `ElementOrder` 校验子元素；Git 稀疏检出工作目录移至 `%TEMP%\qa_kb_git_work_<PID>` 并强制 `-c core.autocrlf=false`。
4. **`.pi` 归档 `UInt 0/1` 编码成 1B `SuperIndex` `\x02/\x03` 覆写 `0xFF00` `Engine`/`ACM`**：
   - `ws.sol.archive` 归档 `.pi` 时，`UInt 0` 与 `UInt 1` 的 `SLPD_BaseInformation` 会编码为 1 字节 `\x02`（`SI=2=Engine`）与 `\x03`（`SI=3=ACM`），且 `SLPD_BIType == UInt_Type`（`Out.IsSI == false`）。`ServiceEngine.cpp::ReadCommonRowProbeCall` 原先仅在 `if (Out.IsSI)` 下检查 `KU == 1/2/3`，导致预热归档分支候选（如 `KBVersionUpdateHot`）时 `InitSandboxCommonVarsInner` 将 `"\x03"` 直接覆写进 `0xFF00[SI=3]` 摧毁 `ACM`（触发 `[EXP] wild-dom` -> `0xC0000005`）；同时 `InitSandboxCommonVarsInner` / `SeedSandboxLoginVarsInner` 在 `LoginElementEnvironmentSearcherFunction` 后未调 `SortElementEnvironmentSearcherFunction` 维护 `SuperIndexSubEES` 二分查找有序不变式。
   - 修复：`ReadCommonRowProbeCall` 与 `CollectSandboxLoginKeys` 对所有 `Size <= 4` 的键无条件检查 `SuperIndexToUInt == 1/2/3` 保留位；`0xFF00` 新键 `Login` 后立即 `Sort`；`BootstrapLoadInspireDictionaries` / `BootstrapBuildInspireSolution` / `BootstrapPostInspireQuestion` 增加 `ACM` 形状与 `QuestionFlowMap` 绑定一致性校验与原地自愈；归档方案 `.pi` 中的 `0/1` 常量统一采用 `String 0/1 Unlimited Common`（由 `LcReadUInt` 无损解析）。
5. **`Factory` 参数/语境字典浅共享源 `SLM` 叶子缓冲区导致释放悬空与 `Login->Common` 串改**：
   - `CopySolutionLanguageParameterDictionariesFunction` 与 `ContextDictionaries` 默认浅共享源 `SLM` 行内叶子 `KeySpace`；`BsBindTreeLeavesToParamDict` 与 `ReleaseSolutionFactoryFunction` 原地释放/改写这些叶子后，路由表与 `BSDM` 缓存的 `SLM` 参数键悬空且 `Login` 状态被篡改为 `Common`（变量面板出现 `0B` 空槽，且 `InfoSlot == BaseSlot` 存在双重释放隐患）。
   - 修复：在 `BootstrapBuildInspireSolution` 中新增 `BsOwnParameterDictionariesLeaves` 与 `BsOwnContextDictionariesLeaves`，使 `Factory` 独立深拷贝持有全部参数行与语境页叶子缓冲区，并在 `BsBindTreeLeavesToParamDict` 中先解绑同址 `InfoSlot` 再重分配 `BaseSlot`。

### 验证

```powershell
# 切记通过 Q_A.sln 构建（勿直编 Service_Base.vcxproj，否则 $(SolutionDir) 落入子目录）：
& $MSBuild Q_A.sln /t:Bootstrap_Base /t:Service_Base /p:Configuration=Release /p:Platform=x64 /m
& $MSBuild Q_A.sln /t:Bootstrap_Base /t:Service_Base /p:Configuration=Debug /p:Platform=x64 /m
python -X utf8 tools/align_check.py                                                    # 0 WARN
python -X utf8 tools/kb_lifecycle_e2e.py                                               # 6/6 E2E suites PASS (100%, 65558.txt=18 seeds, SHA unchanged)
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 12   # RESULT: PASS (71/71)
python -X utf8 tools/branch_filter_verify.py                                           # 9/9 PASS
python -X utf8 tools/sandbox_step_verify.py                                            # 4/4 PASS
# 守护进程在线核验：
python -X utf8 tools/kb_category_verify.py                                             # 105/105 CategoryInfo + 10/10 3-value verdicts PASS
python -X utf8 tools/kb_depend_verify.py                                               # 105/105 ConnInfo 0 missing, 0 mismatch
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"
```


## 案例：GitHub 远端知识库双轨发布（源码 + Release `.krs.zip`）与全链路实网同步踩坑（2026-12-17）

### 症状

1. **级联卸载崩溃**：对存在上游依赖的知识库（如 `Epi_Questions_KRS`）执行级联卸载时，`KBUnloadDrainRemainingDepsFunction` -> `LcReadStream` 在遍历到 15 字符知识库 ID（如 `"Epi_Gettier_KRS"` / `"Epi_Sources_KRS"` / `"CaseFixture_KRS"`）时触发 `0xC0000005` 访问违例；且折叠移除 86 个动态库散落 `<SI>.txt` 后前端 `check-all.js` 报 `superIndexCount` 跌落（`2850` vs `13097`）。
2. **Release 包 SHA-256 校验失配**：`KBGitTransferSingleKBFunction` 从 GitHub Releases 下载 `.krs.zip` 后报 `[KBComm] unpack fail: pkg sha mismatch`；目录清单 `manifestSha256` 在含中文文件名（`意向性对象手册.md`）时与 Python `hashlib.sha256` 结果不一致。
3. **无头发布与归档子方案常量/轮询预算异常**：无头守护进程内通过 `cmd.exe /d /s /c` 调 `kb_github_publisher.py` 因嵌套引号与缺失标准句柄返回 `exit=1`；单库发布全树 `git clone` 耗时 ~25s，导致 `sandbox.dbg.case` 在 `InFlight > 0` 期间 8 秒耗尽 160 轮提前返回；新发布的归档测试方案 `GitHubDemoCompute` 中 `ConstAddend UInt 1000 Unlimited Common` 计算 `1 + 1000` 得到 `1`。

### 根因

1. **`sizeof(Element) == 16` 裸流误判 + 前端仅计散落文件**：x64 下 `sizeof(Element) == 16`，`E_S_M` 的 `ElementOrderSetTest` 仅判断 `Ele.Size % 16 == 0`；任何 15 字符含结尾 `\0` 的裸 `Stream`（`16B`）或 31 字符裸流（`32B`）都会通过 `ElementOrderSetTest`，使 `LcArgAt` 把前 8 字节 ASCII 当作子 `Element.KeySpace` 指针解引用。同时 `kernel-adapter.js::listTxtUnits()` 与 `gen-offline-data.js` 原先只扫描 `<digits>.txt` 散落文件，未统计 `merged.txt` 合并记录。
2. **SHA-256 轮常量 `K[60]` 尾字节笔误 + ANSI 目录枚举**：`KBLifecycle_Base.cpp::Sha256Transform` 中 `K[60]` 误写为 `0x90beffafu`（FIPS 180-4 标准值为 `0x90befffau`）；且 `LcCollectRelativeFiles` 使用 `FindFirstFileA` 输出 CP936 GBK 字节参与清单拼接，与 UTF-8 规范路径不一致。
3. **归档 `.pi` 的 `UInt Common` 编码语义与 `InFlight` 空轮忙等**：`ws.sol.archive` 将子方案 `.pi` 中的 `UInt 1000 Unlimited Common` 编码为 2 字节 Bijective-256 `SuperIndex` 存入 `SLPD_BaseInformation`，而非 4 字节 `uint32_t` 值，运行期无顶层 `InitSandboxCommonVars` 代填时 `UIntAdd` 读作 `0`；此外 `ServiceSandboxStepFunction` 在 `InFlight > 0` 且无新派单时 6 个微滴答即早退，`sandbox.dbg.case` 紧接着无休眠循环调用会瞬间烧光轮次预算。

### 修复

1. **真 `ElementOrder` 存活探针与 `merged.txt` 计数对齐**：在 `KBLifecycle_Base.cpp` 中引入基于 `MemProbeLiveQuery(Child.KeySpace)` 的 `LcIsTrueElementOrder()` 统一保护 `LcArgAt` 与 `LcReleaseKnownOrder`；升级 `前端网页/app/server/kernel-adapter.js`（`listTxtUnits` / `getSuperIndex`）与 `前端网页/app/tools/gen-offline-data.js` 同时解析并按 `(dir, superIndex)` 去重统计 `merged.txt` 记录。
2. **双端 FIPS 180-4 SHA-256 与 `.krs.zip` Release 标准落地**：制定 `Doc/项目资料/知识库包与远端同步发布标准.md`，编写 `tools/kb_github_publisher.py` 将全部 86 个基线动态知识库源码推送至 `https://github.com/AnYuanHost/Q_A_KRS`（`src/<KBId>/` + `kb_catalog.remote.json`）并上传 86 个 `.krs.zip` 至 GitHub Release `kb-bundle-v1.0.0`；修正 C++ `K[60] = 0x90befffau`，改用 `FindFirstFileW` + `WideCharToMultiByte(CP_UTF8)` 计算 `manifestSha256`，支持 `curl.exe -fsSL --ssl-no-revoke` 下载校验 `.krs.zip` 及已映射插件 DLL 的 `.old_locked` 原子重命名热替换。
3. **无头直调稀疏发布、归档常量规范与 `InFlight` 步间让步**：`KBPublishExportToRegistryFunction` 废除 `cmd.exe /c` 包装，直调 `python -X utf8 "<PubScript>" --log-file "<PubLog>" publish-one ...`，`prepare_git_worktree` 对单库发布启用 `--filter=blob:none --no-checkout` 稀疏检出；`ServiceDaemon.cpp` 在 `sandbox.dbg.case` 的 `StepInFlight > 0 && Rounds > 120` 时 `Sleep(60)`（不影响 `Rounds <= 120` 的常规回归耗时）；归档子方案内整数字面量统一采用 `String <N> Unlimited Common` + `UIntFromStream` + `Login` 槽。

### 验证

```powershell
python -X utf8 tools/kb_github_live_verify.py                                          # 6/6 live GitHub + Release suites PASS (PureData/SolutionLib/PluginDll + GitHubSyncDemo_KRS v1.0.0->1001 & v1.1.0 hot-update->2002 + 65558 zero-mutation)
python -X utf8 tools/align_check.py                                                    # 0 WARN
python -X utf8 tools/kb_category_verify.py --disk-only                                 # 106/106 CategoryInfo persisted on disk
python -X utf8 tools/kb_lifecycle_e2e.py                                               # 6/6 offline & priority-inversion E2E PASS
python -X utf8 tools/kb_lifecycle_web_e2e.py                                           # Web <-> Node <-> Daemon lifecycle HTTP E2E PASS
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
```

## 案例：全内核四检索器映射概述自省、31+1 映射概述知识库构建与前端流图点击检视踩坑（2026-12-17）

### 症状

1. **`ESM_Lib_Manage` 枚举出 816 项而非 714 个 `Map`**：遍历 `ESM_Lib_Manage[0..1042]` 时仅按 `E.Size == sizeof(Map)` 过滤，结果把 `ActiveMapSet`、`ArraySet`、`BoolSet` 等 102 个 `Set` 全局实例一并误判为 `Map`；同时槽位 `1039..1042` 在 `ESM_Lib_NameOrder` 中只读出 9 字符截断串。
2. **隔离沙盒下 `map.overview.audit` 报 `brokenManualCount = 1013`**：`Service_Base.exe --daemon --sandbox` 复制到 `%TEMP%\qa_map_ov_audit_*` 运行时，`MoResolveWorkspaceRoot()` 命中沙盒内的 `\KRS\KRS_Base`，但沙盒临时目录内不含 `Doc\MD\`，导致磁盘手册存在性探测全败。
3. **前端映射概述浮层点击「阅读文档手册全文」抽屉高度塌缩为 0px & 旧手册 ```` ```C++ ```` 围栏反相**：在 `.mo-body`（`display: flex; flex-direction: column; overflow-y: auto`）内展开 `#mapov-manual-drawer`（带 `overflow: hidden`）时，仅出现一条 2px 金色细线而正文不可见；且 `CopyElement.md` 等早期手册中的 ```` ```C++ ```` 代码块围栏原文裸露，后续正文反而被包进 `<pre>`。
4. **全量知识库增至 138 库后沙盒重启偶发 `service engine prepare failed`（`0xC0000005` at `SolutionBootstrap.cpp:4662`）**：`dbg_case_run.py` 批次回收重启时，偶发在 `BootstrapLoadInspireDictionariesFunction` 遍历 `CoreKRSDictionaries` 阶段触发页边界读越界崩溃。

### 根因

1. **x64 下 `sizeof(Set) == sizeof(Map) == 24`**：`struct Set { Element SetParameter(16B); SetTestFunction(8B); }` 与 `struct Map { Set* Domain(8B); Set* Range(8B); MapFunction(8B); }` 字节大小完全相同；且 `ESM_Manage_Lib.cpp:4808` 初始化 `ESM_Lib_NameOrder[1039..1042]` 时复用 `UIntElement = 10` 未重赋字符串长度。
2. **沙盒工作目录与源码文档树分离**：临时测试沙盒仅复制二进制与最小 `KRS` 子集而未联接 `Doc\MD`。
3. **CSS Flexbox `overflow: hidden` 自动最小高度清零 + `doc-view.js` 围栏正则 `\w*` 不匹配 `+`**：Flex 列容器中，未设 `overflow: hidden` 的兄弟块 `min-height: auto` 不可压缩，唯独设了 `overflow: hidden` 且默认 `flex-shrink: 1` 的 `.mo-manual-drawer` 承担了全部溢出压缩量直接缩成 0px；同时 `doc-view.js:52` 的 `/^\s*```(\w*)\s*$/` 不匹配 `C++` 中的 `+`，导致开围栏被当作普通段落跳过、闭围栏 ```` ``` ```` 反被识别为开围栏。
4. **`SolutionBootstrap.cpp:4656` 将扁平 `CoreKRSD_Order` 页误作嵌套 `Entry` 二次 `GetEleOrder`**：`CoreKRSDictionaries` 每页 `Page = GetEleOrder(CoreKRSD_Order, midI / PageSize)` 是长度为 `PageSize * CoreKRSD_OrderSize`（`16 * 7 = 112`）的**扁平** `ElementOrder`。旧代码先取 `Entry = GetEleOrder(Page, (midI % PageSize) * 7)`（实为第 0 槽 3 字节 `CoreKRSD_SuperIndex` 叶子），随后调用 `GetEleOrder(Entry, CoreKRSD_Context)` 与 `GetEleOrder(Entry, CoreKRSD_BaseInformation)`，将 3 字节 `char[3]` 堆缓冲区当作 `Element*` 数组越界读取 `[16..63]` 字节；当 138 个知识库中有任意 3 字节分配紧邻未映射页边界（`0x...000`）时即触发 `0xC0000005`。

### 修复

1. **精确 `Set` 槽位表 + 运行时内存布局双保险区分**：在 `MapOverview_Base.cpp` 中结合 `ESM_Manage_Lib.cpp` 全部 102 个 `SetSize` 槽位有序二分表与运行时特征 `(uintptr_t)AsMap->Domain <= 0xFFFFu && AsMap->MapActive != nullptr` 精确分离 102 个 `Set`（注入 `Set* -> 集合名` 反查字典）与 714 个 `Map`（含槽位 `143` `EmptyMap` 及 `1039..1042` 完整符号名补偿），使四检索器并集精确收敛为 **1,013** 个 `Map`。
2. **文档根多级回退与沙盒目录联接**：`MoResolveDocMdRoot()` 增加 `GetModuleFileNameA` 相对路径回退，`tools/map_overview_tool.py` 临时沙盒通过 `mklink /J` 零拷贝挂载 `Doc\MD` 并在 `finally` 中安全 `os.rmdir` 解挂；`MapOverviewQueryImpl` 实时查询 `KBLifecycleListCatalogImpl` 同步 `overviewKBMounted` 挂载态。
3. **Flexbox `flex-shrink: 0` 与 `doc-view.js` 语言标识正则升级**：为 `.mo-body > *` 与 `.mo-manual-drawer` 显式声明 `flex-shrink: 0`，并将 `doc-view.js` 代码围栏正则升级为 `/^\s*```([^\s`]*)\s*$/`，同时同步 `tools/dbg_cases.all.json` 与 `前端网页/app/server/data/dbg_cases.all.json` 双端镜像。
4. **`BootstrapLoadInspireDictionariesFunction` 修正为扁平页基址寻址与边界保护**：与 `CoreKRS_Manager.cpp` / `Dictionaries_CMD.cpp` 对齐，改为 `BaseSlot = (midI % PageSize) * CoreKRSD_OrderSize`，通过 `GetEleOrder(Page, BaseSlot + CoreKRSD_Context)` 与 `GetEleOrder(Page, BaseSlot + CoreKRSD_BaseInformation)` 安全读取，并增加 `midI / PageSize < PageCount` 与 `BaseSlot + CoreKRSD_OrderSize <= GetEleOrderSize(Page)` 边界校验。

### 验证

```powershell
python -X utf8 tools/map_overview_tool.py build-all                                    # 1013 maps -> MapOverview_KRS + 30 *_MapOverview_KRS + MapOverview_Debug_KRS, audit ok=1
python -X utf8 tools/map_overview_verify.py --live --http http://127.0.0.1:3789        # 3/3 suites PASS (disk triads + live 4-searcher/dynamic mount + HTTP API)
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 12   # 73/73 PASS (incl. mapov_lookup_split & mapov_maintain_split)
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
```

## 案例：解决方案概述体系构建（`SolutionOverview_KRS`）与中文路径 / 路由遮蔽踩坑（2026-12-17）

### 症状

1. **`solution.overview.audit` 中 438 套脚本 `coveredScriptOnDisk=438`，但 `coveredManualOnDisk=0`（`brokenManualCount=438`）**：所有指向 `KRS/<KB>/意向性对象手册.md` 的手册路径在 C++ `SoRelPathExists` 中均判定为文件不存在，而纯 ASCII 的 `.lan` 路径全部通过。
2. **首次 `SoHasNonEmptyPreGraph` 将空前置图 `{ \n }` 误判为非空**：导致 `countMatchManager` 被统计为全量 `438` 而未剔除源头空前图方案。
3. **`MapOverview` 重建时的 `anchorUid` 顺延风险 & `server.js` `/solutions/*` 子路由遮蔽风险**：`map_overview_tool.py` 原按 `max(old_entries.anchorUid) + 1` 动态重算 `MapOverview_KRS` 的 `anchorUid`（一旦名录中存在 `68132+` 的新库就会把 `68100..68131` 整体后移）；且 `server.js` 中 `if (rest[0] === 'solutions')` 通配分支位于子路由之后，任何新增的 `solutions/overview` 若写在其后会被直接吞掉返回全量方案列表。

### 根因

1. **Windows 窄字符 `GetFileAttributesA` 使用活动代码页（CP936）而非 UTF-8**：`merged.txt` 中持久化的路径为 UTF-8 字节序列（含 `意向性对象手册.md`），直接传给 `GetFileAttributesA` 会按 GBK 解码导致查盘必败（此前 `Doc/MD/Lib_Introduce/.../*.md` 恰为纯 ASCII 文件名故未暴露）。
2. **`.lan` 空前置图存在 `{ - }` 与 `{ \n }` 两种合法写法**：按行扫描首个非注释字符若未识别 `{` 与 `}` 闭合边界，会把 `{` 本身当成前置图首行内容。
3. **增量构建幂等性与路由优先级**：多构建脚本共享 `kb_catalog.json` 时，已有 `kbId` 必须复用既定 `anchorUid`；手写分段路由表中宽泛前缀 `rest[0] === 'solutions'` 必须殿后。

### 修复

1. **UTF-8 宽字符探盘**：在 `SolutionOverview_Base.cpp` 中封装 `SoUtf8FileExists`（`MultiByteToWideChar(CP_UTF8, ...)` + `GetFileAttributesW`），使含中文路径在主工作区、隔离沙盒与 `dist` 包内 100% 精确命中。
2. **精确解析首个 `{ ... }` 图块与 `FilterApplyAllowLoad` 特征**：在 `SoInspectLanFile` 中跟踪 `GraphIdx == 0` 花括号区间内是否存在非 `-` 语句行，并同步识别 `FilterApplyAllowLoad` 归入 `BranchFilterRegistry`。
3. **锚点 UID 固定化、路由前置与画布按钮防重叠拓宽**：在 `map_overview_tool.py` 与 `solution_overview_tool.py` 中优先复用 `kb_catalog.json` 已登记 `anchorUid`（固定 `MapOverview` 为 `68100..68131`、`SolutionOverview` 为 `68132..68133`）；在 `server.js` 中将 `solutions/overview`、`solutions/registries`、`solutions/overviews` 置于 `rest[0] === 'solutions'` 之前；在 `flow-draw.js` 与 `solution-overview.js` 中同步拓宽节点 `nodeSize` 与方案框 `minTitleW`，将标签中心左移并在右侧绘制独立热区的 **`[概述]`** 胶囊按钮。

### 验证

```powershell
python -X utf8 tools/map_overview_tool.py build-all                                    # 1018/1018 maps covered (incl. 5 new SolutionOverview* maps), audit ok=1
python -X utf8 tools/solution_overview_tool.py build-all                               # 438/438 solutions covered in SolutionOverview_KRS (0x7B0000), audit ok=1
python -X utf8 tools/solution_overview_verify.py --live --http http://127.0.0.1:3789   # 3/3 suites PASS
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 12   # 75/75 PASS (incl. solov_lookup_split & solov_maintain_split)
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
```

## 案例：启动脚本执行期内核初始化缓慢、需反复探活等待的根因链与分阶段异步加速（2026-12-17）

### 症状

1. 执行 `scripts\start-all.cmd`（尤其在挂载 140 个知识库的完整环境或冷磁盘下）时，`verify-conn` 连续多次打印 `[verify] kernelAlive=false (daemon 存活但未应答（内核初始化中或忙）...)`，需轮询等待多轮才能连通打开页面。
2. 实测 140 库环境下 `Service_Base.exe --daemon` 从启动到首次响应 `service.ping` 耗时 `7.57s`（冷盘叠加并发争用时可达 `15~30s`），其中仅 `[init] load-dict...` 阶段即阻塞主线程 `6.10s+`。

### 根因

1. **`EES` 全局 `SISOrder` 与各语境 `SuperIndexSubEES` 在逐对象 `Login` 时触发 $O(N^2)$ 冒泡扫描**：
   - `LoginEES_SISFunction`（`ESM_Manage/h.cpp/EES_Base.cpp`）每登录 1 个对象就调用一次 `SortEES_SISFunction` 对全局 `SISOrder`（跨 140 库共 `33,039` 个对象）做全表冒泡扫描，尽管 `NextEES_SISFunction` 生成的内部超索引天然严格单调递增，仍累计执行约 **5.46 亿次** `SuperIndexGreater` 比较；
   - `LoginSuperIndexSubEESFunction`（`SubEES_SuperIndex.cpp`）每对象追加后同样调用全表冒泡，且 `CoreKRSMountKRSMerged`、`ServiceEnginePrepareFunction` 反复调用 `SortElementEnvironmentSearcherFunction` 对全部 140 个子检索器重跑排序；同时 `CoreKRSReadMergedFile` 使用 `PushElementOrderFunction` 逐条重分配拷贝（$O(M^2)$）。
2. **主线程在进入 `ServiceRequestNext` 循环前同步阻塞挂载全部 120 个非种子动态知识库与服务引擎预备**：`ServiceDaemonMain` 必须等全部 140 库、插件宿主挂接与 `ServiceEnginePrepare` 全部跑完才开始认领 `service.ping`。
3. **启动期沙盒预热与冷停机空等叠加争用**：`stop-all.ps1` 在无存量进程时仍固定空等 `2.0s` 防重拉窗口；`start-all.ps1` 串行等待内核进程与 Web 端口；Web 服务启动后 `400ms` 即触发 `sandbox` 插件 `warmAll()`（并发复制布局并额外拉起 2 个沙盒 `Service_Base.exe`），在门禁探活窗口内制造严重磁盘与 CPU 争用。

### 修复

1. **消除挂载排序与合并读盘的二次复杂度**：
   - `LoginEES_SISFunction` 在 `LazySize == 0` 且新追加项大于前驱时走 $O(1)$ 有序快路径跳过全表 `SortEES_SIS`；
   - `SubEES_SuperIndex.cpp` 维护 `KRSWriteMutex` 保护的已排序洁净集 `gCleanSortedSuperIndexSubEES`，有序前缀下新项走单趟反向插入（升序输入下 $O(1)$），`SortSuperIndexSubEESFunction` 对洁净实例 $O(1)$ 直接返回，并在 `Logout/PutInformation/Defragment/Retain/Release` 时精准失效；
   - `CoreKRSReadMergedFile` 改为先收集裸槽位数组再一次性 `UIntNewElementOrderFunction` 分配装填。
2. **内核分阶段启动（种子库先行监听 + 非种子库与引擎后台渐进加载）**：
   - `Dictionaries_CMD` 新增 `CoreKRSSetDeferNonSeedCatalogMount(true)` 与 `CoreKRSMountDeferredCatalogEntries`；
   - `ServiceDaemonMain` 主线程仅同步装载 `KRS_Base` + 19 个核心种子库（实测仅 `0.34s`）即刻进入 `ServiceRequestNext` 循环，对 `service.ping` / `service.echo` 零等待瞬时响应；
   - 后台 `DeferredBootThread` 按库粒度加锁挂载 120 个非种子动态库（批间 `SwitchToThread()` 让步）并完成 `ZeroPolling/SubAgent` 宿主挂接、`UiRenderInject` 与 `ServiceEnginePrepare`，其余重业务 `op` 通过 `DeferredBootDoneEvent` 就绪屏障同步，兼顾瞬时探活与零竞态一致性。
3. **启动脚本与预热去争用**：`Stop-QAKernel` 无存量进程时零等待返回；`start-all.ps1` 并行拉起内核与 Web 窗口并加密探活轮询；`sandbox/main.js` 首次 `warmAll()` 延后至 `6.5s`、`server.js` `kbase.list` 预热延后至 `4.5s`，彻底避开启动门禁窗口。

### 验证

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File dist\Show\scripts\start-all.ps1 -NoBrowser
# 期望：verify-conn 首次探活即 PASS（0 次 kernelAlive=false 重试），总耗时 ~1.5-2.2s；后台 140 库与引擎 ~3.3s 内全部就绪
powershell -NoProfile -ExecutionPolicy Bypass -File dist\Show\scripts\stop-all.ps1
```

## 案例：多层菱形跨层跳边知识库网络（Q_A_KRS）的顶层拉取级联加载、底层逆拓扑级联卸载与热升级恢复（2026-12-18）

### 症状

1. **纯净环境通过问答流图（`KBTargetSpecifyAndLoad` -> `KBLoadRequest`）仅请求加载顶层知识库（`L3`）时，中间层未本地化依赖库被静默跳过挂载**：单库或两层（1 个未挂载前置库 + 1 个目标库）场景一切正常，但在 4 层 5 库网络中，`Ord[1 .. size-2]` 的中间层知识库在首次拉取前 `IsLocalized == false`，未被自动拉取即直接进入目标库装载，导致跨层调用失败。
2. **底层库热版本升级（`KBVersionCheckAndUpdate` / `kb.version.check(applyUpdate=true)`）在存在已挂载上层依赖网络时，级联卸载上层依赖后仅重装了底层目标库自身**：上层依赖库在热更新完成后保持未挂载状态，且 `kb.lifecycle.unload` 响应缺少实际级联卸载的逆拓扑知识库序列（`unloadedKBs`）。
3. **跨库 4 层串联问答方案（`L3 -> L2-Right + L2-Left -> L1 -> L0`）编写隐患**：若多个 `.pi` 方案复用同名 `Login` 槽位字面量或单库混放多个抢占同一问题形态的归档方案，容易在连续跨层派发时产生语境字面量或匹配碰撞。

### 根因

1. **`KBDependStepMore.lan` 与 `KBDependDrainMidPrereqsFunction` 的职责边界缺口**：问答脚本 `KBDependStepMore.lan` 仅对拓扑计划首项 `Ord[0]` 显式抛出 `KBLoadOnly`（含未本地化拉取），尾项 `Ord.back()` 由 `KBDependStepTail.lan` 抛出 `KBLoadOnly`，而中间项 `Ord[1 .. size-2]` 交由 `KBDependDrainMidPrereqsFunction` 批量排空；后者原先写成 `if (E.IsLocalized && !E.IsMounted)`，遗漏了对 `!E.IsLocalized` 中间依赖库先调用 `KBLifecycleHostSyncPullImpl` 拉取落盘的分支。
2. **级联热更新缺少逆拓扑卸载列表暂存与正拓扑回挂闭环**：`KBUnloadFirstDependentFunction` / `KBUnloadDrainRemainingDepsFunction` 按叶子优先逆拓扑顺序卸载全部传递反向依赖后，未将本次级联卸载的上层库列表传递给后续的 `KBVersionSyncLocalStampFunction`（问答流路径）与 `KBLifecycleHostVersionCheckImpl`（宿主门面路径）做正向拓扑恢复挂载。

### 修复

1. **补齐中间层依赖自动拉取**：在 `Service_Base/h.cpp/KBLifecycle_Base.cpp` 的 `KBDependDrainMidPrereqsFunction` 中，对 `!E.IsLocalized` 的中间拓扑节点先执行 `KBLifecycleHostSyncPullImpl(State, Plan.Order[i], "")` 拉取解包，再调用 `KBLifecycleMountSingleEntry` 挂载并推进 `Plan.Cursor`。
2. **逆拓扑级联卸载轨迹记录与底层热升级全网自动回挂**：
   - 在 `KBHostUnloadResult` 与 `kb.lifecycle.unload` JSON 响应中新增 `UnloadedKBs` / `unloadedKBs`（严格按叶子优先逆拓扑顺序记录所有被卸载的上层依赖库与目标库）；
   - 在 `KBLifecycle_Base.cpp` 中记录级联卸载的上层依赖序列（`gLcLastCascadeDependents` / `gLcPendingHotRestoreDependents`），当 `KBVersionUpdateHot.lan` 或 `KBLifecycleHostVersionCheckImpl(applyUpdate=true)` 完成底层库拉取与重挂载后，按正拓扑逆序自动重挂载全部受影响的上层依赖库。
3. **发布锚点依赖同步与五库多层菱形+跨层跳边实测套件**：
   - `KBPublishAllocOrBumpAnchorFunction` 在新建与版本递增发布时自动将 `dependKBIds` 解析同步为整数 `AnchorUid` 依赖边；
   - 在 `tools/kb_github_live_verify.py` 构建 4 层 5 库 7 跨库依赖边网络（`GitHubSyncDemo_KRS` `L0` ← `GitHubNetHub_KRS` `L1` ← `GitHubNetLeft_KRS` `L2-Left` / `GitHubNetRight_KRS` `L2-Right`[含 `L2→L0` 跳边] ← `GitHubNetTop_KRS` `L3-Top`[含三扇入与 `L3→L1` 跳边]），每个 `.pi` 使用全局唯一 `Login` 槽名（`Slot_<Var>_<Stem>`），直连 GitHub `AnYuanHost/Q_A_KRS`（禁用本地 `server` 回退）实测全链路。

### 验证

```powershell
python -X utf8 tools\kb_github_live_verify.py
# 期望：7 大套件 100% PASS（远端发布 5 库 -> 纯净环境仅加载顶层 GitHubNetTop_KRS 自动拉取挂载全网 5 库并算出 55321 -> 非级联卸载 409 拦截 -> 中层局部级联卸载与增量恢复 -> 底层全网逆拓扑级联卸载 -> 底层 v1.4.0 热升级自动级联重挂全网算出 56322 -> KRS_Base 零字节变更）
```

## 案例：前端系统调试解决方案群可视化、逐轮轨迹回放与 `DebugSuite_KRS` 构建排障（2026-12-18）

### 症状

1. **前端系统调试点击「断言快跑」或「批量检验本库」后中央流图画布空白，且原批量检验误报 `0/N PASS`**：
   - `sandbox.dbg.case` 原先在循环调用 `ServiceSandboxStepFunction(SD, SO)` 时直接丢弃 `SO[6]`（`qflow` 流图包），导致闭环快跑后无流图可画、亦无逐轮演进轨迹可回看；
   - 前端 `doBatchRun` 误判 `Number(p.code) === 1`（内核原响应只有 `p.ok` 布尔字段而无 `code`），且对有界循环桩命中收敛（`expectSeen=true, finished=false`，如 `UiFrame` 帧循环）判定为失败，同时 `stubReports` 读取 `sr.taskKey` 与内核打包键 `sr.name` 失配。
2. **「真/桩对比」展开真实子方案（如 `RealCalc → CalcIntAdd`）后，紧随其后的其他调试案例偶发 160 轮超时未收敛**：
   - `CalcIntAdd` 末端包含长轮询阻塞型 UI 表单节点 `CalcResultForm`（等待前端表单回执上限 60 秒）；若在「全真展开」时一并放开末端 UI 表单节点而不回收沙盒，残留的 60 秒阻塞工作线程会占用 `KRSPollingDrivenZero` 线程池并拖慢后续案例。
3. **沙盒直接投递 `*Source` 方案（`dbg_case_run.py`）与解决方案概述字符串字段切分陷阱**：
   - `sandbox.dbg.case` 直接按 `name=stem` 注册投递，故被直接投递的 `*Source.lan` 图 1 不可为空（须声明 `<Name>Source ( DummyIn ) OutSlot Pending` 并在图 2 抛出真实父方案 `Untractable`）；
   - `solution-overviews.json` 中的 `atomicMaps` / `subSolutions` 为 `|` 分隔字符串而非数组，Python 侧直接 `list(ov.get("atomicMaps"))` 会按单字符拆碎。

### 修复

1. **构建 `DebugSuite_KRS`（`0xA20000`）与 `DebugSuite_Debug_KRS`（`0xA30000`）**：
   - 按三层意向性网络组织全平台 **28 个专属调试知识库 ↔ 76 个调试解决方案群（自动穿透 `*Source` 包装并聚合 `RealCalc` 等同父问题多分支群）↔ 77 条父子拆分检验案例**，跨库锚定 `SolutionOverview_KRS` 与 `SandboxDebug_KRS`，并注册 `DebugSuiteDebugSim` 自回归检验。
2. **增强内核 `sandbox.dbg.case`（`ServiceDaemon.cpp`）**：
   - 支持 `refs` 未打桩真实子方案路由预注册、顶层 `code: 1`、`stubReports[*].taskKey`、末轮零拷贝 `qflow` 以及 `captureFrames=1` 逐轮帧快照序列 `frames`（含每轮 `qflow`、`vars`、`lastGoodVars`、`simTrace`）。
3. **升级前端系统调试工作台（`sys-debug.js` + `sandbox/main.js`）**：
   - 新增可折叠「解决方案群全景导航（28库·76群·77例）」、画布顶部「逐轮轨迹回放滑块（原地更新 DOM 保持拖动焦点）」、批量检验行点击即时回放流图，以及「真/桩对比」底层阻塞表单汇点防挂死保护与未收敛自动沙盒进程回收；同时在 `syncSolutionSources` 中自动增量同步 `kb_catalog.json` 与新增知识库目录联接。

### 验证

```powershell
python -X utf8 tools\debug_suite_tool.py build-all
python -X utf8 tools\dbg_case_run.py --case tools\dbg_cases.all.json --batch-size 12   # 77/77 PASS
node "前端网页/app/tools/gen-offline-data.js"
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
```

## 案例：`dist/Show` 打开系统调试报 `"插件不存在：sandbox"`（`robocopy /XD` 裸名误删同名插件目录，2026-12-18）

### 症状

- 开发树与 `Q_A_Service_W6.*` 包打开「系统调试」正常，但在全景展示包 `dist\Show` 中进入系统调试时报错：`sandbox ensure → fail: "插件不存在：sandbox"`。

### 根因

- `tools/package-show.ps1` 在遍历 `foreach ($d in 'server','web','plugins','data','docs')` 调用 `robocopy` 时，为排除运行时沙盒工作目录 `webapp/app/data/sandbox`，向 `/XD` 同时传入了完整路径 `"$AppSrc\data\sandbox"` 与裸目录名 `'sandbox'`。
- `robocopy /XD <裸名>` 会在任意子树层级按目录基名无差别匹配排除，导致当 `$d == 'plugins'` 时，同名的核心工作台插件目录 `webapp/app/plugins/sandbox` 也被一并跳过（24 个插件仅拷入 23 个）。

### 修复与门禁

- 在 `tools/package-show.ps1` 中仅当 `$d -eq 'data'` 时才向 `/XD` 追加 `'sandbox'`，并在打包末尾门禁中强制校验 `plugins\sandbox\main.js`、`plugins\sandbox\plugin.json` 的 MD5 一致性及 `webapp\app\plugins` 子目录总数（`24 == 24`）；同时在 `plugins/sandbox/main.js` 的 `copyLayoutAsync` 中补齐沙盒副本 `Doc` 目录联接与随附 VC++ 运行库拷贝。

## 案例：解决方案群「运行本群」多问题抛出与子图替换求解的同画布堆叠流图编排（2026-12-18）

### 问题与布局要点

- 原先点击「运行本群」走后台静默批处理，结束时仅在画布展示最后一条案例终态；若直接把 $K$ 个案例派生的 $2K+1$ 条链塞入 `FlowDraw` 默认 `dir='tb'`，链带会沿 X 轴无界递增成 11+ 列超宽阶梯图，缩放后难以辨认，且总控节点名（如 `抛问题 #1: RealCalc → RealCalcToIntAdd`）点击时无法直接命中概述字典。
- **修复配方**：
  1. **`stackRootChildren` 纵向子树堆叠布局（`flow-draw.js`）**：保持 `graphs[0]`（「群测试总控链」）居中排布在第 0 列，将每个 `抛问题 #m` 锚点派生的完整子树（被测父/分支方案链 → `*_DbgReplace` 替换桩子链）在右侧固定列带内纵向依次堆叠（`curY = Math.max(curY + gapY, subMaxY + gapY + 34)`），兼顾多桩扇出锚点对齐与紧凑视口比例。
  2. **三阶段因果流图实况帧编排（`sys-debug.js`）**：点击 `▶ 运行本群` 自动收起上方导航面板将主视野交给 `#sysdbg-canvas`，依次生成并播放「① 抛出问题（点亮 `untractable` 星标节点）→ ② 匹配父/分支方案与子图替换求解（`noCloneHead` 横向紫色派生边 + `suppressJoin` 抑制未完成回流）→ ③ 问题收敛回流（挂上青色 `join` 汇聚边触发下一问题）」全景帧序列，支持随时暂停、拖动时间轴或一键重播全群过程，并在节点上携带 `overviewTarget`（`map-overview-ui.js` 优先解析）保证总控抛问题节点点击直达对应方案概述。

## 案例：演示案例知识库体系（`DemoCase_KRS` + 29 个绑定 `<Domain>_Demo_KRS`）构建与演示职能迁移踩坑（2026-12-18）

### 症状

1. **演示解决方案 `.pi` 将多个步骤的 `Login` 参数声明为数值字面量（如 `S1_A UInt 0 Unlimited Login`、`S1_B UInt 1 Unlimited Login`）后，子方案（如 `SyllogismStage2`、`ParadigmCaseAnnounce`）常量 `Zero UInt 0` / `One UInt 1` 被动态改写，导致断言失真**。
2. **4 字节 `UInt` 运算结果恰落在 `48..57`（如 `6 * 8 = 48`、`51`）时，`DemoSolveVerify` 读出 `0` / `3` 而误判失败**。
3. **`UiAppRun_Demo` / `UiFrame_SuiteDemo` 在沙盒内核执行到 `ImGuiEnd -> RunWinEnd` 时报 `[MF] bad-free kind=FOREIGN` 并停滞在 `wait` 态**。
4. **独立沙盒验证 `90/90 PASS`，但在 Web 工作台存量 `sandbox/dbg` 物理沙盒中运行 `RealCalc_Demo` 却仅跑 18 轮（`6 链`、`0/5 PASS`），且单步横幅的 `[👣 步进一轮]` 按钮在步进返回后一直处于 `disabled` 状态**。

### 根因

1. **`.pi` 键即值自指语义碰撞**：`Unlimited` 参数以第 3 列 `BaseInformation` 作为 `0xFF00` 共享语境检索键；将可写 `Login` 参数写成 `UInt 0` / `UInt 1` 会与子方案只读 `Common` 常量共享同一底层元素。
2. **`SvcReadElemAsUInt` 的 `Asc3` 分支误判二进制小整数**：4 字节小端 `UInt 48`（`0x30 0x00 0x00 0x00`）首字节恰为 ASCII `'0'`、后 3 字节为 `\0`，旧 `Asc3` 分支仅检查“首字节是数字且末尾含 `\0`”，把 `48..57` 误当作单字符字符串 `"0".."9"` 解析成了 `0..9`。
3. **跨 DLL CRT 堆释放冲突**：`UiAppRun.pi` 中 `RunWinEnd` 初始为 14 字节自名 `String` 占位槽；`SvcUmsFwd_ImGuiEnd` 原直接把 `Service_Base` 堆分配的 `Range` 转发给 `ImGuiCore_Base.dll`，后者 `PutBool` 发现 `Size != 1` 时跨 DLL 调用 `ReleaseElementFunction` 触发异堆释放保护失败。
4. **存量物理沙盒漏同步 `branch_filters.txt` + `collectMultiRefs` 误收空前图源头脚本 + `doStep` 渲染时序反置**：
   - 存量 `前端网页/app/data/sandbox/dbg/KRS/Calc_KRS` 为早期物理拷贝目录，`syncSolutionSources` 未增量同步后补的 `branch_filters.txt`，导致 `BootstrapBranchFilterScanAllKRS` 未登记 `RealCalc` 多分支筛选路由；同时 `collectMultiRefs` 若把图 1 为空的源头脚本 `RealCalc.lan` 加入 `refs`，也会覆盖 `RealCalc -> RealCalcToIntAdd..Mod` 候选集；
   - `sys-debug.js` 的 `doStep()` 在 `try` 块末尾 `st.stepping === true` 时调用 `renderAll()`，随后在 `finally` 中才将 `st.stepping = false` 且未重绘横幅，导致横幅按钮永久残留 `disabled`。

### 修复

1. **自名 `String Login` 槽位 + `DemoThrowPrepare` 原语动态播种**：所有 `<GroupStem>_Demo.pi` / `<Domain>_SuiteDemo.pi` 的可写步骤槽统一声明为全局唯一自名 `String` 槽（`S{k}_{Param} String S{k}_{Param} Unlimited Login`），由 `DemoThrowPrepare` 在每步抛问题前按 `args:` / `siuint:` / `sistr:` / `stubs:` 动态写入 EES 并自动重排索引；同时在 `InDemoSession` 期间跳过中途 `DefragmentQuestionFlowMapFunction` 防止活跃节点重编号。
2. **收紧 `Asc3` 判据与跨 DLL `Bool` 槽预归一化**：`SvcReadElemAsUInt` 要求 `Asc3` 必须为“连续 3 位 ASCII 数字 + 末尾 `\0`”，并兼容 `2 * sizeof(Element)` 复合 `EmptySlot`；在 `SvcUmsFwd_ImGuiDestroy/IsValid/NewFrame/Render/Begin/End` 入口统一调用 `SvcEnsureLocalBoolRange(R)` 在 `Service_Base` 本地堆预归一化为 1 字节 `Bool`。
3. **补齐沙盒增量同步与前端真实流图直连重构**：
   - 构建基础 `DemoCase_KRS`（`0xA40000`）、`DemoCase_Debug_KRS`（`0xA50000`）、`DemoCase_MapOverview_KRS`（`0xA60000`）及 **29 个绑定 `<Domain>_Demo_KRS`（`0xA70000..0xC30000`，共 90 套真实归档演示解决方案、126 步抛问题）**；
   - 彻底移除前端 `buildGroupCompositeQFlow` 虚拟拼图，完全交由各知识库绑定的 `<Domain>_Demo_KRS` 在内核执行并回放真实 `qflow` 与 `demoTrace`；
   - 在 `sandbox/main.js` 中补齐存量物理沙盒 `branch_filters.txt` 与全库 `solutions/` 增量同步，并在 `collectMultiRefs` 中跳过图 1 为空的源头脚本；在 `sys-debug.js` 中清空非当前演示方案自带的静态桩并在 `renderAll()` 前复位 `st.stepping = false`。

### 验证

```powershell
python -X utf8 tools\demo_case_tool.py build-all
python -X utf8 tools\demo_case_tool.py verify-run                                      # 90/90 Demo Solutions PASS across 29 <Domain>_Demo_KRS
python -X utf8 tools\map_overview_tool.py audit                                        # 1025/1025 maps covered
python -X utf8 tools\solution_overview_tool.py audit                                   # 548/548 solutions covered
python -X utf8 tools\dbg_case_run.py --case tools\dbg_cases.all.json --batch-size 12   # 79/79 PASS
node "前端网页/app/tools/check-all.js"                                                 # 11 PASS / 0 FAIL
```

## 案例：演示与单步抛节点过程中问答流图强制刷新居中的视口保持与焦点锚定修复（2026-12-18）

### 症状

- 在系统调试（演示回放、单步演示、时间轴拖动）或脚本调试步进过程中，用户平移并放大画布关注某一局部节点后，随着后续轮次不断抛出新问题节点与派生子链，画布每轮均强制缩小并重新居中，导致用户被迫反复手动重新定位；此外，折叠/展开侧栏或上方子树纵向展开时，下方被关注的节点也会发生屏幕位置跳变。

### 根因

1. **`sys-debug.js` 按节点/链/替换边计数变化强制触发 `refit`**：`draw()` 中 `const refit = !!st._refit || sig !== st._flowSig` 将 `graphs.length`、`nodes.length`、`repN` 编入签名，每抛出一个新节点或派生链即触发 `FlowDraw` 的 `fitView` 覆盖 `view.scale / tx / ty`；且 `autoStack`（`stackRootChildren`）原先在 `links.length >= 2` 时才从 `false` 翻转为 `true`，导致主链中途切换排版公式。
2. **上方子树展开推挤世界坐标 + 侧栏折叠触发 `st._refit = true` + `ide-panels.js` 波次越界强拉回中**：`stackRootChildren` 模式下上方问题派生多层子树会令下方既有节点的 `y` 世界坐标顺移；侧栏折叠回调显式置 `st._refit = true`；脚本调试 `renderDbgFlow` 在当前波次离开局部放大视口时强行覆写 `view.tx / ty`。

### 修复

1. **移除拓扑增长自动 `refit` 并统一 `isDemoRootChain` 首帧布局**：仅在切换全新演示/调试目标的首帧（快跑模式按末帧 `FlowDraw.computeBbox` 一次性预适配画幅，单步模式首帧左偏预留右侧派生空间）或用户显式点击 **`🎯 复位视角`**（`FlowDraw.resetView`）/ 双击画布空白处时执行 `fitView`。
2. **焦点锚定稳定化与容器尺寸增量补偿（`flow-draw.js`）**：非 `refit` 重绘时，若视口宽高变化则按 `(Δvw/2, Δvh/2)` 平移保持视口中心不动；同时查找离当前视口中心最近的持久既有节点（`prevPos ∩ lay.pos`），按其世界坐标位移 `(pNew - pOld) * scale` 反向补偿 `view.tx / ty`（同步修正 `activeDrag`），并移除 `ide-panels.js` 的波次强拉回中与 `app.js` 内核快照持续刷新时的 `<canvas>` 销毁重建。

## 案例：系统调试串行链中上方问题尚在启发、下方节点已显示完成/子链错挂首节点的四重根因与修复（2026-12-18）

### 症状

- 在系统调试工作区演示 `计算调试知识库`（`Calc_Debug_KRS` ↔ `Calc_Demo_KRS` 的 `Calc_SuiteDemo`、`RealCalc_Demo`、`CalcCompute_Demo` 等串行方案）时，流图中出现“串行链上一部分的问题还在启发（`★需启发`），下面的节点却已经显示执行完成（`已完成`）”以及后续步骤派生的活跃子链反复挂到顶部第 1 步问题上的现象。

### 根因（非并行任务被误渲染为串行，而是快照存活体检、捕获门控与跨链归属四处缺陷叠加）

1. **`InspectQFlowNodeTouch` 误将 16B/32B 字符串槽位当作 `ElementOrder` 解引用触发 AV（主因，`Service_Base/h.cpp/Service.cpp`）**：
   - x64 下 `sizeof(Element) == 16`。`QuestionNode` 的 `MapInformation`（槽 2）是裸 `char[]` 字符串而非 `ElementOrder`。
   - `InspectQFlowNodeTouch` 原对所有 `Sub.Size % sizeof(Element) == 0` 的槽位按 `Element*` 数组解引用 `SSub.KeySpace[0]`；当节点映射名恰为 `16*k - 1` 个字符（含 `'\0'` 共 `16*k` 字节，如 **15 字符**的 `DemoSolveVerify`、`CalcResultError`、`CalcPostKeyedIf`、`CalculatorStart` 等全库 63 个标识符）时，ASCII 字节被当成指针解引用触发 AV 并返回 `false`，导致 `NodeAt(S.Addr)` 返回 `nullptr`、外层走 `PackDone(...)` 将明明处于 `tra-untractable`（待前驱）或 `untractable`（★需启发）的存活节点从第 1 轮起直接渲染为 `done`（已完成）。
2. **启发捕获器缺少完整前驱完结与 `0x200u`（`AwaitReplace`）门控（`SolutionBootstrap.cpp` / `ServiceEngine.cpp`）**：
   - 自举循环 `BootstrapCatchInspireFunction` 扫描图内 `Untractable`（`0x104`）节点时未校验 `AntecedentQuestionOrder`，在 `attach=1` 自举模式下会提前并发捕获后继尚未轮到的 `Untractable` 问题；
   - 调试循环 `DbgCatchScanCore` 与 `DbgNodeAntecedentsReady` 漏判前驱的 `0x200u`（已打 `0x101` 墓碑但尚未经 `SolutionReplace` 将后继前驱重连至子图 P 边界）标志位，且 `DbgNodeAntecedentsReady` 未拦截 `Tractable`/`Pending`/`Wait` 态前驱。
3. **QFM 槽位复用污染已完成节点的启发位（`DbgLiveNodeState`，`ServiceEngine.cpp`）**：上方已回收节点的槽位被后续子图 `0x104` 节点复用后，`DbgLiveNodeState` 未校验槽位归属与 `MapInformation` 一致性，把新节点的 `0x100` 启发位回填到旧节点快照 `Flags`。
4. **同方案串行多次抛出同名问题时跨链 `replace` 边未消费去重（`Service.cpp` / `SolutionBootstrap.cpp`）**：`Builds[pj].Snaps` 配对未记录每次构建真实替换的父占位地址 `ReplaceAddr` 且未标记 `S.Replaced`，导致 `RealCalc_Demo` 的 5 次 `RealCalc` 与 `Calc_SuiteDemo` 的 5 次 `CalcResultForm` 子链全部挂到顶部首个同名节点上。

### 修复

1. **`InspectQFlowNodeTouch` 仅对 `AntecedentQuestionOrder` 与 `PostQuestionOrder` 遍历子 `Element`**：其余槽位仅触碰顶层 `Sub.KeySpace[0]` 与 `Sub.KeySpace[Sub.Size - 1]`，彻底消除 16B/32B 映射名节点的假死 `done` 误判。
2. **统一自举与调试捕获器的前驱 + `0x200u` 门控**：在 `BootstrapCatchInspireFunction`、`DbgCatchScanCore`、`DbgNodeAntecedentsReady` 中统一要求所有图内前驱处于 `Processed/Success/Zero` 且无 `0x200u` 待替换位后才放行捕获。
3. **槽位归属校验与跨链一对一替换锚定**：`FillSandboxQMap` 仅在 `BuildOwnerOf(Addr) == bi` 且实时节点 `MapInformation == ExpectedMI` 时回读实时状态；`BootstrapDbgScopeNoteBuild` 记录精确被替换槽位 `ReplaceAddr` 并传入 `ServiceSandboxChainFlowFunction`，按 `ReplaceAddr` + `S.Replaced` 一对一消费绑定父占位，同时对前置筛选辅助投递标记 `suppressJoin=1`。

## 案例：前端查看知识库与解决方案加载缓慢的六重瓶颈与按需渐进加载优化（2026-12-18）

### 症状

- 打开前端查看「02 知识库」（含单库图谱/单元表、依赖关系视图、范畴、生命周期）、「03 解决方案」（含 1088 份 `.lan/.pi` 侧栏、全部解决方案视图、映射/方案概述卡片）以及「05 工作区 -> 知识库」时，首屏等待与切换响应缓慢。

### 根因（实测基线定位）

1. **首屏同步阻塞加载 11.8MB 离线包与 2s 伪引导动画**：`index.html` 无条件同步 `<script src="js/offline-data.js">`（`11,754.8 KB` 未压缩 JS），即使在在线 `http://localhost:3789` 模式下也阻塞浏览器下载与语法解析；`runBoot()` 硬编码 ~2.0s 逐行延时后才展示 `#shell`。
2. **单知识库查询被全量 191 库 `kbSnapshot()` 与 1.9MB 全库词表拖垮**：`GET /api/v1/kbases/:id`（以及单对象查询 `getKBaseObject`）强依赖 `await kbSnapshot()`，首次或每 60s TTL 过期时串行向 `Service_Exchange` 发起 191 次 `kbase.objects` IPC（冷启动实测 `9,368.5 ms`，繁忙时 `27.5 s`），并在每个单库响应中重复内嵌全仓 35,968 条 `names` 与 `descs`（单次响应 `1,906.6 KB`）。
3. **后台每 60s 自动触发 35,968 对象逐个文件 IPC 轮询风暴**：`kernel-adapter.js` 底部定时器每 60s 串联 `kbSnapshot()` 与 `semantic-snapshot.ensureBuild()`，后者对全仓 35,968 个对象逐批发送 `kbase.object` 文件 IPC 请求，长期挤占单线程 `ServiceDaemon` 交换队列。
4. **概述接口无条件走 IPC 排队 + HTTP JSON 无 Gzip 压缩**：`getSolutionOverview` / `getMapOverview` 在内存快照已命中时仍每次发起 `solution.overview.get` / `map.overview.get` IPC（`433~594 ms`，超时阈值 90s）并全表扫描 `listSolutions()`；`server.js` `sendJSON` 未启用 Gzip，`/solutions/graphs`（`1,134.6 KB`）、`/solutions`（`413.7 KB`）等大载荷裸传。
5. **前端全量 DOM 重建与 `O(N²)` 同步力导向阻塞主线程**：`#sol-list` 默认全展开 ~90 个知识库分组（635 个 DOM 节点 + 逐节点监听）且每次点选方案都整表 `innerHTML` 重建；`#kb-table` 对 2000+ 对象一次性创建全部 `<tr>`；`FlowDraw.forceGraph` 同步执行 280 轮 `O(N²)` 斥力与防重叠（2000+ 节点库卡顿数秒）。
6. **工作区跨库超索引逐语境盲扫**：`workspace-browse.js` 的 `resolveSiObject` 对未知跨库 SI 顺序遍历最多 177 个挂载语境调用 `kbase.object` IPC，且每次点选对象都清空 `mtCache` 重查质料类型。

### 修复与量化效果

1. **后端按需单库加载 + 零 IPC 磁盘超索引元数据表 + Gzip 传输（`kernel-adapter.js` / `semantic-snapshot.js` / `server.js`）**：
   - 新增按 `merged.txt` `mtime` 增量缓存的异步磁盘超索引表 `ensureDiskSiIndex()`，`getSingleKbDetailService(id)` 并行发起当前单库 **1 次** `kbase.objects` IPC 并仅裁剪携带本库条目及出向引用 `refs` 所需的 `names/descs`；移除后台 60s IPC 轮询定时器，`semantic-snapshot` 改为按需直接从磁盘 TLV 构建。
   - 新增 `GET /api/v1/solutions/source?stem=...`（内存缓存合并直出 `.lan+.pi`，`0.9 ms`）与 `GET /api/v1/kbases/locate?si=...`（`O(1)` 定位跨库对象归属语境）；`getMapOverview` / `getSolutionOverview` 在静态快照命中且未发生运行期库变更时零 IPC 直出；`server.js` 对 JSON（≥1KB）与静态文本资源（≥2KB）开启 Gzip。
2. **前端离线快照懒加载 + 渐进式 DOM 与空间网格力导向（`index.html` / `data-source.js` / `app.js` / `flow-draw.js` / `workspace-browse.js`）**：
   - `data-source.js` 仅在 `file://` 或探活离线降级时动态注入 `js/offline-data.js`（在线首屏免除 `11.8 MB` JS）；`runBoot` 深链/二次访问 0ms 直入。
   - `#kb-list` 与 `#sol-list` 增加即时检索框、单容器事件委托、`O(1)` 选中态切换与悬停预取；`#sol-list` 默认仅展开当前组（其余组展开时懒渲染 DOM，配一键「全展/全收」）；`#kb-table` 改为 160 行分块滚动续载；`FlowDraw.forceGraph` 大图启用空间网格哈希 + 14ms 首帧时间片与 `requestAnimationFrame` 分帧平滑收敛。
3. **实测对比（`bench_load.js` 同一环境）**：
   - 首屏冷启动 `/kbases` + 首个库 `/kbases/2`：`9,622.6 ms / 1,944.2 KB` → **`483.9 ms / 11.4 KB`**（提速 **20×**，传输缩小 **170×**；热切换单库 **`2.8 ms`**，次库冷切换 `56.6 ms / 1.8 KB`）。
   - `/solutions` 清单冷加载：`132.3 ms / 413.7 KB` → **`8.2 ms / 24.5 KB`**；单方案双源码 `/solutions/source`：**`0.9 ms / 0.4 KB`**。
   - `/solutions/graphs` 全局流图传输：`1,134.6 KB` → **`82.8 KB`**（热响应 `19.1 ms`）；`/solutions/overview` 与 `/maps/overview`：`594.0 ms / 433.1 ms` → **`16.8 ms / 1.9 ms`**（热响应 `2.3 ms / 1.9 ms`）。

## 案例：全仓 177 个非内核知识库零基（0 起始）紧凑重编与跨库意向性符号表机制（2026-12-18）

### 背景与目标

- 各非内核知识库自身的超索引语境（`SuperIndexSubEES`）原本相互独立，历史按 `0x20000, 0x70000, 0x80000, ...` 分配全局段仅用于规避跨库 SI 碰撞。将全部 `177` 个非内核知识库的内部意向性对象超索引起始地址统一调整为 `0`（紧凑布局 `[0..N-1]`），系统内核知识库 `KRS_Base` 保持 `0x10000`（`65536`）起始地址并登记固定 `KRS_SuperIndex = 65536`，同时同步重写所有存在依赖关系的跨库意向性质性/质料索引，确保零依赖关系丢失。

### 核心设计与踩坑根因

1. **跨库引用代理符号区间 `[0x01800000, 0x01820000)` 的四重正交性（`Intentionality_SuperIndex.h` / `krs_rebase_zero.py`）**：
   - 每个 0 基知识库在固定头对象 `4`（`BaseInformation`）上以保留质性 `0x8100`（`CoreKRSCrossSymbolHook`）挂接本库「跨知识库意向性引用符号表」对象 `SymTabSI`（位于紧凑末尾 `N-1`），内部每条序偶为 `<SI(LocalSymSI)> -> <[u32 len1][SI(KRS_SuperIndex)][u32 len2][SI(IntentionalityObject_KRS)]>`。
   - **区间选型坑**：双射 base-256 编码下，`0x4000` 与 2 字节 C 字符串 `"@\0"`（`0x40FF`）碰撞；`[0x02000000, 0x03000000)` 与 4 字节小端 `UInt(1)` `01 00 00 00`（解码为 `0x020100FD`）碰撞；`0x018FE000+` 与 4 字节 Unix 时间戳碰撞。选定 **`[0x01800000, 0x01820000)`**（4 字节编码首二字节 `0x00, 0x7E..0x80`）后，与 `0..65535` 局部对象、`0x10000` 内核段、小端 `UInt`、时间戳及 UTF-8/GBK 文本彻底正交（全仓 `195,204` 条序偶实测 `0` 误判）。
2. **结构性固定相对质性码与 3 字节含 `\t/\n` 超索引误判（`krs_rebase_zero.py`）**：
   - 内核与归档加载器在 `BaseInformation`（`38/75/76/77/78`）及方案归档对象组（`5..39`）上直接按相对槽号寻址，重编器必须识别结构槽并保持其相对码不被紧凑映射偏移。
   - 3 字节双射超索引如 `8063486`（`0x7B09FE` → `b'z\t\x00'`）末尾恰为 `0x00` 且前两字节含 `0x09`（`\t`）/ `0x0A`（`\n`），短文本启发式判别必须仅放行 `0x20..0x7E` 可见 ASCII，禁止将 `\t/\n/\r` 归入 `<=4` 字节 C 字符串，否则漏转 `SolutionOverview_KRS` / `UiFrame_KRS` 内部引用。
3. **`65558.txt` v2 头标志位 `0x80000000u` 与 `SI(0)` 跨语境反向表碰撞（`CoreKRS_Manager.cpp` / `Dictionaries_CMD.cpp`）**：
   - `DataToCoreKRSDictionariesFunction` 依赖首字 `EntryNumber | 0x80000000u` 置位 `WithInfo = true`；漏置高位会把每条 `KRIR` 记录当成独立 `EntrySuperIndex` 解析导致种子库挂载错位。
   - `CoreKRSRecordDictionariesContext` 全局 `SI -> Context` 表在多库共享 `0` 基 `dictSI = 3` / `ISIMI = 0` 时不得覆盖既有语境映射，所有 `SI < 0x10000` 查询必须携带调用方 `context` 或 `entry` 作用域（C++ `BSDM` 页键、Node `getSingleKbDetailService` / `locateSuperIndex` / `semantic-snapshot` 同理）。
4. **`UIntToSuperIndexFunction` 4 字节超索引 `Base <<= 8` 32 位溢出死循环与 `IntentionalityObjectSetTest` 双序偶误判（`Math_Base.cpp` / `Dictionaries_CMD.cpp` / `SolutionBootstrap.cpp`）**：
   - `Math/h.cpp/Math_Base.cpp` 中 `UIntToSuperIndexFunction` 原用 32 位 `unsigned int Base = 1 << 8`，对任何 `>= 16,843,008`（`0x01010100`，即 4 字节双射超索引，如跨库代理符号 `0x01800000`）在第 3 轮左移时 `0x01000000 << 8` 溢出为 `0`，导致 `while (midUInt >= Base)` 死循环。将 `midUInt` 与 `Base` 升级为 `unsigned long long` 后彻底消除。
   - `IntentionalityObjectSetTest` 历史实现错对 `Ele[0]`（序偶表本体）做 `OrderedPairTest` 并在 `midI == 0` 处直接 `return`，导致凡序偶条数 `!= 2` 的意向性对象（如对象 `4` 与跨库符号表对象 `N-1`）均被误判为 `false`；校验意向性对象结构应统一用 `ElementOrderSetTest(E) && GetEleOrderSize(E) >= 1 && ElementOrderSetTest(GetEleOrder(E, 0))`。

### 验证配方

```powershell
python -X utf8 tools\krs_rebase_zero.py --verify
python -X utf8 tools\map_overview_verify.py
python -X utf8 tools\solution_overview_verify.py
node "前端网页\app\tools\check-all.js"
```


