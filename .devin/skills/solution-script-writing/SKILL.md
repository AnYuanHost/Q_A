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

- `.lan`：`{}` 块内按行四元组 `Map名 / Domain / Range / 状态词`。块内自动串行——首个节点 `Tractable`，其余 `TraUntractable`。**状态词与前置链的硬性约束（语法检测强制规则，写/审任何 .lan 必须逐项核验）**：**不存在任何前置节点的节点，状态词必须是 `Tractable` 或 `Pending`**；**存在前置节点的节点，状态词必须是 `Untractable` 或 `TraUntractable`**——带前置节点写 `Tractable`/`Pending` 均非法（有前置节点会被一次性全激活、无视串行序；`Pending` 依赖无前驱语义）。前置链由解析器自动建立：块内裸节点顺序串行（后继取前驱输出链为前置）；`[ ]` 为并行构造，`][` 分隔并行分支——**每个分支首节点共享该构造的输入链**，分支内裸节点串行，全部分支尾节点合并为构造输出链。判定"有无前置"只看输入链是否为空：块首项（首个裸节点，或块首 `[]` 构造的**每个分支首节点**）输入链为空 → 必须 `Tractable`/`Pending`；其余一律 `Untractable`/`TraUntractable`。典型违规：后置图（第二 `{}` 块）首节点误写 `TraUntractable`——挂起父任务被替换移除后该节点即无前驱的起始子任务，`TraUntractable` 使其永不上链；以及链中节点误写 `Tractable` 导致全链并发失序。另：`Untractable` 仅表示前置未毕（等前置解除），**绝不与 `Pending`/`Wait` 互迁**——语义方向不可逆，消费挂起节点一律走 `SolutionReplace` 的 `RemoveNode` 物理移除，不做状态改写。
- **A/P 节点（子图交界坐标）**：解法局部子图里 `AntecedentQuestionOrder` 为空的节点 = **ANode**（前缘边界），`PostQuestionOrder` 为空的节点 = **PNode**（后缘边界）——它们标记局部子图与全局问答流图的交界面，`SolutionReplace` 拼接时专门协调边界链接。`SL_FirstMapANode/PNode`/`SL_SecoundMapANode/PNode` 四索引即四边界表。**`Solution_RemoveNode` = 全局流图中待移除节点**（如 posted 父任务），`Solution_AddNode` = 局部新增节点——移除/添加的对象是全图节点，与 A/P 节点（纯边界标记）是两类语义，严禁混淆。`.lan` 第一 `{}` 块=前置图（父任务挂起占位，Pending 态 ANode），第二 `{}` 块=后置图（子任务链）。
- `.pi`：五列 `名 类型 值 语境 登录态`。语境 `Unlimited` = 参数名自身为键；登录态 `Common`（常量输入）、`Login`（Map 会 Occupy 写入的输出槽——不登录即 SubEESSelect miss 越界崩）、`Logout`（**解法部署瞬间**注销语境项——不是解法结束时）。
- Domain 三种形态：裸名（语境项）、`SI 键`（如 `SuperIndex 164103` 叶子→SI 项元素）、`( 名1 名2 …)` 序组。
- **文件编码硬性要求**：`.lan`/`.pi` 必须为**无 BOM、LF 换行**——UTF-8 BOM 或 CRLF 会令 `FstreamConstructSolutionLanguageExplainManagerMapFunction` 静默编译失败（WorkshopEcho 首版即踩此坑）。
- **归档管理（严厉要求）**：脚本方案写完不是终点——任何库的脚本语言解决方案**必须**以归档意向性对象组写入所属库的 KRS 并接受其 ISID 字典管理（档案槽 `ISIOffset+40..47`，伴随对象 `+48` 起，共 16 对象组），运行时档案优先加载、`.lan/.pi` 仅作开发回落。散文件形态不得作为长期形态。结构与生成器写法见 `plugin-development` §9。

## 2. 自举流水线编排（已验证模式）

「任务拆分后组装」= 挂起节点 → 捕获 → 选择 → 条件 post → 结算 → 键控构建。Loop/dispatch/build/cleanup 各是一份普通解法，用**语境共享槽**交接：

