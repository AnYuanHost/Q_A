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

> **强制前置**：本 Skill 涉及结构槽位、坐标系、单位、赋值语义、命名、
> 容器不变式、时序、验证判据中任意一类时，**先过
> `.devin/rules/alignment.md` 的验算清单**。该文件是跨领域契约，
> 本文件是领域机制与实例；两者冲突时以契约为准。

# 脚本语言编写（.lan/.pi 解决方案）

面向 `KRS/Data/KRS_Solution/` 下的脚本解决方案编写。执行语义见 `kernel-runtime-logic` §5（编译）§6（引擎）§6.1（收尾）；插件提交流程见 `plugin-development` §3。

## 1. 文件形态

- `.lan`：`{}` 块内按行四元组 `Map名 / Domain / Range / 状态词`。块内自动串行——首工作节点 `Tractable`，其余按目标链写 `Untractable`/`TraUntractable`。**状态词与前置链的硬性约束（语法检测强制规则，写/审任何 .lan 必须逐项核验）**：**不存在任何前置节点的节点按角色二选一——普通工作节点写 `Tractable`；占位/模板节点（前置图头节点、poster 方案单节点——语义上"本节点即挂起任务"）写 `Pending`**；**存在前置节点的节点，状态词必须是 `Untractable` 或 `TraUntractable`**——带前置节点写 `Tractable`/`Pending` 均非法（有前置节点会被一次性全激活、无视串行序）。前置链由解析器自动建立：块内裸节点顺序串行（后继取前驱输出链为前置）；`[ ]` 为并行构造，`][` 分隔并行分支——**每个分支首节点共享该构造的输入链**，分支内裸节点串行，全部分支尾节点合并为构造输出链。判定"有无前置"只看输入链是否为空：块首项（首个裸节点，或块首 `[]` 构造的**每个分支首节点**）输入链为空；其余一律有前置。**状态词=前置毕时的目标链**：`Untractable` 前置毕经 `BackPushQuestionFlowMap` 迁入 **Pending 链**、`TraUntractable` 迁入 **Tractable 链**；迁移方向单向、不可回退。典型违规：后置图（第二 `{}` 块）首工作节点误写 `TraUntractable`——挂起父任务被替换移除后该节点即无前驱的起始子任务，`TraUntractable` 使其永不上链；以及链中工作节点误写 `Tractable` 导致全链并发失序。**挂起链消费契约（新标准，0x100 过滤）**：捕获/去重/heal/rearm 只消费 `QN_Pending|QN_Inspire(0x100)` 投递占位符——该标志仅由运行期 `BootstrapPostInspireQuestion` 系（Post 映射、poster 方案实例化补丁、sandbox.task.post）产生；普通 `QN_Pending`（部署产物、BackPush 迁移产物）不被捕获——前置图头节点写 `Pending` 不再引发"部署→再捕获"自旋（0x100 过滤已在引擎全部挂起消费点落实）。**推论——`.lan` 写不出 0x100**：运行期抛挂起父任务一律经投递映射（`BootstrapPostInspireQuestion`/`BootstrapPostIf`/`CalcPostKeyedTask` 等）或 poster 注册表方案产生（实例化时 MI 补丁为任务键、状态补丁 `Pending|Inspire`）；链中静态 `Untractable` 节点前置毕迁入的是普通 Pending、不再被捕获——需要"前置毕才抛挂起任务"的表达一律改为 `TraUntractable` 投递映射节点。消费挂起占位符一律走 `SolutionReplace` 的 `RemoveNode` 物理移除，不做状态改写。
- **A/P 节点（子图交界坐标）**：解法局部子图里 `AntecedentQuestionOrder` 为空的节点 = **ANode**（前缘边界），`PostQuestionOrder` 为空的节点 = **PNode**（后缘边界）——它们标记局部子图与全局问答流图的交界面，`SolutionReplace` 拼接时专门协调边界链接。`SL_FirstMapANode/PNode`/`SL_SecoundMapANode/PNode` 四索引即四边界表。**`Solution_RemoveNode` = 全局流图中待移除节点**（如 posted 父任务），`Solution_AddNode` = 局部新增节点——移除/添加的对象是全图节点，与 A/P 节点（纯边界标记）是两类语义，严禁混淆。`.lan` 第一 `{}` 块=前置图（父任务挂起占位的**匹配/移除模板**——工厂只实例化 `SL_SecoundMap`，前置图节点不进运行图；头节点按新标准写 `Pending` 声明"本节点即挂起占位"的语义），第二 `{}` 块=后置图（子任务链）。
- `.pi`：五列 `名 类型 值 语境 登录态`。语境 `Unlimited` = 参数名自身为键；登录态 `Common`（常量输入）、`Login`（Map 会 Occupy 写入的输出槽——不登录即 SubEESSelect miss 越界崩）、`Logout`（**解法部署瞬间**注销语境项——不是解法结束时）。
- Domain 三种形态：裸名（语境项）、`SI 键`（如 `SuperIndex 164103` 叶子→SI 项元素）、`( 名1 名2 …)` 序组。
- **文件编码硬性要求（2026-11-29 复测细化）**：`.lan`/`.pi` 必须**无 BOM**——UTF-8 BOM 会令
  `FstreamConstructSolutionLanguageExplainManagerMapFunction` 静默编译失败
  （`stage_lan`，无行号；WorkshopEcho 首版即踩此坑）。**换行 CRLF 不会失败**
  （词法层把 `\r` 视同空白，实测 `ok=True`），仓库统一 LF 只为 diff/工具链一致。
  `.lan` 以 **Tab（`\t`）**缩进，层级=`{`/`[` 嵌套深度（`][`/`]`/`}` 行少一层）；前端 `#ws-lan` 已接结构感知缩进（`wireEditorTabs`，app.js）：Tab 按深度规范化触及行（跨行选区=整段重排）、Enter 新行自动带入深度、Shift+Tab 手动减层；`#ws-pi` 为纯插入模式。
- **归档管理（严厉要求）**：脚本方案写完不是终点——任何库的脚本语言解决方案**必须**以归档意向性对象组写入所属库的 KRS 并接受其 ISID 字典管理（档案槽 `ISIOffset+40..47`，伴随对象 `+48` 起，共 16 对象组），运行时档案优先加载、`.lan/.pi` 仅作开发回落。散文件形态不得作为长期形态。结构与生成器写法见 `plugin-development` §9。

## 2. 自举流水线编排（已验证模式）

「任务拆分后组装」= 挂起节点 → 捕获 → 选择 → 条件 post → 结算 → 键控构建。Loop/dispatch/build/cleanup 各是一份普通解法，用**语境共享槽**交接：

- **键节点 + Catch + BuildKeyedSolution**：`BootstrapCatchInspire(Engine,BSDM)→BCR` 扫挂起链成捕获项；`BootstrapBuildKeyedSolution(BCR, {键i, SLMi}×N, Engine, ACM, flags…)→Produced` 按捕获项 MI 与键匹配构建对应解法。BCR 项存 `{NodeAddress, MatchOrder, MI深拷贝}`——**不再回读节点取 MI**（settle/Recycle 会搬移节点致悬空）。
- **分派即结算**：`BootstrapSettleCatchItem` 不论 Buildable 一律把父节点摘出挂起链；父任务延续由 PostIf 抛出的构建节点承担。早退=父节点滞留被反复捕获分派（实测死循环）。
- **SkipOrder / infra 过滤**：Catch/SelectCatchItem/WindDown 都接受 `SkipOrder`——跳过基础设施键（LoopKey/CleanupAKey/…）与 infra map 名（`BootstrapIsInfraMapName`：catch/select/prepare/post/settle/winddown/buildkeyed/rearm/clearbool/setbool/waitdrain/postquestion/setengineexit + 5 机件名），否则控制面节点被当业务工作。
- **Busy 信号量**：BuildKeyed 认领 dispatch/build 前 CAS 置 `DispatchBusy`/`BuildBusy`（锁内），解法尾节点 `BootstrapClearBool` 复位——防两份并发 dispatch/build 互踩单槽 SF/CurSLM/CurPackage。新键解法模板照抄：尾节点 Clear 自己声明的 Busy。
- **私有捕获槽**：dispatch 自带 `BootstrapCatchInspire→BCRD`（私有项），不与 loop 的共享 BCR 互踩。**凡"解法内再捕获"一律用私有 BCRx 项**，init.pi 里 `Login` 占位。
- **父任务海报方案（per-key poster，W3.36+）**：`BootstrapPostInspireQuestion` 先查内置键→海报注册表（`PosterTable`），命中走 `SolutionArchiveReadFromFolder` 物化所属库归档海报 SLM（缓存），未命中回落通用 `InspireTaskPost`（动态键 RouteKey/TaskName 用）。新增固定父任务键 = 新增 `<Name>Post.lan`（`{}`+`BootstrapInspireTask Pending` 单节点——实例化时 MI 补丁为任务键、状态补丁 `Pending|Inspire`）+ 所属库归档槽 + 注册表行。槽位：Bootstrap `+0x100..`、Assist `+45`、Context `+41`、Service `+0x100`。
- **post 去重**：`BootstrapPostInspireQuestion` 对同 MI 的 0x100 投递占位符 ≤1（仅投递占位间比对——同名部署节点不吞新投递）；重复 post 不叠加。
- **WindDown 状态机**：`( Engine LoopKey CleanupAKey CleanupBKey WindSelfKey APosted ADone BPosted BDone SkipOrder )→Rearmed`——有工作再投 LoopKey；无工作 postidx 2→CleanupAKey、3→CleanupBKey；`!BPosted` 才附投循环。新收尾键 = 新键项 + BuildKeyed pair + SkipOrder 项 + WindDown Domain。
- **收尾图模板**：链首 `BootstrapWaitInspireDrain(Engine)→RSTD`（自旋到在飞计数稳定低水位）→ 释放/注销节点 → 尾部 `BootstrapPostInspireQuestion(Engine,下一阶段键)` → `BootstrapSetBool`。CleanupB 尾部可用 5 元素最小 Domain `{BCR2, LogoutBKey, LogoutBSLM, Engine, ACM}` 的 BuildKeyed 自驱动认领最终解法（不引用将被释放的元素）。
- **引擎退出**：最终解法 `BootstrapSetEngineExit` 置 `KRSPDZ_Exit` → RecursionMain 返回；logoutB.pi 运行必需项一律 `Common`（EES/SLM/键等部署期仍被引用），进程退出由 OS 回收。

## 3. 共享槽与所有权（必守）

- 语境项存**独立缓冲**：SI 键项须 `CopyElementFunction` 深拷贝 `&=` 移交（Startup 164099 即此模式）——共享静态/全局 Element 缓冲会被收尾 `ReleaseElement` delete，静态析构二次释放。
- **运行期仍被引用的项绝不 `Logout`**：`.pi Logout` 在部署时执行；LogoutA 释放的 BCR/Produced/Rearmed 等须移到 LogoutB（循环迭代在释放后仍绑定它们→悬空）。
- 视图只在锁/立即消费内有效；`ReadQuestionFlowMap`/`Get` 越界返回空元素——C++ 侧取下标前 `NullElementSetTest`。
- 跨 DLL 全局表不可依赖：`KRSPollingDrivenZero_MapSearcher` 在 dll/exe 各一份——名称比对用字面值表，不读全局元素。
- **`.pi` Login 参数按字面量值去重共享存储**（已验证）：同一方案里两个相同值的参数登录后指向**同一存储元素**——两个 `UInt 0` 结果槽（如 `MidSum`/`OperandResult`）会双双显示最后一次写入值（65/65 而非 13/65）；`QuotR`/`RemR` 同 `UInt 0` → 双显 2 而非 3/2。接收计算结果的槽位**必须给互不相同的初值字面量**（`UInt 0`/`UInt 1`…）。
- **`String` 占位槽接收数值结果会被就地覆写**：`MidSum String`（7B "MidSum\0"）收 4B UInt 结果 → `0d000000`+"um\0" 混合乱码；纯数值结果槽声明 `UInt <独特初值>` 而非 `String <名>`。
- **部分节点变异输入槽（游标语义）**：`ServiceOrderItem(RespOrder, IdxOne)` 会把索引参数 1→2 推进、`ServiceResponseMake` 的 ok 槽运行后含包内容——`sandbox.vars` 显示的是**运行后活值**而非声明初值，属正常。
- `SuperIndex <SI>` 声明的参数是**既有 KRS 对象引用**（3B 键段编码 `28 ff xx`），不是 `NewUIntElement` 数值元素——变量转储显示 3B 属绑定语义，要 UInt 数值须用 `UInt <值>` 声明。

## 4. 新解法核对清单

1. .lan：**逐节点核验状态词强制规则（§1）**——无前置节点按角色：普通工作节点 `Tractable`、占位/模板节点（前置图头、poster 单节点）`Pending`；有前置节点必须 `Untractable` 或 `TraUntractable`（含 `[]` 构造非首项时的各分支首节点）。尾部如抛下一阶段用 `BootstrapPostInspireQuestion` 系投递映射（产 `Pending|Inspire` 占位符）+ `SetBool/ClearBool`——链中不写静态挂起占位节点。
2. .pi：输入 `Common`；被 Map 写的槽 `Login`；init.pi 里同项必须 `Login` 占位；部署期仍用项绝不 `Logout`。
3. 键注册：Startup 注册键项 SI（深拷贝）+ Busy/Posted Bool 槽 + `.pi` 项 `SuperIndex <SI>` 引用。
4. BuildKeyed：键+SLM 进某份含 BuildKeyed 的解法 Domain；Domain 尺寸自适应（5/17/19/21 元素布局，flags 在尾部按 FlagCount 定位）。
5. 捕获名去重：MI/map 名与现有键/map 名不撞（`ElementEqual` 名流比对）。
6. 收尾白名单：解法若须在 quiesce 期执行，其 map 名须在 `QuestionFlowQuiesceBypass`/`BootstrapIsInfraMapName` 名单。
7. 验证：`Q_A_Start.exe` 全跑通：heuristic→dispatch→build→settle→cleanup→Logout→exit=0；连续多跑查竞态。
8. **归档入库（必做）**：按 §1"归档管理"要求把方案编译为 SLM 后经 `SolutionArchiveWriteObjects` 写入所属库 KRS（档案槽 `+40..47`，SIID/首页 End 用动态 LibEndSI 扩界）；服务型 op 同步在 Service 路由表 524335 加条目指向档案 SI，daemon 重启后 `routes loaded` 计数+1 且 op 端到端回包即零轮询机问答流图注册完成的实证。
   - **归档后必须当场验可达，不能只看返回 ok**（期四十三）：
     `ws.sol.archive` 返回 `ok=True` 也可能是**不可达归档**——对 **merged 库**
     （`KRS/<lib>/` 只有 `merged.txt`+`_version.txt`+归档 `<SI>.txt`，没有
     `<Off+1>.txt`/`<Off+3>.txt`）ISID 区间末端扩展是静默 no-op，
     重启/换实例后 `ws.sol.list` 的 `hasLan/hasPi` 变 0。
     验法：`kbase.objects {context}` 取 `max(si) >= archiveSI`；
     现在 `ws.sol.archive` 也会返回 **`err=archive_unreachable`**
     （指纹 `[ARC] unreachable ...`），见到它就在**本实例内重新归档一次**。
   - **交付口径**：把 `.lan/.pi` 源文件随包分发，由部署脚本在**每个目标实例**
     各执行一次归档——归档结果**不跨实例、不跨重启**（merged 库尤其）。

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
（经投递映射/Post 节点抛出的 `Pending|Inspire` 占位符），下一轮捕获继续替换，如此递归直至落到可执行子图。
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

## 表单交互（前端弹窗通道，期十七）

前端表单已改为**核心弹窗**（`app/web/js/form-modal.js` + 服务端 `app/server/forms.js`），
不再经 `form-bridge` 插件面板。解法侧写法不变，但契约要点：

- **写表单**：`ServiceFormSubmit ( SvcDir FormPkg ) SeqF`
  - `FormPkg = ServicePack(TagOrdC, Order{title{3}, field{4,...}, kind{3}?})`
  - 输入表单字段 = `{4,{name{3}, label{3}}}`；结果表单字段 = `{4,{name{3},{4,{label{3},val{3}}}}}`
  - `kind` 可选；缺省时前端按「带值=result / 有字段=input / 无字段=confirm」推断
- **等回执**：`ServiceFormReceipt ( SvcDir WaitMs SeqF ) RcptOut`
  - **必须传 `SeqF`**（第三参数）：只消费同 seq 回执；不传则退化为「取目录第一条」，
    多表单/乱序提交时会吞掉别的表单回执
  - `RcptOut = {got{1}, pkg{4,Order{seq{2}, val{3}}}, path{3}}`，
    逐跳解包：`ServiceOrderItem(RcptOut One)` → `ServiceOrderItem(..., One)` → …
  - 用户点「取消」写**空值回执**，内核立即返回 `got=true` 且 `val` 为空流——
    解法应能容忍空值（如解析为空则结果 0），不要依赖挂等超时
- **结果表单**：前端只读 + 「关闭」，不写回执，解法不要为其等待回执
- **通道目录**：`SvcDir` 用 `SuperIndex 164170`（引擎常量 `..\..\KRS\Service_Exchange`）；
  沙盒/主目录由运行环境决定，解法无需区分
- **归档改动**：改 `.lan` 后必须重归档（见 AGENTS.md 期十七「原位重归档要点」：
  merged-only 库先 `krs_merged_edit.py drop` 再 archive 再 `fold`），否则字典仍指旧档案

## 在飞信号量：链尾释放节点写法（期十九，已验证闭环）

同一任务键的启发链在飞期间不得重复抛出。机制：捕获筛选检测信号量 → 抛链置忙 →
**链尾解法节点置闲**。写法约定（25 个任务解法已落地）：

```lan
	BootstrapSemRelease
	( Engine SemK<任务名> )
	SemRel<任务名>
	TraUntractable

	CopyElement          # 收尾节点必须在释放节点之后
	DoneS
	<Done 槽>
	TraUntractable
```

```pi
SemK<任务名> String <任务名> Unlimited Common
SemRel<任务名> String SemRel<任务名> Unlimited Login
```

**三条硬约束（踩过，违反即整链静默不跑）**

1. `SemK<任务名>` 必须 **Common**，且值 = 任务键。Common 参数的叶子按键值在
   `0xFF00` 取项——引擎在捕获命中时幂等播种该项（`SeedInspireSemKeyItem`），
   项缺失会让释放节点构造抛异常 → 僵尸 Wait（map 体永不执行、无日志）。
2. `SemK` **不能声明为 Login**：Login 按初始值建项，值=任务键会与既有同名项冲突，
   部署 loginout 中断 → 后续 Login 项（`TitlePkg` 等）全不建 → 链首构造失败。
3. `SemRel<任务名>` 用**每解法唯一名 + Login**（不要共用 `SemRel`：共享输出槽
   并发占用会互踩）。释放节点放**倒数第二位**（在收尾 `CopyElement` 之前）。

**归档顺序（关键）**：`ws.sol.archive` 根写 `archiveSI`、数据从 `maxSI+1` 连续写
~22 个 SI；同组相邻 root（Calc 917544/545/546、MathInit 852008-011）必须
**降序**归档（`tools/_sem_rearchive_all.py`），升序会让先写解法的数据覆盖
后一个解法的根对象（loginout 字典被冲掉 → 链首 PD 构造失败）。

**判闭环**：`[SEM] acquire key=K` 与 `[SEM] release key=K` 成对出现；
`[SEM] release-node dom=2 k1=... sz=<键长>` 在 map 体入口打印。
日志镜像在 `svc_engine_crash.log`（web 派生 daemon 丢 stderr），跨运行累积，
排查前先停 daemon 删日志。


## 修订（期三十一）：图2 `Untractable` = 声明式启发占位符（前驱门控）

- 早前约定"链中静态 `Untractable` 前置毕迁普通 Pending、不被捕获、`.lan` 写不出 0x100"已修订：
  图2 `Untractable` 节点部署即 `QN_Untractable|QN_Inspire`（`SolutionFactorySecoundNodeStateConstruct`），
  先入不可行链；`BackPushQuestionFlowMap` 在全部图内前驱 `Processed/Success/Zero` 后晋升
  `QN_Pending|QN_Inspire`（晋升保 0x100，两处 `SetQuestionNodeState` 已改 `| (old & ~0x7)`）→ 被捕获-构建-替换为子任务链。
- 时序保证：启发节点**只有前驱全部落定才进挂起链**——子链读到的共享语境项
  已被前驱 `CopyElement` 写入（修掉"早捕获读到 Login 初值键叶"竞态，9+6=3838501022→15）。
- 写法不变：`<子任务键>( 入参名… ) 出参名 Untractable` 置于图2 相应序位；末链不声明即终止。
- 防御：`DbgCatchScanCore`/`BuildKeyed` heal-scan 亦做同款 ante 落定检查；投递占位符无前驱不受影响。

## 修订（期三十二）：主链集中派生——串行子链全部启发占位排在主链图2

- **症状/动机**：daisy 链式派生（CalcCompute 尾部抛 MathUIntInit、MathUIntInit 尾部
  抛 MathUIntInitB……）使捕获深度随链数膨胀；整个流程本为串行，主链应统一抛出
  全部子链。
- **写法**：主链 `.lan` 图2 尾部按执行顺序排全部子任务占位节点
  `<键>(入参…) 出参 Untractable`（均为「有前驱→Untractable」，前驱落定后自动晋升
  `Pending|0x100` 进捕获链）；各子链尾部**删除**其抛下家的 Untractable 节点。
  qflow `links` 从=主链各占位、to=各子链头（实证 5 link 全 from c0_*）。
- **共享参数免桥接**：子链 `.pi` 的入参槽改 `SuperIndex <主链输出SI> Common`
  （如 `InitSource=917520` 对应 `AOutS`/`InitSourceB=917521` 对应 `BOutS`）后，
  主链占位入参可直接写 `AOutS`/`BOutS`——按槽键匹配，省掉 `CopyElement` 桥接节点。
- **图2 节点数：32 上限已不成立（2026-11-29 复测更正）**。当年"33 节点 `stage_lan`
  空 error 失败、32 通过"的二分结论**已陈旧**：现行编译器实测 31/32/33/40/64/**100**
  节点全部 `ok=True`。CalculatorStart 当年把 31+4=35 删桥接压到 32，是为了过当时的
  限制，**不必再压**。仍建议单块 ≤ 32 节点，理由改成为可维护性（前端流图可读性、
  定位成本），超长时优先代数化简，其次按"解码/判定/汇总"分段。
- **坑**：文本工具改 `.lan` 易引入 **UTF-8 BOM**（原文件无 BOM）——`stage_lan`
  空 error 批量失败。先 `open(f,'rb').read(3)==b'\xef\xbb\xbf'` 检查。
  **CRLF 不是错误**（2026-11-29 实测：带 CRLF 的 `.lan`/`.pi` 编译 `ok=True`，
  词法层把 `\r` 视同空白）——仓库仍统一 LF 只为 diff 干净与工具链一致，
  排查 `stage_lan` 时**不要再把 CRLF 当嫌疑人**，唯一文件层原因是 BOM。
- **归档路径**：`lan`/`pi` 传**源文件路径**（daemon 自己读文件）；路径相对 daemon
  的 cwd（`x64/Release`）→ 用 `..\..\KRS\Data\KRS_Solution\xxx.lan`；
  `archiveSI` 槽被占报 `archive_si_unavailable`——先 `krs_merged_edit.py drop` 清槽。
- **验证配方**（dev 沙盒）：同步源 → 各库 `ws.sol.list` 确认槽位 → drop 旧档 →
  原位 archive → inspire.start → task.register/post CalculatorStart → step 泵；
  qflow 期望：主链含 5 个 `inspire=1` 占位全 done，links 5 条全 from c0_*，
  结果表单 `CalcResult/Answer` 值正确（3+4→7），0 seh/av 指纹。

## 修订（期三十三）：`ReleaseElement` 收尾与调试变量显示

- **`ReleaseElement` 是「写空值回共享项」**：它把语境项值槽清成空元素。
  在 task.register/启发流水线下，被释放的 Login 结果槽在**第二代**会让
  构造 PD `empty-get` 抛出 → 节点永久 tractable（期三十三已修：register
  时 Login 槽重播种字面量占位）。脚本**仍应保留 ReleaseElement 收尾**
  （不释放才是泄漏），引擎侧已兜住跨代。
- **调试视图**：终态变量快照里被释放槽显示空——前端变量面板现按名
  保留「最后有效值」并标注「已释放」。要看真实终态读 `sandbox.vars`，
  面板展示的是调试视图不是裸 EES 状态。
- **键即值自指项的判读**：`Unlimited` 语境参数的语境项键=`.pi` 第 3 列
  字面量元素本身（`OperandA UInt 6` 的项键是 `06 00 00 00`），值=键副本。
  诊断日志里 `k=\x06\x00\x00\x00` 不是腐化，是常量物化形态。
- **输出槽类型匹配**：`Result` 槽声明 `String` 但收 `UIntAdd/UIntSub` 的
  UInt 写入会留下混合字节值——数值结果槽优先 `UInt` 且各槽初值字面量
  互不相同（.pi Login 字面量按值去重共享存储，同值槽别名）。

---

## 7. `.lan` 的图块与节点数限制（期四十三实证，2026-11-29 复测更正）

**必记两条（现状）**：

