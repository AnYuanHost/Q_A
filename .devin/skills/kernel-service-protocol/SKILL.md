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

- **引擎认领**：`SvcOpFilter=service.ping,service.echo,service.shutdown`——循环体
  `ServiceRequestNext` 用 allow 名单认领这三个 op，经 FieldEq→PostIf→Catch→
  `BootstrapBuildKeyedSolution`（15 元域 `{BCR,键对×6,Engine,ACM}`）→ 键控子解法
  执行 → `ServiceRespond` 写 `.rsp`。ping→pong、echo→params 回显实测通过。
- **宿主兜底**：dispatch 传 `!`-前缀 deny 名单，认领其余全部 op（`inspect.*`/
  `kbase.*`/未注册 op→`unknown_op`）。`ClaimRequestFileFiltered`：`!` 前缀=拒绝
  名单，文件不匹配即保留给对方消费者。
- **请求积压可回溯**：引擎启动前列入队的 `.req` 会按 seq 序补处理补响应。

**两个已修复的运行期陷阱**：

- **四链判定**：`SettleCatchItem` 把认领节点迁到 **Untractable 链**（非移除）。
  `KRSPollingDrivenZeroRecycle` 退出判定必须数 Processed+Pending+**Untractable**+
  Tractable 四链——漏数 Untractable 会在「Settle 后/解法激活前」窗口误判排空
  → `PDZ_End`→`recursion returned`（曾实测第三轮后退出）。
- **注册值字面量**：`ServiceEnginePrepare` 注册的 `SvcDir` 项曾因 Python 写盘把
  `\\` 压成 `\` 产生非法转义 `"...\..\..\KRS\..."`→ 绑定值丢全部反斜杠
  （`....KRSService_Exchange`）→ 引擎扫错目录永不认领。写 C++ 路径字面量必须
  用 `chr(92)` 显式保反斜杠，写完立即 `grep` 验证磁盘内容。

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
`dist\Q_A_Service\` 自含 `x64\Release\Service_Base.exe`、`x64\Debug\*.dll`、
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