- **键节点 + Catch + BuildKeyedSolution**：`BootstrapCatchInspire(Engine,BSDM)→BCR` 扫挂起链成捕获项；`BootstrapBuildKeyedSolution(BCR, {键i, SLMi}×N, Engine, ACM, flags…)→Produced` 按捕获项 MI 与键匹配构建对应解法。BCR 项存 `{NodeAddress, MatchOrder, MI深拷贝}`——**不再回读节点取 MI**（settle/Recycle 会搬移节点致悬空）。
- **分派即结算**：`BootstrapSettleCatchItem` 不论 Buildable 一律把父节点摘出挂起链；父任务延续由 PostIf 抛出的构建节点承担。早退=父节点滞留被反复捕获分派（实测死循环）。
- **SkipOrder / infra 过滤**：Catch/SelectCatchItem/WindDown 都接受 `SkipOrder`——跳过基础设施键（LoopKey/CleanupAKey/…）与 infra map 名（`BootstrapIsInfraMapName`：catch/select/prepare/post/settle/winddown/buildkeyed/rearm/clearbool/setbool/waitdrain/postquestion/setengineexit + 5 机件名），否则控制面节点被当业务工作。
- **Busy 信号量**：BuildKeyed 认领 dispatch/build 前 CAS 置 `DispatchBusy`/`BuildBusy`（锁内），解法尾节点 `BootstrapClearBool` 复位——防两份并发 dispatch/build 互踩单槽 SF/CurSLM/CurPackage。新键解法模板照抄：尾节点 Clear 自己声明的 Busy。
- **私有捕获槽**：dispatch 自带 `BootstrapCatchInspire→BCRD`（私有项），不与 loop 的共享 BCR 互踩。**凡"解法内再捕获"一律用私有 BCRx 项**，init.pi 里 `Login` 占位。
- **父任务海报方案（per-key poster，W3.36+）**：`BootstrapPostInspireQuestion` 先查内置键→海报注册表（`PosterTable`），命中走 `SolutionArchiveReadFromFolder` 物化所属库归档海报 SLM（缓存），未命中回落通用 `InspireTaskPost`（动态键 RouteKey/TaskName 用）。新增固定父任务键 = 新增 `<Name>Post.lan`（`{}`+`BootstrapInspireTask Pending` 单节点）+ 所属库归档槽 + 注册表行。槽位：Bootstrap `+0x100..`、Assist `+45`、Context `+41`、Service `+0x100`。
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

1. .lan：**逐节点核验状态词强制规则（§1）**——无任何前置节点的节点（块首节点、块首 `[]` 构造的各分支首节点、挂起占位/键节点/循环再入）必须 `Tractable` 或 `Pending`；有前置节点的节点必须 `Untractable` 或 `TraUntractable`（含 `[]` 构造非首项时的各分支首节点）。尾部如抛下一阶段用 `BootstrapPostInspireQuestion` + `SetBool/ClearBool`。
2. .pi：输入 `Common`；被 Map 写的槽 `Login`；init.pi 里同项必须 `Login` 占位；部署期仍用项绝不 `Logout`。
3. 键注册：Startup 注册键项 SI（深拷贝）+ Busy/Posted Bool 槽 + `.pi` 项 `SuperIndex <SI>` 引用。
4. BuildKeyed：键+SLM 进某份含 BuildKeyed 的解法 Domain；Domain 尺寸自适应（5/17/19/21 元素布局，flags 在尾部按 FlagCount 定位）。
5. 捕获名去重：MI/map 名与现有键/map 名不撞（`ElementEqual` 名流比对）。
6. 收尾白名单：解法若须在 quiesce 期执行，其 map 名须在 `QuestionFlowQuiesceBypass`/`BootstrapIsInfraMapName` 名单。
7. 验证：`Q_A_Start.exe` 全跑通：heuristic→dispatch→build→settle→cleanup→Logout→exit=0；连续多跑查竞态。
8. **归档入库（必做）**：按 §1"归档管理"要求把方案编译为 SLM 后经 `SolutionArchiveWriteObjects` 写入所属库 KRS（档案槽 `+40..47`，SIID/首页 End 用动态 LibEndSI 扩界）；服务型 op 同步在 Service 路由表 524335 加条目指向档案 SI，daemon 重启后 `routes loaded` 计数+1 且 op 端到端回包即零轮询机问答流图注册完成的实证。

## 5. 调试约定

保留低频生命周期探针（`[WD]` postidx/work、`[BK]` enter/hit、`[DRN]`、`[SC]`、`[STL]`、`[PQ]`、`[DRIVE]`）；热路径探针（`[EX]`/`[EXP]`/`[PDM]`/`[THS]`/`[SLO]`/`[BB]`/`[MO]`/`[EES]`）用完即删——一次跑可产生 4 万+ 行日志。诊断先看 `[WD]` 的 work 归因（pending/tractable/untractable/inflight/slm）定位引擎认为的工作是什么。

## 6. 语境抽象（两来源）与语境构造启发节点

解法部署时每个参数的语境指派（SLCD `{语境信息键 → 语境SI}`）只有两条来源：