1. **只认前两个图块**（第一块前置图、第二块后置图）。第三个 `{}` 块**静默丢弃**、
   **不报错**——实测"空/3 节点/2 节点"三块布局返回 `secondNodes=3`，第三块内容消失；
   "空/5 节点/2 节点"返回 `secondNodes=5`。症状是"明明写了却完全没生效"，
   排查 `.lan` 时先数一下有多少个 `{}`。
2. **32 节点上限已不存在**。早期二分的"33 失败、32 通过"来自旧编译器；
   现行编译器实测 31/32/33/40/64/**100** 全部 `ok=True`。**不要**为了"过 32"
   而删节点或拆方案。

- **`stage_lan` 的真实原因**（按命中率排序）：① 文件头 BOM；② 图块数不是 2；
  ③ 某节点缺行（参数树或状态词缺失）；④ 状态词拼写不在四个关键字内。
  **CRLF 不在其中**（实测 `ok=True`）。
- **定位手法**：写生成器批量产 n 节点同构 `.lan`（全部 `UIntAdd(P0,P1)→Rn`），
  逐 n 试编译——这条手法仍然有效，用于确认"是不是规模问题"而不是逐个手改。
- **仍建议单块 ≤ 32 节点**，但理由改为**可维护性**（前端流图可读、定位成本、
  归档对象大小）。超长时的处理次序：
  - **优先做代数化简**：本例用 `DistM1 + DistPPrem == Q1 + CoNeg1`（对 Mid*Pos∈{0,1} 恒等）
    等恒等式去掉了 4 个冗余节点；
  - 其次按「解码/求周延性」→「规则判定」→「汇总收尾」切段，每段一个 `.lan`，
    跨段用 `.pi` 参数交接（上一段输出槽 = 下一段输入槽，`Login`），
    段间用 `BootstrapPostIf(Engine 键) → 投递下一段键` 衔接（见 §2 收尾图模板）。
- **实证拆分**：三段论规则法判定 = `SyllogismStage1`（27 节点：解码 A/E/I/O 字母 + 周延性）
  + `SyllogismStage2`（32 节点：R1–R6 六规则 + 汇总），两段串起来 24 个经典有效式全对。
- **配套验证器**（可复用）：`tools/logic_lan_eval.py` 直接解析 `.lan` 并用
  `UIntAdd/Sub/Mul/Div/Mod/Less/Greater/ElementEqual/BoolAnd/Or/Not/CopyElement` 语义求值，
  与 `tools/logic_ref.py` 的参考实现交叉比对——**先验证脚本语义正确再提交编译**。
  注意 `UIntSub` 无符号：求值器要把负中间值记为违例（脚本会下溢），本例实测 0 处。

---

# 分层启发体系设计（期四十六，2026-11-19 实证）

**用例**：用户要「看到成体系的启发关系，通过层层启发到达功能实现」。
泛用结论下面逐条列，可直接照搬。

## 1. 边从哪里来（决定一切的机制）

前端的启发边**不是**比「子方案图1签名」（那条路已被证伪），而是：

```
父方案图2 写：  CalcPostKeyedTask ( Engine <键变量> ) <输出槽> <状态>
父方案 .pi 写：  <键变量> String <子方案名> Unlimited Common
→ 前端解出的边：   <父方案> -> <子方案>
```

> 关键：`<键变量>` 必须是 **`.pi` 里声明为 `String` 的变量**，且字面量
> **精确等于子方案名（不带扩展名）**。写错一个字就没有边，且**不报错**。

## 2. 三层标准形状（已验证可编译可归档可出边）

| 层 | 图1 | 图2 内容 | 例 |
|---|---|---|---|
| 应用/组合 | `(参数名…)` | 全是 `CalcPostKeyedTask` + 一个 `CopyElement` 收尾 | `ImGuiAppDashboard`（投 2 个） |
| 骨架 | `(参数名…)` | 同上，投 2–4 个下层 | `ImGuiShellFrame`（投 3 个阶段） |
| 阶段/叶子 | `(参数名…)` | **直接写原语映射名**（ImGuiInit / UIntAdd …） | `ImGuiStageInit` |

骨架与应用层的图2 **不要写真干活的原语**——否则层次混乱、且边变少。

## 3. 写作模板（直接复制）

```
# 应用/骨架层 .lan
{
	<SelfName>
	( Engine )
	<DoneSig>
	Pending
}
{
	CalcPostKeyedTask
	( Engine KeyChildA )
	PostChildA
	Tractable

	CalcPostKeyedTask
	( Engine KeyChildB )
	PostChildB
	TraUntractable

	CopyElement
	DoneS
	<DoneSig>
	TraUntractable

	BootstrapSemRelease
	( Engine SemK<SelfName> )
	SemRel<SelfName>
	TraUntractable
}
```

```
# 对应 .pi（注意：键变量的字面量 = 子方案名）
EmptyElement EmptyElement Null Unlimited Common
Engine SuperIndex 2 Unlimited Common
KeyChildA String <子方案 A 名> Unlimited Common
KeyChildB String <子方案 B 名> Unlimited Common
PostChildA String PostChildA Unlimited Login
PostChildB String PostChildB Unlimited Login
DoneS String <DoneSig> Unlimited Common
<DoneSig> String <DoneSig> Unlimited Login
SemK<SelfName> String <SelfName> Unlimited Common
SemRel<SelfName> String SemRel<SelfName> Unlimited Login
```

## 4. 硬约束（踩过的坑）

- **只认前两个块**；第三个块被**静默忽略**（不报错，见 §7）。单块节点数**已无 32 上限**
  （现行编译器 100 节点可编译），≤ 32 仅作可维护性建议。
- **每节点严格 4 行**：映射名 / 参数或 `EmptyElement` / 输出槽（**单个名字，不写括号**） / 状态。
  漏一行会**吞并后续节点且不报错**。
- **无 BOM**。带 BOM 会 `stage_lan` 批量失败；CRLF **不会**失败（实测可编译），
  仓库统一 LF 只为 diff/工具链一致。
- **`.pi` 必须 5 列**：`名 类型 值 语境 登录态`。3 列 / 2 列 / 登录态拼错均报 `stage_pi`。
  类型只有 `String/UInt/SuperIndex/Bool/EmptyElement`，登录态只有 `Login/Logout/Common/LoginOut`。
- **`lan`/`pi` 传的是文件路径**（daemon 自己读），相对 `x64/Release`。
- 需 `context` 参数，否则 `context_not_mounted`。

## 5. 验证配方

```
# 1) 逐份编译（期望 ok=True, first=1, second=节点数）
python tools/svc.py ws.sol.compile '{"context":60,"lan":"..\\..\\KRS\\Data\\KRS_Solution\\X.lan",
  "pi":"..\\..\\KRS\\Data\\KRS_Solution\\X.pi"}'
# 2) 归档
python tools/svc.py ws.sol.archive '{...,"name":"X","kbFolder":"..\\..\\KRS\\Monitor_KRS","kbOffset":2752512}'
# 3) 看边（前端，必须 --noproxy）
curl -s --noproxy '*' http://127.0.0.1:3789/api/v1/solutions/graphs
```

**断言**：`edges` 里出现 `<父> -> <子>`，且 `check.ok === true`。
实测（期四十六）：119 份方案、27 条边，ImGui 8 条、SubAgent 10 条，全部 ok。

## 6. 层次设计示例（ImGui，已落地 6 份）

```
ImGuiAppDashboard  （应用）
  ├→ ImGuiShellFrame  （骨架）
  │    ├→ ImGuiStageInit      （阶段：ImGuiInit）
  │    ├→ ImGuiStageFrame     （阶段：NewFrame→Begin→Text→End→Render）
  │    └→ ImGuiStageTeardown （阶段：ImGuiDestroy）
  └→ ImGuiDemoTrio  （组合）
       ├→ CounterWindow / FormInput / ListPanel （原有叶子）
```

## 7. 已知局限：层次「表达」完整，「执行」需另做桥接

尝试把 ImGui/SubAgent 原语加进 `SvcPMapUmsExtras`（ServiceEngine.cpp）让 .lan 节点
直接调用——**编译通过、`ImGuiInit` 节点实测能变 `done`**，但 `--sandbox` 下
`sandbox.inspire.start` 后进程崩：

```
[PMX] ImGuiInit sel=00007FFAE1CD73D0 ksz=24   # 指针在 ImGuiCore_Base.dll 地址空间
[MF] bad-free kind=FOREIGN(not from new/new[])  # 跨模块堆释放
```

根因：引擎私有 Map 表持有别的 DLL 的 `Map*`，Map 的析构/释放走发起模块的堆，
跨模块失败（台账铁律 8）。**不要把别个 DLL 的 Map 挂进引擎表**。
正确方向是宿主侧桥接（像 `SvcUiUmsBridge` 那样经函数指针转发
`SvcUMSCall`），而不是把 Map 指针交给引擎。已 revert（3a0bc87）。

---

# 期四十七（重要纠错）：启发占位符的正确写法与判据

## 症状

我上一期（期四十六）用 `CalcPostKeyedTask` 投递任务键来表达父子方案关系，
前端靠 `.pi` 绑定解出连线，**看起来完全正确**（27 条边、check 全绿），
但后端启发引擎根本不会把这些父子关系当作替换关系——因为那不是替换机制。

用户指正：**启发连接的匹配必须是「一个方案替换后问答流图（图2）中的启发性节点」
与「另一个方案替换前问答流图（图1）」的匹配**，只有这样后端轮询时才能被
自举构建捕获、替换成子任务链。

## 正确写法

父方案图2 里的启发节点 = **子方案图1 的逐字复制，仅状态不同**：

```
子方案图1：  ChildName  ( P1 P2 )  ChildOut  Pending
父方案图2：  ChildName  ( P1 P2 )  ChildOut  Untractable
```

三段必须**逐字相同**：方案名 / 参数名列 / 输出槽名。参数名写错一个字就匹配
不上，且**不报错**。

## 状态是判据（沙盒实证，最容易搞错的地方）

| 状态 | 引擎处理 | 结果 |
|---|---|---|
| `Untractable` | 部署即 `QN_Untractable\|QN_Inspire`；前驱全部落定后晋升 `Pending\|0x100` | **`inspire=1`，被捕获-构建-替换** |
| `TraUntractable` | 普通待前驱节点 | **`inspire=0`，永远不捕获** |
| `Pending` | 入口节点 | 只用于图1 首行 |
| `Tractable` | 可执行 | 叶子/工作节点 |

我两次踩错都是这个：先用 `CalcPostKeyedTask`（根本不是占位符），
再用 `TraUntractable`（状态对但不是占位状态）。

## 图1 必须以方案名开头

另一个隐藏坑：既有 ImGui 叶子脚本的图1 写的是
`MapSearcher / ImGuiEngine / WinHandle / Pending`——**没有方案名**。
这样父方案的占位节点根本找不到它。必须改成：

```
{
	CounterWindow                      ← 方案名
	( Engine )                         ← 参数名
	CounterDone                        ← 输出槽
	Pending
}
```

## 验证配方（必须跑沙箱，不能只看前端）

前端能画出连线**不代表机制正确**——我上一版前端 27 条边全绿
但后端根本不捕获。必须用沙箱看 `sandbox.step` 的 `inspire` 字段：

```
Service_Base.exe --sandbox --daemon
python tools/svc.py sandbox.inspire.start '{}'
python tools/svc.py sandbox.task.register '{"name":"<Top>","stem":"<Top>"}'
python tools/svc.py sandbox.task.post '{"name":"<Top>","count":1}'
python tools/svc.py sandbox.step '{}'   # 看 chains[].nodes[].inspire
```

期望：占位节点 `inspire=1`，前驱落定后状态从 `untractable`
→ `done`（已被捕获-构建-替换），`links` 出现 `from=父节点 to=子链头`。

实测（期四十七）：`ImGuiAppDashboard` 的 `ImGuiShellFrame` 占位 →
`inspire=1` / `done` / links 4 条。

## 前端边判定同步改

`前端网页/app/server/kernel-adapter.js` 的 `_buildSolutionGraphs`：

```js
// 错误（已删）：POST_OP + .pi 绑定展开任务键
// 正确：图2 中 label == 另一个方案 stem 的节点 → 连边
if (n.label && n.label !== it.stem && stems.has(n.label)) {
  it.placeholders.push({ label: n.label, sig: sig(n) });
}
// 建边时校验三段签名一致： ph.sig === 子方案.parentSigs[0]
```

## 清理归档残留（`kb.obj.remove` 不够）

`kb.obj.remove` 只清活动语境，**不删磁盘文件、也不清 merged.txt 字典槽**。
`ws.sol.list` 扫的是文件 + 字典槽，所以会继续列出。完整清理三步：

```bash
# 1) 删散文件
python -c "按 SI 范围 rm KRS/<lib>/<SI>.txt"
# 2) 删 merged 字典记录（官方工具）
python tools/krs_merged_edit.py list KRS/<lib>
python tools/krs_merged_edit.py drop KRS/<lib> <si>,<si>,...
# 3) 重启验证
python tools/svc.py ws.sol.list '{"context":<ctx>}'
```

**注意**：drop 必须精确给 SI，给大范围会连库自身记录一起删。
实测：误用 `range(3866664,3866936)` 把 211 条删到 18 条（只剩库自身）。

## 补充（期四十八）：启发占位符的状态取决于「有无前置」

**前一期只说了「本来就是用 `Untractable`」，不够。完整判据：**

| 图2 启发占位 | 状态 | 理由 |
|---|---|---|
| **无前置**（图2 首节点） | **`Pending`** | 部署即进挂起链，立刻可被捕获 |
| **有前置** | **`Untractable`** | 先等前驱全部 `Processed/Success/Zero`，然后晋升 `Pending\|0x100` |

**为什么无前置写 `Untractable` 会卡死**：晋升条件是「图内前驱全
落定」。图2 首节点没有前驱，不会有任何事件触发晋升，于是它
永远停在 `untractable`，后面整条链一步也没走。实测就是「整个链路
卡死在开头」。

**实测对比（同一份 `ImGuiAppDashboard`，只改首占位状态）**：

```
# 旧：首占位 Untractable
ImGuiAppDashboard  pending  inspire=1   ← 卡在这里，links 0

# 新：首占位 Pending
ImGuiAppDashboard  done     inspire=1   ← 展开完成
ImGuiShellFrame    done     inspire=1   ← 被捕获并展开
ImGuiStageFrame    done     inspire=1   ← 再下一层被捕获
ImGuiStageTeardown untractable          ← 有前置，等前驱（正确）
links 9
```

**审阅脚本（建议每次改完都跑）**：扫所有 `.lan` 的图2，对每个
「label 是另一个方案名」的节点检查状态：

```python
for gi, node in enumerate(nodes_of_graph2):
    if node.label in stems and node.label != stem:      # 启发占位
        want = "Untractable" if gi > 0 else "Pending"    # 有前置 / 无前置
        assert node.state == want
```

## 并发归档的环境坑：内存探针表满

反复归档/删除会积累内存探针表，达到上限后 daemon 崩溃：

```
[MP] live table FULL n=8388608 tomb=0
[MPS] skip-shrink old=384 new=82 lost=303   ← 丢失 303 个对象
[FATAL] code=0xC0000005
```

**规避**：大批量归档时用 `QA_MEMPROBE=0` 启动 daemon：

```bash
QA_MEMPROBE=0 ./Service_Base.exe --daemon
```

**归档残留彻底复位**（比逐个 remove 可靠）：

```python
# 1) 从备份恢复库自身 18 个对象（SI range(3866624,3866647)）
# 2) 删掉所有非基线散文件
# 3) krs_merged_edit.py drop 所有非基线 SI（先 list 取全部，再差集）
# 4) 重启 → ws.sol.list 应为 0 → 一次性归档全部方案
```

实测：一次性归档 19 份得 19 条无重复，SI 连续。

---

# 脚本驱动 ImGui 图形界面（期四十九，实证跑通）

**结论**：图形界面的启动/运行/关闭可以完全由 `.lan` 完成，不需 C++
直接调 imgui。已验证完整链：

```
ImGuiInit → ImGuiNewFrame → ImGuiRender → ImGuiDestroy
  → CopyElement → BootstrapSemRelease
chain=done，7 节点全 done；WinHandle=1 FrameOk=1 Rendered=1
```

## 四个静默失败的坑（不报错、极难察觉，必须背下来）

### 1. 参数个数必须等于签名长度

`ImGuiInit` 签名是 `"uusu"` → **必须 4 个参数**。写 3 个时节点停在 `tractable`
不动，既不报错也不失败。

```
ImGuiInit  ( WinW WinH TitleS WinFlag )   ← 对：WinFlag 是第 4 个
ImGuiInit  ( WinW WinH TitleS )           ← 错：永远 tractable
```

### 2. 输出槽类型必须等于原语返回类型（最隐蔽）

声错时不仅写出异常尺寸（实测 `size=16843005`），**更还会让前驱依赖建不起来**
（`ante=[]`），下游节点全被卡。

对照实证（同一份方案，只改 `GameOk/Rendered/Destroyed` 的类型）：

```
全 UInt  → ImGuiRender=wait   ante=[]    ← 链断
改 Bool   → ImGuiRender=done   ante=[17]  ← 立刻贯通
```

已确认的类型对应：

| 原语 | 返回 | .pi 声明 |
|---|---|---|
| `ImGuiInit` | 句柄 UInt | `UInt` |
| `ImGuiNewFrame` / `ImGuiRender` / `ImGuiDestroy` / `ImGuiIsValid` | Bool | `Bool` |

### 3. 图2 末尾必须有 `BootstrapSemRelease` 收尾

缺它时各节点都 `done` 但**链状态停在 `waiting`**，不结束。
补上后 `chain=done`。

### 4. `.pi` 字面量不能含空格

`TitleS String Q_A GuiTitle` 会让字段错位 → 归档报 `stage_pi`。
值必须是无空格单 token（用 `GuiTitle` 这样的符号名）。

## 两个阻挡脚本驱动的引擎缺陷（已修）

### A. `SandboxSegFolder` 硬编码段表缺新库

症状：`sandbox.task.register{archive:SI}` 崩溃 `0xC0000005`。
根因：段表只列 11 个段，`0x3B0000`(Monitor_KRS) 不在→ 返回 nullptr
→ `MaterializeSandboxSLM` 失败 → 后续对空 SLM 解引用。
修法：新增 `SandboxSegFolderByFile(ArchiveSI)` 扫 `KRS\*\<SI>.txt` 反查，
硬表查不到时兜底（**新库自动支持**，不必再手工加段）。
定位手法：`QA_DIAG=1` 看 `[REG] s1/s2 pre-mat/s3...` 分段，崩溃点在哪两段之间就一目了然。

### B. `ServiceRouteDomainFunction` 深拷贝 AV

症状：任何新方案投递后**永远停在 pending**，不展开。
根因：它把路由表条目的 name/SLM 深拷贝进 BKDom 时对 SLM 异构
结构调 `DeepCopyElementFunction` → AV；它抛的是 **SEH 不是 C++ 异常**，
所以现有 `catch(...)` 接不住，整个 step 被打断。
定位凭据：`[AMD] av=0xC0000005 ... fn=Q_A::ServiceRouteDomainFunction+0x0`。
修法：`__declspec(noinline) SvcRouteDeepCopyGuarded` 用 `__try/__except` 包住，
失败回退浅绑定（`|=`）。

## 5. 插件原语让脚本能调的正确做法

不能把别个 DLL 的 `Map*` 直接挂进引擎私有表（跨模块堆释放
`[MF] bad-free kind=FOREIGN`）。在 `ServiceEngine.cpp` 定义**同模块转发 Map**：

```cpp
static bool SvcUmsFwd_ImGuiInit(Element& D, Element& R) {
    return SvcUMSCallPublic("ImGuiInit", D, R);   // 按名去 UMSO 调真 Map
}
static Map SvcUmsFwdMap_ImGuiInit(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInit);
// 登记进 KRSPDZ_PMapSet（跨模块只发生调用、不发生释放）
```

已覆盖 72 个（ImGui 上下文/窗口/控件/画布/样式/注入、UiRender 树、SubAgent）。
注意 `SvcUMSCall` 在 `ServiceDaemon.cpp` 的**匿名命名空间**（内部链接），
跨 TU 需在文件作用域加 `SvcUMSCallPublic` 薄转发。

## 6. 验证配方（直接复制）

```bash
# 沙盐启动（必须单实例，多实例会互相干扰制造假崩溃）
taskkill //F //IM Service_Base.exe; sleep 3
QA_MEMPROBE=0 ./Service_Base.exe --sandbox --daemon      # 大批归档必加 QA_MEMPROBE=0
python tools/svc.py service.ping '{}'
python tools/svc.py sandbox.inspire.start '{}'
# 归档 + 注册 + 投递 + 泵
python tools/svc.py ws.sol.archive '{"context":60,"lan":"..\\..\\KRS\\Data\\KRS_Solution\\X.lan",
  "pi":"...X.pi","name":"X","kbFolder":"..\\..\\KRS\\Monitor_KRS","kbOffset":2752512}'
python tools/svc.py sandbox.task.register '{"name":"X","archive":<si>}'
python tools/svc.py sandbox.task.post '{"name":"X","count":1}'
python tools/svc.py sandbox.step '{}'     # 期望 chains[].state=done
```

**必看 `sandbox.vars`，不只看节点状态**：节点显示 `wait` 但 vars 里返回值
已是 1，说明它已执行完，只是前驱依赖没连上（见坑 2）。
全部变量都是 1 时要怀疑是不是真的写进去了——正常情况下 WinHandle 应为句柄值。

**`allow_post.txt` 是 fail-closed 白名单**：不列入的键一律拒投递，
新方案调试前先加进去，否则看到的是「投递成功但不展开」的假象。

## 期五十：帧循环的退出条件（门控）

### 症状

自投递帧循环的链数**无限增长**，每一轮测试都更慢、判断更模糊：

```
r0  ['done','posted']                  n=2
r9  ['done','done','done','done']      n=6     ← 还在涨
```

### 先分清是脚本问题还是引擎问题

**判据只有一个：`.lan` 里有没有门控**

```bash
grep -cE "If|Bool|Continue" <方案>.lan     # = 0 就是无条件抛链
```

`.lan` 没有算术、没有比较原语，脚本**写不出**「第 N 帧后停」。所以
「链无限增长」既可能是脚本无条件抛链，也可能是引擎不给手段——先确认
`BootstrapPostInspireQuestion` 有没有条件版。

实测：**只有同键去重（限流），没有次数上限（限次）**。

### 同键去重的边界（容易误判成"已收敛"）

`BootstrapPostInspireQuestion` 扫 Pending 链，同 MI 的 `0x100` 占位符
≤1。所以**单键自投**链数会稳定：

| 写法 | 链数 | 说明 |
|---|---|---|
| 双键乒乓 A↔B | r0=3 → r9=6 持续涨 | 每帧键不同，去重永不命中 |
| 单键自投 | r0=2 → r9=**3 稳定** | 去重生效，但**一帧只能一个实例** |

单键自投「能用但慢」：一帧一个实例，QaGui 单线程逐帧倒也够用。
需要多帧并发 + 可退出，就得加引擎门控。

### 修法：`BootstrapPostInspireQuestion` Domain[3] = MaxFrames

```lan
BootstrapPostInspireQuestion
( Engine SelfKey DupKey MaxFrames )     ← 4 个 Domain 元素
Repost
TraUntractable
```

```cpp
// Domain[3]=MaxFrames（UInt，0/缺省 = 不限）。按任务键计数，
// 第 MaxFrames 次投递后停止再投，Range 回 UINT_MAX。
unsigned int MaxFrames = GetEleOrderSize(Domain) > 3 &&
    GetEleOrder(Domain, 3).Size == sizeof(unsigned int)
    ? GetUIntElement(GetEleOrder(Domain, 3)) : 0;
```

指纹（**无条件输出**，不走 `QA_DIAG`）：

```
[PQG] gate-stop key=UiFramePage n=6 max=6
```

计数表是文件级 `BsPostGateCount`，`sandbox.inspire.start` 时经
`BootstrapPostGateReset()` 清空——否则同 daemon 内重跑同键方案会被
上轮计数**立刻拦停**（表现：一投就 `done`，一帧都不跑）。

### 构建段如何"只吃筛选结果"（2026-11-21，期五十九）

三段中最后接通的一环：**投递给的是问题，构建段要的却是解法管理器（SLM）**。

`BootstrapBranchCandidateSelect`（Domain = `{BEPD, 问题键}`，Range = 条目序号
或 `UINT_MAX`）把"问题键 → 候选条目"做成了语义明确的判定：

| 条目状态 | 结果 |
| --- | --- |
| `AllowLoad == false` | 跳过（休眠候选只有筛选段能唤醒） |
| `KeyInformation` 为空 | 跳过（恒通条目不能参与构建，否则抢走所有按名查找） |
| 键域（序） | 任一元素与问题键相等即命中 |
| 单值 | 相等即命中 |
| 多命中 | 取序号最小的一条（确定性收敛） |

宿主侧接线：`SvcBSDMFindSLMInner` 在按名（SMIMD）失败后回退到候选字典，
命中即把该条目的 `SolutionInformation` 当 SLM 交回自举层，并打
`[BEPD] branch hit cand=<序号>`。

**关键设计取舍**：空键域条目在**构建路径**上一律不参与。已有两张恒通页
（服务自举循环页）键域为空，靠这条"排除"它们才不会被问题键抢走，
新路径对旧行为因此完全惰性——可以放心先接线，再逐个迁移投递。

### 迁移一条投递的最小形态（已验证的判定，脚本侧待做）

```
CalcParseExpr  →  只产出**符号**（不再把符号翻译成方案名）
分支控制节点   →  FilterApplyAllowLoad ( BSDM 候选页SI Mode3 符号 )
投递节点       →  BootstrapPostInspireQuestion ( Engine 符号 )      ← 给问题
构建段         →  按键查 SMIMD 失败 → 回退候选字典 → 命中条目即建该候选
```

节点自检：

```bash
Bootstrap_Base/x64/Release/Bootstrap_Base.exe filter
#   FilterAllowLoad: PASS（9 项）
#   BranchCandidateSelect: PASS（5 项）
```

### 迁移实战记录：一次未完成的 Calc 迁移（2026-11-21，期六十）

按"投递只给问题"改 Calc 分支时，前三步都跑通、第四步卡住，**已回退到工作态**。
记录在此，避免下轮重踩。

**跑通的部分**
- `CalcParseExprFn` 改为只产出符号（`K = std::string(1, OC)`），不再把符号翻译成方案名；
- 5 个算符候选（`CalcIntAdd/Sub/Mul/Div/Mod`）通过 `MaterializeSandboxSLM` **全部物化成功**，
  按 `{SI, SolutionInformation=SLM, KeyInformation=符号}` 登录进 BEPD（`[CB] branch
  candidates logged=5`），登录后全休眠；
- 候选 SLM 记进进程内表 `符号 → SLM`，配合"当前放行符号"可由 `SvcBSDMFindSLM` 回给构建段。

**卡住的部分**
- 把 BEPD 挂成 **自举 BSDM 的一页**失败：`LoginBootstrapSolutionDictionariesManagerFunction`
  之后 `SelectBootstrapSolutionDictionariesManagerFunction` 恒返回 `UINT_MAX`
  （`[CB] page addr=4294967295 end=6`）。同一个自举 BSDM 上，服务自举循环页
  （SI 164161）是能登记的，说明不是"BSDM 不可页方式登记"的普遍问题，
  而是**页超索引的合法性/段约束**（自举语境 0xFF00 的页键有取值范围或需先 defragment）。
  下轮先用 `BootstrapAdoptSolutionKeys`/`DefragmentBootstrapSolutionDictionariesManager`
  或换一个"已存在页的 SI"再试，并打印 `Select` 前后的 `End/EmptyNumber`。
- 因为页登记失败，`CalcPostKeyedTask` 的按名解析（`DbgDictFindKey` 只遍历 BSDM 页）
  也找不到符号 → 返回 false → 链停在投递点（e2e 卡到 700 步）。

**结论与下轮起点**
- 先解决"自举 BSDM 页键登记"，再谈候选字典进字典；
- 临时替代方案（可先验证语义）：筛选段把选中的 SLM 交给进程内表，构建段按
  "放行符号"取 SLM —— 这条路已写好并编译通过，只差投递节点不再要求按名解析。

**回退方法**（本次用过，可靠）：`git checkout -- Service_Base/h.cpp/ServiceEngine.cpp`
后重编，沙盒 `3+4=7` 立即恢复。

### 迁移卡点的三个实证（2026-11-21，期六十一）

**1. 自举 BSDM 新建页登记不进去，但"追加到已有 BEPD 页"可行**

```
新建页：Login(PageSI=0x28154) → Select 恒 UINT_MAX      [CB] page addr=4294967295 end=6
追加：  找到 BSDM 里已有的 BEPD 页 → 逐条 Login        [CB] login i=0..4 ok=1 end=2..6
```
结论：**别新建页**，用 `SvcCalcBranchFindPage` 那种"扫 BSDM 找第一张 BEPD 页再追加"
的方式，并记下 `base = 登录前的 End`，筛选段只动 `[base, base+N)`，
页里原有条目（如自举循环页的恒通条目）一律不碰。

**2. "选择要先放行、放行又要先选择"的死锁**

选择原语原本只认 `AllowLoad == true`，而候选登录即休眠 → 全被跳过：

```
[FLT] calc-branch sym=+ no-candidate hit=4294967295    ← 5 条候选全休眠
```
修法：`BootstrapBranchCandidateSelect` 的 `Domain[2]`（可选）=1 → 忽略 AllowLoad
（筛选语义）；不传/0 = 只认放行（构建语义）。已落码并有单测。

**3. 改运行时行为时，别只拷 exe**

本轮排查里我一度只复制 `Service_Base.exe`，而改动在 Bootstrap 层——虽然全树
不存在 `Bootstrap_Base.dll`（说明是静态链接，exe 里已含），但**只拷 exe 会漏掉
其他工程产物**（如 `QaGui.exe`、`Workshop_Base.dll`）。改完一律按
`x64/Release` 全量同步，或直接打包再测。

**仍未完成**：补上筛选语义后，engine 侧按符号仍查不到候选（`[FLT] ... no-candidate`），
下轮先在筛选段里逐条打印 `KI.Size/KI 字节/AllowLoad/End`，确认传进选择原语的
`Domain` 是不是三元素（历史教训：`NewOrderedPair` 与 `UIntNewElementOrder` 顺序
写反会让域退化成两元素，`Domain[2]` 读不到，表现正好是"筛选模式不生效"）。

## 工作方式强制项：长任务一次做完（2026-11-21）

迁移类任务（改引擎能力 → 改脚本/数据 → 编译 → 沙盒回归 → 双环境验证）**默认一次
会话做到底**，不要拆成"先补能力、下轮再迁移"：

- 动手前写死判据（如 `Bootstrap_Base.exe filter` 全 PASS +
  `3+4=7/12/3=4/7%4=3/12-5=7`），收尾逐条跑；
- 只允许两种停止：验证失败且已回退到可工作态（并给出下一条要打的日志/断点）、
  或需要用户决策；
- 「能力已备、尚未启用」「下轮从这里接」不算交付；
- 优先把**一条投递**的"捕获→筛选→构建"端到端打通，而不是横向铺一半。

### 期六十二：筛选段读字典页的两个硬结论

本次继续迁移时把诊断打细了，得到两条确定的结论（都留了指纹）：

**1. 域元素数是对的，问题不在域**

```
[CBX] domsz=3     ← 三元素域 {候选字典, 符号, 1=筛选语义} 没退化
```

**2. 缓存的字典页视图会悬空，必须每次重查**

```
[CBX] domsz=3  [GV] av=addr=FFFFFFFFFFFFFFFF write=0     ← 读缓存视图直接 AV
```
把"注册时缓存 BEPD 视图"换成"每次调用 `SvcCalcBranchFetchBSDM` +
`SvcCalcBranchFindPage` 重新定位"之后，AV 消失，但出现：
```
[FLT] calc-branch sym=+ no-page
```
即**注册时能扫到页、投递时扫不到**。说明该轮 BSDM 里那张 BEPD 页已经不在
（页数组被整理/重建，或投递所处轮次的 BSDM 与 inspire.start 轮次不是同一个实例）。

**下轮唯一动作**：在 `SvcCalcBranchFindPage` 里逐页打印
`P / PEnd / PgSize / Dict 是否 BEPD / DictSI 是否空`，并在注册末尾与投递首轮各打一次
BSDM 的 `KeySpace/End/PageSize`——三行日志就能判定是"页没了"还是"扫的是另一个 BSDM"。
在此之前不要再用静态视图缓存字典页。

### 期六十三：候选字典页在投递轮取不到 BSDM（本轮已定位到这一步）

本轮按"自己提的动作必须本轮做完"把诊断全部执行完，结论层层收窄到**一个点**：

```
[CB] branch candidates logged=5 base=0 page=1      ← 注册轮：字典建成、页也挂上了
[FLT] calc-branch sym=+ no-page                    ← 投递轮：EnsurePage 返回 false
```

排查顺序与每一步的结论（都已实测）：

1. **域元素数**正确（`[CBX] domsz=3`），排除"域退化"；
2. **缓存的页视图悬空**：读它直接 `[GV] av=addr=FFFFFFFFFFFFFFFF`，改为每次重查；
3. **二分定位不可靠**：`Login` 之后 `Select` 恒 `UINT_MAX`（页数组顺序不是排序态），
   改为**线性扫描** `BSDM_DictionariesSuperIndex`，页能定位到了（`page=1`）；
4. **投递轮 `DbgFetchBSDM(Eng)` 取不到 BSDM**：注册轮同一个调用是成功的，
   投递轮的 `Eng`（`CalcPostKeyedTask` 的 `Domain[0]`）上取不到 EES/BSDM，
   而 EnsurePage 的第一个失败返回就在这里（日志里既没有 `ensure-page gave up`、
   也没有 `no candidate dictionary page`，说明还没走到定位就返回了）。

**下轮第一条断点**（一行就够）：在 `SvcCalcBranchEnsurePage` 入口打印
`Eng.KeySpace / Eng.Size / EES.KeySpace / BSDM.KeySpace`，并在
`CalcPostKeyedTaskFn` 里对照打印它自己构建 Env 时用的那套值——
两条一比就知道投递轮的 `Eng` 是不是缺 `KRSPDZ_EES`（若是，改用
`gSandboxStepEngine`/注册轮存下的 Env 作为取 BSDM 的来源）。

**本轮状态**：改动已 `git checkout` 完整回退，沙盒 `3+4=7` 复测通过；
规则「自己提出的下轮动作必须本轮执行」已写入 AGENTS.md 并生效。

### 期六十三·更正：投递轮的 BSDM 取得到，失败点不在这里

期六十三的推断已用实测推翻，更正如下（避免下轮按错误结论走）：

```
[CBY] key=CalcIntAdd engks=000002181E1F9F40 engsz=160
      eeks=000002181716EA20 bsdm=1 bsdmks=000002181E61CEE0
```

投递轮 `Eng` 的 `KRSPDZ_EES` 非空、`DbgFetchBSDM` **返回成功**、BSDM 键空间非空。
所以 `SvcCalcBranchEnsurePage` 的失败**不是取不到 BSDM**，只剩两种可能：

1. `SvcCalcBranchBEPD()` 静态在投递轮为 null（Init 里建的那个没活到这一轮，
   或 Init 走的是另一个模块实例）；
2. 取到了 BSDM 但 `SvcCalcBranchLocatePage` + `Login` 六次尝试都没拿到页，
   而"gave up"那行没打出来（说明在此之前就 return 了）。

**下轮第一行断点**（已确认取 BSDM 没问题，所以直接打这两个）：
在 `EnsurePage` 里 `Element& BEPD = SvcCalcBranchBEPD();` 之后立刻打印
`BEPD.KeySpace / BEPD.Size / 是否 BEPD 类型`，以及 `SvcCalcBranchLocatePage`
返回的 Address——两行就能判定是 (1) 还是 (2)。

### 期六十四：诊断打不出来 = 跑的不是刚编的二进制（本轮最重要的一条）

本轮连续 6 次"改 → 编译 → 沙盒实测"，最后一步加了 `[CKW]` 打印（无条件执行），
**一行都没出现**，但同一函数的 else 分支 `[FLT] ... no-candidate` 正常打印。
这说明：**正在运行的 Service_Base.exe 不是刚编译出来的那个**。此后所有"改了没效果"
的结论（含我前面几轮的推断）都要打折扣。

下次做迁移前，先做这条**二进制一致性预检**（30 秒，能省掉几小时）：

```bash
md5sum Service_Base/x64/Release/Service_Base.exe        前端网页/app/data/sandbox/dbg/x64/Release/Service_Base.exe        前端网页/app/data/sandbox/dbg/Service_Base.exe 2>/dev/null
tasklist | grep -i service_base      # 有几个实例？父进程是谁？
grep -a "start:" 前端网页/app/data/sandbox/dbg/qa_out.log | tail -3
```
已知的两个坑：
1. 沙盒根目录 **也有一份** `Service_Base.exe`（2.7MB，旧），`x64/Release` 下另一份
   （3.0MB）——守护进程被 web 服 keepalive 重新拉起时，用哪一份取决于它的启动参数；
2. `LINK : fatal error LNK1201` 说明有进程占着 pdb，此时**链接没成功**，
   后面拷的仍是旧 exe——必须 `taskkill /IM Service_Base.exe` 后再编。

**纪律**：每次实测前先比 md5 + 确认唯一实例（`[INST] another daemon already owns`
是单实例互斥的提示），再谈"改了没用"。

### 期六十五：`Bootstrap_Lib.lib` 有两份，一份陈旧

```
Bootstrap_Lib/x64/Release/Bootstrap_Lib.lib    ← 构建产物（新）
x64/Release/Bootstrap_Lib.lib                  ← 仓库根的副本（陈旧，Nov 16）
```
`Service_Base` 通过 ProjectReference 拿前者，但**打包/其它工程可能按 `x64/Release`
里的副本链接**。凡改 `SolutionBootstrap.cpp`（筛选/候选字典/log 全在这里）之后，
务必：

```bash
cp Bootstrap_Lib/x64/Release/Bootstrap_Lib.lib x64/Release/Bootstrap_Lib.lib
md5sum Bootstrap_Lib/x64/Release/Bootstrap_Lib.lib x64/Release/Bootstrap_Lib.lib
```
否则会出现"单测（Bootstrap_Base.exe 静态链新库）全 PASS、服务端行为却是旧的"
的诡异组合。

### 期六十五·补：诊断打不出来的第二种可能——插到了别处

`[CKW]` 这类诊断加进去却不打印，除了"跑的是旧进程"（期六十四），还有第二种：
`python` 按字符串替换时命中了**同名代码的另一处**（同一文件里 `unsigned int Hit =
GetUIntElement(Out);` 不止一处）。加完必须 `grep -an` 确认落在目标函数里，
并顺手打印一个**只在目标分支才会出现的**标识（如 `[CKW] f=%s`，带函数名）。

### 验证配方

`.lan` 里的 `Domain[2]`（DupKey）置非零可以**绕过去重**，单独验门控：

```
UiGateTick2:  Tick2Dup=7  Tick2Max=5
→ 链数 2→6 后稳定 50+ 轮，日志 [PQG] gate-stop n=5 max=5
```

必须这样分离变量：Dup=0 时收敛可能来自去重，看不出门控是否工作。

### 最隐蔽的坑：`.pi` 同值 Login 共享存储会污染 DupKey

```
FpDup    UInt 0   Login
FpRepost UInt 0   Login      ← 初值相同 → 指向同一块存储
```

`FpRepost` 被投递写入 1 后，`FpDup` **跟着变 1** → `Domain[2]` 非零 →
**同键去重被静默绕过** → 帧循环重新无限抛链。

**所有 `Login` 槽必须给互不相同的初值字面量**（`0`/`3`/`4`/`5`…）。
这条在 §3「共享槽与所有权」已有记载，但它在**门控/Dup 这种语义槽**上
最容易漏——因为看起来"只是个开关，0 就行"。

判定手法：`sandbox.step` 看 `vars`，若声明为 `UInt 0` 的开关变量
运行后变成 1，而它**没被任何节点写过**，就是撞了同值共享。

### 收敛的实际形态

链数不会收敛到 1，而是 **MaxFrames+1 条全 done**：

```
UiFramePage（MaxFrames=6）跑完：
7 条链，全部 done，覆盖 6 次 Begin/Text/Separator/Text/End/Render/Destroy
```

已完成的链不会被回收，所以判据是「条数不再增长且全部 done」，
不是「只剩一条」。


## 期五十一：双端验证与 QaGui 委托模式（2026-11-19）

### 双端验证的配方（可复制）

帧循环门控必须在**两端各自独立**跑出同样的收敛，才算完成：

```powershell
# 开发侧
powershell -File tools/package-service.ps1 -Ver W5.33
powershell -Command "Start-Process x64\Release\Service_Base.exe -ArgumentList '--sandbox','--daemon' -WorkingDirectory x64\Release -WindowStyle Hidden"

# 打包侧（关键是交换目录也跟着切）
$env:SVC_EXCHANGE_DIR = "dist\Q_A_Service_W5.33\KRS\Service_Exchange"
# 脚本目录也要指向 dist，否则测的是仓库里的 .lan 而不是包里的
```

判据三条：稳态链数一致、`[PQG] gate-stop key=... n=... max=...` 两侧都有、
exe 的 md5 两侧一致。**只看开发侧通过就交付属违规**——打包侧的 KRS
是副本，脚本可能是旧的。

### `sandbox.step` 单步 164ms 是硬约束

实测（各 15 次）：min=161 / med=164 / max=168 ms。这意味着：

- 任何「在渲染帧里同步泵一次」的设计都被钉死在 6 FPS；
- 泵必须独立线程，主线程只读快照（QaGui 的 `--delegate` 就是这么做的）；
- 长跑验证要给足时间：headless 无 vsync，300 帧不到 200ms 就跑完，
  泵来不及推进 → 需要 `--frame-sleep`。

### 脚本的 ImGui 窗口在 daemon 进程里，GUI 拿不到

`ImGuiInit` 的 Domain[3] 非 0 时走真窗口分支（`CreateWindowExW` + DX11/WARP），
但这个窗口属于 **daemon 进程**。脚本每帧 Init→Destroy，窗口也是每帧建销。

所以「QaGui 退化为纯递交+泵」不能理解为「GUI 显示脚本建的窗口」。
正确切法是：**脚本算「这一屏该有什么」，GUI 在自己进程里用 DSL
（`UiFrameFromSpec`）画出来**。进程边界不动。

### QaGui 委托模式踩的三个坑

1. **投递早于 Start**：`Post()` 若依赖 `Start()` 设置的成员，dir/key 会是空串，
   症状是 `elapsed=0ms` 的「立即超时」——不是 daemon 慢，是路径为空。
   参数必须显式传进 `Post`。
2. **载荷键带尾 NUL**：`StrPkgN` 打包时 `Size = len+1`，直接 `Stream == "qflow"`
   永远不相等，`qflow` 被判 nil、链数恒 0。必须剥尾 NUL 再比。
3. **宏不能加命名空间前缀**：`GetUIntElement` / `GetEleOrder` 是宏，
   `Q_A::GetEleOrder(...)` 直接编译失败；而 `EmptyElement` 是变量、必须加前缀。
   宏展开里有裸 `Element`，所以头文件要在 `using namespace Q_A;` 之后 include。

### 仍在的问题（下一步从这继续）

链已解析、`UiFrameFromSpec` 建树成功，但链节点没有全部渲进界面
（`drawn` 只从 5 增到 6）。快照写回与界面读取之间还有一环没对齐。


### 期五十一·补：委托模式跑通的最后一环（尾 NUL！）

上一轮卡在「链日志有值，但 BuildDsl 只看到空链」。根因还是尾 NUL，
只是这次藏在**链键比较**里：

```cpp
if (const std::string* K = Field(C, "key")) Cs.Key = *K;   // 含尾 NUL
...
if (C.Key == Key_) Keep.push_back(C);                      // 恒不成立
```

`printf("[%s]", C.Key.c_str())` 打到 NUL 就停，所以日志里
`chainkey=[UiFramePage] want=[UiFramePage]` 看起来完全一致，
**这个坑靠看日志发现不了**。必须按长度比或先剥 NUL。

修法：统一 `KeyStr(std::string)` 剥尾 NUL，`ParseStep` 取
key/state/label 三个字段时都过一遍，链键比较用 `SameKey`。

修好后 drawn 立刻从 5→6 变成逐级增长：

```
3 → 14 → 26 → 37 → 48 → 59 → 70 → 81（稳定）
```

81 = 3（标题/状态/分隔）+ 7 条链 × 11 节点 + 1，与帧循环收敛的 7 条链吻合。
**这条「drawn 应该等于多少」的算式是判断画没画全的最快办法。**

### 排查这类问题的顺序（已验证有效）

1. 先确认投递成功（`[DELEG] post ok`）——失败时 `elapsed=0ms` 是参数为空，
   不是 daemon 慢。
2. 再确认 `qflow` 拿到了（`FieldNode` 返回非 nil）。
3. 再确认链被解析（`chains=N`）。
4. 再确认链**没被过滤掉**（这里是本轮的真凶）。
5. 最后才怀疑 DSL 解析。

前四步任一失败，表现都是「界面停在等待方案展开」，非常容易误判成
「UI 层不支持」。**逐层打印，不要跳步**。

### 双端验证已固化为一条命令

```bash
python tools/verify_delegate.py dev
python tools/verify_delegate.py dist W5.34
```

判据：投递成功 + drawn 有增长 + 末段稳定 + daemon 有 gate-stop。
两侧实测完全一致（first=3 / peak=81 / tail=[81×5]）。

## 期五十三：方案连接关系的两套机制，与归档性能的两个坑（2026-11-19）

### 连接关系有两类，必须分开算

审阅「前端拿到的方案是否涵盖运行界面所需」时，最容易只查一类：

| 类型 | 载体 | 时机 | 语义 |
|---|---|---|---|
| 占位 placeholder | 图2 里放一个 **label == 子方案名** 的节点 | 构建期 | 被「捕获-构建-替换」成子任务链 |
| 投递 post | 图2 里的 `POST_OP` 算子，其 `.pi` 绑定字面量 == 子方案名 | 运行时 | 抛任务键，捕获链另起一条链 |

只算占位的话，所有用投递组装的方案（Ui* / Calc* / Bootstrap*）在图里全是孤岛。
实测：147 个方案只有 18 条边、128 个孤立，而运行界面真正用的 29 个 Ui* 方案
出边入边全为 0。

**占位节点的输出名必须与子方案图1 的输出名逐字相同**，否则不替换、
链停 `waiting`：
```
UiFramePage   图1 -> FramePgDone      （不是 PageDone）
UiPageDashOne 图1 -> PageDashDone     （不是 DashDone）
```

### `POST_OP` 的任务键不在同一个参数位次

```js
CalcPostKeyedTask ( Engine Key )                // 第 2 位
BootstrapPostIf  ( Engine Cond Key )            // 第 3 位
CalcPostKeyedIf  ( Engine CondA CondB Key )     // 第 4 位
BootstrapPostInspireQuestion ( Engine K D M )   // 第 2 位
```
一律取「第一个非 Engine 参数」会取到**条件变量名**
（`CalcIntDiv` 的 `BNotZero` → `BNotZeroD`），画出一堆指向不存在方案的边。

### 前端已有字段名冲突

`e.kind` 在 `solution-overview.js` 里表示**路径走向**（`'down'` / `'arch'`）。
服务端若也用 `kind` 表示关系类型，会被覆盖。用 `rel`。

### 自指不能 `continue` 跳过

自指节点原本 `continue`，连它的投递键一起丢了 → 自指方案 postKeys 恒空。
顺序必须是「先收投递键，再判自指」。

### 归档性能两个坑（单次 45.7s → 1.5s）

**1. 数据对象游标不能用 `MaxSI + 1`**

库里被反复归档推高过（残留高槽）时，`MaxSI+1` 会离根对象很远：
实测 `arch=3473582` 而 `cursor=3474515`，差 934 个槽。归档后有 `[NORM]`
规范化，要**从 Arch 一直扫到 Cursor**，跨度就是耗时。

```cpp
// 改为紧随根对象：15 个数据对象，跨度恒 16
unsigned int Cursor = Arch != 0 ? Arch + 1 : SvcWsMaxSI(Folder) + 1;
```
实测 `[NORM] range=[3473582,3473598) ok=16`，45687ms → 1465ms。

**2. 归档后的库挂接改惰性**

`SvcArchiveAttachLibPublic` 每次重建自举构建字典 + 扫全库。已有
`SvcSandboxLazyAttachIfPending`（step 内「有挂起无派单」时补齐），
归档默认置 `gSandboxLazyAttachPending = true`，需要立即可用时传 `attachNow=1`。

### 库槽位会被测试耗尽

反复归档同名方案会不断吃新槽。`ImGuiCore_KRS` 的 984 个槽用满后归档直接
报 `archive_si_unavailable` / `archive_unreachable`。
`tools/krs_reclaim_scan.py` 按名字分组、每个名字保留最新、排除 merged 仍引用的，
列出可回收对象；`krs_reclaim_apply.py --apply` 移到仓库外（不直删）。
本轮回收 187 个。

### 审阅配方

`tools/audit_solution_edges.js`：直接实例化 server 侧 adapter，跑前端同款
`/solutions` 与 `/solutions/graphs`，输出方案数、缺 .lan/.pi、无流图、
每条边的 check、以及「运行界面所需方案」的图1/图2+/出入边。
**只有跑同一段代码，审阅结论才等于用户看到的东西。**

## 期五十四：把整页拆成「页片段」串进总入口（2026-11-19）

### 页片段的分工

每页只画自己的内容，**不建窗口、不做 Render/Destroy**，由总入口统一驱动：

```
UiAppRun
  ImGuiInit → ImGuiNewFrame → ImGuiBegin
  BeginChild → UiPageDash   (占位) → EndChild
  BeginChild → UiPageKbase  (占位) → EndChild
  ... ×5
  ImGuiEnd → ImGuiRender → ImGuiDestroy → CopyElement → BootstrapSemRelease
```

否则每页各开一个窗口，会各自叠加在同一处（ImGui 的 Panel 就是窗口）。

### 两个硬约束（都是踩出来的）

**1. `.pi` 只有 5 种类型，没有 Float**

```
String / UInt / SuperIndex / Bool / EmptyElement
```
而 `ImGuiDrawLine` / `DrawCircle` / `DrawTriangle` / `DrawText` 都用
`DomainDouble` 取 **8 字节 double**（`E.Size != sizeof(double)` 就回落默认值）。
所以**从 `.pi` 变量根本供不了绘制参数**——页面一律用纯文本表达，
不要试图用 Canvas 绘制。写 `Float` 行会直接 `stage_pi` 编译失败。

**2. `ImGuiBeginTabItem` 不能当页容器**

TabItem 未选中时整棵子树被跳过。把它写成普通工作节点会导致
`ImGuiBeginTabItem` 永远停在 `TraUntractable`、下游全部不推进。
页容器用 `ImGuiBeginChild`（配 `ImGuiEndChild` + `ImGuiSameLine` 做并排）。

### 页内两栏布局

```lan
ImGuiBeginChild  ( Ctx SideW SideH SideFlags SideId )  SideOk  TraUntractable
...侧栏内容...
ImGuiEndChild    ( Ctx )  SideEnd  TraUntractable
ImGuiSameLine    ( Ctx )  Same     TraUntractable
ImGuiBeginChild  ( Ctx MainW MainH MainFlags MainId )  MainOk  TraUntractable
...主区内容...
ImGuiEndChild    ( Ctx )  MainEnd  TraUntractable
```
`ImGuiBeginChild` 的 Domain：`[1]=宽 [2]=高 [3]=标志(bit0横滚/bit1边框) [4]=子区ID`。
**子区 ID 必须唯一**，否则同窗口两个子区被 ImGui 认成同一个。

### 库容量：984 槽只够约 65 个方案

每方案归档占 1 根 + 14 伴随对象。`ImGuiCore_KRS` 984 槽 ÷ 15 ≈ 65，
而 `KRS_Solution` 有 148 个方案——反复归档必然用满，报
`archive_si_unavailable`（区间满）或 `archive_unreachable`。

**给一批方案单独开库**：`UiFrame_KRS`（界面框架知识库，entry 66195 /
ctx 61 / offset 0x3C0000）当时 984 槽全空，正好装这批 UI 方案。
`tools/archive_ui_pages.py` 把 ctx/folder/offset 固化下来。

### 归档游标：性能与正确性不能一箭双雕

上一轮为缩短 `[NORM]` 跨度把 `Cursor` 改成 `Arch+1`，结果是**多个方案共用
同一批伴随对象**（实测 UiFrame_KRS 连归档 6 个方案后，6 个根对象全指向
3932218），链完全展不开。

正确切法：游标仍取 `MaxSI+1`（数据对象必须在已用 SI 之后），
性能改在 `[NORM]` 侧——扫描起点从 `Arch` 改为 `Cursor`，
跨度就是本次写入的数据对象个数（约 15）。

### 页面跑通的判据

5 个页各自成链全部 done（接入 `UiDataFetch` 后的实测，期五十六）：

```
UiAppRun       done  24/24
UiPageDash     done  28/28
UiPageKbase    done  26/26   ← 含 UiDataFetch
UiPageSols     done  23/23   ← 含 UiDataFetch
UiPageDashOne  done   9/9
UiPageWork     done  29/29   ← 含 UiDataFetch
```

`ws.sol.archive` 返回的 `secondNodes` 就是图2 节点数，可直接用来核对这些数字
（与 `chains()` 里的节点数一致）。

**注意推进速度**：每页 20+ 节点，占位替换还有延迟，`sandbox.step` 单步
164ms。一轮 60 步只能跑完 1~2 页，验证时要跑到 150+ 步。

## 期五十四·补：归档游标推到段末后必须显式落槽（2026-11-20）

### 症状：段内还有 89 个空槽，却一律报 `archive_si_unavailable`

连续验证几轮后，6 个方案只剩前 2 个能归档，其余全报
`archive_si_unavailable`。但段内实际占用只有 895/984 —— 还有空槽。

### 根因：自动选槽和游标是两套逻辑

`ws.sol.archive` 里两件事各算各的：

```cpp
if (Arch == 0)                                  // ① 自动选槽：扫 offset+40..+1023 找第一个空的
    for (unsigned S = LI.Offset + 40; S <= LI.Offset + 1023; S++)
        if (!SvcWsLibHasObject(LI.Folder, S, &MSet)) { Arch = S; break; }

unsigned Cursor = SvcWsMaxSI(LI.Folder) + 1;    // ② 数据对象游标：全库最大 SI + 1
if (Arch != 0 && Cursor <= Arch) Cursor = Arch + 1;
```

①本该能选到空槽，但**② 的游标一旦被反复归档推到段末之上（本例
`cursorSI=3934443` > 段上界 3933183），整次归档就不可用了** —— 数据对象
落到段外，与已归档对象区间重叠，最后按 `BadSI` 判失败。

换句话说：**判断「库满」不能只看段内计数，要看游标是否已越过段末**。

### 修复：显式传 `archiveSI` 落到段内空槽

```python
# tools/ui_sandbox_drive.py
def lib_free_slots(folder, offset):     # 段内空闲槽（文件 ∪ merged.txt 都算占用）
    used = have | merged_sis(lib)
    return [s for s in range(offset+40, offset+1024) if s not in used]

def archive(..., arch_si=0):
    if arch_si: p['archiveSI'] = arch_si        # 显式落槽
```

`archive_retry` 失败时优先改投段内首个空槽，**只有段内真的没有空槽才重启
daemon** —— 之前的实现是一律重启，为一处可修的选槽失败重启整个沙盒，
每次多花 13 秒。

### 判据

```
[archive] UiPageKbase  ok=False err=archive_si_unavailable
          → 查 cursorSI：> offset+1023 就是游标越界，显式传 archiveSI 即可
```

修复后 6/6 归档成功（`archiveSI` 依次落到 3932206/3932207/3932238/…）。

### 经验：验证脚本自身也会撒谎

同一轮里还修了 `tools/verify_ui_pages.py` 的 PASS 判据。现象极具误导性：

```
[verify] 全部完成于第 155 步
[verify] FINAL {'UiAppRun': (1,1), 'UiPageDash': (1,1), ...}   ← 6 条链全 (1,1)
[verify] 各页数据字节数 {'DashStatText':229, 'KbDataText':366, ...}  ← 四个值全对
[verify] FAIL                                                   ← ??
```

根因：`D.chains()` 返回的是 `{链键: [链状态字符串]}`，判据却写成
`v[0] == 1 and v[1] == 1` —— 把状态字符串当数字比，且 `v[1]` 根本不存在。
**「数据全对但判定 FAIL」几乎总是判据写错，先怀疑断言，别怀疑功能。**

改法：

```python
all_done = lambda ch: (bool(ch) and len(ch) == len(PAGES)
                       and all(v and v.count('done') == len(v) for v in ch.values()))
```

顺带把 `ok_all / ok_pages / ok_diff` 三个分量单独打印 —— 下次 FAIL 时能
一眼看出是哪一项不满足，而不是只知道「FAIL」。

---

## 期五十五：把「投递型」方案改写成「子图替换型」——判据、流程与六个坑（2026-11-20）

### 症状：脚本里看不见「谁是谁的子图」

用 `CalcPostKeyedTask` + `.pi` 键绑定表达父子关系（期四十六的错误做法），
现象是「三处都对，但哪一处都不可信」：

1. **脚本不可见**：父方案图2 里只有 `CalcPostKeyedTask ( Engine ResultFormKeyS )`，
   子方案名藏进 `<stem>.pi` 的 `ResultFormKeyS String CalcResultForm`；
2. **前端靠猜**：`kernel-adapter.js` 要解 `.pi` 的 String 字面量才知道连谁，
   解不出就静默丢边；
3. **部署易错**：运行时靠路由注册（`ws.route.register` / `sandbox.task.register`）
   把键映射到 SLM，少注册一个就整条链静默不工作，没有任何报错。

改写成「图2 里直接写子方案图1 的逐字复制」后，关系是**编译期静态可见**的，
前端只解析 `.lan` 即可，也不再依赖键注册（占位携带的 `MapInformation` 就是方案名）。

### 判据：五类投递，只有一类能改成占位

全量盘点（本仓 149 份 `.lan`、**59 个投递节点**）的实测分布：

| 类 | 数量 | 特征 | 能否改占位 |
|---|---|---|---|
| A 静态键 → 已知方案 | 9 | `.pi` 里 `Key String <某个 stem>`，图2 里一条无条件 poster | **能**（本次全部改掉） |
| B 自指/互指帧循环 | 17 | `NextKeyB -> UiFrameB`、`SelfKey -> 自己` | **不能**：替换是静态子图，循环会无限展开 |
| C 条件分派 | 4 | `CalcPostKeyedIf ( Engine BNotZero BodyKeyS )` | **不能**：占位没有条件语义 |
| D 动态键 | 11 | 键参数是 `SuperIndex`/运行时槽（`OpInS`） | **不能**：只能靠捕获-构建-替换 |
| E 任务字典键 | 4 | `assist.task` / `RouteKey` / `TaskKey` | **不是方案关系**（见下） |

改写判据一句话：**静态字面量键 ∧ 无前驱条件 ∧ 非自指 ∧ 目标是方案名**。

本次改掉的 9 处：

```
CalcInt{Add,Sub,Mul,DivBody,ModBody}  -> CalcResultForm
CalcIntEmpty                          -> CalcResultError
CalculatorStart -> CalcIntInit / CalcIntInitB / CalcCompute
```

### 流程（脚本化，别手改 4 行块）

```python
# 1) 解析：按 4 行一组取图2 节点；**必须跳过块内空行**（节点之间有空行，
#    不跳会让 4 行对齐错位，整份 .lan 一个投递节点都扫不到）
# 2) 取子方案图1 首节点 (label, dom, rng)，状态按位置定：
#      图2 首节点 -> Pending（期四十八）；有前置 -> Untractable
# 3) 原地替换那 4 行，其余字节不动；写回用**原文件的换行符**
```

### 六个坑（都实测踩过）

**① 父 `.pi` 不用补子方案的参数/输出槽名。**
占位 `CalcResultForm ( Engine ) ResultDone` 里的 `ResultDone` 父 `.pi` 根本没有，
`ws.sol.compile` 照样 `ok=True, firstNodes=1, secondNodes=3`，端到端也能跑通——
参数绑定来自**子方案自己的 `.pi`**，父方案这三段只是「匹配签名」。
（实测对照：补了 `.pi` 与不补，编译与运行结果一致。）

**② `.lan` 换行不统一。** 仓库里 CRLF 与 LF 混着（`CalcIntAdd.lan` 是 CRLF，
`CalcResultForm.lan` 是 LF）。改写脚本若统一成一种，整文件 diff 就废了。
按 `'\r\n' if '\r\n' in raw else '\n'` 分块、按同一种 join 回写。
（CRLF **不影响编译**，所以"混着"本身不是缺陷，纯粹是 diff 卫生问题。）

**③ 占位可以放在图2 中间。** 常见顾虑是「占位后面还有 `BootstrapSemRelease`
会不会断链」——实测 `TwoIntAdd → 占位(CalcResultForm) → SemRelease` 正常，
3+4 在**第 81 步**出结果表单（原来靠投递是 87 步）。

**④ 首节点占位写 `Pending`。** `CalcIntEmpty` 图2 只有
`CalcResultError` 占位 + `SemRelease`，占位是首节点 → `Pending`（期四十八）。
写 `Untractable` 会永久卡在等前驱。

**⑤ 沙盒验证必须每轮重启 daemon，并**轮询 ping 通**再 `inspire.start`。**
不重启时 `inspire.start` 会返回 `ok=False`（上一轮引擎还占着），
接着 `task.register` 全 FAIL、`post` 落空、`step` 空转到步数上限。
三次「验证失败」里有两次是这条，不是方案的问题。
重启后等 ping（最多 40 次 × 1s）再继续，能稳定复现。

**⑥ 判定答案要按名字取，不要按位置深挖。**
结果表单形如 `['CalcResult', ['result', ['Answer', '15']]]`，
按位置写 `v[1][1][1][1][1][1][1]` 有时会取到 UInt 壳
（实测拿到 `1919250511` = `0x7265704f` = 字符串 `"Oper"` 的前 4 字节），
看起来像「算错了」，其实是解包错位。用递归找 `['Answer', x]`。

### 对照实验：先分清「改造引入」还是「本来就坏」

`6*7` 与 `5/0` 改造后失败。先把**原版**从 git 导出到临时目录、归档、再跑：

```bash
git show HEAD:KRS/Data/KRS_Solution/CalcIntMul.lan > $TEMP/qa_base/CalcIntMul.lan
git show HEAD:KRS/Data/KRS_Solution/CalcIntMul.pi  > $TEMP/qa_base/CalcIntMul.pi
# 用同一套沙盒驱动跑 6*7 / 5/0 —— 原版同样 NO_RESULT / IDLE_FINISHED
```

结论：**原版 poster 写法也不通**，属既有问题（`TwoIntMul` 原语已注册、
`CalcIntEmpty` 的 ErrText 链未打通），与本次改造无关。
没有这个对照，很容易把既有缺陷算到改造头上，或者反过来把改造的回归当成既有问题。

### 归档与清理（同名重归档会留脏记录）

- 反复归档把数据对象游标推过段末 → `archive_si_unavailable`（见期五十四·补）；
- **同名方案重归档**会在 `merged.txt` 里留下旧记录，而旧散文件已被替换掉
  （实测 `KRS/Calc_KRS/917545.txt` 不存在，但 merged 里有 `si=917545`，
  且它的数据对象区间已被后来者复用）。清理：

```bash
python tools/krs_merged_edit.py drop KRS/Calc_KRS 917545   # 534 -> 533
python tools/svc.py ws.sol.list '{"context":48}'           # 15 条 -> 14 条，hasLan/hasPi 全 1
```

### 验证配方

```bash
# 开发侧：沙盒 daemon（每轮由脚本重启）
python $TEMP/qa_calc_final.py "3+4" "7+8" "12-5" "12/3" "7%4"
#   3+4=7(75步) 7+8=15(82) 12-5=7(82) 12/3=4(85) 7%4=3(88)  全 PASS

# 包内：复制包内 KRS 到 data/sandbox/dbg 后（前端 warm 会自动起 daemon）
QA_SB=<pkg>/webapp/app/data/sandbox/dbg QA_NO_RESTART=1 python $TEMP/qa_calc_final.py "3+4"
#   3+4=7(130步) PASS

# 前端边关系（两端一致）
curl -s --noproxy '*' http://127.0.0.1:<port>/api/v1/solutions/graphs
#   edges 48 = placeholder 32 + post 12 + task 4；Calc 家族 9 条全 placeholder 且 ok=True
```

### 前端边判定同步（两处）

1. 占位边自动出现（`label ∈ stems` 且签名三段一致 → `kind='placeholder'`），
   投递边自动减少——**不需要改前端规则**；
2. 「目标不是方案名」的投递要单独分类，否则一直被当成「目标缺失」红告警：

```js
const isTaskKey = /[.]/.test(pr.key) || /Key$/.test(pr.key);   // assist.task / RouteKey
addEdge(p.stem, pr.key, isTaskKey ? 'task' : 'post', {...});
```

配套：`stub` 画灰色短杆 +「→ 任务键」，不计 `badCount`，也不计入
「结构不符」统计。改前 4 条假红边，改后 0 条。

### 残留

- `CalcCompute`（运算符分派）、`CalcIntDiv/Mod`（除零条件）仍是投递——
  这两类语义无法用占位表达，属于「自举构建」该管的地方，不要硬改；
- 17 个自指/帧循环（`UiFrameA↔B`、`UiLoopGate↔2`…）仍是投递，
  前端把它们画成 `post` 虚线对，语义上不是父子关系；
- `6*7`（`TwoIntMul`）与 `5/0`（`CalcIntEmpty`→`CalcResultError`）
  端到端仍不出结果表单，原版同样，属既有问题，未在本轮修复。
## 期五十七：投递/分支关系必须写进脚本，否则视图上是孤岛（2026-11-21）

### 症状

「全部解决方案」视图里 `CalculatorStart → CalcCompute` 有边（占位替换），
但 **`CalcCompute → CalcIntAdd` 完全不可见，CalcIntAdd/Sub/Mul/Div/Mod 五个
方案的入边全是 0**。用户语义上认定「CalcIntAdd 的启发父任务是主逻辑抛出的」，
可图上就是没人指向它。

### 定位手法

1. **直接查 `/api/v1/solutions/graphs`，别先看画布**。判据只有一条：
   `edges.filter(e => e.to === 'CalcIntAdd')` 的条数。为 0 就是"关系没算出来"，
   不是"画太淡看不见"。
2. **按 rel 分布分类**：`{placeholder:32, post:12, task:4}` —— 没有 `branch`，
   说明"按符号选路"这层关系**根本没有被建模**。
3. **反查适配器的键解析**：`POST_OP` 命中 `CalcPostKeyedTask`，但
   `keyParamName` 用固定位次 `POST_KEY_ARG[op]` 取 domain 参数名，而脚本里
   这些算子的形状是「Engine 打头 + 中间若干条件 + 任务键收尾」，
   位次表一不符就取到 null → 边静默消失（`CalcIntDiv` 就是这样丢了 4 条边）。
4. **看投递键是字面量还是运行期值**：`.pi` 里 `XxxKeyS String CalcIntAdd` 是
   字面量（能连边）；`OpInS SuperIndex 917522` 是运行期槽（连不出边）。
   `CalcParseExpr` 在 C++ 里把 `+ - * / %` 映射成 `CalcInt*` 名字——这张表
   既不在脚本里也不在视图里，所以整层关系是"存在的但看不见"。

### 根因

关系有三类来源，脚本只写出了两类：

| 关系 | 载体 | 可见性 |
| --- | --- | --- |
| 子图替换（构建期） | 图2 里 label==子方案名 的占位节点 | ✓ 一直可见 |
| 任务投递（运行期字面量键） | `.pi` 的 `XxxKeyS String <方案名>` | ✓ 可见 |
| **分支候选（运行期按符号选路）** | 只有 `OpInS` 这种运行期槽 | ✗ **完全不可见** |

### 修复（两边都要动）

**脚本侧**——把分支表写进 `.pi`，名字里带符号，值是被抛出的方案：

```
OpPlusKeyS    String CalcIntAdd Unlimited Common
OpMinusKeyS   String CalcIntSub Unlimited Common
OpStarKeyS    String CalcIntMul Unlimited Common
OpSlashKeyS   String CalcIntDiv Unlimited Common
OpPercentKeyS String CalcIntMod Unlimited Common
```

这些槽**不参与运行期**（投递仍由 `OpInS` 决定），只作声明。
实测：加完五行后沙盒端到端完全不变（3+4=7 / 12/3=4 / 7%4=3），
说明"补声明"不会破坏已跑通的链——这是可以放心采用的低风险手法。

**适配器侧**：
- 新增 `rel='branch'`：扫 `.pi` 里 `/^Op(Plus|Minus|Star|Slash|Percent)KeyS$/`，
  产出带 `symbol` 的边；
- `keyParamName` 越界时退回「最后一个非 Engine 参数」（修掉静默丢边）。

**前端**：`branch` 用琥珀色虚线 + `◇+` 标签（悬停显示目标），图例加一行。

### 验证配方

```bash
node <temp>/qa_graph_edges.js          # 打印 rel 分布 + 每个候选的入边来源
# 期望：
#   rel 分布 {branch:5, placeholder:32, post:16, task:4}  edges=57
#   CalcCompute -[+]-> CalcIntAdd … -[%]-> CalcIntMod   五条 sigOk/check.ok 全 true
#   CalcIntAdd in=1 ["CalcCompute(branch)"]
```

运行期链（沙盒 `qa_branch_e2e.py`）应能看到完整三级抛出：

```
catalog: CalcCompute(父=CalculatorStart) / CalcIntAdd(父=CalcCompute)
         / CalcResultForm(父=CalcIntAdd)
LINK:    c0_n43(CalcCompute 占位) -> c3_n9(CalcPostKeyedTask)
         c3_n9 -> c4_n0(CalcIntAdd 链头)      ← 分支控制抛出
         c4_n13(CalcResultForm 占位) -> c5_n9  ← CalcIntAdd 再次启发
```

### 教训

1. **"关系存在"和"关系被声明"是两件事**：运行期能跑通不代表视图能画出来；
   凡是想在图上看见的关系，脚本里必须有一个**可被静态解析的落点**（字面量键 /
   占位节点 / 显式分支表）。
2. **运行期槽（SuperIndex）是关系图的盲区**：看到某个方案入边为 0，先查它的
   父方案是不是只用了运行期键投递。
3. **固定位次解析 domain 参数是脆的**：算子形状会随着"要不要带条件"变化，
   取参数该用"语义位次（Engine 之后、条件之后）+ 越界回落末尾"，
   不要写死下标——写死的代价是四条边静默消失，而且没有任何报错。

## 铁律：任务投递不得直连自举构建（2026-11-21）

**任何时候都不许把需求直接投给构建器。** 投递必须走三段：

```
多方案捕获（候选字典，候选登录即休眠）
      ↓
筛选确定最终匹配方案（筛选服务按判据放行唯一一条）
      ↓
构建 / 替换（只对被放行的那一条）
```

### 为什么

直连构建 = 把匹配结果写死在投递方。后果：
- 「谁抛出谁」散落在每个方案的脚本里，无法审计、无法比较等价候选；
- 投递键写错/重复时没有任何关卡能拦——`BCR` 项一到就直接建；
- 分支控制（一个节点多候选、按符号选路）无处表达，只能退化成把目标名
  写进 `.pi` 的字面量键。

### 三段各自的纪律

| 段 | 允许写什么 | 禁止写什么 |
| --- | --- | --- |
| 投递端 | 父任务签名、语境槽、可选条件（符号/异常分支） | **目标方案名** |
| 筛选段 | 判据：父任务同构、`KeyInformation` 匹配、`AllowLoad` 门控 | 具体实例数据 |
| 构建段 | 只消费筛选结果 | 自行再匹配一次 |

判据必须**可回放**：同一父问题 + 同一批候选 → 放行结果必须一致。

### 当前实现的能力边界（审阅结论，2026-11-21）

- **候选字典已有**：`BootstrapEmptyParentDictionaries`（BEPD）条目
  `{SuperIndex, AllowLoad, SolutionInformation, KeyInformation}`；
  登录时 `AllowLoad=false`（休眠），设计上就是"候选零命中起步"。
- **筛选只有"开关"，没有"匹配"**：`FilterApplyAllowLoadFunction`
  （`SolutionBootstrap.cpp`）只做三件事——按 `DictSI` 找字典页、按 `Mode`
  批量置 `AllowLoad`（0=只放行首条 / 1=全部 / 2=全关）、返回处理条数。
  **完全没有用到 `KeyInformation`**，也没有父任务签名同构校验，
  更没有"选中哪一条"的反馈——所以它还不足以承担第二段。
- **捕获→构建仍是直连**：`DbgCatchKeyedPending → ServiceRouteDomain →
  BootstrapBuildKeyedSolution` 按**键字符串**匹配后立刻建链，
  中间没有筛选段。这就是"直连自举构建"的现形。
- **视图口径**：`/api/v1/solutions/graphs` 里
  `rel='post'`（`.pi` 写死目标方案名）= 待迁移；
  `rel='branch'`（`Op<符号>KeyS` 候选表）= 过渡形态，最终应收敛到"候选表 + 筛选"。

### 迁移判据（把一条投递改成新标准）

1. 投递节点里把**目标方案名**删掉，只留父任务签名与语境槽；
2. 候选登记到 BEPD（`SuperIndex`=父方案、`SolutionInformation`=候选方案、
   `KeyInformation`=父任务签名/节点信息）；
3. 判据写进筛选段：分支按符号、异常按条件、兜底用空 `KeyInformation`；
4. 捕获后先筛选、再构建，只放行一条；
5. 回归：原逻辑的结果必须不变（同一个表达式仍然得到同一个答案）。

### 筛选段已落地（2026-11-21，期五十八）

`FilterApplyAllowLoad` 现在有三种可用形态（脚本按 Map 名直接调）：

```
Domain = {BSDM, 字典页键SI | BEPD元素, Mode[, ...]}
```

| Mode | 语义 | 额外 Domain |
| --- | --- | --- |
| 0 / 1 / 2 | 只放行首条 / 全部放行 / 全关（老语义） | 无 |
| 3 | **同构筛选**：按 `KeyInformation` 与目标父问题逐条比，只放行最早一条 | `[3]`=目标父问题，`[4]`（输出）=选中 SI |
| 4 | **符号式筛选**：一页内多候选，父问题 + 符号双条件，只放行最早一条 | `[3]`=目标父问题，`[4]`=选路符号，`[5]`（输出）=选中 SI |

Mode 4 的判据（候选 `KeyInformation` = **它服务的问题键/符号集合**）：

```
序形态（2+ 元素）  → 必须"同时含"父问题 与（给了符号时的）符号
单值形态          → 必须等于父问题；给了符号时单值候选不参与
空                → 兜底候选，仅当没有任何声明候选命中时放行最早一条
```

指纹（回放核对锚点，只在异常形态打）：`[FLT] mode4 hits=声明命中数
fallback=兜底候选数 pick=选中的条目序号`；`hits==1` 不打印。
构建段另有 `[SEG] pick n=候选数 si=选中SI`（`n==1` 不打印）。

### 三个必须知道的实现事实（踩过才知道）

1. **序元素的尺寸口径**：一个序的 `Size == sizeof(Element) * N`，
   所以 `ElementOrderSetTest` 是 `Size % sizeof(Element) == 0`；
   而"空序"物理上就是 null 元素（`Size==0 && KeySpace==nullptr`）。
   `ElementEqual` 只比 `Size` 与按其字节，**序与单值永不相等**——
   拿序去和单值键比，得到的是"不符"，不是异常。
2. **`CopyElement` 对序只拷子描述符**（浅持有）。BEPD 登录写
   `KeyInformation` 若用 `CopyElement`，调用方（脚本槽）一释放，
   字典条目的键域就悬空，筛选段会读到垃圾 → 随机 0 命中/多命中。
   登录已改 `DeepCopyElement`；**但实测登录路径仍不能可靠携带序形态
   键域**，迁移时请"登录后自己把键域铺进条目槽"（单测即这么做的）。
3. **选中 SI 不能按 `Size == sizeof(unsigned int)` 读**：超索引元素的
   物理尺寸不保证是 4 字节，必须 `SuperIndexToUInt`。按尺寸读会让
   "选中了哪一条"永远写不出去（表现为 `[FLT] pick=0` 但输出 SI=UINT_MAX）。

### 验证配方

```bash
# 筛选段单测（不依赖引擎/知识库，秒级）
Bootstrap_Base/x64/Release/Bootstrap_Base.exe filter
#   → FilterAllowLoad: PASS（九项：休眠起点 / 唯一符号 / 重复符号收敛 /
#     未知符号兜底 / 未知父问题兜底）

# 沙盒回归（每个算式用"新起的 daemon"，否则同进程多轮共享槽会串答案）
taskkill /F /IM Service_Base.exe; python %TEMP%/qa_sbx_restart.py
python %TEMP%/qa_ready.py            # inspire.start + 注册 CalculatorStart
python tools/calc_e2e_run.py "3+4"   # 7 / 12/3→4 / 7%4→3 / 12-5→7
```

> 注意：整包 `Bootstrap_Base.exe`（无参）自检里 `BootstrapKRSLoad` 与
> `BootstrapInspireCycle` 两条历史用例依赖工作目录且会崩，所以给筛选段
> 单测单独开了 `filter` 入口——不要用整包退出码判断筛选段好坏。

---

# 期六十六：多可选方案的"正确形状"——候选自带适配判据，筛选发生在匹配里

**用户订正的设计（必须按这个形状写）**：分支候选不是"投递端按符号选一条方案名再抛给
自举构建"，而是——

```
父方案（如 CalcCompute）抛一个**问题**（如 RealCalc，带 AInS/BInS/OpInS 参数）
        ↓ 自举流程捕获（BootstrapCatchInspire × BSDM 各页）
候选方案系列（RealCalcToIntAdd/Sub/Mul/Div/Mod）：图1 都是同一个父问题
        图2 各自抛**下一级启发父任务**（CalcIntAdd/…，静态 Untractable 占位）
        ↓ 匹配 = 全部候选按父问题键成为候选；筛选 = 条目自带的 {参数名,期望值}
          判据按父任务节点**实际参数**剔除不适配者
被选中的那条构建/替换 → 其子图抛出 CalcIntAdd 节点
        ↓ 再捕获 CalcIntAdd → 替换为可执行计算（TwoIntAdd + CalcResultForm）
```

要点（已成码）：
- 空父任务字典条目 `KeyInformation` 支持序形态 `{父问题键, {参数名, 期望值}…}`；
  `BootstrapMatchInspire` 在**匹配阶段**用节点 `DomainTree` 的叶值比对判据，
  不适配直接不产生 BMIR（`[JUD] pass=/screen-out=` 是可回放指纹，
  `[JUD] page mi=… entries=… scoped=… hit=…` 用来区分"页没取到/键不符"）。
- `BootstrapConstructSolution` 现在跳过 `BMIR_KeyScoped=false` 的条目
  （无键域 = 无条件兜底，例如主循环自举页，不能参与业务构建）。
- 候选登记是**数据表驱动**（ServiceEngine 装配期 `[CAND] branch candidates
  logged=5 … ki0sz=32 allow0=1`），页面独立（页 SI 164162），不混进循环页。

## 本次卡住的三条实测（下次从这里接，别重复试）

1. **沙盒跑的是 `DbgInspireLoop`，不是 `ServiceInspireLoop`**。前者原本用
   `DbgCatchKeyedPending`（只按路由名捕获）→ `BootstrapCatchInspire` 一次都不会执行，
   `[CT]` 恒 0。要验字典候选，沙盒循环也必须换成
   `BootstrapCatchInspire → BootstrapConstructSolution → ServiceRouteDomain →
   BootstrapBuildKeyedSolution`。
2. **静态 图2 占位符（`Untractable|Inspire` = 0x104）在沙盒里不晋升**：
   抓到的快照里 CalcIntInit/CalcIntInitB/RealCalc 三个占位符连续数百轮停在 0x104，
   后继 `BootstrapSemRelease/CopyElement` 停在 0x7；晋升依赖前驱 `Processed`，
   而前驱本身也是占位符——**串行链里的多个静态占位符会互相卡死**。
   旧链能跑是因为 `CalcPostKeyedTask`（运行期投递，0x103）绕开了静态占位符。
   解法方向：分支层用 `BootstrapPostIf`/投递映射产生 0x103 挂起节点，而不是静态占位符。
3. **给循环插入 `BootstrapConstructSolution` 会带来停滞**：输出槽若不被需要，
   该节点仍会占用串行链；实测循环内部停摆（`[PROM] blk … AllotPD → RecyclePD`
   反复、链头长期 0x2 Tractable）。插节点前先确认真有 BCR 候选可建，并确认
   输出槽在 `.pi` 里有 `Login/Common` 占位。

### 定位手法（本次真正有效的两条）

- **诊断被 `QA_DIAG` 门控**：`SvcDiagF` 全部静默，而 `[RTD] bcr-in` 这类裸
  `fprintf` 照打——看到"有裸日志、无 SvcDiagF 日志"就是 QA_DIAG 没进进程。
  用无门槛的低频指纹（`[JUD]`、`[BCS]`）代替开开关。
- **判据是否生效，靠一行计数区分**：`kis=32,32,32,32,32` 说明键域在页里；
  `scoped=0` 说明循环没走到键域比对（NodeMI 空 = 扫到的是别的挂起节点，
  不是目标父任务节点）。不要凭"看起来改了"下结论。

## 期六十六·补：捕获口径（0x103 vs 0x104）与投递化改造

**实测结论（本轮拿到的硬事实）**

| 观察 | 含义 |
|---|---|
| 静态 图2 `Untractable` 占位符快照长期 `f=0x104` | `QN_Untractable|QN_Inspire` 未被晋升 |
| `BootstrapCatchInspire` 只认 `(state&0x107)==0x103` | 标准捕获**不消费** `0x104`；旧沙盒 `DbgCatchKeyedPending` 才消费（所以旧链能跑） |
| 换成 `BootstrapCatchInspire` 后 `[CT]` 有输出、`CalcCompute` 仍不部署 | 链上所有静态占位符（CalcIntInit/CalcIntInitB/CalcCompute）都停在 0x104，必须全部改为**投递**（0x103） |
| `[CAND] calc chain routes=13`（在 `sandbox.inspire.start` 建表之后登记） | 路由表在**装配期还不存在**，`SvcAutoRegisterRouteKey` 在 prep 里必然 `routes=0`；必须在建表之后调用 |
| 把 CalculatorStart 的三个静态占位符改成 `CalcPostKeyedTask` 投递后，`sandbox.task.register/post` 双双 TIMEOUT，`requests/*.req` 积压 4 条 | 分发器卡在某个 op 处理器内部（引擎在自旋）；换脚本后必须**完全重启 daemon 并清空交换队列**再验 |

**下一轮的正确顺序（不要再走静态占位符）**

1. 父链全部改成投递：`CalcPostKeyedTask`/`CalcPostProblem` 产 `0x103`；
2. 分支层用 `CalcPostProblem`（本轮已实现并编译通过，但随回退未保留）：
   Domain `{Engine, 问题键, 操作符值}`，内部用 `BootstrapPostInspireQuestionFunction`
   挂 `spec={DomainTree 叶片 {值,"OpInS"}, 空 RangeTree}`，让候选判据在匹配期生效；
3. 循环用 `BootstrapCatchInspire → BootstrapConstructSolution → ServiceRouteDomain →
   BootstrapBuildKeyedSolution`；
4. 每次改脚本后：kill daemon → 清 `requests/responses` → 起 daemon（QA_DIAG=1）→
   `sandbox.inspire.start` → `register(stem)` → `post` → `step`；
   若 `register` 超时，先看 `requests/*.req` 是否积压（分发器卡住），直接重启。

## 期六十六·再补：新映射名不是"加进表里就能用"

**症状**：`.lan` 里使用新映射名（`CalcPostProblem`），节点**没有任何报错**、
`[PDM] construct-throw` 也不打、链停在部署点，该映射内部的无门槛日志
（`[MAP] PostProblem …`）一次都不出现。

**定位依据（两条）**
1. `SvcPMapTable` 上方注释写明：**"只写成 static Map 时，Service_KRS 符号表里
   有名字也解析不到，节点会空转后标 done"**——按名解析依赖的是**导出符号**
   （`__declspec(dllexport)`）+ `ESM_Lib_NameOrder` 名序，不只是私域表一行。
2. 同一轮把候选页与判据换成"静态占位符"验证时，同族日志（`[CAND]`）照常出现，
   说明不是环境问题，是新名字本身不可达。

**另一条同源风险**：新 `.pi` 里 `Common` 参数的值是**语境项键**——
`RealCalcKeyS String RealCalc` 要求语境里已存在名为 `RealCalc` 的项；
沙盒只在 `LitNames` 白名单里 `DbgCtxEnsureItem` 建项（`BCR/BKDom/Produced/
CalcCompute/…`）。新键不加进白名单 → 叶片解析为空 → 同样静默停摆。
**新增 `Common` 常量或新槽位名时，必须同步 `LitNames`/`DbgCtxEnsureItem`。**

**下一轮的最小可判定实验（二选一）**
- 若 `[PDM] construct-throw` 出现 → 是叶片解析（`Common` 项缺失）问题 →
  补 `LitNames`；
- 若什么日志都没有 → 是映射名不可达 → 给新映射加 `__declspec(dllexport)` 并
  登记 `ESM_Lib_NameOrder`，或**复用已有可达映射**（避免动导出层）。

**已验证的收尾口径**：每次改动后 `git checkout` 回退 → 重编 → 沙盒
`3+4=7` 通过（本次实测 step=90 出结果），才算回到可工作态。

## 期六十七：两条判定结果 + 一个真 bug（构建段吃兜底候选）

### 判定结果（用户要求"都判定"）

| 假设 | 判定 | 依据 |
|---|---|---|
| A. 新映射名不可达（缺导出/名序） | **未证实，已规避** | 改用已可达的 `CalcPostKeyedTask` 的可选 `Domain[2]` 传参后，`[MAP] PostKeyed spec` 仍为 0——说明根本没走到那个节点，A 未被触发（也无需再验证） |
| B. 叶片/`Common` 项缺失导致静默停摆 | **未证实，已预防** | 已把 `RealCalc`/`BCRDict`/`DictBuilt` 补进沙盒 `LitNames` 白名单 |
| C.（新查出）部署图来自**档案/路由**，不是 `.lan` | **成立** | `sandbox.task.post{name}` 走路由/档案解析；沙盒里 `CalculatorStart` 跑的是旧档案（其 `[MAP] PostKeyed` 只出现 CalcIntInit/CalcIntInitB，第三处与我当前 `.lan` 不符），所以 `.lan` 改动全部不生效 |

**结论**：改 `.lan` 后必须 `sandbox.task.register {name, stem}` 重建路由；且该 op 要在**刚起、未泵过**的 daemon 上做——已泵过的实例里 `register` 会把分发器卡住（`requests/` 积压、`served op=` 停更），只能重启。

### 已修复的真 bug（保留在代码里）

`BootstrapConstructSolution` 原先对每条 BMIR 一律尝试构建，而空父任务字典的主循环条目是
**无键域兜底**（对所有挂起节点发散匹配）——后果是业务节点被错建成循环体，
`flow.nodes` 变空、整条链"消失"。修复：只构建 `BMIR_KeyScoped == true` 的候选；
`BootstrapMatchInspire` 的 SMIMD 分支显式置 `KeyScoped = true`。

### 新增能力（惰性，不影响既有链）

`CalcPostKeyedTask ( Engine 键 值 )`：可选第三位 = 父任务的实际参数值。内部构造
`spec = {DomainTree 叶片 {值,"OpInS"}, 空 RangeTree}` 交给
`BootstrapPostInspireQuestion`，于是挂起节点本身就带着"这个父任务真正的参数"，
候选字典的适配判据才能在匹配阶段生效。不传第三位 = 旧行为（已验证 `3+4=7` 不变）。

### 验证

`Bootstrap_Base.exe filter` 21 项全 PASS；沙盒 `3+4=7`（step=82）。

## 期六十八：把字典捕获塞进循环 = 整链不部署（隔离结论 + 正确验证序列）

**隔离实验**：`DbgInspireLoop` 图2 改成
`BootstrapCatchInspire → BootstrapConstructSolution → DbgCatchKeyedPending →
ServiceRouteDomain → BootstrapBuildKeyedSolution` 后，**连输入表单都不再出现**、
`flow.nodes` 为空、`[MAP] PostKeyed` 一条没有——整条链根本没部署。
撤掉这两个节点立刻恢复（`3+4=7`，step=93）。即：**不要在同一条串行链里
并行放两套捕获-构建**；一个节点不落定，后面的路由捕获与构建全部不执行。

**正确验证序列（本次实测有效）**

```bash
tools/dbg_start.ps1                     # 新起 daemon（QA_DIAG=1）
svc.py sandbox.task.register {"name":"CalculatorStart","stem":"CalculatorStart"}  # 必须第一个 op：157ms 成功
svc.py sandbox.inspire.start {}         # 之后路由表建好，[CAND] calc chain routes=14
python tools/calc_e2e_run.py 3+4        # step≈90 出 7
```
> 反例：在已经泵过几百步的实例上再 `register` 会把分发器卡死（`requests/` 积压、
> 无响应），只能重启。**register 一定要在重启后的第一个 op 做。**

**新增供给（惰性、不影响原链）**：`RealCalc.lan/.pi` 海报方案（图1 空、图2
`BootstrapInspireTask` 单节点），用于"按名投递父问题 RealCalc"时的解析；
候选解法 `RealCalcToInt*` 与候选页登记已在库中，等投递端切换后即可生效。

## 期六十九：把 CalcCompute 的"直连投递"改成抛 RealCalc 节点

**改法（本题要求）**：`CalcCompute.lan` 图2 不再调用 `CalcPostKeyedTask ( Engine OpInS )`
（那等于直接操作自举构建、按名直连方案），改为在**链尾声明一个启发占位节点**：

```lan
	BootstrapSemRelease ( Engine SemKCalcCompute ) SemRelCalcCompute Tractable
	CopyElement DoneS ComputeDone TraUntractable
	RealCalc ( AInS BInS OpInS ) RealCalcDone Untractable     # 抛出的启发性节点
```
`.pi` 增加 `RealCalcDone String RealCalcDone Unlimited Login`。
占位节点必须**放在链尾**（有前驱才按"前驱落定→晋升 Pending|0x103"的规则生效）；
`RealCalc` **不要登记成路由**——登记成路由等于又按名直连自举构建，
它必须由候选字典在匹配阶段选一条方案来构建。

**实测（本轮）**
- 循环保持原来的路由捕获（`DbgCatchKeyedPending`）时：链能跑到输入表单并停在
  `RealCalc`（等待候选构建），符合预期；
- 循环换成"单次 `BootstrapCatchInspire` + `BootstrapConstructSolution` + 路由解析"
  时：`[CT]/[RTD]/[BK]` 都在跑、表单也能出，但整体显著变慢（表单到 step≈630）
  且仍无结果、`[JUD]` 为 0——**候选判据没有被触发**，说明匹配阶段没看到该节点
  （或候选页未进入该 BSDM）。

**环境纪律（重要）**：沙盒 daemon 启动期要编译候选方案（prep 里 5 个 + 路由 14 条），
启动后**先等 45~60 秒**再发第一个 op；否则 `register`/`inspire.start` 会 TIMEOUT
（分发器仍在 prep 里，请求被排队但不消费）。

**下一步（唯一）**：让候选构建接上——判据入口已就绪
（`BootstrapCandidateJudgeTestFunction` / `[JUD] pass/screen-out`），缺的是让
`RealCalc` 节点进入 `BootstrapMatchInspire` 的 BEPD 分支并产出 BMIR。

## 期七十：探针定性——`RealCalc` 根本没进挂起链（判据无罪）

**探针**（`BootstrapMatchInspire` 的 BEPD 分支，前 24 次扫描各打一行）：

```
[JUD] catch mi=CalculatorStart. end=1     # 主循环自举页
[JUD] catch mi=CalculatorStart. end=5     # 候选页（5 条 RealCalc 候选）
```

**结论**：候选页确实被扫到了（`end=5`），但**被匹配的节点永远是 `CalculatorStart`**，
`RealCalc` 一次都没出现。所以 `[JUD] pass/screen-out` 为 0 不是判据不生效，
而是：

> `CalcCompute` 图2 抛出的 `RealCalc` 占位节点**没有进入 Pending 链**
> （要么 `CalcCompute` 没被构建、要么该占位符停在 `Untractable|Inspire(0x104)` 未晋升）。

**排除了什么**：不是候选页没登记、不是键域/判据写错、不是页面没被扫描。

**下一步的两个判定点（都不必再猜）**
1. 在 `BootstrapBuildKeyedSolution` 加 `[BK] key=<节点名> slm=<长度>` 指纹——
   确认 `CalcCompute` 是否被构建；没有 = 卡在解析，有 = 卡在图2 部署。
2. 在 `SolutionFactorySecoundNodeOrder` 末尾加 `[SNO] n=<节点数> mi=<各节点名>`——
   确认 `RealCalc` 节点是否被创建、以及它的状态字是否 `0x104`。
   若创建了但一直 `0x104`，说明前驱（`BootstrapSemRelease`/`CopyElement`）没落定。

**纪律**：这类"改了没效果"的问题，先用一行确定性指纹把"节点在不在"定死，
再谈匹配——否则会在判据/键域上白改。

## 期七十一：跑不通的两条形态（都实测过，别再重复）

| 形态 | 结果 | 证据 |
|---|---|---|
| 父链用**图2 静态占位符**（`Untractable`） | 链跑到输入表单后停住，占位符永不被构建 | `[BK]` 只出现 `key=14`(CalculatorStart)；`[MAP] PostKeyed` 一条不出；候选页探针只看到 `mi=CalculatorStart` |
| 父链改成**投递**（`CalcPostKeyedTask` 三处） | 链跑到 `[MAP] FormReceipt enter` 后停住 | 日志停在 FormReceipt，无 PostKeyed 后续 |

**结论**：本沙盒里"图2 静态占位符"和"投递形态"都不足以把多级链跑通；
能出结果的只有基线（1b74293）那种"投递 + 按名直连"的原始形态。
RealCalc 多候选分支要落地，先得解决"挂起节点进链"这一层（占位符晋升或
投递可用），否则判据/候选页再正确也无从触发。

**当前交付状态**：算术链已验证 `3+4=7`（step=118）；`RealCalcToInt*` 候选、
候选页登记、匹配期判据（`[JUD]`）、`CalcPostKeyedTask` 可选参数（spec）都在，
属于"能力已备、投递端未接通"。

## 期七十二：生产-消费不变式——顶层方案必须有生产者，否则补「源头方案」（2026-11-21）

### 概念（用户提出的口径，已写进 AGENTS.md）

> 任何一个解决方案都意味着**移除图1 前置问答流图节点（消费）+ 增加图2 后置
> 问答流图节点（生产）**，两头必须各有归属。

由此得到一条可机器校验的不变式：

| 分类 | 判据 | 含义 |
|---|---|---|
| **源头方案** | 图1 为空（`{}\n{}` 两块，第一块空）+ 图2 节点里出现方案名 | 纯生产者，抛出"最开始那个启发性问题"；**画面上必须无入边** |
| **普通方案** | 图1 非空（`Child ( P… ) Out Pending`） | 消费一个前置问题；必须存在**在它图2 里抛出这个名字**的父方案 |
| **海报方案 (poster)** | 图1 空 + 图2 只声明内建算子（`BootstrapInspireTask` 等，不出现方案名） | "按名解析某个父问题键"的解析入口（如 `RealCalc`），**允许被指向** |
| **候选族** | 图1 消费父问题，而父关系只能由投递/分支表达（`RealCalcToInt*`） | 纯替换视图里必然表现为无入边的「候选入口」，如实标注即可 |

### 症状

前端「全部解决方案」按"只画替换关系 + 上层→下层"口径重排后，顶层出现三类
不合法节点：

1. `CalcCompute / CalcIntDivBody / CalcIntEmpty / CalcIntModBody`：图1 非空，
   生产者只有**投递**（`CalculatorStart` / `CalcIntDiv` / `CalcIntMod` 用
   `CalcPostKeyedTask`/`CalcPostKeyedIf` 抛键）——而投递边按口径不渲染；
2. `UiAppRun / ImGuiAppDashboard / SubAgentLifecycle`：完全没有任何方案抛它们；
3. `RealCalcToInt*`：候选族，父关系是 branch 边（也不渲染）。

即"顶层的前置节点只有消费、没有生产"。

### 定位手法

用 `前端网页/app/server/kernel-adapter.js` 的 `listSolutionGraphs()` 直接算
（KERNEL_MODE=mock 走源码扫描，不必起 daemon）：

```js
// 生产者索引 = 所有方案图2（graph>=1）里的节点 label
// 顶层 = placeholder 入边为 0；图1 = graph===0 的节点
for (const t of tops) for (const n of t._pre)
  console.log(t.stem, n.label, producers.get(n.label) || '*** 无 ***');
```

实测（166 方案）：仅投递供给 4 个、完全无生产者 3 个、候选族 5 个。

### 修复

**源头方案模板**（`KRS/Data/KRS_Solution/<Stem>Source.{lan,pi}`）：

```lan
{
}
{
	<Stem>
	( <目标方案图1 的参数名，逐字复制> )
	<目标方案图1 的输出名，逐字复制>
	Pending
}
```

```pi
EmptyElement EmptyElement Null Unlimited Common
<每个参数名> SuperIndex/String … Unlimited Login
<输出名> String <输出名> Unlimited Common
```

要点：
- 图1 **必须真空**（`{\n}` 后面才是图2），不要写任何节点——写了就变成"消费"；
- 图2 单节点必须是**目标方案图1 的逐字复制**（label/参数名/输出名全同），
  否则前端 `sigOk` 判红、内核替换也对不上；
- 状态词 `Pending`：无前置的图2 首节点只能用 Pending（写 `Untractable` 会永驻）；
- `.pi` 参数用 `Login`（值来自全局参数槽/投递上下文），输出名用 `Common`；
- 命名统一 `<Stem>Source`，前端会按 `isSource` 标「◉ 源头」。

已补 7 个：`CalcComputeSource`、`CalcIntDivBodySource`、`CalcIntEmptySource`、
`CalcIntModBodySource`、`ImGuiAppDashboardSource`、`SubAgentLifecycleSource`、
`UiAppRunSource`。

**数据/视图侧**（`kernel-adapter.js` + `solution-overview.js`）：
- 每项补 `consumes`（图1 label）、`produces`（图2 label）、`isSource`、`isPoster`；
- 顶层判定改为"无入边 **且** 非海报"；顶层里图1 非空的标「◇ 候选入口」，
  海报标「◇ 问题键海报」，杜绝把候选入口当成合法顶层；
- `checkMatch` 对"图1 空的目标"只在**非海报**时判错，海报边界（
  `CalcCompute → RealCalc`）不再误报结构不符。

### 系统调试如何调用源头方案抛问题

```bash
tools/dbg_start.ps1                       # 干净 daemon
# 等 45~60s（启动期要编译候选与路由，太早发 op 会 TIMEOUT）
SVC_EXCHANGE_DIR=…/sandbox/dbg/KRS/Service_Exchange \
  python tools/svc.py sandbox.inspire.start '{}'
python tools/svc.py sandbox.task.register '{"name":"CalcCompute","stem":"CalcComputeSource"}'
python tools/svc.py sandbox.task.post    '{"name":"CalcCompute","count":1}'
python tools/svc.py sandbox.step '{}'
```

实测日志指纹（本轮）：

```
[MAT] name=CalcComputeSource lan-ok=1 pi-ok=1 loaded=1   ← 从源码材化（不需要先归档）
[POST] name=CalcCompute solsi=917545 keysz=16            ← 投递
[PQ] acm=1 / built=1 solview=1 / wb-pre addr=8 / wb-done  ← 实例化 + Replace 拼入图
```

**纪律**：`register` 必须在**刚重启且未步进过**的 daemon 上、紧接
`inspire.start` 之后发；在已泵过几百步的实例上再 register 会把分发器卡死
（`requests/` 无响应，只能重启）。`register` 的 stem 走
`MaterializeSandboxSLM(0, Stem, …)` 直接编译
`KRS\Data\KRS_Solution\<stem>.lan/.pi`，**不必先 `ws.sol.archive`**；
沙盒要拷一份到 `前端网页/app/data/sandbox/dbg/KRS/Data/KRS_Solution/`。

### 验证配方

```bash
# ① 脚本可编译（图1 空是否被编译器接受）
python tools/svc.py ws.sol.compile '{"context":36,"lan":"…/<Stem>Source.lan","pi":"…/<Stem>Source.pi"}'
# → ok=True firstNodes=0 secondNodes=1

# ② 图数据口径
node tools/…（或直接 node -e 调 listSolutionGraphs）
# → items=166 placeholder=42 方向违反=0 顶层 7 个全部 isSource=true
#    poster=RealCalc，候选入口=RealCalcToInt*（5 个），结构不符=0

# ③ 前端
tools/launch/start-all.ps1 -Port 3790 -NoBrowser && tools/launch/verify-conn.ps1 -Port 3790

# ④ 打包侧（强制双环境）：重新打包 → 起包 → 同一份口径
tools/package-service.ps1 -Ver W5.63
dist/Q_A_Service_W5.63/scripts/start-all.ps1 -Port 3792 -NoBrowser
# 实测两侧完全一致：items=166 / placeholder=42 / 顶层 12（7 源头 + 5 候选入口）
# / poster=RealCalc / 结构不符 0，替换边集合逐条相同。
```

> 踩坑：`dist/Q_A_Service_W5.6x` 里的 `KRS\Data\KRS_Solution` 是**打包时**的
> 快照，历史上漏过 `RealCalc*` 等 12 个文件，导致两侧图数据不同（打包侧多出
> `CalculatorStart → CalcInt*` 这类旧版占位边）。判定方法是两侧各拉一次
> `/api/v1/solutions/graphs` 做边集合差；修法只有"重新打包"，手工往旧包里
> 拷文件只能临时对齐。

### 后续（2026-11-22 已解决）：候选族放开分支

候选方案图1 的启发性节点与父方案待消费的占位节点**同构**
（`RealCalcToInt*` 的图1 全是 `RealCalc ( AInS BInS OpInS ) ComputeDone Pending`），
用户据此确认可以把 `branch` 边纳入视图。放开后：

```
边 = 42 placeholder + 5 branch（CalcCompute --(+ - * / %)--> RealCalcToInt*）
方向违反 0 · 顶层 = 7 个且全部为源头（候选入口归零）· 层级 5 层
RealCalcToInt* 各 1 条入边，与海报方案 RealCalc 同层并列
```

实现：`solution-overview.js` 的 `REL_SHOWN = new Set(['placeholder','branch'])`；
`post` / `task` / 断头边仍不画；分支边沿用琥珀色 + 符号标注，统计单列
「N 条分支候选」。口径已同步到 `AGENTS.md` 第 1 条与 `plugin-development`。

### 视图口径补充（2026-11-22 同轮）

| 项 | 口径 |
|---|---|
| 前置/后置分界横线 | 两段都有 → 线在两段之间、标「前置 ↑ / 后置 ↓」；**前置为空也要画**（绿虚线）并标「前置问答流图为空」，源头方案必须能一眼看出 |
| 投递线 | `post`/`task` 的**渲染路径已整段删除**（配色分支、断头短杆、`stubSegs` 全没了）；视图只有占位替换（蓝）+ 分支候选（琥珀+符号） |
| 高亮 | 顶层焦点 → 向下整棵子树；**中间层焦点 → 只一圈直连**（父/子/直连边），不向下扩散。实证：`SubAgentDispatchTask` 旧口径会多亮 `SubAgentEnroll`/`SubAgentKick`，收敛为 3 框/2 边；42 个中间层焦点里 8 个受此影响 |

### 残留

- 运行期"候选筛选 → 构建"仍未打通（受期七十/七十一的挂起链问题限制）；
  本轮只解决**视图口径**：候选族在图上被父方案正常指向。
- 源头方案目前只解决"抛出问题节点"（`[PQ] built=1` 已实证），后续
  "捕获 → 候选筛选 → 构建"仍受期七十/七十一的挂起链问题限制。

## 期七十三：自举构建流水线的「启发特征」重构（2026-11-22）

### 症状

「全部解决方案」视图里，自举构建家族（29 个 `BootstrapInspire*` / `*Post` /
`SolutionBootstrap` / `DbgInspireLoop`）**除了 1 个（SubAgentBootstrap）全是孤岛**：
没有替换边、没有分支边，图上是一堆互不相连的框。

### 定位手法

1. 拉 `/api/v1/solutions/graphs`，按 `from` 过滤这些 stem → 出边为空；
2. 读 `.lan`：图1 全是空 `{}`、图2 是一条算子链，**没有 label==方案名 的节点**；
3. 读 `Q_A_Start/h.cpp/Startup.cpp` 的键表才知道阶段怎么推进：
   ```
   164100 HeuristicA          164101 HeuristicB
   164102 BootstrapContextConstruct

   164103 BootstrapConstructTask   164104 BootstrapConstructBuild
   164125 CleanupA  164126 LogoutA  164127 CleanupB  164128 LogoutB
   ```
   以及 `LoadBootstrapSLM` 的 7 个流水线解法
   （`BootstrapInspireDispatch/Build/CleanupA/LogoutA/CleanupB/LogoutB` +
   `ContextConstructAssign`，档案槽 131114..131119）。
4. 结论：**关系是"投递键 + C++ 按键部署"**，脚本层完全不可见 —— 而视图只画
   placeholder/branch/inspire，所以整条链消失。

### 根因

自举早期实现把"阶段推进"塞进了 C++（`BootstrapPostInspireQuestion ( Engine XxxKey )`
投键、`BootstrapBuildKeyedSolution` 按 `Key→SLM` 查表部署），`.lan/.pi` 只描述
单阶段内部算子。新规范要求「关系必须写进脚本」，旧写法不达标。

### 修复：三层同改

1. **脚本（关系显式化）**
   - 每个阶段方案补**图1**（它消费的启发节点，状态 `Pending`）：
     `Loop( Engine )`、`Dispatch( Engine )`、`Build( Engine ACM )`、
     `CleanupA/B( Engine )`、`LogoutA/B( Engine )`；
   - `.pi` 追加**启发声明**（纯声明，无节点引用 → 运行零影响）：
     ```
     InspireNext1KeyS String BootstrapInspireDispatch Unlimited Common
     ```
     映射（真实阶段流）：
     ```
     Initialize → HeuristicAPost / HeuristicBPost / ConstructPost
     Loop       → Dispatch / Build / CleanupA / LogoutA   （按捕获项择一）
     Dispatch   → ContextConstructPost                    （Buildable 条件）
     Build      → Loop                                    （Rearm 再武装）
     CleanupA   → LogoutA → CleanupB → LogoutB            （LogoutB 之后引擎退出）
     ```
   - `BootstrapInspireInitialize` **保持图1 空**：它是整条自举链的唯一源头
     （Startup 直接部署它），符合"顶层 = 无入边 + 图1 空"。
2. **服务端（kernel-adapter）**
   - 解析 `/^InspireNext\w*KeyS$/` → `rel='inspire'` 边；
   - 该关系不做图1/签名校验（目标可能是海报方案或循环体），只查目标存在；
   - **海报判定收紧**：图1 空 **且只有一个后置节点** 且那不是方案名才算海报。
     多节点的图1 空方案是**源头**——否则 `BootstrapInspireInitialize` 会被
     误判成海报（它的推进关系在 `.pi` 里，图2 自然没有方案名）。
3. **前端（solution-overview / app.js）**
   - `REL_SHOWN` 加 `'inspire'`；青色虚线 `[3,4]` + 线标「⇢ 启发」（悬停带目标名）；
   - 统计单列「N 条启发声明」，`nHidden` 相应扣除。

### 验证

```
ws.sol.compile：8/8 OK（firstNodes=1；Initialize 保持 0）
图数据：inspire 12 条、check 全 true；可渲染 10 条
层级：Initialize L0 → Heuristic*/ConstructPost L1
      Loop L0 → Dispatch L1 → ContextConstruct L2
      CleanupA L1 → LogoutA L2 → CleanupB L3 → LogoutB L4
