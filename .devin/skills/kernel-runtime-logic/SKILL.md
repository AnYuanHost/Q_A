---
name: kernel-runtime-logic
description: Q_A 系统内核基础运行逻辑——内核启动与环境构造、EES 资源挂载、知识库（KRS）意向性对象存取与增删改同步、脚本语言编译/加载、零轮询机（KRSPollingDrivenZero）启动与解决方案解释执行
triggers:
  - user
  - model
allowed-tools:
  - read
  - grep
  - glob
---

# Q_A 系统内核基础运行逻辑

本 Skill 封装对 `Fast_CMD` 项目逆向梳理出的内核运行知识。所有结论以源码为准，关键位置：`Fast_CMD/h.cpp/`、`Initialize_CMD.cpp`、`Main_CMD.cpp`、`Intentionality_CMD.cpp`、`Dictionaries_CMD.cpp`、`Solution_CMD.cpp`。

## 1. 内核启动序列

入口 `MainCMDFunction`（`Main_CMD.cpp`）固定序列：

```
InitializeStaticEnvironmentElement   // 静态设施：ESM库序/名称序/递归超索引/检索器
MainInitialize                        // 构造 Environment 元素序（见 §2）
InitiatorProcedureMain                // 从 KRS 恢复：字典 + 超索引管理器
                                      // + CoreKRSInitializeManagement：构造内核
                                      //   字典/管理器本体并注册进系统语境
ConstructEnvironmentMain              // 引用码读取资源 → 固化到 Environment 槽位
                                      // （字典/管理器槽固化为共享视图）
LoadCoreKRSManagement                 // 依赖序 DFS 装载+挂载各知识库语境
MainCMDMain                           // 主菜单循环；退出段先
                                      // CoreKRSUnloadDictionaries（依赖持久化+卸载语境）
                                      // 再提示 Update（Yes → UpdateCoreKRSManagement 落盘）
MainRecycle + RecycleStaticEnvironmentElement  // 系统语境 Get 取回 KRSPDZ/管理器/字典
                                               // 本体 → Release + Logout 摘键
```

**内核知识库管理的系统语境化**：字典（CoreKRSDictionaries）与管理元素
（CoreKRSManager）**本体驻留系统 8Bit SubEES**（语境 SI=0，引用码
`Quote_CoreKRSDictionaries=10` / `Quote_CoreKRSManager=11`，本体 `&=` 移交）；
`Environment::CoreKRSDictionaries=6` / `CoreKRSManager=7` 槽仅存共享**视图**。
装载/卸载/落盘/释放统一由 MainCMD 编排（`Load/Update/Unload +
MainRecycle`），`CoreKRSManagerCMDMain` 界面只取环境槽视图操作、
不再构造/注销/装载/卸载。DictionariesCMD 的 Load ISID 菜单已移除
（Initiator 已完成）。

**新写内核模块/功能时遵循同一顺序**：先确保依赖在 EES 中已登记（`Login+Put`），再用引用码 `Read` 取用；新增系统资源须在 `Initialize_CMD.h` 的 `Environment` 命名空间加槽位常量，并在 `MainInitialize`/`ConstructEnvironmentMain` 中登记。

### 标准启动项目 Q_A_Start（非交互启动流程）

独立 exe 项目 `Q_A_Start/`（VS 启动项目），`Q_A_Start::StandardStartup`（`h.cpp/Startup.cpp`）：

```
InitializeStaticEnvironmentElement → MainInitialize → InitiatorProcedureMain
→ ConstructEnvironmentMain                                    // 同交互版前四步
→ LoadCoreKRSDictionariesCMD({字典SI, 字典, 管理器})          // 内部依赖序 DFS 挂载
→ 定位启动解决方案 → 物化 → SolutionFactory 装配 → KRSPDZ 执行
→ CoreKRSUnloadDictionaries → IntentionalityCMDUpdateMain
→ UpdateCoreKRSDictionariesCMD → MainRecycle → RecycleStaticEnvironmentElement
```

- **依赖序 DFS**：`CoreKRSEnsureKRSContextDependFirst`（Dictionaries_CMD.cpp）——Visited 序判重防环，先递归挂载登记项 DependOrder 声明的依赖库，再 `CoreKRSEnsureKRSContext` 挂载自身；单项失败不中断其余项。
- **启动解决方案定位**：`argv[1]`=解决方案超索引 UInt 显式指定；否则 `CoreKRSReadStartupSolution` 读**内核**登记项基础信息实例的 `CoreKRSStartupSolution`(78) 槽质料。
- **物化/执行** `KRSStartLoadSolution`/`KRSStartExecuteSolution`：原交互版 `LoadSolutionExecuteCMDMain`/`SolutionExecuteExecuteCMDMain` 的非交互等价（SI 参数化、无 cin/getchar）。新增两处交互版没有的健壮性：对象 `IntentionalityObjectSetTest` 校验 + 每槽 `Select≠UINT_MAX` 校验（传错对象不再越界崩）；全部失败/异常路径统一 Cleanup（视图 Zero + 拥有元素 Release）。
- **cwd 自锚定**：`MainCpp.cpp` 的 `GetModuleFileNameA`+`SetCurrentDirectoryA` 锚到 exe 目录（`x64\<Config>`，两级深），与 Test/Q_A_MCP 同款；`vcxproj.user` 另设 `LocalDebuggerWorkingDirectory=$(TargetDir)`。
- VS 启动项目记录在 `.vs/Q_A/v18/.suo`（二进制，`StartupProject=` UTF-16 GUID 记录）。

