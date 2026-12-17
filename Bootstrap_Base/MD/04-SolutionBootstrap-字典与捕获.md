# 04-SolutionBootstrap——字典管理器与捕获编排

`SolutionBootstrap.cpp` 是外围管理层——为匹配引擎提供**多态分页字典**（BSDM）与**挂起节点捕获**（CatchInspire）能力，同时含自举知识库生成（见 05 篇）。

## 模块划分

```
SolutionBootstrap.cpp
├── BootstrapCaptureDictionaries (BCD)     捕获字典：MapInformation→启发信息 分页字典
├── BootstrapSolutionDictionariesManager (BSDM)  解法字典管理器：超索引→<字典,操作表>
├── BootstrapSDMLoginoutDictionaries (BSDMLD)    BSDM 登录/登出暂存队列
├── BootstrapBranchControl*               分支控制：Normal/Login/Logout/Defragment/Release
├── InitializeBootstrapInspireMapInformation   启发信息初始化
├── BootstrapCatchInspire                  挂起节点捕获（遍历 QFMap→查 BSDM）
├── BootstrapConstructSolution             由捕获结果构造 SolutionFactory
└── IntentionalityCreater                  自举知识库（另见 05 篇）
```

## 1. BCD（捕获字典）

| Map | 签名 | 功能 |
|---|---|---|
| `NewBootstrapCaptureDictionaries` | `(&NullElementSet,&NullElementSet)` | 建 BCD（Order+Parameter 4 槽） |
| `LoginBootstrapCaptureDictionaries` | `(&OrderedPairSet,&UIntSet)` | Domain=`<Key,BCD>`→查页登录→Range=槽位地址 |
| `LogoutBootstrapCaptureDictionaries` | `(&OrderedPairSet,&BoolSet)` | Domain=`<Key,BCD>`→查并登出 |
| `SelectBootstrapCaptureDictionaries` | `(&OrderedPairSet,&UIntSet)` | 键查→地址或 `UINT_MAX` |
| `SelectAllBootstrapCaptureDictionaries` | `(&BCD,&ElementOrderSet)` | 返回全部键值序 |
| `ReleaseBootstrapCaptureDictionaries` | `(&NullElementSet,&BCD)` | 释放 |
| `BootstrapCaptureOutTest` | `(&OrderedPairSet,&BoolSet)` | 地址越界判定 |

## 2. BSDM（解法字典管理器）——多态字典

BSDM 的每页槽位是 `<SuperIndex, Dictionaries, DictionariesMap>` 三元组——`DictionariesMap` 是 **6 元素 Map 序**（`BSDMDM_*` 子表），每种字典自带操作实现：

| `BSDMDM_*` 槽 | 语义 |
|---|---|
| 0 `BSDMDM_Read` | 读字典内容 |
| 1 `BSDMDM_NewAddress` | 申请新地址 |
| 2 `BSDMDM_NextAddress` | 下一有效地址 |
| 3 `BSDMDM_ReleaseAddress` | 释放地址 |
| 4 `BSDMDM_OutTest` | 地址越界判定 |
| 5 `BSDMDM_Release` | 字典全释放 |

| Map | 功能 |
|---|---|
| `New/ReleaseBSDMDictionariesManager` | 构造/释放（Parameter 5 槽：PageSize/ExpandSize/End/EmptyNumber/RetainSize） |
| `SelectBSDMDictionariesManager` | 超索引**二分查找**（依赖升序） |
| `LoginBSDMDictionariesManager` | 分页登录（页满扩容、`EmptyNumber` 维护） |
| `LogoutBSDMDictionariesManager` | 登出（释放字典、清空槽位） |
| `Read/Set/Get BSDMDictionariesManager(Dictionaries\|DictionariesMap)` | 读/写槽位的 Dictionaries / DictionariesMap 子字段 |
| `SortBSDMDictionariesManager` | 按超索引**升序**排序（Select 二分的前提） |
| `DefragmentBSDMDictionariesManager` | 空占比超 `RetainSize` 阈值时整理（紧凑化） |
| `RetainBSDMDictionariesManager` | 保留前 N 条——页数按**向上取整**分配（`ceil(End/PageSize)`） |