双环境（W5.63 重打包）：边类型 {inspire 12, placeholder 42, branch 5, post 19} 两侧一致
```

### 注意（口径冲突）

`Loop ↔ Build` 是**真实循环**（Build 的 Rearm 回到 Loop），SCC 折叠后两者同层，
按"上层→下层"强制口径这 2 条边不画。**循环语义保留在 `.pi` 声明里**，视图上
表现为同一层（这是口径的必然结果，不是丢数据）。

### 风险控制（为什么敢改）

- 声明行只在 `.pi`，**没有任何 `.lan` 节点引用它** → 部署期只是多登录一个
  Common 常量，运行期零影响；
- 图1 只作匹配/A-P 边界模板，`SolutionFactoryConstructSecoundNodeOrder` 不会
  实例化它 → 补节点不改运行；
- 没有重新归档（Bootstrap_KRS 档案仍是旧版），运行期继续用旧档案，
  视图立刻反映新脚本；确认无误后再归档即可生效。

## 期七十四：非自举家族去自举依赖——投递改启发占位（2026-11-22）

### 新规范

除自举构建（`BootstrapInspire*`）与其辅助组件（`*Post` 海报、
`BootstrapCatch/Construct/Build/Rearm` 链）之外，**其他知识库的解决方案
不得用 `BootstrapPostInspireQuestion` / `BootstrapPostIf` / `CalcPostKeyed*`
直接投递任务**，应优先用**启发占位节点**推进。

理由：投递依赖自举的键表（164100..164132）与 C++ 按键部署，跨库耦合、
脚本/图上都不可见；占位替换才是"父抛出 → 子消费"的通用机制。

**例外**：带条件的投递（`CalcPostKeyedIf` / `BootstrapPostIf` 由 Bool 决定
抛不抛）无法用占位表达——保留条件节点，改用 `.pi` 的
`InspireNextNKeyS String <目标方案>` 声明推进关系。

### 审阅手法

```python
# 扫 .lan 找投递算子节点 → 取 domain 里的键参数 → 查 .pi 的 String 绑定 → 目标方案
POST_OPS = ['CalcPostKeyedTask','CalcPostKeyedIf','BootstrapPostIf','BootstrapPostInspireQuestion']
KEY_ARG  = {'CalcPostKeyedTask':1,'BootstrapPostIf':2,'CalcPostKeyedIf':3,'BootstrapPostInspireQuestion':1}
```

实测三家族：CalcStart 7 处（3 无条件 + 4 条件）、ImGui 17 处（13 无条件 +
4 条件）、WorkshopDebug **0 处**（它们的自指本来就是占位型，无需改）。

### 改法（无条件投递 → 占位）

把投递节点四元组整行替换成目标方案的图1 首节点签名 + `Untractable`：

```
# 原
CalcPostKeyedTask
( Engine CalcIntInitKeyS )
PostInitA
TraUntractable
# 改
CalcIntInit
( InitSource )
InitResult
Untractable
```

要点：
- 签名必须**逐字复制目标 `.lan` 图1 首节点**（label/domain/range），否则
  `sigOk=false`、视图标红、构建期也对不上；
- 状态用 `Untractable`（有前置，前驱落定后晋升 `Pending|0x100`）；
- 原 `.pi` 的键绑定（`CalcIntInitKeyS` 等）**保留不动**——不再被节点引用，
  运行期只是多一个未用常量；
- 自指型投递改成占位后，`via` 从 `post` 变 `placeholder`，视图环色由青绿变蓝
  （真实来源变了，配色必须跟着变）。
  > **后续修订（同日，投递清零后）**：视图已改为**自指恒占位蓝、不跟随 `rel`/`via`**
  > ——因为 9 条自指全迁成占位后 `via` 恒为 `placeholder`，且残留一条 `inspire`
  > 自指就会复现绿环。配色不再依赖数据当前状态，见 `plugin-development`
  > 「第五轮」。**脚本侧结论不变**：自指优先用占位表达，不要用投递键。

### 检验与结果

```
ws.sol.compile   11/11 PASS
图数据           placeholder 42 → 51（+9）、post 19 → 10（-9）
自指 via         post 5 → 1（只剩 UiLoopTest 这个条件型）、placeholder 4 → 8
```

### 风险控制

本轮**不重新归档**：`KRS/Calc_KRS`、`UiFrame_KRS` 等库里的档案仍是旧版，
运行期继续走旧档案；改动只在源码层，视图/审阅立刻反映。确认运行无碍后再归档。

## 期七十五：循环方案的「启发占位 ∥ 收尾步骤」并行化（2026-11-22）

### 症状

把循环里的投递改成占位替换后，图能连起来了，但**循环一跑就堆积大量不可执行
节点**：每一轮新建的占位节点长期停在 `Untractable`（"待前驱"），循环推进越来
越慢甚至卡死。

### 根因

`.lan` 图2 是**串行链**，占位节点排在收尾步骤之后：

```
ImGuiInit → ImGuiNewFrame → ImGuiRender → ImGuiDestroy → CopyElement → [占位] → SemRelease
```

占位的"图内前驱"因此包含 `ImGuiDestroy` / `CopyElement` / `BootstrapSemRelease`；
而占位指向的下一轮方案又在等本轮的东西 → **循环依赖 + 串行前驱 = 永久待前驱**，
每轮新增一个悬空节点。

### 修复：并行构造

把「抛下一轮」与「本轮剩余步骤」放进同一个 `[ ]`：

```
	ImGuiRender
	( LsCtx )
	LsRendered
	TraUntractable
	[
		UiLoopSelf2
		( Engine )
		LoopSelf2Done
		Untractable
	][
		ImGuiDestroy
		( LsCtx )
		LsDestroyed
		TraUntractable

		CopyElement
		DoneS
		LoopSelfDone
		TraUntractable

		BootstrapSemRelease
		( Engine SemKUiLoopSelf )
		SemRelS
		TraUntractable
	]
