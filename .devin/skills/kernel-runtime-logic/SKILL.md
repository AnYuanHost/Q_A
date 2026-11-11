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

### 登记项信息：启动信息数据化（KRIR 记录，现行标准）

- **KRIR（现行）**：各知识库启动信息（名/文件夹/相对/字典SI/Dll/依赖/
  附属实例链）不再经意向性对象展开，统一为 KRIR 数据记录存入登记字典
  登记项 `CoreKRSD_StartupInfo` 槽（槽 4，`CoreKRSD_OrderSize` 4→5），
  随 `CoreKRSDictionariesToData` 序列化进字典对象（65558）CannedData
  持久化——**登记/注销/挂载/依赖持久化/合并只改管理字典的持久化数据，
  不调整内核意向性网络**；其他知识库在内核库中不再产生意向性对象
  （ISID/页末扩展仅做 SI 分配预留）。内核自身意向性结构不变。
- **字典流格式**：`[u32 登记数|0x80000000][u32 页容量][u32 扩容量]
  [u32 保留容量]` 逐项 `[u32 长, 超索引][u32 长, KRIR记录]`（空槽长 0）；
  最高位为 v2 标记，DataTo 兼容 v0 纯 SI 列表。
  KRIR 布局（小端）：`'K''R''I''R'` + `u8 ver=1` + `u8 flags` + `u16 字段数`
  + 逐字段 `u8 tag | u32 len | payload`：
  `0x01 名(GBK ) 0x02 文件夹 0x03 相对地址 0x04 字典对象SI
   0x05 Dll 0x06 依赖流(同旧依赖实例 CannedData 布局)
   0x07 附属实例链 [u32 n]{u32 质性SI,u32 len,SI字节}*`（符号表等，
   其对象文件保留、记录存链接）。
- **唯一解析入口 `CoreKRSReadEntryInfo`**（`Dictionaries_CMD.cpp` 匿名
  命名空间）：依次探测 ①字典 StartupInfo 槽 KRIR ②入口对象 CannedData
  KRIR（旧迁移数据）③遗留启动信息链 → `CoreKRSEntryInfo`
  {Folder,Relative,DictSI,Depend,Dll,Aux,Compact}。
  全部消费点（RecordDictionariesContext / ResolveKRSFile / ResolveKRSDllAddress /
  IsMergedEntry / EntryInfo / Mount 孤儿检测 / Merge 转换 /
  ServiceKBaseList 名读取）都走记录/链解析——**新增登记信息读取必须
  走该函数或字典槽，不得再自行解链**。
- **写侧**：`CoreKRSRegisterServiceFunction` 零对象登记（分配 SI +
  记录入槽 + 序列化）；依赖持久化（`CoreKRSPersistDependOrder/Svc`）与
  合并转换就地重写记录并经 `CoreKRSWriteEntryInfo`→
  `CoreKRSWriteDictionariesObject`（ToData→65558→文件）落盘；
  存取三件套 `Read/Get/PutCoreKRSDictionariesStartupInfo`；
  Sort/Logout/Defragment/Release 均已处理槽 4。
- **遗留启动信息链（兼容保留）**：入口→65557→启动信息→{65577 Dll,
  65589 文件夹, 65590 相对, 65600 依赖, 65602 字典SI}→实例 CannedData。
  读侧三格式兼容；交互式 Login CMD 仍产生旧链（登记后建议用迁移工具
  转入记录）。`CoreKRSReadSymbolTableInstance` 对数据化项查 Aux 域、
  遗留项照旧查启动信息实例槽。
- **迁移工具 `tools/kb_reg_to_dict.py`**（daemon 停止时运行）：
  链+入口对象→记录嵌入字典流、删链对象文件、附属实例保留；
  备份在 `tools/_backup/KRS_Base_pre_dict/`（474 对象链式现场）。
- **落盘铁律**：对象文件序偶必须**按质性 SI 升序**——
  `SelectIntentionalityObject` 是二分查找，乱序对会让 ShowStream 等槽
  静默查不到。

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

### 意向性网络语义规则（知识库构建的顶层约束）

- **目的**：知识库的目的 = 建立足够庞大复杂的**意向性网络**——网络由"意向性"的递归发起构成，而非对象的简单堆积。
- **对象即质性**：意向性对象不仅被读取，更要**作为质性（quality super-index）去发起新的意向性**——一个对象的 SI 出现在其他对象的序偶左侧（质性位）即完成一次"发起"；对象↔质性角色互换正是网络链接的生成机制。评估数据建模时优先问：这个对象能否/应否作为质性被进一步引用？能链接则链接，不孤立存数据。
- **信息归质料**：知识库存储的一切信息（文本流、数值、SI 引用、序列化数据）统一落到序偶右侧**质料**位；质性位承担语义角色/关系类型。建模惯例：质性 = "这是什么关系/属性"，质料 = "值是什么"。
- **解析靠意向性操作族**：从库中取信息不靠旁路格式约定，而靠 `Select/Read/Get/Put/Add/RemoveIntentionalityObject` 这套意向性操作沿槽对逐层解析——"想要的信息和方法"都表达为可遍历的槽对结构（含方法本体作为对象/符号表条目被检索）。
- **智能体取数规则**：智能体（Agent/前端/MCP 客户端）获取知识**必须沿意向性网络结构取数**——经 MCP/服务接口（svc op → `kb.obj.*`/`kbase.*` → 语境对象读 → 槽对解析）沿质性与质料逐层遍历，不绕开网络直接私读文件/私解格式；新增取数通道时同样按"沿网络逐层解析"设计，不抄数据旁路。


## 4. 增删改同步流程（登录/注销/编辑/写回）