## 2. Environment 槽位与 EES 注册表

`Environment` 命名空间（`Initialize_CMD.h:6-14`）——长度为 10 的元素序：

| 槽位 | 内容 |
|---|---|
| 0 `EES` | 元素环境检索器（系统注册表本体） |
| 1 `KRSPDZ` | KRS 轮询驱动零（脚本执行引擎） |
| 2 `CoreKRSSuperIndex` | 知识库子检索器超索引 |
| 3 `IntentionalityManager` | 意向性超索引管理器（超索引分配器） |
| 4 `SystemSuperIndex` | 系统子 EES 超索引 |
| 5 `AddressCreater` | 地址生成器管理器 |
| 6 `CoreKRSDictionaries` | 内核知识库字典（视图，本体在系统语境） |
| 7 `CoreKRSManager` | 内核知识库管理元素（视图，本体在系统语境） |

**引用码协议**（`SubEES_8Bit.h:15-28`）：超索引 0 = 系统 8Bit SubEES，其内 8Bit 码映射系统资源：

```
1=EES自身  2=ElementEnvironment  3=KRSPDZ  4=SolutionManager
5=IntentionalityAllotor  6=CoreKRSSuperIndex  7=AddressCreaterManager
8=SystemSubEESSuperIndex  9=FirstContextSuperIndex
10=CoreKRSDictionaries  11=CoreKRSManager
```

**标准存取模式**（全项目通用，照抄即可）：

```C++
Element ParaOrder;
GetUIntElement(UIntElement) = 3;
UIntNewElementOrderFunction(UIntElement, ParaOrder);

GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;   // 通常 UInt 0 或 ApplySubEESSuperIndex 所得
GetEleOrder(ParaOrder, 1) |= _8BitElement;             // Get8BitElement = Quote_xxx
GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);

ReadElementEnvironmentSearcherFunction(ParaOrder, Target);   // 读
// Login + Put = 登记；Get + Logout = 注销
```

## 3. 知识库（KRS）信息模型

- **持久化单元 = 意向性对象**（`IntentionalityObject`）：`<意向性类型超索引, 信息元素>` 有序对表。
- **存取 API**：`SelectIntentionalityObject`（按类型超索引查槽返回序号，未找到=UINT_MAX）、`Read/Get/Put/Add/RemoveIntentionalityObject`。
- **固定槽位**（`Intentionality_SuperIndex.h:48`，基址 `ISIOffset=0x10000`）：
  - `CannedData=2` 通用数据载荷、`ShowStream=4` 显示名、`SIIDI=3` 超索引字典、`ISIMI=0` 管理器信息
  - `QAFMSMI/NSI/ILI/DI=5~8` 问题流图四件套（映射信息/节点状态/内链/定义域参数）
  - `SBRQAFM=9 / SARQAFM=10` 前/后递归问题流图；`SRPI=11 / SLIPI=13 / SLOPI=25 / SRCI=15` 递归参数/登录参数/登出参数/上下文信息；`SolutionInformationManager=39`
- **持久化路径**：`IntentionalitySuperIndexToTxtAddress` → `..\..\KRS\KRS_Base\<UInt>.txt`（**相对进程工作目录**，cwd 必须距仓库根 `Q_A` 恰好两级，否则内核启动即因文件缺失而崩/读空）。`Test.exe`/`Q_A_MCP.exe` 的 `main` 已 `SetCurrentDirectory(exe_dir)` 自锚定；`Bootstrap_Base.exe` 未锚定须手动保证 cwd。
- **超索引分配器** `IntentionalitySuperIndexManager`：分页空闲区间管理器；`*WeightedScreen` 加权选页选位、`Select` 反查 `<页,页内位置>`、`MergeOrder/LogoutMerge/MergePage/Subsection` 维护区间、`UpdateParameter` 重算页参数。

### 知识库公开能力模型（CoreKRSBaseInformation / 符号表质性）

- **三个新意向性对象常量**（`Intentionality_SuperIndex.h`，均位于命名空间 `IntentionalitySuperIndex`）：
  - `CoreKRSElementTable = 75`：**动态链接库符号表**质性——挂接"可查询 DLL 公开信息"的符号表实例对象（符号名 → CannedData 信息条目）。
  - `CoreKRSMapTable = 76`：**通用映射检索符号表**质性——挂接该知识库对外提供的映射信息符号表实例（映射键 → CannedData 信息条目）。
  - `CoreKRSBaseInformation = 77`：**知识库基础信息**类型对象——不是槽标签，而是"基础信息实例"的归属类型标记。
