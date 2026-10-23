---
name: solution-script-writing
description: 编写 Q_A 脚本解决方案（.lan/.pi）——节点语法、参数绑定/语境、共享槽所有权、捕获-构建-收尾流水线的设计约定与已验证的坑
triggers:
  - user
  - model
allowed-tools:
  - read
  - grep
  - glob
---

# 脚本语言编写（.lan/.pi 解决方案）

面向 `KRS/Data/KRS_Solution/` 下的脚本解决方案编写。执行语义见 `kernel-runtime-logic` §5（编译）§6（引擎）§6.1（收尾）；插件提交流程见 `plugin-development` §3。

## 1. 文件形态

- `.lan`：`{}` 块内按行四元组 `Map名 / Domain / Range / 状态词`。块内自动串行——首个节点 `Tractable`，其余 `Untractable`/`TraUntractable`；`Pending` 只用于挂起占位（键节点/循环再入）。**有前置绝不能写 `Tractable`**（全节点并发执行、顺序错乱、递归崩）。
- `.pi`：五列 `名 类型 值 语境 登录态`。语境 `Unlimited` = 参数名自身为键；登录态 `Common`（常量输入）、`Login`（Map 会 Occupy 写入的输出槽——不登录即 SubEESSelect miss 越界崩）、`Logout`（**解法部署瞬间**注销语境项——不是解法结束时）。
- Domain 三种形态：裸名（语境项）、`SI 键`（如 `SuperIndex 164103` 叶子→SI 项元素）、`( 名1 名2 …)` 序组。

## 2. 自举流水线编排（已验证模式）

「任务拆分后组装」= 挂起节点 → 捕获 → 选择 → 条件 post → 结算 → 键控构建。Loop/dispatch/build/cleanup 各是一份普通解法，用**语境共享槽**交接：

- **键节点 + Catch + BuildKeyedSolution**：`BootstrapCatchInspire(Engine,BSDM)→BCR` 扫挂起链成捕获项；`BootstrapBuildKeyedSolution(BCR, {键i, SLMi}×N, Engine, ACM, flags…)→Produced` 按捕获项 MI 与键匹配构建对应解法。BCR 项存 `{NodeAddress, MatchOrder, MI深拷贝}`——**不再回读节点取 MI**（settle/Recycle 会搬移节点致悬空）。
- **分派即结算**：`BootstrapSettleCatchItem` 不论 Buildable 一律把父节点摘出挂起链；父任务延续由 PostIf 抛出的构建节点承担。早退=父节点滞留被反复捕获分派（实测死循环）。
- **SkipOrder / infra 过滤**：Catch/SelectCatchItem/WindDown 都接受 `SkipOrder`——跳过基础设施键（LoopKey/CleanupAKey/…）与 infra map 名（`BootstrapIsInfraMapName`：catch/select/prepare/post/settle/winddown/buildkeyed/rearm/clearbool/setbool/waitdrain/postquestion/setengineexit + 5 机件名），否则控制面节点被当业务工作。
- **Busy 信号量**：BuildKeyed 认领 dispatch/build 前 CAS 置 `DispatchBusy`/`BuildBusy`（锁内），解法尾节点 `BootstrapClearBool` 复位——防两份并发 dispatch/build 互踩单槽 SF/CurSLM/CurPackage。新键解法模板照抄：尾节点 Clear 自己声明的 Busy。
- **私有捕获槽**：dispatch 自带 `BootstrapCatchInspire→BCRD`（私有项），不与 loop 的共享 BCR 互踩。**凡"解法内再捕获"一律用私有 BCRx 项**，init.pi 里 `Login` 占位。
- **post 去重**：`BootstrapPostInspireQuestion` 对同 MI 的挂起节点 ≤1；重复 post 不叠加。
- **WindDown 状态机**：`( Engine LoopKey CleanupAKey CleanupBKey WindSelfKey APosted ADone BPosted BDone SkipOrder )→Rearmed`——有工作再投 LoopKey；无工作 postidx 2→CleanupAKey、3→CleanupBKey；`!BPosted` 才附投循环。新收尾键 = 新键项 + BuildKeyed pair + SkipOrder 项 + WindDown Domain。
- **收尾图模板**：链首 `BootstrapWaitInspireDrain(Engine)→RSTD`（自旋到在飞计数稳定低水位）→ 释放/注销节点 → 尾部 `BootstrapPostInspireQuestion(Engine,下一阶段键)` → `BootstrapSetBool`。CleanupB 尾部可用 5 元素最小 Domain `{BCR2, LogoutBKey, LogoutBSLM, Engine, ACM}` 的 BuildKeyed 自驱动认领最终解法（不引用将被释放的元素）。
- **引擎退出**：最终解法 `BootstrapSetEngineExit` 置 `KRSPDZ_Exit` → RecursionMain 返回；logoutB.pi 运行必需项一律 `Common`（EES/SLM/键等部署期仍被引用），进程退出由 OS 回收。

## 3. 共享槽与所有权（必守）

- 语境项存**独立缓冲**：SI 键项须 `CopyElementFunction` 深拷贝 `&=` 移交（Startup 164099 即此模式）——共享静态/全局 Element 缓冲会被收尾 `ReleaseElement` delete，静态析构二次释放。
- **运行期仍被引用的项绝不 `Logout`**：`.pi Logout` 在部署时执行；LogoutA 释放的 BCR/Produced/Rearmed 等须移到 LogoutB（循环迭代在释放后仍绑定它们→悬空）。
- 视图只在锁/立即消费内有效；`ReadQuestionFlowMap`/`Get` 越界返回空元素——C++ 侧取下标前 `NullElementSetTest`。
- 跨 DLL 全局表不可依赖：`KRSPollingDrivenZero_MapSearcher` 在 dll/exe 各一份——名称比对用字面值表，不读全局元素。

## 4. 新解法核对清单

1. .lan：首节点 `Tractable`，其余 `TraUntractable`；尾部如抛下一阶段用 `BootstrapPostInspireQuestion` + `SetBool/ClearBool`。
2. .pi：输入 `Common`；被 Map 写的槽 `Login`；init.pi 里同项必须 `Login` 占位；部署期仍用项绝不 `Logout`。
3. 键注册：Startup 注册键项 SI（深拷贝）+ Busy/Posted Bool 槽 + `.pi` 项 `SuperIndex <SI>` 引用。
4. BuildKeyed：键+SLM 进某份含 BuildKeyed 的解法 Domain；Domain 尺寸自适应（5/17/19/21 元素布局，flags 在尾部按 FlagCount 定位）。
5. 捕获名去重：MI/map 名与现有键/map 名不撞（`ElementEqual` 名流比对）。
6. 收尾白名单：解法若须在 quiesce 期执行，其 map 名须在 `QuestionFlowQuiesceBypass`/`BootstrapIsInfraMapName` 名单。
7. 验证：`Q_A_Start.exe` 全跑通：heuristic→dispatch→build→settle→cleanup→Logout→exit=0；连续多跑查竞态。

## 5. 调试约定

保留低频生命周期探针（`[WD]` postidx/work、`[BK]` enter/hit、`[DRN]`、`[SC]`、`[STL]`、`[PQ]`、`[DRIVE]`）；热路径探针（`[EX]`/`[EXP]`/`[PDM]`/`[THS]`/`[SLO]`/`[BB]`/`[MO]`/`[EES]`）用完即删——一次跑可产生 4 万+ 行日志。诊断先看 `[WD]` 的 work 归因（pending/tractable/untractable/inflight/slm）定位引擎认为的工作是什么。