- **登录新知识** `IntentionalityCMDRecursionLogin`（`Intentionality_CMD.cpp:111`）：管理器加权选位 → 按 LoginFeature 切分空闲端点或页间合并（必要时递归 `RecursionLogout` 挤出项）→ `UpdateParameter` → CoreKRS SubEES 下 `Login` 超索引并 `Put` 空对象 → 新编号即 UInt。
- **注销** `IntentionalityCMDRecursionLogout`（`:385`）：`ISMSelect` 定位 → LogoutFeature 三分支归还区间（合并/拆分/端点扩缩，可递归再登录再注销）→ EES `Get` 出对象 `Release` + `Logout` → `UpdateParameter`。
- **单对象编辑** `IntentionalitySingleManageCMDMain`（`:1571`）：EES `Get` 副本 → Add（对象内无此意向且超索引已注册才 Add）/ Delete（Select→Remove）/ Reconstruct（Get 旧信息→Release→按输入重建 Stream/SuperIndex/SuperIndexOrder→Put）→ 退出时 `Put` 回 EES（写穿）。
- **写回持久层**：`IntentionalityCMDUpdateMain`（`:741`）序列化管理器+各页 EmptyOrder 进各对象 `CannedData` 槽；`UpdateIntentionalitySuperIndexDictionaries`（`Dictionaries_CMD.cpp:111`）重建字典写回 SIIDI 对象并 `FstreamPut` 落盘。**规则：任何修改意向性对象/管理器的操作结束后都必须 UpdateParameter + 退出时写回 CannedData，否则重启丢状态。**

## 5. 脚本语言编译（Solution Language）

**脚本源文件格式约定**：`.lan` = 语言文件（`{}`/`[]`/参数树/状态词节点语法）、`.pi` = 参数文件（`名 类型 默认值` 行）、`.con` = 语境文件。脚本源统一存放 `KRS/Data/KRS_Solution/`（相对运行 cwd 引用 `../../KRS/Data/KRS_Solution/…`），每个脚本的源文件地址由所属知识库中的**源文件记录对象**保存——对象两序偶：质性「显示名」→ GBK 名称，质性「脚本源文件地址」→ 源码路径；质量性 SI 用所属库自身空间编码——内核库为 `FF 05`(SI 65540)/`FF 0D`(SI 65548)，自举库为自举空间镜像 `00 FF 06`(0x20004)/`00 FF 0E`(0x2000C)（例：`KRS/KRS_Base/65587/65588.txt` → `SolutionBootstrap.lan/.pi`；`KRS/Bootstrap_KRS/131078~131081.txt` → `BootstrapInspire{Loop,Initialize}.{lan,pi}`）。

菜单 `SolutionCMDMain`（`Solution_CMD.cpp:39`）。编译/登记脚本流程：

1. `Load Manager`：`FstreamConstructSolutionLanguageExplainManagerMap` 从语言定义 txt 构造 `SolutionLanguageExplainManager`（`SL_FirstMap`/`SL_SecoundMap` 两张节点序图 + 参数/登录/登出信息 + `SL_MPContext`）。
2. `Load Parameter`：`FstreamConstructSolutionParameterInformation` + `Transform`。
3. `Update Manager`：`SolutionLanguageExplainManagerConstructLoginOutDictionaries`。
4. `Select Solution Intentionality`（`:571`）：校验目标意向性档案完整性——SBRQAFM/SARQAFM 各指向含 QAFMS\* 四件套（均带 CannedData）的图对象，SRPI/SLIPI/SRCI 指向 CannedData 对象；全过才设为当前脚本。
5. `Update Solution Intentionality`（`:1015`）：`SolutionLanguageNodeOrder{MapInformation,State,InsideLink,DomainParameter}ToData` 把两张图四件套序列化，逐个 `Put` 回各 QAFMS\* 对象 CannedData 槽——即编译结果回写 KRS。

### 5.1 节点状态词与执行顺序（关键约定）

**块内节点自动按书写顺序建立前置链**：解析器（`FstreamConstructSolutionMapFunction`）维护 `ParallelLink`/`ParallelNextLink`——每个节点解析后成为后续节点的前置；后节点的 `AntecedentQuestionOrder` = 前面所有节点的地址，前节点的 `PostQuestionOrder` 追加回链（`FstreamConstructSolutionSerialFunction`，`Solution_Language.cpp:1735-1770`）。

**状态词约定（必须遵守）**：
- **无前置任务（块内首个）节点按角色二选一**——普通工作节点 → `Tractable`（立即进入可执行链）；占位/模板节点（前置图头节点、poster 方案单节点——语义上"本节点即挂起任务"）→ `Pending`；
- **有前置任务的节点 → `Untractable`/`TraUntractable`**——挂在 Untractable 链，前置全部 Processed 后经 `BackPushQuestionFlowMap` 迁移：`Untractable`→Pending 链、`TraUntractable`→Tractable 链（目标链由状态词决定，串行顺序保障）；
- **`Pending` 双语义分层（新标准）**：`QN_Pending|QN_Inspire(0x100)` = 运行期投递占位符（`BootstrapPostInspireQuestion` 系产生），是捕获-替换链唯一消费对象；普通 `QN_Pending`（部署产物、BackPush 迁移产物）不被捕获——引擎全部挂起消费点已按 0x100 过滤，`.lan` 写 `Pending` 合法（前置图头/poster 占位即此用法），不再引发"部署→再捕获"自旋。**`.lan` 写不出 0x100**——链中抛挂起任务一律用投递映射（`CalcPostKeyedTask`/`BootstrapPost*`）或 poster 方案，"链中 `Untractable` 节点迁 Pending 后被捕获"的旧路径已失效（迁入的是普通 Pending）。
- 若把有前置的节点误标 `Tractable`：Active 阶段全部节点一次性同时执行（无视前置），产生顺序错乱、Allot 阶段把所有节点同时挂 PD 执行、递归崩溃等大量怪象（已实测）。内核样例 `SolutionBootstrap.lan`：前置图空，后置图分支首节点 `Tractable`、其余全部 `TraUntractable`。
- 状态词→状态码（`FstreamConstructSolutionNodeState`）：`Tractable=2/Pending=3/Untractable=4/TraUntractable=7`（`QN_Inspire=0x100` 为投递标志位，与状态正交，`state&0x7` 判链归属）。