- **每个内核知识库构建时**应在内部字典申请一个「基础信息实例对象」：
  ```
  基础信息实例对象（每库一个，库构建时在内部字典申请）
    ├─ 质性 E_Belong_S ──> 质料 CoreKRSBaseInformation(77)   // 声明"该对象属于知识库基础信息"
    ├─ 质性 CoreKRSElementTable(75) ──> 质料 动态链接库符号表实例超索引
    └─ 质性 CoreKRSMapTable(76)    ──> 质料 通用映射检索符号表实例超索引
  ```
- **符号表实例对象**与 CannedData 同构：表内序偶 `{符号/键质性 → 质料}`，具体信息（DLL 符号名→公开地址、映射键→检索结果）存于符号条目的 `CannedData` 槽。
- **查询语义**：定位某库公开能力 = 先找到该库基础信息实例（`E_Belong_S → CoreKRSBaseInformation` 反向定位）→ `Read(ElementTable/MapTable)` 得符号表实例 → 遍历符号条目取 `CannedData`。
- 与 `CoreKRSDDllAddress=55`（单个 DLL 地址槽标签）、符号化符号表 `0x8100/0x8101`（内部跨库引用占位，见 §7）**区分**：75/76 是"整张公开符号表"的质性，属库对外接口层。

### 基础信息实现（登记项槽 + 桥接 + DEM 持久化）

- **登记项新增 `CoreKRSD_BaseInformation = 3` 槽**（`CoreKRSD_OrderSize` 3→4，`KRS_Lib/CoreKRS_Manager.h`）：存该库基础信息实例超索引，仅驻留内存、不随字典序列化（与 Context/DependOrder 一致）。访问器 `Read/Get/PutCoreKRSDictionariesBaseInformation`（照 Context 三件套模式；Release 增加槽释放）。
- **挂载时装填**：`CoreKRSEnsureKRSContext` 新建语境分支（Translate 后）调 `CoreKRSScanBaseInformation`（`Fast_CMD/Dictionaries_CMD.cpp`）——按 **ISID 项格式 `[0]=区间数, 每区间 2 元素 {起始,末尾}`**（不是 3 元素/项！）遍历本库全部对象，读对象须**显式传挂载返回的 ContextSI**（环境序引用不是本库语境），并 try 包读（ISID 区间可能含缺文件对象，`ReadElementEnvironmentSearcher` 对未注册 SI 抛异常）；命中 `E_Belong_S → CoreKRSBaseInformation` 实例后 `Put` 进登记项槽。
- **桥接三函数**（`KRS_Lib/CoreKRS_Manager.cpp`，Domain 显式传 KRSOffset，不依赖 CMD 全局切换）：
  - `CoreKRSReadBaseInformationElementTable`：{offset, 字典, 登记SI, EES} → 基础信息实例（经登记项槽）→ 读 `CoreKRSElementTable` 槽 → 输出符号表实例超索引（**深拷贝**）。
  - `CoreKRSLoadElementTable`：{offset, 字典, 登记SI, EES, WinDll, 表实例SI} → 读表实例 CannedData 流 → `DataToDllElementManager` 重建 `{符号名,类型码}` → `SetDllElementManagerDll` + 逐符号 `GetElementFromWinDll`（GetProcAddress）重解析 → 拥有 DEM。
  - `CoreKRSSaveElementTable`：{offset, 字典, 登记SI, EES, 表实例SI, DEM} → `DllElementManagerToData` 序列化 → 读表实例对象并**深拷贝副本**再变异（视图变异破坏 SubEES 共享存储）→ 替换/追加 CannedData 序偶质料（`Release` 旧流 + `&=` 新流）→ `PutElementEnvironmentSearcher` 写回。
- **符号表实例对象格式**：`{CannedData(库offset+2) → DllElementManagerToData 流}`；流 = `[u32 项数][{u32 符号名长}{符号名}{u32 类型码}×N]`。**解析地址（GetProcAddress 产物）不落盘**——重启经 Load 按 WinDll 重解析。
- **DllElementManager 结构**：`DEM_OrderSize` 2→3，新增 `DEM_ElementCategory`（类型码槽，由 `DictionariesConstructDllElementManager` 从 IMM 拷贝、随 ToData 落盘、Release 释放）；`DllElementManagerToData`/`DataToDllElementManager`（DataTo 值域须为已 New 的空 DEM，Element 槽留空待解析）。
- 已端到端验证（内核+2 插件库）：装填命中→桥接读得表实例 SI→Load 重建 DEM（End=1, WinDll 句柄非 0）→Save 写回（文件字节与原始一致）。