**已修复关键 bug**：`SortBSDMDictionariesManager` 原为降序（与 Select 二分升序假设矛盾）；`RetainBSDMDictionariesManager` 原为 floor 除法（丢尾页）——均已修正。

## 3. BSDMLD（登录/登出暂存）

BSDM 的批量操作缓冲——先把变更攒在暂存表，分支控制判断后统一提交。

| Map | 功能 |
|---|---|
| `New/Zero/ReleaseBSDMLoginoutDictionaries` | 构造/清零/释放（Order 3 槽/页 + Parameter 3 槽） |
| `LoginBSDMLoginoutDictionaries` | Domain=`<SuperIndex,Dictionaries,DictionariesMap>` 暂存三元组 |
| `BSDMLoginoutDictionariesLogin` | 把暂存表全部条目 `Login` 进 BSDM（`LoginBSDMDictionariesManagerMap` 逐条迁移） |
| `BSDMLoginoutDictionariesLogout` | 从 `BSDMLD_Order` 读暂存条目并 `Logout`（**注意**：访问的是 `BSDMLD_Order` 非 `BSDMLD_Parameter`——已修正） |

## 4. BranchControl（分支控制）

对 BSDMLD 暂存表做状态判定，决定下一步操作分支：

| Map | 判定 | 返回码 |
|---|---|---|
| `BootstrapBranchControlNormalTest` | 无挂起 | `BBC_Normal` |
| `BootstrapBranchControlLoginTest` | 暂存表非空 | `BBC_Login`（原误为 `BBC_Normal`——已修） |
| `BootstrapBranchControlLogoutTest` | 有登出项 | `BBC_Logout` |
| `BootstrapBranchControlDefragmentTest` | 空占比超阈值 | `BBC_Defragment` |
| `BootstrapBranchControlReleaseTest` | 释放标记 | `BBC_Release` |

调用方按返回码走 `BSDMLDLogin`/`BSDMLDLogout`/`Defragment`/`Release` 分支。

## 5. 三类父任务字典与匹配

BSDM 页内登记的字典对象按类型分派两类匹配行为（单节点与复杂节点父任务共用同一结构）：

| 字典类 | 结构 | 匹配语义 |
|---|---|---|
| 空父任务字典 | `BootstrapEmptyParentDictionaries`（BEPD，分页字典，条目 `{BEPD_SuperIndex(解法SI), BEPD_AllowLoad(Bool), BEPD_SolutionInformation}`） | 逐条目：仅判 `AllowLoad == true` 即候选——无图匹配 |
| 单节点父任务字典 | `SolutionMatchInformationManagerDictionaries`（SMIMD，条目 `{解法SI, SMIM}`） | 复杂匹配（SMIO 单组/Number=1 自然退化） |
| 复杂节点父任务字典 | 同 SMIMD | 完整分层子图同构枚举 |

分派方式：`BootstrapEmptyParentDictionariesTest` / `SolutionMatchInformationManagerDictionariesTest` Set 判定——BSDM 页本身不带类型槽，类型由字典对象结构区分。

配套 `SolutionParentClassify`：把解法 SID 按前图（SL_FirstMap）节点数 0/1/≥2 分类为 Empty/Single/Multi 三本 SID——登记侧工具，分类结果再灌入 BEPD/SMIMD。

### BSDMDM 游标适配器

每类字典经 6 槽 `DictionariesMap` 操作表接入 BSDM 多态接口（`GetBEPDDictionariesMap`/`GetSMIMDDictionariesMap` 建表）：

| 槽 | 语义 |
|---|---|
| `BSDMDM_Read` | `<Address,Dict>→条目值拷贝` |
| `BSDMDM_NewAddress` | `→首个有效地址（无→UINT_MAX）` |
| `BSDMDM_NextAddress` | `<Address,Dict>→下一有效地址` |
| `BSDMDM_ReleaseAddress` | `→释放游标元素` |
| `BSDMDM_OutTest` | `<Address,Dict>→游标耗尽/无效判定` |
| `BSDMDM_Release` | `→字典全释放` |