1. **父任务继承**：父任务节点已被解释、其参数绑定到具体语境项——出现在
   父任务中的参数沿匹配继承父语境（载体：`SMRP→SMPP→SMPP_Context`），
   父子共享同一语境项。`.pi` 写法上这类参数照常声明，语境由继承填充，
   不由 `.pi` 的"语境"列写死。
2. **语境构造启发性父问题**：父任务未出现的参数在此指派。流水线在
   二次加工附近先投 `ContextConstructKey` 挂起节点 → 语境构造解法
   （本库提供基本方法 `ContextConstructAssign`）执行
   `ContextInherit`（继承）→ `ContextAssignUnset`（未指派统一填默认
   语境）→ 尾投 `BuildKey` 续构建。其他库仿写该方法解法替换自身规则。

**Context_Base 原语**（脚本可达，私域 0x90000）：
`ContextApply`（申请新语境）、`ContextEnsure`（固定语境幂等确保，
0xFF00 先例）、`ContextLogout`、`ContextSelect`、`ContextAssign`、
`ContextAssignUnset`（只填空缺）、`ContextInherit`（源可为
SMRP/SMPP/SLCD）、`ContextNew`。

**接线约定**：

- `BootstrapPrepareConstructItem` 的 Range 五槽产出
  `{节点地址, 匹配包, SLM, CurCtxDict, Buildable}`——`CurCtxDict`@3
  （SLM 语境字典副本，内部 `New`+`Copy` 预建）、`Buildable`@4；
  语境构造解法就地改写它；构建解法
  `BootstrapFillInspireContext` 以 `( CurSLM CurCtxDict )` 为 Domain
  消费，未指派项仍回退固定语境 0xFF00。
- 语境构造键属流水线基础设施键：入 `SkipOrder`（防被分派误选），
  `BuildKeyed` Domain 追加键/SLM 对（收尾期随分派/构建一并停构）。
- 共享槽 `CurCtxDict`/`InhCount`/`AsnCount`/`CCPosted`/`RSTC` 在
  init.pi `Login` 占位，消费解法 `Common` 引用；`DefContextSI` 为
  SI 元素项（存默认语境 SI，自举=0xFF00）。
- 固定语境（如 0xFF00）申请新语境**不可用** `ContextApply`（Apply
  发 Max+1 动态号），固定 SI 走 `ContextEnsure` 直登先例路径。**端到端验证记录**（Q_A_Start，8 键对 23 元布局）：
`BootstrapConstructTask` → dispatch(key1) → `[PQ] BootstrapContextConstruct`
→ ctx 解法(key3 构建：`ContextInherit`→`ContextAssignUnset`→`PostInspireQuestion`)
→ `[PQ] BootstrapConstructBuild` → build(key2)——三轮重复无 AV。
键对序：loop(0)/dispatch(1)/build(2)/**ctx(3)**/cleanupA(4)/logoutA(5)/
cleanupB(6)/logoutB(7)。键注册：ContextConstructKey@164102、
ContextConstructSLM@164105、DefCtxSI@164108（SI 元素=BootstrapInspire
Context::ContextSI）。偶发节点线程 AV（约 1/40s，时序竞争）待定位。

## 7. 脚本命名与前端流图可见性（已端到端验证）

- **节点 label = MapInformation 名字流**：`BootstrapPostInspireQuestion` 把
  `Domain[1]`（PostIf 的键名流，如 `SvcLoopKey`→"ServiceLoop"）整体写入节点
  `MapInformation` 槽；`inspect.flow` 优先读该槽作为 label。因此**键名流就是
  前端展示的父任务名**——脚本里键常量（SvcPingKey 等）的值应写成可读的服务名
  （"ServicePing"），不要用数字/占位串。
- **解法子图的节点名**：解法激活后子图节点的 label 来自各自 Map 的脚本节点名
  （`.lan` 第二列 Map 名，如 `ServiceRequestNext`）——`.lan` 写好后无需额外
  标注即可在前端看到逐节点执行状态（wait/tractable/tra-untractable/processed）。
- **验证路径**：`Service_Base --daemon` + 前端 `/api/v1/inspect` 的
  `data.flow.nodes[].label` 应为脚本 Map 名；若出现 "SI 0"/"node #N" 说明节点
  MapInformation 未写入（检查 Post 是否走 `BootstrapPostIf`/`BootstrapPostInspireQuestion`）。

## 8. Workshop 调试输出解法模板（`WorkshopDebugOutput` 端到端验证）

**目标**：脚本解法输出调试行到调试区 + 正确回包（非 timeout/裸对象）。

**已验证文件**：`KRS/Data/KRS_Solution/WorkshopDebugDemo.lan/.pi`（26 节点）。

**关键约定**：

