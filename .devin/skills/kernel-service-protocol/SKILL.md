---
name: kernel-service-protocol
description: Q_A 内核与前端之间的服务数据交换协议——交换目录文件布局、TLV 类型包编码、请求/响应语义、原子认领与防重放规则。实现位于 Service_Base/h.cpp/Service.cpp。
---

# kernel-service-protocol —— 前后端交互数据文件格式

> 实现代码：`Service_Base/h.cpp/Service.cpp`；导出映射见 `Service.h`。
> 本文档是协议的唯一权威定义；改协议先改这里。

## 1. 交换模型：目录 + 文件

内核与前端不共享内存，走**文件交换目录**。默认目录：

```
KRS\Service_Exchange\
    requests\      前端 → 内核（请求文件 *.req）
    responses\     内核 → 前端（响应文件 *.rsp）
```

- `ServiceRequestNext`/`ServiceRespond` 的目录参数为空元素时用此默认路径。
- 目录不存在时由服务侧逐级创建（`CreateDirectoryA` 不建中间目录，必须逐级）。
- 工作目录约定：可执行文件在 `<repo>\x64\<Config>` 下运行，`..\..` 即仓库根。

## 2. 文件帧（8 字节头 + TLV 载荷）

| 偏移 | 字段 | 值 |
|---|---|---|
| 0 | u32 Magic | 请求 `0x51535251`（"QSRQ"），响应 `0x51535250`（"QSRP"） |
| 4 | u32 Version | 当前 `1` |
| 8 | TLV 载荷 | 单个类型包，见 §3 |

文件命名：
- 请求 `requests\<seq>.req`——`seq` 为十进制无符号整数，**前端必须保证单调递增**（服务侧取序号最小者）。
- 响应 `responses\<seq>.rsp`——`seq` 与请求一致（回显关联键）。

## 3. TLV 载荷：类型包（TypedPackage）

类型包 = 递归自描述结构。**元素侧等价物**为 `Order[2] {类型码 UInt, 内容元素}`，由 `ServicePack` 构造。

线上字节格式（全部小端 u32）：

```
[ u8 Tag ] [ 类型相关负载 ]
```

| Tag | 名称 | 负载格式 |
|---|---|---|
| 0x00 | Empty | 无负载 |
| 0x01 | Bool | `u8`（0/1） |
| 0x02 | UInt | `u32` |
| 0x03 | Stream | `u32 长度` + 原始字节（约定含 NUL 结尾，读取时容忍无 NUL） |
| 0x04 | Order | `u32 子项数` + 子项×N（**每个子项必须是完整类型包**，不允许裸元素） |

> 已验证的坑：Order 子项若放裸 `Order[2]{名包,值包}`（未包类型包）会被编码器按
> `PackageType` 读其 [0] 当类型码 → 序偶内容被静默丢弃。构造 params 序偶时
> 必须对每个 `{名包,值包}` 再做一层 `ServicePack(4, ...)`。

## 4. 请求语义

请求根 = `TagOrder` 包，内容为 `Order[3]`：

| 槽 | 含义 | 类型包 |
|---|---|---|
| [0] | seq 序列号 | `TagUInt` |
| [1] | op 操作名 | `TagStream`（如 `service.ping`） |
| [2] | params 参数表 | `TagOrder`，内容 = 序偶包序：`Order[N]{ Pair包 }`，每个 Pair包 = `TagOrder{ Order[2]{名包(TagStream), 值包(任意)} }` |

### 4.1 内置操作（op）

| op | params | 响应 payload |
|---|---|---|
| `service.ping` | — | `TagStream` `"pong"` |
| `service.echo` | 任意 | `TagOrder`：params 原样回显 |
| `service.shutdown` | — | `TagStream` `"bye"`，随后引擎置退出标志 |
| `inspect.snapshot` | — | `TagOrder` 序偶表：运行快照 `{uptimeSec, served, pending, krsObjects, krsMounted, runtime, note, exchangeDir, contexts, machines, questionFlow, flow}`——其中 `contexts`/`machines`/`questionFlow`/`flow` 直接复用下面三个 inspect op 的真实内核输出 |
| `inspect.contexts` | — | `TagOrder` 包序：`[{si, name, type:"SuperIndexSubEES", count, objects, totalSize, system, params:[{name,type:"SuperIndex",value,context,from:"SubEES"}]}]`——**真实语境注册表**：经 `ServiceInspectContexts` 映射遍历 `EES[EESSubEES]` 全部登记项（异构表，非 SuperIndexSubEES 项由 Parameter 布局守卫跳过）；`system:true` 仅内核语境（Domain[1]=内核语境SI）；`params` 截前 24 个占用对象SI。Domain=`{EES, 内核语境SI}` |
| `inspect.flow` | — | `TagOrder` 序偶表 `{nodes:[{id,label,state}], edges:[{from,to}], counts:[{state,count}]×8}`——**当前问答流图**：经 `ServiceInspectQFlow` 映射在 `QuestionFlowMapMutex` 锁内扫 `KRSPDZ[KRSPDZ_QuestionMap]` 页表节点（每节点 QuestionNode_Struct，`MapActiveState&0x7` 得态名，SuperIndex 槽得标签，`NextAddress` 得出边）；无流图时 nodes/edges 为空、counts 全零。Domain=`{KRSPDZ}` |
| `inspect.machine` | — | `TagOrder` 包序：`[{name:"KRSPollingDrivenZero", role, state:"running"|"exited"|"idle", round, exit, inFlight, driven, poolEnd, poolEmpty, poolPage, poolLive, units:[{id,state:"free"|"wait"|"active"|"processed",stateText,node,nodeLabel}]}]`——**轮询机数据一律捕获自零轮询机的轮询机管理** `KRSPDZ[KRSPDZ_PDManager]`：池参数 `{PageSize,End,EmptySize}` + `PDOrder` 分页表逐槽枚举在册 PD（空槽跳过）。每台 PD 经 `PD_QuestionNode`（节点元素共享视图，`KeySpace` 指针与 QFM 页表比对）反查绑定节点地址 `node`（UINT_MAX=未绑定/节点已移除）与 `nodeLabel`（节点 MapInformation 名；未命中不读——悬垂视图解引用会崩）。`driven`/`round`/`inFlight` 语义不变。全程持 `QuestionFlowMapMutex`。Domain=`{KRSPDZ, served UInt, driven UInt}` |
| `kbase.list` | — | `TagOrder` 包序：`[{id, name, kind, mounted, context, objects, totalSize, depends, system?}]`——**内核已装载知识库**。首项=**系统内核知识库**（`Environment::CoreKRSSuperIndex` 语境的 SubEES，不在登记表中；恒 `mounted:true`、`system:true`、`kind:"units"`）；其余=CoreKRSManager 登记项遍历（`ServiceKBaseList` 映射读 CoreKRSDictionaries，非文件扫描）。`objects`/`totalSize` 经 `SvcStatSubEESObjects` 对语境 SubEES 页实时统计（占用项数/序偶表字节合计）。内核未装载时降级为目录枚举 `{id,name,kind,path,objects}` |
| `kbase.objects` | `{context:UInt}` | `TagOrder` 包序：`[{si, name, size, refs}]`——**语境内已挂载意向性对象**（含内核语境 SI=2，可枚举系统内核知识库）。经 `ServiceKBaseObjects` 映射：`EES[EESSubEES]` 按语境SI定位 `SuperIndexSubEES` 项（`SvcFindSubEES`），遍历页序（每对象3槽 `{SI,引用,标记}`，SI槽直读），对象本体经 `ReadElementEnvironmentSearcher({语境SI,对象SI,EES})` 三级翻译；`name`=ShowStream 质料（多数对象无该质性→空串），`size`=对象序偶表字节数，`refs`=质性序偶表中 SI 质料的目标SI表（出向引用边，空SI已滤除）。语境未挂载/无 SubEES → 空序 |
| 其他 | — | ok=false，err=`unknown_op`，payload=op 回显 |

**对象/数组编码约定**（inspect/kbase 载荷均遵循）：
- 对象 = `TagOrder`，内容为**序偶包序**：每项 `TagOrder{Order[2]{名包(TagStream), 值包}}`（与 params 表同构）。
- 数组 = `TagOrder`，内容为类型包序，子项**不全是**序偶形态。
- 前端 `service-exchange.js` 的 `toJs` 按此约定还原：全序偶的序 → 对象，否则 → 数组。

`inspect.snapshot` 子结构（与前端内核快照页字段同名，内核在线时全部为真实运行时数据）：
- `contexts`：同 `inspect.contexts` 输出 `[{si,name,type,count,objects,totalSize,system,params}]`（前端从 params 聚合 types 分布）
- `machines`：同 `inspect.machine` 输出 `[{name,role,state,round,exit,inFlight,driven,pool*,units[]}]`（前端快照页已把轮询机并入问答流图卡：节点 addr 命中 units[].node 时在节点卡第三行显示 `PD#id 机态`）
- `questionFlow`：`inspect.flow` 输出的 `counts` 段 `[{state,count}]`
- `flow`：同 `inspect.flow` 输出 `{nodes:[{id,label,state}], edges:[{from,to}], counts}`（真实 KRSPDZ 问答流图；引擎空闲时为空图）

### 4.2 字段访问

`ServiceField {请求包, 名}`：
- 保留名：`seq`/`op`/`params` → 根序对应槽的**内容元素**。
- 其余名在 params 序偶表按名匹配，返回值包的内容元素（Order 值返回其类型包序）。

## 5. 响应语义

响应根 = `TagOrder` 包，内容 `Order[4]`：

| 槽 | 含义 |
|---|---|
| [0] | seq（回显请求 seq） |
| [1] | ok Bool 包 |
| [2] | payload 类型包 |
| [3] | err Stream 包 |

`ServiceResponseMake {ok, 载荷类型包, err流}` 直接产出可交给 `ServiceRespond` 的
Order[3]{ok,payload,err}（seq 由 `ServiceRespond` 从请求包 [0] 自取并入帧）。

## 6. 文件生命周期（原子性/幂等）

```
前端写：   <seq>.req.tmp → 改名单 <seq>.req     （先写后改，内核只见完整文件）
内核认领： 扫描 *.req → 取 seq 最小 → 读+解码 → 立即删除文件
内核响应： <seq>.rsp.tmp → 改名单 <seq>.rsp     （MoveFileEx REPLACE_EXISTING）
前端读：   按 seq 匹配响应；超时未出现视为失败
```

- 认领即删除：同 seq 不会处理两次；解析失败的文件隔离为 `.bad`（不阻塞后续）。
- 响应 `.tmp→.rsp` 改名保证前端永远不会读到半截文件。
- 重复运行的请求不产生重复响应：响应覆盖写同名 `.rsp`。

## 7. 脚本侧使用（导出映射）

| 映射 | Domain | Range |
|---|---|---|
| `ServicePack` | {类型码 UInt, 内容} | 类型包 |
| `ServiceEncode` | {类型包} | TLV 流（无帧头） |
| `ServiceDecode` | {TLV 流} | 类型包 |
| `ServiceRequestNext` | {目录流, 超时ms UInt} | Order[3]{命中Bool, 请求包, 路径流} |
| `ServiceRespond` | {目录流, 请求包, 响应序} | Bool |
| `ServiceField` | {请求包, 名} | 内容元素 |
| `ServiceFieldEq` | {请求包, 名, 期望流} | Bool（op 路由） |
| `ServiceOrderItem` | {序, UInt下标} | 子元素深拷贝 |
| `ServiceResponseMake` | {ok Bool, 载荷包, err流} | 响应序 Order[3] |
| `ServiceOr`/`ServiceAnd`/`ServiceNot` | Bool 组合 | Bool |
| `ServiceKBaseList` | {CoreKRSManager, CoreKRSDictionaries, 内核语境SI, EES} | TagOrder 包序：已装载知识库登记项 `[{id,name,kind,mounted,context,depends}]` |
| `ServiceKBaseObjects` | {语境SI UInt, EES} | 语境内对象包序 `[{si,name,size,refs}]` |
| `ServiceInspectContexts` | {EES, 内核语境SI} | 语境注册表包序（见 4.1 `inspect.contexts`） |
| `ServiceInspectQFlow` | {KRSPDZ} | 问答流图序偶表 `{nodes,edges,counts}`（`QuestionFlowMapMutex` 内扫描） |
| `ServiceInspectMachine` | {KRSPDZ, served UInt} | 轮询机状态包序（见 4.1 `inspect.machine`） |
| `ServiceRouteLoad` | {路由表对象质料} | 运行时路由序（Order×{名流,SLM,标志}） |
| `ServiceRouteFilter` | {路由序, 兼容位} | op allow 过滤串（门闩忙时哨兵 `service.__none__`） |
| `ServiceRouteMatch` | {请求包, 路由序} | 匹配键名流（miss→`ServiceDefault`） |
| `ServiceRouteDomain` | {BCR, 路由序, Engine, ACM, 兼容位} | BuildKeyed 动态域（17 元） |
| `ServiceGateMark` | {found Bool} | Bool（认领置在途门闩，原子量） |

服务知识库脚本：`KRS/Data/KRS_Solution/ServiceInspect{Contexts,QFlow,Machine}.lan/.pi`
——inspect 三方案经 `Engine SuperIndex 2`（语境内 KRSPDZ 固定项）取引擎本体，
`ServiceOrderItem(Engine,1)` 取其共享的全局 EES，产出载荷后走标准
`ServiceResponseMake → ServiceRespond` 应答（与 ServicePing/Echo 同构）。

`ServiceKBaseList` 的 Domain 四元组取自环境槽
`{Environment::CoreKRSManager, ::CoreKRSDictionaries, ::CoreKRSSuperIndex, ::EES}`。
枚举语义与 `ShowCoreKRSDictionariesCMD` 一致：登记键SI → 内核语境读入口对象
`ShowStream`（GBK→UTF-8）得名；字典语境槽非空 → `mounted=true` 且 `context`=语境SI；
`depends`=字典 DependOrder 槽的依赖项SI数组。内核未装载（独立 daemon 未跑启动序列）
时 `Service_Base --daemon` 降级为 `KRS\*` 目录枚举。

脚本参考：`KRS\Data\KRS_Solution\ServiceInspireLoop.lan/.pi`
（轮询+路由+自再入）与 `ServicePing/Echo/Default/Shutdown` 处理器。

## 7.1 引擎常驻服务环（已端到端验证）

`Service_Base.exe --daemon` 以 `x64\<Config>` 为 cwd 启动后，宿主 dispatch 与专用
`KRSPDZ` 引擎服务环**双轨分工**（已验证）：

- **引擎认领（W2 路由表化）**：op 分派不再硬编码——路由表持久化在
  `Service_KRS/524335`（档案带末槽，SI 区间 [524288,524406] 已覆盖），
  CannedData 格式 `[u32 N]{u32名长}{op名}{u32档案SI}{u32标志}×N`。
  生成器写 6 条 op（ping/echo/shutdown/inspect.qflow/inspect.machine/
  **ws.echo**——指向 Workshop 库 `WorkshopEcho` 归档 655400，跨库路由首例，
  已端到端验证：引擎捕获→BuildKeyed 部署入问答流图→回显 payload）；
  运行时序 = 合成首项 `ServiceLoop` + 持久项 + 合成尾项 `ServiceDefault`，
  每项 `{名流, SLM, 标志}`（`SvcRouteFlagWrite=1/SvcRouteFlagInfra=2`）。
  四原语：`ServiceRouteLoad`（读表建运行时序）、`ServiceRouteFilter`
  （产 RequestNext 的 allow 过滤串；门闩忙时返回哨兵 `service.__none__`）、
  `ServiceRouteMatch`（op→键名，miss 落 ServiceDefault）、`ServiceRouteDomain`
  （把匹配键对展开成 BuildKeyed 的 17 元动态域）。**新增 op = 档案化解法 +
  路由表加一行，不改循环脚本/宿主代码**。
- **在途门闩（并发安全）**：`SvcRequestBusyUntil`（`std::atomic` 截止时间戳，
  30s 自动过期防死锁）——`ServiceGateMark(SvcFound)` 认领后置位，
  `ServiceRespond` 写完响应复位，`RouteFilter` 直读原子量。**不得把门闩状态
  经共享 Common 槽往返**（`WriteBusy` 槽已弃用仅作兼容位）：引擎节点在
  detach 线程上并发跑，槽写会撕读 Element 致随机 SEH（实测二分定位）。
- **宿主兜底**：dispatch 的 `!`-前缀 deny 名单由同一路由表
  （`ServiceRouteEntriesRead`）派生——引擎认领哪些宿主就避开哪些，
  单源防双轨漂移；路由表读不到回退硬编码五 op。`inspect.*`/`kbase.*`/
  未注册 op 由宿主直接应答（`unknown_op` 兜底）。
- **引擎退出移交**：引擎 recursion 返回或 SEH 后 `gSvcEngineP=nullptr`、
  deny 名单停用，全部 op 回落宿主 dispatch（第二次 shutdown 由宿主退进程）。
- **请求积压可回溯**：引擎启动前列入队的 `.req` 会按 seq 序补处理补响应。
- **视图寿命**：`ServiceRouteEntriesRead` 的对象质料视图（`ObjectReadSlot`）
  必须在宿主对象存活期内解析完——先 `ReleaseIntentionalityObject` 再读
  `Mat` = 悬空；视图用 `ZeroElementFunction`，不得 `Release`（曾致
  非确定性启动崩溃）。

**两个已修复的运行期陷阱**：

- **四链判定**：`SettleCatchItem` 把认领节点迁到 **Untractable 链**（非移除）。
  `KRSPollingDrivenZeroRecycle` 退出判定必须数 Processed+Pending+**Untractable**+
  Tractable 四链——漏数 Untractable 会在「Settle 后/解法激活前」窗口误判排空
  → `PDZ_End`→`recursion returned`（曾实测第三轮后退出）。