"有效条目"= 地址 < End 且 SuperIndex 槽非 Null（跳过 Logout 空槽）。

## 6. 通用匹配并抛出（本轮新增）

```cpp
Map BootstrapMatchInspire(&ElementOrderSet,&ElementOrderSet,...);
```
**单节点×单字典的匹配执行器**——Domain=BMID `{QFMap, NodeAddress, Dictionaries, DictionariesSuperIndex}`，Range=BMIR 结果序（每条 `{DictSI, SolutionSI, MatchPackage}`）：

- **BEPD 路径**：逐条目 `AllowLoad==true` → MatchPackage=SolutionInformation 拷贝
- **SMIMD 路径**：条目 SMIM 经 `SolutionMatchInformationManagerTest` 校验 → `BootstrapConstructParentFirstLevel` 建父侧"第-1层"SMMAO 游标（组数=解法首层 SMIO 组数；入口节点落同 MapInformation 组；Offset=SOffset=0）→ 装配 SMF（QFMap+SMIM+游标+ConstructResult）→ `SolutionMatchFactoryMain`（try-catch 保护）→ 成功时 MatchPackage=SMRP（结果包转出）

单节点与复杂父任务统一：入口节点总是首层唯一节点，复杂子图经 PostQuestionOrder 在匹配内部展开——即"复杂匹配涵盖单节点"。

```cpp
Map BootstrapCatchInspire(&OrderedPairSet,&ElementOrderSet,...);
```
**捕获+匹配汇总**——Domain=`<QFMap, BSDM>`，Range=BCR 条目序（`{BCR_NodeAddress, BCR_MatchOrder(BMIR序)}`，只含有匹配的节点）：

```
遍历 QFMap pending 节点：
    遍历 BSDM 页（跳过空页/未识别类型）：
        装配 BMID → BootstrapMatchInspire → 子序并入该节点 MatchOrder
    MatchOrder 非空 → 产出 BCR 条目
```

**已修复旧缺陷**：原实现 MapInformation 被 SolutionAddress 覆盖、只取每页首个有效条目、只处理首个节点——现已改为全量遍历×类型分派×按键组对齐匹配。

```cpp
Map BootstrapConstructSolution(&ElementOrderSet,&NullElementSet,BootstrapConstructSolutionFunction);
```
由捕获结果构造 `SolutionFactory`——Domain=`<Node, SolutionInformation>`（消费侧待对接 BMIR 结果格式）。

## 7. 自举构建专用解法字典（Inspire BSDM）提交/装载协议

专门提供给自举构建流程的**特殊单节点父任务字典**——用于替换匹配中的判定、选择以及解决方案工厂二次加工等启发性任务的替换。**不作为普通 BEPD/SMIMD 页混入通用匹配**，而是登录进独立的自举专用 BSDM。

### 质性挂接协议

```
依赖自举构建的 KRS，其"知识库基础信息"实例上挂接：
    { BootstrapInspireSolution(0x28100 = BSII::ISIOffset+0x8100) → 字典意向性对象SI }
字典意向性对象（位于提交 KRS 自身语境）：
    { 提交方offset+CannedData → SMIMDToInformation 序列化流 }
```

- 质性类型对象：`KRS/Bootstrap_KRS/164096.txt`（ShowStream=「自举构建用解决方案」，高区保留码避开分配区间，同内核 0x81xx 惯例）
- 跨库质性引用在落盘时经**质性符号表**符号化，依赖序须声明自举构建知识库先挂载

### 三个编排 Map