**主循环轮询驱动链**（`KRSPDZ`）：RecursionMap 初始 Pending 递归节点被 `KRSPollingDrivenZeroRecursionReplace` 展开为 5 个内建编排节点（Replace/RecyclePD/AllotPD/PushBack/Recycle）——[0] 为 `Tractable`、[1..4] 为 `TraUntractable`（前置=前一个内建节点）串行；链尾 Recycle 的 Post 回指初始 Pending 节点（其状态被置 `QN_Untractable` 挂 Untractable 链，BackPush 前置满足后转 Pending 再触发 Replace）——即**轮询循环是内建机制**（`first-pending=0` 反复出现属正常）。**主循环结束条件**：`KRSPollingDrivenZeroRecycle`（主 QFM 清理）判定 `LazyNumber==End || (Processed/Pending/Untractable/Tractable 四链全空)` → 置 `PDZ_End`。**四链必须全数**：`BootstrapSettleCatchItem` 把认领节点迁到 Untractable 链等替换，漏数该链会在「认领后/解法激活前」窗口误判排空（已实测第三轮即退）。

**`.pi` 参数登录态列（五列 `名 类型 值 语境名 登录态`）**：
- **`Common`（常量）**：不参与登录/登出调度——仅适用于纯常量输入参数（值列=SI 键或常量流）。
- **`Login`（输出/可写参数）**：Map 执行期经 `Occupy`（`PutOccupyElementEnvironmentSearcher`→`SubEESPutOccupy`）占据写槽的参数必须**登录占位**。若输出参数误标 `Common`：键未注册 → PD 叶子解析 `Occupy` 的 `SubEESSelect` miss 返回 `UINT_MAX` → `SetOccupySuperIndexSubEES` 越界写页 → 崩。内核样例：输入参数 `Common`、输出参数（被 Map 写入的 Range 名）`Login`。
- `Unlimited` 语境 = 参数名自身为键（经 SLCD）。

**Solution 登录/登出键必须深拷贝**：`SolutionFactoryConstructLoginOut` 生成的 `Solution_LoginElement`/`LogoutElement` 键是 `Read` 系输出（**视图**指向工厂 `SF_ParameterDictionaries`/`SF_ContextDictionaries`）。若工厂装配后立即 `ReleaseSolutionFactory`（Solution 跨函数生命周期，如 `BootstrapBuildInspireSolution`），视图即悬空（Debug 下 `0xDD` 已释放标记）——**GetSolution 后必须逐元素深拷贝登录/登出键**再登录 SolutionManager。

**编写新脚本**：节点状态词/共享槽所有权/捕获-构建-收尾流水线约定见 `solution-script-writing` skill；插件侧提交/字典接入见 `plugin-development` §3.15。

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

### 6.1 自举引擎受控收尾（WindDown → Quiesce → Drain → CleanupA/B → LogoutA/B）

`BootstrapInspireWindDown`（主循环图节点，每轮执行）判定「实际工作」后推进状态机：
- **工作判定**：扫挂起/可处理/不可解（`TraUntractable`）三链 + 解法管理器 `Solution_Pending` + `QuestionFlowExecInFlight>1`；`BootstrapIsInfraMapName` 过滤基础设施（循环/分派/构建/收尾/注销图节点 map 名 + 5 个引擎机件名，字面值表比对——**不读 `KRSPollingDrivenZero_MapSearcher` 全局表**：DLL 边界下该全局元素在 Bootstrap_Base.dll 与 Q_A_Start.exe 各有一份，宿主进程初始化的是 exe 副本，dll 副本为空）。
- **Quiesce 静默栅**（`QuestionFlowQuiesceSet`）：APosted 置位时置引擎静默标志（进程级 map，按引擎 `KeySpace` 键控）；此后两版 `AllotPD`（KRS/通用 PDZ）对非白名单节点**不再派发 PD**——白名单=机件名+收尾/循环图 map 名（`QuestionFlowQuiesceBypass`，`QuestionNode_Base.cpp`）。被阻节点滞留 `QN_Tractable`、WindDown 在静默期不计其为工作。
- **排空门 `BootstrapWaitInspireDrain`**：cleanupA/B 链首自旋至在飞计数 ≤3 稳定 5 轮——保证释放共享项（SLM/SF/语境）时无在飞执行持有悬垂引用。
- **收尾链**：`postidx 2`→投 CleanupAKey（释放工作参数槽）；`postidx 3`→投 CleanupBKey（排空门后释放 SLM/键项，尾部自带 Catch+最小 Domain BuildKeyed 认领 LogoutB）；LogoutB 调 `BootstrapSetEngineExit` 置 `KRSPDZ_Exit` → RecursionMain 检出退出 → 进程结束 OS 回收。**注销表（.pi `Logout` 行）在解法部署瞬间执行**——运行期仍被引用的项（EES/SLM/键）只能标 `Common`，否则会话内注销致后续节点访问悬空。
- **分派即结算**：`BootstrapSettleCatchItem` 不论 Buildable 一律把父问题摘出挂起链（延续由 PostIf 抛出的构建节点承担）——否则父问题滞留被反复捕获分派、收尾判定恒见"工作"。
- **在飞计数**（`QuestionFlowExecEnter/Leave/InFlight`，`QuestionNode_Base`）：`ThreadFunctionFunction` 包裹 PD 线程执行。引擎机件经 RecursionActive 行内执行不计数。
- **QFM 全局递归锁**（`QuestionFlowMapMutex`）：`QuestionNode_Base` 全部流图原语 + `SolutionReplaceKRSQuestionFlowMap` + `KRSPollingDrivenZero*` 机件统一持锁；视图（`Read`/`Get` 返回）只在锁内消费。
- **易错点**：`ReadQuestionFlowMap`/`Get` 越界返回空元素（已加固）——调用方取下标前须 `NullElementSetTest`；`KRSPollingDrivenZero(Recursion)Recycle` 的 Post 序对前驱可能已被移除，两处循环均已加空值守卫；SI 项须持独立缓冲（`CopyElementFunction` 深拷贝 `&=` 移交），否则 `ReleaseElement` 会 delete 共享底层缓冲致静态析构二次释放。