- **注册值字面量**：`ServiceEnginePrepare` 注册的 `SvcDir` 项曾因 Python 写盘把
  `\\` 压成 `\` 产生非法转义 `"...\..\..\KRS\..."`→ 绑定值丢全部反斜杠
  （`....KRSService_Exchange`）→ 引擎扫错目录永不认领。写 C++ 路径字面量必须
  用 `chr(92)` 显式保反斜杠，写完立即 `grep` 验证磁盘内容。

## 7.3 沙盒专属 op（`--sandbox` daemon，已端到端验证）

`Service_Base.exe --daemon --sandbox` 以独立 KRS 副本 + 独立交换目录运行，
与主 daemon 并存（同一 exe 不同目录布局，`daemonPids` 按 exe 路径精确区分）。

- **op gating**：`sandbox.status`/`sandbox.run` 在宿主 dispatch 层按
  `Sandbox` 标志门控——非 `--sandbox` 模式直接 `unknown_op`
  （路由表无沙盒条目；gating 在 op 分派层而非路由匹配层）。
- **`sandbox.status` → `{sandbox:true, pid, uptimeMs, engine, exchange}`**。
- **`sandbox.run {archive:SI | name:.lan/.pi, rounds, timeoutMs}` →
  `{code, ticks, timeout, trace:[{tick, snapshot}]}`**——宿主 C++
  `ServiceSandboxRunFunction` 直连实现：
  SLM 物化（`SolutionArchiveReadFromFolder` 档案 SI 优先、
  `CompileSolutionSLM` 脚本编译回落）→ `SandboxAssembleEngine`
  建专用 KRSPDZ 引擎 + `LoginKRSSolutionManager` 部署 → 驱动线程
  `KRSPollingDrivenZeroRecursionMain` → 按轮经 `inspect.flow/machine`
  同路径快照 → `code`（1=完成收敛、3=物化失败）。
  **`SandboxDeploy`/`SandboxAwait` 脚本链版（`SandboxRun.lan`）属
  W5 归档链范畴，未实现**——当前为低层 C++ 直连。
- **变量转储（sandbox 调试侧栏数据源）**：`sandbox.run` 响应新增
  `vars` 字段；另立 op **`sandbox.vars` → `{vars:[...]}`**（同 gating，
  按最近一次 run 捕获的绑定重转语境项现值）。
  变量项 = `{name, context, si, size, addr, data}`：
  `addr` 为 "0x%08X%08X" hex 串（KeySpace 指针 hi/lo uint），
  `data` 为 **base64** 原始字节；`si` 仅在项键为 SI 元素时非 0
  （Unlimited 参数键多为名流/字面元素）。
  实现链：DeployLoopSolution 部署期经 `CaptureVarBindings` 把
  `SL_LoginInformation` 参数名序 与 `Solution_LoginElement`
  {语境SI,项键} 对按序对齐深拷贝 → `gSandboxVarBind`（进程级，互斥保护）；
  `DumpSandboxVars` 按绑定 `ReadElementEnvironmentSearcher{ctx,键,EES}`
  读回元素借视图取 Size/KeySpace/字节（视图不释放、只 Zero）。
  **语境项存宿主 EES——引擎释放后仍可重转。**
- **SLM 反序列化前置约束（已修、复现即 SEH）**：
  `SolutionArchiveReadFromFolder` 要求输出 SLM **已被
  `NewSolutionLanguageExplainManagerFunction` 初始化**——裸 `Element`
  （KeySpace=nullptr）会让 `DeserializeSLM` 内 `GetEleOrder(SLM,
  SL_FirstMap)` 越界（主引擎 LoadPlanSLM 同构初始化+失败用
  `ReleaseSolutionLanguageExplainManagerFunction`）。
- **沙盒 ws.* / 引擎路由**：沙盒 daemon 带自身引擎与路由表副本——
  `ws.echo`/`ws.version`/`ws.commit`/`kbase.list` 全链路只写沙盒 KRS；
  `applyDraft`（前端）= ws.commit 试提交 → 重启 → `kbase.list` 启动验证。
- **并存/崩溃隔离已验证**：杀沙盒进程后主 daemon `ping→pong`；
  主 daemon 不得持有沙盒进程句柄依赖（`taskkill /pid` 杀沙盒只影响自身）。

## 7.4 Workshop W5 宿主 op（已端到端验证）

经 `SvcUMSCall` 桥接调用 `Workshop_Base.dll` 的 W5 导出 Map（宿主 dispatch，
不要求引擎在线；`context` 参数为 Workshop 语境 SI，当前=7）：

| op | params | payload | 底层 Map |
|---|---|---|---|
| `ws.sol.compile` | `{context, lan, pi}` | `{firstNodes, secondNodes}` | `WorkshopSolutionCompile`（keep=false，SLM 校验后 DLL 内释放） |
| `ws.sol.archive` | `{context, lan, pi, name[, archiveSI][, isidExtend]}` | `{archiveSI, cursorSI, endSI, firstNodes, secondNodes}` | 先 Compile 再 `WorkshopSolutionArchive`——档案槽自动取 offset+40..47 首个空位（或显式 archiveSI），伴随对象自库内最大 SI+1 起连续 15 个，**逐文件库会把 SIID(offset+3)/页对象(offset+1) 区间尾同步扩到 endSI**；**merged 库这一步是静默 no-op**（见下），SLM 由归档 Map 消费释放 |
| `ws.route.register` | `{op, archiveSI[, flags=1]}` | `true` | `WorkshopRouteRegister`——改写 `Service_KRS/524335.txt` 路由表对象，同名幂等覆盖；**运行中引擎的路由内存表不热更**，须重启 daemon（或沙盒 restart）生效 |
| `ws.kb.create` | `{folder, offset, name}` | `true` | `WorkshopKRSCreate`——新建数据型知识库（4 管理对象+基础信息+空符号表+`_version.txt`）；offset 必须 64K 对齐非零，folder 已存在即拒绝 |

错误：`context_not_mounted`、`bad_source`（lan/pi 空）、`compile_failed`
（payload.error 含原因）、`archive_si_unavailable`（槽位满/已占用）、
`bad_name`（非 `[A-Za-z0-9_.-]`）、`archive_failed`、`route_register_failed`、
`bad_params`、`kb_create_failed`、**`archive_unreachable`**。

### `archive_unreachable`（期四十三新增，务必区分）

归档对象已按 `<SI>.txt` 写盘，但**本实例的库 ISID 区间末端没覆盖 archiveSI**，
于是对象存在却读不出来。指纹：`[ARC] unreachable ctx=.. arch=.. endSI=.. pairs=0
(isid not extended in this instance)`。

- **改动前该场景静默返回 `ok=True`**，要等重启/换实例才发现归档不可达——这是
  最容易误判为"归档成功"的坑。
- **merged 库必现**：`CoreKRSExtendContextObjectEnd` 的 merged 分支只改内存 ISID
  槽、不写盘（`KRS/<lib>/` 下没有 `<Off+1>.txt`/`<Off+3>.txt`，`ExtendObjectRanges`
  读不到就静默 false）。
- **对策**：在同一实例内**重新执行一次 `ws.sol.archive`**（本进程 ISID 会扩展）；
  或把归档源 `.lan/.pi` 随包分发，由部署脚本在每个目标实例各归档一次。
- **不要**为了消除它去改 merged 库的 ISID 落盘路径——曾触发
  `[OPAV] kbobj code=0xC0000005`，详见 `problem-solving` 同名案例。

`ws.sol.archive` 的 `isidExtend=1` 会尝试用 `kb.obj` `Op=5` 推进 ISID 末端
（内存有效、落盘仍受上述限制），**默认 0 关闭**。

**端到端验证链**（2026-10-25）：`ws.sol.compile`(WorkshopEcho 源)
→ `ws.sol.archive`(name=WsTestEcho2，自动槽 655401+伴随 655423..655437)
→ `ws.route.register`(ws.testecho2→655401) → daemon 重启 →
38 对象随扩展 ISID 挂载、`service routes loaded: 9`、`ws.testecho2`
经引擎部署执行并回显 payload。

## 7.5 Workshop 调试输出 op（已端到端验证）

| op | params | payload | 底层 Map |
|---|---|---|---|
| `ws.debug.output` | `{items:[{t,v}...]}`（t: uint/bool/str/bytes/si，同 SvcWsMaterial） | `{seq, line}` | `WorkshopDebugOutput`——逐项格式化为 `type:value` 合成一行，进 DLL 内环形缓冲（512 行循环） |
| `ws.debug.tail` | `{since?}` | `{lastSeq, lines}` | `WorkshopDebugTail`——返回 seq>since 的全部行（
 分隔流） |

- Domain 项 = 序偶 `{type流, value元素}`：Element 无运行时类型码，类型必须由 type 流显式声明。
- **`|=` 只共享视图、`&=` 才转移所有权**：往 Order 槽放本地构造元素后若随即 Release 局部元素，槽位 KeySpace 悬空（曾因 `|= Pair` + Release 触发 SEH）。
- Map 多值返回时 Range 必须是 Order（`UIntNewElementOrderFunction`），Bool 等子槽**在槽内直接构造**。
- 前端桥接：`debug-console` 插件（output/tail 命令），工作区「调试」标签页输出控制台增量拉取。

## 8. 版本与错误

- 帧头 Version=1；未知版本/Magic → 请求隔离 `.bad`，响应由前端丢弃。
- 单文件上限：实现侧未设硬限，建议 ≤ 1 MiB；超限风险在注释中保留。
- 前端 SDK 约定（与 `前端网页/app` HTTP API 对齐）：REST 包 `{ok, data|error}`，
  SSE `data:{plugin,topic,payload}` ——文件协议字段名与之一致（ok/err/payload/seq/op）。

## 7.2 问答流图的前端呈现（已端到端验证）

**数据通道**：前端 `/api/v1/inspect` → 宿主 `inspect.snapshot` → `BuildInspectPayload`
→ `ServiceInspectQFlowFunction({gSvcEngineP})`（服务专用引擎优先，为空回落
`Environment::KRSPDZ`）→ `payload.flow = {source, nodes, edges, counts}`。
`gSvcEngineP` 由 `ServiceEnginePrepare` 装配后指向 0xFF00 语境 SI(2) 的 KRSPDZ 本体。

**节点标签必须读 MapInformation（槽2）**：`BootstrapPostInspireQuestion` 以
`CopyElementFunction(Domain[1], Node[MapInformation])` 写入**名字流**（"ServiceLoop"/
"ServicePing"/"ServiceInspectQFlow" 等脚本名）。`QuestionNode_Struct::SuperIndex`
（槽8）只在显式设 SI 时非零——早期 InspectQFlow 读槽8导致全图 label="SI 0"，
前端看不出执行内容。正确顺序：MapInformation 名字流 → SuperIndex("SI xxxx") →
"node #A"。修好后流图直接呈现常驻循环的 20 节点
（ServiceRequestNext…BootstrapBuildKeyedSolution）+ 按请求构建的子解法节点。

**引擎侧 inspect.qflow 分支（脚本应答，已通）**：
- 键：164145 `ServiceInspectQFlow`（SvcKeyNames 第6项）
- op 常量：164187 `service.inspect.qflow`
- SLM：164155（SubNames 第5项，编译 `ServiceInspectQFlow.lan/.pi`）
- 槽键：`IsQFlow`/`PQ1S`
- `ServiceInspireLoop.lan`：`ServiceFieldEq(SvcPackage OpName SvcQFlowOp)→IsQFlow`、
  `BootstrapPostIf(Engine IsQFlow SvcQFlowKey)→PQ1`，`ServiceOr` 链插 `OrB`，
  BuildKeyed 域加一对 `SvcQFlowKey SvcQFlowSLM`（17 元→19 元，尾部 Bool 自适应）
- **filter 分工**：引擎 allow 名单扩为
  `service.ping,service.echo,service.shutdown,service.inspect.qflow`；宿主 deny 名单
  同步扩（`!` 前缀）——否则双轨同时认领同一 `.req` 造成抢占。
- 实测：`service.inspect.qflow` → `{nodes:23, edges:21}`，流图中可见
  `ServiceInspectQFlow(wait)→ServiceResponseMake→ServiceRespond` 三节点正在执行。

**daemon 与 Debug dll 的锁**：`Service_Base --daemon` 启动时经 KRS 登记链挂载
插件 DLL（`x64\Debug\Service_Base.dll`），进程持有该文件——重编 Debug 配置前
必须先 `taskkill /F /IM Service_Base.exe`，否则 LNK1168/LNK1104。

**轮询机（service.inspect.machine）引擎侧分支（已通）**：
- 键 164146 `ServiceInspectMachine`（SvcKeyNames 第7项）、op 常量 164188、
  SLM 164156（SubNames 第6项）、槽键 `IsMach`/`PQ2S`
- `ServiceInspectMachine.lan` 域传 3 元 `(Engine ServedE One)`——`One`(164174=UInt 1)
  充当 driven 标志；**缺 `One` 声明时 driven=false → 前端误显示 idle**
- 引擎侧应答拿不到宿主 served 计数（ServedE=Zero）：`ServiceInspectMachineFunction`
  在 `Served==0` 时以 `QFM_End`（已分配节点数）充当 round，并输出
  `allocated`(QFM_End)/`active`(QFM_End−QFM_LazyNumber) 供前端展示工作量。
- 宿主 deny 名单同步扩 `service.inspect.machine`。

**`.lan` 输出槽必须在 `.pi` 声明（Or 链断裂坑，已实测）**：
`ServiceOr(OrA IsShutdown)→OrB` 的 `OrB` 若未在 `.pi` 声明为
`OrB String OrB Unlimited Common`，节点输出写到自动建的临时项，下一级
`ServiceOr(OrB IsQFlow)` 按名字绑定读到**另一个空项** → `Known` 恒 false →
`Unknown` 恒 true → ping 请求同时投 PingKey 与 DefaultKey 两个父任务 → 两个解法
并行双写同一 `.rsp`（内容交错，实测 ping 返回 op 名字符串）。同理 `OrC`。
**规则**：`.lan` 里出现的每个节点输出名（第二列）都要在 `.pi` 里以
`<名> String <同名> Unlimited Common` 声明，并在 `ServiceEngine.cpp` 的
`SvcSlotKeys` 注册同名语境项（Common = 项须预先存在）。

**`kbase.objects` 的 ShowStream 质性必须按对象段基址构造（已修）**：曾用固定
`IntentionalitySuperIndex::ISIOffset + ShowStream`（内核 0x10000）查名，插件库对象
的 ShowStream 质性是其自身段基址+4（服务 0x80000+4=524292）→ 全部 name 为空。
正确写法：`GetUIntElement(UIntE) = (SI & 0xFFFF0000u) + ShowStream`——逐对象按
自身段构造。`kbase.list` 的入口名不受影响（入口对象恒在内核段）。

**C++ 中文字面量必须写 UTF-8 字节转义（已实测）**：MSVC 的 execution charset 默认是
系统代码页（CP936）——即使源文件带 UTF-8 BOM，`"等待中"` 这样的字面量也会被编译成
**GBK 字节**，经协议发到前端后按 UTF-8 解码成 U+FFFD 乱码。`u8""` 在 C++20 下是
`char8_t[]` 不能直接当 `const char*`。可靠写法：显式 UTF-8 字节转义
`"\xe7\xad\x89\xe5\xbe\x85\xe4\xb8\xad"`（每个 `\xHH` 后紧跟 `\\` 可避免
`\x` 贪婪吞字符）。验证方法：前端侧打印 `Array.from(s).map(c=>c.codePointAt(0).toString(16))`
对比期望码点（"等待中" = 7b49,5f85,4e2d）。

**dist 部署目录是独立副本，改完内核/KRS 必须重新打包（已踩坑）**：
`dist\Q_A_Service_W<x.yy>\`（期九起 -Ver 必选，如 `-Ver W4.40`，产物
`Q_A_Service_W4.40\` + 同名时间戳 zip；**不再产出裸 `Q_A_Service`**；
dist/ 自动清理只保留最新 3 代）自含 `x64\Release\Service_Base.exe`、`x64\Debug\*.dll`、
`KRS\*`、`webapp\`——与仓库 `x64\`/`KRS\`/`前端网页\` 互不共享。症状：
仓库 daemon 实测 118 对象正常，但用户跑 `dist\scripts\start-all.cmd` 看到的是
旧二进制 + 旧 KRS（Service_KRS 仅 6 对象）→ 前端读不到脚本意向性对象。
打包脚本 `tools\package-service.ps1`（exe 列表含 Context_Base.exe，dll 含
Context_Base.dll，KRS 含 Context_KRS）。注意 dist 前端与仓库前端**同绑 3789**
（自动退到 3790），start-all.cmd 按 `server-port.txt` 打开实际端口；
`daemonRunning()` 按 exe 路径区分两套 daemon，可并存互不抢占。
前端插件（plugins/*/main.js）的 KRS 路径一律走 kernel-adapter 候选链
（`KRS_DIR` env → `Q_A_Test-master/KRS` → `../KRS`），不得硬编码旧工作区路径。

## 解决方案归属归类（前端 /api/v1/solutions）

- **唯一权威：知识库已加载字典中的方案档案对象**。`kernel-adapter.js` 的 `archiveOwnerMap()` 逐库扫描 .txt 对象（`[u32 size][element]` 序偶流），检出档案记录（SBRQAFM/SARQAFM 信息字典链 + ShowStream 方案名），得到 文件名→{baseId,baseName,档案SI}。
- `listSolutions()` 归属优先级：`archives.get(f.name) || owners.get(f.name)（描述单元 0xC 槽登记）|| null（未登记）`。
- **禁止按 .pi 参数超索引空间推断**：各库方案参数普遍引用 Bootstrap 段（164xxx），会把 Service/Context 方案全部误判为 Bootstrap_KRS。`spaceOwnerMap`/`inferBaseFromPi` 已删除。
- 页面端 Node 进程缓存 require——改了 kernel-adapter.js 必须**重启 web 服务器**才生效；dist 包另需重跑 tools/package-service.ps1（先停 dist web，目录被锁会打包失败）。
- 现况（18 个 .lan）：Bootstrap_KRS 8 个（131112-131119）、Context_KRS 1 个（589864）、Service_KRS 7 个（524328-524334）、KRS_Base 1 个（65587）；ServiceInspectContexts 未登记（孤儿脚本，C++ Map 直连实现）。

## 解决方案关系图接口（`GET /api/v1/solutions/graphs`）字段口径（2026-11-22）

前端「全部解决方案视图」的全部信息都来自这一个接口，**它只做关系归类，不做渲染决策**。
字段收敛如下（`kernel-adapter.js` 的 `listSolutionGraphs()`）：

### `items[]`（每方案一条）

| 字段 | 含义 |
|---|---|
| `stem` / `g.nodes[{graph,label,sig}]` | 方案名 / 两段图节点（`graph:0` 前置、`>=1` 后置） |
| `parentSigs` | 图1 首节点签名（占位边成立性的比对基准） |
| `placeholders / postRefs / branchRefs / selfRef` | 从 `.lan` 抽出的四类"可能成为边"的引用 |
| `consumes / produces` | 图1 / 图2 的 label 集合（生产-消费不变式判据） |
| `isSource / isPoster` | 源头（图1 空且图2 有方案名）/ 海报（图1 空且图2 只有一个非方案名签名） |

### `edges[]` 的 `rel` 取值（**这就是视图白名单**）

| rel | 来源 | 何时成立 | 备注 |
|---|---|---|---|
| `placeholder` | 图2 节点 label 命中方案名 | 签名与子方案 `parentSigs[0]` **逐字相同** → `check.ok` | 条件算子投递到方案名也归此类，额外带 `cond:true` |
| `branch` | `.pi` 的 `Op<符号>KeyS` | 目标存在；成立条件是"候选图1 与父问题同构"，不比签名 | 带 `symbol`（`+ - * / %`） |
| `inspire` | `.pi` 的 `InspireNext\w*KeyS` | 目标存在 | **与同向 placeholder 重复的一律剔除**；只留自举阶段推进与目标非方案名的声明 |
| `self` | 图2 抛自己 / 投递键 == 自身 | — | `via` 仅诊断字段，**不再驱动配色**（前端恒占位蓝） |
| `post` | 非条件的投递算子且目标是方案名 | 目标存在 | 迁移完成后应为 **0**；不为 0 说明还有方案没改成占位 |
| `task` | 投递键是任务字典键（含 `.` 或 `Key` 后缀） | — | 不是方案替换关系，视图不渲染 |

### 三条实现约定（改动时别漏）

1. **条件投递按占位建模**：`CalcPostKeyedIf` / `BootstrapPostIf` 的键绑定若是方案名，
   语义等价于"Bool 成立才抛出该占位"，输出 `rel='placeholder'` + `cond:true`；
   归成 `post` 就会被视图排除（用户看到的"条件分派完全没有线"正是此因）。
2. **去重顺序**：先建完所有边，再按 `(from,to)` 删掉与 `placeholder` 同向的
   `inspire`；否则"蓝+绿双线"必现。
3. **语义签名要显式连边**：`BootstrapInspireTask` 这类 label 不是方案名，普通匹配
   接不住 → 生产者（图2 含它）/ 消费者（图1 以它为入口）两段扫描连 `placeholder`。

### 审阅命令

```bash
curl -s localhost:3790/api/v1/solutions/graphs > "$TEMP/g.json"
node -e 'const g=require(process.env.TEMP+"/g.json");
  const c={};for(const e of g.edges)c[e.rel]=(c[e.rel]||0)+1;
  console.log("items",g.items.length,c);
  console.log("self",g.edges.filter(e=>e.rel==="self").map(e=>e.from+":"+(e.via||"")));
  console.log("UiLoopSelf",g.edges.filter(e=>e.from==="UiLoopSelf"));
'
# 基线（2026-11-22 已归档版）：items 167
#   {placeholder 76, self 9, inspire 16, branch 5, task 4}，post 0
#   inspire 16 = 自举阶段推进 12 + FilterSelectPost 4（目标图1 是问题键，占位替代不了）
```

**注意**：`kernel-adapter.js` 被 Node 进程 `require` 缓存，改完必须重启 web 服务器；
dist 侧还要 `tools/package-service.ps1` 重打包，否则包内是旧接口。

## 知识库依赖图接口（`GET /api/v1/kbases/depend`，2026-11-22）

判定口径见 `plugin-development`「知识库依赖图：两类判定分色」。这里只记**协议与成本**：

```
GET /api/v1/kbases/depend
→ { available, basis:{mode:'live'|'snapshot', intent, script, at, snapshotAt, file, error},
    kinds:[{key,label,desc}], items:[...], edges:[...], stats:{...} }
