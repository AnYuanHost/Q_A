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