## 4. 增删改同步流程（登录/注销/编辑/写回）

- **登录新知识** `IntentionalityCMDRecursionLogin`（`Intentionality_CMD.cpp:111`）：管理器加权选位 → 按 LoginFeature 切分空闲端点或页间合并（必要时递归 `RecursionLogout` 挤出项）→ `UpdateParameter` → CoreKRS SubEES 下 `Login` 超索引并 `Put` 空对象 → 新编号即 UInt。
- **注销** `IntentionalityCMDRecursionLogout`（`:385`）：`ISMSelect` 定位 → LogoutFeature 三分支归还区间（合并/拆分/端点扩缩，可递归再登录再注销）→ EES `Get` 出对象 `Release` + `Logout` → `UpdateParameter`。
- **单对象编辑** `IntentionalitySingleManageCMDMain`（`:1571`）：EES `Get` 副本 → Add（对象内无此意向且超索引已注册才 Add）/ Delete（Select→Remove）/ Reconstruct（Get 旧信息→Release→按输入重建 Stream/SuperIndex/SuperIndexOrder→Put）→ 退出时 `Put` 回 EES（写穿）。
- **写回持久层**：`IntentionalityCMDUpdateMain`（`:741`）序列化管理器+各页 EmptyOrder 进各对象 `CannedData` 槽；`UpdateIntentionalitySuperIndexDictionaries`（`Dictionaries_CMD.cpp:111`）重建字典写回 SIIDI 对象并 `FstreamPut` 落盘。**规则：任何修改意向性对象/管理器的操作结束后都必须 UpdateParameter + 退出时写回 CannedData，否则重启丢状态。**

## 5. 脚本语言编译（Solution Language）

菜单 `SolutionCMDMain`（`Solution_CMD.cpp:39`）。编译/登记脚本流程：

1. `Load Manager`：`FstreamConstructSolutionLanguageExplainManagerMap` 从语言定义 txt 构造 `SolutionLanguageExplainManager`（`SL_FirstMap`/`SL_SecoundMap` 两张节点序图 + 参数/登录/登出信息 + `SL_MPContext`）。
2. `Load Parameter`：`FstreamConstructSolutionParameterInformation` + `Transform`。
3. `Update Manager`：`SolutionLanguageExplainManagerConstructLoginOutDictionaries`。
4. `Select Solution Intentionality`（`:571`）：校验目标意向性档案完整性——SBRQAFM/SARQAFM 各指向含 QAFMS\* 四件套（均带 CannedData）的图对象，SRPI/SLIPI/SRCI 指向 CannedData 对象；全过才设为当前脚本。
5. `Update Solution Intentionality`（`:1015`）：`SolutionLanguageNodeOrder{MapInformation,State,InsideLink,DomainParameter}ToData` 把两张图四件套序列化，逐个 `Put` 回各 QAFMS\* 对象 CannedData 槽——即编译结果回写 KRS。

## 6. 零轮询机启动与解决方案解释执行

`SolutionExecuteCMDMain`（`Solution_CMD.cpp:8152`）两步：

**Load Simple Solution**（`:7747`）——从 KRS 物化解释管理器：

```
脚本意向性 → SolutionInformationManager 槽 → 信息对象
  → SBRQAFM/SARQAFM 图对象 → 各自 QAFMS* 子对象 CannedData 流
    → DataConstructSolutionLanguageNodeOrder{MapInformation,State,InsideLink,DomainParameter}
      重建 SL_FirstMap / SL_SecoundMap
  → SRPI/SLIPI/SLOPI/SRCI → DataConstruct* 重建
      SL_MapParameter / SL_LoginInformation / SL_LogoutInformation / SL_MPContext
```

**Execute**（`:8065`）——装配 SolutionFactory 并启动引擎：

```C++
NewSolutionFactoryFunction(EmptyElement, SolutionFactory);
SetSolutionFactorySolutionInformationFunction(解释管理器, SolutionFactory);
SetSolutionFactoryQuestionFlowMapFunction(KRSPDZ_QuestionMap, SolutionFactory);
SolutionFactoryCopyParameterInformationFunction(EmptyElement, SolutionFactory);
FirstContextConstructCMDMainFunction(Domain, SF_ContextDictionaries);  // Quote_FirstContextSuperIndex 填上下文
SolutionFactoryNewSolutionFunction(EmptyElement, SolutionFactory);
SetSolutionFactoryAddressManagerFunction(AddressCreater, SolutionFactory);
SolutionFactoryAskAddressFunction(EmptyElement, SolutionFactory);
SolutionLanguageParameterDictionariesNormalInformationFunction(EmptyElement, SF_ParameterDictionaries);
SolutionFactoryConstructSecoundNodeOrderFunction(EmptyElement, SolutionFactory);
SolutionFactorySetSolutionInformationFunction(EmptyElement, SolutionFactory);
SolutionFactoryConstructLoginOutFunction(EmptyElement, SolutionFactory);
SolutionFactoryGetSolutionFunction(SolutionFactory, SolutionElement);
LoginKRSSolutionManagerFunction(SolutionElement, KRSPDZ_SolutionManager);
KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, KRSPDZElement);   // 启动递归主循环
```