## 7. 脚本分支与循环表达：空父任务占位符（Pending|Inspire）→ 捕获 → 子任务替换

脚本语言（Solution Language）**没有直接的分支/循环语句**——控制流通过「挂起父任务节点 + 自举匹配替换」实现（`Bootstrap_Base`，详见 `Bootstrap_Base/MD/`）：

**开发规则**：需要在脚本中实现分支或循环时，不要在节点图里静态展开分支路径，而是**在进入分支/循环的位置抛出一个空的父任务节点**（不含可执行映射，仅携带 MapInformation + 参数树的可匹配占位节点）——经投递映射（`BootstrapPostInspireQuestion`/`PostIf`/`CalcPostKeyedTask` 等）或 poster 方案产生，以 `QN_Pending|QN_Inspire(0x100)` 入 Pending 链，随后由捕获-匹配-替换链处理（0x100 是捕获唯一入口标志，静态 `.lan` 节点拿不到它）：

```
脚本节点图（投递映射抛出空父任务占位符）
   │  占位符入图 → QN_Pending|QN_Inspire → 进入 Pending 等待队列
   ▼
BootstrapCatchInspire（捕获）：遍历 QFMap Pending 链中 0x100 占位符 × BSDM 全部页
   → 页字典经 Set Test 分派后逐页调 BootstrapMatchInspire
   │  Range = BCR 序 <NodeAddress, BMIR结果序>（仅含命中节点）
   ▼
BootstrapMatchInspire（通用匹配执行器，Domain=BMID
        <QFMap, NodeAddress, Dictionaries, DictionariesSI>）：
   · 空父任务字典 BEPD → 逐条目判 AllowLoad==true → 候选
   · 单/复杂节点字典 SMIMD → 父侧首层游标 + SMF 装配
       → SolutionMatchFactoryMain 复杂匹配（涵盖单节点）
   │  Range = BMIR 序 <DictSI, SolutionSI, MatchPackage(SMRP/解法信息)>
   ▼
BootstrapConstructSolution：由 <节点, 解法信息> 构造 SolutionFactory
   → SetSolutionFactoryMatchMap(节点序) + SetSolutionFactorySolutionInformation
   → CopyParameterInformation → NormalInformation 参数字典规格化
   │  生成 Solution → LoginKRSSolutionManager → KRSPDZ 递归执行
   ▼
结果：下一次循环体 / 被选中的分支子图被加载进问答流图继续执行
```

**三类父任务字典**（BSDM 页内字典对象按结构分派，单/复杂同构）：

| 字典类 | 结构 | 匹配语义 |
|---|---|---|
| 空父任务 | `BootstrapEmptyParentDictionaries`（BEPD：条目 `{解法SI, AllowLoad(Bool), 解法信息}`） | 仅判 `AllowLoad==true` |
| 单节点父任务 | `SolutionMatchInformationManagerDictionaries`（SMIMD：条目 `{解法SI, SMIM}`） | 复杂匹配（单节点=SMIO 单组退化） |
| 复杂节点父任务 | 同 SMIMD | 完整分层子图同构枚举 |

要点：
- **空父任务节点的 MapInformation 就是"该执行什么"的查询键**——分支/循环体的具体子图不内联在脚本里，而是由 BSDM 中登记的字典按匹配结果动态提供；同一父任务节点可因参数绑定不同而展开为不同子任务（条件分支），或被重复展开（循环体再入图）。
- 字典须先 `LoginBSDMDictionariesManager` 登记进 BSDM（配套 `GetBEPDDictionariesMap`/`GetSMIMDDictionariesMap` 生成 6 槽 BSDMDM 操作表），`CatchInspire` 才查得到；SMIM（`{SolutionManager, FirstLevelInformation(SMIO), LevelInformation(SLMIO)}`）即复杂匹配材料。
- 单节点与复杂父任务**统一走复杂匹配**：入口节点总是"第-1层"游标唯一节点，复杂子图经 PostQuestionOrder 在匹配内部展开——此即"复杂匹配涵盖单节点"。
- `SolutionParentClassify` 把解法 SID 按前图节点数 0/1/≥2 分类为 Empty/Single/Multi 三本 SID——登记侧工具，分类结果再灌入 BEPD/SMIMD。
- 参数树的"假叶子"约定（OrderedPair 但 Size=0）见 Bootstrap_Base/MD/00；绑定冲突抛 `throw Element` 空元素异常。
- 已知边界：父侧首层游标 `Offset=0` 只试解法组内首候选——组内多候选时首层预检可能误杀，待游标枚举推进（见 MD/08 §5）。

### 自举构建专用解法字典（Inspire BSDM）

专门提供给自举构建流程的**特殊单节点父任务字典**（用于替换匹配中判定/选择、解决方案工厂二次加工等启发性任务的替换）——**不混入通用 BSDM**，登录进独立 BSDM。提交/装载协议（实现于 `Bootstrap_Base`，详见 `Bootstrap_Base/MD/04` §7）：