| Map | Domain | Range | 语义 |
|---|---|---|---|
| `BootstrapReadInspireDictionaries` | BRID `{ContextSI, BaseInfoSI, EES, InspireBSDM}` | 预建 UInt=新装载条数 | 单库检查：质性命中→读字典对象 CannedData→`InformationToSMIMD`→登录 BSDM 一页（页键=字典对象SI，操作表=`GetSMIMDDictionariesMap` 适配表）。幂等：页键已存在则跳过 |
| `BootstrapLoadInspireDictionaries` | BLID `{CoreKRSDictionaries, EES}` | 预建 UInt=总条数 | **内部先 Ensure 字典管理语境与 BSDM 注册（幂等）**，再遍历全部登记项（跳过空 Context/BaseInfo 槽），逐项调 Read；单项失败不中断 |
| `BootstrapAttachInspireDictionaries` | BAID `{ContextSI, BaseInfoSI, DictObjSI, SMIMD, EES}` | — | **提交方**工具：构造字典对象（CannedData=SMIMD 流）写入语境，再把 `{0x28100→DictObjSI}` 挂到基础信息实例（Get 移出→加/换序偶→Put 写回）。DictObjSI 由调用方按本库 ISM 预分配 |

### 与通用匹配的分工

- **通用 BSDM**（`BootstrapCatchInspire`）：所有 KRS 公开的替换解法，按启发节点匹配
- **Inspire BSDM**（本协议）：仅自举构建流程消费的替换规则（判定/选择/二次加工启发任务），经独立 BSDM 单独提供——消费侧（ConstructSolution/工厂）接它而非通用 BSDM（接线待办）

### Inspire BSDM 宿主语境与检索信息常量

字典管理本体驻留总元素环境检索器（EES）内一个**固定语境**——
子检索器类型固定为 **SuperIndexSubEES**（检索信息=超索引，与字典对象
SI 键同构、与各 KRS 语境同型），以后一律使用该类型。

| 常量 | 值 | 语义 |
|---|---|---|
| `BootstrapInspireContext::ContextSI` | `0xFF00` | EES 内固定语境超索引——不走 `ApplySubEESSuperIndex` 动态分配（动态值无法作脚本常量）；高区值避开 KRS 语境自 1 递增的低段 |
| `BootstrapInspireContext::DictionariesManagerSI` | `1` | 语境内 Inspire BSDM 本体的固定项超索引 |

- **代码访问**：`BootstrapEnsureInspireContext`（`SolutionBootstrap.cpp` 静态函数，
  `BootstrapLoadInspireDictionaries` 内部调用）幂等保证 `{语境SI, 项SI}` 可读出 BSDM
  本体；所有字典管理操作经 `Read/Get/PutElementEnvironmentSearcher` 等 EES
  操作以检索信息 `{SI(0xFF00), SI(1), EES}` 访问。
- **脚本访问**：脚本以超索引型常量参数生成 SI(0xFF00)/SI(1)（SLPD
  `BIType=SuperIndex` 的 Common 常量），拼装同一检索信息即可访问。
- **启动挂接**：`BootstrapInspireDictionariesDispatch`（`Dictionaries_CMD`）
  经 ESMLib 名称分派调用插件 Map `BootstrapLoadInspireDictionaries`，挂接在
  `MainCMD`（`LoadCoreKRSManagement` 后）与 `Q_A_Start`（挂载报告后）——
  指针槽未桥接时静默跳过，DLL 符号表桥接就位即自动生效；内核运行时新挂载
  的 KRS 再调本 Map 即增量登记。

### 语境正确性

所有对象读（基础信息实例、字典对象）都走 `{KRS ContextSI, 对象SI, EES}` 的目标 KRS 语境，不经系统语境；返回视图一律 `Zero` 解绑。

## 6. 已修复的关键缺陷（历史参考）

| 位置 | 原缺陷 | 修复 |
|---|---|---|
| `SortBSDM` | `less(a_j,a_k)` 降序 | `less(a_k,a_j)` 升序（与 Select 二分一致） |
| `RetainBSDM` | `AimSize/PageSize` floor 丢尾页 | `(AimSize+PageSize-1)/PageSize` 向上取整 |
| `BSDMLDLogin` | 第二次误调 `SetBSDMDictionaries` | 改 `SetBSDMDictionariesMap` |
| `BSDMLDLogout` | `BSDMLD_Parameter` 当序容器 | `BSDMLD_Order` |
| `BranchControlLoginTest` | 挂起表非空返 `BBC_Normal` | `BBC_Login` |
| `BootstrapCatchInspire` | `ReadQuestionFlowMap(Domain[1]=BSDM)` | `Domain[0]=QFMap` |
| `BootstrapConstructSolution` | `QuestionOrder` 空序不设节点 | `QuestionOrder[0] \|= Domain[0]` |