- `WorkshopDebugOutput` Domain = 变长序，每项是 `{type流, value}` 序偶：
  `type` 是 `str`/`uint`/`bool`/`si`/`bytes` 的类型名流，`value` 是元素。
- 返回 `{ok Bool, seq UInt, line Stream}`——`line` 是格式化行流。
- `WorkshopDebugTail` Domain=`{since UInt}` → `{ok,lastSeq,lines流}`。
- **空 items → `bad_items`**——Domain 空序返回失败。

**序偶构造（`PutPairFirstElement`/`PutPairSecoundElement`）**：

- `NewOrderedPair EmptyElement → P`——产空序偶 `P`。
- `PutPairFirstElement Val → P`——Domain=值元素，Range=序偶名。
- `PutPairSecoundElement Val → P`——同上，第二槽。
- **`PutPair*` 的 `&=` 是移动**——`Val` 语境项被掏空；**先 `CopyElement`**
  再 `PutPair*` 保源值。

**字面量参数必须 `Login`**（不是 `Common`）——`TStr`/`MsgV`/`NumV`/`OkTrue`
等固定值参数注册为 `Login`，部署期建语境项，`Occupy` 才命中。
`Common` 只用于服务语境预注册键（`SvcDir`/`SvcPackage`/`SvcRoutes`/`Two`/
`OkTrue`/`TagStreamV`/`Engine` 等）。

**服务响应链**（`ServiceRespond` 发包）：

1. `ServiceOrderItem (DbgResult Two)`——取 `DbgResult[2]`（line 流）
2. `ServicePack (TagStreamV LineC)`——`TagStreamV` 打包成类型包
3. `ServiceResponseMake (OkTrue PayPkg EmptyElement)`——`{ok=1, payload=PayPkg}`
4. `ServiceRespond (SvcDir PkgCopy RespOrder)`——**`PkgCopy` 是解法首节点
   `CopyElement SvcPackage` 的产物**——`SvcPackage` 语境项会被 Loop 下一轮
   `ServiceOrderItem` 覆盖，解法必须首节点抢拷贝。

**完整解法参考 `WorkshopDebugDemo.lan`**——`CopyElement SvcPackage→PkgCopy`
→ `NewOrderedPair`/`CopyElement`/`PutPair*` 构造 `{type,value}` 序偶 ×4
→ `WorkshopDebugOutput`→`DbgResult` → `ServiceOrderItem`/`ServicePack`/
`ServiceResponseMake`/`ServiceRespond`。

**已知引擎竞态**（待修复）：

- `KRSPollingDrivenZeroReplaceFunction` 遍历 SolutionManager 时可能读到
  悬空解法槽（解法执行后槽未置空或槽被复用）——`GetEleOrder(Solution,0)`
  越界 SEH。单发调用可通，重复调用可能崩——解法槽生命周期需引擎层
  redesign（引用计数/代次），非脚本层可修。

## 9. 多轮替换链与任务细化（应用向解法设计规则）

**执行事实**：复杂任务极少一次替换到位——挂起父任务经
Catch→Match→Replace 展开的子图**自身仍可携带新的启发性父任务节点**
（`Pending` 占位），下一轮捕获继续替换，如此递归直至落到可执行子图。
即「旧启发性父任务不断抛出新启发性父任务」是机制常态而非异常；
能走多深取决于**参与匹配的知识库数量与各自 BSDM/Inspire 字典的
解法供给**——库越多、字典越全，替换链可收敛的任务越复杂。

**设计推论（应用向知识库解法开发必守）**：

1. **任务流程分得更细**：不要把多步决策/加工硬编码进单个大子图——
   能独立成任务的步骤一律写成空启发性父任务节点（自有
   MapInformation 键 + 参数树），让替换机制逐层展开。粒度越细，
   可被匹配的接点越多。
2. **启发性父节点 = 跨库请求点**：每个挂起节点都是一次向全部已登记
   BSDM/Inspire 字典广播的解法请求——细分任务即扩大其他知识库
   供给解决方案的扇出面；本库无现成解法的步骤照样先抛节点，
   由后续接入的库补解法（解法可后补，任务结构先行）。
3. **替换链可预期才可编排**：子图内抛新父任务时，新父任务的键/参数
   绑定要在所属子图的 `.pi` 里可推导（继承或构造），匹配约束
   依赖绑定值（kernel-runtime-logic §7 参数绑定调控）——绑定缺失
   的节点会匹配漂移或零命中。
4. **与单库流水线的关系**：自举键控流水线（§2）是「本库自建替换链」
   的特例；跨库细分任务仍走同一 Catch/Match 通道，区别只在字典
   登记来源——新库按 kernel-runtime-logic §7 Inspire BSDM 提交协议
   挂字典即接入网络，无需改引擎。