```
依赖方 KRS 基础信息实例: { BootstrapInspireSolution(0x28100) → 字典意向性对象SI }
字典意向性对象(本库语境):  { offset+CannedData → SMIMD 序列化流 }
装载: BootstrapLoadInspireDictionaries{CoreKRSD, EES}（内部 Ensure 语境+BSDM）
      → 逐库经 BootstrapReadInspireDictionaries{ContextSI,BaseInfoSI,EES,BSDM}
      → InformationToSMIMD → 登录 Inspire BSDM 一页(页键=字典对象SI, 操作表=SMIMD 适配)
提交: BootstrapAttachInspireDictionaries{ContextSI,BaseInfoSI,DictObjSI,SMIMD,EES}
      → 建字典对象写语境 + 基础信息挂质性序偶
```

- 质性类型对象已落盘 `KRS/Bootstrap_KRS/164096.txt`（ShowStream=「自举构建用解决方案」）；`BootstrapInspireSolution=0x8100` 为高区保留码，跨库质性引用落盘时经质性符号表符号化（需 DependOrder 声明自举库先挂）。
- 三个新 Map 连同其余编排名已登记 `ESM_Lib_NameOrder[21..32]`（填满原 21-32 空洞槽，保二分查找正确）；指针仍待 DLL 符号表桥接。

**Inspire BSDM 宿主语境（固定检索信息常量）**：字典管理本体驻留 EES 内固定语境——子检索器类型固定 **SuperIndexSubEES**（以后一律该型）。常量（`BootstrapIntentionalitySuperIndex.h` 的 `BootstrapInspireContext` 命名空间）：`ContextSI=0xFF00`（固定语境 SI，不走 Apply 动态分配）、`DictionariesManagerSI=1`（BSDM 本体项 SI）、`KRSPDZSI=2`（**自举构建专用 KRSPDZ 引擎**——`KRSPDZ_QuestionMap` 即"特殊问答流图"、`KRSPDZ_SolutionManager` 即系统解决方案管理、`KRSPDZ_EES` 共享全局检索器）、`AddressCreaterSI=3`（绑定特殊图的地址生成器）。代码/脚本访问字典管理 = EES 操作域 `{SI(0xFF00), SI(1), EES}`。启动挂接：`BootstrapInspireDictionariesDispatch`（Fast_CMD/Dictionaries_CMD）经名称分派调 `BootstrapLoadInspireDictionaries`，在 `MainCMD`（LoadCoreKRSManagement 后）与 `Q_A_Start`（挂载报告后）调用，桥接未就位时静默跳过；运行时新挂载 KRS 重调即增量登记。

**主循环机制链（自举构建脚本语言的地基，`Bootstrap_Base/MD/04` §8）**：
- `BootstrapEnsureInspireContext` 幂等确保语境+BSDM+**专用引擎**（NewKRSPDZ+ThreadMap+QuestionMap+共享 UniversalMapSearcher+ConstructRecursionFlowMap+EESMap——阶段名经共享 UMapSet 解析，无需 ESMLib 指针桥接即可执行）+**地址生成器**（绑定特殊图）。
- `BootstrapConstructSolution`（分派）：`Domain={BCR, 引擎, ACM}`——逐 BCR 条目：BEPD 直连 SLM 或 `BootstrapProbeContextForSI`+`BootstrapLoadInspireSolutionSLM`（段参数化物化）→ 专属工厂装配（**SMRP 路径跳过 NormalInformation**——匹配期绑定值已入 Information；BEPD 路径标准 NormalInformation）→ `Solution_RemoveNode={节点地址}`+A/P 边界序 → `LoginKRSSolutionManager(引擎)`。上下文按参数名映射语境（自举保留参数→0xFF00；CoreKRSD/EES→SI(0)）。
- 配套：`BootstrapPostInspireQuestion`（登录挂起启发节点）、`BootstrapInspireRearm`（有非主循环键挂起节点时再登录循环入口——循环再入门，无则终止）、`BootstrapConstructInspireSolution`（初始化产首体，RemoveNode 留空纯部署）、`BootstrapDriveInspireEngine`（驱动专用引擎至 PDZ_End）。
- 脚本文件：`KRS/Data/KRS_Solution/BootstrapInspireLoop{.lan,.pi}`（主循环：Catch→Construct→Rearm）+ `BootstrapInspireInitialize{.lan,.pi}`（初始化：Load→Construct首体→Drive）。循环=单文件自替换：循环体的字典条目=循环体自身。源文件地址已登记进自举库源文件记录对象 `KRS/Bootstrap_KRS/131078~131081.txt`（ISID/ISIMI 占用区间同步扩至 {131072,131081}）。
- `BootstrapCatchInspire` Domain[0] 兼容 QFMap 或引擎元素（脚本侧经 EES 只能拿到引擎——内部取 `KRSPDZ_QuestionMap` 槽）。

**分支控制启发问题（Branch Control）——多解匹配时的"选哪一个"**：

同一父任务节点可被多个解决方案匹配——`BootstrapCatchInspire` 产出的 BCR 条目 `MatchOrder` **保留全部命中 BMIR**（BEPD 每 AllowLoad 条目一个、SMIMD 每个匹配 SMIM 一个），当前 `BootstrapPrepareConstructItem` 的兜底规则是写死的「首个 SMRP 包优先，否则首个 SLM 包」——不区分场景。"选哪一个"是元决策，不应写死在引擎里，按 §9 启发性父问题模式同样任务化：

> **在需要分支判断的启发性问题之前，放置一个「分支控制」启发性问题**——它同样是挂起父任务节点（自有 MapInformation 键），经 Catch→BSDM 匹配被替换为「分支控制子任务」解决方案。该子任务先完成选择计算，再调控后续分支节点的候选集——**先计算、再调控**；计算与调控都由特殊字典流程自身完成。