`KRSPDZ` 在 `MainInitialize` 时已装配：ThreadMap + QuestionMap + RecursionMap（内建 Pending 递归节点，前驱序 `{0,1}`，状态 `PDZ_AskReplace`）+ EES 映射检索 + AddressCreater。

## 7. 脚本分支与循环表达：空父任务节点 → Pending 捕获 → 子任务替换

脚本语言（Solution Language）**没有直接的分支/循环语句**——控制流通过「挂起父任务节点 + 自举匹配替换」实现（`Bootstrap_Base`，详见 `Bootstrap_Base/MD/`）：

**开发规则**：需要在脚本中实现分支或循环时，不要在节点图里静态展开分支路径，而是**在进入分支/循环的位置放置一个空的父任务节点**（不含可执行映射，仅携带 MapInformation + 参数树的可匹配占位节点）。该节点进入问答流图后处于 `Pending` 挂起态，随后由捕获-匹配-替换链处理：

```
脚本节点图（含空父任务节点）
   │  节点入图 → 无可执行 Map → 进入 Pending 等待队列
   ▼
BootstrapCatchInspire（捕获）：遍历 QFMap 的 Pending 节点
   → 对每个挂起节点，在 BSDM（解法字典管理器）登记的各字典中查询
     "该父任务应替换为什么子任务"（解法信息/解释管理器索引）
   │  Range = <捕获节点, 解法信息>
   ▼
匹配判断：SingleMatchMain（单节点父任务，线性扫）
         / SolutionMatchFactoryMain（多节点父任务子图，分层枚举）
   → MapInformation 类型初筛 + DomainTree/RangeTree 参数树绑定
   │  判断通过 → 命中该挂起节点应展开的子任务解图
   ▼
BootstrapConstructSolution：由 <节点, 解法信息> 构造 SolutionFactory
   → SetSolutionFactoryMatchMap(节点序) + SetSolutionFactorySolutionInformation
   → CopyParameterInformation → NormalInformation 参数字典规格化
   │  生成 Solution → LoginKRSSolutionManager → KRSPDZ 递归执行
   ▼
结果：下一次循环体 / 被选中的分支子图被加载进问答流图继续执行
```

要点：
- **空父任务节点的 MapInformation 就是"该执行什么"的查询键**——分支/循环体的具体子图不内联在脚本里，而是由 BSDM 中登记的字典按匹配结果动态提供；同一父任务节点可因参数绑定不同而展开为不同子任务（条件分支），或被重复展开（循环体再入图）。
- 字典须先 `LoginBSDMDictionariesManager` 登记进 BSDM，`CatchInspire` 才查得到；解法管理器（SolutionLanguageExplainManager）即字典值侧的内容。
- 父任务是单节点时用 `SingleMatch`（O(N) 线性），多节点连通子图才用 `SolutionMatch` 分层同构枚举——写脚本时优先把父任务设计成单节点占位。
- 参数树的"假叶子"约定（OrderedPair 但 Size=0）见 Bootstrap_Base/MD/00；绑定冲突抛 `throw Element` 空元素异常。

## 8. 参数注册时机与常量模式（脚本语言开发规则）

解决方案子任务所需参数的**注册必须发生**——默认由内核在加载解决方案实例时完成（`SolutionFactoryConstructLoginOut` 按 `SL_LoginInformation`/`SL_LogoutInformation` 生成 Solution 的登录/登出序偶）。但**允许经其他途径提前注册**，典型场景是需要预处理的情况：

- **规则**：无论注册走哪条途径，时机都应落在 **SolutionFactory 生成具体解决方案实例**这一步（装配序列中 `CopyParameterInformation`→`NormalInformation`→`ConstructSecoundNodeOrder`→`ConstructLoginOut` 之间）。早于工厂装配注册 = 语境尚未就绪；晚于生成 = 子任务节点展开时参数未就绪。
- **二次加工点**：工厂把 `SL_MapParameter`（SLPD 参数字典）拷贝到 `SF_ParameterDictionaries`、`SL_MPContext` 拷到 `SF_ContextDictionaries`，随后 `NormalInformation` 做规格化（每个 `BIType≠Empty` 的参数把 `BaseInformation` 拷入 `Information` 槽）。若参数名在目标语境中会重复，就需要一个**信息加工解法**（本身也是一个脚本/解决方案）来指明加工任务如何完成——例如按语境对 `ParameterName` 做自由加工（加前缀/改写），使同名参数在不同语境下不冲突。
- **扩展点**：信息加工步里可以挂额外操作——在完成名称加工的同时**完成参数注册**，并对「语境+参数名」键对应的元素做构造/初始化等附带操作。