|## 7. 典型用法

```cpp
Element BCD;
NewBootstrapCaptureDictionariesFunction(EmptyElement, BCD);

Element BSDM;
NewBootstrapSolutionDictionariesManagerFunction(EmptyElement, BSDM);

Element BSDMLD;
NewBootstrapSDMLoginoutDictionariesFunction(EmptyElement, BSDMLD);

// 捕获：Domain=<QFMap, BSDM>
Element CatchDomain;
NewOrderedPairFunction(EmptyElement, CatchDomain);
GetEleOrder(CatchDomain, 0) |= QFMap;
GetEleOrder(CatchDomain, 1) |= BSDM;
Element CatchResult;
BootstrapCatchInspireFunction(CatchDomain, CatchResult);
// CatchResult = <捕获节点, 解法信息>

// 构造解工厂
Element Factory;
BootstrapConstructSolutionFunction(CatchResult, Factory);
```

## 8. 主循环机制链（自举构建脚本语言的地基）

面向"自举构建流程"的脚本语言由以下机制链支撑（三者联动构成
挂起→捕获→匹配→专属工厂→登录→替换 的循环，脚本语法见
`KRS/Data/KRS_Solution/BootstrapInspireLoop.lan`）：

### 8.1 专用引擎（Inspire 语境扩展）

`BootstrapEnsureInspireContext` 在固定语境 `0xFF00` 内确保三个固定项
（子检索器固定 SuperIndexSubEES）：

| 项 SI | 常量 | 内容 |
|---|---|---|
| 1 | `DictionariesManagerSI` | Inspire BSDM 本体（字典管理） |
| 2 | `KRSPDZSI` | **自举构建专用 KRSPDZ 引擎**——`KRSPDZ_QuestionMap` 即"特殊问答流图"（启发性父问题宿主图）、`KRSPDZ_SolutionManager` 即系统解决方案管理、`KRSPDZ_EES` 共享全局总元素检索器、递归控制图内建标记节点 |
| 3 | `AddressCreaterSI` | 绑定特殊问答流图的地址生成器（专属工厂 AskAddress 向特殊图展开新节点） |

引擎装配：`NewKRSPDZ + ThreadMap + QuestionMap + UniversalMapSearcher(共享全局)
+ ConstructRecursionFlowMap + EESMap(7 操作表)`——与主引擎同构，
阶段名经共享 UniversalMapSearcher 解析，无需 ESMLib 指针桥接即可执行。

### 8.2 专属分派（BootstrapConstructSolution 补齐）

`BootstrapConstructSolution` 由骨架改为完整分派：
`Domain={CatchResult(BCR), KRSPDZ, AddressCreater}`，逐 BCR 条目
`{NodeAddress, BMIR}`：

1. **解释管理器**：BEPD 直连（MatchPackage 即 SLM）或经
   `BootstrapProbeContextForSI`（探测解法对象语境）+ `BootstrapLoadInspireSolutionSLM`
   （语境/段参数化物化——槽质性 SI=解码(SolutionSI) 段+槽码，可装载
   任意知识库解法档案）物化；
2. **专属工厂装配**：`SetSolutionInformation + SetQuestionFlowMap +
   CopyParameterInformation(或 SMRP 绑定字典并入) + 语境填充 + NewSolution +
   SetAddressManager + AskAddress + ConstructSecoundNodeOrder +
   SetSolutionInformation + ConstructLoginOut`；
3. **不做二次加工参数**：SMRP 路径用匹配期绑定值（SMPP_Dictionaries 拷贝 +
   未绑定补 BaseInformation），跳过 `NormalInformation`；BEPD 路径按标准
   NormalInformation；