```

- `items[]`：`{id, name, context, mounted, system, depends, intent:[{to,toName,count}],
  script:[{to,toName,count}], hasIntent, hasScript, judged}`；
- `edges[]`：`{from, to, kinds:['intent'|'script'…], intentCount, scriptCount,
  registered, registeredOnly}` —— **kinds 为空 = 仅登记依赖**，前端据此画灰虚线；
- 该接口**不做实时 audit**：`ws.sol.list` 对个别库（实测「内核文档管理知识库」）
  单次 >15s 并会把 daemon 卡死（随后 `service.ping` 超时）。`intent` 走
  `kbSnapshot()` 的 `refs`（60s TTL），`script` 读
  `app/server/data/kb_depend.json`（随前端打包）→ 回退 `tools/_kb_depend_result.json`。

**成本**：首次请求若 `KB_SNAP` 未就绪，`listKnowledgeBases()` 已触发后台预热，
接口先返回 `mode:snapshot`；预热完成后自动 `mode:live`（61 库）。不要在这个
接口里同步等待 `kbase.objects`。

## 7.5 脚本库获取与打包 op（ws.sol.list / ws.sol.pack）

| op | 契约 | 说明 |
|---|---|---|
| `ws.sol.list` | `{context}` → `{solutions:[{archiveSI,name,hasLan,hasPi}]}` | 扫库档案槽 `offset+40..47`，读档案对象 `ShowStream`(ISIOffset+4) 方案名；`hasLan/hasPi` 标 `KRS/Data/KRS_Solution/<name>.lan/.pi` 源是否存在 |
| `ws.sol.pack` | `{context[,archiveSI]}` → `{name,zip_b64,files}` | **stored-zip**（手写 CRC32+local header+central dir+EOCD）打包方案。每方案条目 `<archiveSI>/<name>.lan|.pi` + `<archiveSI>/<name>/objects/<SI>.txt`——**lan/pi 源 + 16 个档案对象组全量**，zip 可移植/解压重载 |

**档案对象组槽链**（`SvcWsArchiveObjects`，与 `SolutionArchiveReadFromFolder` 同链）：
`archiveSI` → `SA_SIM(39)`→InfoSI → `{SA_SBRQAFM(9)→FMapSI, SA_SARQAFM(10)→SMapSI, SA_SRPI/SLIPI/SLOPI/SRCI(11/13/25/15)→PrmSI[4]}` → `{SA_QAFMSMI/SNSI/SILI/SDI(5/6/7/8)→FMI[4]+SMI[4]}`——共 16 对象。

**前端插件 `script-library`**（`plugins/script-library/`）：侧栏面板——语境 SI 输入→刷新列方案→查看 lan/pi→单包/全包下载 zip。

## 7.6 运行期陷阱补充（2026-11-05 实测定案）

- **stderr 被 _dup2 到 daemon_err.log**：ServiceTestMain.cpp 的 --daemon 分支把 fd2
  重定向到 cwd 下 daemon_err.log——shell 的 2>&1 只捕到 stdout（SvcDiagF 探针
  走 stdout）。诊断 stderr 输出（[SVC]/[deny]/[UMS]/[EXP]/[REARM]/served）全在
  x64/Release/daemon_err.log。只看 daemon_diagN.log 缺行而误判主线程卡死是
  已踩过的坑——查 daemon 日志先开 daemon_err.log。
- **引擎循环会死，宿主派发是正确默认**：Q_A_SVC_ENGINE=1 时引擎经
  ServiceInspireLoop 认领路由 op（自再入 BootstrapPostIf(Engine,SemOk,SvcLoopKey)）。
  实测死法有二：(a) 第二轮后 repost 不部署新 pass（pending 问题滞留不扩张）；
  (b) [EXP] wild-dom 爆发杀死循环——domks 野指针（RecursionOrder 缓冲被释放
  重用）在 caller=1（KRS_PollingDrivenZero.cpp:588 递归 pending 链 Expand）
  反复分配失败。VirtualQuery 前置判定已把 AV 降为干净哨兵+归因指纹。
  宿主兜底链：SvcEngineRearmLoopFunction（60s 无派单+无在飞→重投，30s 节流）
  → HostStall>=12+请求积压→gEngineDriven=false 全量回落宿主。
- **ServiceRequestNext 过滤语义**：Domain[2] 可选——! 前缀=拒绝名单（宿主用），
  无前缀=允许名单（引擎用）；不匹配的 .req 文件保留不吃。
- **sandbox.run name 参数**：自动补 .lan/.pi 扩展名——须传无扩展名相对名
  （如 cases/MathCase_UIntAdd），传 xxx.lan 会变 xxx.lan.lan 返回 code=3。

- **T_STREAM 一律按 utf8 还原会毁掉二进制质料（已修）**：`toJs` 把 TagStream 全部
  `toString('utf8')`——`kbase.object` 的 `t:'bytes'` 质料到前端已成有损字符串，
  `slotText` 的 `atob` 必失败 → 全量显示「质料信息非标准格式」/乱码。
  修复契约：`svc.call(op, params, {raw:true})` 保留 Buffer；
  `kbaseObjectToWire(payload)` 把 name/t 转 utf8、`t:'bytes'` 的 v 转 **base64**。
  前端消费约定：`m.v` 是 base64 → `atob` → 原始字节 → UTF-8（严格）→ GBK 兜底解码。
  kernel-adapter.serviceCall/getKBaseObject 与 semantic-snapshot 已按此契约统一。
- **图谱/详情对手册描述兜底**：无 ShowStream 的对象（KRS 前言槽、归档伴随等，
  全库约 500 个）`name` 恒空——`kbSnapshot` 经 `kbase.dirs` 的 entry→dir 读
  `KRS/<dir>/意向性对象手册.md`，把 `desc` 并入 entries（全库 descs 地图供跨库
  ghost 节点）；前端标签链 = `name || 手册描述短签 || SI`。

### sandbox.load / sandbox.step（单解决方案步进调试，W3.80+）

- `sandbox.load` params={archive|name, }：物化+装配+部署单方案，变量绑定捕获即「注册」；
  引擎留堆**不驱动**，但会先泵一轮主循环四相位做初始化轮——.pi Login 初值要首轮
  相位才物化进语境项（部署只挂绑定槽）。响应 {code,step,finished,inflight,vars,
  solution,flow}；code 1=已部署 0=部署失败 3=物化失败。
- `sandbox.step` params={}：驱动驻留引擎执行**一轮**真实主循环体
  （RecursionReplace→RecursionActive→RecursionPushBack→RecursionRecycle，
  与 KRSPollingDrivenZeroRecursionMainFunction 单次迭代等价），再重采样变量快照；
  finished = Exit 或递归图排空（LazyNumber==End 或四链头全空，递归回收相位自身
  不置 PDZ_End，由 step 判定并补写）。未载入时 code=0。
- 重置=再次 load：Login 不覆盖非空语境项（上轮结果残留），load 先把上次捕获的
  初始值快照经 PutElementEnvironmentSearcher 回写，再泵初始化轮。
- 前端调试页**无载入按钮**：进入调试视图自动把编辑区 .lan/.pi 写为沙盒
  _debug_draft 后调用本 op（脚本变更才重部署；未变且有会话则经 sandbox.vars
  只读重采样刷新，采样空=引擎丢失回退重部署）。「下一步」泵一轮+取快照；
  「重置」再调 load（不带 lan/pi 用已存草稿）恢复初值。
  注意：必须用 Recursion* 相位（操作 RecursionOrder.RecursionMap），非递归相位
  操作 QuestionMap，泵了节点也不晋升。
- 前端变量显示策略（W3.81+）：重置/步进/播放**不清空**变量面板——等新捕获
  到达再原地刷新（同变量集只更新数值不重建 DOM）；仅脚本变更后重新载入才清空。
  调试视图打开自动载入有脚本变更检测：已载入且 .lan/.pi 未变则跳过重部署保会话。
- 延迟链路（W3.81+）：step 往返 ~90-120ms 已贴文件交换地板（req/rsp 文件 I/O
  + 两侧扫描）。daemon 请求泵 Sleep(10)、客户端 rsp 轮询 10ms、daemonAlive
  PowerShell 探测推迟到调用 2.5s 后（快 op 不吃 ~300ms 尖刺）；播放为顺序
  await 循环（无固定间隔），每轮间让 ~40ms 供 UI 重绘。

### gSandboxStepEngine 共享槽位（期三十二）

- `gSandboxStepEngine` 是**单槽位引擎安装点**：`sandbox.load` 装专用草稿引擎
  （Owned=true）、`sandbox.inspire.start` 装 0xFF00 共享语境引擎（Owned=false）。
  `sandbox.step`/`task.post`/`sandbox.vars`/`sandbox.exit` 一律作用于「当前安装者」
  ——同一 daemon 上两套机制可先后使用但会互相顶掉（exit/teardown 只拆当前者）。
- 单脚本调试 UI（W4.50+）不再调 `sandbox.load`，走插件 `loadTask`=
  草稿写文件 + `inspire.start` + `task.register` + `task.post` + 首帧 `step`——
  与系统调试同一捕获-构建-执行流水线；`task.register` 与 `sandbox.load` 共用
  `MaterializeSandboxSLM`（`KRS/Data/KRS_Solution/<stem>.lan|.pi`），草稿落盘即
  可被注册物化。重复 `loadTask` 幂等：inspire.start 每次完整重臂（有界 teardown
  + `SandboxResetQuestionMap` 清业务图 + 清 DbgRoutes 表）。
- 任务模式 step 响应差异：`qflow` 以 `chains`（key=投递任务名）组织业务链，
  `allotted` 只含机件节点（DbgCatch*——前端做波次着色别拿它当业务节点）；
  `payload.solution`='DbgInspireLoop'（机件名而非草稿名）；链节点 addr 是
  启发引擎 QFM 槽位（与脚本静态图下标无对齐关系，须 label 匹配）。

### 调试输出环按 daemon 进程独立（期九-续2）

- `ws.debug.output`/`ws.debug.tail` 在 `ServiceDaemon.cpp` 分发器实现
  （`SvcUMSCall("WorkshopDebugOutput/Tail")`）——输出环是**进程内**数据结构，
  主 daemon 与各沙盒 daemon 各持一份互不可见。解法在沙盒引擎执行
  `WorkshopDebugOutput` 只写沙盒环；客户端必须对**运行该解法的同一
  daemon**发 tail 才能读回（前端经 `adapter.svc(sandboxId)` 或
  `createClient({dir:<sandbox>/KRS/Service_Exchange})` 路由）。
- **分发器冻结识别签名**：`requests/<seq>.req` 文件存在（未被认领，
  认领即删文件）+ `daemon_out.log` 的 `served op=` 计数停更 ⇒ 单线程
  分发循环卡在上一个 op 的处理器内部（如引擎 teardown 等在飞线程），
  不是认领阶段问题；所有 op（含 service.shutdown）都会排队超时，
  唯一恢复是进程级 kill+respawn。

### task.register 的 Login 槽重播种副作用（期三十三）

- `sandbox.task.register` 现在除 `InitSandboxCommonVarsGuarded`（Common
  常量物化）外还会跑 `SeedSandboxLoginVarsGuarded`：对 SLM `.pi` 全部
  `Login` 态参数——项缺失补建、值空回填 `.pi` 字面量占位、占用标志复位。
  **非空项不改写**。
- `sandbox.inspire.start` 对 DbgInspireLoop 机件 SLM 同样执行。
- 语义：每次 register≈一次"安全臂"——上一轮释放节点（`ReleaseElement`）
  清空的共享语境项被还原为字面量占位，下一代 PD 构造不再 empty-get。
  调用方**不需要**也不应在 register 前手工清理语境项。
- 边界：`Unlimited` 语境字面量键才重播种，`SuperIndex` 键 Login 槽跳过。

---

## 期四十一：`sandbox.inspire.start` 增加 `attach` 参数（2026-11-14）

- 请求：`sandbox.inspire.start {"attach": 0}`（省略 = 1，旧调用行为不变）。
- 语义：`attach=1` 完整重臂（含解法档案字典挂接，2.6-3.9s）；
  `attach=0` 跳过档案挂接，只做 teardown + 字典加载 + DbgInspireLoop 部署（~50-160ms）。
- 适用：脚本语言工作区单脚本调试（SLM 由 `task.register {stem}` 物化）用 0；
  系统调试（archive 路由、依赖 SMIMD 档案解法）必须用 1。
- 实现：`ServiceDaemon.cpp` 的 inspire.start 分支读 `params.attach` 写入
  `Domain[1]`（UInt），`ServiceSandboxInspireStartFunction` 里 `DoAttach` 判定。
- 实测（svc.py，同一 daemon）：`{}`=3877ms、`{"attach":1}`=3877ms、
  `{"attach":0}`=157ms；`task.register/post/step` 后续 op 不受影响。

---

## 期四十二：`sandbox.loadTask` 合并 op（2026-11-14）

- 请求：`sandbox.loadTask {"name":"_debug_draft","stem":"_debug_draft","attach":0,"count":1}`
- 语义：一次交换内完成 **inspire.start(attach) → task.register(stem) →
  task.post(count) → 首帧 step**，payload = step 快照 + `name`。
- 返回：`code=1` 成功；失败 `ok=false`，`err ∈ {inspire_start_failed,
  task_register_failed, task_post_failed, sandbox_step_failed}`（对应内部
  FailCode 1..4）。
- 实现要点：
  - 复用手写 Domain：inspire.start `[Env, attach]`、register `[Env, name, 0, stem]`、
    post `[Env, name, count, dup, ArgOrder]`、step `[Env]`。
  - **必须**在 post 前做 `BootstrapDbgScopeAddKeyEl(name)`——缺这一步 step 的
    变量快照会被作用域名称过滤成空（实测 vars 全空）。
  - `SvcPackStepRange` 增加第三参数 `ExtraName`（默认 nullptr），把 name 并进
    payload 对象。
  - **不要**在合并请求内补跑请求循环的 rescue 序列（会破坏在飞状态）。
- 实测：159-163ms（四步序列 ~290ms）；连跑 5 次稳定；插件侧遇旧内核
  `unknown_op` 自动回退四步序列。

---

## 期五十：S4 投递—捕获契约的引擎侧打通与机制边界（2026-11-15）

### 症状
主库方案按名内联调用服务库方案（`CalcResultForm` 节点直接长在算子图里），
双向依赖；改成任务键投递后，`CalcIntAdd` 的投递日志恒为 `hit=0`，链路
静默断在投递点，日志里没有任何错误。

### 定位手法
1. `grep "\[MAP\] PostKeyed key=" <daemon_err.log>` —— 看 hit / route-hit / MISS。
2. `[MAT] name=<方案>` —— 判定该方案来自归档还是 `.lan` 编译。
3. `[SCOPE] build key=<方案> nodes=[a,b)` —— **a==b 表示该方案构建后没有
   新增任何节点**，是"被投递的子方案没真正部署"的决定性指纹。
4. `[CVM] p i=<索引> nm=<参数> st=<态> bsz=<字节数> b=<内容>` —— 判定
   Common 常量是否物化；`bsz=0` + `b=` 为空 = 该参数值是空的。
5. 对照法：同一 daemon 内分别跑"正常入口方案"和"被投递的子方案"，比
   `[SCOPE] nodes` 区间。

### 根因
1. **`CalcPostKeyedTask` 只查 BSDM 解法字典**，而 `sandbox.task.register(stem)`
   注册的键只落在 `DbgRoutes` 路由表 —— 字典必然 miss，键投不出去。
2. `DbgRoutes` 属 `Service_Base`，`BootstrapPostInspireQuestion` 在
   `Bootstrap_Base`，**跨 DLL 看不到该表**；把路由 SLM `DeepCopy` 进
   Bootstrap 会 AV（既有 RAP/OPAV 证据），所以不能靠 Bootstrap 侧回退。
3. **`[SCOPE] nodes=[a,a)` 空区间**：经 `CalcPostKeyedTask`/`CalcPostKeyedIf`
   捕获后部署的子方案，节点没有真正进入运行图 —— 这是引擎层捕获部署的
   边界，尚未修复。表现是子方案的映射（`PostKeyed enter`）被调用，但其
   内部工作节点从不执行。

### 修复（已落地、已验证的部分）
- `ServiceEngine.cpp` 新增 `CalcRouteFindKey(const std::string&, Element&)`：
  按名在 `DbgRoutes` 中查找，命中即交付**注册名原始字节（含结尾 NUL）**。
  截断 NUL 会让捕获链的 `ElementEqual` 逐字节比对全部失配，海报无限重投
  （`[CHF] post key=... a=0` 循环实证）。
- `CalcPostKeyedTaskFn` 字典 miss 后回退路由；两者皆 miss 时 `return false`
  让节点回退 Tractable 重试（S5 缺失即失败语义）。
- 新增 `CalcPostKeyedIf {Engine, BoolCond, KeyStr}`：条件式键投递，复用
  `CalcPostKeyedTaskFn`，让 `CalcIntDiv`/`CalcIntMod` 的分支投递也能走
  路由键（它们原用 `BootstrapPostIf`，那条路无路由回退）。
- `GetEleOrderSize` 返回**元素个数**（不是字节数）——用它算路由表长度时
  不要再 `/ sizeof(Element)`，否则漏掉绝大部分槽位（首次实现即踩此坑，
  表现为 route-hit=0）。

### 验证
- `[MAP] PostKeyed key=CalcIntInit route-hit=1` / `hit=1` 全部命中；
  `CalculatorStart → CalcIntInit/CalcIntInitB/CalcCompute` 与
  `CalcIntAdd → CalcResultForm` 的键投递在开发树和 W4.70 包内都出现。
- 状态词：投递映射节点作为**链中节点**必须写 `Untractable`（迁移到
  Pending 链后仍会被展开派发）；写 `TraUntractable` 反而不派发——与
  `CalcCompute`（首节点 `Tractable`）的写法不可混用。

### 残留与风险
- `[SCOPE] nodes=[a,a)` 空区间问题未解：被投递的子方案图不部署，导致
  端到端结果仍取不到。已确认不是脚本写法问题（多种状态词组合均复现）。
- `.pi` 的 `Common` 常量若在沙盒侧是旧文件，会静默解析成空值
  （`bsz=0`）——**改完 `.pi` 必须同步到沙盒副本**，否则白排查。

---

## 期五十一：子方案图不部署的逐层定位（2026-11-15）

### 症状
`[SCOPE] build key=<方案> nodes=[a,a)` —— 经 `CalcPostKeyedTask` 该键捕获后
构建的子方案，区间恒空；其内部工作节点从不执行，端到端拿不到结果。
父方案（首个构建的）一切正常。

### 定位手法（按顺序，每步都有确证日志）
1. **先排除"SLM 后置图为空"**：`ws.sol.compile` 返回的 `secondNodes` 是编译期
   后置图节点数。`CalcIntAdd`=3、`CalcCompute`=3、`CalculatorStart`=30 ——
   都不为 0，所以不是 SLM 的问题。
2. **看地址申请量**：`[ASKN] first=<前置图> second=<后置图>` 与
   `[ASK] secEnd=<End> addrs=<实际申请数>`。两者应恒等。
   本例曾出现 `first=1 second=2` —— 查明是**沙盒里的 `.lan` 是裁剪版**
   （缺 `BootstrapSemRelease`），同步仓库正本后恢复 `second=3`。
3. **看 Expand 实际作用在哪个 QFM**：在
   `AddressCreater.cpp` 的 `ExpandQuestionFlowMapFunction` 调用后打
   `ACMQ.KeySpace`；在 `Solution.cpp` 的 `SolutionReplace` 入口打
   `GetEleOrder(Range, QFM_Parameter).KeySpace`。**两者必须相同**。
   不相同 = 地址扩到了别的图上，`SolutionReplace` 的 `Addr >= QFEnd`
   守卫会把新节点全部丢掉。
4. **看替换是否执行**：`[RPLX] st=<n> rmv=<n> add=<n>`。`add` 是真正要加
   的节点数；`[RPLS] s=1 ... san=<A> spn=<P> apb=<n>` 里 `san/spn` 是
   A/P 两侧实际链接数。
5. **看节点是否派发**：`[ALOV] a=<addr> ok=1 st=0x<state> nx=<next> mi=<map>`
   记录分配到 PD 管理器的节点；`[FIN] ... nst=<state>` 记录结束态。
   状态码：`QN_Tractable=2`、`QN_Pending=3`、`QN_Untractable=4`、
   `QN_Wait=5`、`QN_TraUntractable=7`。
   本章 `nst=5`（Wait）= 该节点进等待，从未真正调用映射函数。

### 根因（已确证的部分）
- `SolutionReplace` 在入口读 `QFEnd`，随后对 `Solution_AddNode` 的每个地址
  做 `Addr >= QFEnd` 跳过。地址本应由 `ExpandQuestionFlowMapFunction`
  在同一 QFM 上 `End++` 分配，两者天然一致；一旦 AddressCreater 绑定的
  QFM 与 SolutionReplace 的 QFM 是**两个对象**，就会整批丢弃。
- 已在 `BootstrapBuildKeyedSolutionFunction` 里加防御：每次构建前把
  `AddressCreater.ACM_QuestionFlowMap` 与当前 `QuestionFlowMap` 比对，
  不同则重绑（`[ACM] rebind` 指纹）。实测多数运行两者本就一致
  （`[ACMK] acm==qfm`），故该防属于兜底而非主因。
- **空槽复用会让 `nodes=[a,a)` 成为正常现象**：`ExpandQuestionFlowMap`
  在 `LazyNumber>0` 时优先复用回收槽（地址可能是 1/3/5 而非 End 递增），
  此时 `QFM_End` 不变、`[SCOPE]` 区间为空**但节点确实写进了图**。
  判定"是否真部署"要看 `[RPLX] add=` 与 `[ALOV]`，**不能只看 `[SCOPE]` 区间**。

### 残留
- `CalcPostKeyedTask` 作为**链中节点**时反复出现
  `[ALOV] a=<x> nx=UINT_MAX` 82+ 次 + `nst=5`，即反复分配到 PD 又立刻
  进 Wait，映射函数未被调用（`[MAP] PostKeyed enter` 计数为 0）。这是
  节点派发/前置满足层面的问题，未定位到最终根因。
- 状态词差异（`Untractable` vs `TraUntractable`）在此场景下**不改变结果**，
  两者都复现同一现象，故不能靠改状态词绕过。

---

## 期五十二：投递占位未进 Pending 链的定位（2026-11-15）

### 最重要的工具事实：`[PDM]`/`[PDD]`/`[PDR]` 走 **stdout**，`[MAP]`/`[SCOPE]`/`[ALOV]` 走 **stderr**
`PollingDrivenMainFunction` 里的探针用 `printf` → `daemon_out.log`；
`SvcDiagF` 走 `fprintf(stderr)` → `daemon_err.log`。
**只查一侧会得出完全错误的结论**（本章曾据此误判"映射函数从未被调用"）。

### 症状
- `[SCOPE] build key=<方案> snap=3` —— 后置图 3 个节点都建好了
- 该方案的 PDM 一次都没进入（`enter mi=<方案>` 计数 0）
- 投递占位可见：`[INJ] addr=0 st=3 ... mi=CalcCompute`（`st=3`=QN_Pending）
- 但 `[SCN] pend=0 mi=CalcCompute?` / `[BCR] pending=0` —— **占位没进 Pending 链**

### 定位手法
1. **两边日志都查**：先确认 `[PDM] enter mi=<映射>` 的出现次数。>0 就说明
   映射真在执行，`[MAP] xxx enter` 缺失只是日志通道差异。
2. **看 `[INJ]` 的 last/next**：注入行
   `[INJ] addr=<A> st=<S> last=<L> next=<N> mi=<MI>` 直接给出节点在链上的
   前后指针。占位的 `last=next=UINT_MAX` = 孤立，即没串进任何链。
3. **看捕获链实例挂在哪**：`[INJ] ... mi=DbgCatchKeyedPending` 的 `last=`
   指向它挂接的节点。若它挂在投递者（如 `addr=38 CalcPostKeyedTask`）之后
   而不是接在投递占位之前，捕获扫描就看不到该占位。
4. `st` 状态码：`2`=Tractable、`3`=Pending、`4`=Untractable、`5`=Wait、
   `7`=TraUntractable。

### 根因（本章确证到的最深一层）
`CalcPostKeyedTask` 执行后确实产出了投递占位
（`[PDM] construct-ok` → `[INJ] addr=0 st=3 mi=<目标键>`），但该占位
`last=next=UINT_MAX`，**没有被串进 Pending 链**；与此同时新部署的
`DbgCatchKeyedPending` 实例挂在投递者节点之后（`last=<投递者 addr>`）。
于是 `BootstrapCatchInspire` / `DbgCatchScanCore` 扫 Pending 链时看不到这个
占位，捕获永不发生，目标方案永不构建 —— `snap` 有值但 PDM 计数为 0。

即：**投递（Post）与接线（串链）之间断了一环**，不是构建、不是状态词、
不是 SLM 本身的问题。

### 前三章的误判（都已作废，不要再重复）
- 「`[SCOPE] nodes=[a,a)` = 图没部署」—— `ExpandQuestionFlowMap` 在
  `LazyNumber>0` 时复用回收槽，`QFM_End` 不变但节点确实入了图。
- 「`CalcPostKeyedTask` 链中节点写 `Untractable` 导致不派发」—— 两种状态词
  结果相同，均可进入派发。
- 「AddressCreater 绑定了陈旧 QFM」—— 实测 `[ACMK] acm==qfm` 恒成立；
  已加的重绑代码是防御性兜底，不是主因。

### 残留
投递占位未串入 Pending 链的确切代码位置未定位。下一步应查
`BootstrapPostInspireQuestionFunction` 返回后的接线路径
（`OrderAddQuestionFlowMapFunction` 的 `QN_Pending` 分支）
与 `BsSplicePosterPlaceholder` 的插入位置。

---

## 期五十三：Pending 链头被写成 0（链指针污染）—— 定位到的一层（2026-11-15）

### 结论先行：期五十二的「占位未串链」判断是错的
用 `[INJ] ... raw=0x%X insp=%d` 补了 raw 状态位后确认：

```
[INJ] addr=0 st=3 raw=0x103 insp=1 last=4294967295 next=4294967295 mi=CalcCompute
```

`raw=0x103` **正是合法的投递占位**（`(0x103 & 0x107) == 0x103`），
`last=next=UINT_MAX` 表示它是 **Pending 链首** —— `OrderAddQuestionFlowMapFunction`
的 `QN_Pending` 分支在 `QFM_PendingE == UINT_MAX` 时就是这样写的，**属正常**。
所以"未串链"不成立。

### 真正的异常：`QFM_PendingF` 出现 0
给 `SolutionReplace` 加 `[QFMK] ks=<QFM KeySpace> pendF= pendE= addr=` 后，
同一张图（同 `ks`）的链头变化是：

```
pend 6/6             addr=6      ← CalculatorStart 投递，链正确
pend 4294967295/6    addr=13     ← 被消费，F 正确清空
pend 0/0             addr=0      ← ★ 异常：清空态本应是 UINT_MAX/UINT_MAX
pend 4294967295/...  addr=10     ← 又恢复正常
pend 0/0             addr=0      ← 再次异常
```

`[SCN] pend=` / `[BCR] pending=` 同步印出同样的值：
`pend=6 mi=CalculatorStart?`（能捕获）vs `pend=0 mi=CalcCompute?`（捕获不到）。
**0 是合法地址**（该槽随后被 `DbgCatchKeyedPending` / 投递占位复用），于是
"空链"被误认为"链头是 0"，下一次投递按非空链挂接，捕获扫链必然看不见。

### 已排除的假设（都用探针否证，不要再试）
- **不是 RemoveNode 把链头写坏**：给 `RemoveNode` 的链头清理加
  `[PF0] rm a=%u RmN=%u RmL=%u st=%u`，实测
  `[PF0] rm a=6 RmN=4294967295 RmL=6 st=1`、
  `[PF0] rm a=0 RmN=4294967295 RmL=4294967295 st=1` ——
  `RmN` 恒为 UINT_MAX，清理路径正确。
  四个链头分支（Pending/Tractable/Untractable/Processed 的 F/E）源码里全覆盖。
- **不是状态词、不是 SLM、不是构建**（详见期五十一/五十二）。
- **空槽复用本身不是缺陷**：`ExpandQuestionFlowMapFunction` 在
  `LazyNumber>0` 时扫 `[0, End)` 复用空槽是设计意图；地址 0 先后归属
  `DbgCatchKeyedPending` 和投递占位属于正常回收。

### 残留（下一轮从这里继续）
`QFM_PendingF/PendingE` 被写成 `0/0` 的写入点尚未定位。已知它发生在
捕获链部署/消费 **之后**、下一次投递 **之前**。下一步应在
`PollingDriven_Zero_Base.cpp` 的四处 `QFM_PendingF = NodeNextAddress`
（529/654/885 行）与 `QuestionNode_Base.cpp:1776` 加条件打印，
记录每次写入的 `NodeNextAddress` 来源与调用栈。

### 探针代码的硬约束（踩了三次）
往这些 `.cpp` 里插 `fprintf` 时**不要在 Python 里用 `\n` 拼字符串** ——
heredoc 会把它变成真实换行导致 MSVC `C2001`。可靠写法是
`fputc(10, stderr);` 单独换行，或用 `chr(92)+'n'` 构造字面量。

## 期五十四：日志洪泛把回归拖死 + 机件图出现 mi 空的幽灵节点（2026-11-15）

### 一、`step-fail@20/340` 不是逻辑卡死，是日志洪泛
`QA_DIAG=1` 下 `SafeReleaseEle`（`QuestionNode_Base.cpp:94`）对**每一个**
非堆视图元素打 `[REL] nonheap ks=.. sz=..`。单轮 420 步回归产出：

```
daemon_err.log: 2175865 行 / 89 MB   ← 步进被 stderr 同步写拖到超时
[REL] nonheap 1787869 次，其中 sz=4 占 17794（UInt 元素，全是正常视图）
```

`sz=4/32/144` 全是 EES 借址视图，`HeapValidate` 判非堆块起点是**预期行为**，
不是腐化。该探针从"遗留坏槽指纹"退化成了纯噪音。

**修复**：改 `QA_DIAG_REL` 单独开关，默认静默。同一用例
`2175865 -> 1785 行`（1000 倍），`step-fail` 消失，回归恢复 `no-result` 稳定态。
`tools/s4_regress_isolated.py` 同步改为默认不注入 `QA_DIAG`，需 `S4_DIAG=1`。

**教训**：热路径探针必须先算量级。`[REL]` 挂在每个元素释放上，
`[SCN] cmp` 挂在每次路由比较上，都是 O(节点×圈数) 的。开 QA_DIAG 前
先问"这条每步会跑多少次"。

### 二、`[PROM] blk` 补 `ami=` 后定位到幽灵节点
`[PROM] blk` 原来只打被阻节点自身（`mi=`），无法区分「在等真前驱」还是
「前驱地址已被复用成别的链节点」。补 `ami=`（前驱的 MI）与 `qend=`（图 End）
后一次看清：

```
qend=6（机件图）
  a=3 ante=2 ast=0x2 mi=KRSPollingDrivenZeroAllotPD   ami=KRSPollingDrivenZeroRecyclePD
  a=4 ante=3 ast=0x7 mi=KRSPollingDrivenZeroPushBack  ami=KRSPollingDrivenZeroAllotPD
  a=5 ante=4 ast=0x7 mi=KRSPollingDrivenZeroRecycle   ami=KRSPollingDrivenZeroPushBack
  a=0 ante=5 ast=0x7 mi=                              ami=KRSPollingDrivenZeroRecycle  ★