### 常量模式（Common 参数）

常量就是该模式的标准用法——在脚本参数语言中按此填写 SLPD 条目：

| SLPD 槽 | 常量写法 |
| --- | --- |
| `SLPD_LoginOutState` | **`Common_Type`（=2，Loginout 枚举：Login=0/Logout=1/Common=2/LoginOut=3）**——不参与登录/登出调度 |
| `SLPD_BIType` | 对应的基础信息类型（`DomainInformationTypeName`：String=0/UInt=1/SuperIndex=2/Bool=3/Empty=4） |
| `SLPD_BaseInformation` | **常量值本体** |
| `SLPD_ParameterName` | 可留空——由二次加工自动分配 |

**运行行为**：解决方案工厂做参数名二次加工时，常量自动获得分配的名称 → 完成注册 → 以「语境+分配名」为键的元素被构造并按 `BaseInformation` 中的常量值初始化——之后脚本节点按普通参数引用即可。

### 参数注销模式（空映射任务 → 注销字段）

从脚本语言中注销参数的表达法——**不要直接调注销原语**，按「挂起任务 → 匹配替换 → 解决方案注销字段」的既定机制走：

```
任务完成处放一个空映射任务节点（无映射可执行，仅作挂起占位）
  ├─ 节点参数 = 需要注销的全部参数            // 参数全带上，供匹配/登记
  ▼
节点入 Pending → BootstrapCatchInspire 捕获 → BSDM 字典查询 → 匹配通过
  ▼
BootstrapConstructSolution 生成解决方案：
  ├─ 子任务同样是一个空映射任务，但不带任何参数      // 注销动作本身无参数
  └─ 所有待注销参数填入解决方案的注销字段
     （解释管理器 SL_LogoutInformation → 工厂装配出
       Solution_LogoutElement 平铺序偶 {语境地址, 参数信息}）
  ▼
KRSPDZ 加载该解决方案 → SolutionLoginOutKRSElementEnvironmentSearcher
  逐序偶调 KRSPDZ_EES_Logout（LogoutElementEnvironmentSearcher）
  → 自动完成注销
```

**关键警告——注销 ≠ 释放**：`LogoutElementEnvironmentSearcher` 只把变量从总元素环境检索器（EES/对应 SubEES）中**摘除注册键**，**不会释放对应的元素**。因此在发起注销任务之前，必须**显式完成各元素的释放工作**（先经释放型映射/任务把元素载荷 `Release`，再走空映射注销任务摘除注册）；否则元素成为 EES 外的孤儿内存（泄漏）。

## 9. 设计理念与启发性父问题（脚本语言开发元规则）

**关键理念：任务拆碎、分散实现**——前面各节的分支/循环（§7）、参数注册/常量/注销（§8）体现同一模式：脚本语言本身**不硬编码控制结构与内建动作**，而是把任务拆成挂起父任务节点，分散交予已有机制（Pending 捕获 → BSDM 字典查询 → 匹配判断 → 解决方案替换 → KRSPDZ 执行）逐个兑现。**评估和设计任何一个脚本语言要完成的任务时，都按此理念发问**：该任务能否表达为「挂起节点 + 字典登记的解法 + 匹配替换」的组合？能，则不应做成语言级特性。

**启发性父问题（元决策的任务化）**：在匹配问答流图和加工解决方案的过程中，决策本身也表达为启发性的父任务节点——典型决策点包括：

- 是否按匹配结果确定使用哪个**解决方案模板**；
- 如何对参数的**基础信息做二次加工**（见 §8 加工点）。

这些决策点通过**加载对应的解决方案**实现：把启发性父问题替换为「用于判断该用哪个解决方案 / 如何二次加工参数」的子问题——即元决策也走同一套「挂起→捕获→匹配→替换」链路，不在引擎里写死策略。

**对自举构建的硬依赖**：启发性父任务只能由自举构建的流程抛出（它产生于匹配/加工过程内部，不是脚本作者手写的静态节点），因此：

1. 这类「元决策」解决方案必须把自身**登记进自举构建的字典管理（BSDM）**——`CatchInspire` 只查已登记字典，未登记的解法不可被捕获替换；
2. 使用/产生启发性父任务的知识库，其 KRS 登记项**应声明对自举构建知识库的依赖（DependOrder）**——保证挂载顺序正确（自举库先挂）且跨库质性查询可达启发性父任务所需的类型对象。

## 10. 已知源码缺陷（写相关代码时注意）

- `SolutionLanguageCMDMainFunction` 菜单 case 5 缺 `break` 落入 case 6（`Solution_CMD.cpp:140`）。
- `Logout/Select/UpdateCoreKRSDictionariesCMD` 为 `return false` 空实现（`Dictionaries_CMD.cpp:447-466`）。
- `Intentionality_Manager.h` extern `CreateCannedDataIntentioanlityObject` 与 cpp 定义 `CreateCannedDataIntentionalityObject` 拼写不一致。
- `LogoutPageIntentionalitySuperIndexManagerFunction` 末尾 `PageNumber++` 疑似应为 `--`。