4. **上下文按参数名映射**：`BootstrapFillInspireContextDictionaries`——自举
   保留参数（Engine/BSDM/ACM/Loop*/Produced/BCR/Count/Rearmed 等）驻留
   专用语境 0xFF00；系统引用参数（CoreKRSD/EES）驻留系统语境 SI(0)；
5. `Solution_RemoveNode={节点地址}`（单节点父任务）+ A/P 边界序
   （`ConstructAPNodeOrder`——替换时摘除父节点并重连外部链接）；
6. `LoginKRSSolutionManager(引擎)`——引擎 Replace 阶段应用到特殊问答流图。

配套 Map：`BootstrapPostInspireQuestion`（向特殊图登录挂起启发节点，
追加 Pending 链尾）、`BootstrapInspireRearm`（仍有"非主循环键"挂起节点时
以主循环键再登录循环入口节点——循环再入门；无则不再登录，图排空后引擎
自然 PDZ_End 终止）、`BootstrapConstructInspireSolution`（初始化用：直接
以解法 SI 物化装配登录首体，RemoveNode 留空纯部署）、
`BootstrapDriveInspireEngine`（驱动专用引擎递归主循环直到 PDZ_End）。

### 8.3 脚本文件（编译链输入）

脚本源统一存放 `KRS/Data/KRS_Solution/`（格式约定：`.lan`=语言文件、`.pi`=参数文件；与内核 `SolutionBootstrap.lan/.pi` 同址同惯例）。源文件地址经自举库源文件记录对象 `KRS/Bootstrap_KRS/131078~131081.txt` 登记（自举空间质量镜像 `00 FF 06`→GBK 显示名、`00 FF 0E`→`../../KRS/Data/KRS_Solution/…` 路径；ISID/ISIMI 占用区间已扩至 {131072,131081}）。

| 文件 | 角色 | 节点 |
|---|---|---|
| `BootstrapInspireLoop.lan` | 主循环体（单文件自替换） | `BootstrapCatchInspire → BootstrapConstructSolution → BootstrapInspireRearm` |
| `BootstrapInspireLoop.pi` | 循环参数 | Engine/BSDM/ACM/BCR/Produced/LoopKey/Rearmed |
| `BootstrapInspireInitialize.lan` | 初始化脚本 | `BootstrapLoadInspireDictionaries → BootstrapConstructInspireSolution → BootstrapDriveInspireEngine` |
| `BootstrapInspireInitialize.pi` | 初始化参数 | CoreKRSD/EES/LoopSolutionSI/Engine/ACM/Count/Produced |

- 循环语义（单文件自替换）：初始化脚本产出主循环首体登录专用引擎；
  循环体尾节点 `BootstrapInspireRearm` 在有未处理启发父问题时，以主循环键
  （`0x28103`）登录新的循环入口挂起节点——下一轮捕获-分派把它替换为新的
  循环体（循环体的字典条目=循环体自身）；无启发问题时不再登录，图排空后
  专用引擎 `PDZ_End` 终止。
- `BootstrapCatchInspire` Domain[0] 兼容两种形态：直接问答流图元素，或
  专用引擎元素（脚本侧经 EES 检索信息只能拿到引擎——内部取
  `KRSPDZ_QuestionMap` 槽）。

### 8.4 已修复缺陷（本轮）

- `BootstrapEnsureInspireContext` 引擎登记：`PutElementEnvironmentSearcher`
  的 `&=` 曾把本地 Engine 移空，随后 `GetEleOrder(Engine, KRSPDZ_QuestionMap)`
  空指针解引用——改为 `CopyElementFunction` 深拷贝入槽。
- `SolutionFactoryConstructRealityInformation` 递归对**空参数树**
  （空 DomainTree/RangeTree——合法脚本构造）把 Size=0 当假叶子读槽 1，
  空 KeySpace 越界——补 `NullElementSetTest` 守卫产空叶子。