两条调控通道（按字典类型分）：

- **BEPD（空父任务字典）——AllowLoad 调控**。条目含 `AllowLoad` 槽，`BootstrapMatchInspire` 逐条目判 `AllowLoad==true` 才产生候选。控制子任务计算后调 `SetBootstrapEmptyParentAllowLoad`（Domain=`{条目地址, Bool}`，Range=**活 BEPD 元素**就地写）翻转标志，只放行选中条目 → 分支节点下一轮捕获得唯一命中。**候选条目初始应登记为 `AllowLoad=false`**——分支节点即便在调控完成前被提前捕获也零命中（时序安全），控制子任务执行后放开所选即收敛。
- **SMIMD（单/复杂父任务字典）——参数绑定调控**。无 AllowLoad；控制子任务计算后由 `BootstrapPostInspireQuestion` 抛出带**计算所得参数绑定**的分支挂起节点——绑定值参与匹配约束，不同绑定使复杂匹配只命中预期解。「同一父任务节点因参数绑定不同展开为不同子任务」即条件分支的标准表达。

**时序保证**：稳妥形态是分支挂起节点由控制子任务的替换子图尾部携带（或控制子任务显式 Post）——结构上保证先计算后调控；静态同图存在亦可，全候选 `AllowLoad=false` 使提前捕获无害。

**活字典获取**：BSDM 本体在 Inspire 语境项 1（EES 操作域 `{SI(0xFF00), SI(1), EES}`）；`BSDM_Order` 分页条目槽 `BSDM_Dictionaries(1)` 即活字典元素——`SetAllowLoad`/BSDMDM 六槽操作表（`GetBEPDDictionariesMap`/`GetSMIMDDictionariesMap` 产出：Read/NewAddress/NextAddress/ReleaseAddress/OutTest/Release，Range=活字典元素）都经该视图就地作用；条目枚举 = NewAddress 首址 + NextAddress 迭代 + Read 取 `{SolutionSI, AllowLoad, SolutionInformation}` 副本。

**脚本可达性**：`SetBootstrapEmptyParentAllowLoad`、`GetBEPDDictionariesMap`、`GetSMIMDDictionariesMap` 已登记进 `BootstrapScriptMapTable`（PMapSet 私有检索），分支控制解法脚本节点 `MapInformation` 直接写名称即可命中。BSDMDM 适配器不在名序——它们随页操作表交付，脚本读页 `BSDM_DictionariesMap(2)` 槽取得操作表后直接 `MapActive` 调用。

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
任务完成处投递一个空映射任务占位符（无映射可执行，仅作挂起占位——经投递映射/poster 产 Pending|Inspire 节点）
  ├─ 节点参数 = 需要注销的全部参数            // 参数全带上，供匹配/登记
  ▼
节点以 Pending|Inspire 入 Pending 链 → BootstrapCatchInspire 捕获 → BSDM 字典查询 → 匹配通过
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

**关键理念：任务拆碎、分散实现**——前面各节的分支/循环（§7）、参数注册/常量/注销（§8）体现同一模式：脚本语言本身**不硬编码控制结构与内建动作**，而是把任务拆成挂起父任务占位符（`QN_Pending|QN_Inspire`），分散交予已有机制（Pending 捕获 → BSDM 字典查询 → 匹配判断 → 解决方案替换 → KRSPDZ 执行）逐个兑现。**评估和设计任何一个脚本语言要完成的任务时，都按此理念发问**：该任务能否表达为「挂起节点 + 字典登记的解法 + 匹配替换」的组合？能，则不应做成语言级特性。

**启发性父问题（元决策的任务化）**：在匹配问答流图和加工解决方案的过程中，决策本身也表达为启发性的父任务节点——典型决策点包括：

- 是否按匹配结果确定使用哪个**解决方案模板**；
- 如何对参数的**基础信息做二次加工**（见 §8 加工点）。

这些决策点通过**加载对应的解决方案**实现：把启发性父问题替换为「用于判断该用哪个解决方案 / 如何二次加工参数」的子问题——即元决策也走同一套「挂起→捕获→匹配→替换」链路，不在引擎里写死策略。

**对自举构建的硬依赖**：启发性父任务只能由自举构建的流程抛出（它产生于匹配/加工过程内部，不是脚本作者手写的静态节点），因此：

1. 这类「元决策」解决方案必须把自身**登记进自举构建的字典管理（BSDM）**——`CatchInspire` 只查已登记字典，未登记的解法不可被捕获替换；其中面向自举构建流程的替换规则（判定/选择/二次加工启发）按 §7「Inspire BSDM」协议经 KRS 基础信息 `BootstrapInspireSolution` 质性提交，登录进独立专用 BSDM；
2. 使用/产生启发性父任务的知识库，其 KRS 登记项**应声明对自举构建知识库的依赖（DependOrder）**——保证挂载顺序正确（自举库先挂）且跨库质性查询可达启发性父任务所需的类型对象。

### 9.1 插件公开映射的"最小完备"原则（设计缺陷教训）

**教训背景**：Bootstrap_Base 为自举构建一次性导出了大批**编排型**公开映射（`BootstrapLoadInspireDictionaries`/`BootstrapConstructInspireSolution`/`BootstrapConstructInspireSLMSolution`/`BootstrapPostInspireQuestion`/`BootstrapInspireRearm`/`BootstrapDriveInspireEngine`/`BootstrapCatchInspire`/`BootstrapMatchInspire`/`BootstrapConstructSolution` 等，填满 `ESM_Lib_NameOrder` 21–32 槽位）。其中大量映射做的是"读元素→调已有原语→写回"的组合编排，本可由脚本表达——属设计缺陷。