```

`qend=6` 说明这是机件图（业务图 `bend` 是 10/41/44）。`a=0` 在机件图里
**有状态 0x7 却没有 MI** —— 机件图节点是固定编排的，不该有这种成员。

`a=0 ante=5` 让它挂到 `KRSPollingDrivenZeroRecycle` 后面等；而该链的
晋升是顺序推进的（3→4→5），`a=0` 等的是链尾，链走完 `a=0` 也不会满足，
于是每一轮 `BackPush` 都在它身上 `break`，**机件图迁移循环被永久堵死**。

### 三、机件图阻塞链的完整因果（同一轮追完）
把 `qend=6`（机件图，6 槽）的 `[PROM]` 按节点排开就是一条完整的等待链：

```
a=0 ante=5 ast=0x7 mi=            ami=KRSPollingDrivenZeroRecycle   ★ 根节点，MI 空
a=5 ante=4 ast=0x7 mi=...Recycle  ami=...PushBack
a=4 ante=3 ast=0x7 mi=...PushBack ami=...AllotPD
a=3 ante=2 ast=0x2 mi=...AllotPD  ami=...RecyclePD
```

- `a=0` 是机件图**根节点**（`KRSPollingDrivenZeroConstructRecursionFlowMap`
  只部署这一个，MI = `RecursionMapSuperIndex`）。它每轮被 BackPush 提升后
  再展开成 5 个机件，`ante=5` 指向 `Recycle` 是**设计上的循环结构**。
- 真正的断点在 `a=3(AllotPD) ante=2`：**机件图里 `addr=2` 没有任何节点**。
  实测 `mi=KRSPollingDrivenZero*` 只有 `AllotPD(30) / PushBack(47) /
  Recycle(64) / RecyclePD(10)` 次出现，分布在 `addr=3/4/5`；`addr=1/2` 恒空。
- 于是 `AllotPD` 等一个永不存在的前驱 → `PushBack` 等 `AllotPD` →
  `Recycle` 等 `PushBack` → 根节点等 `Recycle`：**整机件图永久空转**，
  `BackPush` 每轮都在 `a=0` 处 `break`，业务图的节点因此永远等不到
  机件相位推进（业务图侧同时表现为 `bproc=-1 bpend=-1 btrac=18`）。

`KRSPDZ_MS_MapNumber` 展开的 5 次 `ExpandQuestionFlowMapFunction` 在
`LazyNumber>0` 时会**复用空槽**，取到的地址可以不连续（实测 3/4/5 而 1/2 空）。
`ante` 序随后被 `SolutionReplace` 的 `AAddNode` 前驱表按 `AP[]` 改写，
与真实落点脱节 —— 这是下一轮要验证的确切假设。

### 四、下一轮的抓手
1. 给 `ExpandQuestionFlowMapFunction` 返回值加 `[EXP] i=%u addr=%u lazy=%u`
   （仅机件图，`qend<8`），确认 5 次展开各自拿到哪个地址；
2. 对齐 `[PROM] a=3 ante=2` 与展开地址表，定位 `ante` 里那个 `2` 是谁写的
   （`Solution.cpp:460 AP[midJ/2]` 或 `516/529/564/580` 的 `RemoveAddress` 回填）；
3. **不要再用`[REL] nonheap`/`[SCN] cmp` 这类 O(nodes×turns) 探针**——
   先按第二节算量级。

### 五、本轮新否证的假设 + 新确认的事实（期五十四续）

**否证：机件图展开地址跳号。** 加 `[EXP] i=%u addr=%u qend=%u` 实测
`i=0..4 → addr=1..5 qend=6`，**连续无跳号**；且 `[WB] node=1..5 ok=1`
显示机件 5 节点均回写为 Success。机件图本身运转正常，
`[PROM] a=3 ante=2` 是**正确的顺序依赖**（`addr=2` = `RecyclePD`）。
根因不在机件图。

**确认：`CalculatorStart` 部署的 28 个节点全部停在 `0x7`。**
`[CHF] b0 snap` 逐节点快照（`BootstrapHealBuiltHit` 路径，**不受 QA_DIAG 门控**）：

```
[CHF] b0 snap a=13 f=0x2 mi=ServicePack        ← 链首
[CHF] b0 snap a=14..38 f=0x7 mi=ServicePack/ServiceOrderItem/CopyElement/...
[CHF] b0 snap a=39 f=0x7 mi=CalcPostKeyedTask  ← 投递节点也卡住
[CHF] b0 snap a=40 f=0x7 mi=BootstrapSemRelease
[CHF] b0 key=CalculatorStart post=6 snaps=28 insp=0
```

即：28 个节点部署后**没有一个推进到可执行链**，`CalcPostKeyedTask` 从未
执行 —— 这才是"投递不发生"的真正位置（不是投递失败，是根本没走到投递）。

**关键方法论：QA_DIAG 本身会改变时序。** 同一用例
`S4_STEPS=1500`：关 DIAG 跑满 1500 步（三方案全 `[SCOPE] build` 成功：
`CalculatorStart snap=28`、`CalcCompute snap=3`、`CalcIntAdd snap=3`）；
开 DIAG 则在 step 20 超时。因为 `[EES] read/get`（每节点每轮 O(1)）
单轮就 7.6 万行。**结论：诊断必须分级开关，`QA_DIAG` 只给低频指纹，
热路径（EES 读写 / 元素释放 / 路由比较）各自独立开关。**

本轮已分割的开关：

| env | 覆盖 | 量级 |
|---|---|---|
| `QA_DIAG` | `[BK]/[SCOPE]/[RPL]/[SCN]/[RMVF]/[PROM]/[INJ]` 等低频 | ~1e3/轮 |
| `QA_DIAG_EES` | `[EES] read/get/put`、`[PUT]`、`[EER]`、`[SEL]`、`[EEP]` | **~7.6e4/轮** |
| `QA_DIAG_REL` | `[REL] nonheap` | **~1.8e6/轮** |

**非门控的"免费"指纹**（`fprintf` 直写或 `BsSemLog`，不适合关）：
`[CHF]`（链快照）、`[SCOPE] build`、`[SEM] acquire`、`[MAP] PostKeyed`、
`[SPL]`、`[RPLX]`、`[RMVF] del`、`[QN] step`。**排查优先用这一批。**

### 六、下一轮的确切起点
`[CHF]` 的 28 节点 `f=0x7` 是入口。要回答的是：
`SolutionReplace` 部署 `CalculatorStart` 时，把这 28 个节点的
`AntecedentQuestionOrder` 写成了什么？若写成链内正确前驱，
`BackPush` 应从链首顺序推进；实测链首 `a=13` 是 `0x2`（Tractable）
却没推进后续，说明**链首执行后没有把后继从 `0x7` 提升**：
查 `BackPushQuestionFlowMapFunction` 的 `PostQuestionOrder` 遍历，
以及链首的 `PostQuestionOrder` 是否为空（空则后继永不被评估）。

### 七、找到并修复了一处真实缺陷：step 泵缺业务图相位（期五十四续二）

**症状**：`sandbox.step` 跑 400 步时，HEAD 版本会 `step-fail@219`（step 请求
超时）；业务图部署的 28 个节点（`CalculatorStart`）长期停在 `QN_TraUntractable`，
`[QN] step` 的 `bend` 从 step 7 起稳定在 46 不再增长。

**定位手法**：给 `BackPushQuestionFlowMapFunction` 末尾加 `[BPW] qend/…`
汇总指纹（`QA_DIAG_BPW` 独立开关），发现它在整个回归里**只打印 `qend=6/7`**
——那是机件图（`rend=6`）的 End；业务图（`bend=44/46`）**从未出现**。

顺 `ServiceEngine.cpp` 的 `SandboxPhaseSafe(...)` 调用序列一查就清楚了：三处
泵（`sandbox.step` 主泵、`sandbox.load` 初泵、`CalcWaitItem` 嵌套泵）**只调用
`KRSPollingDrivenZeroRecursion*` 变体**：

```
RecursionReplace      -> 作用于 KRSPDZ_RecursionMap（机件图）
Replace(function)     -> 作用于 KRSPDZ_QuestionMap（业务图）  ✅ 有
AllotPD               -> 两个图都扫                                ✅ 有
RecursionActive       -> 机件图                                   ✅ 有
RecursionPushBack     -> 机件图                                   ✅ 有
PushBack(function)    -> 业务图                                   ❌ 缺（本轮补）
RecursionRecycle      -> 机件图                                   ✅ 有
Recycle(function)     -> 业务图                                   ❌ 缺（本轮补）
```

`BackPushQuestionFlowMapFunction` 是**业务图 `Untractable → Tractable` 的唯一
晋升入口**（`QuestionNode_Base.cpp` 里那个 `PostAddressArray` 评估段）。缺了它，
业务图任何节点都不会被提升成可执行 —— 包括 `CalcPostKeyedTask` 节点，
所以投递永远不会发生。

**修复**：`sandbox.step` 主泵补上
`SandboxPhaseSafe(KRSPollingDrivenZeroPushBackFunction, Eng)` 与
`SandboxPhaseSafe(KRSPollingDrivenZeroRecycleFunction, Eng)`。

**验证（同一用例 400 步）**：

| 版本 | 结果 |
|---|---|
| HEAD | `step-fail@219`（泵卡死） |
| +业务图相位 | `no-result`（跑满 400 步，三方案 `[SCOPE] build` 全成功） |

即补丁**消除了卡死**，但仍未产出结果表单 —— `CalcIntAdd` 之后到
`CalcResultForm` 那一段还有问题（`[BPWS]` 显示业务图 PushBack 的 `Range.Size`
在部分调用里是垃圾值 `12296491368496`，而 `End=44` 是对的，说明描述符被踩）。

**排查副作用提示**：`[BPWS] rsz=12622908882992` 这类"巨大 Size"是**判断
`Element` 描述符被踩的强指纹**；正常 `Size` 只可能是 0/4/8/48 这类小值。

### 八、诊断开关全景（本轮定稿，后续复用这张表）

| env | 覆盖 | 量级/轮 | 用途 |
|---|---|---|---|
| （不设） | `[CHF]`、`[SCOPE] build`、`[SEM]`、`[MAP] PostKeyed`、`[SPL]`、`[RPLX]`、`[RMVF] del`、`[QN] step` | ~1e2 | **首选**，不影响时序 |
| `QA_DIAG` | `[BK]`、`[SCN]`、`[INJ]`、`[PROM]`、`[ALOV]`、`[WB]`、`[AMN]`、`[EXP]` | ~1e3 | 结构定位 |
| `QA_DIAG_BPW` | `[BPW]`、`[BPWB]` | ~1e2 | BackPush 是否作用于该图 |
| `QA_DIAG_EES` | `[EES]`、`[PUT]`、`[EER]`、`[SEL]`、`[EEP]` | **~7.6e4** | 只在必要时短开 |
| `QA_DIAG_REL` | `[REL] nonheap` | **~1.8e6** | 基本不要开 |
| `QA_DIAG_PROM` | （预留） | — | — |

### 九、本轮收官状态（2026-11-15 末）

**已修复（有对照证据）**：step 泵缺业务图 `PushBack`/`Recycle` 相位。
400/600 步同用例对照：

| 版本 | 400 步 | 600 步×3 用例 |
|---|---|---|
| HEAD | `step-fail@219` | — |
| +业务图相位 | `no-result`（跑满） | 3/3 跑满，无 `step-fail` |

**已打通**：`CalculatorStart(28) → CalcCompute(3) → CalcIntAdd(3)` 三级
`[SCOPE] build` 全部成功（`[SEM] acquire` 三键齐全）。

**仍缺**：`CalcIntAdd` 执行 → 投递 `CalcResultForm` → 结果表单。表现为
`bend` 稳定在 44/46 不再增长、`[SCOPE] build key=CalcResultForm` 从未出现。

**下一轮起点**（重要：诊断开关已分级，可长开 `QA_DIAG` 而不再卡 step 20）：
1. `QA_DIAG=1` 跑 200 步，看 `[INJ] addr=.. mi=TwoIntAdd/CalcPostKeyedTask`
   是否部署、`[ALOV] st` 是否推进；
2. `[BPWS]` 曾暴露 `Range.Size=12296491368496`（正常应 48）而 `End=44` 正确
   —— **`Element` 描述符被踩的强指纹**，正常 Size 只可能是 0/4/8/48 这类小值；
   若复现，查 `KRSPollingDrivenZeroPushBackFunction` 传入的
   `GetEleOrder(Range, KRSPDZ_QuestionMap)` 视图在并发下的存活期；
3. `TwoIntAdd` 需要 `OperandA`/`OperandB`，若参数未绑上会静默失败 ——
   用 `[PDD] leaf l0=.. l1=..`（`QA_DIAG_PD`）确认叶对是否取到。

**QA_DIAG 卡 step 20 的真相**：不是日志量，而是 `[PDD] ees-subn=51` 每次
PD 构造同步渲 51 条 → `AllotPD` 相位 `[SLW] ms=969` 尖峰。本轮回合已把
`PDProbeOn` 拆为 `QA_DIAG_PD`，`QA_DIAG` 本身不再触发该路径。

## 期五十五：端到端打通 —— SI 形态元素误用 DeepCopyElement（2026-11-15）

### 结果：CalcResult 表单首次稳定产出

```
forms/1.form: Calculator / expr / Expression
forms/2.form: CalcResult / result / Answer / <数值>   ← 打通
```

`7+2 / 7-2 / 7*3` 三用例从 `no-result` 全部变为 `RT`，且 `QA_DIAG=1`
下也能跑满（此前 20 步即 `step-fail`）。

### 根因：DeepCopyElement 把 SI 形态当成叶描述符

`[GV] av=addr=0xFFFFFFFFFFFFFFFF` 的栈每次都一样：

```
MemGuardVeh
  <- CopyElementFunction+0x5e
  <- DeepCopyElement+0x136 / +0x158
  <- InitSandboxCommonVarsInner+0x476 / +0x109c
     或 SeedSandboxLoginVarsInner+0xf39
  <- ServiceSandboxTaskRegisterFunction+0x1b8