### 8.5 知识库多分支候选与专属筛选解决方案协议（`0x28102` / `branch_filters.txt`）

为支持任意已有或新建知识库对同一父问题键（`ProblemKey`）提供多分支候选解决方案，并挂载该问题专属的筛选解决方案（`FilterKey`），自举层与服务沙盒共享统一的两阶段分支筛选闭环：

1. **声明与动态登记入口（零硬编码白名单）**：
   - **意向性对象协议**：`BootstrapIntentionalitySuperIndex::BootstrapInspireBranchFilter = 0x8102`（`SI = 0x20000 + 0x8102 = 164098`），知识库基础信息对象挂该质性指向的条目对象 `CannedData` 存放 UTF-8 TSV 分支清单；
   - **文件清单自动扫描**：`KRS/<Lib>_KRS/branch_filters.txt`（每行 `ProblemKey \t FilterKey \t CandidateStem \t ArchiveSI \t ParamName \t SymbolValue \t NextKey`，无专属筛选方案时 `FilterKey` 填 `-`）；
   - **运行时/工坊动态 API**：`sandbox.branch.register` 与 `sandbox.branch.clear`。
   - **动态段归档发现**：`BootstrapAttachInspireSolutionsFunction` 通过 `FilterSegFolderDynamic` 动态探测 `KRS/*/` 目录下的 `<Base>.txt` / `merged.txt`，支持任意新知识库段基址归档挂接。
2. **每问题独立 `BEPD` 候选页与初始休眠约定**：
   - `BootstrapBranchFilterPopulateBSDM` 为每个 `ProblemKey` 分配专属 `BSDM` 页超索引 `0x28400 + slot`；多候选或绑定了 `FilterKey` 的条目统一初始化 `BEPD_AllowLoad = false`（仅单候选无筛选时直通 `true`），`CandSLM` 通过 `&=` 直接移交所有权给 `BEPD` 行，旧替换页收入退休队列防视图悬空。
3. **两阶段条件启发筛选门控（`BootstrapBranchFilterGateNode`）**：
   - **阶段 1（投递筛选方案）**：捕获扫描首次遇到就绪的多分支父问题节点时，先将该问题专属 `BEPD` 页全部 `AllowLoad` 复位为 `false`，以 `AllowDup=1` 向 `Pending` 链投递 `FilterKey` 启发占位并深拷贝父问题 `DomainTree`（使筛选方案经 `BsBindParentNodeParameters` 直接继承调用方实时位置参数绑定），同时将已被 `PushBack` 晋升至 `0x102`（`Tractable|Inspire`）的父问题节点安全停靠回 `Pending` 链（`0x103`），防止筛选轮次中 `AllotPD` 提前摘出父节点；
   - **阶段 2（筛选落定与构建收敛）**：专属筛选方案执行计算（如算符比对、范畴归属探测 `CategoryBoundaryCheck`、区间整除阈值 `UIntDiv` 等）后调用既有公开映射 `FilterApplyAllowLoad`（`Mode 4`，支持 `DictRef` 直接传 `ProblemKey` 字符串流并匹配嵌套 `{ParamName, Value}` 对）打开唯一命中分支 `AllowLoad = true`；筛选链全部落定后门控放行父问题节点（若筛选未放行任何分支则自动回退 `EES` 实时静态判据 / 首条候选防死锁），由专属 `BEPD` 页优先于 `SMIMD` 交付选中分支 `SLM` 完成子图替换，并在链尾经 `BootstrapSemWatchChain` 自动释放父问题信号量。
4. **筛选方案 `.pi` 编写铁律**：
   - 图 1 形参槽一律声明为 `Login`（构建期由 `BsBindParentNodeParameters` 重绑为调用方 `Common` 槽，避免懒编译播种覆盖调用方实参）；
   - 所有内部 `Login` 中间/输出变量一律使用自命名 `String <VarName> Unlimited Login`（列名与槽键同名），严禁多个 `Login` 变量共用 `UInt 0` 或与 `Common` 常量 `"0"` 撞键。