**准则**：每个知识库都是插件，其绑定 DLL 的公开映射集 = 对外命令接口。设计目标**完备即可、最小为准**——只要公开映射满足了功能需求、是完备的，就不要再增加新的额外映射。新增一个映射的完整成本 = 函数本体 + ESMLib 名序槽位（须保二分有序）+ DLL 符号表条目 + 跨库符号化/转译 + 持久化 + 长期 API 维护；编排型逻辑下放为映射 = 把脚本层职责错误塞进插件 API。

**新增映射前的判别法**：
1. 该操作是否是**纯元素级原语**（脚本语言不可达：进程/线程/IO/内存/检索器构造等）？——是：可新增。
2. 该操作是否只是"读几个元素→调已有映射→写回"的**编排组合**？——是：写成脚本/解决方案登记进字典，不新增映射。
3. 新映射与已有映射只差别在固定参数/固定流程 → 应作为**解决方案**登记（BSDM/普通解法字典），而非导出符号。

### 9.2 C++ 元素操作与脚本语言的等效表达原则

**在代码中通过各种元素操作完成的功能，都应该可以转化成脚本语言的写法**——即使脚本写法更复杂。复杂性不构成新增 C++ 映射的理由；只要表达力足够，组合路径总存在：

- 一个高层步骤可能需要**多次脚本替换**（挂起节点 → 捕获匹配 → 子图展开 → 再挂起 → …逐层兑现）；
- 循环、分支经 §7 空父任务节点 + 字典替换 + `BootstrapInspireRearm` 循环再入表达，不是语言级语句；
- 参数的名称冲突/初始化可经 §8 **参数信息二次开发**（加工点附带注册/构造操作）解决；
- 复杂流程可拆给**多个解决方案协作**（A 解法产生启发性父任务 → B 解法匹配替换 → C 解法登出清理）。

**开发纪律——抽象逻辑在 C++/脚本两面的同步实现**：设计任何新功能时同时问两面：

| C++ 侧 | 脚本侧对应 |
| --- | --- |
| 函数调用序列（编排） | 节点序 + 前置链（Untractable/TraUntractable 状态词表达依赖顺序） |
| 参数/局部变量 | `.pi` 参数 + Login/Logout/Common 登录态 + 语境注册 |
| `if`/`while` | 空父任务挂起 + 字典匹配替换 + 循环再入 |
| 数据结构读写 | 元素序操作映射 + EES/SubEES 读写原语 |
| 返回值 | 输出参数（`Login`）经 `Occupy` 写槽 |
| 函数指针/回调 | 解决方案模板 + BSDM 匹配分派 |

每写一段 C++ 编排逻辑，立即自问"这段能否由脚本表达"——能，则只把其中真正不可脚本化的**原语**保留为公开映射，编排移回脚本；反之脚本写不动（缺原语）时才补映射，且只补最小原语而非整段流程。

## 10. 已知源码缺陷（写相关代码时注意）

- `SolutionLanguageCMDMainFunction` 菜单 case 5 缺 `break` 落入 case 6（`Solution_CMD.cpp:140`）。
- `Logout/Select/UpdateCoreKRSDictionariesCMD` 为 `return false` 空实现（`Dictionaries_CMD.cpp:447-466`）。
- `Intentionality_Manager.h` extern `CreateCannedDataIntentioanlityObject` 与 cpp 定义 `CreateCannedDataIntentionalityObject` 拼写不一致。
- `LogoutPageIntentionalitySuperIndexManagerFunction` 末尾 `PageNumber++` 疑似应为 `--`。
- **`NewBootstrapSolutionDictionariesManagerFunction`（已修）**：`BSDM_Parameter` 子序只分配 4 槽但写入 5 个（End/PageSize/ExpandSize/RetainSize/EmptyNumber，索引 0-4）——越界写踩堆（症状：崩溃点漂移、CRT `_CrtCheckMemory` 报 `debug_heap.cpp(280)`）。已改为 `BSDM_ParameterSize=5`。**排查"崩溃漂移"（每次崩在不同位置）优先开 `_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF|_CRTDBG_CHECK_ALWAYS_DF)` + `_CrtSetReportMode(_CRT_ASSERT,_CRTDBG_MODE_FILE)` 定位首个堆踩踏点。**
- **`PollingDriven_Zero_Base.cpp` 第二段 Processed 清理 `PostIndex`（已修）**：`Post[(midI|1)<<1]` 越界读（Post 序对只有 2 槽 `{后继地址, 对序号}`，对序号在槽 `midI|1`，槽位=对序号×2）——应为 `Post[midI|1]<<1`（与 KRS 版同款）。**Post 序对槽 1 = 对序号（非槽位）**，引用侧须 `<<1` 转槽位。
- **`ReplaceQuestionFlowMap`（`QuestionNode_Base.cpp:1375`）switch 缺 Processed/Tractable 分支（已修）**：`NodeFirstAddress/NodeEndAddress` 未初始化即用于 FE 链表修复——链端节点（Last/Next 为 `UINT_MAX`）走 else 分支用垃圾索引越界写 `QFM_FEAddress`。必须补全 `QN_Processed→QFM_ProcessedF/E` 与 `default→QFM_TractableF/E`。
- **`ReplaceQuestionFlowMap` 邻居修复 `ReadQuestionFlowMapFunction(EmptyElement, ...)`（已修）**：`ParaPair` 组装好后误传 `EmptyElement` 作 Domain——`GetEleOrder(空,0)` 读地址 0 崩。应传 `ParaPair`。
- **`BackPushQuestionFlowMap` 无状态过滤（已加）**：它把 Processed 节点收集的 **Post 后继**一律按"Untractable 链节点"摘链+转链——但后继可能是已 Tractable/Pending/Processed 的节点（内建编排节点的 Post 链即此类）→ 误摘破坏 Tractable 链。已加过滤：仅处理 `QN_Untractable(4)/QN_TraUntractable(7)` 状态的后继。
- **`RecursionRecycle`（KRS 版）defrag 判定**：`End/(End-LazyNumber)>10` 触发 `DefragmentQuestionFlowMap`——碎片整理会重排节点地址，可能破坏外部引用（PD 元素/Post 链）；启动验证阶段已禁用（`if (false && ...)`）。
- **PD 节点执行用 detach 异步线程**（`Thread_Base.cpp` `NewAndActiveThread` → `std::thread(...).detach()`）——线程内执行节点 Map 后置 `Bool=true`；`ThreadComplateTest` 读该 Bool。线程未完成（Map 卡/慢）时节点停在 `QN_Wait`、主循环不收敛（`tf` 链不推进）。Debug 下定位 PD 卡点须检查对应 Map 是否返回。