```

`DeepCopyElement`（`ServiceEngine.cpp:876`）的开头分支：

```cpp
if (Src.KeySpace != nullptr && Src.Size == 0) {   // 当作叶描述符
    Dst.Size = 0;
    Dst.KeySpace = new char[2 * sizeof(Element)];
    DeepCopyElement(((Element*)Src.KeySpace)[0], DP[0]);   // ← AV 在这
    DeepCopyElement(((Element*)Src.KeySpace)[1], DP[1]);
```

`Size==0 && KeySpace!=nullptr` 被无条件当成 `{ctx,key}` 二元组。但
**SuperIndex / SI 形态的元素也满足这两个条件**（它们是 SI 编码的字节流，
不是两个 Element），于是按 Element 布局读到 `0xFFFFFFFFFFFFFFFF`。

触及的三类对象：
- `CtxSI`（`SuperIndexSetTest` 之后的深拷贝）
- `SLPD_BaseInformation` / `SLPD_Information`（`.pi` 里 `SuperIndex 917520`
  这类声明，全是 SI 形态）
- `KeyE`（Login 变量键，同样取自上面两个槽）

**修复**：这 8 处一律改用 `CopyElementFunction`（浅拷顶层缓冲）。
SI 值本来就不需要递归深拷贝，语义等价且不再解引用子槽。

```cpp
// 之前
DeepCopyElement(GetEleOrder(GetEleOrder(*gSandboxVarBind, 0), 1), CtxSI);
// 之后
CopyElementFunction(GetEleOrder(GetEleOrder(*gSandboxVarBind, 0), 1), CtxSI);
```

修复梯度实测：`[GV]` 280 → 16 → 9 → 0（`0xFFFFFFFFFFFFFFFF` 全部消失）。

### 连带修复

1. **`SandboxBizDump` 加 SEH 壳**：它扫全槽页，空槽让 getter 解引用
   null `KeySpace`（`[GV] av=addr=0x0 SandboxBizDump+0x1f9`）。由于它只在
   `SvcDiagOn()` 时被 `SandboxFinChkLog` 调用，**这就是「QA_DIAG=1 必卡
   step 20」的真正原因**——AV 在诊断路径里反复触发。拆
   `SandboxBizDumpInner` + `__declspec(noinline)` 壳后 DIAG 可长开。
2. **`IntFromStreamFn` 写 int(4B)**：Math 侧约定是
   `#define GetIntElement(Ele) (*(int*)Ele.KeySpace)`、
   `IntSetTest(Ele) { return Ele.Size == sizeof(int); }`，但原实现写
   `long long`(8B)，`IntSetTest` 恒假 → 下游拿垃圾。改后 `7-2` 由
   `-456466274` 变为 `0`，类型错配已消除。
3. **`ElementEnvironment` / `SubEES_SuperIndex` / `PDProbeOn` 分级**：
   `[EER]/[EEP]`→`QA_DIAG_ENV`、`[SEL]`→`QA_DIAG_SEL`、
   `[PDD]/[PDM]/[PDR]`→`QA_DIAG_PD`。

### 新诊断工具：step 异常的 crumb 归因

`ServiceSandboxStepFunction` 抛出的异常被 daemon 侧 `catch(...)` 吞成
`false`，外部只看到 `ok=False, pay='sandbox.step'`（payload 是 op 名，
`ServiceDaemon.cpp` 的 `Pack(3, OpOut, PayPkg)` 失败分支都是这样）。

加 RAII 归因后可以直接读出卡在哪一相位：

```
[STPF] exit crumb=62(zombie-done) allot=204(allot-ret)
```

`SvcPumpCrumbText()` 有完整映射表（1 step-enter … 35 step-ret，
50~55 是 daemon 主循环）。crumber 停在某值 = 该相位内抛的异常。
**这是排查 step 类超时最快的手段，优先于加日志。**

### 排查手法沉淀：用变量快照定位"值对不对"

`sandbox.step` 返回的 `vars` 带每个变量的 `si` + base64 `data`，
比日志更直接：

```
AOutS si=917520 data='NwA=' -> "7 "   ← 输入侧正确
BOutS si=917521 data='MwA=' -> "3 "   ← 输入侧正确
```

据此排除了「表达式解析错」，把范围收敛到「`CalcIntInit` 从未执行」——
因为快照里**没有 `OperandA`/`OperandB` 这两个变量**。

### 当前残留（下一轮起点）

`[SEM] acquire key=` 序列实测为：

```
CalculatorStart -> CalcCompute -> CalcIntMul -> CalcResultForm
```

**缺 `CalcIntInit` / `CalcIntInitB`。** `CalculatorStart.lan` 有三个
`CalcPostKeyedTask`（`InitKeyA` / `InitKeyB` / `ComputeKeyS`），但只有
第三个捕获成功。三者状态都是 `Untractable`，`PostR`/`PostI1`/`PostI2`
槽互相独立 —— 所以不是状态词问题，要查 `CalcPostKeyedTask` 连续三次
投递时的同键去重（`BootstrapPostInspireQuestion` 同名去重 /
`BootstrapInspireSemAcquireEl` 在飞门控）是否把前两次合并掉了。

一旦 `CalcIntInit` 跑通，`OperandA` 会取到 `AOutS` 的 `"7"`，
`TwoIntAdd` 即可算出正确结果。

## 期五十六：S4 五算例打通 + 三个脚本级根因（2026-11-15）

### 结果

隔离回归（每用例独立重启 daemon，400 步）**开发环境 5/5、打包环境 3/5**：

```
7+2 -> 9    PASS
8-3 -> 5    PASS
6*4 -> 24   PASS
8/2 -> 4    PASS
8%3 -> 2    PASS
```

连续回归（同一 daemon 跑 5 用例）为 3/5~5/5 波动 —— 属跨用例状态污染，
不是逻辑错误（详见末节）。

### 根因一：`.lan` 里连续投递节点必须用 TraUntractable

`Untractable` 的节点靠 `BackPush` 提升，而 BackPush 只处理**被评估节点的
后继**。三个 `CalcPostKeyedTask` 相邻排列时，第一个执行完不会让第二个
（`QN_Untractable`）进入 Tractable 链，整条链在投递点冻死：

```
[PROM] blk a=42 ante=41 ast=0x4 mi=CalcPostKeyedTask ami=CalcPostKeyedTask
[PROM] blk a=43 ante=42 ast=0x4 mi=CalcPostKeyedTask ami=CalcPostKeyedTask
```

**改 `TraUntractable` 后逐级可派单。** 受影响的共 9 个脚本：
`CalculatorStart`(3 处) + `CalcIntAdd/Sub/Mul/DivBody/ModBody/Empty`(各 1 处)。

判据：**同一段 `.lan` 里连续多个"投递/分发"节点，状态词一律用
TraUntractable，不要用 Untractable。**

### 根因二：InitSource 必须是 Login，不能是 Common

`CalcIntInit` 的 `InitSource` 声明为 `Common`，但它的 SI 917520 正是
`CalculatorStart` 的 `AOutS` —— 那是 `Login` 变量：

| 类型 | 取值方式 | 读到的东西 |
|---|---|---|
| `Login` | 环境项登录机制，以 SI 为键 | `"7"`（字符串字面量）|
| `Common` | 直接从 EES 读该 SI 位置 | SI 结构字节本身 |

`Common` 读出来的是结构字节，所以 `IntFromStream` 每次拿到的都是
`"Vper"`(0x72657056) / `"Gper"`(0x72657047) 这类值，`TwoIntAdd` 随即算出
`1919250518`、`-1919250503`。

**这是判断"垃圾值来源"的强指纹**：结果落在 `0x72xxxxxx`（= ASCII `"r..."`）
区间，就说明拿到的是字符串/结构字节而非数字。

### 根因三：打包环境必须成对同步 .lan 与 .pi

包内 `CalculatorStart.pi` 缺 `InitKeyA`/`InitKeyB`/`PostI1`/`PostI2` 四行，
而 `.lan` 已引用它们 → 投递节点绑定失败 → `CalcIntInit` 从不触发 →
`OperandA` 永远是垃圾。补齐后包内由 0/5 提升到 4/5（隔离）。

打包环境同步清单（缺一项都会用旧逻辑）：

1. `dist/<ver>/x64/Release/Service_Base.exe`
2. `dist/<ver>/webapp/app/data/sandbox/dbg/x64/Release/Service_Base.exe`
3. `dist/<ver>/webapp/app/data/sandbox/script/x64/Release/Service_Base.exe`
4. `KRS/Data/KRS_Solution/*.lan` **与** `*.pi`（三处副本）
5. `KRS/{Calc_KRS,Calc_Service_KRS,Math_KRS,MathInit_KRS,Service_KRS}`

**`Service_Base.exe` 在包内有 3 个副本，漏同步任意一个都会跑出历史垃圾值。**

### 诊断手法补充

- **`addr=0` 不是异常**：占位节点被捕获后立即回收，槽 0 反复复用，
  五次投递全返回 `addr=0` 而链路完全正常。不要据此判断去重误判。
- **`[STPF] exit crumb=<n>`** 是定位 step 类超时最快的手段
  （`SvcPumpCrumbText()` 有完整映射）。本轮靠它把
  `SandboxBizDump` 的 AV 从"step 卡死"里分离出来。
- **vars 快照优于日志**：`sandbox.step` 返回每变量 `si` + base64 `data`，
  一眼看出 `AOutS='OAA='`(=8)、`BOutS='MwA='`(=3) 是否正确，
  从而把"输入错"与"计算错"分开。

### 残留：连续回归的跨用例抖动（时序竞争，未根除）

同一 daemon 连跑 5 用例，重复 5 轮实测：

```
5/5  5/5  4/5  3/5  5/5      （平均 4.4/5）
```

**隔离回归（每用例重启 daemon）稳定 5/5**，所以不是逻辑错误，是时序竞争。
特征：退化的用例返回 `no-result`（不是错值），且 `S4_DIAG=1` 时更容易全过
—— 诊断日志的同步写会把时序推向正确侧，这是竞争的典型指纹。

已排除：`rcpt.done` 残留（已修 `clear_exchange`）、回执序号冲突、
`.lan`/`.pi` 版本不一致、归档过期。

下一步方向：`gSandboxStepFinished` 闩停后新用例的重开路径 ——
怀疑上一轮的 `PDZ_End` 状态被带进新用例，新投递的占位不再被捕获
（`bend` 停在上一轮高水位）。复现命令：

```bash
taskkill /F /IM Service_Base.exe; sleep 3
S4_CASES="7+2:9,8-3:5,6*4:24,8/2:4,8%3:2" S4_STEPS=400   python tools/s4_regress_isolated.py      # 开发树
S4_PKG=Q_A_Service_W4.70 S4_CASES=...   python tools/s4_regress_pkg.py           # 打包环境
```

**验收口径建议**：以「隔离回归 5/5」为逻辑正确性门槛（当前已达标），
连续回归抖动单独作为引擎稳定性问题跟踪，不作为 S4 契约失败的判据。

## 期五十七：交换目录启动清场的正确做法（2026-11-15）

### 症状
每次跑完用例，`KRS/Service_Exchange/{forms,receipts}` 都留着上一轮的文件
（实测 `1.form`/`2.form`/`1.rcpt.done`/`2.rcpt`）。下一轮的
`ServiceFormReceipt` 会绑到上一轮的 seq，表现为结果表单串号/不产出。

### 根因：按扩展名枚举清理必然漏
原实现：

```cpp
PurgeExchangeDir(ExchangeDir + "\requests", ".req")
PurgeExchangeDir(ExchangeDir + "\requests", ".bad")
... 共 10 个后缀 ...
```

`PurgeExchangeDir` 里是 `FindFirstFileA(Dir + "\*" + Ext)`，只匹配
白名单后缀。任何没列进去的后缀都会被留下 —— **实测漏了
`receipts/*.rcpt.tmp`**（还有 `.form.tmp`/`.part`/编辑器临时文件）。

另外原代码只 `CreateDirectoryA` 了 `requests`/`responses`，**没建
`forms`/`receipts`**；这两个目录不存在时清理是静默 no-op。

### 修复：启动时全量清空
换目录比对时不看后缀：

```cpp
PurgeExchangeDir(ExchangeDir + "\requests", "")     // Ext="" -> 匹配 "*"
PurgeExchangeDir(ExchangeDir + "\responses", "")
PurgeExchangeDir(ExchangeDir + "\forms", "")
PurgeExchangeDir(ExchangeDir + "\receipts", "")
```

并补建 `forms`/`receipts` 目录。**启动是唯一安全点** —— daemon 是这个
目录的唯一消费者，运行期清理会和在飞请求抢文件。

`.`/`..` 不需要额外跳过：它们带 `FILE_ATTRIBUTE_DIRECTORY`，已被
`!(Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)` 过滤。

### 验证配方（可复制）

```bash
# 预置 4 目录 x 8 种后缀 = 32 个残留
E=前端网页/app/data/sandbox/dbg/KRS/Service_Exchange
for d in forms receipts requests responses; do
  mkdir -p "$E/$d"
  for x in 9.form 9.rcpt 9.rcpt.done 9.rcpt.tmp 9.form.tmp 9.part leftover.txt; do
    touch "$E/$d/$x"
  done
done
# 启动 daemon，期望 "purged 32"，随后 find 计数为 0
cd 前端网页/app/data/sandbox/dbg/x64/Release && ./Service_Base.exe --sandbox --daemon
```

实测：开发树 `purged 32 -> 剩余 0`；非沙盒根 `KRS/Service_Exchange`
`purged 6 -> 剩余 0`；打包环境 `purged 28 -> 剩余 0`。

回归（隔离 5 用例 x 3 轮）5/5、4/5、4/5，与改动前 4.4/5 持平，
未引入回退。

### 注意：测试脚本侧也要清
`tools/s4_regress_isolated.py` 的 `clear_exchange()` 曾是
`receipts/*.rcpt`，漏 `*.rcpt.done`，已补。**daemon 启动清场与脚本
清场是两道独立防线**，脚本清的是"本轮开跑前"，daemon 清的是"进程
启动前"，缺一道都会在反复测试里累积残留。

## 期五十八：投递白名单两闸 + qflow 的渐进披露本质（2026-11-15）

### 审阅结论一：问答流图视图是「渐进披露」，不是全量视图

实测同一轮 7+2 的 `qflow`（`S4_DUMP_QFLOW=1` 打印）：

```
step=0   chains=['CalculatorStart']                  links=0
step=32  chains=['CalculatorStart','CalcIntInit']     links=0
step=35  chains=[同上]                                links=1   ← 启发关系才出现
```

- `chains[]` 只含**已被投递并构建成功**的方案；
- `links[]`（启发关系边）要等子链构建完成后才有；
- 未投递的方案**完全不出现**，因此无法区分「没显示=没投递」与
  「没显示=没实现」。这是审阅时的真实歧义来源。

**补法**：`qflow` 响应新增 `catalog` 字段 = 白名单内全部方案 + 实时状态
（`posted` / `built` / `idle`）。前端把 `idle` 画成灰色 `[未投递]` 带，
`flow-draw.js` 补 `idle` 配色与「未投递」文案。

**注意**：`payload` 里的 `links` 键**恒定存在**（schema 固定），
判"有没有启发关系"要看 `links` 的**元素个数**，不能看键是否存在 ——
用 `'links' in repr(pay)` 判断会恒真，我第一次就踩了这个坑。

### 审阅结论二：任务下拉框原来没有任何筛选

`refreshTasks()` 把 `task.list` 的结果**原样**塞进 `<select>`。而
`ServiceSandboxTaskListFunction` 用 `DbgDictEach` 遍历整个 BSDM 字典，
全部条目都收进 `Items`。实测列出 12 个 `Math*` 方案，全部可投。

更反直觉的是：**`CalculatorStart` 可投却不在列表里** —— 它走
`DbgRoutes`（`sandbox.task.register`）路由注册，从不进 BSDM 字典。
所以旧实现同时存在「该过滤的没过滤」和「该显示的没显示」两个问题。

### 修复：两道闸

```
闸 1（基本要求）：键必须可达 —— BSDM 字典命中，或 DbgRoutes 命中。
                  BootstrapEmptyParentDictionaries 这类骨架占位条目
                  由 DbgDictEach 天然排除（它只走 SMIMD 与 BEPD 下
                  实际存在的键），无需额外判断。
闸 2（显式白名单）：即使满足闸 1，未在 allow_post.txt 列出的键一律拒绝。
```

配置：`KRS/Service_Exchange/allow_post.txt`，一行一个键，`#` 注释，
空行忽略，**文件缺失 = 一个都不允许（fail-closed）**。
覆盖方式：`QA_ALLOW_POST_FILE=<path>` 换文件；`QA_ALLOW_ALL_POST=1`
临时放开闸 2（闸 1 仍生效）。当前环境只写 `CalculatorStart`。

闸门同时作用于两个入口：

| 入口 | 位置 | 非白名单表现 |
|---|---|---|
| `sandbox.task.list` | 字典键 + 路由键合并时过滤 | 不出现在列表 |
| `sandbox.task.post` | `Nm` 解析后立即校验 | `code=3` + `[ALW] post-denied` |

**只加在 UI 侧是不够的** —— `tools/svc.py` 可以绕过前端直接 post，
所以校验必须落在后端 `ServiceSandboxTaskPostFunction`。

### 踩坑：C 字符串路径被 Python 转义吃掉

生成 `"..\..\KRS\..."` 的代码时，Python 侧 `"\\"` 落到文件里
变成单反斜杠，运行期日志直接暴露：

```
[ALW] allow-list missing: ....KRSService_Exchangeallow_post.txt
```

**判据：路径里出现 `....` 或 `KRSService` 这种粘连，就是反斜杠丢了。**
可靠写法是用 `chr(92)` 拼，或在写完后 `sed -n '<行>p' | cat -A` 验证。

### 验证配方

```bash
# 列表只剩白名单
python tools/svc.py sandbox.task.list '{}'   # -> 仅 CalculatorStart
# 非白名单键被拒
python tools/svc.py sandbox.task.post '{"name":"MathUIntAdd","count":1}'
grep post-denied daemon_err.log               # -> [ALW] post-denied key=MathUIntAdd
# 白名单键正常
python tools/svc.py sandbox.task.post '{"name":"CalculatorStart","count":1}'
```

`S4_DUMP_QFLOW=1` 会打印 `[QF] step=… chains=… links=… catalog=…`，
可直接观察链与目录演进。

## 期五十九：多用例时序抖动的逐层收敛（2026-11-15）

### 现象
同一 daemon 连跑 5 个算例，波动 2/5~5/5；隔离（每用例重启）稳定 5/5。
失败形态有两种：结果是 `0x72xxxxxx` 类包字节垃圾值，或 `no-result`。

### 诊断盲区（先修这个，否则一切排查都白做）
`restart_daemon()` 会清空 daemon 日志，**下一个用例一开跑就把失败现场覆盖掉**。
结果脚本已加归档：失败时 taskkill → 拷 `daemon_err/out/crash.log` +
`forms/receipts` 到 `logs/fail-<case>/`。
注意 daemon 持有日志句柄，**必须先停进程再拷**，否则 `PermissionError`。

### 关键指纹：[POSTK] 与 [PEND]
`QA_DIAG=1` 会改变时序，把竞争现象掩盖掉（实测同一批用例 DIAG 5/5、
非 DIAG 3/5）。所以这两个指纹**必须常开**，且天然低量（每用例 6~12 行）：

```
[POSTK] key=CalcIntInit ret=1 addr=0 poster=41
[PEND] before=<投递前 Pending 链>  posting=<本次键>
[PEND] after=0:CalcIntInit@259 for=CalcIntInit
```

判读：
- `ret=1` 但该键后续没有 `[SCOPE] build key=`：**投递成功但从未构建**；
- `[PEND] after` 五次投递都显示 `0:<本次键>@259`：**五次共用槽 0**；
- 这两个合起来 = 占位槽被反复复用/覆盖，前一个键的占位在捕获前就没了。

### 已修复（有代码依据，非试错）
1. **投递者地址必须快照一次**。`CalcPostKeyedTaskFn` 原来三处各自调
   `PDZDiagLastAllotNode()`，而它返回的是 AllotPD 每派单即覆盖的**单一
   全局** `PDZLastActiveNode`。在 `BootstrapPostInspireQuestion` 往返后
   再读，拿到的是**别的节点**，于是 `BsSplicePosterPlaceholderGuarded`
   接错前驱，该任务 ante 永远不满足。改为入口 `const unsigned int
   PosterAddr = PDZDiagLastAllotNode();`，后续全用快照。
   **判据：同一个函数里对"当前派单节点"读两次以上，就是错的。**
2. **投递+接线串行化**。三个兄弟 `CalcPostKeyedTask` 是 `TraUntractable`，
   分配器可并发派单；B 抢先复用刚释放的槽会覆盖 A 的占位。整段纳入
   `QuestionFlowMapMutex`（递归锁，`BootstrapPostInspireQuestion` 内部
   已持，嵌套安全）。
3. **槽归属登记 `SvcPostSlotOwner`**：槽复用无法回避，改为记录「槽→键」。
   同一槽仍被不同活键占用时拒绝本次投递、让节点下轮重试，而不是静默
   丢任务；登记项在槽不再持有该键占位时自动清除，防止合法复用被永久
   拒绝而死锁。
4. **僵尸占位回收按节点复查**。`SandboxZombiePlaceholderReap` 的链级门控
   （`DbgPendingRouteHit`/`DbgPendingDictHit`）每次只采样一次，兄弟竞争时
   链可能瞬时看起来已排空，于是把**仍可服务**的占位直接翻成 `QN_Processed`
   —— 这就是「投递成功但从未 build」。现在剔除前逐节点重新确认键是否
   仍可捕获（路由或字典命中即放行）。

### 结果
失败形态从「任务被吞、A 侧恒为垃圾值」收敛为「个别用例偶发无结果」。
单轮可 5/5，连跑仍在 3/5~4/5 波动。**根因确认是占位槽复用**，不是捕获
链逻辑，也不是脚本层。

### 下一轮方向
`[PEND] after` 已经证明五次投递共用槽 0。要让占位不复用同一槽，需在
`ExpandQFMImpl` 的空洞复用段（`LazyNumber>0` 分支）跳过「仍被
Pending|Inspire 占位持有」的槽 —— 本次尝试过按 `NullElementSetTest` 之后
再读原始槽状态，但该槽在那一刻确实读作空元素，判断不成立。正确做法应
改在**分配侧记录**：占位分配后把地址登记进 `SvcPostSlotOwner`，
`ExpandQFMImpl` 分配前先查该表，命中即跳过（表在占位被消费时清项）。

## 期六十：空槽保留钩子——把「别复用这个槽」交给分配器执行（2026-11-15）

### 为什么上一轮的方案不成立
期五十九曾计划「在 `ExpandQFMImpl` 空洞复用段读原始槽状态，若还是
Pending|Inspire 就跳过」。实测**判断不成立**：占位槽在那一刻确实读作
空元素（`NullElementSetTest` 为真），拿不到任何可判据的状态。

### 正确做法：分配侧登记 + 可注入钩子
把「这个槽不能用」的决策从**扫描侧**挪到**登记侧**：

```
Service 侧：SvcPostSlotOwner  (槽地址 -> 任务键)
            SvcPostSlotReserve(Addr) -> bool
Polling 侧：QuestionFlowSlotReserveHookSet(Fn)
            ExpandQFMImpl 扫到空洞时, Fn(HoleAddr) 为真就 continue
```

要点：

1. **自愈，不能永久保留**。`SvcPostSlotReserve` 返回真之前必须确认「该
   槽仍挂着**同键**的 Pending|Inspire 占位」（走一遍 Pending 链比对
   `MapInformation`）。键已不在链上（被消费了）就 `erase` 登记项并返回
   假 —— 否则槽会被永久占住，分配器只能不断扩尾或直接饿死。
2. **跨轮次清表**。`inspire.start` 注册钩子时 `SvcPostSlotOwner.clear()`，
   否则上一轮残留的登记会误保留新轮的槽。
3. **前向声明必须在文件作用域**。`SvcPostSlotReserve` 定义在文件靠后，
   在 `inspire.start` 里使用时把 `static bool ... (unsigned int);` 写在
   **块内**会报 `C2267 具有块范围的静态函数非法`。要提到命名空间作用域。

### 效果（5 用例连跑）
| 版本 | 三轮结果 |
|---|---|
| 期五十九末 | 3/5、4/5、3/5 |
| 期六十（保留钩子） | **5/5、5/5、3/5** |

单轮已能稳定 5/5，波动频次明显下降。打包环境（W4.70）同轮为 2/5，
说明抖动尚未根除，但失败形态已从「任务被吞、A 侧恒为垃圾值」收敛为
个别用例偶发。

### 剩余方向
失败现场（`logs/fail-8-3`）显示 `CalcIntInitB` 已有 `[POSTK] ret=1`、
占位也在链上，但没有对应的 `[SCOPE] build`。即**捕获后的构建环节**
仍有丢失路径 —— 下一步应在 `BootstrapBuildKeyedSolution` /
`DbgCatchScanCore` 侧加「捕获命中但构建未发起」的指纹。

## 期六十一：抖动根因收口——泄漏占位与信号量泄漏（2026-11-15）

### 结果
开发树 5 用例连跑 **5/5、5/5、5/5**（此前 3/5~4/5 波动）。打包环境 4/5。

### 决定性指纹：[CATCH] skip
期六十结束时只知道「投递成功但没 build」是黑盒。加常开指纹后一眼看穿：

```
[CATCH] skip a=6 raw=0x101 key=CalculatorStart
```

**`0x101` = `Processed|Inspire`** —— 该占位**已被捕获消费过**，但
`RemoveNode` 没把它从 Pending 链摘掉。这个残留节点：
- 长期占着槽位，让后续兄弟投递拿不到干净槽；
- 让槽归属判定失真（`SvcPostSlotReserve` 看到"还挂着同键占位"就保留）。

**修复**：捕获扫描遇到 `(raw & 0x107) == 0x101` 时主动
`RemoveQuestionFlowMapNodeFunction` 摘除，打 `[CATCH] reap a=N ok=N`。
普通 Pending（`0x102`/`0x2`）是图1入口节点，**必须保持不动** ——
这是 `0x101` 与 `0x102` 必须区分的关键。

### 第二个泄漏：信号量键为空
```
[SEM] acquire key=CalcIntInit     ← 正常
[SEM] release key=                ← 键为空！
```
`acquire` 用真实键名，链尾 `BootstrapSemRelease` 却拿到空键，
`BsSemKeyOf` 返回空串 → 表里查不到 → `Count` 永远留在 1。

后果：该任务键此后**每轮都被 `[SEM] bk-skip busy` 跳过，永不构建**。
看门狗默认 180s，而单个调试用例只跑几十秒，**永远等不到自愈** ——
这就是「隔离跑能过、连跑就丢」的时序本质。

**修复**：`BsSemWatchdogMs` 改为 `BsSemWatchdog()`，支持
`QA_SEM_WATCHDOG_MS` 覆盖（生产默认仍 180s 不变）。

### 排查方法论（本轮最值钱的）
**不要满足于「没有 build」这种否定式证据**。要加**肯定式指纹**，直接
打印「谁在什么状态被跳过」：

| 指纹 | 含义 |
|---|---|
| `[POSTK] key=.. ret=1 addr=..` | 投递成功 |
| `[CATCH] skip a=.. raw=.. key=..` | 捕获扫描跳过它，**raw 说明原因** |
| `[CATCH] busy a=.. key=..` | 在飞门控拦下它 |
| `[SEM] acquire/release key=..` | 信号量配对；release 键为空即泄漏 |
| `[SCOPE] build key=..` | 真正进入构建 |

把这五条按时间排开，链路在哪一步断的一目了然，不必再猜。

**raw 状态判据（务必牢记）**：
- `0x103` = `Pending|Inspire` → 合法投递占位，**可捕获**
- `0x101` = `Processed|Inspire` → 已消费残留，**应摘除**
- `0x102`/`0x2` = 普通 `Pending` → 图1入口，**不可动**

### 残留
打包环境 4/5（`6*4` 无结果），形态已不同于此前。下一轮按上表继续
对齐时间线即可。

## 期六十二：打包环境专项排查——两个直觉性修复都被实证否定（2026-11-16）

### 当前基线（本轮末）
开发树 5 用例连跑 **5/5、5/5、5/5**；打包环境 **5/5、5/5、3/5、4/5**。

### 先修工具：打包环境失败现场归档
`tools/s4_regress_pkg.py` 原本**没有** `_archive_logs`，所以打包失败时
`logs/` 是空的，根本无从定位。补上后（同 isolated 版：先 `taskkill`
再拷 `daemon_err/out/crash.log` + `forms/receipts` 到
`logs/pkg-fail-<case>/`）才拿到本案证据。

**注意**：`git revert` 会把同提交里的工具改动一起回退。本轮
`git revert 8877956` 就顺手删掉了 pkg 的归档函数，必须单独补回。

### 打包环境与开发树的唯一数据差异
```
Calc_Service_KRS: dev=85 文件  pkg=131 文件（多 45 个 3408010~3408054 归档对象）
```
用开发树版本替换包内目录后测试，**改善不明显**（4/5），说明这批多出
的归档对象不是主因。已还原包内原状（备份在 `.prew61`）。

### 两个被实证否定的修复（不要再试）
| 尝试 | 做法 | 实测 |
|---|---|---|
| **槽保留加 TTL 宽限** | 登记值加 tick，`SvcPostSlotReserve` 与撞槽守卫都改成「窗口内看不见就当作尚未可见」 | 开发树从 5/5 退化到 **3/5**，已 revert |
| **投递期间禁用空洞复用** | 新增 `QuestionFlowNoHoleReuseSet`，post 期间 `ExpandQFMImpl` 跳过空洞扫描强制扩尾 | 开发树 **3/5**，已 revert |

**共同的错误假设**：以为「多次投递共用 `addr=0`」是 bug。实测
**共用槽 0 是正常现象** —— 占位被捕获后立即回收，槽 0 反复复用。
强行阻止复用反而让 QFM 单调增长、捕获链需要扫更多槽，时序更差。

**教训：看到「同一地址反复出现」要先确认它是缺陷还是设计意图，
再动手。** 这个判断浪费了两轮。

### 现有的可靠判读链（本轮验证有效）
```
[POSTK] key=.. ret=1 addr=.. poster=..     投递结果
[CATCH] skip a=.. raw=0x.. key=..          扫描跳过（raw 说明原因）
[CATCH] reap a=.. ok=..                    摘除泄漏占位
[SEM] acquire key=.. / release key=..      信号量配对
[SCOPE] build key=..                       真正进入构建
```

打包失败现场（`logs/pkg-fail-8%3`）：
```
builds: CalculatorStart CalcIntInit CalcIntInitB   ← 停在第二级
POSTK : CalcIntInit addr=0, CalcIntInitB addr=0, CalcCompute addr=0
SEM  : acquire CalcIntInit/CalcIntInitB 均正常 release
       CalcCompute 只有 POSTK，没有 acquire
```
即：`CalcCompute` **投递成功、占位在链上，但捕获链没认领它**，
而 `[CATCH]` 连一行都没有 —— 说明扫描根本没遍历到那个地址，
不是被跳过。

### 下一轮方向（已排除的方向不再走）
- 不要再改槽复用策略（两次实证否定）。
- 不要指望 TTL/宽限类时序微调（实证负收益）。
- 应查：`CalcCompute` 的占位地址是否真在 `PendingF..PendingE` 链上。
  因为 `[CATCH]` 一行都没有，优先怀疑**占位进了链但链头/链指针
  指向了别处**（`OrderAdd` 写入的 `PendingE` 与扫描的 `PendingF`
  不一致），而非扫描逻辑。可用 `SetQuestionNodeStateFunction` 之后
  立刻读 `PendingF/PendingE` 对比该地址验证。

## 期六十三：补齐脚本投递的重臂 + Common/Login 类型错配（2026-11-16）

### 基线
开发树 5/5、5/5、5/5；打包环境 5/5、4/5、4/5（此前 3/5~5/5 乱跳）。

### 根因一：脚本内投递缺重臂，占位静静躺在链上没人扫
`tools/svc.py` 的 `task.post` 在投递前**无条件** `SvcRearmDeployFresh`
重部署一个捕获实例；而脚本内的 `CalcPostKeyedTask` **从来没有这一步**。

于是上一代捕获链排空后，脚本投递的占位就躺在 Pending 链上无人扫描：
```
[POSTK] key=CalcCompute ret=1 addr=0     ← 投递成功
（[CATCH] 一行都没有）                    ← 扫描根本没跑
（无 [SEM] acquire）                      ← 从未交给构建
```
**这是「投递成功但没 build」最直接的原因**。是否恰好还有存活代，决定
了成功与否 —— 这就是同一 exe 在开发树和打包环境表现不同的来源。

修复：`CalcPostKeyedTaskFn` 在 splice 之后补上同样的重臂，条件与
`task.post` 一致（routes 存在 + route-0 有可用 SLM + ACM 就绪），
失败不影响投递结果，只留 `[POSTK] key=.. rearm=N` 指纹。

### 根因二：CalcCompute 的输入槽类型错配（与期五十六同源）
```
CalculatorStart.pi: AOutS/BOutS/OpOutS  SuperIndex 917520/21/22  Login
CalcCompute.pi:     AInS/BInS/OpInS     SuperIndex 917520/21/22  Common  ← 错
```
同一组 SI，写入方是 `Login`，读取方却是 `Common`。`Common` 直接从 EES
读该 SI 位置的原始内容（上一级算出的结构字节），只有 `Login` 才经环境
项拿到真正的值。

**后果极具误导性**：`OpInS` 读到垃圾 → `CalcCompute` 据此投递了一个
完全无关的键 `MathUIntInit`，而 `CalcCompute.lan` 里根本没有这个键。
一步带偏，后面 `CalcIntAdd/Sub/Mod` 自然永不触发。

**判据**：失败现场出现「`[POSTK] key=X` 但该键不在对应方案的 `.lan` 里」，
就是参数读到了垃圾 —— 直接查两侧 SI 的类型（Login vs Common）是否一致。

### 本轮新增的判读工具
`[CHAIN]`（`QA_DIAG_CHAIN` 门控）：打印 `PendingF/PendingE` 与整条链的
`addr:state/key`。这是回答「占位到底在不在链上」的**唯一直接证据**，
用来把「链连接问题」和「匹配问题」分开。

**注意**：这条指纹每次扫描都会遍历整条链，**不能常开** —— 实测常开
会把开发树从 5/5 打到 3/5，正是"诊断本身改变时序"的又一例。

### 教训
`Common` vs `Login` 这个坑已经踩过两次（期五十六 `InitSource`、
期六十三 `AInS/BInS/OpInS`）。**凡是一个 SI 同时出现在两个方案里，
两侧声明的类型必须一致**，否则读取侧拿到的必然是结构字节而非值。

## 期六十四：SI 类型批量审计 + 链自环导致的头尾不一致（2026-11-16）

### 一、把「同一 SI 两侧类型必须一致」做成可回归检查
新增 `tools/pi_si_type_audit.py`：扫全部 `.pi`（本轮 90 个文件、85 个
SuperIndex），找出「同一个 SuperIndex 被不同方案声明成 `Login`/`Common`
不同类型」的组合。期六十三是手工撞上的，这个脚本让它可批量发现。

审计结果（修复前）恰好两处，都是期六十三同型：
```
SI 917520: CalcCompute AInS / CalcIntInit InitSource /
           CalculatorStart AOutS 都是 Login，唯 MathUIntInit InitSource 是 Common
SI 917521: 同理（MathUIntInitB InitSourceB）
```
改 `Login` 后脚本报 `no Login/Common conflicts`。

**判据固化**：写入方是 `Login`，读取方写 `Common`，读取侧必然从 EES
拿到该 SI 位置的**结构字节**而非值。表现是「投递出一个 `.lan` 里根本
不存在的键」（如 `MathUIntInit`），或结果值落在 `0x72xxxxxx`（`"r..."`
ASCII）区间。

### 二、链自环：`F=UINT_MAX / E=<dead>` 的头尾不一致
`[CHAIN]` 抓到：
```
[CHAIN]F=4294967295 E=6 |
```
Pending 链头已清空，链尾却仍指向节点 6。**整条链不可遍历**，之后所有
投递占位都挂在走不到的链上 —— `[POSTK] ret=1`、`[CATCH]` 一行都没有、
无 `[SEM] acquire`，任务静默丢失。

根因：节点自身成环。`[PF0]` 早就记录过 `a=6 RmN=4294967295 RmL=6`
（Last 指向自己）。`RemoveNode` 是「FE 头等于本节点则设为 RmN」的对称
清理，于是 `PendingF=RmN=MAX` 而 `PendingE=RmL=6`（它自己的地址），
链尾留下已释放槽。

修复：摘链前把指向自身的 `Last/Next` 折叠成 `MAX`，两端同时清空。

### 三、`[CHAIN]` 的正确用法
`QA_DIAG_CHAIN=1` 时打印 `PendingF/PendingE` 与该链 `addr:state/key`。
它是回答「占位到底在不在链上」的唯一直接证据，用来区分：
- 链上没有该地址 → **链连接**问题（本轮这类）；
- 链上有但没被捕获 → **匹配/门控**问题（另查 `[CATCH]`）。

**必须门控**：每次扫描都遍历整条链，常开会把 5/5 打到 3/5。

### 当前状态与残留
开发树 4/5、3/5、5/5；打包环境 4/5。抖动仍在，失败形态已收敛为单个
用例。剩余失败值多为 `0x72xxxxxx`（结构字节），说明**仍有参数侧读到
结构而非值** —— 下一步应把审计脚本扩展到 `String` 类型同名冲突，以及
检查 `CalcResultForm` 一类下游方案对同一 SI 的声明。

### 期六十四补充：String 名审计的边界（重要）
把审计脚本从 SuperIndex 扩展到 String 名后，`--str` 一开就报 **88 个
混合声明**，绝大多数是**设计如此**：同一个字面名在不同方案里角色不同，
例如 `BCR` 在 `BootstrapInspireInitialize` 是 Login 参数、在
`MathXxx` 系列里是 Login、在 `BootstrapInspireCleanupA` / `DbgInspireLoop`
里是 Common 常量。

**结论：String 名混合不能当硬判据**，只能 `--str` 手工看。默认只跑
SuperIndex 类型一致性（当前 0 冲突），这才是可行动的信号。

第三处真实错配（本轮修掉）：
```
CalcResultForm.pi: OperandResult String OperandResult Unlimited Common
其余 8 个写入方（CalcIntAdd/Sub/Mul/Div/DivBody/Mod/ModBody/Empty）
全部是 Login
```
读取方用 Common 就会从 EES 读到该位置的结构字节而非结果值 —— 正是
「结果表单拿到 `0x72xxxxxx`」的来源。

### 三处同型错配的完整清单（已全部修复）
| 位置 | 变量 | 错 | 对 |
|---|---|---|---|
| CalcIntInit / CalcIntInitB | InitSource | Common | Login |
| CalcCompute | AInS / BInS / OpInS | Common | Login |
| MathUIntInit / MathUIntInitB | InitSource / InitSourceB | Common | Login |
| CalcResultForm | OperandResult | Common | Login |

规律：**凡是「写入方在哪、读取方在哪」跨越两个方案的参数槽，读取方必须
与写入方同为 Login**。Common 只适合「键=值」的常量（如 `Engine`、
`BSDM`、`TagStrC` 这类在 `.pi` 里直接给出字面值的项）。

---

## 期六十五：投递键的「两个解法来源」与重臂时机（本轮两项实质修复）

这一期的两个根因都不是"时序玄学"，而是**同一份代码里存在两条互不相通
的路径**，以及**重臂排在会 fault 的代码之后**。都是确定性缺陷，只是被
并发遮蔽成"偶发"。

### 一、症状：偶发 no-result 或结果是结构字节

- `7+2` 得到 `1919250513`（`0x72657051` = `"Qper"`）、`8/3` 类结果得到
  `0x3932b827`；都落在 `0x72xxxxxx` / 任意 ASCII 段——是**结构字节被当成
  整数**。
- 也有 `no-result`：链停在中间某一级。

### 二、定位手法（关键：用「参数数量」当指纹）

`[SCOPE] build key=X params=N` 里的 `N` 是本次构建所用 SLM 的参数行数。
**同一个键在不同运行里给出不同的 N，就说明它被两个不同的 SLM 构建过**。

实证对比：
```
PASS: [SCOPE] build key=CalcCompute params=10   ← 与 CalcCompute.pi 的 10 行一致
FAIL: [SCOPE] build key=CalcCompute params=28   ← 根本不是这个方案的 SLM
```
再配一条 `[BSL] hit dsi=.. solsi=917545 fend=1 send=8`：`solsi` 就是 BSDM
字典里那份**旧归档解法**的对象号。于是一条完整的因果链就成立了：

```
任务键 CalcCompute
  ├─ 来源A: DbgRoutes 路由表（.lan/.pi 现场编译，10 参数，正确）
  └─ 来源B: BSDM 字典（残留同名旧归档 917545，28 参数，含 InitKeyS=MathUIntInit）
```
来源B 抢先应答 → 构建出错误的图 → 该图投递了 `MathUIntInit`
（`CalcCompute.lan` 里根本没有这个键）→ 后续 `CalcIntAdd/Sub/Mod` 永不触发。

**判据（很好用）**：失败现场出现「`[POSTK] key=X`，而 X 不在这条链对应
方案的 `.lan` 里」，就是**参数读到了垃圾或方案被换成了旧版本**，两个方向
都要查。

### 三、修复：路由表是权威来源，字典不得替它应答

```cpp
// ServiceEngine.cpp
static bool SvcRouteOwnsKey(Element& MI) { /* name in DbgRoutes? */ }

__declspec(noinline) bool SvcBSDMFindSLM(Element& Engine, Element& MI, Element& SLMOut)
{
    if (SvcRouteOwnsKey(MI)) return false;   // 路由键：字典闭嘴
    ...
}
```
理由：路由表是**本次现场编译**的产物，字典可能残留**任意历史版本**的同名
对象。两者同名时必须以现场编译为准。

**注意**：`sandbox.task.register` 注册的键只进路由表、不进字典，所以
「字典未命中」**不等于**「键不存在」——`CalcPostKeyedTask` 的
`CalcRouteFindKey` 回退必须保留。

### 四、症状：`ret=1` 之后完全没有 `rearm=` 行

这是本轮抓到的第二个确定性缺陷，也是"投放成功但静默丢失"的直接原因。

对比日志：
```
成功轮: [POSTK] key=CalcIntSub ret=1 addr=0 poster=19
        [POSTK] key=CalcIntSub rearm=1          ← 有
失败轮: [POSTK] key=CalcCompute ret=1 addr=10 poster=42
        （没有任何 rearm 行）                    ← 无
```
`rearm` 是**脚本内投递保证有活捕获代**的唯一手段。没有它，占位躺在挂起
链上，没有任何代在扫描。

### 五、根因：重臂排在会 fault 的代码之后

`[AMD] fn=Q_A::CalcPostKeyedTaskFn+0x0` 反复出现，说明**投递函数本体中途
取 SEH 级硬件异常**。原实现把重臂放在函数体**末尾**，于是：

```
投递成功(ret=1) → ... → 某处 AV → 被外层 __except 吞掉 → 函数提前返回
                                                    ↑ 末尾的重臂整段没执行
```

"投递体里会不会 fault"取决于共享状态，所以表现为**偶发**。

### 六、修复：重臂前置 + 独立 SEH 壳 + 只在无活代时做

```cpp
__declspec(noinline) static bool SvcPostRearmGuarded(Element& Eng, bool& Ok)
{
    __try {
        ...
        if (DbgCatchGenLive(Eng)) return false;   // 已有活代就不再堆
        return SvcRearmDeployFresh(Eng, Eng, *gSandboxStepACM, ..., Ok);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { Ok = false; return false; }
}
```
三处要点缺一不可：
1. **前置**——放在 `ret=1` 之后第一件事，先于任何会 fault 的逻辑；
2. **独立 SEH 壳**——避免外层 `__except` 把它一起吞掉；
3. **只在无活代时重臂**——每次投递都重臂会堆叠多个捕获代，它们争抢同一
   批共享语境项，**实测反而使 4/5、4/5 退化**。这一条是踩过的坑。

### 七、验证

- 开发树：5/5、5/5、4/5（改前 3/5~5/5 乱跳）
- 打包环境：5/5、4/5、5/5（改前同样乱跳）
- 关键：`8-3`、`8%3` 这两个**长期失败**的用例首次稳定通过

### 八、诊断步数与真实缺陷的区分（重要教训）

排查中发现 `no-result` 有一类根本**不是功能缺陷**：

```
[SLW] fn=... ms=16438 ...     ← 单次慢路径 16 秒
[QN] step=420                  ← 步数上限用完，链还没走完
```
`S4_STEPS` 默认 420，慢路径可达 12~16 秒/次。**先看步数是否跑满**，再看
功能。把步数提到 900 后，同一批用例从 4/5 变成 5/5。

**教训**：`no-result` 必须分两种——「步数耗尽」和「链真的停了」。判据是
日志末尾的 `[QN] step=N` 是否等于上限。

### 九、两个已尝试但无效的方向（不要再走）

| 尝试 | 做法 | 实测 |
|---|---|---|
| `CalcIntStr` 放宽到 4B | 以为 `TwoIntAdd` 写 4B 而 `CalcIntStr` 要 8B | 全变 0，**0/5**，已回退 |
| `CalcWaitItem` 叶子加 4B 形态校验 | 以为等到了结构字节 | 退化 3/5，已回退 |

特别是第一条说明：`OperandResult` 槽的**真实形态不是裸 4B int**，
`CalcIntStr` 现有的 `Size >= sizeof(long long)` 判断有其历史原因，
不能凭「Math 的 `IntSet` 只收 4B」就推断运行时形态。

### 当前状态

| 项 | 状态 |
|---|---|
| 路由键禁止字典回退 | ✅ |
| 重臂前置 + SEH 壳 + 活代门控 | ✅ |
| 开发树 / 打包环境 | 4~5/5，收敛为单用例偶发 |
| 残留 | 偶发 `0x72xxxxxx`（`"repV"` 等结构字节）仍存在 |

残留的下一步方向：`CalcResultForm` 的 `CalcWaitItem` 等待 `OperandResult`
时，写入方（`CalcIntAdd` 的 `TwoIntAdd` Range 槽）与读取方共享项的**发布
时机**是否早于读取——即需要用指纹确认「读到的那一刻槽里到底是什么形态」，
而不是继续猜类型。

---

## 期六十六：键名占位被当值参与运算（本轮找到的"垃圾值"真身）

这一期把长期残留的 `0x72xxxxxx` / 垃圾答案**彻底解释清楚**了。之前几轮
一直在猜"SI 类型错配"，实际是**一个占位值被当成了真实值**。

### 一、症状

`6*4 → -1369398822`、`8-3 → 1919250511` 这类值。换成十六进制就能看出
关键：`0x7265704F` = `"Oper"`，`0x72657056` = `"repV"`。

**任何落在 `0x20~0x7F` 区间的 4 字节"整数"，都极可能是字符串片段。**

### 二、定位手法（决定性的一步）

在算子入口打印**两侧操作数的尺寸**，这是整轮排查里最关键的一条指纹：

```
[OPND] mul a=6 b=1919250511 szA=4 szB=9
```

`a=6` 正确（4 字节），`b` 是 **9 字节**。而 `"OperandB"` + NUL 恰好 **9 字节**
（8 字符 + 1）。于是 `b` 的前 4 字节 `"Oper"` = `0x7265704F` 完全吻合。

**判据：操作数尺寸不等于生产者应写的尺寸，就是"读到了别的东西"，
不要再往下猜数据类型的语义。**

### 三、根因：Login 槽的"键即值"占位

`SeedSandboxLoginVarsInner`（ServiceEngine.cpp）在 Login 项值槽为空时，
按自指语义把**键名本身**回填为占位值：

```cpp
// 2) 项值为空→回填 .pi 字面量占位（键即值自指语义 …）
CopyElementFunction(KeyE, GetEleOrder(PutD, 2));   // Value = 键名
```

这是**有意设计**（让空项可被 Read 命中而不是抛 empty-get），但它带来一个
陷阱：**任何"槽非空即已发布"的判据都会把键名当成结果值**。

本轮链条：
```
OperandB 槽为空
  → SeedSandboxLoginVars 回填 "OperandB\0"（9 字节）
  → TwoIntMul 无形态校验，读前 4 字节 = 0x7265704F
  → 结果槽被写成这个值
  → 表单原样渲染 1919250511
```

### 四、修复：让算子"拒绝未就绪"，而不是"算出垃圾"

```cpp
// Math_Base.cpp
static bool IntOperandsReady(Element& Domain)
{
    // 两侧都必须是 4 字节非空 int，否则返回 false 表示"未就绪"
    ...
}
bool TwoIntMulFunction(Element& Domain, Element& Range)
{
    if (!IntOperandsReady(Domain)) return false;
    ...
}
```

原则：**把"静默算出垃圾"改成"明确报告未就绪"**。宁可让节点重试，也不要
把一个字符串片段当成答案交付出去。

### 五、配套指纹（低量，可常开）

| 指纹 | 含义 |
|---|---|
| `[OPND] not-ready szA=.. szB=..` | 算子因形态不符退让，列出真实尺寸对 |
| `[WAIT] leaf/int sz=..` | 结果等待器接受了 4 字节数值 |
| `[WAIT] leaf/late-any sz=..` | 超时兜底接受了非数值形态 |

这三条把"结果不对"拆成"谁没发布 / 谁提前接受 / 谁兜底"，每轮至多几行。

### 六、验证与残留

- 开发树 4/5、5/5、5/5；打包环境 5/5、5/5、5/5
- 守卫**确实会被触发**（`[OPND] not-ready` 实证），不是表面通过

**残留**：仍偶发 `szB=9`，此时 `CalcIntInitB` 已构建（`[SCOPE] build key=
CalcIntInitB`）却没有把值写进 `OperandB`，`CalcResultForm` 于是渲染
`OperandResult` 的键名占位。也就是说**上游一次投递/捕获没完成**，而不是
本次算子的问题——`[OPND] not-ready` 现在会直接指认这一点，下一轮从这个
指纹往里查即可。

### 七、两个"看起来对但实测更差"的反例（已回退）

| 尝试 | 预期 | 实测 |
|---|---|---|
| `CalcWaitItem` 叶子只接受 4 字节（硬拒绝） | 挡住键名占位 | `step-fail` 崩溃，3/5 |
| `CalcWaitItem` 叶子优先数值、超时兜底 | 平滑降级 | 仍有 4/5，且 `[WAIT]` 根本不输出——说明失败路径压根没走叶子分支 |

第二条的教训很重要：**指纹没输出，本身就是信息** —— 它否定了"问题在叶子
等待分支"这个假设，省掉了继续在那条路上改的时间。

### 八、排查工具的修补

`s4_regress_*.py` 的失败归档标签把 `*` 和 `%` 当成合法字符（它们确实是
合法的用例名），但 Windows 文件名不允许，于是 `6*4` / `8%3` 失败时归档
直接抛 `OSError(22)`，**最需要证据的两个用例反而没有现场**。已改为只保留
`alnum + - +`。同时 `inspire-FAIL` 这条早退分支也补上了归档。

---

## 期六十七：值槽是「定长带后缀」布局 + 用对照实验否认自己的修复

这一期把上一轮的残留追到底，得到一个**改变判据**的结论，同时留下一个
方法论教训。

### 一、值槽不是裸 int，而是定长布局 `[4字节值][后缀]`

`[REND]` 指纹（打在 `CalcIntStr` 入口）直接把渲染器收到的东西打出来：

```
通过轮: [REND] int sz=14 b=02000000 616E64526573756C7400
失败轮: [REND] int sz=14 b=4F706572 616E64526573756C7400
```

两条都是 **14 字节**，后 10 字节完全相同（`andResult\0`）。唯一差别是
前 4 字节：通过轮是 `02000000`（值=2），失败轮是 `"Oper"`。

`"OperandResult"` = 13 字符 + NUL = **14 字节**。也就是说：**键名的长度
恰好等于值槽长度**，所以 `SeedSandboxLoginVars` 用键名覆盖占位时，
`Size == 14` 的形态检查**永远看不出差别**。

**结论：对这类槽，不能靠 Size 判"是不是占位"。** 这解释了为什么前几轮
"要求 4 字节"的判据全都无效——真值本来就不是 4 字节。

### 二、可靠的判据：前 4 字节是否为可打印 ASCII

```
[OPND] not-ready szA=4 szB=9        ← b 侧是 "OperandB\0"（9字节）
[REND] int sz=14 b=4F706572...      ← 14字节，前缀 "Oper"
```

一个真有 0x7265704F（约 19 亿）量级的整数，在这个流水线里不存在；而
`"Oper"` 全部落在 `0x20~0x7F`。所以：

> **4 字节全部可打印 ASCII ⇒ 是键名占位，不是值。**

这条判据不依赖长度，能穿过"长度恰好相同"的陷阱。

### 三、`[SEED]` 指纹确认了占位的唯一来源

```
[SEED] placeholder key=OperandA     sz=9
[SEED] placeholder key=OperandB     sz=9
[SEED] placeholder key=OperandResult sz=14
```

`SeedSandboxLoginVarsInner` 在 Login 项值槽**读到为空**时回填键名。它只在
两个时机跑（`sandbox.inspire.start` 部署、`task.register` 登记），属于
初始播种——**失败意味着值槽在那一刻被读成了空**，而不是后续被改写。

### 四、本轮最重要的方法论：**对照实验否认自己的修复**

在 `ConstantLoginUInt` 外面加了 SEH 壳之后，开发树连续 **9 轮 5/5**。
看起来"修好了"。但我注意到一个矛盾：`[CLU] seh` 和 `[AMD]` 的计数
都是 **0** —— 也就是说外壳一次都没被触发过。

于是做了对照实验：`git checkout HEAD~1 -- ServiceEngine.cpp` 回到**没有
SEH 壳**的版本重新构建，跑同样 6 轮：

```
CTRL-R1..R6: 全部 5/5
```

**结论：SEH 壳不是分水岭，我的"修复"解释不成立。** 这 9 轮通过是别的
原因（多轮运行之间的热态差异），不是这个改动。

如果没做这个对照，我会把一个无关改动当成根因写进文档，下一轮排查会
从错误的前提出发。

**做法固化为流程**：
1. 加完修复，先看**修复自身的指纹有没有触发**（`[CLU] seh` / `[OPND] not-ready`）。
2. 计数为 0 ⇒ 这个修复没参与成功路径，**不能认作根因**。
3. 想认因果，必须回到改动前复现失败；复现不了就是没证到。

### 五、当前状态

| 项 | 状态 |
|---|---|
| 值槽定长布局的判据 | ✅ 已确定（看前缀可打印性，不看长度） |
| 占位来源 | ✅ `SeedSandboxLoginVars` 唯一 |
| 算子拒绝错误形态操作数 | ✅ `IntOperandsReady`（真实生效，有 `[OPND] not-ready` 实证） |
| `ConstantLoginUInt` SEH 壳 | ⚠️ 保留为防御加固，**不是本轮抖动的根因**（对照实验否认） |
| 开发树 / 打包环境 | 各连续 3~9 轮 5/5 |
| 残留 | 偶发仍可能出现；一旦出现，`[OPND] not-ready szB=9` 会立即指认 |

### 六、仍在的两个疑点（下一轮的起点）

1. **值槽为何会被读成空**，触发 `SeedSandboxLoginVars` 回填？时序上
   `[SEED]` 只在启动期出现，但失败轮里 `OperandB` 从头到尾没变成真值，
   说明 `CalcIntInitB` 那条链**没有执行到 CopyElement 节点**。应该按
   `[SEM] acquire/release key=CalcIntInitB` 与 `[REND]` 的先后关系判定是
   链路没跑完，还是跑了但写到了别处。
2. `CalcIntInitB` 在失败轮里从 acquire 到 release 跨越了近 400 行日志，
   而 `[REND]` 发生在 release 之前。**结果表单在生产者完成前就渲染了**，
   这是等待条件的问题，不是类型问题。

### 期六十七补充：判据从 Size 改为「前4字节可打印性」

上一节确定了值槽是定长布局，这一节给出**唯一有效的判据**并说明为什么
之前的全部失效。

**失效判据（都试过，都不行）**

| 判据 | 失效原因 |
|---|---|
| `Size == 4` | 值槽根本就是 14 字节，真值也是 14 字节 |
| `Size == sizeof(int)`（叶子等待） | 同上，且会导致永不满足 → 30 秒超时 |
| 「非空即已发布」 | 键名占位也是非空 |

**有效判据**

```cpp
static bool IntOperandIsValue(Element& E)
{
    if (E.KeySpace == nullptr || E.Size < sizeof(int)) return false;
    for (unsigned int i = 0; i < sizeof(int); i++) {
        unsigned char c = (unsigned char)E.KeySpace[i];
        if (c >= 0x20 && c < 0x7F) return false;   // 键名占位
    }
    return true;
}
```

理由：键名占位的前 4 字节必然可打印（`"Oper"`），而一个真有
`0x7265704F ≈ 19 亿` 的整数在这个流水线里不存在。

### 关键教训：`return false` 不是「重试」

排查中发现一个反直觉的行为：

```
[OPND] not-ready szA=4 szB=9        ← 算子退让
[SEM] acquire key=CalcResultForm    ← 紧接着就走到结果表单
（CalcIntAdd 再没有任何 [SCOPE]、没有重试）
```

**轮询驱动把「返回 false」理解为「本节点已完成但没发布」**，链继续往前
走，算子再也不执行。所以：

> 想让算子等生产者，必须**阻塞等待**或返回一个明确的「未完成」状态，
> 单纯 `return false` 等于放弃。

这条推翻了我上一轮「宁可让节点重试」的想法 —— 在 Q_A 的轮询语义下，
那等于直接跳过。

### 验证与边界（如实）

| 项 | 数据 |
|---|---|
| 开发树 | 连续 10 轮 5/5 |
| 打包环境 | 连续 4 轮 5/5 |
| `[OPND] not-ready` 触发 | **0 次** |

必须强调：**守卫在这 14 轮里一次都没触发**，所以「守卫修好了抖动」尚未
被证明 —— 只证明了当前稳定。上一期的 SEH 壳也是同样情形（连续 9 轮通过
但指纹 0 次，对照实验证明它不是分水岭）。

**判定因果关系的最低要求**：指纹有触发 + 回退后能复现失败。两者缺一，
都只能说「当前稳定」，不能说「已修复」。

### 两种失败形态要分开

这轮现场显示了两种完全不同的失败，混在一起会造成误判：

| 形态 | 现场 | 含义 |
|---|---|---|
| `no-result` | `CalcResultForm` 从未 `[SCOPE] build` | 链在更早处断了 |
| 垃圾值 | `[OPND] not-ready szB=9` + `[REND] "Oper"` | 算子/等待读到占位 |

后者已在上轮定位；前者（`logs/fail-8_3`）现场里 `CalcResultForm` 根本没
构建，是另一条路径，尚未定位。

### 一个仍然成立的疑点

`pkg-fail-7+2` 现场：`CalcIntInitB` 从 `[SEM] acquire`（849 行）到
`[SEM] release`（1310 行）跨了 **460 行**，而 `[REND]` 在 1305 行 ——
**结果表单在生产完成前就渲染了**。这说明算子与初始化之间缺少同步点：
`CalculatorStart` 只是「投递」三个任务，`CalcCompute` 只「投递」算子，
投递不等待完成。所以算子完全可能抢在 `CalcIntInitB` 写完 `OperandB` 之前
执行。这是结构性的，不是概率问题。

---

## 期六十八：SEH 壳掩盖失败 / 用「指纹触发」证明因果

这一期终于把因果证据补齐了，也纠正了上一期一个**方向性错误**。

### 一、上一期的 SEH 壳是错的（虽然它"看起来"让测试变好了）

`ConstantLoginUInt` 加 SEH 壳后确实不再崩、连续 9 轮 5/5。但实际发生的是：

```
901   [OPND] not-ready szB=9        ← OperandB 还是键名占位
933   [CLU] seh code=0xC0000005     ← 发布节点 AV，被我的外壳吞掉
940   [MAP] WaitItem enter
1306  [REND] "Oper"                 ← 结果表单渲染占位
1311  [SEM] release key=CalcIntInitB ← 初始化这时才完成（晚了 410 行）
```

**SEH 把"崩溃"换成了"静默带着垃圾值继续"**。崩溃至少能被看见；静默
继续会让错误一路流到最终答案。这是纯粹的负收益改动方向。

> **教训：吞异常前先问「这个异常本来要阻止什么」。**
> 如果它阻止的是"发布一个值"，那么吞掉它就等于允许发布空值。

### 二、正确的做法：把 AV 前移成明确失败

现场坏形态写得很清楚：

```
[CLU] malformed n=4 ctxsz=2 keysz=13 valsz=4
```

`ctxsz=2` —— `ContextSI` 只有 **2 字节**，不可能是合法 SuperIndex。拿它
去遍历 EES searcher 必然 fault。所以在碰 EES **之前**校验：

```cpp
if (GetEleOrderSize(Domain) < 4 ||
    GetEleOrder(Domain, 0).KeySpace == nullptr ||
    GetEleOrder(Domain, 0).Size != sizeof(unsigned int) ||   // ← 关键
    GetEleOrder(Domain, 1).KeySpace == nullptr ||
    GetEleOrder(Domain, 1).Size == 0 ||
    GetEleOrder(Domain, 2).Size != sizeof(unsigned int)) {
    fprintf(stderr, "[CLU] malformed n=%u ctxsz=%u keysz=%u valsz=%u", ...);
    return false;
}
```

坏 Domain 立刻变成一行可归因的日志，而不是一个吞掉的 AV。

### 三、**这次终于证明了因果**

上一期我说过「指纹 0 触发就不能认因果」。这一期做到了：

| 环境 | 通过率 | `[CLU] malformed` | `[CLU] seh` |
|---|---|---|---|
| 开发树 ×4 | 5/5 ×4 | **2 次** | **0 次** |
| 打包环境 ×4 | 5/5 ×4 | **2 次** | **0 次** |

**坏 Domain 真实存在（触发 2 次），被拦在校验处（seh 0 次），且测试全过。**

### 三补：后续复现推翻了「已修好」的结论（重要）

紧接着的又一次回归（`logs/fail-6_4`，`6*4 → 1919250511`）写得更完整：

```
797   [CLU] malformed n=4 ctxsz=2 keysz=13 valsz=4   ← 校验确实拦下了
859   [POSTK] key=CalcIntMul ret=1 addr=0
890   [SCOPE] build key=CalcIntMul
897   [OPND] not-ready szB=9        ← OperandB 仍是占位
1285  [REND] "Oper"
1290  [SEM] release key=CalcIntInitB  ← 初始化晚 400 行才完成
```

结论要修正：**`[CLU] malformed` 是一个真实的失败点，但不是唯一原因。**
真正让 `OperandB` 保持占位的是**初始化链在算子之后才跑完**（897 行 vs
1290 行）。`ctxsz=2` 只是让它更容易发生。

所以：**校验让失败变得可归因（这是真收益），但没有消除失败。**
凡是"某轮通过、某轮不通过"的现象，都必须先怀疑**顺序/同步**，而不是
某个单点的形态错误——形态错误是确定性的，不会时好时坏。

### 四、这一期最该带走的流程

每次修改后，先回答三个问题，缺一个就不算完成：

1. **我的改动有没有触发过？**（看它自己的指纹计数）
2. **关掉改动能不能复现失败？**（对照实验）
3. **失败形态和我的解释吻合吗？**（现场数据对得上）

三条里最容易漏的是第 1 条。上一期 SEH 壳就是漏了它，导致把一个
"看起来有效"的错误方向写进了文档。

### 五、结构性问题（仍未解决，但已定性）

`pkg-fail-7+2` 现场揭示了一个**结构性**而非概率性的问题：

```
864   投递 CalcIntAdd
868   [SEM] acquire key=CalcIntAdd
895   [SCOPE] build key=CalcIntAdd
901   [OPND] not-ready szB=9          ← 算子执行时 OperandB 还是占位
1311  [SEM] release key=CalcIntInitB  ← 初始化晚 410 行才完成
```

`CalculatorStart` 只是**投递**三个任务（Init / InitB / Compute），
`CalcCompute` 也只是**投递**算子。**投递不等待完成**，所以：

> 算子完全可能抢在 `CalcIntInitB` 写完 `OperandB` 之前执行。

这是流水线缺少同步点导致的，属于设计层面。当前靠"时间差恰好够"通过，
一旦机器变慢或负载变高就会失败。**真正的修法是让算子显式等待其输入
项就绪**，而不是依赖投递顺序。

---

## 期七十：包内 KRS 沙盒崩溃的排查进展（未完全解决，记录已排除项）

### 症状

前端脚本调试（`webapp/app/data/sandbox/script`）用**包内 KRS** 时：

```
service.ping    ok=True   0.2s
inspire.start   ok=True   3.5s  code=1
task.register   14/14 ok
task.post       ok=False  None   ← 请求留在 requests/ 无响应
step            FAIL
```

daemon 崩溃，`daemon_err.log` 结尾：

```
[RAP] s2 ks=0000000000000000 sz=0     ← DbgRoutes 槽读到空 KeySpace
[GV] av=addr=0000000000000000
[FATAL] code=0xC0000005
```

崩溃地址换算（`[AMD] off=` 反推运行时基址）：`RVA 0x8CF20`，落在
`CalcPostKeyedTaskFn`（`0x8b9f0`~`0x8e220`）区间内，偏移 `+0x1520`。

### 已确认的事实

| 条件 | 结果 |
|---|---|
| 开发树沙盒 KRS（`前端网页/app/data/sandbox/dbg/KRS`） | **post 成功**（value=6，240 轮 step 全通） |
| 包内 KRS（`dist/Q_A_Service_W4.73/KRS`） | **post 失败 + 崩溃** |
| 同一个 `Service_Base.exe` | 两侧相同（md5 一致） |

所以是**数据驱动**的崩溃，不是二进制差异。

### 已排除的因素（都实测过）

逐个替换、逐一验证，以下都**不是**原因：

- `KRS_Base`（124 vs 225 个对象）
- `Math_KRS`(2 vs 93)、`MathInit_KRS`(3 vs 142)、`Service_KRS`(9 vs 137)
- `Calc_Service_KRS`(36 vs 85)
- `Assist_KRS`(3 vs 99)、`Calc_KRS`、`Bootstrap_KRS`
- 4 个 Logic 库（包内有、开发树无）
- `Data/KRS_Solution` 里包内独有的 3 个 `Syllogism*` 方案
- 开发树独有的 6 个 `_` 前缀草稿方案
- `Service_Exchange_Test` 残留目录
- 注册键数量（只注册 6 个仍崩，排除"DgbRoutes 槽位不足"）
- `inspire.start` 的 `attach` 参数（0/1 都崩）
- 沙盒目录额外文件（`Bootstrap_Base.exe`、`Workshop_Basedll` 等）

**反向实验**：以开发树 KRS 为基线、把**全部 51 个 `_KRS` 库 + `Data`
都换成包内版本**，结果**仍然通过**。这与"纯包内 KRS 崩溃"直接矛盾，
说明剩余差异极隐蔽（逐库 `merged.txt` 的内容差异、或文件枚举顺序）。

### 已做的防御性修复

`DbgRoutesItemAppend` 加越界守卫：`Slot >= 表元素数` 时打印 `skip-oob`
直接返回，不再索引到空 `KeySpace` 后 AV。正常路径 `gN` 恒为 64、
`Slot` 恒 < 64，行为不变（开发环境回归 7+2、8-3 通过）。

同时加了 `[RAP] s3 slot=%u gN=%u ivN=%u` 指纹，实测两侧都是 64，
说明崩溃时**不是**简单越界——真实原因在这条路径的更深层
（`GetEleOrder(ISlot, k) |= GetEleOrder(MEnt, k)` 对空槽的 `|=`）。

### 下一步方向

1. 崩溃时 `IV` 视图与 `gDbgRoutesEl` 都是 64 元素，但 `ISlot.KeySpace`
   为 null——重点转向 **`|=` 语义**：`Element::operator&=` 直接搬运
   `KeySpace` 指针且把源置空，对 null 槽做 `GetEleOrder(ISlot,k) |= ...`
   会把指针写进空槽；若此时 `IV` 是 EES 的**视图**而非独立副本，写视图
   就会破坏 EES 结构。
2. 用 `QA_DIAG` 打开 `[CTXPUT]`/`[RL]` 观察 `DbgCtxPutItem` 写回前后
   EES 中 `DbgRoutes` 项的元素数变化。
3. 更彻底的做法：把 `DbgRoutes` 从"EES 里存一张 64 槽大表"改成
   "注册时只存名字→SLM 索引，槽位按需扩容"，避免大表视图别名问题。

---

## 期七十一：`allow_post.txt` —— 投递被全拒的真身（期七十悬案的结案）

### 症状

前端脚本调试：`ping`/`inspire.start`/`task.register` 全成功，唯独
`sandbox.task.post` 失败，`step` 随之失败。表现形式就是"卡在
`CalcIntInit` 的启发上"。

### 真根因

`sandbox.task.post` 有两道门控，第二道是**显式允许清单**，且
**fail-closed**：

```
路径：../KRS/Service_Exchange/allow_post.txt
       （可用 QA_ALLOW_POST_FILE 覆盖）
格式：一行一个 key，'#' 注释，空行忽略
缺失文件 == 一个都不允许           ← 关键
QA_ALLOW_ALL_POST=1 可临时放开第二道闸（第一道仍生效）
```

内容只有一行有效键：

```
CalculatorStart
```

而 `package-service.ps1` 把整个 `Service_Exchange` 当作"运行时残留"
排除，只重建空的 `requests/`、`responses/`。**于是任何包都缺这个文件，
包内投递必然全拒。**

### 为什么这个坑如此难抓

1. **表现完全不像权限问题**：前端只是"投递没反应"，看起来像链路/时序/
   数据问题，于是排查方向一路偏到 KRS 归档对象、SLM 内容、状态域上。
2. **开发环境永远正常**：开发沙盒里这个文件是存在的（早期手工建的），
   所以"同一 exe，开发能跑、包内不能跑"，容易归因成"数据差异"。
3. **daemon 无异常日志**：拒绝是正常业务返回，不是崩溃。而同期真的
   存在一个 `CalcPostKeyedTaskFn` 的 AV 噪音（见下），把注意力吸走。

### 定位手法（可复用）

**把前端流程用 `svc.py` 逐步复现，并逐段打印 ok**：

```
ping        ok=True
inspire     ok=True   code=1
register    14/14 ok
post        ok=False None     ← 二分点就在这里，不是崩在更早
```

然后**直接 grep 引擎源码里门的实现**，而不是继续猜数据：

```
grep -rn 'allow_post' --include=*.cpp Service_Base/
```

看到 `Missing file == allow nothing` 就结案了。

**通用教训**：当一个操作"静默失败且无异常日志"时，优先怀疑**显式
白名单/门控/开关**，并且去看**它的 fail 方向**（fail-open 还是
fail-closed）。fail-closed 的门 + 打包时被排除的配置文件 = 典型组合。

### 修复

- `package-service.ps1` 显式复制 `allow_post.txt`，找不到时
  `Write-Warning` 而不是静默放过；
- 仓库 `KRS/Service_Exchange/allow_post.txt` 落位作为权威来源。

### 验证

| 环境 | 结果 |
|---|---|
| 开发树 | 5/5、4/5（8-3 为已知残留） |
| 包内纯 KRS（W4.74） | **5/5**（此前 6*4 长期失败） |
| 前端投递全流程 | `post ok=True`，120 轮 step 全通 |

### 附带清理：那个 AV 噪音是假的

排查期间一直有个 `CalcPostKeyedTaskFn+0x14c0` 的 `0xC0000005`，
栈上挂着 `PollingDrivenNodeOccupyTestFunction`。当时怀疑
`gDbgRoutesEl` 被 `|=` 掏空（因为 `Element::operator&=` 是**移动**
语义，会把源置空）。

加 `[RAP] s4 before ks` / `s5 after ks` 实测：**前后指针相同**——
`GetEleOrder(MEnt, k)` 返回的是临时副本而非槽本体，所以 `|=` 不会
掏空全局表。假设证伪。

同理 `[RAP] s2 ks=0` 也不是异常：EES 侧那个槽本来就是空的，由
`|=` 填充。**我把一次正常的填充读成了一次故障**，白花了一轮。

这批探针已收敛为 `QA_DIAG` 门控，只保留「Slot 越界即 skip-oob」的
守卫常开。

### 一条方法论

**"同一份二进制、开发通过、打包失败"时，第一件事是 diff 两边的
「配置/门控文件」而不是数据文件。** 本期与期六十九（`repoRoot`
打包路径错位）是同一类错误的两次出现：都发生在"配置/路径"层，
但都被误判成"数据/逻辑"层。

---

## 期七十二：投递授权 = 已注册 OR 白名单；后继投递需按需注册

### 问题一：脚本调试投递全被拒

`SvcPostKeyAllowed` 只查 `allow_post.txt`，而该文件只有 `CalculatorStart`。
脚本调试投递的是 `_debug_draft` / 用户脚本名 → 一律拒绝。

**修复**：`register` 过即授权。register 必须先物化 SLM 才成功，调用方
已证明能构建该键；文件清单只需覆盖"未注册的 UI 捷径"。

```cpp
static bool SvcPostKeyAllowed(const std::string& Key)
{
    if (SvcAllowAllPost()) return true;
    if (SvcPostKeyRegistered(Key)) return true;   // ← 新增
    return SvcPostAllowList().count(Key) != 0;
}
```

### 问题二：系统调试只 post 不 register

后果是双重的：

1. **构建回退到旧归档**。实测 `[BSL] hit solsi=3407912` 得到 `params=48`、
   零个 `CalcPostKeyedTask`；而现场编译版是 `params=50` 且含 3 个投递节点。
   于是 CalculatorStart 建出的图**根本没有投递节点**，`[POSTK]` 从不出现，
   链在第一跳就停 —— 这就是"启发任务无法完成替换"。
2. **播种全缺**。`task.register` 除了写入路由表，还要做三件事：
   `.pi` 的 Common 字面量落地、Login 槽重播种、信号量 key/release 项建项。
   缺任一条，下游 `{ctxSI,name}` 查项抛异常、节点驻留 Tractable 反复重试。

**修复三处**：
- 前端 `taskPost` 先 `register` 再 `post`（register 幂等，失败不阻断）；
- 引擎 `SvcAutoRegisterRouteKey`：后继投递遇未注册键时从 `<stem>.lan/.pi`
  自行物化**并完成三项播种**，让链能接续；真缺失仍 `MISS -> stall`；
- post 路径改为 **route 优先于 dict**，避免旧归档抢占（此前只在 build
  路径做了 dict-veto，post 路径漏了）。

### 关键教训：只加路由条目是不够的

第一版自动注册只写了 `GetEleOrder(*gDbgRoutesEl, cnt) &= Ent`，结果
`[AUTO] route+ ` 打印了、`SCOPE build` 却是 0 —— 因为没播种，链压根没构建。
**复制一条注册路径时，必须把它顺带做的副作用一并复制**，否则得到的是
"看起来注册成功、实际什么也不会发生"。

### 验证与残留

已确证：
- `_debug_draft` 投递 ok（问题一已修）
- CalculatorStart 构建 `params=50`，`[POSTK] key=CalcIntInit ret=1`
- `[AUTO] route+` 对 CalculatorStart / CalcIntInit 均生效

**残留**：CalcIntInit 投递成功后仍未被捕获构建（`SCOPE=1`，`BCR` 只扫到
CalculatorStart）。下一步应查 `DbgCatchScanCore` 为何扫不到 addr=0 的新占位
——注意此时 `[POSTK] rearm=1` 已触发，怀疑占位已入链但捕获代扫描时序错过，
或占位链头被上一代残留占据。

### 期七十二补充：结案 —— 缺的是 EES 回写

期七十二末尾记为「残留」的「CalcIntInit 投递成功但未被捕获」，根因就是
自动注册本身少了一步：

```cpp
// 只写了进程级表（第一版，错的）
GetEleOrder(*gDbgRoutesEl, gDbgRoutesCount) &= Ent;
gDbgRoutesCount++;
```

`gDbgRoutesEl` 是**进程级**表，而**捕获链是从 EES 的 `"DbgRoutes" 语境项**
解析路由的**。少掉 `DbgRoutesItemAppend`（它内部经 `DbgCtxPutItem` 把整张
表写回 EES），就得到最迷惑的一种状态：

```
[AUTO] route+ key=CalcIntInit slot=3     ← 打印成功
[BCR] pending=0 mi=CalcIntInit?  ×343    ← 扫描到了
[BK] / [SCOPE] 全为 0                     ← 却永远不构建
```

**判据**：`[AUTO] route+` 有、`[BCR]` 也扫到了同名键、但 `[SCOPE] build`
为 0 —— 就是"表在内存里注册了、但捕获链看不见"。补回
`DbgRoutesItemAppend` 即通。

### 修复后的端到端结果（结案）

| 场景 | 修复前 | 修复后 |
|---|---|---|
| 脚本调试投递 `_debug_draft` | `post=False`（被白名单拒） | `post=True`，`SCOPE=1` |
| 系统调试投 `CalculatorStart` | 构建 `params=48`（旧归档、无投递节点），第一跳就停 | `params=50`，四个方案连续构建 |
| 系统调试端到端答案 | `NO RESULT` | **`RESULT = 9`** |
| 开发环境 5 算例 | 5/5 | 5/5 |
| 打包环境 5 算例 | 5/5 | 5/5 |

系统调试一轮内连续构建：
`CalculatorStart → CalcIntInit → CalcIntInitB → CalcCompute → CalcIntAdd`，
`[POSTK]`/`[AUTO]` 对 4 个键全部生效。

### 本系列（期七十一~七十二）的三条通用判据

1. **静默失败先怀疑 fail-closed 白名单**，并 grep 它的实现看缺文件时的
   默认方向（`allow_post.txt`：缺文件 = 一个都不让投）。
2. **「开发通过、打包失败」先 diff 配置/门控文件**，不是数据文件
   （`repoRoot` 路径、`allow_post.txt` 都是这一类）。
3. **复制一条注册/初始化路径时，必须连带复制它的副作用**
   （表条目 + `.pi` Common 播种 + Login 槽播种 + 信号量项 + EES 回写），
   否则会得到"日志显示成功、实际什么都不发生"的假象。

## 期七十四：启动与连通性——「杀不掉内核」和「没人验证连接」（2026-11-21）

### 症状

1. `start-all` 反复打印 `[stop-all] WARNING: could not kill pid ...` /
   `Service_Base.exe still running`，有时 `start-all` 起完页面照样 OFFLINE。
2. 前后端连接**从来没被验证过**：脚本只等 `data/server-port.txt` 出现就开浏览器。

### 定位手法

1. **先分清「杀不掉」还是「杀了又活」**：杀完立刻 `tasklist /FI "IMAGENAME eq Service_Base.exe"`
   连看 3 次、每次隔 1s。每次都换新 pid = **保活重生**，不是杀不掉。
   web 服务的 sandbox 保活每 ~10s 重新拉起 daemon，所以"杀一次 + 补扫一次"必然不够。
   旧脚本的补扫还带 `if ($serverSeen)` 门控——而"没认出 web 服务"正是漏扫的场景，
   门控把自己关了。
2. **`Stop-Process` 会静默失败**（detach / 跨会话 / suspended）。判定必须复查：
   `Get-Process -Id` 还在 → `taskkill /F /T` → 还在 → `Invoke-CimMethod Terminate`。
3. **别用 curl / Invoke-WebRequest 判后端**：它们吃 `HTTP(S)_PROXY` / 系统代理。
   本机 `localhost:7450` 的代理对 `/api/v1/*` 回
   `404 (backend NotFound), service rules for the path non-existent`，
   而 `netstat` 明明显示自己的 node 在听 3789 —— 一度误判成"后端坏了"。
   诊断用 `curl --noproxy '*'`，脚本用 `HttpWebRequest` + `Proxy = $null`。
4. **`/api/v1/*` 的载荷是 `{ok, data}` 两层**。读顶层 `body.mode` / `body.kernelAlive`
   永远读到空 → 判据全变成 false，看起来像"连不上"。

### 根因

- 「杀不掉」是**收敛判据错**：一次 kill + 一次条件补扫，敌不过 10s 周期的保活重生。
- 「没人验证连接」是**判据错**：端口文件只证明 server 写了文件，不证明：
  (a) 监听的是**我们的** server；(b) 这条路能走到内核。
  内核初始化 10-40s 期间 `/health` 一直 200（它只答"我在"），
  `/status` 的 `kernelAlive` 才是真话。

### 修复（已落码）

`tools/launch/`（唯一源头，打包按字节复制到 `scripts\`）：

| 文件 | 职责 |
| --- | --- |
| `qa-common.ps1` | 向上探测根目录；`Stop-QAProcess` 三级兜底+复查；`Stop-QAKernel` 连续 2s 无新增才收工；`Get-QAListeners`（netstat 解析 3789..3809）；`Invoke-QAHttpGet`（Proxy=$null）；`Get-QAData`（拆 `{ok,data}`）；`Test-QAConnection` |
| `stop-all.ps1` | 先 web 后内核；杀不干净 → 退出码 1 + 存活 pid 的 name/ppid/owner |
| `start-all.ps1` | stop-all 未 0 就中止 → 起内核 → 起 web → 等端口文件 → **verify-conn**，FAIL 中止且不开浏览器 |
| `verify-conn.ps1` | 独立闸门，退出码 0/1 |

`verify-conn` 四项判据（全过才算「连接成功」）：

1. `server-port.txt` 的端口真有监听；
2. `GET /api/v1/health` → 200 且 `data.ok`，且载荷是 JSON（别的程序的 404 会在此被拦）；
3. `GET /api/v1/status` → `data.mode == "service"`、`data.system` 含 `Q_A`
   （**身份校验**：同端口的外来进程也会回 200）、`data.kernelAlive == true`、
   `data.kernelReply == "pong"`；
4. `Service_Base.exe` 进程在。

### 验证配方

```bat
:: 开发树
start-all.cmd -NoBrowser      → 退出码 0，末行 verify-conn PASS
verify-conn.cmd               → 退出码 0，"PASS port=3789 mode=service kernelAlive=True ... ping=pong"
stop-all.cmd                  → 退出码 0
verify-conn.cmd --TimeoutSec 6→ 必须退出码 1（负向验证，证明闸门真的在拦）
:: 包内
cd dist\Q_A_Service_<Ver>
scripts\start-all.cmd -NoBrowser
:: 证明跑的是包内实例：/api/v1/status 的 data.kernelLink 必须指向包内 KRS\Service_Exchange
```

实测（W5.55）：开发树冷启动 PASS 0.2s；**紧接着再跑一次 start-all 也是 PASS、0 条警告**
（这正是旧脚本必然刷警告的场景）；stop-all 后 verify 正确 FAIL 且退出码 1；
包内 PASS 且 `kernelLink` 指向包内交换目录。

### 教训

1. **「杀不干净」先怀疑收敛判据，不是权限**：有周期重生的东西，必须要求
   「连续一段时间无新增」才能判定收敛。
2. **门控条件要用在"最该执行"的分支上**：旧脚本把补扫只在"认出了 server"时执行，
   恰好把最需要补扫的情况排除掉。
3. **「连接成功」必须有一次真实往返**，不是端口、不是进程、不是 `/health`。
   判据里还必须有**身份校验**（这端口上的是不是我们的服务）。
4. **本机代理会伪造后端故障**：任何脚本里的 HTTP 探测都要显式绕代理。

### 补：子窗口要跟着进程一起消失（2026-11-21）

`start-all` 用 `Start-Process powershell -NoExit -File start-kernel.ps1` 起子窗口，
`-NoExit` 让宿主**不随最后一条语句退出**：内核/服务进程已经死了，窗口却留在屏幕上，
只能靠 stop-all 清或手工关——这正是"启动脚本总在出问题"的观感来源之一。

- 去掉 `-NoExit` 即可：脚本最后一条语句就是宿主终点，进程一退窗口自动关闭。
- 代价是**错误信息跟着窗口一起没**。两个脚本因此都把
  「命令行 + 退出码」追加到 `webapp\app\data\kernel-run.log` / `server-run.log`；
  排障先看这两个文件，不要去等一个已经不存在的控制台。
- 验证手法：`Get-CimInstance Win32_Process -Filter "Name='powershell.exe'"` 里筛
  `CommandLine -match 'start-(kernel|web)\.ps1'` 统计宿主数；
  kill 掉 node → web 宿主数减 1；再 kill 掉 Service_Base → kernel 宿主数归 0。
  两个 log 里应各有一条 `exit code=…`。

## 期七十六：日志停在某条 served op 之后不再前进 —— 多个 daemon 抢同一队列（2026-11-21）

### 症状

```
service engine prepare: 1
served op=service.ping (total 1)
served op=service.ping (total 2)
served op=kbase.list  (total 3)
        ← 长时间没有下文，前端取不到数据
```

登录/初始化都正常，前三条 op 也都"服务完了"。

### 定位手法

1. **`served op=` 是在 `SvcRespond` 之后打印的**（ServiceDaemon.cpp）。日志停在这行
   之后，说明这条请求**已经答完**了，卡的是"下一条请求没人认领/被别的进程吃了"。
   ——这个判定把排查方向从"kbase.list 太慢"直接翻到"谁在抢队列"。
2. **第一件事：数 daemon 实例**。
   ```powershell
   Get-CimInstance Win32_Process -Filter "Name='Service_Base.exe'" |
     Select ProcessId,ParentProcessId,@{n='mb';e={[math]::Round($_.WorkingSetSize/1MB)}},CommandLine
   ```
   实测出现过 3 个（260MB / 332MB / 430MB）指向**同一个** `KRS\Service_Exchange`。
   交换目录是**串行认领**的：请求被"另一个正在内核初始化 / 正在跑大 op"的实例
   吃掉，这个实例的日志就断在那里。
3. **量一遍单实例下的真实耗时**，排除"接口本身慢"：冷启动后
   `kbase.list` 0.16s、紧接着 `service.ping` 0.16s；`/api/v1/kbases` 99~106ms。
   单实例干净得很 → 瓶颈就是重复实例。

### 根因

宿主侧 `service-exchange.js` 的 `ensureDaemon()` 已经有单实例判断，但它依赖
**powershell 进程枚举**：枚举降级、或 `spawn` 之后进程可见性滞后数秒，
都会漏判（源码注释自己也写着"误判没在跑会诱使重复拉起"）。
`spawnedAt < 10000` 那个锁只挡"自己刚拉起过"，挡不住别的拉起者。

### 修复

在 daemon 自己这一层做最后拦截——`ServiceDaemonMain` 一开始按**交换目录全路径**
创建命名互斥量：

```cpp
sprintf_s(MutexName, sizeof(MutexName), "Local\Q_A_Service_Base_%s%s",
          Sandbox ? "sandbox_" : "", ExchDir);   // 路径里的 \ : 换成 | ;
HANDLE InstMutex = CreateMutexA(nullptr, FALSE, MutexName);
if (GetLastError() == ERROR_ALREADY_EXISTS) { fprintf(stderr, "[INST] another daemon ..."); return 0; }
```

互斥量随进程退出由系统回收，不会残留。不同树（开发树 / 包内 / 两个沙盒）
交换目录不同 → 名字不同 → 照常共存。

### 验证

```bat
start-all.cmd -NoBrowser                     :: 起好一个
cd x64\Release && Service_Base.exe --daemon  :: 手工再起一个
:: 期望：进程数不变，daemon_err.log 出现
::   [INST] another daemon already owns …\KRS\Service_Exchange -- exit
```

包内同样验证通过（`…\W5.59\KRS\Service_Exchange`）。

### 教训

1. **`served op=` 是"已答完"的证据，不是"处理中"**：日志断在这行之后要去查
   **认领侧**，不要继续怀疑被点名的那条 op。
2. **串行队列的故障常常不是"慢"，而是"多了个消费者"**：多实例不会报错，
   只会让每个实例的日志各自停在不同地方，看起来像随机卡死。
3. **单实例必须由被保护的进程自己保证**：宿主侧靠进程枚举判断永远有时序窗口，
   命名互斥量是唯一无窗口的做法。

## 期七十七：`GET /api/v1/kbases/depend` 字段口径与「依赖」白名单（2026-11-22）

**定位**：知识库依赖图（前端「知识库 → 侧栏视图」）的唯一数据源。两类判定与
`tools/kb_depend_audit.py` 同口径。响应体只写 `data` 部分：

```
items[]  id / name / context / mounted / system     库标识（id = 登记 entry）
         depends[]                                 登记声明（DependOrder）原样保留，
                                                   **不参与画线**（见下文白名单）
         intent[] / script[]                       明细 {to, toName, count}
         hasIntent / hasScript                     条目级是否命中（只用于 tooltip）
         judged                                    false = 判定快照未覆盖该库

edges[]  {from, to, kinds, intentCount, scriptCount}
         kinds 是 {'intent','script'} 的非空子集，**顺序固定**（前端按序取色）
         自指（from == to）不建边
         **每条边至少命中一类判定**（无 kinds 的边不会出现）

kinds[]  {key,label,desc} 元数据，只剩 intent / script 两项
stats    {libs, judged, intent, script, both, bothEdges, edges, unmatched}
         both      = 库级兼有（该类库同时有 intent 与 script 明细）
         bothEdges = 边级兼有（同一条边同时命中两类）——前端据此画交替双色
basis    {mode:'live'|'snapshot', intent, script, at, snapshotAt, file, error}
```

**白名单（2026-11-22 变更）**：`registered`（仅登记依赖）**整类移除**。adapter 里
`KB_DEP_KINDS = ['intent','script']`，`bump()` 对非法 kind 直接 `return` —— 登记声明
**在建边阶段**就被丢掉，所以 `edges` / `kinds` / `stats` 里都拿不到它，前端 SVG 也不会有
灰虚线。`items[].depends` 仍保留（登记信息本身有用），只是不再驱动画线。

**为什么必须建边处删**：前端隐藏只让它"看不见"，接口消费方（审阅脚本、第二套前端、
外部工具）仍会把它算进依赖——"边数"一旦分叉，排查时对不上账。

**实测基线**（61 库，2026-11-22 开发树，`mode=live`）：

```
judged 61 / intent 36 / script 4 / both 2 / bothEdges 0 / edges 98（94 + 4）
path 数 = edges - 相互依赖对数 + 多条件附加条 = 98 - 3 + 0 = 95
```

**取数两个坑**：

1. **`mode` 先确认再比对数字**：进程刚起时 `KB_SNAP` 未预热 → `mode=snapshot`、
   `judged 51`、`edges 92`；60s 内自动转 `live`。把预热差异当成回归会白查一轮。
2. **本机有 HTTP 代理**：`curl http://127.0.0.1:3789/api/v1/...` 会被代理拦成
   `404 response 404 (backend NotFound), service rules for the path non-existent`
   （看着像路由没注册，实际请求根本没到本机）。必须 `curl --noproxy '*'`，
   或用 node `http.get`（不走代理）。


## 系统调试入口字典：入口名 ≠ 任务键（2026-11-23 修订）

### 症状

要么下拉里出现"真方案名"（投递它等于绕过源头方案、直接从图中间切入），
要么把顶层源头方案名登记进去之后**投递成功但链不推进**（qflow 里出现一个
没有任何占位能匹配的节点）。两者都不是"字典写错一个字"，而是同一个坑：
**入口名与它抛出的任务键是两个名字**。

### 字典口径（`KRS/Workshop_KRS/inspire_entries.txt`，权威在工作坊知识库）

```
# stem<TAB>target<TAB>allow
CalculatorStart                  CalculatorStart              1
ParadigmSyllogismCaseViewSource  ParadigmSyllogismCaseView    1
```

- 第一列 **stem = 入口名**：下拉显示它、门控认它。应当是**问答流图顶层**
  的那个节点所属方案的实名（源头方案 `XSource`，图1 为空、图2 单 Pending 节点）。
- 第二列 **target = 实际投递键**：链里等待的那个占位名（`X`）。
- 两列不同时，内核按 target 抛出；相同时（`CalculatorStart`）等价于旧行为。

### 内核实现要点

- `SvcInspireEntryAllowed(name)`：**入口名与任务键都放行**。只放行入口名会让
  解析出的任务键在第二道门控（`SvcPostKeyAllowed`）被拒；只放行任务键又会让
  下拉里的名字投不出去。
- `SvcInspireEntryTargetOf(name)`：入口名 → 任务键（返回空表示同名）。
- `sandbox.task.post`：门控通过后把 MI 换成解析结果，指纹
  `[POST] entry X -> key Y`。**不要**在改 MI 之前做字典键查找，否则
  `DbgDictFindKey` 命中后会把 `PostMI` 覆盖回入口名。
- `sandbox.entry.list`：每项 `{name, target}`——前端要拿 target 去做
  `register` 的模板，否则注册的是"源头方案作为回答者"，会被反复构建成单节点链。
- `allow=0` 只登记不放行；文件缺失时内核打 `[ENTRY] registry missing:
  all sandbox posts blocked` 并**拒绝一切投递**（不是静默放行）。

### 验证序列（双环境各跑一遍）

```
sandbox.entry.list                                   → 恰好两条，name/target 如上
sandbox.task.post {name: 未登记键}                    → code=6
sandbox.task.post {name: ParadigmSyllogismCaseViewSource} → code=1，
    qflow 首节点必须是 ParadigmSyllogismCaseView:pending（证明键被解析）
sandbox.task.post {name: CalculatorStart}            → code=1，链正常长大
```

### 生成器

`tools/inspire_entry_gen.py`：KB 对象（类型/质性/功能 + 入口）+ 同步产物
一起生成，`--spec` 只写 spec 不落库。改条目后必须重跑它，否则
`inspire_entries.txt`（内核实际读的东西）不会变——**改了 KB 却没重跑产物 =
什么都没改**。

### 补：下拉"看起来没生效"的三层原因（2026-11-23 二次修订）

改完字典后下拉仍是旧内容，逐层排查（每层都有独立指纹）：

1. **`sandbox.task.list` 用任务键当显示名**
   字典登记 `XSource → X` 之后，任务键 `X` 仍会通过门控（都放行是必须的），
   于是它作为一项出现在列表里 → 下拉并集里同时有 `X` 和 `XSource`。
   修法：命中的键先 `SvcInspireEntryStemOf(key)` 映射回入口名再入表，
   **去重要基于显示名**（否则两个键各推一项、映射后重复）。

2. **沙盒里的字典是创建时的副本**
   `inspire_entries.txt` 是构建产物，`copyLayout` 只在 create/reset 时复制。
   已有沙盒永远读旧副本。修法：`startSandbox` 时覆盖同步这一份单文件
   （`syncEntryRegistry`）。别指望"改仓库文件"能影响运行中的沙盒。

3. **沙盒跑的是旧内核 exe**
   `reset` 的语义是"停止 → 重拷 KRS（不动 exe/dll）→ 启动"，所以老沙盒
   一直用旧 exe；改源码、重编、重启服务都看不到效果。修法：`startSandbox`
   在"未在跑"分支里比较 size/mtime 并复制 `Service_Base.exe`
   （`syncKernelBinary`）。复制前必须确认 daemon 已退，否则 `Device or
   resource busy`。

配套坑：卡死在锁里的 daemon 持有按交换目录命名的单实例互斥量，之后每次
spawn 都 `[INST] another daemon already owns` 直接退出；而 `taskkill /F` 与
PowerShell `Stop-Process -Force` 对内核态阻塞的进程**返回成功却杀不掉**
（进程仍在进程表里）。只有 WMI `Invoke-CimMethod -MethodName Terminate`
实测有效。所以 `stop` 要按 `owner.txt` 的 pid 走一次 WMI 兜底，否则沙盒
永久不可用、而且日志只会反复说"another daemon already owns"。

---

## 脚本侧读知识库质料：KBOp* 原语的形状约定（期七十七）

`ServiceKBaseObjectFunction` 返回的是 TLV 重编码后的
`{si,name,size,pairs:[{q,m:{t,v}}]}`，适合 `/api kbase.object` 展示，**不适合脚本
消费**：每个载荷都被压成"流"或"uint 包"，`t` 只有 `bytes`/`si` 两种。超索引
`0x1C0003` 与三字节文本 `"AAA"` 在这里长得一样。

因此脚本侧取值走 `KBOpFindLibrary / KBOpFindObject / KBOpFetch`（`Service_Base/
h.cpp/KBOp_Base.cpp`），它们直接读挂载的 SubEES：

- `KBOpFindLibrary {Engine, folder} -> {CtxSI}`：folder 三种拼法都认——精确、路径
  后缀、末段目录名（`.pi` 字面量里的反斜杠会被当转义，所以脚本只传末段名）。
- `KBOpFindObject {Engine, CtxSI, name} -> {ObjSI}`：按 SubEES 页内 `{SI, name}`
  对逐页比对。
- `KBOpFetch {Engine, CtxSI, ObjSI, qualitySI[, outOrder]} -> {Kind}`：
  质性参数是 **SI 数值**，不是名字。`outOrder` 由调用方预建（4 个
  `NewUIntElement` + 1 个 `NewTextElement`），输出写穿它：

  | 槽 | 含义 |
  | --- | --- |
  | 0 | Kind：1 intent / 2 uint / 3 text / 4 order / 5 si / 6 empty |
  | 1 | 载荷字节数 |
  | 2 | 数值（kind 1/2/5 有效；order 时为元素数） |
  | 3 | 文本（kind 3） |
  | 4 | Src：1 = 槽 2 是超索引，0 = 普通数值 |

**为什么必须带 Src**：库里的"引用"判据是「2..4 字节且解码值在已挂载集合内」。
只看宽度会把短文本、小整数误标成引用，只看解码值又会把任何 2 字节数字当成指针。
daemon 侧 `SvcCollectMountedSIs` 是这条判据的权威实现，`KBOp_Base` 直接复用同一
函数，避免两处各写一份挂载表遍历。

**为什么单节点要写穿一个序**：节点的 Range 只对应一个输出槽，多值输出只能靠
"输出序"（`outOrder`）传。但 `NewOrderedPair` 只能放两个元素，5 个输出槽必须用
`NewUIntElement(5)` + `UIntNewElementOrderFunction` 预建，不能拼嵌套序偶。

---

## 不要在 .pi 里用文件夹名定位知识库（期七十八）

**症状**：`KBOpFindLibrary` 返回 `UINT_MAX`；把 Domain dump 出来，该字符串槽是
`sz=16 ord=1`（一个 16 字节序），唯一子项的 4 字节是 `b'Case'`。

**定位手法（三步，每步都可独立证伪）**：

1. **先怀疑探针本身**。`SvcDiagF` 受 `QA_DIAG` 控制，而
   `plugins/sandbox/main.js` 的 `spawnDaemon` 会**主动 `delete dbgEnv.QA_DIAG`**。
   所以沙盒里的 `SvcDiagF` 恒静默，"日志里没有这行"完全不能说明"没执行"。
   诊断要直接 `fprintf(stderr)` 并自己加锁、带 pid——三个内核写同一类日志，
   不带 pid 的通道无法区分来源。
2. **最小差分**：把该字符串换成一个别的值（`ZZZNOTOBJ`），同一位置就正常。
   这一步把"槽是不是被释放"和"参数名/顺序/连线"彻底分开——顺序调整没有用。
3. **逐槽 trace 参数块**：`SuperIndexSubEES` 的 `SEES_SI_Parameter` 只有 7 槽，
   内容是 `Occupied/Asc/PageSize/ExpandPage/RetainPage/End/LazySize`，
   **逐库全量 dump 里没有任何一处出现 `X_KRS` 文本**。

**根因（两条，都成立）**：

- 库文件夹路径只存在于内核登记字典 `KRS/KRS_Base/<dict>` 的 KRIR `0x02` 字段，
  不在 SubEES 参数块里。按名字匹配等于在错误的数据结构里找。
- `.pi` 里声明的 `String <folder>` 与登记字典里那份**共享同一缓冲区**。放置该
  常量会把缓冲区拆成 CoreKRS 需要的两段超索引，于是方案自己的字面量被释放，
  读回来是"只剩前四字节"的陈旧序。换值就正常，正是共享缓冲被拆的指纹。

**修复**：`KBOpFindLibrary {Engine, scope}`——`scope=0` = 本方案所属库，
非 0 直接当库超索引。归属库由**部署期已注册的语境项键**反推：`.pi` 字面量的
`BaseInformation` 就是它的来源对象，所以已实例化的方案本来就握有本库的键；
把这些键按 256 粒度聚类取最大簇，簇基址即库对象区间起点。实测
`cluster=0x440000`，正是测试样例库的偏移。

**为什么不用 64K 段**：部署期还会在固定沙盒语境注册几十项，簇落在独立段里，
用 `value & 0xFFFF0000` 会选到一个段内偏移为 0、与任何库都不对应的值
（实测 `0x3C0000`）。库对象按 0x100 间隔排布，256 粒度聚类才是正确分辨率。


---

## 嵌套泵缺业务图相位 → `sandbox.step` 永不返回（打包树实测 180s）

**症状**：打包实例里 `sandbox.step` 一直不返回；`register`/`post` 有的成功有的失败，
表现为"整个实例时快时慢、越跑越慢"，很容易被误读成"打包树性能差"或"需要重打包"。

**定位手法**（这套读数顺序可以整套照抄）：

1. **先判"卡死"还是"慢"**：不要靠重复调用猜。用带超时上限的执行封装，
   把 `EXIT=0 / 124 / 139` 和输出文件字节数打成一行；再取两次
   `wc -l daemon_err.log` 看增量为 0 持续多久。增量 0 且 rpc 超时 = 真卡死。
2. **看 HTTP 还活着没有**：`netstat -ano | grep :<port>` 有 LISTEN 且换一个
   不相关的 op 能返回（哪怕是 `unknown_op`）= daemon 进程和 HTTP 线程都好好的，
   卡住的是**工作线程内部**，不是进程死锁。
3. **读 `[STALL-RAW]` 的 `stg=`**：`stg=25/3/0` 里第一段是
   `PDZLastActiveStage`，25 就是 `AllotPD` 的**返回行**。它已经是 25，
   说明派单早就返回了，堵点在**调用它的那段泵**，不在派单函数里。
   `mi=BootstrapBuildKeyedSolution`、`allot=204(allot-ret)` 同理都是"已完成"读数。

**根因**：宿主里有多处"沙盒相位泵"，每处都必须成对驱动
**机制图变体（`Recursion*`）** 与 **业务图变体**：

```
RecursionPushBack  / PushBack        ← 机制图 QN_TraUntractable → Pending
RecursionRecycle   / Recycle
RecursionReplace   / Replace
```

`CalcWaitItemFn` 的嵌套泵只写了 `Recursion*`，`Recursion*` 只动
`KRSPDZ_RecursionMap`（End~6），而**被部署的业务链在 `QuestionMap` 上**，
没人把它推进 Pending，等待中的 PD 一轮轮空转，`step` 就再也回不来。
`[IST]` 四相位与 `[IST] s9` 两处本来就成对调用，只有这一处漏了。

**修复**：在该嵌套泵里补齐 `KRSPollingDrivenZeroPushBackFunction` 与
`KRSPollingDrivenZeroRecycleFunction`（`Service_Base/h.cpp/ServiceEngine.cpp`）。

**验证**：修复后同一用例 `step` 每次都返回（9.6–28 s），`[STALL]` 不再出现；
打包树与开发树行为一致。

**顺带教训**：编译 `Service_Base.vcxproj` **不等于**更新了 `x64/Release` 里的
可执行文件（根目录那份是全量构建产物，时间戳能一眼看出来）。改了子项目
（尤其 `Polling_Base`、`Solution` 这些 DLL/lib）必须
`MSBuild Q_A.sln -p:Configuration=Release -p:Platform=x64 -m`，
且**先 `stop-all`**，否则 LNK1104 打不开正被 daemon 占用的 exe。
指纹没变化时先查时间戳，不要怀疑指纹本身没生效。

---

## 样例方案必须归档到 `KRS/Data/KRS_Solution`，否则打包树跑不动

**症状**：开发树里某用例一切正常，打包树里 `register` 直接失败，daemon 报
`[MAT] name=X lan-ok=0 pi-ok=0 loaded=0` 随后 `FATAL code=0xC0000005`，
看起来像"打包引入的回归"。

**定位手法**：`[MAT]` 那一行已经把三件事说全了——`lan-ok/pi-ok` 是
`fopen` 探测结果，`loaded` 是编译结果。二者都为 0 = **文件不在编译目录**。
再 `find . -name "<Stem>.lan"` 对比：如果只出现在
`前端网页/app/data/sandbox/dbg/KRS/Data/KRS_Solution`，说明它从未归档。

**根因**：打包只复制 `KRS/Data/KRS_Solution`；sandbox 下的那份是运行时副本，
不进包。只在 sandbox 里存在过的样例（本轮是 `KBValueProbe`）永远带不走。

**修复**：把 `.lan/.pi` 从 sandbox 复制到 `KRS/Data/KRS_Solution` 并提交。

**验证**：打包树 `register/post` 与开发树一致。

## 打包树做回归时，驱动要指对交换目录

打包实例的连接通道有两个，**不能靠猜路径**：

- `scripts\start-all` 拉起的包根 daemon → `KRS\Service_Exchange`（`owner.txt` 在
  这里，内容是 daemon 的 pid 与 exe 绝对路径，可用来确认到底连的是哪个实例）；
- 系统调试沙盒 → `webapp\app\data\sandbox\dbg\KRS\Service_Exchange`，
  **只在调试器首次打开时创建**，`dist` 里通常不存在。

指错的表现有两种：目录不存在 → `register` 报 `No such file or directory`；
连到包根通道 → `unknown_op`。驱动已支持 `QA_DRIVE_ROOT` + `QA_DRIVE_EXCHANGE`
显式指定，别再用"根目录推导"去碰运气。

**另一个坑**：手工 `mkdir` 出 `sandbox\dbg\KRS\Service_Exchange` 会让两个 daemon
抢所有权，日志刷 `[INST] another daemon already owns ... -- exit`，实例直接不可用。
要清理就 `stop-all` 后把整个 `webapp\app\data\sandbox` 删掉，重新 `start-all`。

## 沙盒调试：知识库封装与 loadTask（2026-11-22）

### 症状
审计"沙盒调试能做哪些事"时，知识库里查不到任何 `sandbox.*`：14 个 op 名
只存在于 `ServiceDaemon.cpp` 的 `Op == "sandbox.x"` 硬编码分支里，全库唯一
一处提及是 `CaseFixture_KRS` 里的一句散文注释。与此同时前端
`sandbox.load` 一直在调 `sandbox.loadTask`，而 daemon 从未实现它。

### 定位手法
三方对账，不读日志：把 `Op == "sandbox.*"` 的分支名、`main.js` 里的调用名、
知识库登记项各抽成集合，两两求差。

```powershell
python -X utf8 tools/sandbox_debug_audit.py --verbose
```

差集立刻暴露两类问题：实现有而声明无（不可审计）、前端有而实现无
（每次白跑一次往返 + 一条误导性的 unknown_op）。

### 根因
调试 op 走的是 daemon 硬编码分派，**从来没进过路由表，也没进过知识库**。
所以它既不能被脚本组合，也不能被审计，更不能被下游知道。

### 修复
1. `SandboxDebug_KRS`（offset `0x550000`）：12 个 op + 7 个阶段 + 3 个故障层
   + 3 条链 + 4 个启发性问题。每个 op 记 params / payload / 前置条件 /
   实现函数 / 门控，使"知识库 ↔ daemon"可机械对账。
2. 补上 `sandbox.loadTask`：`inspire.start → task.register → task.post → step`
   一次交换，任一步失败即返回该步错误码，不在半装配的引擎上继续跑。
3. `step=0`：只装配不泵帧。引擎有既知收敛缺陷时，"装配是否成功"仍可独立判定。

### 验证
```powershell
# 起一个隔离沙盒 daemon（复制 KRS 子集，别复用主交换目录）
python -X utf8 tools/sandbox_probe.py <交换目录> sandbox.status
python -X utf8 tools/sandbox_probe.py <交换目录> sandbox.loadTask   "{\"name\":\"CalculatorStart\",\"stem\":\"CalculatorStart\",\"step\":0}"
```
实测：`code=3`（153ms）→ `code=1`（4.8s），随后 `sandbox.step` 报该节点 `done`。

### 两个看不见的坑

**一、`task.register` 的 Domain 是 4 槽，不是 2 槽。**
`[0]=Env [1]=Name [2]=Archive [3]=Stem`。只给 2 槽时 `Stem` 读到空串，
于是 `MaterializeSandboxSLM(0, "")` 返回 false，外层只看到 `code=3`
（物化失败）——**Domain 形状问题在返回值里完全看不出来**。
识别指纹：`[REG] enter stem= arch=0`（stem 为空）+ 耗时极短（150ms 级，
说明根本没走到编译）。给全 4 槽后耗时升到秒级，说明真的开始物化了。

**二、审"任何以 sandbox. 开头的字节"会把人类可读文本当成 op 名。**
阶段对象的 `stage-ops` 质料里写着 `sandbox.step × N` 这类序列，
按值前缀扫描会报出 4 条幽灵入口。必须按质量过滤：只读 `op-type`
对象的 `op-name` 成员。

### 附带发现：object_count 不可作为写入完成判据
`epi_lib` 建库中途失败会留下已创建的对象（KRS 没有删除 op），
于是"库内对象数 == spec 对象数"这条校验会**永久**报红，
反而掩盖真正的问题。改成按 manifest 的 SI 逐条确认"该在的都在"。
另外 manifest 的 `context` 是建库当时的编号，库重载后会变
（实测 65281 → 72），查询必须用 `kbase.list` 的实时 `context`，
否则会误报"全部对象未落地"。

## 无界面调试：按名传参跑案例（2026-11-22）

### 症状
"抛调试启发任务 → 参数化被测方案 → 跑 → 比对结果"这套流程散在三个脚本里，
每个都有硬伤：`paradigm_sandbox_e2e.py` 必须先把 web server 拉起来；
`kb_case_drive.py` 只会泵 N 轮，对不对要人眼看日志；
`_calc_drive*.py` 把键表写死在脚本里，换一个被测方案就得复制一份。
没有一层承载"这个方案吃什么、该吐什么"。

### 定位手法
先问"缺的到底是哪一段"，不要一上来就写驱动：

1. 抛任务：`sandbox.inspire.start` + `task.register` + `task.post` —— **已有**；
2. 参数化：`sandbox.task.post` 的 `args` —— 已有，但只支持**位置序**；
3. 执行：`sandbox.step` —— 已有；
4. 比对：**完全没有**，散在各脚本的 `if got != 7` 里。

结论：复用 1/3，补齐 2 的语义、新写 4。

### 根因（四个，逐个都足以让流程跑不通）

**一、入口白名单挡死了"任意方案"。**
`ServiceSandboxTaskPostFunction` 用 `SvcInspireEntryAllowed` 卡一道 13 条的白名单
（系统调试下拉的那 13 个键）。调试任意方案必然被拒，指纹
`[ENTRY] post rejected key=<stem>`，返回 `code=6`。
不能在全局放宽——白名单的意义就是防止误投。改为 **Domain[5] 显式放行**：
`sandbox.dbg.case` 置位，`sandbox.task.post` 不置位、行为不变。

**二、没归档的方案取不到 spec，于是没有任何变量绑定。**
`DbgSeedSandboxTaskVars` 只在 `DbgDictFindKey` 命中时被调用，而字典只收
**已归档**的解法。调试的对象通常只是 `KRS/Data/KRS_Solution/<stem>.lan`
里的一份源文件。结果：任务抛出去了、链跑了，但 `sandbox.vars` 恒空。
修法：`DbgRouteFindSpec` 从**路由表**取同一个 SLM 构造 spec 对
（`spec = {DomainTree, RangeTree}`，取图1 里 MI 与键名相同的节点）。

**三、`sandbox.vars` 的载荷在打包层被判空。**
`ServiceSandboxVarsFunction` 产出正确（`[VARDUMP] outN=3`），但
`SvcVarsArr` 里每项 `GetEleOrderSize(R)==0`，全被 `<7` 挡掉，线上是 `vars: []`。
案例断言只需要 `{名字 → UInt}`，所以**不再走这条管道**，
按绑定的 `{ctxSI, 项键}` 直接读 EES。绕开比修打包层更短、更不容易连带。

**四、输出槽在绑定里没有名字。**
绑定的名字取自 spec 叶子描述符的 `LP[1]`，而输出槽（`.pi` 里写成 `Login`
的那个）在 RangeTree 里是**裸槽位**：实测 `OperandA`/`OperandB` 有名、
`OperandResult` 无名。按名查找对它必然失败，指纹
`[READVAR] row[0] rn=OperandA` / `row[1] rn=OperandB` 之后就没了。
修法：两趟匹配——先按名，失败再按**无名项位次**兜底。

### 另外两个必踩的坑

**`Pack(1, ...)` 不能省。** 往 `ObjPkg` 里放 Bool 时若直接传裸 `Element`，
`PackPair` 里 `&=` 搬运的是裸元素，编码器按 `PackageType` 读不到类型码，
输出 **Tag 0（Empty）**。表现极具误导性：同一份载荷里 UInt 字段全对，
只有 Bool 字段（`finished`/`ok`/`present`）在线上是 `null`。
正确写法：`MakeBoolE(v, Raw); Pack(1, Raw, P); ObjPkg({...,{"ok",&P}})`。

**沙盒布置不能跳库。** 为了把布置时间从分钟级压到十几秒而跳过
`UiFrame_KRS`/`ImGuiCore_KRS`/`_snapshots`，`--sandbox` 启动时会在
`BEPDlg` 阶段直接 SEH（`av=addr=0`，紧跟 `[BEPDlg-w] solinfo ok`）——
BEPD 对话框要按名解析解法档案，缺库就解不到。慢一点可以接受，起不来不行。

### 修复（已落地）
- `sandbox.dbg.case`：一次交换完成布防 → 按名绑参 → 登记 → 投递 →
  泵进 → 读值 → 比对，返回 `{passed, failed, rounds, finished, expectSeen, ok, reports[]}`；
  `stopOnExpect`（默认开）让"期望槽一出现就停"，否则一个 3+4 的算术案例
  也要跑满轮数、数分钟。
- `tools/dbg_case_run.py`：布置私有沙盒 + 直接起 `--sandbox` daemon +
  走交换目录，**全程无 web、无浏览器、无插件 HTTP 桥**。
- `tools/dbg_cases.default.json`：声明式用例表（stem / rounds / args / expect）。

### 验证
```powershell
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.default.json
python -X utf8 tools/dbg_case_run.py --stem ParadigmArithStep \
    --arg OperandA=3 --arg OperandB=4 --expect OperandResult=7 --rounds 0
```
`rounds=0` 实测 7.7s 稳定返回，报告结构完整；`[VARSEED] dom=2 rng=1`
证明两个操作数叶与一个输出叶都被找到并绑定。

### 残留（如实记录）
`rounds>0` 时泵进不可靠：每轮 step 可能吃掉 60 秒（表单/等待型 PD 的长轮询
上限），40 轮的用例永远跑不完；且输出槽在方案真正部署前读回是"不存在"，
断言表现为 `present=false` 而不是值不对。两者都是既有的引擎收敛问题，
不是本流程引入的。