### KRS 子检索器语境生命周期（Load/退出 对称管理）

- `LoadCoreKRSDictionariesCMDFunction` 装载字典后逐登记项调 `CoreKRSEnsureKRSContext`：
  链可解析且语境槽空 → `ApplySubEESSuperIndex`+`LoginSubEESEES`+`SystemLogin` 分配
  超索引子检索器并装载 ISID 全部对象，SI 写回登记项语境槽；已挂载（探测命中）→ 复用。
- `CoreKRSManagerCMDMain` 退出时 `CoreKRSUnmountAllDictionaries` 逐登记项按语境槽 SI：
  `SystemLogoutIntentionalitySuperIndexDictionaries({语境SI,ISID},EES)` 逐对象
  Get+Release+Logout 清空 → `LogoutSubEESEES({语境SI,EES},SubEES)` 摘除 →
  `ReleaseSuperIndexSubEES` 销毁 → `GetCoreKRSDictionariesContext` 清槽。
  **内核语境 SI 项必须跳过**（属系统资源）。
- `LogoutSubEESEES` 的 Domain={语境SI, EES}（`EES[SubEESEle=1]`=EESSubEES 序，
  两常量同值），Range 接管摘出的子检索器元素，需自行 `ReleaseSuperIndexSubEES`。
- `SystemLogout` 按 ISID 连续区间逐 SI Get/Logout——区间内空洞或未注册 SI 会
  throw Element(OrderOut)；菜单级清理应包 try/catch 保证注销步骤仍执行。
- 管理界面 `Show`/`Select` 等显示项结尾有 `getchar();getchar();` 暂停——
  管道驱动测试时每个显示项后须补一个 `\n`，否则下个数字会被 getchar 吃掉
  造成菜单输入错位（曾因此误触发 Login 污染 65558/ISID，须 git checkout 恢复）。

### 跨知识库质性三级查询与依赖自动持久化

- Add 意向性序偶时质性 SI 必须"在环境中可查询到"（对象挂载于可及语境）。
  `IntentionalitySingleManageCMDAddIntentionalityMain`：ISM 分配查询 miss →
  `CoreKRSQualitySelectCMDFunction({CMDDomain, QualitySI}, UInt)` 三级定位。
- `SelectCoreKRSQualityContext`（KRS_Lib）查序：自身语境（当前
  Quote_CoreKRSSuperIndex 值）→ 内核语境（Environment::CoreKRSSuperIndex，
  ≠自身才查）→ 自身登记项 DependOrder DFS。全部走 `SelectSuperIndexSubEES`
  非异常探测；命中返回 {命中语境SI, 命中登记项SI}。
- 自身登记项反查：遍历 `CoreKRSDictionaries` 找 Context==当前语境的项。
- 命中依赖链外部库（HitEntrySI 非空且≠自身）→ 自动 `LoginCoreKRSDepend`
  记运行时依赖（内存）；**持久化延迟到菜单退出**——UnmountAll 对每项
  `CoreKRSPersistDependOrder`（入口→启动信息实例→EnsureDependInstance
  无则新建→WriteDependInstance 重写依赖流）——必须在内核引用恢复后执行
  （EnsureDependInstance 经 Quote_IntentionalityAllotor 分配实例 SI）。
- Manager 退出顺序：先 `CoreKRSUnmountAllDictionaries`（依赖持久化+语境清理）
  再 `UpdateCoreKRSDictionariesCMD`（全量落盘含新依赖实例/ISID 推进）。

### 跨库质性/质料符号表（写回符号化 + 装载转译）

- 目标：插件库 A 的意向性对象若引用了依赖库 B 的质性/质料 SI，落盘时把该
  SI 换成 A 库自己的「符号占位对象 SI」，装载时按 A 的 DependOrder 序位置
  把符号还原为 B 的实际 SI——防止多个依赖库下相同裸 SI 值互相干扰。
- 挂接：A 库启动信息实例上 `ISIOffset+CoreKRSQualitySymbolTable`(0x8100)
  槽 → 质性符号表实例 SI；`+CoreKRSMaterialSymbolTable`(0x8101) → 质料符号表
  实例 SI。表实例序偶 = {符号占位 SI → 序{依赖序索引 u32, 目标 SI}}。
- 符号化 `CoreKRSSymbolizeKRSObjects`（单库界面 Update 时）：遍历本库 ISID
  对象逐序偶，质性/质料槽若为 SI 且**段≠内核段(1) 且 ≠本库段**，且
  `CoreKRSSegmentDependIndex`（按依赖项 ISID 首 SI 段匹配）命中 → 建/复用符号
  并把槽位换成符号 SI。**质料判定必须用段判定，不能用依赖语境 Select 探测**
  ——未挂载依赖的语境槽是内核兜底 SI，会误把指向内核对象的质料当依赖引用
  （曾写坏 65605 启动信息对象）。