### 对象文件格式与手工构造对象的编码要点（排障已验证）

- **意向性对象文件格式**：`E{u32 对数}` + 每序偶 `E{质性SI}E{质料}`——
  对数本身也是 `[u32 size][u32 count]` 的元素头（`GetElementFromFstream`
  按元素读）。写成裸 `u32 对数` 会让装载把对数当元素 size 读 →
  `UIntSetTest` 失败抛异常 → `SystemLogin` 中断、挂载被静默吞，
  登记项语境槽留空（症状：`0 Contexts Mounted`）。
- **SI 落盘字节**：`UIntToSuperIndex` bijective base-256 三字节；
  bootstrap 段（0x20000+码）常用值：CannedData=00FF04、ShowStream=00FF06、
  E_Belong_S=00FF28、CoreKRSElementTable=00FF4D、
  CoreKRSBaseInformation=00FF4F。文档/脚本中的 `0xFF4D` 这类写法是
  **编码后字节**不是 UInt 码值——当 UInt 再编码会得到 00FE4E 等垃圾。
- **`PutCoreKRSDictionariesBaseInformation`（`&=` 移交槽所有权）**
  调用方必须传拥有元素/深拷贝；`CoreKRSScanBaseInformation` 曾传
  `|= Cursor` 视图 → 槽持有 Cursor 缓冲区、Cursor 随后释放 → 槽悬垂
  → MainRecycle 释放字典本体时堆损坏挂死（已修为 `CopyElementFunction`）。
  同类 `Put`* 槽一律照此检查。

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
- **`SystemLogin`/`SystemLogout` 已对区间空洞容错（已修）**：ISID 区间允许含
  缺失对象的 SI（如档案保留槽）。Login 改为**先读对象文件再注册键**——
  `OpenFstream` 失败/对象读失败 → 跳过该 SI 不中断区间；**顺序不可倒过来**：
  先 Login 键再 Logout 摘除会使下一次 Put 访问违例（Service_KRS 在
  offset+47 保留槽处实测崩溃于 524336）。Logout 对未注册 SI 逐条 try
  跳过。注意 `OpenFstream` 缺文件返回 false 不抛异常——必须显式查
  `is_open()` 再读，否则读到空流会注册进一个空对象。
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

### 跨库质性/质料符号表（遗留格式说明——写路径已退役）

- **现行**：跨库质性/质料引用一律以目标对象**真实全局超索引**直接落盘
  （`CoreKRSQualityXrefServiceFunction` 直接返回真实 SI，不再分配本库符号
  占位对象）——同一远端对象在任何知识库中只有唯一引用形态，天然去重。
  符号表读函数（`CoreKRSReadSymbolTableInstance/Object`）仅为解释遗留
  符号数据保留（materialtype 类型标注解码用），新写入绝不产生符号 SI。
- 旧设计（已退役，仅存于旧对象文件）：插件库 A 的意向性对象若引用了依赖库 B 的质性/质料 SI，落盘时把该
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
- 映射桥接 `CoreKRSConstructMapUMS` 把 `DEM_Order` 误当子序集逐条
  `GetEleOrder(条目, DEM_*)` 解引用（实际为平铺序，索引应
  `midI*DEM_OrderSize+槽`）——挂载时崩，已修。桥接链路（Dll 槽装载→
  MapTable(76)→DEM+GetProcAddress→双份 UMS→管理器 UMap 槽+全局 UMSO）
  经 Constant_Base（65618）端到端验证通过。

### 已知问题（未修复）

- **`UIntToSuperIndexFunction`（Math_Base.cpp:402）段边界编码 bug**：当编码结果
  的中间字节恰为 256 时 `(unsigned char)256=0` 溢出，SI 编解码错误。受影响段：
  0x40000、0x50000 等（offset 高位字节后跟 0x00 的段）。安全段：0x10000、0x20000、
  0x30000、0x60000（编码中间字节=0xFF）。**0x70000 已实测往返正确**（bijective
  base-256，编码字节恒 <256，`UIntToSuperIndex`/`SuperIndexToUInt` 双射成立），
  Constant_Base 即用此段。修复需重构 bijective base-256 编码（风险高，未动）。
- 新建插件库（New 流程）的页空序/ISIMI 元数据落盘不完整——文件里缺「已分配
  区间」尾部记录，重载重建的 ISM 分配起点与已用 SI 冲突（手工修数据可救；
  根治需 New 流程补写管理器元数据）。

> **内核对象写限制（实测）**：`kb.obj.*` 服务路径只覆盖已登记项语境；内核对象键在
> `CoreKRSSuperIndex` 域而非语境 `{Ctx,SI}`，`entry=2` 为伪登记项——经该路径
> 伪造语境写会静默空转，直走内核域写回序列（CoreKRSReadObject→EnsureSlot→
> Put→WriteObjectToFolder）会触发宿主硬 SEH。`ws.version` 亦标注"内核语境
> 拒绝写"。内核结构对象补名等写入需专用内核写路径或离线 Element 手术，
> 勿经 kb.obj.put entry=2 重试。