```

- 分支 1 = 占位（只等 `ImGuiRender` 落定就抛，不再等收尾）；
- 分支 2 = 收尾链（Destroy → CopyElement → SemRelease），并行收场；
- 解析器规则：`][` 是同一并行构造的兄弟分支，各分支首节点共享输入链，尾节点合并。

### 判定「哪些算收尾步骤」

按算子族归类，不按位置猜：
`ImGuiDestroy` / `CopyElement`（写完成标记的那一个）/ `BootstrapSemRelease` /
`BootstrapWaitInspireDrain` → 归入并行分支 2；其余（Init/NewFrame/Render/业务节点）
留在前置。

### 落地与验证

16 个循环方案（`UiLoopSelf{,2}`、`UiLoopGate{,2}`、`UiLoopQ{,2}`、`UiFrameA/B`、
`UiFrameSelf{,2}`、`UiFrameLoopA/B`、`UiGateTick{,2}`、`UiLoopOnce`、`UiLoopTest`）：
- `ws.sol.compile` **16/16 PASS**（`secondNodes` 由 5~7 保持，并行构造被正确解析）；
- 图数据关系不变（`placeholder 76 / self 9 / inspire 16 / branch 5 / task 4`）；
- `UiLoopSelf` 图2 变为 `… ImGuiRender → [占位 UiLoopSelf2 ∥ Destroy→Copy→SemRelease]`。

### 注意

- 自指型（占位 label == 自身，如 `UiGateTick2`）同样适用：占位与收尾并行后，
  "下一轮的自己"不必等本轮收尾；
- 并行**不改变**替换语义（占位仍是 `Untractable`，前驱落定后晋升），只是把
  前置范围从"整条收尾链"缩到"真正必要的那一步"；
- 改动未重新归档，运行期仍用旧档案；归档后生效。

## 期七十六：投递→占位迁移速查表（2026-11-22，覆盖期七十四/七十五）

期七十四讲了"无条件投递怎么改"、期七十五讲了"循环怎么并行化"。本节是
**动手前的决策表**：拿到一个投递节点，先判它属于哪类，再照对应写法改，
避免"条件投递也当无条件改"（会丢 Bool 语义）或"自指当成互指改"（会多点一个环）。

### 一、三类投递，三种改法

| 投递形态（`.lan` 里的算子） | 语义 | 能否用静态占位表达 | 改法 |
|---|---|---|---|
| `CalcPostKeyedTask` / `BootstrapPostInspireQuestion`（**无条件**） | 无条件把某方案作为父任务抛出 | **能** | 整行换成目标方案图1 首节点签名 + `Untractable`；`.pi` 键绑定保留（不再被引用） |
| `CalcPostKeyedIf` / `BootstrapPostIf`（**有条件**，键在 Bool 之后） | Bool 成立才抛 | **不能**（占位没有"为假就不抛"） | 脚本层**保留条件节点**；把键值显式绑成**目标方案名**，由数据层归为「条件占位（`cond`）」；脚本里可补 `InspireNextNKeyS` 声明 |
| 键绑定 == 自身（自指型） | 把任务再抛给自己一次 | 能 | 写成占位（label/签名 = 自身图1），**不要**保留投递键；视图会自动画蓝色自指环 |

**判定口诀**：算子名带 `If` → 条件类；键值 == `.lan` 里的方案名 → 条件占位；
键值 == 自身方案名 → 自指占位；其余 → 无条件占位。

### 二、无条件迁移的三步（照抄即可）

```lan
# 原（投递）
CalcPostKeyedTask
( Engine CalcIntInitKeyS )
PostInitA
TraUntractable

# 改（占位：目标方案 CalcIntInit 的图1 首节点逐字复制）
CalcIntInit
( InitSource )
InitResult
Untractable
```

1. **逐字复制**目标 `.lan` 图1 首节点的 label / domain 参数名 / range 名 ——
   少一个参数或改一个名，`sigOk=false`，视图标红且构建期匹配不上；
2. 状态词写 `Untractable`（该位置有前置）；若它成为图2 **首节点**才写 `Pending`；
3. `.pi` 里那条键绑定（`CalcIntInitKeyS String CalcIntInit …`）**保留不动**：
   已无节点引用，部署期只是多登录一个常量，运行期零影响；**不要**再补
   `InspireNext*KeyS` 指向同一个目标——那会画成"蓝+绿"两根线（数据层虽有去重，
   但重复声明本身就是脏数据）。

### 三、迁移后必须核的四件事

| 核什么 | 怎么核 | 期望 |
|---|---|---|
| 编译 | `ws.sol.compile` 逐份 | `firstNodes`/`secondNodes` 与原值相同 |
| 签名同构 | 占位节点签名 vs 子方案图1 首节点 | 逐字相同（视图不标红） |
| 图内前驱 | 读占位节点所在位置的输入链 | 循环方案里**只能是业务最后一步**，不能含收尾节点 |
| 关系不增不减 | `/api/v1/solutions/graphs` 的 rel 分布 | `post` 递减、`placeholder` 等量递增，总数不变 |

### 四、顺序（顺序错了会来回改三遍）

1. 先改**非循环**方案（`CalculatorStart` 这类入口）；
2. 再改**互指循环**（`UiFrameA/B`、`UiLoopQ*`）；
3. 最后改**自指**（`UiGateTick*`、`UiLoopOnce`），因为自指签名是自己，
   改错只会表现为"环的形状不对"，没有编译错误可依赖；
4. 每类改完立刻 `ws.sol.compile` + 拉一次关系分布，别攒到最后。

### 五、残留与风险（本轮真实状态）

- 16 个循环方案（并行化版）**已归档**到 `UiFrame_KRS`（ctx61 / entry66195 /
  offset 0x3C0000），单次 3 帧 `imgui.runscript` 已实测；
- **没有**做长时间多轮压力运行：循环里"不再堆积 Untractable"目前是
  "前驱集合缩小"的推论 + 单次帧循环实证；
- 条件占位（`CalcIntDiv`/`CalcIntMod` 的 Body/Empty）脚本语义未变，仍是内核
  按 Bool 择一；数据层把它当占位画，是**表示层**的重分类。

## 期七十七：`script` 依赖从哪来——跨库映射名就是依赖（2026-11-22）

依赖图里的「脚本语言依赖」不是人工标注，而是**从 `.lan` 正文算出来的**：

1. 取本库已归档方案名（`ws.sol.list {context}`）；
2. 读该方案的源 `KRS/Data/KRS_Solution/<Stem>.lan`，把"大写开头标识符"收集为映射名
   （跳过 `{ } [ ] ][` 与 `(…)` 引导行、以及四个状态词
   `Tractable/Untractable/TraUntractable/Pending/Wait`）；
3. 映射名若等于**另一个库**的方案名 → 两库之间形成一条 `script` 依赖边。

**含义**：你在方案里写了别库提供的映射名，就在两个知识库之间建立了一条依赖。
所以「给某库新增一个会被别库调用的映射」以及「把某个映射搬去别库」，
都会改变依赖图（也会影响按依赖图做的分层与库归属审阅）。

口径自检（数字对不上时按这个查，别先怀疑扫描器）：

```
KRS/Data/KRS_Solution/*.lan            163 个（另有 cases/ 4 个 = 源文件 167）
归属表 170 个 stem，其中 163 个有源码  → 覆盖不是瓶颈（167 个方案有归属裁决）
实测跨库命中只有 4 条：
  认识论来源知识库 ⇄ MathInit_KRS        （×4）
  认识论概念知识库 ⇄ Calc_KRS            （×4）
```

**不要为了让图上出现"双色边"去放宽这条判定**（例如把"引用其他库对象"也算脚本
依赖）——那等于把意向性依赖重复计一遍，语义立刻混乱。用户 2026-11-22 明确选择
保留严格边判定：边级兼有为 0 就是 0。


## 期七十八：占位的兜底——「默认空方案」必须同签名（2026-11-22）

**症状**：范式/服务类方案的图2 抛出占位（`<目标方案名> <参数…> <输出>`）后，如果目标库
没装载、或没有任何方案被加载，这个占位既不会被捕获也不会消失，整条链**永久挂起**。

**根因**：占位只能被**同签名**的消费者收掉——label、参数名、输出名三者逐字相等。
"缺省什么都不做"不是一个选项，必须显式提供一个同签名的空方案。

**修法（两条，缺一不可）**

1. 同签名空方案 `ParadigmEmpty<Label>`：
   ```
   {                                   {   CopyElement ( EmptyElement ) <输出>   Tractable
       <Label>                             BootstrapSemRelease ( Engine SemK<名> ) ...
       ( <参数…> )                     }
       <输出>
       Pending
   }
   ```
   图2 **只清空输出 + 收尾**；不要伪造结果（把某个输入写成输出会让下游拿到假数据）。
2. 派发侧带一条并行的空收尾分支：
   ```
   [ <正常计算> ][ ParadigmEmptyTask ( <原因码> ) Closed ]
   ```
   由通用空方案 `ParadigmEmptyClose` 消费，保证"没匹配到任何范式"也有明确收尾。

**注册策略**：同签名空方案**默认不注册**——它与真实方案图1 同构，同时注册时路由择优
顺序未验证，可能被空方案抢走而静默不干活。只在"目标确实未装载"的部署形态注册空方案，
装载真实方案后改注册真实方案。

**自检**：`tools/paradigm_fallback_gen.py --check` 扫 `Paradigm*.lan` 图2 的外部占位并核对
签名；`--gen` 补生成。判据只有一条：**占位签名 == 空方案图1 签名**，逐字比对。

**边界**：占位状态词仍按 §1 的硬性规则——无前置的占位/模板节点写 `Pending`；
有前置的写 `Untractable`/`TraUntractable`。空方案图1 头节点属于"占位/模板"，写 `Pending`。


## 期七十九：把已有方案编排成「范式」——五步链的写法（2026-11-23）

**场景**：某个知识已经有成熟方案（例：三段论库的 `SyllogismDecode/Stage1/Stage2`），
现在要把它作为一个**范式**接进范式管理生态，让它以问题身份被执行，而不是"另写一份算法"。

**写法（已验证编译/归档/登记）**：

1. 图1 = 范式问题签名（`ParadigmSyllogismRun ( MoodCode FigureCode ) Verdict`）。
2. 图2 = **同签名占位链**，逐个接住已有方案：
   ```
   SyllogismDecode ( MoodCode FigureCode ) DecC1     Pending        ← 占位首节点写 Pending
   SyllogismStage1 ( MoodCode FigureCode ) C1        TraUntractable
   SyllogismStage2 ( DistMSum Mid1Pos … )  RuleValid TraUntractable
   ParadigmStep    ( One Five )            Next      TraUntractable ← 走范式机制
   ParadigmTrace   ( Zero )                TraceCount TraUntractable
   CopyElement     ( RuleValid )           Verdict   TraUntractable
   BootstrapSemRelease ( Engine SemK… )    SemRel…   TraUntractable
   ```
3. `.pi` 关键：**被调用方案写入的中间槽，本方案要用同样槽名以 `Login` 声明**
   （`DistMSum/Mid1Pos/Q1..Q3/CoNeg1..3` 等），否则 SubEES miss；常量输入用 `Common`；
   每个 Login 槽给**互不相同的初值**（同值会共享存储）。

**踩过的坑**：`ws.sol.archive` 一定要带 `entry`（否则 `archive_unreachable`）；
首次归档若失败留下半个组，`ws.sol.list` 会出现同名两条 —— 清归档区后重归档一次、
**重启内核**再验（源名索引是启动时预热的）。

**边界**：范式链只做编排与追踪，**不复制算法**；算法实现永远留在原库（跨库 xref 引用）。


## 期八十：闭环验证的写法——把"喂输入 + 比对期望"做成库内方案（2026-11-23）

**问题**：宿主的沙盒 op 不支持参数绑定，按归档 SI 跑方案时输入是未绑定的
`SuperIndex` 参数（实测连 `MathUIntAdd` 都读不到数值），于是"算得对不对"没法断言。

**改变测量方式**：不要指望外部喂参数，而是新增一个**案例库**，让它自己的方案完成
"生成输入 → 调被测方案 → 比对期望"，外部只读一个 `Match`：

```
ParadigmSyllogismCaseRun ( Index ExpectedValid ) → Match
  图2：Generate(Index) → <被测范式链>(Mood,Fig) → Check(Expected, Verdict)
```

要点：

1. **输入用编码生成，不用外部绑定**：`Index` 一个整数经整数除模反解出全部输入
   （`Figure=Index/64+1`、`Mood=Index%64`），纯算术、可复现。
2. **期望值来自有据清单**（24 有效式/显式反例），不要就地算一遍当期望——那等于自证。
3. **比对用两条不等式**：`(Exp≥Act) ∧ (Exp≤Act)` 就是相等，不必找 `UIntEq`。
4. **一次读数覆盖多层**：`Match=1` 同时证明编码、被测范式链、结论层传递都没改坏结果。
5. 判据也给位权（G1–G4 = 1/2/4/8），失败时按位定位是哪一条不成立。

**边界**：案例库只描述"跑什么、期望什么"，**绝不解释原因**；原因去看轨迹（P03）
与依据链（P05）——三者的职责不能混。


## 期八十一：沙盒循环方案（DbgInspireLoop）的链头必须用路由驱动原语（2026-11-23）

**症状**：系统调试投递的键在 `qflow` 里永远是 `pending`；`[CHF] keys=1 builds=0`；
`QA_DIAG=1` 下看到 `[CT] pending=N` → `[BCI] pre-match mi=0..` → `[JUD] catch mi=<键>`
→ 没有任何匹配产物。

**根因**：`KRS/Data/KRS_Solution/DbgInspireLoop.lan` 链头是
`BootstrapCatchInspire ( Engine BSDM )`——它要求先在**档案字典（BSDM/SMIMD）**里
匹配出候选方案；而沙盒这条路是**路由驱动**的（`DbgRoutes`），
`ServiceRouteDomain` / `BootstrapBuildKeyedSolution` / `DbgCatchGenLive` 全按
`DbgCatchKeyedPending` 写。

**正确写法**：

```
{
}
{
	DbgCatchKeyedPending
	( Engine DbgRoutes )
	BCR
	Tractable

	BootstrapConstructSolution
	( BCR Engine ACM )
	DictBuilt
	TraUntractable

	ServiceRouteDomain
	( BCR DbgRoutes Engine ACM )
	BKDom
	TraUntractable

	BootstrapBuildKeyedSolution
	BKDom
	Produced
	TraUntractable
}
```

`.pi` 不需要新增参数（`DbgRoutes String DbgRoutes Unlimited Common` 已在）。

**验证**：投递某键后链节点数从 1 长到 N（实测 `CalculatorStart` → 31、
`ParadigmSyllogismCaseView` → 6），`vars` 从 0 涨到 26+。

**踩坑记录**：
- 该改动只有在**全新 daemon** 上才部署成功；在"上一轮部署失败过"的实例上会
  `code=4` 并把服务线程卡死（之后任何 op 超时）。改脚本后一律 `sandbox.reset`。
- 顶层 `{}`（前置图）为空是这类循环方案的前提：`DeployLoopSolution` 用它区分
  "被抛出的问题（Ask）"与"要部署的链（第二图）"。

## 占位状态的三分法：`Pending` / `Untractable` / `TraUntractable`（2026-11-23 补强）

同一句话"这个节点不是本地能算的"，在引擎里是三种完全不同的语义，写错就活锁：

| 写法 | 语义 | 用在哪 |
|---|---|---|
| `Pending` | Ask：节点本身就是对外抛出的问题 | 方案图1 的首节点（源头/消费声明） |
| `Untractable` | 惰性：本地不可执行，**只等替换** | 图2 里 label==另一个方案名 的**方案占位** |
| `TraUntractable` | 待前驱：前驱一就绪即提升为 `Tractable`，再**按 MI 找宿主算子**执行 | 宿主原生算子（`UIntAdd`/`CopyElement`/…）与机件节点 |

两条硬结论（都踩过）：

1. **方案占位必须是 `Untractable`**。写成 `TraUntractable` 会被提升后按算子名执行，
   找不到实现就原地重试 → 链不推进（`ParadigmSyllogismRun` 六个占位实证）。
2. **原生算子必须是 `TraUntractable`**。写成 `Untractable` 永远等不到提升，
   卡在 `pending/untractable` 不动（`ParadigmSyllogismCaseView` 的
   `CopyElement ( FormFields ) FieldMask` 实证：整条链一路推进到它前面就停住，
   改成 `TraUntractable` 后立刻变 `tractable → done`）。

判据可机械执行：`tools/normalize_placeholder_state.py` —— 图2 节点名在
`KRS/Data/KRS_Solution` 下**有同名 .lan** 才算占位；若该名同时出现在宿主
`SvcPMapTable`（`{ "X", &X }`）里，按原生算子处理不改（反例
`ServiceInspectContexts` 既是方案名又是原生路由算子）。
改完 `.lan` 之后**必须重新归档**，否则执行侧（沙盒/stem 物化）与归档侧不一致。

## 期七十四：`ws.sol.archive` 的 archive_failed 三处根因（2026-11-24）

### 症状

方案能通过 `ws.sol.compile`（`firstNodes/secondNodes` 都正常），但 `ws.sol.archive`
一律 `ok=False err=archive_failed`，payload 为空列表；库文件夹里没有新增对象，
`daemon_err.log` 里连 `stage_*` 都没有（`[ARCW] in … f=1 s=1` 之后直接
`[ISE] gate aok=0 end=0 entry=0`）。

### 三处根因（逐条实测定位）

| # | 位置 | 根因 | 修法 |
|---|---|---|---|
| 1 | `Solution/h.cpp/Solution_Language.cpp`<br>`Recursion…ParameterDataLengthCalculate` / `…ParameterToData` | 叶子判据写成 `Domain.Size == 0`。这个元素是「序表(0..n-1) + 叶子键值(下标1)」的杂合体：裸名叶子由 `NewOrderedPairFunction` 建出 `Size=sizeof(Element)*2`；`( )` 空参数组由 `UIntNewElementOrderFunction` 建出 `Size=0`；单元素组 `Size=sizeof(Element)`。后两者 `Size!=0` 却不是序表，旧判据走进 for 循环对叶子键值做 `ElementOrderSetTest` → throw | 两侧都改成按**子键个数为 0** 判定 |
| 2 | 同上两侧 | 后图的 `RangeTree` 可能是**未初始化的空树**（`KeySpace=nullptr`）。`GetEleOrder` 是裸指针运算 `((Element*)Order.KeySpace)[Index]`，读下标 1 直接 AV | 两侧加空树分支（按空叶子计长 / 写长度 0 的槽） |
| 3 | `Workshop_Base/Workshop_Base.vcxproj` | `Release\|x64` 的 `ConfigurationType` 是 **Application**（`Debug\|x64` 才是 `DynamicLibrary`）。Release 从不出 DLL，只产一个 3984 字节的空导入库，而 KRS 字典与运行时加载的是 `Workshop_Base.dll`。**于是对 `Workshop.cpp` 的任何改动都不会进入实际运行的 DLL** | 改成 `DynamicLibrary`，与 Debug 一致 |

### 定位手法（值得复用）

1. **别信 exe 存在就以为代码进去了**：先 `python -c "b=open(f,'rb').read(); print(b.count(b'<新增字符串>'))"`
   确认新字符串真的在二进制里。`Service_Base.exe` 有 `_arcw2.log` 但没有
   `workshop-archive`，一眼看出 Workshop 的改动没进链接。
2. **找出真正被加载的那一份**：KRS 字典（`KRS/KRS_Base/65558.txt`）里的 Dll 记录
   写的是 `..\..\x64\Debug\Workshop_Base.dll` —— 服务加载的是 **Debug** DLL，
   改 Release 完全无效。
3. **`stderr` 不可靠时用绝对路径写文件**：`--daemon` 以相对路径 `freopen`
   `daemon_err.log`，进程工作目录一变就写去别处。诊断改成
   `fopen_s(&F, "D:/…/_diag.log", "a")` 才稳定可见；且共享读要等进程退出。
4. **双 obj 目录陷阱**：`Service_Base/x64/Release/*.obj` 与
   `Service_Base/Service_Base/x64/Release/*.obj` 同时存在，前者是旧的，
   看错就会误判"没重编"。
5. **`Rebuild` 也会被占用的 exe 挡住**：先 `stop-all` 再编，否则
   `LNK1104: 无法打开 Service_Base.exe`。

### 验证口径

```
同一份 .lan，有无 ( ) 两种写法都应 archive=True；
归档后 kbase.objects 应出现完整对象链：
  档案(ShowStream+SolutionInformationManager) → Info(SBRQAFM/SARQAFM + 4 参数字典)
  → 前图/后图(SBRQAFM 四件套) → 4 个 CannedData 数据流
ws.sol.list {context} 里能看到方案名与 archiveSI。
```

### 附带工具

- `tools/lan_check.py`：按解析器**固定顺序**核对 `.lan` 节点行
  （算子 / 域 / 输出 / 状态词）。三行简写（算子+输出+状态）会被读成
  算子/域=输出名/Range=状态词/**状态词=下一行**，在任何位置都失败
  （文件末尾同样）——这也是 `stage_lan` 的常见成因，跑一遍就能定位。
- `tools/qfm_archive.py`：带基线自检的归档工具（先编译一个已知方案验证
  `ws.sol.compile` 通路，再归档目标），避免"总线坏了却在猜方案"。

## 期七十五：图 2 超过 32 个节点就编译失败（2026-11-24）

### 症状

`ws.sol.compile` 对某个方案恒定 `compile_failed`，payload 里 `error` 为空
（连 `stage_lan` 都没有），而**同一份文件删掉几个节点就能过**。
分水岭非常整齐：**32 个节点通过、33 个失败**，与节点形态无关
（`CopyElement x N` 与 `UIntAdd x N` 表现完全一致）。

### 根因：节点序表的页数组从未预建

节点序表按「页数组」组织：第 i 个节点落在 `Order[i/PageSize][i%PageSize]`。
但 `NewSolutionLanguageNodeOrderFunction`（及 `QuestionNode` 的同名函数）
**只建了参数（PageSize / End / ExpandSize），没有创建 `SLNO_Order` 页数组**。
于是：

- 扩容判据是 `End % PageSize == 0 && End/PageSize == 当前页数`，
  而当前页数恒为 0 ⇒ 只有 `End==0` 那一次成立，之后**永不扩容**；
- `End` 推到 32（= `PageSize*2`）时，写入位置是第 2 页第 0 槽，
  那一页不存在 ⇒ 空 `KeySpace` 解引用 ⇒ 进程内 SEH ⇒
  宿主 `catch(...)` 只看到 `compile_failed`，拿不到任何阶段名。

所以错误信息为空不是"没接日志"，而是**异常根本没走到能打日志的地方**。

### 修法三处，缺一不可

1. **预建页数组**：Solution 侧 64×16 = 1024 节点，QuestionNode 侧
   64×32 = 2048 节点。常规规模直接走不到扩容分支。
2. **扩容判据 `==` 改 `>=`**：预建之后 `End/PageSize` 会小于页数，
   原来的 `==` 再也匹配不上，等于把扩容彻底关死。
3. **扩容只新建新增页**：原实现对**全部**页重调
   `UIntNewElementOrderFunction`，会把刚写满的整页重置（扩容时机恰好
   落在页边界上，重置的正是那一页）——这条比上限本身更隐蔽。
   顺带修掉 `for (midI; ...)` 缺初值的越界。
4. 另加 `else if` 兜底：`End` 一旦越过已有页就补齐，绝不在不存在的页上写。

### 验证口径

```
n = 32 / 33 / 64 / 300 / 1024 / 1100   全 OK（跨预建边界的扩容路径也算）
全量回归：KRS/Data/KRS_Solution 187 个方案，compile 失败数 = 0
运行期：dbg 沙盒投递三段论案例，链推进到 8 链 36 节点，单步 ~586ms
```

`tools/node_limit_probe.py` 用"同一模板逐行加长 + 二分"量这个上限，
比对着方案改一晚上快得多。

### 排查这类问题的方法论

- **先量阈值，再读代码**。第一步不是打开 `.cpp` 找 `32`，而是用二分问
  "多少个节点会挂"。阈值一旦落到 32 这种整数上，几乎必然是与
  `PageSize` 相关的容量问题，范围立刻收窄。
- **别信"错误信息为空 = 没插桩"**。空 `error` 本身就携带信息：
  说明异常没到达任何 `WsStage = "..."` 赋值点之后的 catch。
- **改 PageSize 做对照实验**。把 16 改成 4096，如果 33 立刻通过，
  就锁定是容量；如果仍然失败，才该去查别处。（本轮就是靠这一手
  在"预建页数组"和"另有上限"之间做了一次干净的分叉。）

---

## 同名歧义：方案名与内建算子同名（2026-11-25 审阅）

### 症状

某个 `.lan` 的图2 里有一个节点 label 与**方案自身同名**，看起来像自指递归，
但它其实是在调用同名内建算子。这种点最容易出两类错：

1. 被误当成自指占位 → 方案替换自己，静默自噬；
2. 写 `Untractable` 时被 `SolutionFactory` 打上 `Inspire` 位，变成"等构建
   同名方案"的占位，而它真正要的是执行算子。

### 判定流程（按顺序，任一不满足就不该做占位替换）

**① 比签名**。占位替换的硬性前提是「占位节点签名逐字复制目标方案图1」。
把图1 签名和图2 里那个同名节点的签名并排放：

```
图1            ( SvcPackage )        → PkgCopy
图2 同名节点    ( EESEle CoreSI )    → PayPkg        ← 完全不同的签名
```

签名不同构就一定不是占位，是**调用同名算子**。

**② 查这个名字是不是算子**。三个来源都要查，只看一个会漏：

| 来源 | 位置 | 说明 |
|---|---|---|
| ESM 名字表 | `ESM_Manage_Lib.cpp` 的 `ESM_Lib_NameOrder` | 1030 个，纯 C++ 内建 |
| KRS 库算子名表 | `KRS/<X>_KRS/524*.txt` | **DLL 导出的算子**，不在 ESM 表里 |
| 前端静态映射 | `web/app/server/static-maps.json` 的 `kind:"Map"` | 与方案无关 |

⚠ 只看 ESM 表会误判：`ServiceInspectContexts` 在 `Service_KRS/524293.txt` 里，
ESM 表查不到（实测 `overlap=0`），但它确实是内建算子。

**③ 查它有没有真的被归档为方案**。`GET /api/v1/solutions/owners`，
返回 `{total, owned, missing, rows}`，`rows` 才是方案记录。
实测 192 个 `.lan` 里 187 个有归属、5 个 missing；**不在 rows 里的就不是方案**
——那是"孤儿脚本"（磁盘上有文件，但从没登记部署）。

### 结论口径

- 同名且签名同构 → 是占位，写 `Untractable`；
- 同名但签名不同构 / 该名是算子 / 未归档 → **写 `TraUntractable`**
  （执行型通道：等前驱 → 晋升 Tractable → AllotPD 直接执行算子）；
- 若确认是孤儿脚本（功能已有 C++ Map 直连实现）→ **删掉整个 .lan/.pi**，
  根除歧义，比留一份错误示范更干净。

### 实例：ServiceInspectContexts（已删除）

三条证据齐备后删除。删除前必须确认：

1. 没有别的 `.lan` 引用它（`grep -rn "名字" KRS/Data/KRS_Solution/*.lan`，
   只有自引用才可删）；
2. `static-maps.json` 里那条是 `kind:"Map"`（算子），删方案不影响；
3. 对应能力实测仍可用：`inspect.contexts` 返回 `ok=True` 且
   `si=2 / name=内核语境 / system=true`。

顺带发现的真实设计错误：原 `.lan` 把 `CoreSI` 声明成 `SuperIndex 2`，
而 `Engine` 也是 SI 2 —— 等于把**引擎本体**当「内核语境 SI」传，
`CoreUInt` 恒为 2，`system` 标记永远不可能命中。daemon 的正确实现从
`KbDomain[3]/KbDomain[2]` 取参数，所以删掉这份 `.lan` 是净收益。

### 删除后必须同步的测试

测试里**不要写死具体方案名**。`test_sol_overview_isolated.mjs` 原本断言
`ServiceInspectContexts` 存在，删除后立刻误报。改为从场景动态取：

```js
const sample = aloneItems[0];   // 或按需筛选
```

### 验证清单

- `inspect.contexts` 实测可用；
- `/solutions/graphs` 方案数如预期减少、不再含该名；
- **全量方案编译**：循环跑 `ws.sol.compile`，`failed=0`；
- 前端四项测试 `search/locate/viewport/isolated` 全 PASS。

---

# 附：子图替换链的四条硬约束（2026-11 实证）

这四条都是「[SCOPE] build 报 added=N、但子图节点全部停在 0x7 / 0x104、
后继一片 [SCN] ante-wait」这一**同一个症状**的不同成因。按顺序排查。

## 1. 占位节点必须写 `Untractable`，不能写 `TraUntractable`

`SolutionFactorySecoundNodeStateConstructFunction` 只给
`QN_Untractable` 加 `QN_Inspire` 位（→ `0x104`）。捕获扫描
（`DbgCatchScanCore` 的 `ChainSel=1`）**只认 `0x103/0x104`**。

- 写 `TraUntractable` → 实例化成纯 `0x7`，任何捕获器都不认领，
  `[CATCH] skip a=N raw=0x7` 每轮重复，子链永远不建；
- 写 `Untractable` → `0x104`，被认领后正常构建。

判定：`[BKC] nodes key=<父方案>: ... (st=0x104)` 是健康形态，
`st=0x7` 说明这张占位根本不会被替换。

## 2. 图2 首节点要「有输入」，否则实例化后孤立

`st=0x5`（Wait）且 `ante=[]` = 该节点既没有图内前驱、也没被
`SolutionReplace` 接到父图。首节点只用**纯参数**（`( Index )`）时
在某些写法下不产生前驱边；把首节点改成消费一个上游槽（或让图1
声明两个参数、首节点用「输入 → 常量」形状）即可。

判据：`inspect.flow` 里首节点 `ante` 为空且 `state=wait` 就是这类。

## 3. `SolutionReplace` 的两套下标语义不可混用（已修）

父节点后置序里的每次命中同时需要两样东西：

| 变量 | 语义 | 用途 |
|---|---|---|
| `RemoveAddress[n]` | `Solution_AddNode` 序号 | 取 `AAdd[k]` 的值 |
| `RemoveSlot[n]` | 父节点后置序的**槽下标** | 定位写入、压缩移位 |

`ExpandQFMImpl` 在 `LazyNumber>0` 时**逐页复用空槽**，一次只给一个
地址，N 个节点拿到的地址**不保证连续**。旧代码把 `midJ/2` 当 AddNode
序号用，于是：
- 父节点后置序被写成另一个新节点的地址；
- 或在 1 元素序上算出 `(PAddNumber-RemoveNumber)*2 = 4294967294` 抛出，
  整轮替换被 `ProcessSlotSafe` 的 SEH 吞掉，子图节点全部悬空
  （`inspect.flow` 里高地址段整段消失，只剩低地址的控制面节点）。

压缩循环还有两个附带坑（同样已修）：

```cpp
// ① 循环变量必须重新从 0 起（裸 `for (midJ; ...)` 拿上一个循环的残留值当下标）
for (midJ = 0; midJ < GetEleOrderSize(NewOrder) / 2; midJ++) { ... }
// ② 终点必须是「槽数」（序长是槽数的 2 倍，原来多跑一倍写越界）
unsigned int Slots = GetEleOrderSize(PostQuestionOrder) / 2;
```

## 4. `ws.sol.archive` 不幂等——反复归档会留下同名多组档案

每归档一次就在归档区新占一组（档案槽 + 伴随对象），`ws.sol.list`
会出现多条同名。**路由解析会挑到旧的那一组**，表现为「源码改了、
沙盒行为没变」。清理只能删 `<SI>.txt` 文件（`kb.obj.remove` 清不掉
列表，列表直接扫档案槽文件）。

⚠ **不要整段清空归档区**：那会连库自己的 ISID 结构一起删掉，
`merged.txt` 会被截断（实测 25843 → 9751 字节），库直接坏掉。
误删时的恢复源：`前端网页/app/data/sandbox/<id>/KRS/<库名>/`
（沙盒是仓库的完整副本，`merged.txt` 与 `.txt` 都在）。

正确做法：只删同名条目里**较旧**的那几条槽文件，保留最新一组。

## 5. 诊断指纹（都已常开）

| 指纹 | 含义 |
|---|---|
| `[BKC] addnode-none key=` | 构建返回成功但 `Solution_AddNode` 为空 |
| `[BKC] dead-early key= nodes=` | 新增节点没有一个进可执行链 |
| `[BKC] nodes key=... N(ante=,st=)` | 逐节点的前驱数 + 状态字 |
| `[RPLS] ap i= rn= an=: s→a` | 替换期命中槽 ↔ AddNode 序号对照 |
| `[RPLX] seh-stage=` | 替换期硬件异常（被 SEH 吞掉，不再崩进程） |
| `[BKC] FormSubmit dir=` | 表单写入的解析目录与当前工作目录 |

`[BKC] nodes` 里 `ante=2` 正常（前驱表是 `{地址, 槽号}` 成对存储，
2 个元素 = 1 个前驱）；`ante=0` 才是孤儿。前驱值是 `4294967295`
说明该槽从未被写入。

## 6. 解法登录管理器是**浅拷贝**——交出去的对象会留下空壳

`LoginKRSSolutionManagerFunction` 用 `&=` 把解法放进管理器，而
`SolutionElement` 往往与工厂的 `SF_Solution` 共用同一块缓冲区。
紧随其后的 `ReleaseSolutionFactoryFunction` 会把两者一起释放：

```text
管理器里留下「描述符还在、KeySpace 已释」的空壳
  → 索引 0（SolutionState）侥幸还能读
  → 索引 1/2（RemoveNode/AddNode）已经读作 null
  → 替换期 [RPLS] bounds 恒 rmv=57005，整段「移除父占位」被跳过
  → 替换退化成「只加不减」，父占位永不移除
  → 新增节点前驱被写成 4294967295 哨兵，子链死等一个不存在的地址
```

修法：登录前先 `DeepCopyElement` 到独立元素再移交。

### 连带坑：`DeepCopyElement` 的叶值判定

原判据 `KeySpace != nullptr && Size == 0` 会把 `{uint}` 这类短缓冲
误认成 `{ctx,key}` 叶对，拷贝出来形同空元素。必须补上
`!ElementOrderSetTest(Src, ElementOrderSet)`。

### 判据速查

| 观测 | 含义 |
|---|---|
| `[RPLS] bounds ... rmv=57005` | 管理器里那份解法的 RemoveNode 是 null |
| `[RPS] slot st=1 rmv=57005` | 状态正常但形状是空壳 → 浅拷贝问题 |
| `[BBI] owned rmv=<真值>` | 深拷贝后形状正确 |
| `inspect.flow` 的 `ante=[4294967295]` | 该节点等一个不存在的地址 |
| `[SEM] catch-skip busy a=N` | 该占位的信号量没被释放（链尾没跑到 release） |

## 7. 路由表条目必须深拷贝——浅绑定让 `ElementEqual` 永远判不等

**症状是这一轮最难识别的坑**：

```
[RT] 路由条目 35(18):506172616469676D436173654669656C6400   ← 完全正确
[CATCH] nomatch a=17 key=ParadigmCaseField misz=18 MIB=506172616469676D436173654669656C6400  ← 完全相同
```

**字节一模一样，却判不相等。**

根因：`SvcAutoRegisterRouteKey` 用 `&=` 把 `NmE / SLM / Fl / Ent`
写进路由表——`&=` 只搬运描述符指针。这些元素都是本函数的局部变量，
返回时析构会把 `KeySpace` 一起释放。释放前的内存还没被复用，所以
**诊断读出来"看起来完全正确"**，一旦 `ElementEqual` 真正比对就走垃圾。

修法：路由条目的每个槽都用 `CopyElementFunction` 深拷贝。

### 判据

| 观测 | 含义 |
|---|---|
| `[RT]` 字节正确 + `nomatch` 仍报同 key | 路由条目悬空（浅绑定） |
| `[CATCH] nomatch ... routes=4096` | `Routes` 元素本身已被破坏 |
| `[BBI] guarded-fail code=0xC0000005` | 构建期 AV（以前纯静默，只有 `built=0`） |

### 连带：`__try` 不能与 C++ 异常处理共存

想给"可能 AV 的两次调用"加保护时，若外层函数体内有 `try/catch`，
直接写 `__try` 会 C2712/C2713（"每个函数只允许一种异常处理方式"）。
必须把受保护区抽成独立的 `__declspec(noinline)` 函数，在里面单独开
`__try/__except`：

```cpp
__declspec(noinline) static void SvcSeedSemGuard(Element& Env, Element& KeyEl)
{
    __try { SeedInspireSemKeyItem(Env, KeyEl); SeedInspireSemRelItem(Env, KeyEl); }
    __except (EXCEPTION_EXECUTE_HANDLER) { /* 单项失败只记一行指纹 */ }
}
```

同样，`__except` 里不能用 `GetExceptionInformation()` 之类只能在
`__except` 表达式中求值的内建量——把它们放进 `__except(...)` 的表达式
部分，别放 `{}` 体里。

---

## 从知识库产出测试样例：能不能"直接产生数据"取决于图形态（2026-11-26）

需求形态是「不要再让前端手填，让测试样例知识库直接产生测试数据，并且
在正式解题前先弹表单显示待测案例、答完再弹表单显示比对结果」。这条记下
做这件事时实测到的**四条硬约束**与一条**未解卡点**。

### 一、样例数据放哪：知识库登记 + 生成器转 `.pi`

`.lan` 节点**不能在运行期读意向性对象**（Read 视图的生命周期过不了沙盒
那一层），所以仓库里既有的做法是：数据放知识库对象里，由工具生成
`.pi` 字面量给脚本消费（`CalculatorStart`、`Ui*` 家族都是这个形态）。
本案例的实现是 `tools/case_fixture_kb_gen.py`（建库）+
`tools/fixture_table_gen.py`（把样例表写成 `.pi`）。两边数字必须同源，
改样例时两个工具一起跑。

### 二、方案图只有一个输出名

`{\n 名\n ( 入参 )\n 出参\n Pending\n}` 里出参位置**写多个名字会被截断**：
`Index MoodCode FigCode` 只认第一个，整张图缩成 `snap=1`，表现为
「方案有二三十个节点却只建出 1 个」。需要多个结果时，让下游各自再解。

### 三、首节点必须是运算原语，不能是子方案名

子方案名写在没有前驱的位置、状态再写 `Tractable`，会先被按原语名解析
（找不到），或被当成占位。正确形态照 `SyllogismDecode`：

```
{
	UIntMod        ← 首节点：原语
	( MoodCode Code4 )
	DecC3
	Tractable
	...
	SyllogismStage2   ← 子方案调用：有前驱位置，写 Untractable（=0x104 占位）
```

### 四、归档三件套 + 归档不幂等

`ws.sol.compile` 对新库一律 `context_not_mounted`（`kbase.list` 里明明
`mounted:true`）——因为新库的 SubEES 解析出 `Offset=0`。必须显式给
`kbFolder` / `kbOffset` / `entry` 三件套走 direct folder 分支。

`ws.sol.archive` 不幂等：反复归档会在 `offset+40..` 的高位段留下同名多组
槽。批量重归档前的固定动作是「停内核 → 删掉 `>= 4456488` 那批 `.txt` →
起内核 → 一次归档完」。

### 五、未解卡点：参数被两个节点消费时，图2 不展开

最小复现（已删，形态如下）——三个节点，`CaseNo` 同时喂 `UIntLE` 和 `UIntGE`，
两者结果进 `UIntAdd`：

```
UIntLE ( CaseNo One ) Le  Tractable
UIntGE ( CaseNo One ) Ge  TraUntractable
UIntAdd ( Le Ge ) Index   TraUntractable
```

编译通过（`secondNodes=3`），归档 ok，`task.post` 返回 `code=1`，
`[BCR] pending=8 mi=<方案名>?` 每轮都在推，但**永远没有
`[SEM] acquire key=<方案名>`、没有 `[BKC] nodes`、`inspect.flow` 空图**。
把同样内容改成 `CaseNo` 只被一个节点消费（`CaseFixturePick`，5 节点单链），
立刻能跑完。

对照实测：本仓库所有能跑通的方案，图2 里每个中间值**恰好一个消费者**。
所以写新方案时先按这个约束设计；需要扇出时改成流水线（每步只转交一个
"剩余值"）。

`ParaOrder` 逐槽清零（`SolutionFactoryConstructSecoundNodeOrderFunction`）
已修，但**没有解决这条卡点**——说明问题不在那个复用序，下一步应从
`SolutionFactorySecoundNodeOrderInlinkConstructFunction` 的地址反查
（`GetEleOrder(AddressOrder, <前驱序号>)`）入手，确认同一序被两次引用时
`SLNO_End` 与实际地址表长度是否一致。

### 六、结果表单怎么变成「只读」

`forms.js` 的 `kind` 推断规则：字段带 `val` → `result`（前端只读）。
所以结果表单不需要额外的 kind 子槽（`form body` 只能放 `[title, fields]`
两元素，塞第三个会被忽略）——只要每个字段的元数据序是
`{标签, {标签, 值}}` 两个子元素，就成了静态只读字段。预告表单则用
`{标签, 标签}`（无值），推断为 `input`。

---

## 新方案不能投递的两种静默失败（期七十七）

**① `sandbox.task.post` 返回 `code=6`**：任务键不在入口白名单
`KRS/Workshop_KRS/inspire_entries.txt`。register 会成功（路由表里有它、`[RAPX]`
显示 `mslm=1 sslm=1`），但 post 被拒，链根本不会起。

**根因**：入口字典在内核启动时**只读一次并永久缓存**。往文件里加了行也必须重启
沙盒，否则读到的是旧表。

**纪律**：新增入口一律用 `python -X utf8 tools/entry_registry.py <Stem>` 整表重写
（它会同时同步 `sandbox/dbg` 与 `sandbox/script` 两份），再 `start-all` 重启，最后
用 `post_code == 1` 作为判据。不要用 `printf >>`，末行缺换行会把两行焊成一行、
两条入口一起失效。

**② 方案建出来了但原语一次都没执行**：先查 `[SCOPE] build key=<Key> ... snap=N`
确认节点数，再查 `[PROM] blk a=... ast=0x..` 看节点卡在哪个前驱。若都没有，说明
构建本身没走到——此时看 `[RAPX] ... sslm=`，`sslm=0` 表示路由条目的 SLM 子槽为空，
`ServiceRouteDomain` 会整对丢弃（见 `kernel-runtime-logic` 期七十六）。


## 状态词与前置不匹配：编译通过、运行期才错（2026-11-29 实测）

**症状**：方案编译 `ok=True`、归档 `ok=True`，但运行起来顺序错乱（多个本该串行的节点
同时执行），或某个节点原地不动、整条链停住。

**定位手法**：按"有无前置"逐个节点核一遍状态词。前置的判定**只看输入链是否为空**：

- 块首的裸节点、块首 `[]` 构造的**每个分支首节点** → 无前置；
- `][` 之后的下一分支首节点 → **有前置**（上一分支尾节点）；
- 其余全部 → 有前置。

**根因**：解析器（`FstreamConstructSolutionNodeStateFunction`）只做字面值到状态码的映射，
**不做任何一致性校验**。实测证据：

| 写法 | 编译 | 运行期 |
| --- | --- | --- |
| 有前置节点写 `Tractable` | `ok=True` | 整条链一次性全激活，无视顺序 |
| 有前置节点写 `Pending` | `ok=True` | 停在挂起链上等不到正确迁移时机 |
| 后置图首节点写 `TraUntractable` | `ok=True` | 无前驱却等前缀，永不执行 |
| 状态词拼错（不在四个关键字内） | `stage_lan` 失败 | — |

**修复**：无前置 → 普通工作节点 `Tractable`、占位/模板节点（前置图头、poster 单节点）
`Pending`；有前置 → 一律 `Untractable`/`TraUntractable`。

**验证判据**：`ws.sol.compile` 通过**不足以**交付；必须再跑一次前端"单方案流图"或
`sandbox.step` 看节点执行顺序。完整性规则见 `Doc/MD/Solution_Language_Manual.md` §2.6。

**教训**：`ok=True` 只证明"语法与参数能被物化"，不证明"图的语义是对的"。
凡是动了状态词或调整了 `[ ]` 结构，都要加一次运行期验证。


---

## Unlimited 语境：参数名要被**加工**成语境名

### 症状

`.pi` 的语境列写 `Unlimited` 的参数，工厂算出来的域叶子永远为空；
`[PDLS] l0(0B) l1(0B)`，业务节点的域整片空，`UIntSub` 一类原语拿空域 AV。

### 权威语义（用户口径，优先级高于任何代码注释）

`Unlimited` 表示「这个参数**不属于任何人为命名的语境**」。此时引擎要：

1. 为它**自动分配一个语境名**，使它在语境字典里能和别的参数区分开；
2. 不同的语境名**允许指向同一个语境**（超索引相同）。

关键在于方向：**参数名是被"加工"成语境名，不是参数名本身变成语境名。**
把参数名直接当语境名是错的 —— 那样 `Unlimited` 与显式语境的名字空间会混在
一起，用户真声明的 `Common` 和某个叫 `Common` 的参数就分不开了。

### 数据结构：两个"参数树"要分清

- `.lan` 节点里存的是**未加工的参数树实例**：叶子是 `{空元素, 参数名}`，
  序由叶子递归构成。**定义域和值域都接受这个格式**，不是"只有键是名字流"。
- 工厂加工后才是**实际信息**：`{语境超索引, 实际检索信息}`。

字典的键本身也是参数树（`Select...Dictionaries` 用 `ElementEqualFunction`
比整棵树，不是比单个名字流）。所以"加工语境名"作用在参数名这个**叶**上，
而"按名查字典"比的是整棵键树——两者不要混为一谈。

### 存储事实（决定了实现只能这么做）

| `.pi` 语境列 | `SLPD_ContextInformation` |
|---|---|
| `Unlimited` | **`EmptyElement`**（不是字面串 `"Unlimited"`） |
| 具体语境名 | 该名字流，并 `Login` 到 `SL_MPContext` |

工厂后续**按 `SLPD_ContextInformation` 去语境字典查超索引**。所以自动分配
必须**写回**这一槽，且写回的名字与登记的名字**完全一致**，否则工厂必然查不到。

### 修复：两遍扫描，不能边探测边登记

```cpp
// 第 1 遍：只探测。为每个 Unlimited 行选出未被占用的 "<参数名>#<n>"
//          （# 分隔，避免与用户真声明的 Got0/Got1 撞车）
// 第 2 遍：统一写回 SLPD_ContextInformation + Login 到语境字典（同名）
```

**为什么不能合成一遍**：`Login` 会扩容并重排语境字典的页表，同一遍里
后续的 `Select` 读到的是位移过的行，探测结果就不可信。实测把两步合在
同一个循环里会引入 `register ok=False` 的回归（卡在 `[REG] s4 pre-append`）。

### 验证

```
[CTXALLOC] param=Engine   -> ctx=Engine#0
[CTXALLOC] param=Produced -> ctx=Produced#0
register ContextMaintainSelfTest -> code=1
post     ContextMaintainSelfTest -> code=1     （[CTXMISS] 零触发）
```

### 附带结论：常量不由语言层强制

常量是**常量知识库**的职责（`Constant_Base` 的 `ConstantLoginUInt` 一类
映射）。脚本语言层只负责把参数行登记进字典；某参数要不要在建链时被物化成
常量，由常量知识库按自己的规则决定，语言层不做强制。

---

## 参数表与元素内格式是两个层次（2026-12 修订，用户明确口径）

**症状**：`.lan` 里 `BootstrapBuildKeyedSolution` 只写了一个实参 `BKDom`，
算子 Domain 却有 3～5 个槽。所有按签名取槽的位置整体错位一格——
Engine 位置拿到 BKDom、ACM 位置拿到 Engine。`qfmsz=0`、`rebind newok=0`、
`aadd=0`、`addnode-none` 全部源自这一处，**且没有任何一方报错**，
因为每个槽单独看都是合法 Element。

### 两层必须分开看

| 层次 | 由谁负责 | 约束 |
|---|---|---|
| **`.lan` 实参表** | 解决方案工厂按参数树解析 | 必须与算子 Domain 的槽位**严格一对一**，多一个少一个都是错位 |
| **单个元素内部格式** | 该元素的生产方与消费方 | 只要两端约定一致即可，平铺 / 压缩 / 嵌套都合法 |

**曾经犯过的错**：把 `BKDom`（压缩序）和 Skill 里"平铺键对"的写法当成
"冲突"——那是把两个层次混为一谈。`BKDom` 作为**一个**实参完全合法，
它内部怎么装 16 个元素是它自己的事。

### 正确写法

```
ServiceRouteDomain
( BCR DbgRoutes Engine ACM )     ← 4 个实参，逐槽对应
BKDom
TraUntractable

BootstrapBuildKeyedSolution
( BCR BKDom Engine )             ← 3 个实参，对应 {BCR, BKDom, Engine}
Produced
TraUntractable
```

### 审阅方法（每次改完必做）

把算子签名和 `.lan` 那一行的实参**逐个数**：

```python
sig = {
 'DbgCatchKeyedPending':        ['Engine','DbgRoutes'],
 'BootstrapConstructSolution':  ['BCR','Engine','ACM'],
 'ServiceRouteDomain':          ['BCR','DbgRoutes','Engine','ACM'],
 'BootstrapBuildKeyedSolution': ['BCR', 'BKDom|键对', 'Engine', 'ACM'],
}
```

实参个数 ≠ 签名长度 → 必然错位，且不报错。

### 验证读数

```
[DOMX] n=3: [0 sz=128 b0=30] [1 sz=48 b0=04] [2 sz=160 b0=30]
               BCR 有内容          BKDom          Engine
[DOMG] domsz=5 flags=0 A(3)=1 B(4)=0     ← Engine 槽定位正确
[BK] enter domsz=5 pairs=1 bcr=8 crsz=128
```

`pairs=1` 说明 BKDom 内部的键对被正确解析——这证明"元素内格式两端一致"这条
是成立的，与实参表对齐与否是两个独立问题。

### 一条读数陷阱

`[BKA] i=0 key="0" kl=128 slmsz=48 mapn=1024`：这条打印是**旧路径的逐对遍历**，
按"键+SLM 成对"预测去读压缩域，于是把 BCR 当键、把 BKDom 当 SLM，
`mapn=1024` 是子序被误读成 SLM 后的垃圾值。**它不是结构，是打印项**。
判结构只认 `[DOMX]` 与 `[BK] enter`。

---

## 元素内部格式：必须两端都量，不能靠猜（2026-12 实证）

### 教训

`BKDom` 是我为 `ServiceRouteDomain` → `BootstrapBuildKeyedSolution`
引入的中间元素。生产侧和消费侧各自按"我以为的格式"实现，
结果是**两端都自洽、合起来全错**，而且不报任何错。

真正定下来只靠这一对读数（必须两端都打）：

```
生产侧  [BKW2] n=32 valid=16:
        [0 sz=8   "DbgLoop?"]  [1 sz=112 <slm>]
        [2 sz=12  "CalcCompute?"] [3 sz=112 <slm>] ...
消费侧  [BKP]  n=1: [0 sz=4 "BCR?"]
```

生产侧是对的（`{键, SLM} × 16` 平铺交替，键名正确），
消费侧只收到 3 个元素——**和整个 Domain 的长度相同**。

### 定格式前的三个必查量

1. **容量**：`序{ {键,SLM} × n }` 必须建 `2*n` 个元素。只建 `n` 个时，
   循环里 `[W]` 和 `[W+1]` 的第二次写就是越界，会踩到紧邻元素，
   消费侧读出的"第一组键"其实是邻居的内容。
2. **顺序**：是 `{键, SLM}` 还是 `{SLM, 键}`？交替还是先全部键后全部 SLM？
   —— 打印前 4 组的实际字节，不要读注释。
3. **送达**：生产侧打印的尺寸必须**等于**消费侧收到的尺寸。
   两者不等就不是格式问题，是传递问题（本次就是这样：512 → 48 字节）。

### 判据

> **格式问题与传递问题的分界线：生产侧打印的尺寸是否等于消费侧收到的尺寸。**

- 相等 → 格式问题，回去量顺序与容量；
- 不等 → 传递问题，去看叶子写回路径（`[RET] put-back` 的 `rsz`），
  不要去改生产/消费任何一端的解析。

### 本次状态

生产侧 `[RTD] out3 bkdom=512(n=32)`，消费侧 `[DOMX] [1] sz=48`。
两端格式均正确，阻塞点在 BKDom 跨节点传递被截断，尚未修复。

---

## 单个元素的内部布局是生产/消费双方的私有协议（实测三种形状）

`.lan` 每节点只能声明**一个**输出名，所以"一次要交付多样东西"的唯一正确做法是
把它们打包进**一个**元素，由生产方与消费方约定内部布局。这与 `.lan` 实参表
完全无关——实参表决定 Domain 有几个叶，内部布局决定每个叶里装什么。

本轮 `ServiceRouteDomain → BKDom → BootstrapBuildKeyedSolution` 的实测布局：

```
[0]            BCR（捕获结果副本，写回共享槽用）
[1 .. 2N]      {键, SLM} × N 平铺
[2N+1]         Engine
[2N+2]         ACM（地址分配器；缺它构建器在 askaddr 后 AV）
```

**总项数 = 2N + 3（恒为奇数、>= 5）**。判据、ShapeOk、PairN 三处必须
由同一个公式推出；分别手写奇偶是最常见的连锁 bug 源（本轮先写成 `2N+2`
再改成 `2N+3`，两处判据 + 一处展开全部要跟着改）。

消费端展开时：
- Engine 要从**末尾往前**认（先试 `[PkSz-2]`，带 ACM；再试 `[PkSz-1]`），
  因为它必须"带 QuestionMap 子序"才算，不能靠下标猜；
- `PairN = (EngAt - 1) / 2`，用 `EngAt` 而不是 `PkSz` 推，这样有无 ACM 都能算；
- 展开后**所有取槽必须走 `WorkDomain`**，不能再碰原始 `Domain`。

**为什么必须带 ACM**：`BsBuildInspireGuarded` 在 `[BBS] askaddr` 之后就会用
分配器扩图，空分配器不是"走另一条分支"而是直接 AV
（`[BBI] guarded-fail code=0xC0000005`），表现为 `built=0` 且不报错。
所以"压缩域不携带 ACM、让下游走无分配器分支"这条路在本框架里不成立。

**`.pi` 侧配套**：`BKDom String BKDom Unlimited Common` —— 初值字面量就是
`"BKDom"`（6 字节、非序）。捕获/构建读到时若还没被生产者覆写，
形状判据必须能识别"6 字节非序"并上抛重试（`[BKS] domain-too-small`），
**绝不能**让它落进 `PairNumber` 的减法里下溢。

---

## 把 `BootstrapInspireRearm` 接进自定义循环时要注意输出叶

`BootstrapInspireRearm(Engine, LoopKey, SkipOrder?) → Bool` 是"有界重扫"的
既有原语（见 `kernel-runtime-logic` 同名条目）。但在**非自举**的调试链
（`DbgInspireLoop`）里直接加它，实测两种情况都失败：

| `Rearmed` 声明 | 现象 |
|---|---|
| `String ... Common` | `[PDLS] unbound ... l1(0B)` → `0xE06D7363`（Bool 位置拿到 String 崩） |
| `Bool 0 ... Login` | 同上，`unbound` 依旧，`[RARM]`（扫描指纹）一次都不打印 |

`unbound` 的准确含义（`PollingDriven_Base.cpp` 的 `[PDLS] unbound` 分支）：
**节点的 `QuestionTreeNode` 是空的**，即工厂没有为它建参数叶。
`l0(2B)` 语境段有值、`l1(0B)` 绑定信息为空——绑定名没落到叶子上。

`BootstrapInspireLoop` / `BootstrapInspireBuild` 里同名节点能工作，是因为
它们跑在**自举专用引擎**上，`LoopKey` 是 `SuperIndex 164099`（LoopPost 键）
这类 EES 项，且 Range 由自举流水线的其他节点预建。
`DbgInspireLoop` 走的是沙盒主引擎，两者的语境体系不同，
**不能只照搬 `.lan` 节点名就期望等价**。

结论：自定义调试链要做有界重扫，要么补齐这套语境/预建 Range，
要么走别的路径；直接粘一个 `BootstrapInspireRearm` 节点是不够的。

---

## 在 `.lan` 里把链路展开两遍，并不能得到"两轮捕获"

想法很直接：捕获→构造→路由→构建，再写一遍（`BCR2/DictBuilt2/BKDom2/Produced2`），
末节点串到下一个捕获器即可"结构上"重扫一次。

实测不成立，原因在**串联语义**：

```text
DbgCatchKeyedPending ( Tractable )        ← 第一个捕获器，能跑
BootstrapConstructSolution ( TraUntractable )
...
BootstrapBuildKeyedSolution ( TraUntractable )
DbgCatchKeyedPending ( TraUntractable )   ← 第二个捕获器，永远等不到
```

- 只有**链首**（无图内前驱）的 `Tractable` 节点会被派单；
- 后续所有 `TraUntractable` 节点都在等图内前驱落定，
  而 `TraUntractable` 一旦派单失败会回到等待语义、不再自动推进
  （见 `kernel-runtime-logic` 里"确定性失败不计重试额度"那条）；
- 结果是第二个捕获器 `[CATCH]` 一次都不打印（实测 `anyhit` 仍为 1），
  链路在第一个 `Produced` 处静止，和展开一遍没有区别。

**要点**：`.lan` 里"串行写在同一个 `{}` 块里"表达的是**图内前驱依赖**，
不是"顺序执行两次"。想重复执行必须让后一段重新成为"无前驱的链首"
（例如并行块 `[ ]` 各自开头），而这在本链里会与"必须等上一步产出"直接矛盾。
所以这个方向本身自相矛盾，不是配置写错了。

---

## 61 条父子分解全量核验沉淀的四条脚本硬性规范（2026-12-09）

### 1. 单参算子的 `Domain` 括号铁律：标量域裸写 vs `ElementOrderSet` 域加 `( )`
- **标量域单参算子（严禁加 `( )`）**：`CopyElement`（`&UniversalSet` 原样深拷贝）、`BoolNot`（`&BoolSet`）、`UIntToSuperIndex`（`&UIntSet`）的 `Domain` 直接接收单个标量元素。若误写成 `( Src )`，编译器会构造 1 元 `ElementOrder`（`Size = 16`）：
  - `BoolNot ( Flag )` / `UIntToSuperIndex ( Val )` 因 `16 != sizeof(bool)` / `16 != sizeof(unsigned int)` 未通过域集合校验被永久打回 `Tractable`；
  - `CopyElement ( DoneS ) Out` 会把 16 字节 `ElementOrder` 容器头拷贝进 `Out` 而非 `DoneS` 本体！
  正确写法：`CopyElement DoneS Out TraUntractable`。
- **`ElementOrderSet` 域单参算子（必须加 `( )`，且严禁传 `EmptyElement`）**：`ImGuiCore_Base` / `Monitor_Base` 等插件原语若声明 `Domain = &ElementOrderSet` 并通过 `GetEleOrder(Domain, 0)` 取首参（如 `ImGuiIsValid`、`ImGuiNewFrame`、`ImGuiRender`、`ImGuiDestroy`、`MonitorReport`），即使只有 1 个句柄参数也**必须**写成 `( Handle )`（如 `ImGuiIsValid ( RepostAddr ) ValidFlag Tractable`）。若误传 `EmptyElement`，`PollingDrivenMainFunction` 的空域门控（`Mp->Domain != &NullElementSet`）会直接抛异常将其永久退回 `Tractable`。

### 2. `&NullElementSet` 无参算子必须写 `EmptyElement`，严禁写 `( )`
- `ESM_Base.cpp` 中 `NullElementSetTest` 判据为 `Ele.Size == 0 && Ele.KeySpace == nullptr`（仅 `EmptyElement` 满足；通配任意元素的集合是 `&UniversalSet` 而非 `&NullElementSet`）。
- 对无参原语（如 `ServiceQuestionFlowMaintain`、`MonitorReset`、`MonitorEvaluate`、`ZeroPollingVersion`、`NewUIntElement`、`NewOrderedPair`），`.lan` 的 `Domain` 行必须写 `EmptyElement`（并在 `.pi` 声明 `EmptyElement EmptyElement Null Unlimited Common`），写成空序 `( )` 会因 `KeySpace != nullptr` 被拒。

### 3. 图2 启发性子节点状态规范：有前驱一律 `Untractable`，禁写 `Pending`
- 图1（前置待消费图）首节点恒为 `Pending`（`0x003`）。
- 图2（后置生产图）中凡存在图内前驱的启发性子任务占位节点，状态**必须**写 `Untractable`（部署为 `0x104 = QN_Untractable | QN_Inspire`，前驱全部落定且输出写回 EES 后自动晋升 `Pending|0x100` 触发捕获与子图替换）。若在图2 串行后继上误写 `Pending`，子节点会在前驱尚未产出参数时提前并发抢跑，读到占位初值或空槽。

### 4. `.pi` 中 `Bool <0|1> Unlimited Login` 与 `0xFF00` 保留机件项 `BSDM` 的 1 字节撞键防护
- `0xFF00` 语境中 `SuperIndex(1)`（`BSDM` 自举字典管理器）、`SuperIndex(2)`（`Engine`）、`SuperIndex(3)`（`ACM`）的字节流分别是 **1 字节 `[0x01]`、`[0x02]`、`[0x03]`**。
- `.pi` 若声明 `RunFrameOk Bool 1 Unlimited Login`，旧编译器直接把 1 字节 `Bool(1)`（即 `[0x01]`！）作为 `SLPD_BaseInformation`（EES 项键）；一旦 `ImGuiNewFrame` 等算子向 `RunFrameOk` 写入 `Bool(false)`，就会直接把 `0xFF00` 中的 `BSDM` 覆盖成 1 字节 `[0x00]`，导致整个自举捕获链瞬间失明死锁！
- 内核现已在 `Solution_Language.cpp` 与 `SeedSandboxLoginVarsInner` 中为所有非 `Common` 的 `Bool` 参数自动分配 `[0x40000, 0x80000)` 区间的全局唯一 4 字节 `UInt` 槽键（最低位编码 `0/1` 初值并在播种期物化为 1 字节 `Bool` 值），彻底隔离 `1..3` 保留机件键。编写 `.pi` 时仍须确保输出槽声明类型与原语真实返回类型一致（返回 `Bool` 的原语声明 `Bool 0 Unlimited Login`）。