- 符号 SI 由 `Quote_IntentionalityAllotor`（本库管理器）分配在本库段，故段判定
  天然跳过符号对象自身；表实例对象按 SI 显式跳过（IsTable）。
- 转译 `CoreKRSTranslateKRSSymbols`（挂载后）：遍历本库 ISID 对象，槽位命中
  符号表序偶 → 取 {dep-index, target-SI} 的 target 写回槽位（不探测语境，
  直接按依赖序位置换值）；表实例对象自身跳过。
- 写回流程：符号化 → `UpdateIntentionalitySuperIndexDictionaries`（全量落盘本库
  ISID 区间到本库文件夹）→ `CoreKRSRestoreSymbolized` 恢复运行时 SI 值。

### Element 所有权与析构陷阱（极易踩）

- `Element::~Element()` 在 `Size != 0 && KeySpace != nullptr` 时 `delete[] KeySpace`
  ——**每个局部 Element 变量都是 RAII 拥有者**。把视图指针塞进局部 Element
  （`ele |= 视图`、`ele.KeySpace = 共享指针+偏移`）后离开作用域即非法释放：
  MSVC Debug 堆上表现为**挂起死等**（看似死循环），Release 下是堆损坏。
- **序（ElementOrder）的释放不递归**：`KeySpace` 是 `char*`，子元素是字节
  overlay——`ReleaseElementFunction`/析构只 `delete[]` 数组，**不调子元素
  析构**。推论：序内 `|=` 视图随序消失安全（无需 Zero）；序内 `&=` 的
  **拥有元素会被泄漏**——必须显式 `ReleaseElementFunction(序内元素)` 或
  `&=` 取回再释放序（`CoreKRSManagerCMDMain` 的取回惯例即为此）。
- `ReleaseElementFunction` = delete[] + 置零；`ZeroElementFunction` = 仅置零
  不释放（视图清零标准操作）；对 `|=` 视图调 Release = delete 共享块 →
  源元素悬垂 double-free。
- 惯例：视图元素用完必须 `ZeroElementFunction(EmptyElement, ele)` 显式清零
  （Size=0 则析构跳过 delete）。`ReadElementEnvironmentSearcher`、
  `ReadIntentionalityObject`、`ReadCoreKRSDictionariesDepend`、
  `CoreKRSReadObject` 等 Read 系全部返回**视图**——调用方 Zero，不得 Release。
- `a &= b`（move）：b 的 KeySpace 移交 a 后 b 清零——b 析构安全；a 接管所有权。
- `a |= b`（quote）：浅拷贝视图——a 只是别名，Zero 解除，**不可 Release**。
- `CopyElementFunction` 深拷贝（新分配）——产出拥有元素，可 Release。
- `SelectIntentionalityObjectFunction` 的输出 Range 用 `GetUIntElement(Range)=地址`
  写入——**调用前必须 `NewUIntElementFunction` 预分配 4 字节**，否则写空指针崩。
- 符号化条目质料必须是**扁平字节** `[u32依赖索引|目标SI]`：`PutElementToFstream`
  只写 `[u32 size][裸字节]`，序元素作质料会把 Element 结构体（含指针+填充）
  原样落盘，重载后 KeySpace 是垃圾指针。

### 已修复（本次迭代）

- ~~EES 第 3 语境挂载崩溃~~：真凶是 `ReleaseCoreKRSDictionariesFunction` 内
  页索引 `midI % PageSize` 写错（应为 `midI / PageSize`）——`midI=2` 时越界
  访问 Order[2] segfault（字典只有 2 页）。与 SubEES 数量无关。
- 字典重复 Load 双重释放：`LoadCoreKRSDictionariesCMDFunction` 已加幂等
  （End≠0 直接 return）。
- 符号化/转译的 `TargetView` 视图析构 UB（4 处）与 `CoreKRSFindSymbol`/
  `_Reverse` 同类（2 处）——均已补 `ZeroElementFunction`。

### 已知问题（未修复）

- **`UIntToSuperIndexFunction`（Math_Base.cpp:402）段边界编码 bug**：当编码结果
  的中间字节恰为 256 时 `(unsigned char)256=0` 溢出，SI 编解码错误。受影响段：
  0x40000、0x50000 等（offset 高位字节后跟 0x00 的段）。安全段：0x10000、0x20000、
  0x30000、0x60000（编码中间字节=0xFF）。新插件库 offset 应选用安全段，
  避免 0x40000/0x50000。修复需重构 bijective base-256 编码（风险高，未动）。
- 新建插件库（New 流程）的页空序/ISIMI 元数据落盘不完整——文件里缺「已分配
  区间」尾部记录，重载重建的 ISM 分配起点与已用 SI 冲突（手工修数据可救；
  根治需 New 流程补写管理器元数据）。
