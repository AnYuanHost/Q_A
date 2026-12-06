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

> **强制前置**：本 Skill 涉及结构槽位、坐标系、单位、赋值语义、命名、
> 容器不变式、时序、验证判据中任意一类时，**先过
> `.devin/rules/alignment.md` 的验算清单**。该文件是跨领域契约，
> 本文件是领域机制与实例；两者冲突时以契约为准。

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
  `0x01 名(GBK) 0x02 文件夹 0x03 相对地址 0x04 字典对象SI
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
### SolutionReplace 子图串行语义与边界收集 AV（期八，2026-11-11 修）

**症状**：keyed 解法进 `SolutionReplaceKRSQuestionFlowMapFunction` 后 0xC0000005
（`[RPLX] seh-stage=4`），父图启发占位摘除后其后继节点 ante 仍挂死前驱地址，
父图尾部节点不等子图完成即推进；前端衍生链看不到 Pending 占位。

**定位手法**：
- `SvcDiagF` 各翻译单元输出目标不同——KRS_PollingDrivenZero.cpp 打 stdout，
  daemon 只重定向 stderr 到 daemon_err.log，`[RPL]`/`[SLMREF]` 缺席是假象；
  相位实际在跑（活进程 ReadProcessMemory 读 `SLMReplaceRound` 静态变量实证）。
- `__except` 过滤器捕获 `ExceptionAddress`，减模块基址对照 `x64/Release/*.map`
  符号表定位肇事函数（`rel=0xE99xx` → `SolutionReplaceKRSQuestionFlowMapFunction`）。
- 函数内 `[RPLS] s=N` 阶段标记逐段二分：s=12 进 ante 循环后 AV；
  防护打印确认 `ante[0].KeySpace==nullptr`（序存在、槽未绑定）时
  `GetUIntElement` 宏裸解引用 `*(u32*)KeySpace` → 读地址 0 崩溃。
- 注意 MRFQ 回执魔数是 `0x51435250`（非 0x54504352）——写错被内核判 `.rcpt.bad`。

**根因（三层）**：
1. 部署期启发节点的 `AntecedentQuestionOrder`/`PostQuestionOrder` 存在
   已分配未绑定的空槽（`KeySpace=null`），边界收集循环直接 `GetUIntElement` AV。
2. PA/AP 重接循环里 `RemoveNumber=0` 写在 midJ 循环体内，
   每个 ante/post 条目重置计数——只保留最后一个匹配位且每轮都重查，
   后继含非摘除前驱时 `midK==PRemoveNumber → throw` 中止整个 Replace。
3. 前端 qflow `PackDone`（done 链）显示的是构建期快照 ante，
   非实时值——`a=40 ante=[39]` 是快照假象，live 判定须看活链 PackNode 帧。

**修复**（Solution/h.cpp/Solution.cpp，全部经 `[RPLS]` 阶段标记验证）：
- 4 处序槽读取前加 `KeySpace==nullptr || Size<4` 防护（`_AE1.._AE4`），
  坏槽打印 `ante-bad/post-bad/pa-ante-bad/ap-post-bad` 并 `continue`。
- `RemoveNumber=0` 提升出 midJ 循环，累计全部匹配位（原行为对多前驱节点错误）。
- 非匹配 ante/post 条目由 `throw` 改为 `continue`——界外前驱/后继保持有效。
- `svc.call` 包装须容忍 rsp 文件 exists/read 竞态与 .tmp 阶段。

**验证（活帧实证串行语义）**：投递 CalculatorStart，抓 `sandbox.step` qflow：
- 启发占位 `pending|0x100` 被捕获摘除（`[RMV] a=N ok=1`，6 个全摘）。
- 父链后继 `a=40 ante` 由 `[39]` 实时重接为 `[21]`（子图 P 边界叶）；
  保持 `tra-untractable` ~100 步直到子图叶节点 done 的同帧晋升 `tractable`。
  嵌套（CalcCompute 内 MathUInt*）同理逐级等待——父图尾部节点确实等
  全部衍生子图解决后才执行。

**期八-续（rmv=9999 部署型解法与边界索引容错，2026-11-12 修）**：

- **`rmv=9999` 语义**：`Solution_RemoveNode` 为 null 序的纯注入部署型解法
  （部署 SLM 节点，无摘除）。原 StructOk 把缺 `SL_APNode` 边界序当结构损坏
  throw——修法：`Domain`/`Solution_Information` 硬校验保留；`SL_APNode`
  缺失/非序降级为 `HasAPBoundary=false`，`BoundarySize(Slot)` lambda 对
  缺失子槽返回 0，四个边界收集循环全部改用安全尺寸。
- **边界索引越界**：部署解法 `SL_SecoundMapANode` 等边界序里可含不指向
  RemoveNode/AddNode 有效位的索引（实证 `idx=4` vs `n=3`）。四个收集循环
  的坏 IdxEle/越界/容量满三处 `throw` 统一改 `SvcDiagF` 诊断+`continue`/
  `break`——边界声明与节点表不一致按跳过处理，不再中止整个 Replace。
- **响应打包空槽 AV（task.register code=0/3 早退路径）**：
  `InitSandboxStepRange` 用 `UIntNewElementOrderFunction(0)` 填 ROut 槽，
  0 长序物理上是 `KeySpace=null` 元素；派发侧
  `GetUIntElement(GetEleOrder(ROut,1))` 裸解引用 → `mov ecx,[rcx]` rcx=0
  AV，宿主线程无 SEH 壳 → 进程死。修法：打包前校验槽为序且元素是有效
  UInt，空槽给安全默认值；宿主 op 派发补 `SvcSehGuardCall`。
- **`MaterializeSandboxSLM` 前置探测**：`.lan`/`.pi` 任一缺失直接返回
  失败（`[MAT] lan-ok/pi-ok/loaded`），不交给编译器 AV；路径必须双反斜杠
  `..\..\KRS\Data\KRS_Solution\`（C4129 坑）。
- **日志门控收尾**：Solution.cpp 全部 `[RPLS]`/`[RPLX] st=`/`[BK]` 转
  `SvcDiagF`（QA_DIAG 门控，stderr）；`[RPLX] seh-stage=`/`[RMV]`/`[FATAL]`/
  `[OPAV]` 等崩溃与状态指纹保留直写。注意 SvcDiagF 的 `
` 在脚本批量
  改码时会被写成真实换行（C2001），须文件字节级核验。
- **`Solution_Replacing` 先于 QFM 调用写入**：Replace 失败后槽位下轮
  res=3 进宽限 GC——SEH 失败不自重试，无需失败计数。
- **验证**：单 daemon + `sandbox.inspire.start`/`task.register` +
  CalculatorStart 单投——18×`res=1` 0×`res=0`，`bidx-oob i=0/1 idx=4 n=3`
  正常跳过，0 次 seh-stage，Answer=7，~190 步完成。

**残留**：
- MathUIntAdd 偶发捕获停摆（catch 链耗尽/工作线程 AV）——引擎层既有遗留。
- 极早期 StructOk 段（Domain.KeySpace 悬空）仍可能单次 AV（+0x2FA），
  状态已置 Replacing → 下轮 GC 自愈。

**期八-续3（BsSplicePosterPlaceholder 两级 null-KeySpace 写 AV，2026-11-12 修）**：

- **症状**：包内 CalculatorStart 派生投递后 `[SPL] seh p=N pend=0 code=0xC0000005`，
  链收干（`[FIN] starved=1`）无结果表单；SEH 壳只报 code 不报地址。
- **定位手法**：`__except` 筛选器里取 `GetExceptionInformation()->ExceptionRecord->
  ExceptionAddress` 打进 `[SPL] seh ... ea=%p`（`GetExceptionInformation` 只能在
  筛选器表达式里调用，函数体内是 C2707）；`ea - 装载基址 = RVA`；map 里
  `0001:xxxxxx` 是**节内偏移**不是 RVA（.text 基址 0x1000，比较前 RVA-0x1000）；
  dumpbin /DISASM 对 faulting 指令。
- **根因（两处写穿空元素）**：
  1. `Element SuccEle;` 默认构造 `KeySpace=null`，直接 `GetUIntElement(SuccEle)=v`
     → `mov [r14],eax` r14=0 写地址 0。修法：复用已 `NewUIntElementFunction` 的
     `UIntElement`。
  2. **`UIntNewElementOrderFunction(N, Order)` 只建 N 个空槽**（子元素全部
     `ZeroElementFunction`，`KeySpace=null`）——写子元素前必须逐个
     `NewUIntElementFunction(EmptyElement, GetEleOrder(Order,i))`。
     splice 回填 `Pend.PostQuestionOrder` 槽值时裸写 → `mov [rcx],eax` rcx=0。
- **附带防护**：`GetEleOrder(E,i)` 是无界宏 `((Element*)E.KeySpace)[i]`——
  splice 入口补 `GetEleOrderSize(Pend/Poster) > MapActiveState`（节点 9 槽
  0..8，PostQuestionOrder=1/Ante=0/MapActiveState=5）；SuccNode 补
  `GetEleOrderSize > AntecedentQuestionOrder`；分配后复核 `PendPost` 有效再写，
  失败打 `[SPL] pendpost-bad`；入口拒绝打 `[SPL] skip`（QA_DIAG）。
- **验证（包内沙盒干净单投）**：`MathUIntInit/InitB/Add/CalcResultForm`
  四路 splice 全 `[SPL] poster=N pend=0 n=1` 成功、0 次 seh、0 [AMD]；
  SEM 释放序 `InitB→Add→ResultForm→Compute→Start`（子先父后串行正确）；
  `2.form CalcResult Answer='11'`（5+6）；`[FIN] starved=0`。
- **残留风险**：`GetQuestionFlowMapFunction` 对 addr=0 复用槽返回的节点视图
  若 `Size<6*16` 会被 skip 而非修复——当前实现下未触发，若再现查
  `[SPL] skip` 的 `dsz` 字段。

**期八-续4（DbgRoutes 不入库 + BKDom 悬空 + Common 变量误播种，2026-11-12 修）**：

- **症状**：`sandbox.inspire.start` 后 `DbgCatchKeyedPending` 每轮
  `[PDD] construct-throw-element`（语境项 `DbgRoutes` 缺失）→ 捕获链无限重试
  → DEPL 风暴（`[RPLX] rmv=9999 add=3` 数百次）；step 超时、daemon 假死。
- **定位手法**：
  1. EES put 是否生效必须看 **`[EES] put` + `[EEP]` 成对**——put 后无 EEP
     = 提交前抛异常。`DbgCtxPutItem` 的 `catch(...)` 静默吞掉，加
     `[CTXPUT] throw` 指纹才显形（抛 `Element` sz=5，非 SEH）。
  2. put 内部阶段探针（put-s1/s2/s2b/s3/s4…）：定位抛在 `SubEESOutTest`
     ——`addr=UINT_MAX` + `out=1` → **put 只允许写已 Login 键**。
  3. `DbgRoutes` 因出现在 SL_FirstMap 叶子里被 `InitSandboxCommonVars`
     的 `InFM` 排除，只能走 `DbgCtxPutItem` 显式管理，而新版丢了旧版的
     Login 步骤（git 历史可查）。
- **根因与修复**：`DbgCtxPutItem` 补回 `Read 探测→Login+Sort→Put` 序列。
  验证：`addr=92`→`out=0`→全阶段过→`[EEP] newsz=1024`。
- **`ServiceRouteDomain` 浅别名悬空（构建期 0xC0000005）**：`|=` 把
  `DbgRoutes` 签出值的 route name/SLM 及 `Range[0]` BCR 别名进长期存活的
  `BKDom`；签出归还后底层释放 → `BootstrapBuildKeyedSolutionFunction` 内
  `ElementEqualFunction` 读悬空键 AV（`[BK] cmp k=2` 后崩）。修：
  三处全改 `DeepCopyElementFunction`（**仓库真名，无 `DeepCopyElement`**）。
  `|=`=浅绑定、`&=`=移动语义——跨生命周期数据一律深拷贝。
- **`InitSandboxCommonVars` SuperIndex 误播种**：`SuperIndex` 型
  BaseInformation 的 Common 参数（`One`/`SvcDir`/`TagStrC` 等）被播种成
  **原始 SI 字节**（`\x01\x80P` 3B）遮蔽 BSDM 字典解析 → `ServiceOrderItem`
  要求下标 `Size==4` → `Idx=UINT_MAX` 静默写空 → `Parsed` 三项全空 →
  `CalcPostKeyedTask key= hit=0` 卡 Wait。修：播种跳过 SuperIndex 型
  （`Two`/`Zero` 等已解析 UInt 项被 Read 探测跳过故幸存，是掩盖变量）。
- **`sandbox.task.register` 未物化 Common 变量**：注册路径只建 SLM+追加
  `DbgRoutes`，`CalcInitIntA` 类 String-Common 常量从未物化 → PD 叶
  `{FE01,'CalcInitIntA'}` Get 抛异常 → 节点无限 Tractable 重试
  （`[PDM] enter mi=ConstantLoginUInt`×5 + `construct-throw-element` 指纹）。
  修：注册路径物化成功后调 `InitSandboxCommonVars`（须放
  `DbgRoutesItemAppend` **之前**——append 内 AV 时其后代码不可达）。
- **工具坑**：脚本字节补丁把 `\n` 写成真实换行断 C 字符串（C2001/C1057）——
  用显式字节 `[92,110]` 或构建后字节核验；`/EHsc` 下 `catch(...)` 拦不到
  SEH，含 C++ 对象函数内不能 `__try`（C2712/C2713）→ 纯 C++ 内层 + 独立
  `noinline` SEH 外壳双层包装。
- **残留（当前阻塞）**：CalcIntInit 子链（b1,6节点）全 done 后，
  b0 的下一占位 a=37 `CalcIntInitB` 停在 `f=0x104`（inspire+untractable）
  不解锁；daemon 随后冻结（日志停增、19 请求积压、内存静止 5.99GB=
  死锁非自旋）——疑为子图完成屏障释放路径阻塞，待查。
**期八-续5（0x104 占位不解锁的完整根因链，2026-11-12）**：

- **关键澄清 1：`[CHF] snap f=` 是构建期快照，非实时态**。用它判断
  "节点卡住"会误判；实时态必须看 `[ALOT]/[PDM] enter` 归因。
- **关键澄清 2：状态码真值**（`QuestionNode_Base.h`）：
  `QN_Zero=0 Processed=1 Tractable=2 Pending=3 Untractable=4 Wait=5
  Success=6 TraUntractable=7`。故 `f=0x7`=**TraUntractable**（等前驱），
  `f=0x2`=Tractable（可派发），`f=0x104`=inspire+Untractable，
  `f=0x103`=inspire+Pending（可捕获）。
- **根因 A：`InitSandboxCommonVars` 用 `SuperIndexSetTest(BaseE)` 判
  "SI 型"是错的**——该测试对所有 BaseInformation 元素都返回真
  （`[CVM] p ... si=1` 对 13B 字符串 "CalcInitIntA" 也为 1），导致
  `addn=0` 全参数被排除、Common 常量一个都不物化。正确判据是
  `SLPD_BIType` 的 UInt 类型码：`GetUIntElement(BITypeE) ==
  SuperIndex_Type(=2)`（`Solution_Language.h`：String=0 UInt=1
  SuperIndex=2 Bool=3 Empty=4）。修后 `[CVM] enter ... addn=4`。
- **根因 B：rearm 谓词缺 sem-busy 门控**。`DbgPendingRouteHit` /
  `DbgPendingDictHit` 只判"挂起项命中路由/字典"，不看同键链是否
  在飞；捕获扫描侧有 `BootstrapInspireSemBusyEl` 门控（打
  `[SEM] catch-skip busy`），rearm 侧没有 → 每轮排空即重部署捕获链
  （`[RPLX] rmv=9999 add=3` 无限），业务节点被机件链抢占饿死。
  修：两处 Hit 判定后补 `BootstrapInspireSemGateOn() &&
  BootstrapInspireSemBusyEl(MI) → Hit=false; continue;`。
- **定位手法（看门狗 `[WD]`，已落码 ServiceDaemon.cpp）**：每 5s 打印
  `[WD] qfm=%d/%d srw=%p krs=%d/%d slm=%d/%d allot=%d tid=%d`。
  判读：三把锁 `-1/0` = 空闲（真死锁时必为 `owner!=-1 / count>0`）；
  `srw` 指针高频抖动（如 A3CB↔A3CD）= 有线程反复取放锁（活锁/自旋，
  不是死锁）；`allot=1 tid=N` 且 N 存活 = 派单工作线程在节点函数内。
  **注意** `_Mtx_internal_imp_t` 无 `Ptr` 成员（C2039）——SRW 要用
  偏移读：`*(void**)((char*)QM + 0x10)`。
- **验证（已达成）**：`7+2` 全链跑到结果表单，`2.form` 内容
  `MRFQ CalcResult/result/Answer = "9"`，五条链 b0 CalculatorStart(30)
  b1 CalcIntInit(6) b2 CalcIntInitB(6) b3 CalcCompute(3)
  b4 CalcResultForm(27) 全部建成。
- **残留（未解）**：①b0 仍有 inspire 占位停在 `0x104`（同一占位被
  反复命中→重建子链，`[RPLX] rmv=9999 add=3` 周期性复现），说明
  SolutionReplace 的 `RemoveNode` 未摘除已消费占位；②子链节点
  多停在 `TraUntractable(0x7)`，泵线程只推进机件
  `KRSPollingDrivenZeroAllotPD`（`[AMN] node=3 ... mitxt=` 反复），
  业务派单工作线程 `allot=0 tid=0` 未被持续触发 → 业务节点饿死；
  ③`2.rcpt` 已由驱动回执但未变 `.rcpt.done`（结果链 ServiceFormReceipt
  未消费）。下一步应查 `SandboxAllotAsync` 的触发条件与
  `RemoveNode` 占位摘除路径。
- **根因 C（2026-11-12 修）：静默栅一次性误置且不可撤销 → 业务链永久饿死**。
  `BootstrapInspireWindDown` 判定 `HasWork=false` 时调
  `QuestionFlowQuiesceSet(Engine)`，此后 `KRSPollingDrivenZeroAllotPDFunction`
  对非白名单（`QuestionFlowQuiesceBypass` 的 AllowNames）节点一律
  `continue` 不派发。而 `QuiescePhase = APosted` 一旦置位，WindDown 内
  所有工作判定（Pending/Tractable/TraUntractable/SolutionManager）都被
  `!QuiescePhase` 短路 → `HasWork` 恒 false → 栅永不复位。
  **症状**：子链节点停在 `Tractable(0x2)`/`TraUntractable(0x7)` 不动，
  `[AMN] node=3 ... mitxt=KRSPollingDrivenZeroAllotPD` 反复，
  `allot=0 tid=0`（工作线程瞬间退出）、三锁空闲、`srw` 抖动——易误判死锁。
  **修复**：新增 `QuestionFlowQuiesceClear(Element&)`（`QuestionNode_Base.h/.cpp`，
  `QuestionFlowQuiesceMap.erase(KeySpace)`），并在
  `KRS_PollingDrivenZero.cpp`（AllotPD）与 `PollingDriven_Zero_Base.cpp`
  两处静默栅分支改为「见到真实业务节点即撤栅放行」——删除原来的
  `continue`，改为 `QuestionFlowQuiesceClear(Range)` 后正常派发。
  **验证**：修后 `[PDM] enter mi=TwoIntAdd` 首次出现（业务原语真正被派发），
  b3 CalcCompute 链建成并推进到 `CalcPostKeyedTask`。
  **残留**：`TwoIntAdd` 进入后不返回、`[WD] qfm=<tid>/1` 显示 QFM 锁被
  另一线程持有（AllotPD 全程 `lock_guard QFMLock`），疑似等待型 PD 未
  让位 → 泵线程取不到锁无法 RecyclePD 收割。下一步应在 AllotPD 派发
  等待型 PD 时释放 QFM 锁（或在 PD 执行体内挂 `BootstrapWaitYieldHookSet`
  同款让位），并核对 `QuestionFlowExecInFlight` 计数是否把该 PD 计入。
- **根因 D（2026-11-12 落码）：AllotPD 持 QFM 锁同步执行 PDMain**。
  `KRSPollingDrivenZeroAllotPDFunction` 开头 `lock_guard QFMLock`，随后在
  同一作用域内 `PDMainGuarded(PDElement)` 同步执行节点函数——等待型节点
  （ServiceFormReceipt 60s / CalcWaitItem 30s / 数学等待原语）执行期间
  QFM 锁被长期占用，泵线程的 `RecyclePD`/`BackPush` 与请求线程全部取不到锁。
  **修复**：PDMain 前后做「按深度全释 → 执行 → 按原深度重锁」：
  `HoldDepth = QuestionFlowMapHoldDepth(); if (HoldDepth>0)
  QuestionFlowMapDrainSelf(); try { PDMOk = PDMainGuarded(PDElement); }
  catch(...) {} for (L<HoldDepth) QuestionFlowMapMutex.lock();`
  （外层 `lock_guard` 析构仍配平；与 `SvcSandboxWaitYield` 同语义）。
- **残留（未解，2026-11-12 实测）**：让位落码后 `[WD] qfm=<tid>/1` 仍出现
  且 `tid != allot tid`——说明还有**第三条路径**持 QFM 锁长时间停留。
  已知候选：泵循环的 `KRSPollingDrivenZeroRecursionReplaceFunction` /
  `ReplaceFunction` 相位（持锁做构建/替换，内部可能再进
  `BootstrapBuildInspireSolution` / `BootstrapSettleCatchItem`）；以及
  `[PDM] enter mi=TwoIntAdd` 打印后 `ees-subn` 未打印即停住——这两行只是
  纯内存访问，卡住说明线程整体被挂起而非函数内阻塞。下一步：在 `[WD]`
  增打主线程/泵线程 tid 区分持有者身份，并给 Replace 相位加入口/出口指纹。
- **分析方案（可复用，零日志开销相位指纹）**：在统一相位入口
  `SandboxPhaseSafe` 埋 `gSvcPumpPhaseFn/gSvcPumpTid` 两个 volatile（相位切换
  只做内存写，不打日志），配 `SvcPumpPhaseText()/SvcPumpPhaseTid()` 导出；
  看门狗 `[WD]` 每次输出追加 `phase=%s ptid=%lu stage=%u node=%u mi=%s`。
  `stage/node/mi` 取 `PDZLastActiveStage/PDZDiagLastAllotNode/PDZDiagLastAllotMI`。
  **一次冻结即可判定**：锁持有者 tid == ptid → 泵相位自身持锁；≠ → 别处。
  注意 `namespace Q_A` 作用域：`ServiceDaemon.cpp` 里声明/调用必须写成
  `Q_A::SvcPumpPhaseText()`（在函数体内不能写 `namespace Q_A {}`）。
- **根因 E（2026-11-12 定位）：RecursionActive 内联执行机件节点后不回写
  Success → 同一节点每轮重复执行且持 QFM 锁**。`[WD]` 实证
  `qfm=<pump tid>/1 + allot=1 parked + phase=AllotPD + stage=6 +
  mi=KRSPollingDrivenZeroRecycle`：泵线程在 `RecursionActive` 遍历到
  Tractable 机件节点、内联执行其函数、随后回写条件
  `WBState == QN_Wait && MI 指针相等` 不满足 → 节点仍 Tractable → 下轮
  再次内联执行，全程持 QFM 锁，异步派单工作线程在 AllotPD 入口饿死。
  **修复**：回写条件放宽为 `(WBState == QN_Wait || WBState == QN_Tractable)`
  且保留 MI 指针校验。**验证**：`sandbox.step` 从 48 步推进到 471 步（10×），
  卡点从 `mi=KRSPollingDrivenZeroRecycle` 前移到 `mi=KRSPollingDrivenZeroReplace`。
  **反例记录**：曾尝试把 Recycle/Replace/PushBack 等一并加入「泵线程跳过
  内联执行」集合（与 AllotPD 同款），结果**引入新活锁**——跳过执行后节点
  不置 Wait，回写门永远不满足，节点永留链上。已回滚。教训：`RecursionActive`
  的内联执行必须保留，只能修回写门。
- **残留（未解）**：卡点前移到 `Replace`（node=1），签名相同（机件节点每轮
  重复 + 持锁），且历史日志显示该相位反复打 `[RPLX] st=0 rmv=9999 add=3`
  ——即每轮对同一解法做「整图删除 + 重建」，替换永不完成。下一步应查
  `KRSPollingDrivenZeroReplaceFunction` → `SolutionReplace` 的完成判定，
  特别是 `rmv=9999`（删除全部哨兵）在何种条件下会被反复触发。
- **更正：`[RPLX] rmv=9999` 不是「删除全部」**——它是
  `Solution_RemoveNode` 为 **NullElementSet 的哨兵值**（打印代码里
  `NullElementSetTest(...) ? 9999u : size`）。真实形态
  `st=0 rmv=9999 add=3` = Pending + RemoveNode 空 + AddNode 3。
- **根因 F（2026-11-12 修）：`SolutionReplace` 的状态回写落在视图上，
  管理器槽位仍是 Pending → 每轮重复整图替换**。
  `ReadKRSSolutionManagerFunction` 用 `Range |= 槽内元素` 返回视图；
  `SolutionReplaceKRSPollingDrivenFunction` 里
  `GetUIntElement(GetEleOrder(Domain, SolutionState)) = Solution_Replacing`
  写的是视图，下一轮 `ProcessSlotSafe` 仍读到 `Solution_Pending(0)`，
  于是 `[RPLX] st=0 ...` 每轮重现、泵线程持 QFM 锁反复整图替换。
  **修复**：在 `KRSPollingDrivenZeroReplaceFunction` 的 `SlotResult==1`
  分支里直接定位管理器槽并写回：
  `GetEleOrder(GetEleOrder(GetEleOrder(Mgr, KRSSolutionOrder),
  idx/PageSize), idx%PageSize)` → `SolutionState = Solution_Replacing`
  （带 `NullElementSetTest` + `GetEleOrderSize > SolutionState` 守卫）。
  **验证**：卡点从 `mi=KRSPollingDrivenZeroReplace` 消失。
- **根因 G（部分修）：RecursionActive 的 Success 回写用 MI 指针身份校验**，
  replace/defrag 后 MI 缓冲重分配导致指针不等 → 节点永远 Tractable →
  每轮重复内联执行。修：回写门放宽为
  `(WBState == QN_Wait || QN_Tractable)` + MI 指针或**内容**身份兜底
  （`PDZLastActiveMIText` 与 `WBMI` 字节比较，要求 `Size` 一致）。
  注意内容兜底过严会失效（MI 是否含 NUL 结尾决定 `TxtN == Size-1`），
  必要时改 `memcmp(..., min(TxtN, Size))`。
- **验证进度**：`sandbox.step` 48 → 101 → 471 步（卡点在不同机件节点间轮换：
  Recycle → Replace → Recycle）。**尚未跑到 finished**。
- **残留（未解）**：`Recycle` 机件节点仍每轮被 `RecursionActive` 选中并
  内联执行（`[WD] stage=6 node=5 mi=KRSPollingDrivenZeroRecycle` 稳定复现），
  说明 Success 回写仍未命中该节点，或节点被 Replace/Defrag 重新挂回
  Tractable 链。下一步：在 `RecursionActive` 回写分支加指纹打印
  `WBState/MiSame/MISize` 三个实际值，确认是「条件不满足」还是「写入被覆盖」。
- **根因 G 的验证结论（2026-11-12，`[WB]` 指纹实测）**：
  `[WB] node=5 st=5 ok=1 misame=1 misz=28 amisz=28 post=6`
  → 执行前 `QN_Wait(5)`、回写门满足、MI 指针/大小匹配、**回写后
  `QN_Success(6)` 成功**。**回写不是瓶颈**，此前的假设被证伪。
  既然回写成功，`RecursionActive` 每轮仍见到同一 `node=5`
  `mi=KRSPollingDrivenZeroRecycle`，说明驱动力在别处：
  ①该机件节点被 Replace/Defrag 重建或重新挂回 Tractable 链（槽位复用
  成同类型新节点，初始态又是 Wait/Tractable）；②或泵线程并非在循环，
  而是**卡在 stage=6 之后**的某一行（`[WD]` 连续采样均为 stage=6，
  概率上排除"随机采样落在 6"）。
- **反例（第二次，已回滚）**：回写门放宽后再试「泵线程跳过 Recycle/
  Replace/PushBack 内联执行」，仍然卡在同一签名（step 57/58、
  `stage=6 node=5 mi=Recycle`）——证明跳过执行**不是**解决路径，
  回写门放宽也不是循环的驱动力。两次尝试均失败，勿再走这条路。
- **待验证的下一步（明确）**：在 `RecursionActive` 的 while 顶部与
  `stage=6` 之后各加一个 tick 计数指纹（`[RA] iter=%u addr=%u next=%u`），
  区分「while 在推进（循环）」与「卡在 6 之后某行（挂起）」。若是后者，
  对 `ZeroElementFunction(AM 0/1/2)`、`ReadQuestionFlowMapFunction`、
  `SetQuestionNodeStateFunction` 三者逐一加 tick 定位。
- **当前总进度**：`sandbox.step` 48 → 101 → 471（卡点在机件节点间轮换），
  已确认「回写成功」，尚未跑到 `finished`。累计修复根因 A–F 均有效
  （业务原语 `TwoIntAdd` 可被派发、Replace 不再每轮整图重做），
  剩余为机件节点重复执行/挂起问题。

---

## 期八-续6（2026-11-12）：QFM 递归锁计数中毒 / 字节-元素混淆 / SEH 捕获盲区

本轮把「daemon 冻结」的真相彻底钉死：**不是死锁、不是回写失败、不是机件图
重复执行，而是 QFM 递归锁 `_Count` 簿记中毒**，外加两处
`GetEleOrderSize` 字节/元素混淆。修完后 `sandbox.step` 从「第 4 步就超时」
变成「稳定推进 400 步无失败」，14 个任务键全部注册成功。

### 症状

- `sandbox.step` 在第 4/50/51 步超时失败（`pay=None`），daemon 仍活着。
- `[WD] qfm=<tid>/528046628 srw=... allot=1`、`[WD] qfm=<tid>/1519819438`、
  `[WD] qfm=<tid>/-1 srw=0000...1`——**`_Count` 是天文数字 / 负数**。
- 工作线程停在 `AllotPD` 入口，`phase=AllotPD ptid=<与 allot 同 tid>`。
- `[OPAV] sandbox.task.register code=0xC0000005`：部分键注册失败
  （CalculatorStart / CalcIntInit / CalcCompute / CalcResultError）。

### 定位手法（可复用）

1. **`[WD]` 第二字段就是 `_Count`**：`qfm=<owner tid>/<_Count>`。
   正常持锁深度只有个位数；出现 5 亿 / 15 亿 / -1 即为簿记中毒，
   不必再怀疑"节点重复执行"或"回写失败"。
2. **`ptid == allot tid` 是正常的**：`SandboxAllotAsync` 的 detach 线程
   自己调 `SandboxPhaseSafe`，所以 `SvcPumpPhaseTid()` 与
   `SvcSandboxAllotWorkerTid()` 必然相同。**不要**据此推断"泵线程=派单线程"。
3. **stage 编号语义**（`PDZLastActiveStage`，volatile 全局，最后写入值）：
   `1` 取 Next / `2` 读完节点 / `3` 建域 / `4` 建 map / `5` 执行前 /
   `6` 执行后 / `17-18` 清 AM / `19-20` 回读节点 / `21` 回写 /
   `22` 循环尾推进 / `7-16` AllotPD 各段（7 起首扫描、10 命中、
   11 建 PD、12 绑 EES、13 准备 PDMain、16 执行中、14/15 收尾）。
   `phase=AllotPD` + `stage=22` 说明泵线程在 RecursionActive 循环，
   AllotPD 尚未进入函数体（卡在 `lock_guard`）。
4. **`[WB]` 门控放开到所有机件**（`PDZLastActiveMapFn != 0`）：
   一次运行即可看到 5 个机件节点各自 `st/ok/post`。
   `[WB] node=1..5 st=5 ok=1 post=6` 各 2560 次 / 24 步
   = **机件图每步空转 ~107 轮**，但每次回写都成功。
5. **`[PDM] enter` 计数是派单真伪的唯一判据**：零次 = AllotPD 从未
   派发任何业务节点，`allot=1` 只是 busy 卡住，不是"正在跑长 PD"。

### 根因（因果链）

**A. `_Count` 正反馈爆炸**
`KRSPollingDrivenZeroAllotPDFunction` 让位段写作：

```cpp
unsigned int HoldDepth = QuestionFlowMapHoldDepth();  // 读 _Count
if (HoldDepth > 0) QuestionFlowMapDrainSelf();
PDMainGuarded(...);
for (unsigned int Lk = 0; Lk < HoldDepth; Lk++) QuestionFlowMapMutex.lock();
```

一旦 `_Count` 被 SEH 路径污染成 `-1`，`(unsigned int)(-1)` = 4294967295
→ `for` 循环 lock 42 亿次 → `_Count` 变成 5 亿/15 亿 → `unlock` 永远
无法归零 → SRW 永占 → 所有线程永久阻塞（daemon 假死、零 CPU）。

**B. SEH 壳过度排水（污染源）**
`SandboxPhaseSafe` / `PDZPhaseSafe` 的 `__except` 里原本调
`QuestionFlowMapDrainSelf()` **全层排干**。若调用者自己持锁（嵌套相位、
`CalcWaitItem` 内联泵），调用者的 `lock_guard` 随后析构会再 `unlock`
一次未持有的锁 → `_Count` 变负。

**C. `GetEleOrderSize` 返回字节数，与元素索引直接比较**
两处：
- `DbgRoutesItemAppend`：`GetEleOrderSize(IV) > Slot`（`isz=64` vs `slot=10`）
  → `GetEleOrder(IV, 10)` 越界 → `[OPAV]` AV。
- `ServiceSandboxTaskRegisterFunction`：`N = GetEleOrderSize(*gDbgRoutesEl)`
  当槽数用 → 边界检查形同虚设。

**D. `UIntNewElementOrderFunction(N, Order)` 的 N 是字节数**
inspire.start 建 `DbgRoutes` 表写 `GetUIntElement(U) = 64` → 只得到
**4 个槽**（64/16）。第 5 个 `task.register` 起 `SetSandboxCode(Range, 4)`
（容量满），后续键全部失败。必须写 `64 * sizeof(Element)`。

**E. `InitSandboxCommonVars` 的 AV 逃出 `catch(...)`**
Common 参数播种做语境项 Login/Put，坏槽触发 0xC0000005——**SEH 不是
C++ 异常**，`try { } catch (...) {}` 捕不到，整个 `task.register` 以
`[OPAV]` 失败。

**F. `PumpOwnedPhase` 跳过集合过大**
step 泵序列只有 `RecReplace/Replace/AllotPD/RecActive/RecPushBack/
RecRecRecycle/RecyclePD`，**没有 `KRSPollingDrivenZeroRecycleFunction`**。
把 Recycle 机件节点也加入跳过集合 = 业务节点永不回收 + 机件图空转
（`stage=22` 无限循环、`[AMN] node=3 AllotPD` 2869 次）。
只能跳过 `AllotPD`（业务派单已有异步线程 + 泵序列承担）。

### 修复（均已落码）

1. `RecursiveMutexHoldDepth`：`_Count <= 0` 返回 0，`> 64` clamp 到 64
   ——切断 `(unsigned)(-1)` → 42 亿次 lock 的正反馈。
2. 新增 `RecursiveMutexDrainSelfCount`（返回实际解锁层数）+
   `QuestionFlowMapDrainSelfCount()`；AllotPD 重锁按**实际解锁层数**
   配平，不再按读出的 `_Count`。
3. 新增 `RecursiveMutexRescuePoisoned`：`_Count > 100000` 或 `< 0` 或
   `(_Count == 0 && SRW != nullptr && owner != -1)` → CAS 认领 →
   `_Count = 1` → `unlock` 释放 SRW。看门狗 500ms 巡视三把锁
   （QFM/KRSWrite/SolutionManager）。
4. `SandboxPhaseSafe` / `PDZPhaseSafe` 的 SEH 分支改为
   「入口记 `EntryDepth`，SEH 后只 `unlock` 到 `EntryDepth`」——
   保留调用者锁层。
5. `DbgRoutesItemAppend` / register 容量检查全部改为
   `GetEleOrderSize(...) / sizeof(Element)`。
6. inspire.start 的 `Routes` 容量改 `64 * sizeof(Element)`。
7. 新增 `InitSandboxCommonVarsGuarded`（`__try/__except` 壳），
   register / inspire.start 三处调用全部改走它。
8. `PumpOwnedPhase` 收窄为只跳过 `KRSPollingDrivenZeroAllotPDFunction`。

### 验证配方

```bash
# 1) 停进程 + 构建（必须先停，否则 LNK1201）
taskkill //F //IM Service_Base.exe
"/c/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/MSBuild.exe" \
  Service_Base/Service_Base.vcxproj -p:Configuration=Release -p:Platform=x64 -v:m -nologo

# 2) 部署到沙盒运行时目录（不是仓库根 x64/Release）
cp Service_Base/x64/Release/Service_Base.exe \
   前端网页/app/data/sandbox/dbg/x64/Release/

# 3) 重启（沙盒模式 + 诊断）
cd 前端网页/app/data/sandbox/dbg/x64/Release
QA_DIAG=1 ./Service_Base.exe --daemon --sandbox > daemon_out.log 2> daemon_err.log

# 4) 驱动（14 键注册 + 投递 + 泵步 + 自动回执）
python tools/_calc_drive3.py 7+2 250

# 5) 判读
grep -a "\[WD\]" daemon_err.log | tail -3      # _Count 必须个位数
grep -ac "\[PDM\] enter" daemon_err.log        # 派单真伪
grep -ac "\[OPAV\]" daemon_err.log             # 注册 AV
```

**本轮达成**：14 键全部 `ok=True`；`_Count` 稳定 1-2；`sandbox.step`
400 步无失败；`AOutS='7'`、`BOutS='2'`、`BodyP` 32B 包已产出；
输入表单（`Calculator`/`expr`/`Expression`）已生成并回执。

### 残留（明确、可继续）

1. **`[PDM] enter` 仍为零**：AllotPD 不派发业务节点 → 业务 QFM 里没有
   可执行业务节点（`sandbox.step` 的 `flow.nodes` 为空）。需查捕获替换后
   子链节点落到了哪个 QFM（inspire 专用引擎 vs 主引擎）以及
   `SolutionReplace` 的 AddNode 是否真的写进了被泵的那张 QFM。
2. **机件图空转**：`[WB]` 5 节点各 2560 次 / 24 步（~107 轮/步）。
   已尝试按 MI 文本含 `"RecursionMap"` 做 3ms 退避，**未命中**
   ——说明机件图根节点的 MI 文本不是这个串，需先打印
   `RecursionReplace` 里 `PendingNode` 的 MI 实际文本再定判据。
3. `CalcWaitItem` 30s 等待 + 每轮 7 相位使单步 ~1s，`sandbox.step`
   客户端超时 30s 时会在 ~50 步处失败（不是死锁，是节奏）。
4. `svc_engine_crash.log` 里 `[AMD] av` 曾在
   `BootstrapBuildKeyedSolutionFunction+0x0` 出现；加细探针
   （`[BK] cmp k=%u copied/eq/eqdone/zdone`）后**不再复现**
   ——典型内存布局敏感 bug，需保留细探针以便复发时定位。

### 教训（避免重走）

- **不要**用 `ptid == allot tid` 推断线程身份，它天然相同。
- **不要**把 `_Count` 巨值解读为"锁被长期持有"，那是簿记损坏。
- **不要**在 SEH 壳里无条件全层 `DrainSelf`——会解掉调用者的锁层。
- **不要**跳过 `KRSPollingDrivenZeroRecycleFunction` 机件节点，泵序列
  里没有等价相位。
- `GetEleOrderSize` / `UIntNewElementOrderFunction` 都是**字节**语义，
  与元素索引混用是本仓库的高频坑（已踩三次）。


---



## 期八-续7（2026-11-12）：`DbgPendingRouteHit` 的 `continue` 死循环（沙盒 step 永久卡死的真根因）



### 症状



- `sandbox.step` 从某个固定步号（本次第 51 步）起**永不返回**，客户端超时；

  此后 `service.ping` 也超时 —— daemon 整体假死。

- 进程仍存活、线程数降到 3、**单核 ~37% CPU 自旋**、工作集稳定在 ~2GB。

- 业务侧已产出输入表单 + 回执已被消费（`1.rcpt.done`），但链不前进。

- `[WD] qfm=<泵线程 tid>/1 srw=<固定指针> allot=1 tid=<工作线程> phase=AllotPD

  ptid=<工作线程> stage=22 node=5 mi=KRSPollingDrivenZeroRecycle`

  —— **QFM 锁被泵线程持有**，派单工作线程在 AllotPD 入口等锁。

- `[QN] step=N bend=41 bpgs=3` —— 节点地址空间只有 41，**排除节点爆炸**。

- 卡死前最后几条业务指纹固定为：

  `[RTD] bcr-in` → `[BSL] hit` → `[SEM] acquire key=CalcIntAdd` → `[RL] s5`。



### 定位手法（可复用）



1. **零开销相位标记不够用**：`SandboxPhaseSafe` 已埋 `gSvcPumpPhaseFn`，

   但它被两个线程共享，工作线程一进 AllotPD 就把相位覆盖成 `AllotPD`，

   泵线程的真实位置丢失。

2. 因此加**面包屑计数器** `gSvcPumpCrumb` / `gSvcAllotCrumb`（volatile 全局，

   只在泵循环各检查点写一个整数，不打日志），看门狗每 5s 连同锁状态

   打 `[CRB] pump=<crumb> allot=<crumb>`。一次冻结即可定位到具体检查点。

   - 泵检查点：5 循环顶 / 11–17 七个相位 / 18 补链 / 19 排空计算 /

     23 排空求值 / 24 进 if-body / 25 重部署前 / 26 重部署后 / 27 活性判定 /

     31–34 快照各段 / 35 返回。

   - 关键读法：`pump=drained-true`（24）说明泵停在重部署条件求值里，

     而不是在相位内。

3. 再用 `[SLW]`（单相位 >300ms 才打印，附 `qend/pgs`）排除"相位本身慢"。

   本次 `[SLW]` 只有 2 条 400–900ms，与 30s+ 的卡死不符 → 卡点在相位之外。

4. 对照 `[QN] bend` 判断是否地址空间膨胀（本次 41，排除）。



### 根因



`ServiceEngine.cpp` 的 `DbgPendingRouteHit`（rearm 谓词之一，**持 QFMLock**）

在 in-flight 门控里写成了：



```cpp

if (Hit && BootstrapInspireSemGateOn() && BootstrapInspireSemBusyEl(MI)) {

    Hit = false;

    continue;          // ← 致命

}

...

GetUIntElement(Addr) = GetUIntElement(Next);   // 链推进被 continue 跳过

```



`continue` 跳回 `while (!Hit && Addr != UINT_MAX)`，`Addr` 没有前进，

同一个挂起节点被无限重试：信号量一直忙 → 一直 `Hit=false` → 一直 `continue`。

**死循环 + 全程持有 QFM 递归锁**，于是：



- 泵线程（=请求线程）永不返回 → `sandbox.step` 超时、`service.ping` 超时；

- 派单工作线程在 `AllotPD` 的 `lock_guard` 上永久等待 → `allot=1` 恒定；

- 自旋消耗一个核（~37% 全机 CPU）。



同文件 `DbgPendingDictHit` 的同一门控**只写 `Hit = false;`**（正确），

所以只有 route-hit 路径会死循环 —— 这正是"只有注册了路由键的任务会卡"的原因。



### 修复



1. `DbgPendingRouteHit`：删掉 `continue`，只保留 `Hit = false;`，

   让循环继续走到链尾推进。

2. 给 `DbgPendingRouteHit` / `DbgPendingDictHit` 都补**环保护**：

   `HitCap = QFM_End + 64`（上限 0x400000），超限打 `[CYC] routehit|dicthit chain`

   并 break —— 与仓库既有 `[CYC]` 约定一致。

3. 保留 `[CRB]` 面包屑与 `[SLW]` 慢相位探针（低频，长期诊断价值高）。



### 验证



```bash

taskkill //F //IM Service_Base.exe

"/c/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/MSBuild.exe" \

  Service_Base/Service_Base.vcxproj -p:Configuration=Release -p:Platform=x64

cp Service_Base/x64/Release/Service_Base.exe 前端网页/app/data/sandbox/dbg/x64/Release/

cd 前端网页/app/data/sandbox/dbg/x64/Release && ./Service_Base.exe --sandbox --daemon

# 另开：每轮重启 daemon 跑一组表达式

python tools/_calc_drive3.py 3+4 200

```



结果（修复前 `3+4` 必卡第 51 步）：



| 表达式 | 结果 | 步号 |

| --- | --- | --- |

| `3+4` | `CalcResult/result/Answer=7` | 76 |

| `7+8` | `Answer=15` | 75 |

| `9+1` | `Answer=10` | 75 |

| `5+5` | `Answer=10` | 76 |



卡死点消失，`[WD]` 不再出现恒定 `allot=1`。



### 残留（重要）



1. **两位数操作数不闭环**：`12+30` 只出输入表单（`AOutS="12"`、`BOutS="30"`

   解析正确），结果表单永不出。形态指纹：

   - `[ALOT] head=7` 恒定重复数百次，**`[PDM] enter` 零次** → 链头节点驻

     `QN_Wait`，AllotPD 走到它时状态不是 Tractable 故不派单；

   - 后继全 `TraUntractable`，链彻底静止；

   - `[MAP] WaitItem enter` 仅 1 次（`CalcResultForm` 的 `CalcWaitItem`

     在等 `OpWatchSI`），等满超时后放弃。

   → 需要一个 **Wait 孤儿回收器**：节点驻 `QN_Wait` 且

     `PDZAllotSeq` 本步零推进、派单线程不忙（`SvcSandboxAllotBusyFlag()==0`）时，

     复位 `QN_Tractable` 重派。**不能**在 AllotPD 内用

     `PDManager(End>Empty)` 判定 —— 等待型 PD 在 PDMain 执行期间**尚未**

     入管理器，会误判成孤儿导致重复派单。

2. **同一 daemon 内重复 `sandbox.inspire.start` 不稳**：第二轮起

   `step_failed@5`，之后 daemon 静默退出（无 `[FATAL]`、无 crash 记录）。

   每轮重启 daemon 则全部正常。建议把 `inspire.start` 做成幂等

   （已启动且空闲则直接返回 code=1），或在二次调用前强制等待在飞 PD 排空。

3. `CalcWaitItem` 30s 等待 + 每轮 7 相位，单步耗时随等待增长；

   客户端 30s 超时可能先到（节奏问题，非死锁）。



### 教训（避免重走）



- **循环里的 `continue` 必须先确认它没有跳过链推进/游标更新**。

  本仓库多处链遍历都是「读当前 → 取 Next → 用 Next 推进」，

  在中间 `continue` 等于原地死循环。

- 两个线程共享一个"当前相位"全局时，相位标记会被覆盖，

  必须用**每线程独立的面包屑**（`gSvcPumpCrumb` / `gSvcAllotCrumb`）。

- `[WD] qfm=<tid>/1` 的 tid 是**持锁者**，要和工作线程 tid 对比，

  不要默认持锁者就是派单线程。

- 工作集 2GB 且恒定**不代表**节点爆炸，本次业务图只有 41 个节点；

  先看 `[QN] bend/pgs` 再怀疑内存。



### 续7 补记（同日）：递归派单闸 / 停滞复位 / 多位数用例



修完 `continue` 死循环后仍有两条独立残留，已各自处理：



**A. `AllotPD → PDMain → CalcWaitItem → AllotPD` 无界递归**



`CalcWaitItemFn` 的嵌套泵（7 个相位）里含 `KRSPollingDrivenZeroAllotPDFunction`。

等待项迟迟不出现时，嵌套 AllotPD 又派一个新节点 → PDMain → 再进 `CalcWaitItem`

→ 再嵌套派单 …… 递归无界，派单线程永不返回。



症状：`allot=1` 恒定、`[CRB] allot=allot-enter` 恒定、**`qfm=-1/0`（锁空闲）**、

`phase=idle`（相位标记被另一线程清空，不可信）、`[MAP] WaitItem enter` 仅 1 次。



修复：`KRSPollingDrivenZeroAllotPDFunction` 入口加**同线程重入闸**

（`thread_local` 计数，重入直接 `return true`）。外层派单在 PDMain 返回后

继续走链，不丢工作。修后两位数用例从"永久卡死"变为"约 254 步收敛"。



**B. 派单停滞超时复位（看门狗）**



`ServiceDaemon.cpp` 看护线程新增：`busy=1` 且 `PDZDiagAllotSeq()` 连续

240 个周期（120s）不推进 → 打 `[WDR] allot stall ... -> busy clear` 并复位

busy（旧工作线程泄漏但不占锁，下一轮 step 重开派单）。

配套 `PDZDiagAllotSeq()` 访问器（KRS_Base），声明须放在 `PDZAllotSeq`

变量定义**之后**，否则 `C2065 未声明的标识符`。



**C. Wait 孤儿回收器（已落码，条件较严）**



`SandboxWaitOrphanRecover(Eng)`（ServiceEngine.cpp）：扫 QFM 页表找

`QN_Wait` 节点，四条件同时满足才复位 `QN_Tractable`——

①本步零派单 ②派单线程不忙 ③PDManager 无在册槽 ④连续 Wait > 2s。

日志 `[WTR] reset=N`。**注意**：等待型 PD 在 PDMain 执行期间不入 PDManager，

所以"PDManager 空"**不能**单独作为孤儿判据（会重复派单）；

必须叠加"派单线程不忙"。本次 12+30 用例中派单线程一直忙，故 `[WTR]` 未触发，

真正解卡的是 A。



**D. 验证矩阵（每轮重启 daemon，`--sandbox --daemon`）**



| 表达式 | 结果 | 步号 |

| --- | --- | --- |

| `3+4` | 7 | 76 |

| `7+8` | 15 | 75 |

| `9+1` | 10 | 75 |

| `5+5` | 10 | 76 |

| `20+5` | 25 | 76 |

| `12+30` | 42 | 254（两位数路径更慢） |



**E. 残留**



1. `finished=true` 仍未达成：`tools/_calc_finish.py`（新增，跑到闩停为止）

   实测两表单都产出后，300 步内 `finished` 恒 false。闩停条件是

   `GuardEnd() && !(dictHit || routeHit || BusinessLive)`，

   疑似残留挂起占位符（`0x103`）或 `BusinessLive` 恒真，需下一步单独排查。

2. 同一 daemon 内重复 `sandbox.inspire.start` 仍不稳（第二轮 `step_failed@5`，

   之后进程静默退出）。建议做成幂等。

3. `12+30` 这类两位数用例步数翻倍（~254），节奏上仍偏慢。


---

## 期八-续8：`finished` 不收敛的三层根因（Login 型 Range 槽 / 僵尸占位符 / 捕获代冗余）

**日期**：2026-11-12　**场景**：`tools/_calc_finish.py 3+4 200`，
两表单均产出（step 18 输入、step 76 结果），但 `finished` 恒 false，
`[FIN]` 零次。

### 一、先加"终态判定指纹"，一次看清卡在哪一项（可复用）

闩停条件链是
`GuardEnd() && (ExitRequested() || !(dictHit || routeHit || BusinessLive))`，
任一项为真都不闩停。之前全靠猜，改为**每步一条聚合指纹**：

`SandboxFinChkLog(Eng, Domain, Step)`（ServiceEngine.cpp，`SvcDiagOn()` 门控，
泵循环 `R == 0` 调用一次）：

```
[FIN] chk step=87 rstate=0 rproc=-1 rpend=0 runtr=-1 rtrac=-1
       pdend=2 pdempty=0 bend=41 bproc=-1 bpend=0 buntr=38 btrac=8
       wait=2 dicthit=0 routehit=0 live=1 gen=0 starved=1 inflight=0
```

字段语义（**关键**）：

| 字段 | 含义 | 判读 |
| --- | --- | --- |
| `rstate` | 机件图 RecursionState | `0` = 未 End → `GuardEnd()` 恒假 |
| `rproc/rpend/runtr/rtrac` | 机件图四链头 | `-1` = `UINT_MAX` = 空链 |
| `pdend/pdempty` | PDManager 已用槽 / 空槽数 | `pdend > pdempty` → `SandboxEngineDrained()` 恒假，回收分支永不进入 |
| `bproc/bpend/buntr/btrac` | **业务图**四链头（地址，非计数） | `bpend=0` 表示 Pending 链头是地址 0 |
| `wait` | 业务图 `QN_Wait` 节点数 | 孤儿候选 |
| `live` | `SandboxBusinessLive` | 为 1 就永不闩停 |

配套 `SandboxBizDump(Eng, Step)`：全链空而 Untractable 非空时一次性 dump
每个可读节点的 `raw=0x%X st ante=[..] mi=`（**打原始状态字**，不要只打 `&0x7`，
否则看不到 `0x100` 启发位）。

### 二、根因 J（已修，验证 203→0）：链尾 `BootstrapSemRelease` 的 Range 槽是 Login 型

`[PDM] construct-throw-element` 在单次任务里出现 **203 次**，
`[PDM] enter mi=BootstrapSemRelease` **206 次** —— 节点每轮构造失败、
回退 Tractable、再重试。

`[PDD] tree-sz=0 ... leaf l0=FE01 l1=SemRelCalcIntAdd(17B)` + `leaf get` 失败。
`CalcIntAdd.pi` 声明：

```
SemRelCalcIntAdd String SemRelCalcIntAdd Unlimited Login
```

`CalcIntAdd.lan` 图2 链尾 `BootstrapSemRelease ( Engine SemKCalcIntAdd ) SemRelCalcIntAdd`。

**因果链**：`Login` 型参数在沙盒里没有"登录阶段"物化 → 语境项不存在；
而 **PD 构造对 Domain *和 Range* 叶子一律 Get-first**（空项直接抛异常）
→ 节点永远构造失败 → 业务图永不排空 → `SandboxBusinessLive` 恒真 →
`finished` 永不闩停。

**修复**：`SeedInspireSemRelItem(Env, KeyEl)`（ServiceEngine.cpp）——
按「名字=值」幂等播种 `"SemRel" + 任务键` 占位项，复用既有
`SeedInspireSemKeyItem`（`SemK<Key>` 播种器）。两处调用：
①`DbgCatchScanCore` 命中分支（与 `SemK` 并排）；
②`ServiceSandboxTaskRegisterFunction`（`InitSandboxCommonVarsGuarded` 之后）。

**验证**：`construct-throw-element` **203 → 0**，`enter mi=BootstrapSemRelease` **206 → 4**。

> 教训：`.pi` 里凡是 `X String X Unlimited Login` 形式的**输出槽**，
> 在沙盒（无登录阶段）都必须显式播种占位项，否则 PD 构造必抛。
> 这是"Range 槽也 Get-first"这条隐藏约定的第二次踩坑（第一次是
> `SemRel`/`SvcNext`/`BCR` 固定键列表）。

### 三、根因 K（已修，守卫）：`BootstrapBuildKeyedSolution` 的 heal-scan 链遍历无环判

自愈段（"Stale-CatchResult self-heal"）无条件扫**实时挂起链**逐项构建。
原实现 `while (GetUIntElement(SAddr) != UINT_MAX)` 只靠
`SAddr = SNext` 推进——`SNext` 自指或成环即**无限循环且全程持 QFM 锁**。
指纹：`[BK] heal-scan a=0 sem=0` 之后无任何输出，
`[WD] allot=1 phase=AllotPD stage=16 mi=BootstrapBuildKeyedSolution`。

**修复**：加 `SCap = QFM_End + 64` 迭代上限（`[CYC] heal-scan`）+
`SNext == CurAddr` 自指断闸（`[CYC] heal-self`）。

### 四、根因 L（已落码，尚未在停滞点生效）：僵尸占位符 0x103 无人认领

`[BIZ] a=0 raw=0x103 st=3 ante=[] mi=CalcIntAdd`
`[BIZ] a=10 raw=0x7 st=7 ante=[0] mi=BootstrapSemRelease`
`[BIZ] a=11 raw=0x7 st=7 ante=[10] mi=CopyElement`

`0x103 = QN_Pending | QN_Inspire(0x100)` = 投递占位符，**只有被捕获链消费才有意义**
（消费时 `BootstrapBuildKeyedSolution` 成功路径把状态写成 `0x101 = Processed|0x100` 墓碑）。
当没有任何实例会来认领它时，它永久驻 Pending 链，
**自己注入的子链后继全部 TraUntractable** → 业务图永不排空；
而且链尾 `BootstrapSemRelease` 永不执行 → 同键信号量长期占用
（`[SEM] catch-skip busy a=0` / `[SEM] bk-skip busy`），后续抛链全被挡住。

**修复**：`SandboxZombiePlaceholderReap(Eng)`——按「已消费」语义打墓碑
（`QN_Processed | (St & ~0x7)`）。四道门控：
①PDManager 无在册槽 ②`QuestionFlowExecInFlight == 0` ③`!DbgCatchGenLive`
④`!DbgPendingRouteHit && !DbgPendingDictHit`，
外加每地址 2s 宽限 + 「`PDZAllotSeq` 连续 3s 无推进」的空闲判据
（**不要用 `gSandboxAllotBusy`**：该标志自身会漏掉卡住，用它当门控等于永久挡住回收器）。
日志 `[ZPB] reap a=%u raw=0x%X` / `[ZPB] reset=%u`。

**未生效原因（实测）**：卡点在 `AllotPD` 工作线程**持 QFM 锁自旋**
（`[WD] qfm=<tid>/3 phase=RecRecycle stage=22 node=1 mi=KRSPollingDrivenZeroReplace`），
泵线程 `try_lock` 取不到锁 → 回收器直接返回 0。

### 五、验证与残留

已验证改善（同一 daemon、单轮 `3+4`）：

| 指标 | 修前 | 修后 |
| --- | --- | --- |
| `[PDM] construct-throw-element` | 203 | **0** |
| `[PDM] enter mi=BootstrapSemRelease` | 206 | **4** |
| 表单产出 | 输入 18 / 结果 76 | 输入 18 / 结果 76（不变） |
| `pdend`（PD 泄漏） | 长期 1 | 常回 **0** |
| `wait`（Wait 孤儿） | 长期 1 | 常回 **0** |

**残留（下一步）**：step 88 卡在
`[WD] phase=AllotPD stage=16 mi=BootstrapBuildKeyedSolution`，
业务图仍有 `buntr`/`btrac` 活动 → 僵尸回收器拿不到锁。
即 **AllotPD 工作线程在第三/四代捕获构建里自旋并长期持 QFM 锁**。
建议下一步：
①在 `AllotPD` 链循环里也加 `[CYC]` 上限与"本趟零派单即 break"的早退；
②把 `BootstrapBuildKeyedSolution` 的重活段（`BootstrapBuildInspireSolution` /
`SolutionFactory*`）移出 QFM 锁（目前靠 `lock_guard` 全程持锁）；
③或让僵尸回收器走"预约式"路径：泵线程置一个 `gZombieReapPending` 标志，
由持锁的工作线程在锁内顺带执行一次。

### 六、诊断设施清单（本轮新增，长期保留）

- `[FIN] chk ...`（每步一条，QA_DIAG）——终态判定全字段
- `[BIZ] step= a= raw= st= ante=[..] mi=`（停滞时每 20 步一次）——业务图节点原始状态
- `[ZPB] reap/reset`——僵尸占位符回收
- `[CYC] heal-scan / heal-self`——自愈段链遍历环判
- 既有：`[WD]`（锁/线程/阶段）、`[CRB]`（泵/派单独立面包屑）、`[QN]`、`[WTR]`、`[SEM]`、`[RPLX]`

> **坑**：`stdout` 与 `stderr` 在 `daemon_err.log` / 控制台重定向里**分开缓冲**，
> 混排阅读会误判时序。`[CHN]`/`[PDD]`/`[PDM]` 走 stdout，`[FIN]`/`[BIZ]`/`[WD]`/`[SEM]` 走 stderr。

---

## 期八-续9：`finished` 不收敛的真根因——构建期 AV 被线程级 SEH 静默吞掉（2026-11-12）

### 症状（与之前所有猜测都不同）

- Calculator 链路：输入表单 step≈18、结果表单 step≈76 都能产出，但 `finished` 恒 false；
- `sandbox.step` 在 step≈88 开始超时（客户端 30s），daemon 随后**静默消失**：
  `svc_engine_crash.log` 里 **0 条 `[FATAL]`**、`daemon_out.log` 没有 `ServiceDaemon exit`；
- 冻结瞬间 `[WDA]` 显示 `pump=loop-top allot=allot-ret qfm=-1/0 busy=0`（全空闲），
  但 `service.ping` 也超时 —— 说明不是锁问题；
- `[AMD] av=0xC0000005 ... fn=Q_A::BootstrapBuildKeyedSolutionFunction+0x0` 反复出现，
  同一相位 `[SLW] ms=485..687 ok=1`。

### 定位手法（关键：先分清"卡住"还是"死了"）

1. **加无条件心跳 `[WDA]`**（不是只在锁被占时打 `[WD]`）：
   ```cpp
   // ServiceDaemon.cpp 看护线程，每 5s
   if (SvcDiagEnabled()) {
       fprintf(stderr, "[WDA] pump=%s allot=%s qfm=%d/%d srw=%p krs=%d/%d slm=%d/%d busy=%d tid=%d stage=%u node=%u mi=%s
", ...);
   }
   ```
   配合 `SvcPumpCrumbSet(50..55)`（main-loop / main-read / op-pre / op-post /
   op-responded / op-probed）就能一眼区分：
   - `pump=main-loop` 且所有锁空闲 → **泵没在工作**，不是锁死；
   - `pump=step-ret` 且进程已不在 → 上一次 step 返回后进程死了。
2. **捕获退出码**：`Start-Process -PassThru` 的 `ExitCode` 在本机常为 null，
   改用 `cmd /v:on /c "... & echo exit=!ERRORLEVEL!"`，或直接上调试器（见下）。
3. **自带调试监视器**（`tools/dbg_attach.ps1`，C# `DebugActiveProcess` + `WaitForDebugEvent`）：
   打印每条首次异常 `code/addr/tid` 与 `EXIT_PROCESS_DEBUG_EVENT` 的退出码。
   **注意**：attach 调试器后进程不再走 `SetUnhandledExceptionFilter`，
   原本被过滤器吞掉的 AV 会变成真崩溃 —— 这本身就是"有 AV 被吞"的证据。
4. **把"符号 + 偏移"打出来**（`DumpAMDescriptors` 扩展）：
   ```cpp
   snprintf(B, sizeof(B), "[AMD] av=0x%08X addr=%p off=%lld stk=%llu am sz=%u ks=%p", ...);
   ```
   再用 `.map`（`Rva+Base` 列）反查：
   ```
   python -c "..."  # 见 tools/thread_rip.ps1 同款二分；本次 off=0x59b03 → DeepCopyElementFunction+0x23
   ```
   `stk=` 一并打出来可**一次排除栈溢出**（本次 stk≈1041152，满栈 1MB，故非栈问题）。

### 根因

`BootstrapBuildInspireSolution` 里这段：

```cpp
// Solution 必须独立持有登录/登出键：ConstructLoginOut 的键是 SF 字典的视图
for (si in {Login, Logout}) {
    Element& Pairs = GetEleOrder(SolutionElement, Slots[si]);
    for (PI ...) {
        Element Copy;
        DeepCopyElement(GetEleOrder(Pairs, PI), Copy);   // ← AV 在这里（+0x23）
        ...
    }
}
```

登录/登出键是 **SolutionFactory 语境字典槽的视图**。当该槽已被释放（并发代/前一轮
recycle 之后），`Element` 的描述符仍在（Size/KeySpace 看着正常），但 `KeySpace`
指向已释放内存 → `DeepCopyElement` 在 `+0x23` 处 AV。

AV 发生在 **节点线程**里，被 `ThreadExecBody` 的 SEH 边界吞掉：

```cpp
__try { ActiveMapExecuteFunction(EmptyElement, Domain); }
__except (DumpAMDescriptors(Domain, GetExceptionCode(), ...), EXCEPTION_EXECUTE_HANDLER) { }
```

后果链：构建静默失败 → 占位符已被 `BootstrapSettleCatchItem` 认领但解法没装上 →
挂起链永久留下 `0x103` 僵尸 → `SandboxBusinessLive` 恒真 → `GuardEnd()/finished`
永不闩停；且每轮重试都再 AV 一次（每次 ~600ms），把 step 拖过 30s。

> 之前几轮把它误判成"锁竞争/自旋/僵尸回收器进不去"，根因就是**没有 `[FATAL]` 的 AV**。

### 修复（三件套，缺一不可）

1. **可读性预检**（`BsReadable`，逐段 `VirtualQuery`）：
   非空但不可读 = 悬空视图，直接判定构建失败。
   **注意**：`KeySpace == nullptr` 是合法空元素（`DeepCopyElement` 会 Zero 目标），
   不能当悬空处理——否则会把正常构建打断（本轮踩过，`[BBD] wild sz=0 ks=0`）。
2. **SEH 壳**（`BsDeepCopyGuarded`，独立 `noinline` 函数，内含 `__try/__except`）：
   深拷贝自身的 AV 也收敛成 `false`（函数里有 C++ 对象不能内联 `__try`）。
3. **失败必须整趟放弃并归还信号量**：
   发现 `CopyBad` 就 `throw Element();`，由外层 `catch (Element&)` 置 `Built=false`，
   调用方随即 `BootstrapInspireSemReleaseEl` —— 下一轮才能重新捕获重试。
   **绝不能"半拷贝继续 LoginKRSSolutionManager"**（会安装悬垂解法）。

### 验证配方

```bash
# 1) 部署（两个运行目录都要复制）
cp -f Service_Base/x64/Release/Service_Base.exe x64/Release/
cp -f Service_Base/x64/Release/Service_Base.exe 前端网页/app/data/sandbox/dbg/x64/Release/

# 2) 重启沙盒 daemon（脱离 shell 生命周期 + 记录退出码）
powershell -ExecutionPolicy Bypass -File tools/dbg_watch.ps1 -NoDiag

# 3) 矩阵验证（每个表达式独立重启，自动回执，取 ResStr 作为答案）
bash tools/_calc_matrix.sh 3+4 7+8 9+1 5+5 20+5
```

| 表达式 | 答案 | 步号 | finished |
| --- | --- | --- | --- |
| 3+4 | 7 | 85 | ✅ |
| 7+8 | 15 | 84 | ✅ |
| 9+1 | 10 | 84 | ✅ |
| 5+5 | 10 | 84 | ✅ |
| 20+5 | 25 | 86 | ✅ |
| 12+30 | 42 | 261 | ✅ |

**答案怎么取**：结果不在表单文件里（`2.form` 只有字段名 `Answer`），
而在 `sandbox.step` 响应 `vars` 的 **`ResStr`**（base64 文本，解码后 `'7'`）。
`vars` 里 `ResStr` 若等于字符串 `"ResStr"`，说明该轮 `CalcResultForm` 的 Login
根本没跑（只是 `InitSandboxCommonVars` 按"名字=值"播的种）——可据此判定"结果表单没执行"。

### 新增工具（长期保留）

- `tools/dbg_watch.ps1`：脱离式重启 daemon + 记录 `exit_code.txt`（`-NoDiag` 关 QA_DIAG）
- `tools/dbg_attach.ps1`：轻量调试监视器（异常码/地址/退出码，参数名用 `-TargetPid`，
  不能用 `-Pid`——与 PowerShell 内置 `$PID` 冲突）
- `tools/thread_rip.ps1`：无调试器时枚举线程 RIP 并用 `.map` 反查符号
- `tools/_calc_verify2.py`：端到端验证（表单自动回执 + `ResStr` 取值 + finished 判定）
- `tools/_calc_matrix.sh`：多表达式矩阵（每轮独立重启 daemon）

### 残留 / 风险

1. **同一 daemon 内重复 `sandbox.inspire.start` 仍不稳**：第二轮起 step 3~4 步就
   `finished=true`（无任何表单）。0xFF00 共享语境项跨轮砖化是既有已知问题。
   多轮验证请每轮重启 daemon（`tools/_calc_matrix.sh` 已内置）。
2. 两位数用例步数是单位数的 3 倍（`12+30` 261 步 vs `3+4` 85 步），客户端单步超时
   需 ≥60s。
3. `[BBD] wild`/`[BBD] av` 若再次出现，说明还有别的"视图悬空"路径在构建期被深拷贝。

## 期八-续10（2026-11-12）：除零错误链打通 —— A 节点边界规则把启发节点强设 Tractable

### 症状

`8/0` 只产出输入表单（step 18），之后**无错误结果表单**、`finished` 不收敛；
`vars` 里 `SemKCalcResultError` 缺失（说明 `CalcResultError` 的 `.pi` 从未安装）。

换 QA_DIAG 后关键指纹：

```
[ALOT] head=10
[ALOTH] a=10 null=0 raw=0x2 mi=CalcResultError     ← 链头是普通 Tractable 的启发节点
[FIN] chk ... btrac=10 buntr=12 live=1 gen=0 dicthit=0 routehit=0
```

`head` 恒定、每轮派单但节点回退 Tractable，`finished` 永不闩停。

### 定位手法

1. **先给 AllotPD 加链头指纹**（`[ALOTH] a= null= raw= mi=`）。只加这一条就分清了
   三种完全不同的"head 不动"：空槽（`null=1`）／状态不符（`raw` 不是 0x2）／
   派单后回退（`raw` 一直是 0x2）。缺这条时前面几轮全在猜。
2. 拿到 `mi=CalcResultError` 后查 `CalcIntEmpty.lan` 图2 首节点正是
   `CalcResultError (Engine) PostRE Untractable` —— 它的 MI 是**另一个键控解法名**，
   属于"启发节点"，本应走 `Untractable|Inspire(0x104)` → BackPush → `Pending|Inspire(0x103)`
   → 捕获链构建。实际却成了纯 `Tractable(0x2)`。
3. 在 `Solution/h.cpp` 搜 `QN_Tractable` 写入点，命中 `SolutionReplaceKRSPollingDriven`
   的 A 节点边界规则。

### 根因 Q

`Solution/h.cpp` 的 A 节点边界语义：

```cpp
// ANode 边界语义：局部前置为空的节点若未拼到全局上游（AP 空），
// 即成为全局根——部署态须为 Tractable（否则永驻不可执行链）。
if (APNumber == 0) {
    state = (state & ~0x7u) | QN_Tractable;
}
```

`CalcIntEmpty` 的图1 父节点被 `RemoveNode` 摘掉后 `APNumber == 0`，于是图2 首节点
（MI=`CalcResultError`，本身是注册过的键控解法）被强设为 `Tractable`。后果链：

强设 Tractable → 丢失"启发节点"语义 → 捕获链不再认领（它只认 0x103）→
AllotPD 把它当普通可执行节点派单 → 该节点没有已安装的解法 → PD 构造失败 →
回退 Tractable → **无限重试**，且 `btrac != UINT_MAX` 让 `SandboxBusinessLive` 恒真、
`finished` 永不闩停。

### 修复

1. **`Solution/h.cpp`**：A 节点边界规则加启发位排除——

   ```cpp
   if (APNumber == 0 &&
       (GetUIntElement(GetEleOrder(AAddNode[midI], MapActiveState)) & QN_Inspire) == 0) {
       ... | QN_Tractable;
   }
   ```

   普通解法节点仍按原语义成为全局根（向后兼容），启发节点保持 `Untractable|Inspire`
   交给 BackPush / 捕获链。
2. **`KRS_PollingDrivenZero.cpp` AllotPD 回退路径**：原本
   `GetUIntElement(UIntElement) = QN_Tractable;` 是整字覆写，会把 0x100 洗掉。
   改为 `QN_Tractable | (nodeState & ~0x7u)`，回退只改 3 位状态码。

### 验证

```
8/0   → form1 step18, form2 step80, FINISHED step84（错误表单内容：CalcError/error/Error/DivisorZero）
7/0   → form2 step79, FINISHED step83
9/3   → 3,    FINISHED step86
3+4   → 7,    FINISHED step84
12+30 → 42,   FINISHED step261（步数预算需 ≥300，矩阵默认 200 会误报未完成）
```

错误表单解码：`2.form` 里依次是 `CalcError` / `error` / `Error` / `DivisorZero`，
即 `ResTitleS` / `ResNameS` / `ResLabelS` / `ErrTextS`，来自 `CalcResultError.pi`。

新增 `tools/_calc_err_verify.py`：dump 全部 `vars`（含 base64 解码）+ 表单文件清单，
专门验证错误链（`_calc_verify2.py` 只看 `ResStr`，错误链没有 `ResStr`）。

### 教训

- **"节点在 Tractable 链上却不派单"必须先看链头节点的原始状态字和 MI**，
  而不是看链头地址。地址对不上状态时，唯一能区分"空槽/状态不符/回退"的就是它。
- 图2 节点 MI 是**另一个键控解法名**时，它是启发节点，任何"强制设成可执行态"的
  通用规则都必须排除 `QN_Inspire`，否则它永远构建不出来。
- 状态回退一律写成 `新状态 | (旧状态 & ~0x7)`，不要整字覆写。

---

## 期八-续11（2026-11-12）：同一 daemon 第二轮 `inspire.start` —— 残留链节点 + 未初始化栈元素

### 症状

同一 daemon 内第二次 `sandbox.inspire.start` 后投递任务：**step 3~5 就 `finished=true`，
零表单**。第一轮完全正常。

### 定位手法

按轮次切日志（以 `[IST] s9 pre-publish` 为轮次分界），只看第二轮：

```
[SCN] pend=4 mi=ServiceRouteDomain          ← 上一轮捕获链自己的节点残留在 Pending 链
[SCN] pend=5 mi=BootstrapBuildKeyedSolution
[SCN] i=6 null=0 ord=1 sz=144 st=3          ← 本轮投递占位符在，但不在 Pending 链上
[BCR] item i=0 ks=0 sz=0
[BCR] item i=1 ks=0 sz=0                    ← 扫描产出两个空项
[BCR] catch-range itemsz=2 scanok=1
[BK] enter ... bcr=2
[BK] it=0 null-item
```

`[BCR] item` 逐项描述符探针是关键：它把"扫描产出即坏"和"上下文传递坏"分开。
本例是**扫描侧就产出空项**。

### 根因 R / S

1. **根因 R（已修）**：`DbgCatchScanCore` 里
   `GetEleOrder(Item, BCR_NodeAddress) &= Addr;` 是浅绑定，循环尾
   `NewUIntElementFunction(EmptyElement, Addr);` 会释放该 keyspace →
   推入 BCR 的项变悬空描述符。改为 `CopyElementFunction(Addr, ...)` 深拷贝承接。
2. **根因 S（已修）**：局部 `Element Item` 从未初始化就交给
   `UIntNewElementOrderFunction(ItemN, Item)`。第一轮栈恰好干净，第二轮栈残留垃圾
   → 产出空描述符。改为先 `ZeroElementFunction(EmptyElement, Item)`。
3. **根因 T（已修，缓解）**：`0xFF00` 共享语境里的引擎构件跨轮复用，
   `TeardownSandboxStepEngine()` 并不会重建业务 QFM，上一轮的捕获链节点
   （`ServiceRouteDomain` / `BootstrapBuildKeyedSolution`）留在 Pending 链上，
   新投递的占位符反而脱链 → 零捕获 → 立即闩停。

### 修复（根因 T）

在 `ServiceSandboxInspireStartFunction` 里、引擎形状校验通过后、部署前调用新增的
`SandboxResetQuestionMap(Engine)`：把业务 QFM 的每个页槽 `ZeroElementFunction`、
`QFM_FEAddress` 八个链头全部置 `UINT_MAX`、`QFM_End` 置 0。
语义依据：`inspire.start` 就是"开始一次全新调试会话"。

### 验证

| 轮次 | 修复前 | 修复后 |
| --- | --- | --- |
| R1 | 表单2个 + finished | 表单2个 + finished（无回归） |
| R2 | 0 表单，step3 finished | **输入表单 step18 正常产出**，但 199 步内未到结果表单 |
| R3 | 0 表单，step3 finished | 输入表单 step18 正常产出，同上 |

### 残留（未解）

- 第二轮起链路**卡在输入表单之后**。日志：第二轮 `[SEM] acquire key=CalculatorStart`
  两次但 0 次 release，`[SEM] bk-skip busy it=0` 出现 63 次 ——
  同键信号量在跨会话时未归零，后续捕获全被在飞门控挡住。
  下一步方向：`inspire.start` 时把 `SemK<Key>` / `SemRel<Key>` 语境项一并复位
  （`BootstrapInspireSemResetAll()` 只清内存表，不清 EES 项）。
- 结论仍然是：**多轮端到端验证请每轮独立重启 daemon**（`tools/_calc_matrix.sh` 已内置）。

### 新增工具

- `tools/_calc_two_rounds.py`：同一 daemon 内连续多轮（`inspire.start` + 注册 + 投递 +
  自动回执 + `ResStr` 取值），专测跨轮状态残留。
- `tools/_calc_err_verify.py`：错误链验证（全 vars dump + 表单内容）。

### 教训

- **栈上 `Element` 一律先 `ZeroElementFunction` 再用**。本仓库 `Element` 是裸描述符，
  未初始化就传给 `*New*Function` 会按垃圾描述符去释放/分配，症状随堆栈历史漂移，
  极难复现（第一轮好、第二轮坏）。
- **`&=` 是浅绑定**。凡"存进长寿命结构"的槽，一律用 `CopyElementFunction` 深拷贝；
  浅绑定 + 之后原地 `New*` 释放 = 悬空描述符。
- 跨轮问题先按轮次切日志（`[IST] s9 pre-publish` 分界），否则两轮混排永远看不出差异。

---

## 期八-续12：前端"卡在节点11"——悬空链头三重破坏（RemoveNode 按状态选链漏摘真头）

### 症状

- 前端调试图视觉停在节点 11（ServicePack），但真实 qflow 显示该节点 done；
  真实阻塞点在更后的启发占位符（CalcIntInitB / CalculatorStart）长期 Pending。
- `sandbox.step` 一直返回 `finished=false`；`[BCR] push a=6` 每轮重复认领同一占位符；
  `[SEM] bk-skip busy`；daemon 偶发静默退出。
- 合并图节点从未执行：`[PDM] enter` 里没有任何 ServiceFormSubmit/Receipt/CalcParseExpr；
  `AStr/BStr` 恒为种子字面量（表单从未被回执喂值）。

### 定位手法

- `[BIZ]` 全量业务图 dump（raw 状态字 + ante）：step 200 时全图只剩 a=15 一个可读
  Processed 节点 —— 合并图节点（16-44）已物理消失，但 FE 头 `bpend=6`/`buntr=1` 仍
  指向它们所在槽 → **悬空链头**实锤。
- `[BK] it=0 null-node a=6`：PendingF=6 但槽 6 已释放 → 头悬空。
- `[CHL] orphan-heal n=6` 每轮恒定：ChainHeal 的 Reach 走查断在死头，把整条活链误判
  孤儿并每轮重复 OrderAdd —— 补链机制本身在放大腐化。
- `[PROM] blk a=.. ante=.. ast=0x.. mi=..`（新增，晋升受阻指纹）：区分"正常等前驱"
  与"前驱永远不可满足"。

### 根因（三层）

1. **源头**：`RemoveQuestionFlowMapNodeFunction` 按"节点当前状态字"switch 选链脱链。
   消费/墓碑路径先改状态（0x103 占位符被写成 0x101/Success）再摘除 →
   走 Processed/default 分支 → 漏摘真正的 PendingF 头 → FE 头指向已释放槽。
2. **放大**：FE 头悬空后 —— (a) `SandboxBusinessLive` 读头≠-1 → live=1 永真 →
   finished 不闩停（用户可见的卡死）；(b) `SandboxChainHeal` Reach 走查断在死头 →
   活链全员误判孤儿 → 每轮重复 OrderAdd；(c) BackPush 兜底提升走查 UntractableF
   遇 BadAddr 即 break → 链上全部 TraUntractable 节点永不晋升 → 合并图冻结后被收割清空。
3. 前端"节点11"只是静态 trace/快照游标假象，真状态要以 `qflow.chains` 为准。

### 修复（均已落码并验证）

- `QuestionNode_Base.cpp RemoveQuestionFlowMapNodeFunction`：删除按状态选链的 switch，
  改为**四链 F/E 八指针全查**：哪个头/尾等于本节点就用本节点 Last/Next 修复。
  幂等（节点最多居一链），覆盖一切"状态先行被改写"的脱链漏摘。
- `ServiceEngine.cpp SandboxChainHeal` 前置 **head-heal**：四链头逐一校验
  （死槽或状态不属于该链家族 {2,5,6}/{3}/{4,7}/{1}）→ 按图扫描家族态节点、
  地址序原地重链该链，`[CHL] head-heal fam= old= n= first=` 指纹。

### 验证（每轮独立 dbg_watch 重启 + 自动回执）

| 用例 | 结果 |
| --- | --- |
| 3+4 / 7+8 / 9/3 / 6-9 | 7 / 15 / 3 / -3，全部 finished（step 83-89） |
| 8/0 | 错误表单 step 83，finished step 87 |
| 12+30 | 42，finished step 264（两位数用例步数约 3 倍） |
| 同 daemon 两轮 inspire.start | R1 3+4=7@83，R2 6+7=13@96，均 finished —— 此前第二轮必卡 |

修复前同场景：step 20 卡死 / daemon 静默退出 / 199 步 finished=false 三连。

### 残留

- 两位数字用例 ~264 步（节奏问题，客户端单步超时需 ≥60s）。
- 长跑内存 ~4GB 偏高待观察（疑似 BCR/快照累积，未见崩）。
- `[PROM] blk` 探针保留（前 128 条全打 + 每 4096 条 1 条，低频）。

### 教训

- **脱链按链头实际指向，不按节点状态字**。任何"先改状态再摘除"的路径都会让
  按状态选链的逻辑漏摘真链头；状态字与链籍不一致在墓碑/消费路径上是常态。
- **修复机制自身要先能容忍它要修的腐化**：ChainHeal 的走查遇死头即断，
  把活链误判孤儿后重复 OrderAdd，等于给腐化加杠杆。所有"扫描-修复"例程
  先校验头部健康再决定补什么。
- 同一片日志里 stdout/stderr 分开缓冲，时序会错位；归因必须按标记
  （`[IST] s9`/`[FIN] chk step=`）切分，不要按相邻行猜因果。


## 期八-续13：CalcIntInit 卡在 ConstantLoginUInt——Common 字面量未播种 + 构建 AV 泄漏信号量（双因叠加）

### 症状

- 前端"CalcIntInit 解决方案卡在 ConstantLoginUInt"：该节点在 trace 中永停
  Tractable/TraUntractable，下游全部 TraUntractable，`finished=false`。
- 直接 `sandbox.load` 同一解法却完全正常（`[CLU] s5 done`，6 节点全完成）——
  **只有前端字典/路由键投递路径卡死**。
- 修复播种后进一步退化为：`CalculatorStart` 占位符 a=6 常驻 `0x103`，
  `[SEM] acquire key=CalculatorStart` 后**永无 release**，随后
  `catch-skip busy`/`bk-skip busy` 刷屏、300 步不收敛。

### 定位手法

- **路径三分法**：同一 SLM 分别验证 ①`sandbox.load` 直接部署 ②`task.register`
  +`inspire.start`+`task.post` 路由路径 ③字典键投递——③必卡①②先后都卡，
  说明问题在"键控构建路径"而非节点函数本身。
- `[CLU] s5 done` 证明 ConstantLoginUInt 函数体执行成功——卡点在**它之后的
  构建/推进**，不是它本身。前端 trace 的"当前节点"是假象。
- `[BBI]` 阶段指纹（params-ok → ctx-copy → newsol → askaddr → sec-ok）精确定位
  AV 落点：`sec-ok` 之后 `BootstrapBuildKeyedSolutionFunction` 调用树内
  `0xC0000005`（`.map` 反查 = `TailPopElementOrderFunction+0x1cd`）。
- `[SEM] acquire` 无对应 `release` + `bk-skip busy` 刷屏 → 信号量泄漏实锤。

### 根因（双因叠加）

1. **SLM 内部 Common 字面量未播种**：字典/路由路径的
   `DbgSeedSandboxTaskVars`/`SpecPair` 播种只覆盖**投递 spec 叶子**；
   SLM 参数表中 `LoginOutState==Common` 的字面量（如 `InitKeyS="CalcInitIntA"`
   对应语境键）不会在 `0xFF00` 语境登记。`ConstantLoginUInt` 构造 PD
   `Get{ctxSI,"CalcInitIntA"}` 时项缺失/读探针撞悬空序页 → 构建期 AV。
2. **AV 泄漏信号量**：`BootstrapBuildKeyedSolutionFunction` 已持
   `SemK<key>` 后调用 `BootstrapBuildInspireSolution`；构建树内硬件 AV
   （0xC0000005）被节点线程外层 `__except` 吞掉，`catch (Element&)` 捕不到
   → `Built=false` 归还路径被跳过 → `SemK` 永久 busy → 同键挂起节点被
   `catch-skip busy` 永久门控（`BsSemStaleReset` 180s 看门狗只能兜底复位，
   但重试再撞同一 AV，治标不本）。

### 修复（SolutionBootstrap.cpp，均已落码）

- **`BootstrapSeedCommonLiteralItems`**：BBI 拿到 `SLMView` 后、Factory 创建前，
  遍历 `SL_MapParameter`/`SLPD_Parameter`，筛 `LoginOutState==Common`、
  参数名非空、不在 `SL_FirstMap` 规格树（`BsTreeHasElement` 递归叶子键比较）、
  非保留上下文键、非 `SuperIndex_Type` 的参数，经既有
  `BootstrapInspireSemSeedKeyItem` 幂等播种到 0xFF00（名=值语义同
  `InitSandboxCommonVarsInner`）。
- **`BsSemSeedKeyGuarded`**（noinline `__try` 壳）：单参数播种 AV 收敛为
  "该项未播种"，不击穿构建；`BsSeedCommonLitGuarded` 全量兜底。
- **`BsBuildInspireGuarded`**（noinline `__try` 壳）：包住全部三处
  `BootstrapBuildInspireSolution` 调用（route 路径、dict 路径、heal-scan），
  AV 归一化为 `Built=false` → 走既有 `BootstrapInspireSemReleaseEl` 归还。
  注意：**函数体内有 C++ 对象时 `__try` 不能内联**，必须独立 noinline 壳。
- **`BsBuildFailTable` 失败预算**：同键连续 ≥3 次 Built=false →
  `BsTombstonePendingGuarded` 把 `0x103` 挂起占位符打墓碑 `0x101`
  （`raw & ~0x7 | 1`），确定性失败键不再无限重试、业务图可排空收敛；
  `[BFB] tombstone key= a= n=` 指纹。`BsBuildFailReset` 构建成功即清零。

### 验证（每轮 dbg_watch 重启 + 自动回执）

| 用例 | 结果 |
| --- | --- |
| 3+4 / 7+8 / 9/3 | 7 / 15 / 3，finished @87-92 |
| 8/0 | 错误表单 @91，finished @95 |
| 12+30 | 42，finished @280 |
| 同 daemon 两轮 inspire.start | R1 3+4=7@101，R2 6+7=13@101 |

本轮日志 **0 条 AV/`[BFB]`**：Common 播种后原 AV 路径不再触发；
`CalculatorStart` 信号量 acquire/release 完整配对。

### 残留

- `TailPopElementOrderFunction+0x1cd` 的 AV 本体未定位修复——播种消除触发
  条件后被掩盖；SEH 壳+失败预算保证泄漏不扩散，但根子（疑似异构 Element
  子树浅拷贝悬空视图）仍在，遇到新触发条件会退化为墓碑而非成功。
- daemon 长跑内存 ~4GB 偏高待观察。

### 教训

- **catch(Element&) 捕不到硬件 AV**。凡已持资源（信号量/锁/占用位）后调用
  深层构建树的点，都必须有 `__try/__except` 壳兜底归还——这是把
  "偶发崩溃"防成"确定泄漏"的唯一手段。
- **播种范围判据**：投递项（spec 叶子）与 SLM 内部 Common 字面量是两套
  播种集；键控构建路径缺后者时症状表现成"某个读语境项的节点卡住"，极具
  误导性——要按 `LoginOutState` 字段而非经验名单枚举。
- Python 脚本往 C++ 源插入 `"\n"` 会被解释成真换行——插桩字符串统一用
  `chr(92)+'n'` 或文件级 review，否则批量产出 C2001。

## 期八-续14：归档 SLM 参数状态全腐化——DataConstruct SLPD 把字典序号当流偏移

### 症状

- 前端纯字典路径（`task.list`→`task.post`，无 `task.register`）投递
  `CalculatorStart`：输入表单正常提交后链永久停滞，`finished=false`。
- `CalcIntInit` 业务图中 `ConstantLoginUInt` 节点（a=11）被 AllotPD 反复派发
  （`[ALOV] a=11 ok=1 st=0x2`）但函数体从未执行（`[CLU]` 指纹 0 次）——
  PD 构造在参数绑定阶段抛异常回退 Tractable，无限重试。
- **编译 SLM 无此问题**：`sandbox.load` 直接部署、`task.register` 路径均正常。

### 定位手法

- **路径三分法锁定差异面**：同 SLM 三路径（直接部署 / 路由键 / 字典键）只有
  字典路径卡 → 差异在"归档 SLM"而非节点函数。
- `[SCL]` 逐参数 dump（自加指纹：遍历 SLPD 打印 i/name/st/ty/bsz）：
  归档 SLM 的 `SLPD_LoginOutState` 全是垃圾值（13/150994944/9...），
  而编译 SLM 干净（st=2）。对照解码：
  - `i=0 st=13` = 流偏移 0 的 u32 = **参数总数 End**；
  - `i=1 st=0x09000000` = 偏移 1 跨 End 尾部与首名字长；
  - `i=4 st=9` = 偏移 4 = `"DefCtxSI\0"` 名字长度。
  模式一眼可辨：**读值 = 流基址 + 参数字典序号**。
- 对照读写两侧：写侧 state 存于 `KeySpace+Offset`（每参数
  `[name][base][ctx][u32 state]`），读侧误用 `KeySpace+Address`。

### 根因

`Solution_Language.cpp DataConstructSolutionLanguageParameterDictionariesFunction`：
反序列化每个参数的状态 u32 时写
`*(u32*)(Domain.KeySpace + GetUIntElement(UIntElement))`——`UIntElement` 此刻是
`SelectSolutionLanguageParameterDictionaries` 返回的**参数字典序地址**，
不是流偏移。**所有经归档装载的 SLM，其 SLPD_LoginOutState 全为流内随机字节**。

后果链：归档 CalcIntInit 的 `InitKeyS`（.pi 声明 `String CalcInitIntA Common`）
状态被腐化为 9 ≠ Common_Type(2) → ①`BootstrapSeedCommonLiteralItems`/
`InitSandboxCommonVarsInner` 全部判定为非 Common → `CalcInitIntA` 语境项
从未播种；②就算播种了，PD 构造按腐化状态走错误绑定分支 → 构造抛异常 →
节点回退 Tractable 无限重试。两者叠加 = "卡在 ConstantLoginUInt"。

### 修复

- `DataConstructSolutionLanguageParameterDictionariesFunction` 读状态改
  `*(u32*)(Domain.KeySpace + GetUIntElement(Offset))`——一字节级修正，
  读写两侧布局严格对称（写侧也是 `KeySpace + Offset`）。
- 修好后既有 `BootstrapSeedCommonLiteralItems`（续13 落码）即刻生效：
  `st=2` 识别 Common → `[EES] put k=CalcInitIntA` → PD `read` 命中 →
  `[CLU]` 函数体执行。

### 验证（纯前端路径：不 task.register，直接字典键投递）

| 用例 | 结果 |
| --- | --- |
| dict 键 CalculatorStart 3+4 | 输入表单@18，结果表单@76，finished@84 |
| 7+8 / 9/3 / 8/0 | 15@87 / 3@88 / 错误表单@81 finished@85 |
| 12+30 | 42@273 |
| 同 daemon 两轮 | R1 3+4=7@98，R2 6+7=13@98 |

修复前同路径：输入表单@18 后 300 步 finished=false，`[CLU]` 0 次。

### 残留

- 该 loader bug 影响**全部**归档 SLM 的 Common/Login 判定——之前一切"归档
  解法行为怪异"都应复测（Math 归档键、Service_KRS 路由解法）。
- `[SCL]` 逐参数指纹保留（每构建一次 dump，与 `[CVM] p` 同级噪声）。

### 教训

- **归档/装载路径与编译路径是两个独立实现**，同一份 SLPD 布局常量两边
  语义一致但字节来源不同——验证必须覆盖"归档装载"分支，编译路径正常
  不代表归档正常。
- 流式反序列化先对拍：写一个 dump 工具把装载后的字段全量打印，
  垃圾值模式（把序号当偏移 → 读出 End/名字长度）一眼可定位。

### 期八-续15（2026-11-12）：分发器冻结——看门狗覆盖缺口（BsSem/DbgScope/Heal/PosterSLM/VarBind）

- **症状**：系统调试后脚本调试 `sandbox.load` 请求长期滞留 `requests/`、
  `responses/` 无产出、`daemon_out.log` 的 `served op=` 停更——daemon 全 op 瘫痪。
- **定位手法**：请求文件未被认领（认领即删）⇒ 单线程分发器卡在**上一个
  op 的处理器内部**而非认领阶段；`TeardownSandboxStepEngine` 第一步即
  `BootstrapInspireSemResetAll`/`BootstrapDbgScopeReset` —— 两把锁都是
  `recursive_mutex` 且节点线程可达，又**不在期七看门狗巡视名单**
  （只覆盖 QFM/KRSWrite/SolutionManagerMutex）。
- **根因链**：节点线程死于持锁（`[RPLX] seh-stage 0xC0000005` 等
  Replace/构建路径 AV 实证复发）→ MSVC recursive_mutex 的 SRW 永占 →
  `BootstrapInspireSemResetAll` 的 `lock_guard(BsSemMutex)` 无限阻塞 →
  teardown 永不返回 → 分发器死 → 全部后续请求排队。plain `std::mutex`
  同类风险但不可被 recursive_mutex 救援函数处理。
- **修复**（看门狗覆盖扩展，期七同型机制）：
  - `HealBuiltMutex`/`PosterSLMMutex`/`PostSLMPrepareMutex`/
    `gSandboxVarBindMtx` 全部 `std::mutex`→`std::recursive_mutex`
    （后两者原函数内 static 提升到文件级供救援触达）；
  - 新增 `BootstrapWatchdogRescue()`（SolutionBootstrap.h 导出）：
    五锁 Poisoned+Orphan 双救援，命中发 `[WDR] bssem/bsdscope/
    healbuilt/posterslm/postprepare` 指纹；
  - `SvcSandboxVarBindRescue()`（ServiceEngine）：VarBind 锁救援；
  - `ServiceDaemon.cpp` 看门狗 500ms 巡视线 + 请求循环行内救援点
    各挂一行调用。
- **验证**：共享 dbg daemon 上 8 轮混合压测
  （task.post→step×3→load→step→exit→inspire.start）全过、
  load 全 ok、ping 恒通；干净 daemon `3+4=7`@87、`8/0` 错误链@98、
  `7+8=15`@98 回归不劣化；`script` 沙盒 load/step 同新二进制正常。
- **诊断要点**：「req 文件还在」与「req 已删无响应」区分挂死阶段——
  前者=分发器卡在上个 op 处理器内（含 handler 内锁等待），
  后者=处理器内挂但已认领。
- **残留**：`SolutionReplaceKRSQuestionFlowMapFunction+0x1304` 的 AV
  本体未除（引擎层，链级停滞由 BFB 墓碑预算兜底而非收敛）；
  `gSandboxStepMtx` 未覆盖（分发器独占，理论无外部竞争者）；
  `script` daemon 曾一次静默退出无 FATAL（死因未定，前端重启兜底）。

## 期八-续16（2026-11-12）：daemon「静默死亡」与「假死空转」同根——挂载路径堆破坏 + 目录元素悬空

**症状（两种表现，同一根因族）**
- 表现 A（假死空转）：`requests/*.req` 持续堆积、`served op=` 停更，
  但进程还在、分发器线程在 `Sleep(10)` 轮询循环里烧少量 CPU（dump 栈
  命中 `ServiceRequestNextFunction+0x39b` = `call Sleep` 的返回址）。
- 表现 B（静默死亡）：`assist.kb.load` 之后进程直接消失——无 `[FATAL]`、
  无 `WER` dump、`svc_engine_crash.log` 无 `[HEAP]` 行；后续 `.req` 无人认领。
- 共同前置动作：`assist.kb.load`（触发 `CoreKRSMountServiceFunction`
  的 r1→r8 挂载链）。

**定位手法（按性价比排序）**
1. **先拿退出码**，不要猜：写 ctypes 父看门狗 `OpenProcess(SYNCHRONIZE)`
   + `GetExitCodeProcess` 轮询 → `0xC0000374` = `STATUS_HEAP_CORRUPTION`。
   该值一出现即可判定「堆破坏导致 `NtTerminateProcess`」，排除锁/死循环。
2. **WER 抓不到 0xC0000374**：该路径走 `RtlReportFatalFailure` 直杀，
   即使配了 `HKCU\...\LocalDumps\<exe>`（DumpType=2/DumpCount=20）也不落盘；
   别在 WER 上耗时间。注意 `LocalDumps` 默认 `DumpCount=10`，满了就静默停写。
3. **`HeapValidate`/`_heapchk` 是盲的**：块头完好、载荷被写的破坏两者都返回 OK。
   `SvcHeapProbe` 每 op 后跑 `HeapValidate` 仍全绿——不要据此排除堆问题。
4. **魔数头分配器**（决定性手段）：在 exe 内覆写全局 `operator new/new[]/delete/delete[]`，
   分配时前置 16 字节头 `{Magic,Size}`，释放时校验魔数→不符即 `[MF] bad-free`
   + `CaptureStackBackTrace` 栈指纹；首次释放清魔数（二次释放被拦截，进程存活）。
   位置：`Service_Base/h.cpp/ServiceTestMain.cpp`（该文件已有 delete 覆写，
   必须合并，否则 LNK2005 多重定义）。
5. **地址复用假阳性**：用「已释放指针环形表」判双重释放会误报成千上万次
   （`[DF]` 刷 6 万条）——分配器复用同址即误判。必须用魔数头方案。

**根因（因果链）**
- `assist.kb.load` 的挂载链（`CoreKRSEnsureKRSContextDependFirst` →
  `CoreKRSEnsureKRSContext` → `CoreKRSRecordDictionariesContext` →
  `CoreKRSWriteDictionariesObjectSafe`）里存在**把浅视图/借用缓冲移交给
  字典槽**的路径：`GetEleOrder(ParaPair,1) &= Context` 后
  `Put...ContextFunction` 按 `&=` 接管所有权。若该缓冲随后被原持有者释放，
  槽即悬垂——后续对槽的**写入落在已释放块的载荷区**，破坏 malloc 空闲链表指针，
  下一次同 size 的分配/释放即触发 `0xC0000374`。
- 该写入**不破坏块头**，故 `HeapValidate`/`_heapchk` 全绿；也**不立即崩**，
  故表现为「下一个 op 才死」。
- 表现 A 是同一破坏的良性变体：破坏落在 `ServiceDaemon` 的 `DirC`/`FilterC`
  （一次性 `MakeBytesE` 元素，KeySpace 与业务对象同处 EES 堆）上，
  目录串变垃圾 → `FindFirstFileA` 恒空 → 泵空转不认领（永不退出、永不报错）。

**修复**
- `ServiceDaemon.cpp` 主循环：`DirC`/`FilterC` 改为**每轮从栈上
  `std::string ExchangeDir`/`DenyStr` 重新 `MakeBytesE`**（`DirCL`/`FilterCL`），
  用完即 `ReleaseElementFunction`；`SvcRespond` 改用 `DirCL`。
  一次性元素绑定进循环是「堆一坏就永久假死」的结构性缺陷。
- 新增 `[RNQ] idle miss=%u dir=%s reqfiles=%u`：每 600 次空转（约 5min）
  打印实际扫描目录 + 直接 `FindFirstFileA` 数到的 `.req` 数。
  **判读**：`reqfiles>0` 而 op 不推进 ⇒ 认领链内部问题；`dir` 异常 ⇒ 目录元素损坏。
- `ServiceTestMain.cpp`：魔数头分配器作为**永久加固**——坏释放被拦截并报
  `[MF] bad-free`，进程存活（原本静默死亡）。已确认全仓 `free()` 只用于
  `_dupenv_s` 缓冲，无与 `new[]` 混用，故安全。

**验证**
- 混合压测（6 轮 `ping→inspire.start→assist.kb.load→ping×3`）：
  36/36 全 ok、daemon 全程存活（修复前同一序列 2~3 轮内必 `0xC0000374`）。
- Calculator 回归不劣化（`3+4`/`8/0`/`7+8` 与基线同步数）。
- 复现脚本模板：`/tmp/watch_exit3.py` 模式——父进程 `CreateProcess`
  + `GetExitCodeProcess` 轮询 + `svc.py` 打 op，可稳定拿到退出码。

**残留与风险**
- 悬垂槽的**写入点未精确定位**（被魔数头布局掩盖：载荷后移 16 字节后
  破坏不再命中 freelist 指针）。后续若再出现 `[MF] bad-free` 或语义错乱，
  按「`&=` 移交槽所有权」模式审计全部 `Put*Function` 调用点的实参所有权
  （已知正确样例：`CoreKRSScanBaseInformation` 里 `CopyElementFunction` 深拷贝注释）。
- 魔数头分配器使每分配多 16 字节、释放多一次魔数校验——对调试 daemon 可接受，
  生产部署若在意内存需评估（当前 daemon 长跑已 ~4GB）。

## 期八-续17（2026-11-12）：`assist.kb.load` 堆破坏真根因——字典对象槽序腐化 + Select 按 -1 索引

**症状**
- 续16 的 `0xC0000374` 静默死亡：`assist.kb.load` 之后 1~2 个 op 必死；
  关掉魔数头分配器（`QA_MEMPROBE=0`）即 100% 复现，开启则存活（布局掩盖）。

**定位手法（本轮新增的两件利器）**
1. **守卫页（穷人版 page heap）**：诊断窗口内每次分配用
   `VirtualAlloc(Data+Page)`，把块放在数据页**末尾**、尾页 `PAGE_NOACCESS`；
   越界写/读立刻 AV，且地址就是肇事点。仅对 `N<=256` 且窗口内（`MemGuardArm(1)`）
   生效，避免 4KB/分配的爆炸。env `QA_MEMGUARD=1` 开启。
2. **VEH 捕获肇事栈**：`AddVectoredExceptionHandler(1, ...)` 里
   `CaptureStackBackTrace` + 打印 `[GV] av=addr=... write=...`。
   注意栈帧 #0 是 **VEH 自己**，真正的调用链从 #1 起。
   符号化：`rva = addr - GetModuleHandle(NULL)`（运行时基址），
   再按 `0x140000000 + rva` 到 `Service_Base.map` 里二分——
   **不能**直接用运行时地址查 map（ASLR 基址不同）。
3. 对照实验是决定性的：同一二进制分别以 `QA_MEMPROBE=0/1` 跑同一序列，
   崩溃只在纯 malloc 下出现 ⇒ 确认「堆布局掩盖」而非「已修好」。

**根因**
- `[GV]` 栈（符号化后）：
  `SelectIntentionalityObjectFunction+0xb6 ← CoreKRSWriteDictionariesObject+0x400
   ← CoreKRSWriteDictionariesObjectSafe ← CoreKRSMountServiceFunction+0x133a`。
- `[MNT] r7b-prewrite → write-av code=0xC0000005 → r8-written` 实证：
  字典对象落盘时 `Select` 以腐化槽序做二分，算出 `-1` 索引 → 读
  `0xFFFFFFFFFFFFFFFF` → AV（被既有 SEH 壳吞掉）→ 部分状态残留 → 后续
  分配/释放撞坏块 → `0xC0000374`。
- 也就是说：**不是**「释放后写入」（续16 的假设），而是**对象形态腐化
  （炸序/空序）后仍被当作意向性对象按槽序解析**。

**修复（`Fast_CMD/h.cpp/Dictionaries_CMD.cpp`）**
- `CoreKRSEnsureSlot`：`Select` 前校验 `Object.KeySpace != nullptr &&
  Size >= sizeof(Element) && Size % sizeof(Element) == 0`，不合法直接
  置 `Index = UINT_MAX` 返回（走「槽缺失」路径）。
- `CoreKRSWriteDictionariesObject`：`CoreKRSReadObject` 后校验形态 +
  `IntentionalityObjectSetTest`，不合法即 `return false`（干净的
  `kb_load_failed`），不再进入序列化。
- 诊断设施全部 env 门控（`QA_MEMPROBE`/`QA_MEMQUAR`/`QA_MEMGUARD`），
  生产默认：魔数头分配器开（便宜、能抓坏释放），隔离区与守卫页关。

**验证**
- **`QA_MEMPROBE=0`（纯 malloc，此前必崩）**：`ping → inspire.start →
  assist.kb.load → ping×5` 全程存活、全部 ok。
- 6 轮混合压测 36/36 全过，daemon 存活。
- Calculator 回归：`3+4=7@85`、`7+8=15@97`、`8/0` 错误链@100（与基线一致）。
- `script` 沙盒 `sandbox.load code=1` → `finished=True`。

**残留与风险**
- 槽序腐化的**上游产生点**未追（为什么字典对象的槽序会腐化）——
  本轮只把「腐化后崩溃」变成「腐化后干净失败」。若 `kb_load_failed`
  在正常环境频繁出现，需按 `CoreKRSRecordDictionariesContext` 的
  `PutCoreKRSDictionariesContextFunction` 所有权移交逐点审计。
- 守卫页窗口只覆盖 `assist.kb.load`；其他 op 的越界仍无覆盖（可复用
  `MemGuardArm` 机制按需扩展）。

## 期八-续18（2026-11-13）：槽序腐化的上游——`CoreKRSRebuildDictionaries` 三处视图误用（take/写-Ensure/Release 视图）

### 症状
- 续17 把「腐化后崩溃」收敛为干净 `kb_load_failed`，但**第二次 mount 起
  `rebuild` 就 `[MNT] rebuild-av 0xC0000005` / `[MF] bad-free`**：第一次
  mount 正常 `rebuild end=46`，第二次同路径必 AV——腐化是**前一次 mount
  自己制造的**，且被写盘持久化。
- `{"folder":X}` 对已登记库返回 `kb_load_failed`，`{"entry":SI}` 正常。

### 定位手法
1. `QA_MEMGUARD=1`（守卫页）+ VEH 复现：`[GV] av=addr=FFFFFFFFFFFFFFFF`
   → 栈 `SelectIntentionalityObject+0xb6 ← CoreKRSEnsureSlot+0xd4 ←
   CoreKRSRebuildDictionariesBody+0x225 ← CoreKRSMountServiceFunction`。
2. 同链又抓到 `[MF] bad-free magic=79`（外来指针 delete[]）：
   `CoreKRSRebuildDictionariesBody+0x689`——**同一函数两个证据点**。
3. 符号化照旧 `rva=addr-GetModuleHandleA(0)` → `0x140000000+rva` → map。
4. 写路径对照法：`CoreKRSWriteDictionariesObject` 结尾用
   `ZeroElementFunction(Object)`（**作者知道是视图**），rebuild 却用
   `ReleaseElementFunction(Object)`——范式对照直接暴露误用。

### 根因（三处误用，全部在 `CoreKRSRebuildDictionariesBody`）
`CoreKRSReadObject` 经 `ReadElementEnvironmentSearcherFunction`/`EEReadElement`
返回 **EES 视图**（非拷贝）。rebuild 对只读用途却：
1. `CoreKRSEnsureSlot(Q, Obj, Idx)`——Ensure 缺槽会 `AddIntentionalityObject`
   **往 EES 视图里写**；
2. `GetIntentionalityObjectFunction(Pp, StreamElem)`——`Range &= slot[1]`
   是 **take 语义**：把槽材料偷走、EES 中槽[1] 原地置空 → 65558 的
   CannedData 槽被偷空（且随写盘持久化）；
3. `ReleaseElementFunction(StreamElem/Obj)`——`delete[]` 偷来的/EES 视图
   内存 = bad-free → 还进堆池被复用覆写 → **槽序炸序**。
三者叠加：第一次 rebuild 偷槽+非法释放把 65558 内存态/持久化态腐化，
第二次 rebuild 读出炸序对象 → `Select` 按错乱 Size 二分越界 → AV。
这正是续17 观察到「第二次必 AV」以及更早 0xC0000374 的**上游**。

### 修复（`Fast_CMD/h.cpp/Dictionaries_CMD.cpp` rebuild 改只读视图语义）
- 形态检查：`Obj` 顶层与 `Obj[0]`（槽序）均须 `KeySpace!=null &&
  Size%sizeof(Element)==0`。**不用 `IntentionalityObjectSetTest(Obj)`**——
  它要求每个元素是序偶，对标准 `Order[1]` 对象只在槽数=2 时碰巧 true
  （写路径 `CoreKRSWriteDictionariesObject` 的该用法对 65558 靠运气通过，
  是既有错误范式，勿抄）。
- `CoreKRSEnsureSlot` → `SelectIntentionalityObjectFunction`（只读，不补槽）；
  `UINT_MAX` 即早退。
- 流材料用 `Element& StreamElem = GetEleOrder(GetEleOrder(SlotPair),1)` **视图
  引用**，不 take、不释放。
- `ReleaseElementFunction(Obj)` → `ZeroElementFunction(Obj)`。

### 修复（`Service_Base/h.cpp/ServiceDaemon.cpp` engine 路由）
- `assist.kb.load` engine 路径补「目录已登记」探测（与 host dispatch 对称）：
  folder basename 遍历 Manager 序匹配命中直接 mount，**不再重复登记**
  （原先对已登记库 register 出孤儿 EntryU → mount `reg=0` → kb_load_failed）。

### 验证
- `{"folder":"../../KRS/Workshop_KRS"}` → `ok=True entry=65633`（复用不重复登记）；
  `{"entry":65633}` ok；`{"folder":"../../KRS/Math_KRS"}` → `entry=66055`。
- 重复 mount ×5 全 ok，`rebuild end=46` 恢复（72 次），无 `[MF]/[GV]/rbd/rebuild-av`。
- `math.ctx ensured=1`、`math.attach attached=18`、kbase.list 正常。
- Calculator 回归（dbg 沙盒 `--sandbox` 正确启动）：`3+4=7@79`、`7+8=15@82`、
  `8/0` DivisorZero 错误表单@87+回执（`calc_e2e_run.py` 只认 `CalcResult`，
  错误链产出 `CalcError` 故脚本跑满——工具局限非 daemon 回归）。

### 残留与风险
- `OldDict &= NewDict` 换绑**丢弃旧顶层 KeySpace 不释放**——每次 mount
  泄漏一副字典页头/顶层数组（量小，几十 KB/次）；递归释放会误杀被
  `|=` 继承的视图源，**未动**。
- `CoreKRSWriteDictionariesObject` 的 `IntentionalityObjectSetTest(Object)`
  误用（槽数=2 才碰巧过）——对一般对象会误杀，留待统一整改。
- `assist.kb.load` 对**未登记新库**仍走 register——孤儿登记自愈路径
  （`orphan=1` 分支）未经本轮实测。
- dbg daemon 累积内存 ~4.5GB（多轮 Calculator 既有泄漏，与 rebuild 无关）。
- **坑**：`tools/svc.py` 的 `SVC_EXCHANGE_DIR`、daemon cwd 推导 `..\..\KRS`
  ——沙盒必须从 `sandbox/<id>/x64/Release` 以 `--sandbox --daemon` 启动
  （`tools/dbg_start.ps1`），从 `sandbox/<id>` 根启动会监听错目录+kernel init failed。

## 期三十三：Login 槽「合法空」砖化下一代——释放节点跨代驻留

### 症状
- `MathCase_UIntAdd`（含链尾 `ReleaseElement`×2）在 script/dbg 沙盒
  task.register 链路下：**首代全节点 done 收敛，第二代起业务节点永久
  `tractable`/`wait`**，变量面板 Result 槽恒空，「无法捕获变量」表象。

### 定位手法
- `[PDD] leaf get` + ctx-subEES 转储（`--daemon` 起时 stdout 必须显式重定向，
  stderr 被 `_dup2` 进 `daemon_err.log`）：失败 PD 死在 `{FE01,"Result1"}` 叶。
- `[EES] read`/`[EES] get` 指纹对拍（`DiagPutOn()`=QA_DIAG 门控）：
  `read ssi=49 k=Result1\x00 outsz=0` 全通而 `get` **零记录**——发现沙盒 PD
  的 `EESGetMap` 槽装的根本不是 `GetElementEnvironmentSearcher`：
  `KRSPDZ_EES_Map` 序=[Get0,**Read1**,Put2,Occupy3,Relieve4]，而
  `PD_EES_Get=1` 索引→**Read**（视图读 `|=`，非 take 读 `&=`）。
- 键即值自指项判读：`[EES] read k=\x06\x00\x00\x00`——`OperandA UInt 6`
  的项键是 UInt 6 字面量本身；`Unlimited` 语境参数以**字面量元素为键**，
  值=键副本（`InitSandboxCommonVarsInner` 的「键即存储」物化同 SolutionLoginOut）。

### 根因
`ReleaseElement` 节点的 ForceZero 析构把空元素写回共享语境项（该写回是
期六为修「悬空指针」特意保留的）。下一代 PD 构造叶 `ReadElementEnvironmentSearcher`
返回空视图 → `NullElementSetTest` 命中 → `empty-get` 抛 `ExcElement` →
`PDMainGuarded` 失败回 tractable → **无限重试**。语境项在 0xFF00 共享
SubEES 里跨代持久，.pi Login 槽的字面量占位只在**首代部署**时物化——
第二代没有重置机制。占位的 `EmptyElement` 叶键为空元素，走未绑定叶分支
天然豁免——所以只炸有真实键的 Login 结果槽。

### 修复（`ServiceEngine.cpp` 新增 `SeedSandboxLoginVarsInner`）
- `sandbox.task.register`（业务 SLM）与 `sandbox.inspire.start`
  （DbgInspireLoop 机件 SLM）路径在 `InitSandboxCommonVarsGuarded` 后追加
  `SeedSandboxLoginVarsGuarded`：对 `.pi` Login 态参数逐项——
  ① 项缺失→`LoginElementEnvironmentSearcher` 补建（带 SubEES 兜底）；
  ② 项值为空→Put 回填 `.pi` 字面量占位（键即值自指）；
  ③ `RelieveOccupyElementEnvironmentSearcher` 复位占用标志
  （上一代签出未还的第二种驻留形态）。
- **非空项不动**：存活值/上代结果原样保留，不做全量重置。
- SEH 壳同 `InitSandboxCommonVarsGuarded`（坏槽 0xC0000005 非 C++ 异常）。

### 验证
- 干净 daemon 连续 6 轮完整 MathCase_UIntAdd：5 轮 pending→waiting→done→
  finished；中段快照 `Result1=DQAAAA==`(13)、`Result2=/////w==`(6-7 下溢)、
  终态释放后空（正常脚本语义）；run4 步4可见字面量占位重播种回填
  `UmVzdWx0MQA=`。
- 1 轮 run2 出现 `success` 态驻留（NewUIntElement success 后下游
  tra-untractable 不解锁）——期七已记录的暖机执行节奏残留，多泵步可推，
  非本次修复回归。
- dbg 沙盒 Calculator 回归：`3+4=7@40`、`7+8=15@82`、`9+9=18@82` 连续正常。
- 前端配套：`ide-panels.js` `dbgCaptureVars/dbgVarDisplay` 按名保留最后
  非空值，终态空槽显示「已释放·最后有效值」而非空。

### 残留与风险
- Login 重播种只覆盖 `Unlimited` 语境字面量键；`SuperIndex` 键 Login 槽
  跳过（BIType 判定）——SI 键槽释放后同样会砖化，未覆盖。
- `success`→`done` 推进迟缓的暖机残留仍在（引擎层）。
- `RelieveOccupy` 对仍被在飞 PD 持有的项会误清标志——register 时机在
  任务投递前、无业务 PD 在飞，安全；派生链在飞时重复 register 未实测。

## 期三十七：qflow 合并数组 JSON null——SvcArrPkg 搬空陷阱

### 症状
前端脚本调试「下一步/播放」点击无反应、变量面板恒空；页面上无任何错误提示。
API 层一切正常（loadTask code=1、step 返回 vars）。

### 定位手法（关键突破）
- 页面异常只存在于浏览器侧：用 Playwright headless（npx 缓存里的
  `playwright-core` + `ms-playwright/chromium_headless_shell-*` 的
  `executablePath` 绕版本不匹配）驱动真实 UI，监听 `pageerror` 拿堆栈。
- 同时拦截 `/api/v1/plugins/sandbox/command` 响应，统计
  `qflow.nodes`/`chains[].nodes`/`allotted`/`vars` 里的 JSON null 个数。
- 实测：`[RESP loadTask] qf.nodes=1 nulls=1` + 堆栈
  `dbgApplyQflow (ide-panels.js:874) ← loadDebug:1210`
  → `Cannot read properties of null (reading 'addr')`。

### 根因
`ServiceSandboxChainFlowFunction`（Service.cpp）里链节点打包
`SvcArrPkg(NV, NArr)` 的 `&=` 是 **take 语义**——打包后源 `Ns` 元素被
搬空（KeySpace=nullptr）。随后 `for (auto& E : Ns) MergedN.push_back(E)`
复制到的是**空副本**，最终合并 `nodes`/`edges` 数组序列化成 `[null]`。
前端 `Number(n.addr)` 抛 TypeError → `loadDebug` 异步函数中断 →
`dbg.loaded` 永不置位 → 步进/播放被「尚未载入」拦下、变量永不渲染。

### 修复
- C++：合并数组打包前过滤 `if (E.KeySpace != nullptr)`（N 与 E 两处）。
- 前端（向后兼容旧 daemon）：新增 `dbgQflowNodes()` 统一清洗
  （合并 nodes+chains、滤掉非对象）；`dbgMainChainNodes`/`dbgApplyWave`/
  `dbgCaptureVars` 全部过滤空元素；`dbgDoStep`/`loadDebug`/`dbgDoReset`
  的 qflow 应用与渲染包 try/catch，且 **`dbg.loaded` 先落位再渲染**——
  渲染异常不得打断状态机。

### 验证
Playwright headless 真实 UI 双环境（仓库树 + W4.54 打包）：
下一步逐轮推进（已执行 1→7 轮、静态游标 0/6→6/6）、变量序列
`Result1: 占位→0→13`、`Result2: 0→4294967295`、播放收敛至
「引擎已完成」并停止、终态显示「已释放·最后有效值」。

---

## 期四十一：`sandbox.inspire.start` 阶段构成与 `attach` 开关（2026-11-14）

### 阶段时间轴（script 沙盒，daemon_err.log 采样）
| 阶段 | 指纹 | 耗时 |
| --- | --- | --- |
| teardown + 作用域/变量绑定复位 | `[TDN] stage=1..3`（出现两次，teardown 内 + 函数体） | 0-35ms |
| 引擎取用 + 问答流图复位 | `[ENG-PROBE] reg=1 sz=160` / `[IST] qmap-reset pages=3` | ~35ms |
| 解法档案字典挂接 | `[FAT] s5slot..s5f` 逐槽刷屏（36 个档案槽） | **2.6-3.0s（大头）** |
| 新库直挂 + 字典 reload | `[NLB] attach 66136/66139` / `[DDE] reload=` | 含在上段内 |
| DbgInspireLoop 物化部署 | `[IST] s4..s8` | ~100ms |

注意：`--daemon` 的 **stderr → `<exe目录>/daemon_err.log`**（`_dup2` 在
`ServiceTestMain.cpp`），stdout → 调用方重定向的 `daemon.log`。阶段指纹只在
daemon_err.log 里，查 daemon.log 会误以为「没有指纹」。

### 挂接块做了什么
`BootstrapAttachInspireSolutionsFunction`（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`）
对库段 `OffU` 的 slot 区间（Math_KRS 0x2A0000 等宽扫 40..1023）逐槽：
`HasArchiveRoot` → `SolutionArchiveReadFromFolder` → 建 SMIM →
`Login`/`Select`/`Put` 进 SMIMD。每槽 ~40-80ms，Math 段 36 槽；
随后 MathInit_KRS(66136/0xD0000)、Calc_KRS(66139/0xE0000) 各自再扫一遍。

**「幂等」并不成立**：SMIMD 每轮被重建，`[FAT] s5e addr=` 每轮都从 0 重新递增，
所以每次 inspire.start 都是全量重挂。

### `attach` 参数语义（向后兼容）
- 协议：`sandbox.inspire.start {attach: 0|1}`，默认 **1**；handler 把值塞进
  `Domain[1]`，函数内 `DoAttach` 为 0 时**整块跳过**档案挂接 + 字典 reload。
- `attach=1`：3277-3877ms（系统调试必须，archive 路由靠 SMIMD）。
- `attach=0`：**157-160ms**（脚本调试：SLM 由 stem 物化，执行走 Math 运算字典，
  不依赖档案解法）。
- 跳过挂接不影响：`task.register/post/step` 全链路、变量快照、跨代重播种
  （`SeedSandboxLoginVarsGuarded`）——MathCase 8 步收敛，变量
  `6/7 → 0 → 13 → 4294967295` 与 attach=1 逐帧一致。

### merged 库的 ISID 与归档对象（期四十三）

**两套存储形态的差别决定了归档能不能活过重启**：

| 形态 | 库目录内容 | ISID 末端持久化载体 |
|---|---|---|
| 逐文件库 | 每个对象一个 `<SI>.txt`，含 `<Off+1>.txt`（页）与 `<Off+3>.txt`（SIID） | 直接改这两个文件的 CannedData 区间序 |
| **merged 库** | 只有 `merged.txt` + `_version.txt` + 归档 `<SI>.txt` | **无 `<Off+1>/<Off+3>.txt`**，`ExtendObjectRanges` 直接 `ReadObjectFile` 失败返回 false（**静默 no-op**） |

- `WorkshopSolutionArchiveFunction`（`Workshop_Base/h.cpp/Workshop.cpp`）成功分支
  对 `<Off+1>.txt`/`<Off+3>.txt` 调 `Ws5Detail::ExtendObjectRanges` 扩区间——
  **对 merged 库恒为 no-op**，且无任何日志。
- `CoreKRSExtendContextObjectEnd`（`Fast_CMD/h.cpp/Dictionaries_CMD.cpp`）在
  `ReadKRSMergedFileDictionariesFunction(ContextSuperIndex, MInfoE)` 命中时
  **只 `PutIntentionalityObjectFunction` 改内存 ISID 槽 + `Ok = true`，不写盘**。
  所以：同进程 `ws.sol.list` 立刻 `hasLan=1`，重启回落 → `hasLan=0`。
  **不要被同进程的"成功"骗了，必须重启验证。**
- `CoreKRSBuildMergedRecords` 按 ISID 区间枚举**已登录语境**的对象生成
  `merged.txt` 快照；归档对象只写 `<SI>.txt` 文件、**不登录语境**，
  因此即便重写快照也不含归档对象。这是「归档对象 ≠ KRS 常规对象」的语义鸿沟。
- `SolutionArchiveReadFromFolder` **读文件**（`ReadObjectFile(Dir+<SI>+".txt")`），
  不经语境——所以归档对象不需要语境登录即可被读，缺的只是 **ISID 覆盖**。
- **`kb.obj` 新增 `Op=5`（只推进 ISID 末端，Range={5,EntryU,EndSI}）**：
  复用 `CoreKRSIsidExtendEnd` + `CoreKRSExtendContextObjectEnd`，单调前进不打洞。
  内存扩区确实生效（指纹 `[ISE] top=<旧> end=<新> ok`），但落盘受上述断点限制。
  **默认关闭，需 `isidExtend=1` 显式开启**——曾因修 merged 落盘分支触发
  `[OPAV] kbobj code=0xC0000005`（该作用域内只有 ISID 的**视图** `Object`，
  与 `CoreKRSBuildMergedRecords` 的元素所有权冲突），已回退。
- **`ws.sol.archive` 现在自带可达性校验**：归档写入后用
  `ServiceKBaseObjectFunction` 读归档根 SI，不可达返回 `err=archive_unreachable`
  + 指纹 `[ARC] unreachable ctx=.. arch=.. endSI=.. pairs=0`。
  改动前该场景**静默返回 ok=True**。
- **诊断动作**：`kbase.objects {context}` 取 `max(si)` 看是否 `>= archiveSI`；
  `ls KRS/<lib>/ | grep -E '^(<Off+1>|<Off+3>)\.txt$'` 判是否 merged 库。

#### 归档对象完整规范化：CoreKRS Op=9 原地登记（期四十四，2026-11-19）

**目标**：让归档对象同时满足① 注册进自举构建字典（`ws.sol.list` 可见）与
② 进入 `kbase.objects` 对象层索引。归档写入器 
`SolutionArchiveWriteObjectsFunction` 用 `NextObjectSI` 自行 `CursorSI++` 分配 15 个
对象的 SI，只写 `<SI>.txt`、不登录语境 → `kbase.objects` 枚举不到。

**三条被实测否定的路**（都试过，都不行，别再试）：

| 路 | 现象 | 真因 |
|---|---|---|
| Op=1 create 取新 SI | `[NORM] create-fail` 全部失败 | `Op == 1` 分支读 `Range[2]/[3]` 时**只判个数、不判 KeySpace**，空槽 `GetUIntElement` 取空指针 → AV 被 SEH 壳吞掉。补齐槽 2/3 后立即成功 |
| Op=3 put 写整份内容 | `done=1` 但内容不对 | `Range[4]` 是**单个质性的质料**，不是整份序列化内容 |
| 换新 SI 再写 | 对象可列但引用断 | 归档对象内部以**原始 SI 字节**互指（图/Info/档案三者互指） |

**可行做法**：新增 `CoreKRSObjectOpServiceFunction` **Op=9**（`kb.obj.adopt`，
`Range={9,EntryU,ObjSI}`）——读回盘上/库内完整 `IntentionalityObject`，
用 `CoreKRSContextPutElement` 登录**原 SI**（不分配新 SI、不复制内容、不动引用）。

**两个必须遵守的细节**：

1. **ISID 扩尾只单调前进**——先读当前末端 `Top`，**仅当 `ObjU > Top` 才扩**。
   `CoreKRSIsidExtendEnd` 会把 ISID 末区间末端**回缩**到传入值，对中间某个 SI
   调用会把后面已归档的对象全部切出可枚举区间。
2. **daemon 侧按盘上文件存在性过滤**——归档器按 15 个对象依次落盘，
   应遍历 `[Arch, cursorSI)` 并只对 `<SI>.txt` 存在的项 adopt。

**验证配方**：

```
# 1. 记录基线
python tools/svc.py kbase.objects '{"context":60}'    # 记数 N0
# 2. 归档（lan/pi 是**文件路径**，不是内容！）
python tools/svc.py ws.sol.archive '{"context":60,"lan":"..\\..\\KRS\\Data\\KRS_Solution\\X.lan",
  "pi":"..\\..\\KRS\\Data\\KRS_Solution\\X.pi","name":"X",
  "kbFolder":"..\\..\\KRS\\Monitor_KRS","kbOffset":2752512}'
# 3. 断言
grep NORM x64/Release/daemon_err.log | tail -1   # 期望 ok=16 fail=0
python tools/svc.py kbase.objects '{"context":60}'   # 期望 N0+16
python tools/svc.py kbase.object '{"context":60,"si":<archiveSI>}'  # 期望 name 与 si 型序偶
# 4. 重启后再查一次（持久化才算真生效）
```

**实测**（ctx=60 Monitor_KRS）：`ws.sol.archive ok=True archiveSI=3866664`；
`[NORM] range=[3866664,3866687) ok=16 fail=0`；`kbase.objects 19 → 35 (+​16)`；
根对象读出 `name=MonitorRound` + `si` 型庒偶（互引未断）；重启后仍可枚举。

**开关**：默认**开启**；`QA_ARCH_NORM=0` 可退回。注意环境变量要设在
**daemon 进程**上——只设在 `svc.py` 调用端是无效的（实测遇到过，
`ok=0 fail=0` 就是门控没进）。

**归档名必须等于磁盘脚本文件名**：前端 `/solutions` 把
`KRS/Data/KRS_Solution` 下的 `.lan/.pi` 按**文件名**与归档对象 `name` 关联（`base.via=archive`）。
若归档用了别名，前端归因不上、`base` 变 `null`（方案仍可见，但归属信息丢失）。

#### 归档可见性三层坑：从「未归档」到「两端可见」（期四十五，2026-11-19）

**典型症状**：用户说「前端看不到 ImGui 方案」。实际有**三层独立原因**叠在一起，
只修一层会得到「修了但还是看不到」的假象。排查时要**逐层验证**，
不要看到一个像是原因的就停。

| 层 | 现象 | 根因 | 修法 |
|---|---|---|---|
| 1 归档 | `ws.sol.list` 该库返回空 | 脚本一直在 `KRS/<X>_KRS/examples/`，没走过 `ws.sol.archive` | 逐份归档（`lan`/`pi` 是**文件路径**） |
| 2 源文件探测 | 归档成功但 `hasLan=0 hasPi=0` | `hasLan/hasPi` 硬编码只认 `KRS/Data/KRS_Solution` | 改为依次查：本库 `examples/` → 本库根 → 标准目录 → KRS 下所有库 |
| 3 列表过滤 | 8 份方案列成 32 条 | 扫 `+40..+1023`，档案内部的前/后图、Info 也带 ShowStream 名字 | 跳过「无对应 `.lan`/`.pi` 源文件」的槽 |

**前端侧另有一层**：`listSolutions` 原先只扫 `KRS/Data/KRS_Solution`，注释里
明写「故意排除 `ImGui_KRS/examples`，因为会多出 12 份」。但那些方案**已经归档且
hasLan=1**，是真正的解决方案，不该排除。正确判据是「该 stem 是否在
`archiveOwnerMap`/`solutionOwnerMap` 里登记」，而不是「是否在某个目录下」。

**改前端时的一个坑（第一次改失败的原因）**：`buildKnowledgeBases()` 把
每个目录独立分组，`KRS/ImGui_KRS/examples` 会自成一组且 `kind='files'`（因为该目录
直属文件没有 `*.txt` 对象单元）。所以想通过「`filter(kind === 'units')`
再去拼 `<libDir>/examples`」根本取不到——要直接枚举**所有分组的 dirRel**。

**验证配方**：

```
# daemon 侧：应返回真实方案数（不含内部对象），且 lan/pi 均为 1
python tools/svc.py ws.sol.list '{"context":54}'
# 前端侧（必须 --noproxy，否则被系统代理拦成 404 文本）
curl -s --noproxy '*' "http://127.0.0.1:3789/api/v1/solutions"
# 断言：新归档方案的 base.via 应为 archive，baseName 为实际归档库
```

**关于子智能体（避免重复排查）**：全仓库确认**不存在**任何 SubAgent
相关 `.lan`/`.pi`。`SubAgent_KRS`（ctx=59，entry=66193）是**原语库**（`SubAgent_Base.dll`
11 条导出），`ws.sol.list` 返回空是**正确结果**，不是登记遗漏。以后遇到
「某智能体方案看不到」先用 `grep -rl "<keyword>" --include=*.lan --include=*.pi`
确认脚本是否存在，再去查归档。

## 期五十（2026-11-19）：投递原语的帧数上限门控（退出条件）

### 症状

`.lan` 自投递帧循环的链数**无限增长**（`r0` 2 条 → `r9` 6 条 → 继续涨）。
每轮测试更慢、判断更模糊；同时看不出是"引擎漏了回收"还是"脚本在无条件抛链"。

### 定位手法（先分离变量，别急着改引擎）

1. **查脚本有没有门控**：`grep -cE "If|Bool|Continue" <方案>.lan` —— `0`
   说明无条件抛链。`.lan` 没有算术/比较原语，**脚本根本写不出**「第 N 帧停」。
2. **查引擎给没给手段**：`BootstrapPostInspireQuestion` 原实现只有**同键去重**
   （扫 Pending 链，同 MI 的 `0x100` 占位符 ≤1），没有次数上限。
3. **做双键 vs 单键对照**，这一步决定"是否真的绕过"：

   | 写法 | 链数 | 结论 |
   |---|---|---|
   | 双键乒乓 A↔B | r0=3 → r9=6 持续涨 | 每帧键不同，去重永不命中 |
   | 单键自投 | r0=2 → r9=**3 稳定** | 去重生效，但一帧仅一个实例 |

4. **分离验证门控**：`.lan` 的 `Domain[2]`（DupKey）置非零可以绕过去重。
   Dup=0 时"收敛"可能只是去重，看不出门控是否真的工作。

### 根因

`.lan` 无算术 → 脚本无法自累加帧号 → 「跑 N 帧就退出」必须由引擎侧计数表达。

### 修复（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`）

`BootstrapPostInspireQuestionFunction` 增加 `Domain[3] = MaxFrames`：

```cpp
// Domain[3]=MaxFrames（UInt，0/缺省 = 不限）。按任务键计数，
// 第 MaxFrames 次投递后停止再投，Range 回 UINT_MAX。
unsigned int MaxFrames = GetEleOrderSize(Domain) > 3 &&
    GetEleOrder(Domain, 3).Size == sizeof(unsigned int)
    ? GetUIntElement(GetEleOrder(Domain, 3)) : 0;
if (MaxFrames != 0) {
    // 键 = Domain[1] 的名流（去尾 NUL）
    unsigned int& N = BsPostGateCount[GateKey];   // 文件级，非函数内 static
    if (N >= MaxFrames) { ... Range = UINT_MAX; return true; }
    N++;
}
```

两个必须点：

1. **计数表放文件级**（`BsPostGateCount`）+ 提供 `BootstrapPostGateReset()`，
   在 `ServiceSandboxInspireStartFunction` 里调用。函数内 `static` 无法重置——
   同 daemon 内重跑同键方案会被上轮计数**立刻拦停**（表现：一投就 `done`，
   一帧都不跑）。
2. **指纹走无条件 `fprintf`**，不要用 `SvcDiagF`（那个受 `QA_DIAG=1` 门控）：
   `[PQG] gate-stop key=<键> n=<n> max=<max>`。排障时最需要确认的正是
   "链是被门控停住"而不是"卡死/漏投"。

### 验证

```
UiGateTick2（Tick2Dup=7 绕过去重，Tick2Max=5）
→ 链数 2→6 后稳定 50+ 轮
→ 日志 [PQG] gate-stop key=UiGateTick2 n=5 max=5

UiFramePage（MaxFrames=6，每帧真实跑 ImGui 全生命周期）
→ 7 条链全部 done，不再增长
→ 日志 [PQG] gate-stop key=UiFramePage n=6 max=6
```

**收敛形态不是 1 条**：已完成的链不回收，所以稳定的形态是
`MaxFrames+1` 条全 `done`。判据是"条数不再增长且全 done"。

### 残留与风险

- 计数只在进程内（`std::map`），daemon 重启归零。跨进程配额需另存 KRS。
- 门控是**每键**的，不是全局的。多个键各自计数，总链数上限仍是各键上限之和。
- `Range` 返回 `UINT_MAX` 表示"被门控拦下"，与"去重命中返回既有地址"用不同
  取值区分——脚本若关心这两者必须分开判（`UINT_MAX` vs 有效地址）。

## 期五十二：ws.sol.list 的 O(库数×槽数) 磁盘扫描，与脚本源编码混杂（2026-11-19）

### 症状

QaGui 点「知识库」「方案」页明显卡顿；daemon 侧 `ws.sol.list` 实测 5695ms
（同机 `kbase.list` 只有 166ms，`inspect.contexts` 286ms）。

### 定位手法

不要猜缓存/渲染，直接逐 op 计时，把「慢」归到具体 op：

```python
for op,pa in [('service.ping',{}),('kbase.list',{}),
              ('inspect.contexts',{}),
              ('ws.sol.list',{'context':54,'kbFolder':r'..\..\KRS\ImGuiCore_KRS',
                              'kbOffset':0x350000})]:
    # 每个跑 3 次取中位数
```

一量就分出快慢：`ws.sol.list` 5695ms 是唯一异常项。

### 根因（可算出来的 O(n)）

`ws.sol.list` 遍历库区间 `offset+40 .. offset+1023`（984 个槽），
每槽判断「有没有对应的 .lan/.pi 源文件」，而 `SrcExists` 依次探测：

```
本库 examples/ → 本库根 → 标准归档目录 → 66 个库目录 × 2
```

即每槽约 271 次 `GetFileAttributes`，全量约 **20 万次磁盘调用**。
换成索引后同机实测 260ms，**降 21 倍**。

### 修法：目录建索引

`SvcWsSrcNamesCached()` —— 用 `FindFirstFile` 一次性扫
`KRS/Data/KRS_Solution/` + 全部 `KRS/*/` 与其 `examples/`，
把「文件名 + 扩展名」收进 `std::set<std::string>`，之后每槽只做两次哈希查询。

注意要**同时收录 `.lan` 与 `.pi`**：只按基名匹配会漏掉 `a.lan.txt` 这类变体。

### 编码问题：同一份数据两种编码

脚本语言把 `.lan/.pi` 里的中文**按字节原样**写进 KRS，不做任何转换。
实测同一文档字段读出两份不同编码：

```
name 字段（引擎读档路径，经 SvcGbkToUtf8）  = UTF-8  e8a7a3...
pairs 里的 bytes 材质（脚本原样落盘）        = GBK    bde2be...
```

于是读回来**无法判断该按哪种编码解释**，一部分就显示成乱码。

修法：新增 `SvcScriptToUtf8`，归档前对 LanData/PiData 各过一遍：

* 纯 ASCII 直接返回（大多数脚本是这种，零开销）；
* 严格校验 UTF-8：首字节 `0xC2..0xF4`，续字节 `0x80..0xBF`，且序列完整；
* 合法则原样返回，**不合法才按 GBK 转**；
* 转不了就原样返回——不让一个字破掉整串。

判据要记牢：**UTF-8 首字节在 0xC2..0xF4，GBK 首字节在 0x81..0xFE**，
所以「首字节落在 0xC2..0xF4 但整体解不通」一定是 GBK。

### 控制台乱码与数据乱码要分开判

QaGui 的乱码**不在数据层**：实测 `kbase.list` 返回的 name 是合法 UTF-8
（`ç³»` = "系"，UTF-8 解通、GBK 解不通）。乱在宿主侧：

* 编译用 `/utf-8`，`printf` 出去的是 UTF-8 字节；
* Windows 控制台默认代码页 936(GBK)，把这些字节当 GBK 解释。

修法：`main` 第一行 printf **之前** 设 `SetConsoleOutputCP(CP_UTF8)` +
`SetConsoleCP(CP_UTF8)`。

**验证陷阱**：Git Bash 通过管道读时不受控制台 CP 影响，看到的是原始 UTF-8
字节，用它判断这个修复会得出错误结论。必须用 PowerShell 且
`[Console]::OutputEncoding=UTF8` 才算数。

### 顺带查出的既有缺陷（未修，已确认存在）

`MemProbeOn()` 默认开启（`On = (E != nullptr && E[0]=='0') ? 0 : 1`），
而 `inspect.contexts` 会泄漏内存探测表条目，表满后为
`[MP] live table FULL n=8388608`，此后每次请求要扫 800 万槽 → **daemon 假死，
连 ping 都超时**。临时规避：启动时设 `QA_MEMPROBE=0`。
这件事早在本文件 ServiceTestMain.cpp 的注释里记录过，但默认值仍是开启。

### 双端验证（W5.35）

| | ctx54 | ctx36 | 连续 12 次 |
|---|---|---|---|
| 开发环境 | 265ms | 365ms | 稳定 360ms |
| dist/W5.35 | 265ms | 365ms | — |

两侧二进制 md5 一致，中文显示两侧都正常。

### 期五十二·补：启动预热 + 一个差点漏掉的回归

按「启动时即完成加载」的要求，在 `ServiceDaemonMain` 起 detached 线程提前
建好两个索引（`SvcWsKrsLibDirsCached` / `SvcWsSrcNamesCached`）。
两个函数内部都有 static 一次性保证，多线程再进入只读已建结果。

**自己踩的坑**：索引扫描路径写成 `"..\..\KRS\Data\KRS_Solution\\"`，
反斜杠在写文件时被吞成 `"..\..\KRS\Data\KRS_Solution\\"` 失效 →
索引只收到库根目录的 16 个文件，`ws.sol.list` 条目从 42 掉到 **0**。

为什么差点漏掉：预热日志照样打印 `[WARM] src index ready n=16`，
**「ready」字样 + 非零数字看上去完全正常**。必须核对数量是否符合预期：

```
n=286 = 143 个 .lan + 143 个 .pi      ← 正确
n=16                                  ← 只扫到了库根目录
```

判据：预热日志要连**条目数**一起核对，不能只看「ready」。
`ws.sol.list` 的返回值也要数条数，不能只看 ok=True。

### 双端验证（W5.36，QA_MEMPROBE=0）

| | ctx54 | ctx36 |
|---|---|---|
| 开发环境 | 363ms / 42 条 | 566ms / 21 条 |
| dist/W5.36 | 371ms / 42 条 | 468ms / 21 条 |

两侧 `[WARM] src index ready n=286`，二进制 md5 一致。

## 期五十五：给沙盒新增原语的完整链路（未打通，含定位结论）

### 目标

让页面脚本能显示真实数据：新增 `UiDataFetch`，把内核取数原语
（`ServiceKBaseList` / `ServiceKBaseObjects`）的结果摊平成 DSV 文本，
直接喂 `ImGuiText`。

### 现状：原语未被解析（节点 done 但函数没执行）

判据：把函数体改成直接写死一个字符串，脚本侧输出槽仍是初值
`b'pending'`，而节点状态是 `done`。
→ **节点空转后标 done**，说明 UMSO 按名解析失败，函数从未进入。

**这种失败是静默的**：没有异常、没有日志、状态还是 done。
唯一可靠的判据是「函数内 fprintf 指纹」或「写死输出」对比。

### 链路上的三个关卡（已查明）

**关卡 1：DLL 导出**

UMSO 按名解析靠 DLL 导出符号：
```cpp
__declspec(dllexport) Q_A::Map ServiceKBaseList(
    &Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceKBaseListFunction);
```
只写 `static Map Xxx(...)` 解析不到。新原语必须照这个写法导出。

**关卡 2：Debug / Release 产出不同形态（关键）**

```
Service_Base.vcxproj:
  Debug|x64    ConfigurationType = DynamicLibrary → x64/Debug/Service_Base.dll
  Release|x64  ConfigurationType = Application    → x64/Release/Service_Base.exe
```
UMSO 的符号来源是 **Debug 的 DLL**，而 daemon 跑的是 Release 的 exe。
**只编 Release 时，新增原语的导出永远不会进 DLL**，符号永远解析不到。
所以改完原语必须 `-p:Configuration=Debug` 也编一遍并部署 DLL。

**关卡 3：Service_KRS 的符号表 524293 只在首次生成**

`ServiceKRSData.cpp` 里：
```cpp
if (Registered) { std::cout << "already registered; kernel side skipped.
"; return true; }
```
表已存在就整体跳过，新名字永远进不去。
必须改成**增量追加**：读旧表 → 比对 `Names[]` → 缺失的补到表尾 →
`ObjectPutSlot` + `WriteObjectFile(KernelFolder + "65558.txt")`。

注意追加代码要放在 `EntryNumber` / `Map_Type` 那个内层 `{}` 作用域**之内**，
否则编译报未声明（`Names[]` 已提升为文件级 `SvcKrsSymbolNames[]`）。

### 脚本侧 String 变量的形态（已实证）

`.pi` 里 `X String Y` 的存储是**裸字节流**（`Solution_Language` 用
`StringToStreamFunction` 收）。原语的 Range 要直接给裸流，
**不能包成 `Order{Stream}`** —— 包一层读出来还是初值。

### `.pi` 只有 5 种类型，没有 Float

```
String / UInt / SuperIndex / Bool / EmptyElement
```
`ImGuiDraw*` 用 `DomainDouble` 取 8 字节 double，从 `.pi` 变量供不了参。
写 `Float` 行直接 `stage_pi` 编译失败。页面一律用纯文本表达。

### 下一轮从这里继续

按 1→2→3 顺序补齐三关，然后用「写死输出」判据验证函数确实被调用，
最后才换成真实取数。

## 期五十六：脚本原语读取内核数据的三个陷阱（已打通）

目标：页面脚本显示真实数据。新增 `UiDataFetch`，把 `ServiceKBaseList` /
`ServiceKBaseObjects` 的结果转成 DSV 文本喂 `ImGuiText`。实测输出
366 字节、12 个知识库，与 `kbase.list` 一致。

### 坑 1：脚本传进来的不是 Environment

脚本节点 Domain[0] 绑的是 `Engine SuperIndex 2`，那是**引擎对象**，
不含 Environment 的子项。从它取 Manager/EES 取不到 → 原语抛异常 →
节点无限重试，状态停在 **`tractable`**（不是 done，也不报错）。

正确做法：daemon 初始化完成后把真实 Environment / KbDomain 挂到全局：

```cpp
G_KbEnvP = &Environment;          // 已有
SvcUiDataEnvP = &Environment;     // 新增
SvcUiDataKbDomainP = &KbDomain;   // 新增（推荐直接用这个，别自己拼）
```

**判据**：节点状态 `tractable` + 无函数内指纹 = 原语抛异常在重试；
节点 `done` + 输出没变 = 原语没解析到（导出/符号表问题）。

### 坑 2：TLV 要解三层

```
Out           = TLV{4, Order{ 条目 xN }}      ← SvcArrPkg 包的一层
条目          = TLV{4, Order{ 序偶 xM }}      ← SvcPackPair 又包的一层
序偶          = Order{ keyTlv, valTlv }
keyTlv/valTlv = TLV{tag, content}
```

所以读一个字段要**解三层**。漏解一层的症状很有辨识度：
**行数正确、每行值全为 0 或空**（把类型码当键名去比，永远匹配不上）。

```cpp
unsigned int SvcTlvType(const Element& Pkg);        // Pkg.Size == 2*sizeof(Element)
const Element* SvcTlvContent(const Element& Pkg);   // = GetEleOrder(Pkg, 1)
```

### 坑 3：`GetEleOrderSize` 已经除过 sizeof(Element)

```cpp
#define GetEleOrderSize(Ele) ((Ele).Size / sizeof(Element))
```

再写 `/ sizeof(Element)` 就是双重缩放 → N 恒为 0 → 一条都遍历不到。
**诊断代码里犯这个错更危险**：会把自己的 bug 误判成「内核返回空列表」。

### 其它约束（一并记下）

* `.pi` 的 `Bool` 只能写 `0`/`1`，写别的值直接 `stage_pi` 编译失败。
  想避免「同值字面量共享存储」不能用改初值，得靠给槽不同**名字**
  或让每个槽真正独立。
* Range 必须给**裸字节流**（`DbgMakeBytesE`），脚本 String 变量存的就是裸流；
  包成 `Order{Stream}` 读出来还是初值。
* daemon 挂的是 **Release exe**，但 UMSO 符号来自 **Debug DLL**（见期五十五）。

### 验证配方

```
[UDF] kb-list ok=1 → KbDataText 366 字节 → 链 done
id	name	objects
2	系统内核知识库	124
65595	自举构建知识库	289
```

双端一致：开发侧与 dist/W5.39 均为 366 字节、同样 12 行。

## 期七十七：启发占位替换投递后的运行期状态机与可观测指纹（2026-11-22）

背景：非自举家族（Calc / ImGui / WorkshopDebug）已把「投递算子抛任务」整体
改成「图2 静态占位节点」。脚本写法见 `solution-script-writing` 期七十四/七十五，
本节只记**运行期**这部分：它靠什么推进、失败时停在哪个状态、怎么证明它真的跑了。

### 一、状态机（占位节点的一生）

```
部署（SolutionFactorySecoundNodeStateConstruct）
  图2 首节点（无前置）→ QN_Pending|QN_Inspire(0x100)      立刻可被捕获
  图2 其余节点       → QN_Untractable|QN_Inspire           先入不可行链
        │ 图内前驱全部 Processed/Success/Zero
        ↓ BackPushQuestionFlowMap（晋升保 0x100）
  QN_Pending|QN_Inspire  → 捕获链扫描（0x100 过滤）→ 构建 → SolutionReplace
        ↓
  子任务链入图，占位节点被 RemoveNode 物理移除
```

三条硬结论：

1. **0x100 是唯一门票**。捕获/去重/heal/rearm 只认 `Pending|0x100`；普通
   `Pending`（部署产物、`TraUntractable` 迁移产物）永不被捕获。
2. **晋升条件只看"图内前驱"**，所以**改图结构 = 改它何时抛**：这正是并行化
   （占位 ∥ 收尾）能解决"循环里占位永久 Untractable 堆积"的原因——前驱集合从
   `ImGuiRender + ImGuiDestroy + CopyElement + BootstrapSemRelease` 缩成
   `ImGuiRender`。
3. **占位节点本身不执行映射**。被捕获链消费后按 Replace 移除，所以日志里看到的是
   `Untractable (unsigned, skipped)` —— 这是**正确行为**，不是"节点没跑"。

### 二、四个指纹与判读

| 指纹 | 含义 | 误判风险 |
|---|---|---|
| `Untractable (unsigned, skipped)`（`imgui.runscript` 返回） | 占位节点不执行映射、交捕获链处理 | 误判成"执行失败" |
| `[BIZ] ... raw=0x103 ante=[]` | `Pending|Inspire` 入图、无图内前驱 | — |
| `[MAT] name=X lan-ok=1 pi-ok=1 loaded=1` → `[PQ] built=1` | 源码材化 + 实例化成功 | — |
| `flow/qflow = 0`（沙盒 step 快照） | 该调试作用域只跟踪注册键的构建区间 | **最常见的假故障**：不等于方案没构建 |

`flow/qflow=0` 的正确判据是**看别处**：`post` 返回节点地址、`[BIZ]` 有业务项、
`[CHF] post key=` 出现 → 链路已跑，只是没进这个视图。

### 三、验证路径（按代价从低到高）

```bash
# ① 结构：直接读 `.lan` 算"占位节点的图内前驱集合"，不用起服务
#    改前 ante = [ImGuiInit, ImGuiNewFrame, ImGuiRender, ImGuiDestroy,
#                 CopyElement, BootstrapSemRelease]
#    改后 ante = [ImGuiRender]                      ← 并行化生效的直接证据

# ② 链路：沙盒投递（不依赖窗口，可重复）
tools/launch/start-all.ps1 -Port 3790
python tools/svc.py sandbox.inspire.start '{}'
python tools/svc.py sandbox.task.register '{"name":"UiLoopSelf","stem":"UiLoopSelf"}'
python tools/svc.py sandbox.task.post    '{"name":"UiLoopSelf","count":1}'
python tools/svc.py sandbox.step '{}'
# 期望：MAT loaded=1 → [PQ] built=1 → [BIZ] raw=0x103 → [CHF] post key=…

# ③ 运行：真 GUI 帧循环（沙盒无窗口时唯一能验运行期的手段）
python tools/svc.py imgui.runscript '{"name":"UiLoopSelf","frames":3}'
# 期望步骤序：ImGuiInit ok=1 → ImGuiNewFrame ok=1 → ImGuiRender ok=1
#            → Untractable (unsigned, skipped)（占位，不阻塞）
#            → LsDestroyed / 收尾链继续
```

### 四、边界（必须写进汇报，别当成已验证）

- **沙盒 daemon 没有图形窗口**：`ImGuiInit` 一类真 GUI 算子不会推进，所以
  "循环多轮稳定性"在沙盒里验不出来，只能用 `imgui.runscript` 或真实客户端；
- **结构论证 ≠ 运行实测**：并行化后"不再堆积"目前是"前驱集合缩小"的推论 +
  单次 3 帧实测，**没有**长时间多轮压力运行（残留风险，后续补）；
- **归档才改运行期**：源码改了视图立刻变，但内核仍用旧档案，直到
  `ws.sol.archive` 写入对应库（本轮 16 个循环方案归档在 `UiFrame_KRS`
  ctx61 / entry66195 / offset 0x3C0000）。

## 期七十八：意向性依赖的判定口径——`refs` 的 SI **精确归属**（2026-11-22）

依赖图里的「意向性依赖」= 本库意向性对象（`kbase.objects` 的 `refs`）引用的 SI
**精确落在**其他知识库的 SI 段里。三个必须先记住的内核事实：

1. `refs` 是**内核语义引用**，不是从对象字节里扫出来的 SI 列表。本地按字节推断
   （`inferUnitRefsFromBuf` 一类做法）会误报，不能替代 `kbase.objects` 接口。
2. **SI 段会重叠**（例：`Form_KRS` 与 `Epi_Schema_KRS` 同为 `0xC0000` 段），所以
   判定不能按"段基址包含"做，必须**逐 SI 归属**；共占时以"该 SI 对象 size>0"的库为准，
   仍并列 → 判歧义、**不计依赖**（宁可漏，不可误报）。
3. 自指不计（`from == to`），依赖图也不画自环。

实测（61 库）：意向性命中 36 个库 / 94 条边；跨库引用集中在认识论系列
（→ 认识论模式知识库）与 `MathInit_KRS` / `Calc_KRS` 家族。

与「脚本语言依赖」的区别（别混）：后者算的是 `.lan` 里跨库映射名命中（见
`solution-script-writing`「期七十七」），数据源是判定快照、不是 `refs`。
两者可以同时成立，但在实测数据里恰好指向不同库（边级兼有 0 条）。


## 期八十一：步进引擎的「唯一发布点」与 Element 三套赋值语义（2026-11-23）

**`Element` 的赋值语义（`E_S_M/h.cpp/E_S_M.cpp`，必须记牢）**

| 写法 | 语义 | 源是否被清空 | 谁负责释放 |
|---|---|---|---|
| `A &= B` | **转移**（move） | 是（`B.Size=0; B.KeySpace=0`） | 接收方 |
| `A \|= B` | **别名**（borrow） | 否 | 原持有方（接收方只许读） |
| `A = B`  | 深拷贝 | 否 | 各自 |
| `ZeroElementFunction(E)` | 只把 `Size/KeySpace` 置 0，**不 free** | — | 泄漏（有意为之） |
| `ReleaseElementFunction(E)` | 真 `delete[]` | — | — |

**沙盒步进的引擎归属**：`gSandboxStepEngine` / `gSandboxStepACM` /
`gSandboxStepEngineOwned`。`sandbox.load` 与 `sandbox.inspire.start` **都**要把
引擎交给 step 侧，但一个函数里只允许**一处**发布：

```
*gSandboxStepEngine &= Engine;   // 转移，Engine 变空
gSandboxStepEngineOwned = true;  // 由 step 的 Teardown 负责释放
```

若在同一函数里再写一次 `|= Engine`，第二次别名的是**已被搬空**的 Engine，
`gSandboxStepEngine` 就成了 `Size=0` 的空元素：`step` 的 `GuardEnd()` 立刻为真，
表现为「进入泵但 `allot=0(idle)`、链永远 pending」。

**自检指纹**：`[IST] step-engine bound sz=<非0> ordsz=<非0>`。
`sz=0` 就是空元素，不必再往下查。

**沙盒循环的链头与机件必须同构**：`DbgInspireLoop` 的机件
（`DbgCatchGenLive` / `ServiceRouteDomain` / `BootstrapBuildKeyedSolution`）
全部按 **路由驱动** 写；链头必须是

```
DbgCatchKeyedPending ( Engine DbgRoutes ) → BCR
```

若写成 `BootstrapCatchInspire ( Engine BSDM )`（档案字典驱动），在只注册了
`DbgRoutes` 的沙盒里永远匹配不到候选，`[CHF] builds=0`、链停在 pending。

**诊断开关**：`QA_DIAG=1` 打开 `SvcDiagF`（`[CT]/[BCI]/[JUD]/[FLT]/[SCN]/[ALOTH]/[WB]`
全部在它后面）。用 `Popen` 拉起 daemon 时要**不带** `DETACHED_PROCESS`，
否则子进程可能拿不到该环境变量。

## 期八十二：深链「随机卡死」的完整归因与三处必修（2026-11-23）

症状：`ParadigmSyllogismCaseView` 建出父链后就静止（占位永远 `pending`），
且 `sandbox.step` 在第 2~14 步之间随机 20s+ 不返回，`svc_engine_crash.log` 无 AV。

### 一、无锁三连指纹（先建证据，再动代码）

停摆时**不能**用带锁探针（卡住的线程通常正持 `QuestionFlowMapMutex`，
探针会跟着阻塞，实测一条都打不出来）。看门狗线程只读 volatile 与 SRW 簿记：

```
[STALL-RAW] ms=.. crumb=62(zombie-done) allot=201(allot-enter)
            qfm=<持锁tid>/<深度> pump=<相位线程> allotTid=<派单tid> allotBusy=1
            stg=<AllotPD阶段>/<PDMain阶段>/<BK阶段> mi=<当前派单节点>
```

三个 `stg` 分量分别来自：
- `PDZDiagAllotStage()`（KRS_Base）：1=入口 20/21=取锁 7~19=链遍历/派单前后
  24=补链扫描 25=返回；
- `PollingDrivenMainStageGet()`（Polling_Base）：1=enter 2/3=构造参数
  4/5=算子执行 6=return；
- `BsDiagStageGet()`（Bootstrap_Base）：BK 构建成功后的收尾步骤。

判读：`stg=?/4/?` 且 `mi=BootstrapBuildKeyedSolution` = **卡在 BK 的算子执行里**；
`qfm=<tid>/1` 且该 tid == `allotTid` = 派单线程自己持锁（不是锁冲突，是内部阻塞）。

### 二、根因 A：构建成功但占位没被消费（最致命）

`BootstrapBuildKeyedSolution` 里对 anchor 的"置 Processed"改的是
`ReadQuestionFlowMapFunction` 拿到的**局部副本**，写不回 QFM；
真正删除占位依赖 `SolutionReplace` 的 RemoveNode，实测存在遗漏。

自检指纹（构建后立刻打）：

```
[BKC] a=8 built=1 alive=1 st=0x103 added=5
```

`alive=1` 且 `st & 0x107 == 0x103`（Pending|Inspire）= 占位还在且仍待捕获 →
下一轮会**再建一遍同一层**，QFM 持续膨胀，最终在派单/回收处停摆。

修法（`Built` 后补一次移除，对已消费占位幂等）：

```cpp
if (Built && alive && (st & 0x107) == 0x103) RemoveQuestionFlowMapNodeFunction(addr, QFM);
```

指纹 `[BKF] reap a=N ok=1`。修好后链才真的逐段递归推进。

### 三、根因 B：空捕获结果覆盖了刚命中的 BCR

捕获器零命中时会写"两个 null 垫底"的空序，把上一代刚命中、尚未被 BK 消费的
BCR 抹掉。表现：`[BCR] pending=N` 与 `[RTD] bcr-in sz=2` 交替出现，BK 永远看不到
命中项。

修法：**零命中不覆盖**，但保留前必须校验——anchor 仍在挂起链上且仍是 `0x103`
才算有效；陈旧项（如捕获链自己的首节点 `a=0` 以 0x103 残留）直接丢弃，
否则 BK 每轮重试死项（`[BK] nomatch a=0 mi=DbgCatchKeyedPending` 刷屏）。

### 四、根因 C：深层占位无人解析（架构缺口）

图2 里的占位 MI 就是子方案名，但构建器只在"路由表"和"BSDM 字典"里找。
深层子方案两边都没有 → 捕获两路无命中 → 链在占位处静止，且**没有任何错误日志**。
以前靠系统调试前端每步 `register` 一条补齐，既慢（每步一趟交换 + 一次 .lan 编译）
又与泵竞争。

修法（泵内占位自解析 `SandboxPrefetchRoutes`）：
1. **短暂持锁**收集 Pending 且 `0x103` 的节点 MI（`try_lock`，拿不到就跳过本轮）；
2. **解锁后**按名 `MaterializeSandboxSLM(0, MI)` + `SvcAutoRegisterRouteKey`；
3. 每轮限流 2 个，失败进黑名单；路由表容量 64 → 256 槽（深链要解析十余个名字）。

指纹 `[PRE] route+ key=<名> n=<槽数>` / `[PRE] miss key=<名>`。

### 五、显示口径：qflow 的节点状态必须是实时的

`FillSandboxQMap` 原来把 `BootstrapDbgScopeNodeSnap::Flags`（**构建当时**的状态字）
直接给前端，链推进后仍显示 `pending`——看起来像"链不动"，把排查引向错误方向
（本轮就因为看快照状态误判了两轮）。改成按地址回读实时 `MapActiveState`
（`DbgLiveNodeState`，`try_lock` 保护），节点已移除则保留快照值。

### 六、验证配方

```
python -X utf8 tools/sandbox_exchange.py boot --kill
python -X utf8 tools/sandbox_exchange.py inspire --attach 1     # code=1
python -X utf8 tools/sandbox_exchange.py seq --name ParadigmSyllogismCaseView --rounds 60
```

判据（逐段，缺一不可）：父链 done → `Query:pending` → `Query:done` →
`Run:pending` → … → `Report:done`，且 `vars` 出现 `Match/Verdict/Report/FieldMask`
（实测 `Match=18 / Verdict=25 / Report=16`）。3×60 步零超时 = 不再随机停摆。

## 期八十三：系统调试「投递成功但链不动」= 沙盒的机件源码是旧版（2026-11-23）

症状：系统调试投递任何键都返回 `code=1`，但 qflow 里永远只有 **1 个 pending
节点**，`step` 每轮都一样，`vars=0`；`svc_engine_crash.log` 干净。

判读指纹（按顺序看这三条就能定罪）：

```
[ALOTH] a=0 raw=0x2 mi=BootstrapCatchInspire     ← 链头跑的是「档案驱动」旧机件
[CHF] keys=1 builds=0 posts=1                    ← post 成功，但从未构建
[RTD] bcr-in sz=0 isord=0                        ← 捕获表恒空
```

`builds=0` + `bcr-in sz=0` 说明捕获链根本没在扫 pending。而 `mi=` 那一栏直接
指出**跑的是哪一代机件**：`BootstrapCatchInspire (Engine BSDM)` 只认档案字典，
路由表里注册的键一律匹配不上；正确机件是
`DbgCatchKeyedPending (Engine DbgRoutes)`。

根因：沙盒的 `KRS/Data/KRS_Solution` 是**创建时的副本**。老沙盒里的
`DbgInspireLoop.lan` 还是旧版，而 `reset` 之外没有任何机制会让它跟随仓库
（`reset` 要重拷整个 KRS，约 100s，也不该是日常操作）。

修复：`startSandbox` 在 daemon 未启动时镜像同步 `KRS/Data/KRS_Solution` 的
`.lan/.pi`（只覆盖仓库里存在的同名文件，不删沙盒侧草稿），条数写
`[sync] solution sources refreshed n=N`。

配套补一条常开指纹：捕获器早退时打
`[CATCH] bad-domain domsz=.. eng-ok=..`
—— 引擎引用失效时函数直接返回空表，下游只看到 `bcr-in sz=0`，以前毫无线索。

**判据**：修好后同一条深链在 step5 就长出 6 个节点、`vars` 到 25，之后逐段
推进；修复前 step 1..10 全是 `[1]:pending`。

## 期八十四：`inspire.start` 的两条硬约束（重臂会拆链 / 拆解必须是有界等待）2026-11-23

`inspire.start` 是 **teardown + 再部署**，不是"确保就绪"。因此：

### 一、任何后台预热都不许随便调它

实测日志里 `[IST] step-engine bound` 出现 **133 次**：前端"沙盒预热"每 10s
探活一次，只要上次失败就重试，而每次成功/失败都会 teardown → 用户刚投递
的链被反复清空。症状是"投递成功但链不动 / 投递直接失败"，从日志上看不出
"是谁在重臂"。

约束（写进插件实现）：
1. 按 **daemon pid** 跟踪预热状态（换代才需要重新预热）；
2. 失败**退避 60s**，不要按探活周期重试；
3. **用户一旦操作过**（taskPost / step / 手动 inspireStart / loadTask），
   本 daemon 生命周期内后台不再重臂（`markUserEngaged`）。

### 二、拆解路径必须处处有界

`TeardownSandboxStepEngine` 原来用无界 `lock_guard(gSandboxStepMtx)`：
只要有一个 step 调用卡在持锁状态，`inspire.start` 就永远等不到锁 →
前端 90s 超时 → 引擎为空 → 之后 `[STPF] exit crumb=3(step-init) allot=0(idle)`，
post/step 全部失败。

改为：
- 抢锁 3s（60×50ms）超时就**放弃本次清理**并打 `[TDN] mtx-timeout(3000ms)
  abandon-teardown`（引擎泄漏一次，但调试链可用）；
- 派单线程仍 `allotBusy` 时不释放引擎，打
  `[TDN] allot-busy-timeout -> leak engine (no free)`
  —— 宁可泄漏，也不制造 use-after-free。

**验证**：连续两次 `inspire.start` 都必须 `code=1`（修复前第二次 90s 超时）。

### 补：`inspire.start` 在"已经跑过链"之后再重臂会失败（code=3）

实测：同一沙盒第二轮 `sandbox.inspire.start` 返回 `code=3`
（DbgInspireLoop 部署失败），日志停在

```
[TDN] stage=0..3          ← teardown 正常
[IST] s2 pre-fetch
[IST] qmap-reset pages=3  ← 之后没有 s3
```

而前端把它显示成"投递失败"，用户完全看不出是重臂失败。

因此口径定为：**引擎已就绪（`gSandboxInspireReady`）时 `inspire.start`
直接返回 code=1 并保链**（`[IST] already-ready -> keep engine (no rearm)`）。
真正清场走 `sandbox.exit` 或重启沙盒。

代价（必须知道）：保链意味着**同一个任务键不能重复投递**——同键已有活跃链
会被信号量挡成 `[SEM] bk-skip busy`，表现为"再投一次没反应"。要重投同一键，
先 exit/重启沙盒。

## 自举构建"逐层原地等"：六处根因与修法（2026-11-24）

### 症状

投递 `ParadigmSyllogismCaseViewSource` / `CalculatorStart` 后，链推进到某一层
（`ParadigmSyllogismRun`、`CalcIntInit`、`ParadigmConclusionDerive` …）就静止，
要么几十轮 step 才挪一步，要么再也回不来；`step` 每轮 158ms（泵在跑）但
qflow 不变；上游层 `done` 的节点在日志里却是 `0x104`。

### 定位手法（按顺序，每步都能独立给出结论）

1. **真日志在 `x64/Release/daemon_err.log`**，不是 `daemon.log`。
   daemon 自己 freopen 到前者，插件写的那份只有 `[sync]`/`served op=`。
   没有这一步会得出"内核什么指纹都没有"的错误结论。
2. 开 `QA_DIAG=1`（内核环境变量，spawn 继承）才有 `[BCR]/[BK]/[SCN]/[PRE]`。
3. 关键指纹链：
   `[SCN] pend=/untra=`（扫到谁）→ `[BCR] pack hits/out`（捕获交付形状）→
   `[RTD] bcr-in sz/ks`（下游读到的形状，**ks 必须与 pack 的 ks 相同**）→
   `[BK] enter bcr=` / `item=… claimed=`（认领）→ `[BKC]/[BKF]`（构建/摘除）。
4. `[SCN] ante-wait a=…(mi) blk=…(mi) bst=0x…` 是"占位不动"的第一现场：
   它直接给出被哪个前驱、以什么状态挡住。

### 六处根因（都实测过）

| # | 指纹 | 根因 | 修法 |
|---|---|---|---|
| 1 | `[BCR] pack out=2` 但 `[RTD] bcr-in sz=1`，`ks` 两次不同 | BCR 每轮 `Range &= Packed` move 新 KeySpace；下游在派单时**按值绑定**，永远读上一轮的表 | BCR 输出改**固定容量 KeySpace（8 项）+ 就地写槽**，永不再 realloc |
| 2 | `[SCN]` 里永远只有 `pend=`，看不到深层占位 | 捕获只遍历 Pending 链（0x103），而图2 声明 `Untractable` 的占位是 **0x104**，在不可执行链上 | `DbgCatchScanCore` / `DbgCollectPendingInspireMI` 两条链都扫，第二链只收 0x104 |
| 3 | `[BK] item=0 claimed=0` 逐轮重复 | 认领（`BootstrapSettleCatchItem`）、消费补偿、墓碑判据都只认 0x103 | 统一按 `BsIsCapturePlaceholderState()`：0x103 或 0x104 |
| 4 | `[SCN] ante-wait … bst=0x2/0x3/0x5` | 图2 首节点是 Ask（Tractable/Pending/Wait 间摆动、永不落定），把它算未满足 → 后面占位全冻死 | 只有 `Untractable(4)`/`TraUntractable(7)` 才算"未产出"（两处同改：scan + `SolutionBootstrap` 的 HA 门控） |
| 5 | `ante-wait blk=5 bst=0x4`，而 5 已是**别的节点** | `RemoveQuestionFlowMapNodeFunction` 只改链指针，不清理别处 Ante/Post 序里的地址引用；地址复用后占位在等陌生节点 | 删除前扫全图，把指向该地址的引用置 `UINT_MAX`（等价死前驱，判定侧按已满足处理） |
| 6 | 每步只前进一个节点，30 节点链要 30 次调用 | 泵在 `PDZAllotSeq != Baseline` 时**立刻 break**（一次 step 一节点）；另有 `R>=6 && InFlight>0 → break` | 有进展就继续泵（48 节点 / 4s 双封顶）；在飞 PD 只要 1.5s 内有新进展就等它完成 |

### 修后验证

开发树 dbg 沙盒，冷启动后一次跑完：

```
ParadigmSyllogismCaseViewSource → 17 步 / 4.7s，7 条链 28 节点，finished=true
  关键指纹：[BKC] a=18 built=1 alive=1 st=0x104 added=3 → [BKF] reap a=18 ok=1
CalculatorStart → 19 步出表单，提交回执后 52 步 finished，
  NumVal=3 OperandA=3 CalcDone="Done"，Parsed/Report 均有值
```

### 残留（下次直接从这些指纹接着打）

- 推进深度仍不稳定：同样输入有时全链完成，有时停在某一层。包 W6.11 稳定
  推进到 10 链 95 节点但未 `finished`，卡点指纹是
  `[SCN] ante-wait a=30(ParadigmTrace) blk=29(ParadigmStep) bst=0x104` 成串出现
  ——即整层占位都在等前一层的 0x104，而那一层在 qflow 里已显示 done
  （qflow 状态与内部 `0x104` 口径不一致，值得单独收口）。
- `[CATCH] nomatch a=16 key=UIntLE`（`[PRE] miss key=UIntLE`）：attach=0 的会话里
  Math 原生算子不在 BSDM，占位两路都不命中。已加
  `gDbgCatchNomatchCount` 计数指纹；**不要**直接把它接到懒挂接上——实测会让
  每一步都触发一次完整档案挂接（~2.8s）并重臂，链反而更容易丢。

## 轮次语义：一次 step = 一层（2026-11-24）

### 口径（用户明确要求）

- 只有**节点被执行完成**才算推进一轮；
- **并行**节点可以在同一轮内一起完成；
- **串行**的两个节点不得在同一轮完成。

### 落地位置（关键：派单不在 Polling_Base）

业务图的派单真正发生在 `KRS_Base/h.cpp/KRS_PollingDrivenZero.cpp` 的
`KRSPollingDrivenZeroAllotPDFunction`（指纹 `[ALOTH]`/`[ALOV]` 就在那里），
`Polling_Base/.../PollingDrivenZeroAllotPD` 是另一条路径。改轮次语义必须
落在前者，否则"闸门写了但没有任何效果"。

四处改动：

1. **派单闸门**：本轮已完成地址放进无锁固定数组
   （`gPDZRoundDoneN` / `gPDZRoundDoneAddr[128]` / `PdZRoundHit` /
   `PdZRoundAddDone`，写者是派单线程、读者是 step 线程，不能用 STL 容器）。
   候选节点的 `AntecedentQuestionOrder` 命中即**本轮不派发**（留 Tractable 链）。
2. **派生即登记**：`PDMain` 返回成功（`PDMOk=1`）立即 `PdZRoundAddDone(addr)`，
   使**同一次遍历**里的串行后继也被挡住（只靠"遍历结束再登记"会漏）。
   不要按回读状态判定（异步路径下派发瞬间状态仍是 `Wait`，永远登记不上）。
3. **一步一批**：step 泵检测到"业务节点新落定"就 `break`；判定前先等
   `gSandboxAllotBusy` 清零（派单是异步线程，不等就会把下一批也算进本步）。
4. **完成检测**：`SandboxCollectNewDone(Eng, Seen)` 扫业务图
   `Processed(1)/Success(6)` 差分，**排除引导机件**
   （`Bootstrap*` / `Dbg*` / `Service*` / `KRSPollingDriven*`）——否则机件每轮
   都落定，"轮次"会飞涨而业务一个节点没动。`gSandboxStepCount` 只在
   `StepRoundAdvanced` 为真时 +1，空转（捕获未命中、等表单回执）不再虚增。

### 验收脚本（`tools/_round_check.py`）

对比相邻两次 step 的 qflow：统计本次新变 `done` 的节点，并检查这些节点之间
是否存在直接依赖（链内 `edges` + 跨链 `links`，**必须用 node id，不是 label**）。
`violations=0` 才算通过。

实测（开发树 + 包 W6.12，dbg 沙盒）：

```
ParadigmSyllogismCaseViewSource → finished，20 次 step / 18~19 轮，violations=0
  同轮并行示例：UIntAdd 与 UIntMod 同一轮落定（round 相同）
CalculatorStart → 33 步出表单、提交 3+4 回执后 59 步 finished
```

注意：改"一层一步"后，之前那种"一次 step 连泵 48 个节点"的加速被撤销，
所以同样的链需要的 step 数变多（17 步 → 20 步），这是语义要求，不是退化。

### 补：慢在哪——先量，再改（2026-11-24）

用户报告"系统调试遇到启发任务捕获/处理很慢"，怀疑是"每步都要追踪自举构建、
大量快照拖慢"。**实测否定了这个猜测**，别按猜测改。

新增 `[STEPT]` 指纹（diag）打印 step 尾部四阶段耗时：

```
[STEPT] scope=<ms> vars=<ms> snap=<ms> qmap=<ms> pump=<ms>
```

实测（dbg 沙盒，链 30~100 节点）：

| 阶段 | 典型 | 最坏 |
|---|---|---|
| scope（前驱闭包，`DbgScopeCollectForSnap`） | 0ms | 266ms（链刚展开那一步） |
| vars（变量绑定） | 0ms | 16ms |
| snap（节点状态快照） | 0ms | 0ms |
| qmap（链流图） | 0~16ms | 16ms |
| **pump（引擎四相位 + 派发 + 捕获扫描）** | **16~375ms** | 375ms |

结论：**快照不是主因**，主因是泵相位 + "一步一层"带来的步数。

仍然值得做的两处优化（已做）：

1. `DbgScopeCollectForSnap` 的命中判定原来是"每个地址线性扫一遍所有构建的
   `Nodes` 列表"，再乘 6 遍闭包 → 最坏 O(End × Builds × Nodes × 6)。
   改为预构建"节点地址集合 + 构建区间小表"，那份 266ms 就是它。
2. 加 `[CATCHT] scan=<ms> routes=<n> items=<n>`（>=3ms 才打）：捕获全链扫描
   在实测里始终 <3ms，说明"两条链都扫（0x103/0x104）"并没有成为负担。

### 轮次的正确算法：拓扑深度，不是 step 计数

"一层一步"（一次 step 只推进一层）在深链上会把步数放大到层数量级
（100 层 = 100 次调用 × ~80ms）。更好的做法是把**轮次与调度解耦**：

```
轮次(n) = 1 + max(轮次(前驱))     // 节点落定时计算，存 gNodeRound
payload.step = 已完成节点的最大轮次
```

这样一次 step 推进多层也成立：并行节点同轮、串行后继必然晚一轮，
与派发批次无关；step 计数不再随调用次数虚增。引擎换代
（`inspire.start`/重臂/exit）时用"引擎指针变化"清空轮次表，避免地址复用
把新链轮次抬到旧值。

注意仍有边界：SolutionReplace 一次注入的图2 节点（Decode/Stage1/Stage2 等）
可能在注入当轮一起落定，它们的 `AntecedentQuestionOrder` 在注入瞬间还不完整，
拓扑轮次会把它们算成同一轮。这属于"注入原子性"，不是执行顺序错误。

## 回收与缩容：`DefragmentQuestionFlowMap` 没有调用方（2026-11-24）

### 症状

"越运行越慢"：QFM_End（`[QN] bend=`）只增不减，每条相位 / 每次捕获 /
每轮快照都是 O(End) 走查，长线任务里越跑越慢。

### 根因

`DefragmentQuestionFlowMapFunction` 只被注册成算子（`ESM_Manage_Lib` 里
`GetEleOrder(ESM_Lib_Manage, 102)`），**全仓库没有任何调用点**——缩容从来没
发生过。删除节点只把槽置空并累加 `QFM_LazyNumber`，End 不动。

### 修法（已落地）

`SandboxMaybeDefrag`：无在飞 PD（`QuestionFlowExecInFlight==0`）、
`LazyNumber>=16`、`End>=48` 时调用一次 Defragment，把 End 压回真实节点数附近。

- **只在收敛时刻（`gSandboxStepFinished`）调用**：搬动活节点会改地址，
  `BootstrapSemWatch`、`gNodeRound`、调试 scope 全是按地址记的，链进行中
  搬动等于把它们全部打乱（实测链直接停摆）。
- 压实后清空 `gNodeRound`（地址变了，轮次表作废）。
- 指纹 `[DFG] lazy=… end=…->…`（实测 58→42 / 73→56 / 58→39）。

### 试过但否决的"泵内尾部截断"（`QA_TRIMTAIL=1` 仍可实验）

只把 End 往下收、不搬节点，本来最安全。但实测 `[DFT] end=72->4`：
业务图尚有活节点时 End 被砍到个位数，之后 `finished` 判定拿不到收敛信号，
前端一直空转。即便加了"不得越过任何链指针（含 FirstEmpty）"的护栏也不够——
悬空链头/待补链地址同样会被切到范围外。**默认关闭**。

### 另一条被否决的"优化"

把完成检测从"全图扫 Processed 槽"改成"遍历 Processed 链 + 尾指针快路径"：
看似 O(1)，实测单步从 ~100ms 涨到 **5~7.5s**（Processed 链会累积上百节点，
每节点一次 `ReadQuestionFlowMap`）。**全图扫 End 个槽反而更快**，别再改。

## 问答流图维护知识库：一条语句内完成「悬停后推 → 压实 → 恢复」（2026-11-24）

### 为什么必须"一条语句"

压实会改写地址。受地址影响的只有两类流程：

| 流程 | 是否受影响 | 原因 |
|---|---|---|
| 零轮询机的分配/执行（AllotPD/PDMain） | **否** | 传节点引用，不拿问答流图地址 |
| 后推（`KRSPollingDrivenZeroPushBack`） | **是** | 按地址改写 Next/Last 链指针 |
| 自举构建（`BootstrapBuildKeyedSolution`/`BootstrapConstructSolution`） | **是** | 新建节点、扩 End，等于在搬动中改写地址空间 |

所以维护只需悬停后两项。但"悬停后推"有个致命副作用：**后推被禁 → 维护语句
返回后主流程也推不动下一个问题**。因此「置闸门 → 压实 → 解闸门」必须在
**同一条解决语言语句（一次 Map 调用）**内完成，不能拆成三步脚本。

### 落地

内核原语 `ServiceQuestionFlowMaintain`（注册名同名）：

```
置 gPDZPushBackSuspend=true, gBootstrapBuildBlock=true
  → 持 QuestionFlowMapMutex 调 DefragmentQuestionFlowMap
  → 恢复两个闸门
Range = { did, endBefore, endAfter, reclaimed, lazy }
```

加锁/解锁在**同一次调用**内 → 语义上等价"一条语句"，脚本侧只写一个节点。

闸门短路点：
- `KRSPollingDrivenZeroPushBackFunction` 入口 `if (gPDZPushBackSuspend) return true;`
- `BootstrapBuildKeyedSolutionFunction` / `BootstrapConstructSolutionFunction`
  入口直接返回（Range 写 0/false）

触发判定（`SandboxMaybeDefrag`，每步末尾）：无在飞 PD + `LazyNumber>=16` +
`End>=48` + **业务图静默**（Tractable/Pending/Untractable 三链全空 = 已注册
解决方案全部替换完）。验证开关 `QA_QF_MAINTAIN=1` 放宽阈值（不等静默）。

实测指纹：

```
[QFM] maintain did=1 end=22->17 reclaimed=5 lazy=5
[QFM] maintain did=1 end=26->19 reclaimed=7 lazy=7
[QFM] maintain did=1 end=18->13 reclaimed=5 lazy=5
```

### 知识库与方案

- 库：`问答流图维护知识库`（entry 66204，33 对象，offset 0x410000），
  生成器 `tools/qfm_kb_gen.py`（`python -X utf8`），建库用 `epi_lib.run(spec)`。
- 方案：`QuestionFlowMaintain.lan/.pi`（图2 = 维护原语）+
  `QuestionFlowMaintainSource.lan/.pi`（源头方案，图1 空）。
- **已知未完成**：`ws.sol.archive` 归档到该库返回 `archive_failed`（无细分码）。
  库对象、`KRS/KRS_Base` 登记、方案源码都在，缺的是 archive 这一环；
  排查顺序建议：`kbase.list` 里该库的 `context` 是否真是 67（Paradigm 系列
  也用过 67）、`kbOffset` 是否应为库内下一个空段基址。

### 踩过的坑

`SandboxMaybeDefrag` 早期版本"只在 finished 收敛时"触发，实测链停在 50+ 轮
不收敛 → 维护永不发生。正确判据是"业务图静默"而不是"finished"：
后者要求整条链跑完，而前者只要求"这一波替换做完了"。

## 期中：每轮状态捕获的作用域剪枝（2026-11-24）

### 症状

系统调试每步都要"捕获运行状况"。链越长越慢，但真正在飞的只有个位数节点——
每步都在为整张问答流图的空槽付钱（O(End) 走查）。

### 结构（改前）

```
sandbox.step 末尾
  DbgScopeCollectForSnap → DbgScopeCollect      六遍不动点闭包，每遍扫 [0,End)
  FillSandboxVars        （按 scope 变量名过滤）
  FillSandboxSnap        （递归机件图，全图——它是 RecursionMap，保持原样）
  FillSandboxQMap        → ServiceSandboxChainFlowFunction（按 id 索引取节点）
```

`[STEPT] scope=.. vars=.. snap=.. qmap=.. pump=..` 是这四段的耗时指纹。

### 修复：只扫"可能有疑点"的槽位

候选集 = ①命中构建区间/构建节点集 ②Poster 地址 ③状态为 `Pending(0x3)` 的节点。
再从候选跑闭包；闭包中发现某候选的前驱不在候选里，就把该前驱补进候选
（等价于原来的整图重扫）。**语义不变**：后继节点必然在某个候选的前驱序里被发现。

实测（bend=73、100 节点/12 链）：

```
[SCAN] end=73 cand=7 state=1 inflight=2 scanned=14    ← 只碰 14 个槽位
[STEPT] scope=0 vars=0 snap=0 qmap=0                  ← 两段都降到 0ms
```

改前同位置 `scope/qmap` 为 16ms 量级并随 End 线性增长。

### 三个让"量不准"的坑（比优化本身更费时间）

1. **`[STEPT]` 挂在 QA_DIAG 下，而 QA_DIAG 让内核每相位 fprintf**：单步从
   200ms 涨到 **23s**，步进超时、沙盒自己退出。为此加了窄开关 **`QA_PERF`**
   （只放 `[STEPT]/[SCAN]/[QN]` 三行），`start-all -SandboxDiag` →
   `start-web -SandboxDiag` → `QA_SB_DIAG` → 沙盒内核 `QA_PERF`。
2. **`Service_Base.vcxproj` 的输出落 `Service_Base/x64/Release/`，运行时读
   `x64/Release/`**：改了代码、编译成功、`verify-conn PASS`，跑的却是旧 exe。
   多轮"改了没效果"都栽在这里。**每次编译后必须比对两份 exe**，或直接
   `cp Service_Base/x64/Release/Service_Base.exe x64/Release/`。
3. **`dbg` 沙盒的僵尸 daemon**：内核态阻塞时 `taskkill /F` 返回成功却杀不掉，
   下一次 spawn 立刻被 `[INST] another daemon already owns` 挡回，重置还会
   `EBUSY: copyfile`。只能用 WMI `Invoke-CimMethod -MethodName Terminate`。
   `tools/step_bench.py` / `tools/scan_probe.py` 已内置这一手。

### 改代码前先确认识别符真的进了二进制

```
python -c "b=open('x64/Release/Service_Base.exe','rb').read(); print(b.count(b'<新增字符串>'))"
```

这一步能在 1 秒内排除"编译到了别处 / 跑的是旧 exe / 改动没进链接"三类误判，
比读日志找线索快得多。

### 工具

- `tools/step_bench.py`：reset → start → inspire → post → 逐步计时，
  自动清理僵尸 daemon，只读日志新增部分（避免把上一版的指纹当本次结果）。
- `tools/scan_probe.py`：逐轮打印 `[SCAN]`/`[STEPT]` 规模指纹，用来量的就是这两个值。

---

## QFM 递归锁的持有纪律（2026-11-24，案例 problem-solving#010 的落地版）

`QuestionFlowMapMutex` 是全进程最热的递归锁。任何加密它的路径都必须满足：

1. **`__try` 内不得持有 C++ RAII 锁**——SEH 不展开 C++ 栈，`__except` 命中时
   `lock_guard` 的析构被跳过，`_Count` 永久 +1。必须在 `__except` 里按
   `EntryDepth` 补解：
   ```cpp
   unsigned int EntryDepth = QuestionFlowMapHoldDepth();
   __try { Core(...); }
   __except (EXCEPTION_EXECUTE_HANDLER) {
       unsigned int Now = QuestionFlowMapHoldDepth();
       while (Now > EntryDepth) { QuestionFlowMapMutex.unlock(); Now--; }
   }
   ```
   现存同构正确实现：`SandboxPhaseSafe`、`PDZPhaseSafe`、`BootstrapSemSweepReleases`、
   `ZeroPollingRun::PhaseSafe`。**注意只能解到 `EntryDepth`**——全解会把调用者
   自己的层一起解掉，后续 `unlock` 让 `_Count` 变负、`SRW` 永占。

2. **锁序固定为 `QFM → 其它锁`**。当前已登记的从属锁：`BsRelMutex`、
   `BsSemMutex`、`HealBuiltMutex`、`PosterSLMMutex`、`PostSLMPrepareMutex`、
   `BsDbgScopeMutex`。禁止在持从属锁时读图（`ReadQuestionFlowMapFunction`）——
   要么先把节点状态快照到局部表，要么就不读。
   实证反面：`BsSemSweepCore` 曾持 `BsRelMutex` 读图，而派单线程是
   `AllotPD(QFM) → BootstrapSemWatchChain(BsRelMutex)`，构成 ABBA 死锁。

3. **drain 与 relock 必须精确配平**：
   ```cpp
   unsigned int DrainN = 0;
   { unsigned int H = QuestionFlowMapHoldDepth();
     if (H > 0) DrainN = QuestionFlowMapDrainSelfCount(); }
   try { ... PDMainGuarded ... } catch (...) {}
   for (unsigned int Cl = 0; Cl < 64; Cl++) {     // 先清遗留
       if (QuestionFlowMapHoldDepth() <= DrainN) break;
       QuestionFlowMapMutex.unlock();
   }
   for (unsigned int Lk = 0; Lk < DrainN; Lk++) QuestionFlowMapMutex.lock();
   ```
   `RecursiveMutexDrainSelfCount` **只排本线程**，不得调 `RescueOrphan`
   （那会给别的线程认领所有权并放锁）。

4. **诊断口径**：
   - `[STALL-RAW]` 的 `qfm=<tid>/<cnt>`：`tid == allotTid` 说明派单线程自己持锁；
     `tid == pump` 且 `cnt` 是稳定小整数（如 8）说明**泵在累积泄漏**，不是竞争。
   - 定位泄漏：泵每轮记 `RoundBaseDepth`，在每个 `crumb` 之后比深度，涨了就打印
     `[QPH] from=<旧> to=<新> a->b`。
   - **`crumb` 反查表的文本名不可信**（19 显示 `drained-calc` 是历史命名），
     只用数值。

---

## 自举构建的防重：黑名单必须「开工即登记 + 纯地址键」（2026-11-25）

### 症状

同一占位被反复构建，堆出多份完全相同的子图；每个占位 `[BKF] reap ok=1`
都成功，下一轮它又被重新选中。多份副本彼此互为前驱，谁都无法落定，
下游方案一次也不 `acquire`，`sandbox.step` 长期在数百毫秒空转。

实证：`ParadigmSyllogismRun` 一次会话被构建 10 次（`nodes=[54,61)` /
`[57,64)` / `[61,68)` 反复出现），单地址 `a=8` 被构建 9 次。

### 定位

```
grep -ac 'SCOPE\] build key=<方案名>'    # 构建次数
grep -a  'BKC\] a='                      # 每个占位的构建明细
grep -a  'BKF\] reap a='                 # 摘除是否成功
```
`[BKC]` 条数远多于占位个数、且同一 `a=` 重复出现 = 重复构建。
注意 `[SCOPE] nodes=[a,b)` 是**索引区间**，跨页时区间长度会不等于节点数，
不能据此判断丢节点。

### 根因（两层）

1. **防重记录是事后的**。`HealBuiltFp` 只在构建成功后才写，中间有窗口：
   匹配通过→构造中（可能耗时/抛异常/SEH）、构造成功但 reap 失败。
   窗口期内该节点会被本轮后续 Pass 或下一轮泵重新选中。
2. **键选错了**。`HealBuiltFp` 用「地址→节点指纹」，而节点被 reap 后槽位
   会被新占位接管、`KeySpace` 指针随之变化，指纹必然不同 → 旧记录全部
   失效，等于没拦。这是最隐蔽的一层：看起来有防重表，实际每次都 miss。

### 修法（用户强制口径）

「一旦匹配通过并开始用解决方案管理构造解法，该节点就进黑名单，永远不再
被第二次选用——每次开始生成具体方案时旧节点都被处理掉，不会被使用第二次。」

1. **登记时机 = 构造调用之前**（`BootstrapMarkConstructing`），不是成功之后。
   这样构造期间无论耗时、抛异常还是 SEH，账都已经记上。
2. **判据 = 纯地址键**（`BootstrapIsConstructing(A)`），不看指纹。
   官方口径是「这个地址已经用过」，不是「这是不是同一个节点」。
3. 所有构造路径（Pass0 主路径 / Pass1 dclaimed 路径）都要在调用前登记。
4. 候选循环入口先查黑名单，命中即跳过（`[BKB] skip-built`）。
5. **解封只能有一个出口**：新挂起确实落到该地址时清除。
   ⚠ 反面教训：`BootstrapInspire*` 收尾处会拿 `AddNode[0]` 调
   `BootstrapHealBuiltForget`——那**恰恰是占位已被用掉的证据**，在那里
   解封等于把刚封禁的地址立刻放开。这条误清路径必须显式排除。
6. 词条上限（8192）超限整表清空：黑名单只压制重复构造，清空后最多多判
   一次，不产生语义错误。

### 验证

| 指标 | 修复前 | 修复后 |
|---|---|---|
| `ParadigmSyllogismRun` 构建次数 | 10 | **0**（存量 8 占位各建一次） |
| `[BKC]` 总数 | 单地址 9 次 | 8 条（与 8 个占位一一对应） |
| 单步耗时 | 400–900ms | 112–427ms |
| `STALL` / `AMD` | 有 | 0 / 0 |

---

## 两个"扫到却用不上"的静默件：路由槽悬空键 + SLM 槽深拷贝（2026-11-26）

### 症状 A：`nomatch` 里 `foundAt` 命中且 `eq=1`

```
[CATCH] nomatch a=18 key=X misz=16 foundAt=14 fsz=16 fks=1 msz=16 eq=1
```

路由表里名字字节与目标完全一致、`ElementEqual` 却判不等。

**根因**：`DbgRoutesItemAppend` 用 `CopyElementFunction`（浅拷贝）把键写进
EES 槽，槽与全局 `gDbgRoutesEl` 共用一块 `KeySpace`。同一槽再注册一次，
全局表重写缓冲，EES 槽就指向已释放的块——字节还"看着对"，比对时已是垃圾。

**修法**：键子槽单独 `DeepCopyElement`，抽成 `noinline` SEH 壳
`DbgRoutesOwnKeyGuarded`（外层有 C++ 异常处理，`__try` 必须独立成函数）。

**验证**：同一条链的图规模从 100+ 节点（反复重建）降到 8 节点。

### 症状 B：构建成功但节点不全（`add` 值比源码少）

`[BBS] deepcopy-bad slots=1/6` 之后 `[BBI] owned rmv=1 add=2`，而 `.lan`
里明明有 5 个节点。

**根因**：`BsDeepCopySolutionGuarded` 把 `Solution_Information` 槽（编译后
的 SLM，子元素是语言字典的 Read 视图）整体深拷贝，必然走悬空指针被 SEH
兜成空元素。当时的策略是"丢一个可选槽继续"，但 SLM 描述符一空，
`SolutionReplace` 的 add 计数跟着缩水。

**修法**：该槽改为浅拷贝描述符（构建路径本来就从 `.lan/.pi` 重新解出全部
节点与参数），其余槽保留逐槽 SEH 保护，并补 `[BBS] bad-slot i= sz= ks= ord=`
指纹——只有它能把"节点数变少"与"脚本本来就这么少"区分开。

**判据**：排查"建出来的节点不全"时，先看有没有 `bad-slot`；没有的话，
去看源码是不是真的少写了。

### 症状 C：方案图 2 源码完整，运行期却永不展开

`task.post` 返回 1、`[BCR] pending=N mi=<名>?` 每轮都在推，但没有
`[SEM] acquire key=<名>`、没有 `[BKC] nodes`、`inspect.flow` 是空图。

**已排除**：路由（`[AUTO] route+ key=<名> slot=N` 有记录）、注册
（`task.register` 返 1）、入口白名单（`entry.list` 里有）。

**当前证据指向**：图 2 里某个值被**两个节点同时消费**。最小复现是
3 个节点、`X` 同时喂 `UIntLE`/`UIntGE`；把同一内容改成单消费者立刻能跑。
仓库里所有能跑通的方案，图 2 的每个中间值都恰好一个消费者。

**已试无效**：`SolutionFactoryConstructSecoundNodeOrderFunction` 里复用的
`ParaOrder` 逐槽清零（已提交，但那不是这条卡点的根因）。

**下一步入口**：`SolutionFactorySecoundNodeOrderInlinkConstructFunction`
的地址反查 `GetEleOrder(AddressOrder, <前驱序号>)`，核同一序被两次引用时
`SLNO_End` 与实际地址表长度是否一致。

---

## 知识库质料的解析链：q 回查 + 两张原语表（2026-11-26）

### 一、质性编号 `q` 是可解析的（本轮的正面结论）

`kbase.object` 返回的每个 pair 里 `q` 是**质性对象的超索引编号**，不是名字。
想按名字取值，必须回查：

```
kbase.objects {context}         -> [{si, name, size, refs}]
kbase.object  {context, si}     -> {si, name, size, pairs:[{q, m:{t, v}}]}
```

把 `q` 拿到 `kbase.objects` 的 si→name 表里一查就得到质性名。实测（样例对象
`样例 0 · AAA-1`）：

```
q=4456749 -> 样例格编码     t=bytes  v=0x01
q=4456750 -> 样例期望       t=bytes  v=0x01
q=4456754 -> 样例式名       t=bytes  'AAA-1'
```

**这就是「方案通过初始化-计算-检索拿质料」的可行路径**，且不需要把数据
烘进 `.pi`。注意 `q` 的取值区间是**发号库自己的编号段**（样例库 4456xxx、
Form 库 44564xx），跨库按 `q` 直接查会错，必须用**同一个 context**的名单。

### 二、内核知识库（id=2, context=2）里有整套结构描述对象

`65541..65551` 是问答流图的元信息：映射信息流 / 节点状态信息流 /
内连接信息流 / 节点域信息流 / 替换前后问答流图 / 前置参数信息 / 语境信息；
`65617 内核用知识库基础信息` 配上每库的 `启动信息 / 文件夹地址 / 相对地址 /
字典意向性对象超索引` 是库定位的官方结构。想按库定位，优先读这些，
不要再靠 folder 字符串后缀匹配。

### 三、原语解析有两张表，加错就不生效

`ServiceEngine.cpp` 里有两处名字表：

- 一处只供诊断/列表（`{ "Name", &Map }` 那一组）
- **`SvcPMapTable`** —— 节点按名解析时真正查的是它

只加前者，节点解析不到原语后**直接标 done**，日志只剩
`[BCR] pending=N mi=<名>?`，永远没有 `[SEM] acquire`。排查这类
「投递成功但链不动」时，先确认名字在 `SvcPMapTable` 里。

### 四、诊断"链不展开"的可复现对照法

不要一上来就读 QEM/信号量。先做**孪生对照**：

1. 复制一个已知能跑的方案，只改名字 → 若也跑不动，说明是「新方案需要先
   有一条成功捕获链热身」的会话级现象，不是方案问题。
2. 热身（先 post 那个能跑的）之后再跑孪生 → 能跑则问题回到「方案内容」。
3. 把可疑原语从首节点挪到**非首节点** → 若整条链（含纯算术首节点）都不
   展开，落点就是该原语的可调用性。

实测结论：`KBOpFindLibrary` 只要出现在图2 里，同图的 `UIntMod/UIntMul`
也不展开——说明是**解析阶段**失败，不是执行失败。

### 五、未解

`KBOpFindLibrary` 已进 `SvcPMapTable`、已加 `__declspec(dllexport)`、
Domain/Range 已放宽到 `NullElementSet`，节点仍不执行。下一步应从
`SvcPMapTable` 的消费侧（`SvcPrivateMapLookup` 之类的按名查表函数）确认：
查到的 `Range.KeySpace` 是否只在**本翻译单元**有效——我的 Map 定义在
`KBOp_Base.cpp`，而能工作的服务原语都定义在 `Service.cpp`，把三个 Map 的
定义搬进 `Service.cpp` 是最省事的验证。

---

## 排查"方案投递成功但链不动"的完整判读顺序（2026-11-26 续）

上一节记了孪生对照法，这一节补上**逐层判读顺序**与两个新确证的事实。

### 判读顺序（每层都有可查指纹，别跳步）

1. `[AUTO] route+ key=<名> slot=N` —— 路由已登记，捕获看得到它。
2. `[ENTRY] registry loaded n=N` + `[BBS] pre-factory` —— 构建真的**启动了**。
   （上一轮我一度以为构建没启动，其实 `[BBS]` 系列在，只是被 `[RPS]` 噪声淹没。）
3. `[BBI] remnode pk=0 sz=0 first=57005 add=N` —— `add` 是源网2 的节点数。
   若 `add` 与 `.lan` 里写的节点数不符，说明**图2 解析时丢了节点**。
4. `[RPLS] bounds ... apb=1 rmv=57005 add=N` —— 替换期的边界表。
5. `[ADDQ] a=X st=0x103` —— 占位节点以 `Pending|Inspire` 入链，这是正确的。
6. `[LINK] newhead a=X` / `head-now=X` —— 链头写入成功。
7. 真正的执行要走 `[SEM] acquire key=<名>`；**没有这一行 = 从未进入执行**。

### 新确证一：`[GV] av=` 是内存探针，不是崩溃点

`ServiceTestMain.cpp` 里的 `MemGuardVeh` / `MemProbe*` 把每一次 AV 都记成
`[GV] av=addr=... write=...` 并打印栈，**进程不退出**。所以看到成千上万条
`[GV]` 不代表崩溃，只代表某处反复访问空指针。

判读要点：`rva` 落在 `main` 之后同一片区间、多条**间距相等**（本例 0xD0），
说明是同一编译单元里几个同构 static 函数，往往与你要查的链路无关。
测「AV 是不是我的代码引起的」用**增量法**，不要用总数：

```bash
B=$(grep -ac "GV\] av=" daemon_err.log)
# 投递一个纯算术对照方案并跑几轮
A=$(grep -ac "GV\] av=" daemon_err.log); echo $((A-B))
```

纯算术方案增量为 0、含新原语的方案增量为 N>0 → 才能断定是自己的代码。

### 新确证二：输出槽必须独占存储

`[GV] av=addr=0 write=1` 的一个确定来源是**给已被释放的输出元素写值**：

```cpp
// 错的：Out.KeySpace 可能已是 nullptr
if (NullElementSetTest(Out, NullElementSet)) NewUIntElementFunction(EmptyElement, Out);
GetUIntElement(Out) = V;

// 对的：不属于自己的存储一律先释放再新建
if (Out.KeySpace == nullptr || Out.Size != sizeof(unsigned int) ||
    NullElementSetTest(Out, NullElementSet)) {
    if (Out.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Out);
    NewUIntElementFunction(EmptyElement, Out);
}
GetUIntElement(Out) = V;
```

改后同一复现的 AV 从 2522 → 16。

### 尚未闭合

`KBOpProbeLibrary` 仍不执行，且**把首节点的 `KBOpFindLibrary` 换成已注册的
`ServiceUIntStr` 后依然不执行** —— 说明还叠加了"新方案在同一会话里要先有
一条成功捕获链"的会话级条件。下一次验证的正确姿势：**先投递并跑完一个
已知可用的方案，再投递目标方案**，否则会一直误判成原语的问题。

---

## 知识库读取原语已可用：正确的验证姿势（2026-11-26 收尾）

上一节记的"未解"已经消掉：`KBOpFindLibrary` / `KBOpFindObject` / `KBOpFetch`
三个原语**能连续执行**，图2 十余个节点可从 `tra-untractable` 一路推进到
`processed`。之前反复判定"原语不执行"全部是验证姿势错了。

### 必须遵守的验证顺序

```python
# 1) 重臂
inspireStart
# 2) 热身：先投递一个已知可用的方案并跑几轮（缺这步新方案永不执行）
reg('CaseFixturePick'); post('CaseFixturePick'); step() x3
# 3) 登记目标方案（深层子方案要单独登记，见下）
reg(target)
# 4) 投递并观察
post(target)
```

**为什么必须热身**：新方案只 `post` 时，日志停在
`[AUTO] route+ key=<名>` + `[BBS] pre-factory` 之后就再无进展，
既没有 `[SEM] acquire` 也没有 `[BKC] nodes`。先让一条成功链跑一遍，
同一个方案就能正常展开。

### 深层子方案必须手动登记

`collectRefs` 只从**图2 扫一层**。`ParadigmCaseField` 这种第二层引用不会
自动进路由表，缺登记时抓取报：

```
[CATCH] nomatch a=N key=ParadigmCaseField ... foundAt=21 ... eq=1
```

节点永远停在 `0x104`。解决办法是在 `post` 前对它单独 `task.register`
（一次只登记一两个，五个连着登记会 HTTP 504）。

### 沙盒旧归档槽会干扰物化

`前端网页/app/data/sandbox/<id>/KRS/<库>/` 下 `>= 4456488` 的 `.txt`
若是上一轮遗留，会干扰同名方案的物化（表现为图2 只建出占位节点）。
批量验证前先清掉这批槽。

### 结果怎么读

`sandbox.vars` 里只有 **post 时绑定的参数模板**，`Login` 槽与跨链的
`Common` 输出**都读不到运行值**。想验证"取到的值对不对"，只有两条路：

1. 让值决定**链的走向**（如 `UIntLE(SlotValue, Gate)` 后用 `Gate` 的两个
   取值各跑一次，比较图规模/节点状态差异）；
2. 让值进**表单**（`ServiceUIntStr` → `ParadigmCaseField` → `ServicePack`
   → `ServiceFormSubmit`），再解码 `forms/<seq>.form`。

第 2 条在本轮仍卡在 `ParadigmCaseField` 的 14 节点链不派出，是下一步的入口。

### 补充：引擎"跑不动了"的判据与处置

一条链跑完之后再次投递，可能整轮 `done` 恒增但 `processed` 不动。判据：

```
[SEM] catch-skip busy a=N        # 反复出现，且 a=N 指向一次既往投递的占位
[SEM] stale-reset key=<X>        # 只复位它自己那条链，不复位 a=N 那个键
[QN] step=...                     # 在推进，但业务节点不派单
```

实测：热身用 `CaseFixturePick` 跑完后，它的占位 `a=9` 仍被 `catch-skip
busy` 挡着；等超过 stale 阈值（`QA_SEM_WATCHDOG_MS`）也不复位。此时引擎
实际上已经空闲，**只能重臂**：

```python
inspireStart          # 重臂 = 清路由表 + 清信号量
# 然后重新走一遍：热身 -> 只登记目标 -> 投递
```

教训：**每个验证回合都以 `inspireStart` 开始**，不要在同一引擎上连续做
多组投递，否则后一组会被前一组的残留占位锁住，误判成"目标方案不可用"。

### 第二层子方案要能单独投递

`ParadigmCaseField`、`ServiceFieldSeq` 这类子方案不在
`KRS/Workshop_KRS/inspire_entries.txt` 里时，`task.post` 直接返回
`code=6`（入口白名单拒绝，日志 `[ENTRY] post rejected key=<名>`）。
排查"父链里子方案不展开"的第一步，就是**把子方案加进入口花名册单独跑**，
能跑通才能排除它自身的图结构问题。改完 `inspire_entries.txt` 必须重启
内核——这张表在进程内只加载一次。

---

## 定位方法论：先补看不见的那一段，再谈假设（2026-11-26 定稿）

这一轮之前连续多轮"试探式排查"失败，原因是**每条假设都没有可观测点**。
最终一次解决的路径是：把怀疑链条上每个环节的**中间状态**变成一行常开日志，
一次运行读出全部断点。重复了十几次的教训记在这里，避免再犯。

### 一、先确认诊断开关是否真的生效

`SvcDiagF` 只在 `QA_DIAG` 下输出，而**沙盒内核不继承 host 环境变量**
（`qa-common.ps1` 只透传 `QA_SB_DIAG` → `QA_PERF`）。所以：

- `[BK]` `[BKD]` `[MAT]` `[RAP]` `[SCP]` 一类都是瞎子
- 排查期必须把关键探针改成 `fprintf(stderr, ...)` 常开

判据：**怀疑某条日志时，先 `grep -c` 它在整份日志里的**总**出现次数**。
为 0 先怀疑开关，不要急着推理。

### 二、"已注册但不构建"的三段断点，各自一行字

| 环节 | 常开指纹 | 形状 |
|---|---|---|
| 物化 | `[MAT] name=<k> lan-ok= pi-ok= loaded=` | `loaded=0` → 源文件缺失/编译失败 |
| 入路由槽 | `[RAPX] slot=N key=<k> mslm=s sslm=s` | **`mslm=1 sslm=0` = 致命**（见下） |
| 进构建域 | `[RT] valid=N: k1[s?/k?] k2[...]` | 名字在不在、SLM 空不空，一眼看完 |
| 键比对 | `[BKD] matched/nomatch it= k= node= domain=` | 目标的 k 位是否出现 |
| 链操作 | `[LINKX] addr= qfend= ok=` / `[TAILX] tail= end=` | 地址是否在 arena 内 |

### 三、本轮真正的根因（一个，不是一串）

```
[RAPX] slot=17 key=KBOpFetchSlot mslm=1 sslm=0     ← 所有槽都是 sslm=0
[RT]   valid=5: ... KBOpFetchSlot[s0/k1] ...       ← 于是全被踢出构建域
[BKD]  nomatch it=0 k=14 node=KBOpFetchSlot domain=CaseFixturePick
```

`DbgRoutesItemAppend` 把条目从全局表 `gDbgRoutesEl` 浅拷贝进 EES 槽；同一槽
再次 register 时槽被重建，**子槽 1（SLM）留空**。而 `ServiceRouteDomain`
恰恰只用子槽 1 判定有效性：

```cpp
if (GetEleOrder(E, 1).KeySpace == nullptr) continue;   // 整对丢弃
```

于是键在路由表里看得见（`[RT]` 有名字）、`task.post` 返 1、`[BCR]` 每轮在推，
但**构建域里永远没有它**——所有下游症状（"原语不执行""方案不展开"）
都是这一个缺陷的不同投影。

修法：子槽 1 为空而全局表非空时重新指回（别名，不能深拷贝：SLM 异构会 AV）。
效果 `[RT] valid 5 → 20`，`KBOpFetchSlot` 首次
`[SCOPE] build ... nodes=[21,36) snap=15` 全量构建。

### 四、纪律

1. **一次运行读全部断点**，不要一轮加一个探针——每轮沙盒重臂成本很高。
2. **一个现象先问"哪一行日志能一票否决它"**，写出那行再跑。
3. **别在没有可观测点的情况下继续猜**。连续两轮猜错就停下来补日志。
4. 修复要落在**数据产生的源头**（这里是写入槽），不要在消费端绕过
   （在 `ServiceRouteDomain` 里回退全局表会把一个数据缺陷变成两处依赖）。

---

## 未解决档案：表单落盘但内容为空（2026-11-26）

完整档案：**`.devin/tasks/FORM_EMPTY_ISSUE.md`**（问题陈述、全部观测、
已尝试方案清单、复现步骤、下一步判据）。这里只留结论摘要，便于检索。

### 症状

`[MAP] FormSubmit wrote seq=1 bytes=15` 但解码出来
`{title:"表单", fields:[], kind:"confirm"}`；`FormPkg[0] tag=4294967295`。

### 已排除

- **不是** `SuperIndex` 叶子解不出来：别的链上 `[PACKIN] t=2/3/4` 正常
- **不是**两个 QFM 对象：`[PB] rebind` 计数 0，`RecGraph.KeySpace == LiveGraph.KeySpace` 恒成立
- **不是** 物化失败：`[MAT] loaded=1`
- **不是** 归档槽污染：清 `>= 4456488` 只影响物化

### 卡点（最小复现 `KBOpFormMin`，10 节点全内建原语）

```
[ADDQ] a=25 st=0x2 ok=1     ← 首节点入可执行链且报成功
[ADDSKIP] 计数 = 0          ← Expand 没失败
[HEADSX] trF=8 trE=21 unF=22 unE=30 end=31   ← 但链头是 8，链从 22 起
```

节点报"入链成功"却不在链头可达范围内。`[HEADSX]` 还在 `end=6` 与 `end=31`
两套值之间交替 → 地图被换过或原地重建过，但 **不是**换了对象。

### 下一步判据（未做）

在 `NewQuestionFlowMapFunction` 入口/出口与 `PollingDrivenZeroRecursionPushFunction`
入口各打一条 `KeySpace + QFM_End`：
- 同 `KeySpace`、`end` 在变 → 原地重建，去找重建点并让写入与重建串行化
- `KeySpace` 不同 → 回到两对象，但 rebind 的比较要往下探一层

### 本轮从这条链上修掉的 3 个真实缺陷（都可独立成立）

1. 路由槽 SLM 子槽从不填充 → `ServiceRouteDomain` 整对丢弃（`[RT] valid` 5→20）
2. 链拼接前不校验 `LinkNode` → `0xC0000005` 被 SEH 吞成 `ok=0`，节点静默丢弃
3. `FEAddress` 序在单次调用内被反复重解析 → 并发 recycle 后 `0xC0000005`

修复 3 之后表单**首次能落盘**（此前从未达到）。

---

## 修复 pass 不能经 OrderAdd 重挂载节点（期七十七）

**症状**：`[PB] relink a=N st=0x7 ok=0` 反复出现且 `end` 不变；节点已建出、状态
正确，但从外部看不到任何执行痕迹——像是原语根本没注册或没被调用。

**定位手法**：
1. 先看 `[PB] relink` 的 `ok`：0 表示 `SafeLinkOffChainNode` 里的 SEH 吞了异常。
2. 这时 `[LINKEX] addr=N code=0xC0000005` 与 `[TAILX] tail=... ok=1` 会同时出现，
   组合含义是"地址在范围内、链尾也在范围内，仍然是 AV"——排除了越界与读页。
3. 注意 `[TAILX] tail=X` 后紧跟 `[LINKEX] addr=X` 且 `tail == addr`：
   这是"要把节点接到它自己身上"的指纹。

**根因**：修复 pass 用 `OrderAddQuestionFlowMapFunction(addr, qfm)` 重新挂载，而该
函数**按节点自身状态分派**。节点已经是 `Untractable/TraUntractable` 时走 splice
分支 → 把 `NextAddress` 写进 `tail`（此时 `tail` 就是 `addr` 自己）→ 再用已改写的
尾地址解引用 → `0xC0000005`。换句话说：**用"新节点入链"的接口去修"已在链外的旧
节点"，状态语义是错的**。

**修复**：`SafeRepairLinkNode(addr, frontSlot, backSlot, qfm)` 直接拼接：
`tail.Next = addr`、`addr.Next = UINT_MAX`、`tail = addr`；`tail` 不可用时把链重启
在该节点上（`front = back = addr`）而不是丢弃。调用方按节点状态选链
（`QN_Tractable → QFM_Tractable*`，否则 `QFM_Untractable*`），并把
`QN_Tractable` 也纳入修复扫描。

**验证**：`[PB] relink a=N ok=1`，随后 `[HEADSX] trE` 递增、`unF/unE` 变
`4294967295`（不可执行链排空）、`trF` 转过首节点——即该批节点真的跑完了。

**教训**：凡是"按状态分派"的函数都不能当幂等的重试接口用。修链的入口必须接受
"节点已在某状态、只是不在链上"这个前提，而不是再问一次状态。


---

## `GetEleOrderSize` 已返回元素个数——再除一次 `sizeof(Element)` 是本仓库的高频 bug

**症状**：凡是用"元素个数 vs 容量"做判据的地方全部静默失效，而且各不相同：
路由表只留得下一条、EES 语境项从不更新、"键在表里但永远不构建"、
候选登记 `sel=0 addr=UINT_MAX`、BSDM 页索引校验失效取到越界页。

**定位手法**：全局扫 `GetEleOrderSize(...) / sizeof(Element)`。宏定义是
`((Ele).Size / sizeof(Element))`，返回值已经是元素个数；再除一次得到 0 或
极小值，于是 `count >= Cap` 恒真、`count > Slot` 恒假。

**修复**：直接比较元素个数。本轮修掉 5 处（`SvcAutoRegisterRouteKey`、
`DbgRoutesItemAppend`、`SvcRouteOwnsName`、`Select…DictionariesManager`
两处、`EES_Base` 语境槽查询三处）。

**验证**：`[AUTO] route+` 能连续登记多条、`[RAPX]` 看到 EES 里的路由项、
`[CANDREG] step=E sel=1 addr=0`。

## 借用视图用完必须解登记（引擎缓冲监视 `ENGVIEW` / `ENGREL` 假警）

**症状**：`[ENGVIEW]`/`[ENGREL-dtor]` 在**每个 register** 都出现，指着同一块
"引擎缓冲"，随后紧跟 `[PDLS] unbound` 和 `[GV] av=addr=0x8`——看起来像
"引擎缓冲被释放后又写入"，一路把人往引擎生命周期上带。

**定位手法**：注意这些报警的 **KeySpace 地址相同但对象不同**。
`BootstrapEngWatchArm` 登记的是 `ReadElementEnvironmentSearcher` 的借用视图
`KeySpace`，视图 `ZeroElementFunction` 之后缓冲就归还给分配器，
它被后续对象（BSDM 页表等）复用，于是一次次命中同一个地址。

**根因**：监视指针只 Arm 不 Disarm，借用视图的寿命被当成了"存储对象"的寿命。

**修复**：新增 `BootstrapEngWatchDisarm`，视图 `Zero` 之后立即清
`gEngBufWatch/gEngBufW0/gESMWatchedBuf`。

**验证**：同一用例 `ENGVIEW/ENGREL/ENGCORRUPT` 计数从"每次 register 一组"降到 0。

## 路由槽与全局表同地址残留 → 就地重建，别从坏源回读

**症状**：`[RAP] keycopy seh slot=N code=0xC0000005` 每次 register 一条，
紧随 `[RAP] reissue slot=N`；下游 `[CANDREG] step=B ordN=84227364
prmks=0004029A00656C63`（BSDM 被打花）、`[RTD] bcr-in sz=0`、`[RT] valid=0`，
捕获永远空、候选永远登记不上。

**定位手法**：`keycopy seh` 和 `reissue` **成对**出现就是本 bug 的指纹。
`reissue` 从 `MEnt`（全局表条目）拷回 `ISlot`，而当二者 `KeySpace` 相同时，
拷回去的正是同一份坏内容——所以"重试一次就好"在这里永远不成立。

**修复**（`Service_Base/h.cpp/ServiceEngine.cpp`）：写入前检测
`MEnt.KeySpace == ISlot.KeySpace`，相等就**就地重建** 3 子槽，不从全局表回读；
写完校验槽形状（3 个子槽、键与 SLM 都在），不合格则 `[RAP] bad-slot` 并返回
false，让 `[AUTO] route+` 不打印——坏槽不许悄悄进路由表。

**验证**：`ordN` 从 84227364 回到 3，`[BSDMsel] eq mid=1 r=1`，
`[CANDREG] step=E sel=1 addr=0`，`ContextMaintainSelfTest post ok=True`。

## `[PDLS] unbound` 的真实含义：参数叶子没绑定，且它往往是"本来就空"

**症状**：`[PDLS] unbound node=0 mi=X l1null=1` 遍地都是，看起来像"所有节点都丢参数"。

**定位手法**：把指纹从"空/非空"改成**报字节数**（`l0(NB) l1(NB) leafsz=N`），
再把多元素域的**逐元素形状**也打出来。实测得到
`[PDLS] tree ... it(0B) l0(2B) l1(0B)`：
`it(0B)` = 叶子元素 `Size==0`（叶子描述符本来就是 0 字节序），
`l0(2B)` = 语境段，`l1(0B)` = 绑定信息为空。**`it(0B)` 不是丢数据**。

**结论**：只有 `l0/l1` 同时为 0 且节点本身带参数时才是真未绑定；
判断前必须把"叶子描述符 `Size==0`"这条口径先想清楚，否则会把大量正常叶子
误判成缺陷，进而往错误的层（部署/深拷贝）去改。

**工厂侧对照口径**：`[RFI] mi=X dt(sz=S n=N)` 报的是
`SolutionFactory` 交付的 `DomainTree` 形状，与 `[PDLS] tree` 逐项对齐后
"工厂产出是否真的为空"可以一句话判定。

---

## 语境字典能查到名字，但工厂仍报 `ctx-miss`——先查"拿什么去查"

**症状**：目标方案的每个带参节点，`DomainTree` 的叶子都是空的
（`[RFI] dt(sz=32 n=2)` 看起来正常，但逐叶子 dump 全是 `name=(0B)`），
节点入图后 `[PDLS] l1null=1`，链永远进不了下一相位。

**定位手法（按这个顺序，别跳步）**：

1. **先证"字典里有没有这个名字"**。把语境字典 `SLCD_Information` 逐项
   dump 出来（每次 register 只打一次，别放进循环，否则会把 `register`
   拖到超时——实测在热路径里枚举 25 项 × 每轮直接把 register 打爆）。
   实测字典里确实有 `[Engine] [BCR] [ACM] [BKDom] [BSDM] …`。
2. **再证"查询流程本身有没有坏"**：拿字典里第 0 项的名字**原样**再查一次，
   命中即说明 `Select + StreamLexicographicalOrderBefore` 是好的。
   实测 `[RQ] selflookup k=ACM sz=4 -> idx=0`。
3. **最后才怀疑工厂给的名字**。打印叶子对偶的两半：

   ```
   [LFI] mi=ServiceRouteDomain i=0 sz=0 name=(0B) val=BCR(4B)
   ```

   名字 0B、值是 `BCR` —— **工厂把"值"写进了 `[0]`，名字落到了 `[1]`**，
   顺序反了。于是 `SelectSolutionLanguageContextDictionaries(叶子[1], 字典)`
   拿到的是值不是名字，必然 miss。

**口径澄清（很容易误判的一条）**：叶子是 `Size==0` 的**描述符**，
`KeySpace` 指向 `{名, 值}` 两元素对。判断"名字在不在"必须按对偶取
（`((Element*)L.KeySpace)[0]`），**不能**用
`if (NP.Size >= 2*sizeof(Element))` 去守——叶子 `Size` 恒为 0，
那个条件会把每一次都跳过，诊断里就只能看到空名字，反而把根因藏起来。

**另一条已排除的假设**：`LoginUnlimitedSolutionLanguageContextDictionariesFunction`
只把**语境列为空（Unlimited）**的参数名登记进语境字典，`Common`/`Login`
两列有值的参数不在其中。但字典里那 25 项来自
`BootstrapFillUnboundParameterInformation` 的兜底登记，`Engine`/`BCR`/`ACM`
都在里面——所以"没登记"不成立，问题在**取值顺序**，不在登记范围。

## 状态机：`QN_Pending` 的业务节点没有任何派单入口

**读数**：`[PROM] blk a=9 ante=8 ast=0x3 mi=ContextMaintainPut`
（`0x3` = `QN_Pending`），而它在 `.lan` 里声明的是 `TraUntractable`。
`QN_Pending` 在本套状态机里是**死状态**：

- 不在 Tractable 链 → AllotPD 不派单；
- `BackPush` 主走 Tractable 链，兜底扫只认 `TraUntractable/Untractable/Tractable`；
- 没有 `QN_Inspire`（`0x100`）位 → 捕获器只认 `0x103/0x104`，也不认领。

`SolutionFactorySecoundNodeStateConstructFunction` 里那段"非根 Pending 归一为
Untractable"就是为它写的，但**只覆盖 `(State & 0x7) == QN_Pending` 且带前驱**，
`QN_Untractable` 才加 `|QN_Inspire`，`QN_TraUntractable` 原样保留。
所以看到 `ast=0x3` 时，要去查**它为什么变成了 0x3**（工厂侧实测 `[STC] src=0x7`
是对的），不要在这里改状态机。

`QFM_PendingF` 全仓库只被 `KRSPollingDrivenZeroConstructRecursionFlowMap` 写过，
业务图的普通 Pending 节点没有任何推进路径——这是需要单独设计的缺口。

---

## 叶子节点的权威定义（乙策略）

**叶子 = `Size == 0` 且 `KeySpace != nullptr` 的序偶特例**（不是空元素，也不是普通序）。
`KeySpace` 指向恰好两个 `Element`。它只承载两种内容：

| 形态 | `[0]` | `[1]` |
|---|---|---|
| 未绑定参数（名字叶） | `EmptyElement` | 参数名流 |
| 已绑定（检索信息叶） | **语境超索引**（如 `0xFF00`） | **实际检索信息**（`SLPD_BaseInformation`） |

把它读成 `{名, 值}` 是错的，会导出错误结论。

### 三处消费点的口径必须一致

1. **EES `ReadElementEnvironmentSearcher`**：`Domain[0]` 与 `SubEESSuperIndex`
   比对（选语境子 EES），`Domain[1]` 交 `SubEESSelect` 选条目，`Domain[2]` 是 EES。
   → `[0]` **必须是语境超索引**。
2. **PD `RecursionQuestionNodeConstructMapDomainPollingDriven`**：把
   `leaf[0]`、`leaf[1]` 原样拼成 `EESParameter{0,1,EES}` 交给 EES。
   → 叶子两半必须已按上面口径填好，否则被判未绑定叶。
3. **工厂 `RecursionSolutionFactoryConstructRealityInformation`**：产出叶子。

### 两个实测踩过的坑

**坑一：`SLPD_Information` 恒空。** 工厂原本用它当"实际检索信息"。但沙盒
`CompileSolutionSLM` 路径做 NormalInformation 之外的简化，**从不写这个槽**
（`ServiceEngine` 里 `InitSandboxCommonVarsInner` 的注释就明说了这一点），
所以每个参数叶的第二半都是空。规范值在 **`SLPD_BaseInformation`**：

```
PD0 = { CtxSI, SLPD_BaseInformation, EES }
ReadElementEnvironmentSearcherFunction(PD0, PV)   // 这才是正解
```

注意 `SLPD_Order` 是把 7 个子槽**摊平**的一维序，定位要写
`(Index % PageSize) * SLPD_OrderSize + 子槽号`，与 `ReadContext…` 同口径。

**坑二：补第二半必须深拷贝。** 用 `CopyElementFunction` 补会让两个位置
共用同一块 `KeySpace`，之后任一侧释放就二次释放——实测
`[MF] bad-free … size=4294967296`，daemon 直接崩在 `.pi` 解析阶段。
正确做法是 `new char[Src.Size]` + `memcpy`，写入前先 `ZeroElementFunction` 解绑目标槽。

---

## `QN_Pending` 的晋升出口（本次补齐）

图内节点被判成 `QN_Pending`（`0x3`）时三个出口全断：不在 Tractable 链
（AllotPD 不派单）、BackPush 兜底扫不认、无 `0x100` 位（捕获器只认
`0x103/0x104`）。补法是在 BackPush 的 repair pass 里：

1. **候选集合要包含 `QN_Pending`**——原来那行是
   `if (ST2 != QN_TraUntractable && ST2 != QN_Untractable && ST2 != QN_Tractable) continue;`
   不加 `QN_Pending` 的话，后面写的晋升逻辑一次都跑不到。
2. 前驱全部落定（`Processed/Success/Zero/Tractable`）即改状态为 `QN_Tractable`
   并 `SafeRepairLinkNode` 重连到 Tractable 链。

**读前驱时要认叶描述符特例**：`AntecedentQuestionOrder` 常见形态是
`KeySpace != nullptr && Size == 0` 的叶子，此时 `GetEleOrderSize()` 得 0，
按序遍历会一个前驱都读不到，从而把"有前驱"误判成"无前驱"。
叶子按 `((Element*)KeySpace)[0]` 取地址单独判，序仍逐 `Address+Index` 对判。

验证指纹：`[PB] pend-promote a=<addr> ok=1`，节点状态由 `0x3` 变 `0x2`。


---

## 期 N：叶子两半全空的三层根因（`Range -> DomainTree` 全部打通前的实测记录）

### 症状

```
[RFI]  mi=UIntSub dt(sz=32 n=2)            <- 工厂产出了两个元素
[PDLS] tree node=11 mi=UIntSub i=0 it(0B) l0(0B) l1(0B)   <- 元素内两半全空
[AMD]  dom[0] sz=0 ks=nullptr / dom[1] sz=0 ks=nullptr
[AMD]  av=0xC0000005 fn=Q_A::UIntSubFunction
```

`UIntSub`/`TwoIntSub` 是**裸取操作数**的原语（`GetUIntElement(GetEleOrder(Domain,0))`），
拿到空元素即 AV。整条 `ContextMaintainSelfTest` 链因此停在最后一个节点。

### 根因一：`Size == 0` 被当成"没有参数树"

`RecursionSolutionFactoryConstructRealityInformationFunction` 的入口写的是

```cpp
if (GetEleOrder(Domain, Domain_NodeParameter).Size == 0) { ... 空元素分支 ... }
```

而**合法的叶子对偶自身 `Size` 也恒为 0**。于是每个参数叶都掉进"无参数树"
分支，产出 `{空, EmptyElement}`。正确判据必须按 `KeySpace` + 子项数三分：

```cpp
Element& NP = GetEleOrder(Domain, Domain_NodeParameter);
unsigned int N = GetEleOrderSize(NP);
if (NP.KeySpace == nullptr || NullElementSetTest(NP, NullElementSet) || N == 0)
    { /* 真·无参数树：产 {Size=0,KeySpace=nullptr} 空叶 */ }
else if (N >= 2)
    { /* 叶子对偶 {_, 参数名}：按名解析 */ }
else
    { /* 普通参数序：逐项递归 */ }
```

### 根因二：`SLPD_BaseInformation` 是**两族**，不是单一的"规范值"

`.pi` 解析 `FstreamConstructSolutionParameterInformation` 会把 **UInt 行的
`SLPD_BaseInformation` 覆写成槽号**（`PISLOT` 日志就是这一步）。而部署期播种
（`InitSandboxCommonVars` / `SeedSandboxLoginVars`）用的项键正是那个槽号。
剩下那些 `.pi` 直接写 `SuperIndex n` 的行，`BaseInformation` 保持规范值。

判据是 **`SLPD_ContextInformation` 是否非空**：非空 == 这一行会被种进语境
（Common 字面量或 Login 态）== 读槽号；空 == 固定语境键 == 读规范值。

为什么必须分流：`ContextMaintainSelfTest.pi` 里 `One UInt 1` 的
`BaseInformation` 是 `1`，而槽 1 属于 `Code64`。拿 `{ctxSI, 1}` 去查项，
拿到的根本不是 `One`。全库扫描 **223 个 `.pi` 里 40 个存在这种"字面量撞槽号"**：

```
ContextMaintainSelfTest  One  slot=1  BI=1  -> Code64 的槽
ParadigmConclusionLegality L2 slot=2  BI=1  -> L1 的槽
KBValueProbe             FigOut slot=4101 BI=2 -> One 的槽
```

### 根因三：参数名不在字典里时整份方案部署失败

脚本里"无参数"的节点参数树写成 `( EmptyElement )`，工厂把默认节点名
（= 节点自己的 MI）当参数名送进语境表查，查不到就

```cpp
if (GetUIntElement(...) == UINT_MAX) { Element ExcElement; throw ExcElement; }
```

这个异常一路抛到 `DeployLoopSolution` 被记成 `[IST] s5x catch-element`，
于是**整份方案（连 DbgInspireLoop 机件）一个节点都没进图**，`loop deploy-failed`。

### 定位手法（这次有效的几条）

1. **`[GV]` 帧 + `.map` 反查**：`[GV] #N rva=XXXX` 减去首选基址
   `0x140000000` 得到 RVA，再用 `x64/Release/Service_Base.map` 的
   `Rva+Base` 列二分找最近符号（`[GV]` 打出 `base=`，用它换算更稳）。
2. **线程采样**：本沙盒里 `GetThreadContext` 对非当前运行线程返回 RIP=0，
   `CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD)` 只剩 1 条线程，都不可用。
   可用的是 `NtQuerySystemInformation(SystemProcessInformation)`——
   `ThreadState`/`WaitReason`/`KernelTime` 增量足以分辨"卡在等待"与"在烧 CPU"，
   且 `NtGetNextThread` 必须用 `PROCESS_ALL_ACCESS(0x1F0FFF)` 打开才拿得到线程。
3. **逐段 try/catch 灰盒**：在 `SolutionFactoryConstructSecoundNodeOrder` 的
   每步之间埋 `StepMark`，`catch (...) { print mark; throw; }`，
   一步定位到是哪一段抛的。
4. **诊断必须打 `stderr` 且 `fflush`**：`printf` 走的是被 web 拉起的
   daemon 的 stdout，拿不到。

### 沙盒实例与主内核不是一回事（踩了整轮）

- 沙盒 daemon 是 **`x64/Release` 的可执行文件被复制到**
  `前端网页/app/data/sandbox/dbg/x64/Release/Service_Base.exe` 后运行的
  **独立进程**，并且必须带 **`--sandbox`** 参数，否则所有
  `sandbox.*` op 都返回 `unknown_op`。
- 重新编译后**必须把新 exe 复制过去并重启该进程**。否则你看到的
  `daemon_err.log` 是旧二进制的输出，日志里根本没有新加的探针——
  这一条本轮浪费了多次构建-验证循环。

### 验证现状

已达成：`[IST] s5h nodes-done` -> `s5j loginout-done` -> `s5l login-ret`
-> `loop deployed`，`sandbox.task.register` 返回 `code=1`。

未达成：业务链节点的 `DomainTree` 在**部署进图后仍为 0**
（`[PDSM] mi=... dtsz=0`），即工厂在 `AimNode`（已入图的节点快照）
上填好的内容没有被写回问答流图槽位。`SolutionReplaceKRSQuestionFlowMap`
只做链指针（`OrderAddQuestionFlowMap` 不搬节点内容），所以下一刀要查
**工厂写回路径**（`SolutionFactoryConstructSecoundNodeOrder` 里
`AimNode` 的落盘时机，与 `Solution_AddNode` 的取值来源）。


---

## 期 N+1：工厂从来没把节点写回问答流图（本轮已修）

### 症状

```
[ONE2] it=1 mi=ContextMaintainPut sz=144 dtsz=64 n=4   <- 解析出的节点是完整的
[AIM2] it=1 a=9 mi= sz=144 dtsz=0 n=0                  <- 从图槽读回的是空模板
[PDLS] tree node=9 mi=ContextMaintainPut i=0 it(0B) l0(0B) l1(0B)
```

`SolutionFactoryConstructSecoundNodeOrder` 一切看起来都在跑：`[C2ND] it=N read-ok`、
`[RFI]` 都有，但每个节点从图里读回来都是 144 字节的空壳
（`MapInformation` 空、`DomainTree` 0 子项）。

### 定位手法

1. **分别打印"解析产物"与"图槽读回"**。这是本节最关键的一步：
   `OneNode`（`ReadSolutionLanguageNodeOrder` 的输出）带完整参数树，
   `AimNode`（`ReadQuestionFlowMap` 的输出）是空壳。两者一对比，
   "构造逻辑错"还是"写回落空"立刻分开。
2. **回头看那个循环有没有"写"**。整段只有
   `ReadQuestionFlowMapFunction(...) -> 填充 -> ZeroElementFunction(AimNode)`，
   没有任何 `PutQuestionFlowMap`。没有写，才是根因。
3. **`SF_QuestionFlowMap` 的赋值方式也是线索**：
   `SetSolutionFactoryQuestionFlowMap` 用 `|=`，对一个空描述符根本不生效；
   可是工厂从来没报错——因为工厂并不真读图，它读的只是一块可分配地址上的
   空壳。**"某个字段恒为默认值"往往意味着没人真正使用它**。
   `|=` 只填"空子槽"，对空描述符本身无效；要接管得用 `&=`（搬移）
   或复制描述符（本轮试过 `&=` 会把引擎的图搬空，`inspire.start` 直接失败）。

### 根因

工厂构造的是**节点快照**，不是图里的槽位。快照填完就被
`ZeroElementFunction` 丢弃，图里始终是 `NewQuestionFlowMap` 建的空模板。
于是不论 `.lan` 声明什么，图永远是空的：PD 构造出空叶子，
`UIntSub`/`TwoIntSub` 这类裸取操作数的原语访问冲突，业务链一条也跑不起来。

### 修复

在 `SolutionFactoryConstructSecoundNodeOrder` 的每轮末尾加：
`PutQuestionFlowMap({Solution_AddNode[midI], AimNode}, SF_QuestionFlowMap)`。
**不能用 `OrderAddQuestionFlowMap`**——那个只维护链指针，不搬节点内容。

### 验证

```
[PWRT] a=2 back(mi=ServiceRequestNext sz=144 dtsz=48) aim(dtsz=48)
[PWRT] a=3 back(mi=ServiceOrderItem sz=144 dtsz=32) aim(dtsz=32)
```

写回后再读，图槽内容与快照一致。回归 `KBProbeE` / `KBValueProbe` /
`ParadigmSyllogismCaseQuery` 仍是 `register code=1`。

### 仍缺的一环（下一刀）

叶子两半仍为空，根因在 **`.lan` 解析器**而不是工厂：
`FstreamConstructSolutionInformationFunction` 用
`GetEleOrder(Range, 1) &= NewStream;` 写参数名——`&=` 只搬指针，
`NewStream` 随即被置空却在函数返回时析构，`Range[1].KeySpace` 就是悬空的。
同理 `LoginSolutionLanguageParameterDictionariesFunction` 用
`CopyElementFunction(Domain, 行首槽)` 把参数行浅绑到调用方的临时流上。

修这两处时要注意**排序**也依赖行内容：
`SortSolutionLanguageParameterDictionariesFunction` 只交换了 0..4 五个槽，
而一行有 `SLPD_OrderSize(7)` 个槽，`SLPD_Information(5)` 与
`SLPD_FirstAddress(6)` 从不跟着排序走。把它们一起改会导致
`CalcIntDiv` / `CalcIntAdd` 的 `.pi` 解析 AV，必须**逐项改、逐项验**。


---

## 期 N+2：`&=` 是"搬移"，不是"赋值"——四处描述符悬空的统一模式

### 症状

```
[LP2] mi=CalcIntEmpty dtN=2 dtsz=32 z0sz=0 z0k=1 z0a1sz=9 z0a1k=1   <- 解析产物好
[PB]  a=9 dtN=3 e0sz=0 e1sz=0                                       <- 写回图槽后内容全 0
[P0]  npN=2 np0sz=0 np0k=1 np1sz=0 np1k=0                            <- 工厂拿到的参数名空
[PDLS] unbound node=11 mi=UIntSub l0(0B) l1(0B) leafsz=0
```

结构（`Size`/`n 项数`/`KeySpace != nullptr`）都对，**只有内容长度是 0**。

### 根因：同一个模式重复了四次

`Element` 的 `&=` 与 `CopyElementFunction` 都只处理**描述符**
`{Size, KeySpace}`，不复制 `KeySpace` 指向的缓冲区。于是：

```cpp
GetEleOrder(Range, 1) &= NewStream;   // 接收方拿到指针
                                      // NewStream 被源置空、但仍持有那块缓冲
                                      // 函数返回时 NewStream 析构 -> 释放
                                      // Range[1].KeySpace 悬空
```

四处都踩了它，只是接收方不同：

| 位置 | 接收方 | 谁释放了它 |
|---|---|---|
| `FstreamConstructSolutionInformationFunction` | 叶子 `[1]`（参数名） | `NewStream` 析构 |
| 信息递归的追加路径 | 新序的元素 | `ReleaseElementFunction(Range)` 递归释放 |
| `PutQuestionFlowMap` | 图槽里的节点 | 调用方随后 `ZeroElementFunction(临时节点)` |
| `LoginSolutionLanguageParameterDictionaries` | 参数字典的行 | 调用方的临时流 |

### 修复口径

**凡是"把内容交给一个活得更久的对象"，都必须自己 new 一块拷过去。**
用不到 `DeepCopyElementFunction`（它对异构树会 AV），手写即可：

```cpp
Element& Dst = ...;
ZeroElementFunction(EmptyElement, Dst);
if (Src.KeySpace != nullptr && Src.Size > 0) {
    Dst.KeySpace = new char[Src.Size];
    Dst.Size = Src.Size;
    memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
}
```

### 定位手法（这次最好用的是"结构 vs 内容"分组打印）

一个探针同时打四个量，就能一眼分出"结构没了"和"内容没了"：

```
[LP2] dtN=2 dtsz=32 z0sz=0 z0k=1 z0a1sz=9 z0a1k=1
      ^序项数 ^序字节 ^元素Size ^元素KeySpace ^leaf[1].Size ^leaf[1].KeySpace
```

`z0a1sz=9 && z0a1k=1` = 名字在；`z0a1sz=0 && z0a1k=1` = 描述符在、缓冲已空；
`z0a1k=0` = 描述符都没了。这三种状态对应的根因完全不同，混着看就会瞎改。

### 验证

修复后解析器产出 `z0a1sz=9 z0a1k=1`（此前恒 0），`register` 仍 `code=1`，
`KBProbeE` / `ParadigmSyllogismCaseQuery` 回归通过。

### 仍未打通的一环

`SolutionFactoryConstructRealityInformationFunction` 把 `AimNode.DomainTree`
搬进 `ParaOrder` 时同样用 `|=`（浅绑），递归里对 `Domain_ZeroElement` 的
`ZeroElementFunction` 会顺着共享链把名字清掉（`[P0] np1sz=0`）。
按上面的口径改成深拷即可，但**必须单独一轮改+验**：与排序、字典行持有
一起改会让 `CalcIntDiv` / `CalcIntAdd` 的 `.pi` 解析直接 AV。


---

## 期 N+3：`Size != 0` 判“有没有参数” + 参数树浅绑

### 症状

```
[DT1] nodeN=9 dtOrd=1 dtN=0 dtsz=0     <- 节点有 9 个子槽，但 DomainTree 是零项的序
[D9]  leafsz=0 a0sz=0 a0k=0 a1sz=0 a1k=0
```

### 根因一：同一个 `Size` 陷阱第三次出现

`RecursionQuestionNodeConstructMapDomainPollingDrivenFunction` 用
`if (GetEleOrder(Domain, QuestionTreeNode).Size != 0)` 判断“有没有参数树”。
叶子对偶自身的 `Size` 恒为 0，**所以参数树是单个叶子的节点直接走空叶子分支**，
一个域元素都不构造。工厂侧此前是同一个错，本轮一起改成
`GetEleOrderSize(...) > 0`（有子项才是序）。

**统计口径**：这个坑在本项目已出现三次（工厂分流、`CopyTreeOwning` 的序判定、
PD 的循环门）。以后凡是见到 `Size == 0` / `Size != 0` 参与“有没有内容”的
判定，一律先怀疑它。

### 根因二：`ParaOrder` 与节点共用 DomainTree 缓冲

工厂把 `AimNode.DomainTree` 用 `|=` 绑进 `ParaOrder`（浅绑），递归里对
`Domain_ZeroElement` 的 `ZeroElementFunction` 顺着这条共享缓冲把参数名清空。
改用 `CopyTreeOwning` 让 `ParaOrder` 自己持有。

`CopyTreeOwning` 必须显式区分三类节点，**不能**只看 `ElementOrderSetTest`
（它只是 `Size % sizeof(Element) == 0`，叶子也满足）：

```
有子项              -> 序，逐项递归
无子项 + Size == 0  -> 叶子对偶，递归拷它的两个槽（逐字节拷 Size 一个字节都拷不到）
无子项 + Size > 0   -> 裸缓冲元素，逐字节拷
```

### 定位手法

在 PD 拿到节点的那一刻打
`nodeN`（节点槽数）/ `dtOrd` / `dtN` / `dtsz` 四个量，就能分清是
“节点根本没带参数树”还是“带了但是空的”。只打 `DomainTree` 的字节数不够——
`NodeConstructMapPollingDrivenFunction` 把节点**本身**当成 `Domain[0]` 往下传，
`dtN=0` 而 `nodeN=9` 就是“挂在节点上、但是空的”。

### 验证

`register` 对 `KBProbeE` / `KBValueProbe` / `ParadigmSyllogismCaseQuery`
均 `code=1`。

### 仍未打通

`ContextMaintainSelfTest` 仍然 `post ok=False`，叶子两半依旧空。
下一刀应确认 `DomainTree` 在**写回图槽前**是否已经带叶子内容：
print 时机要放在 `SolutionFactoryConstructRealityInformationFunction` 内部
（`Recursion...` 调完立刻读 `Range`），而不是在 `SolutionFactoryConstructSecoundNodeOrder`
的循环末尾。


---

## 期 N+4：`Size = 0` 不是"空"——三种 Element 形态必须分开判

### 症状

```
[CI]  srcsz=32 srcks=1 N=2 s0sz=0 s0k=1 s1sz=0 s1k=1   <- 源叶子内容齐全
[BN]  npN=2 npks=1 leaf=1 n0sz=0 n0k=0 n1sz=0 n1k=0    <- 拷完两个槽都没了
[RR]  dtN=1 leafsz=0 a0sz=0 a0k=0 a1sz=0 a1k=0         <- 递归产出同样空
```

拷贝函数一看就"跑过了"，但目标叶子永远是空的。

### 根因：`UIntNewElementOrderFunction` 把 Size 设成实体长度

```cpp
Range.Size = sizeof(Element) * GetUIntElement(Domain);   // N=2 -> 32
```

叶子对偶的实体就是那两个槽。所以在叶子分支末尾写 `Dst.Size = 0`，
等于把刚建好的两个槽整体作废，得到一个**非法描述符**：
`Size == 0 && 子项数 == 0 && KeySpace != nullptr`。
下游 `GetEleOrderSize` 得 0，`GetEleOrder(Dst, i)` 直接越过缓冲读野槽。

这个非法描述符还会回灌给拷贝函数本身（第二次进入时
`srcsz=0 srcks=1 N=0`），所以叶子分支必须把它当空处理，**不能**去索引两个
根本没分配的槽。

### 判据表（Element 只有三种形态）

| 条件 | 形态 | 处理 |
|---|---|---|
| `Size != 0 && 子项数 > 0` | 序 | 逐项递归 |
| `Size != 0 && 子项数 == 0` 或裸缓冲 | 值元素（UInt/SuperIndex/流） | `new char[Size]` + memcpy |
| `Size == 0` 且**曾按叶子建过**（`Size == sizeof(Element)*N`） | 叶子对偶 | 递归两槽，**不要改 Size** |
| `Size == 0 && 子项数 == 0 && KeySpace != nullptr` | **非法** | 当空处理 |

**不要用 `ElementOrderSetTest` 判序**：它就是
`Size % sizeof(Element) == 0`，`Size == 0` 恒真，叶子会被判成"零项的序"。

**也不要"顺手把 Size 清零让它看起来像叶子"**：叶子对的 Size 承载的是
"两个槽的实体长度"，清零即毁。字面上的 `Size == 0` 只发生在**尚未重建**
的旧式描述符上。

### 定位手法

在拷贝函数**入口**打印 `srcsz / srcks / N / s0sz / s0k / s1sz / s1k`
七元组，同时在调用方递归返回后打印同样七元组。两组一对比立刻分清：

- 入口就 `N=0` → 源是非法描述符（前一轮被清零过）
- 入口正常、返回变空 → 拷贝里某一步把它清了

### 验证

`register` 对 `KBProbeE` / `KBValueProbe` / `ParadigmSyllogismCaseQuery`
均 `code=1`。

### 仍未打通

`ContextMaintainSelfTest` 仍 `post ok=False`，业务叶子两半仍空。
下一步要在**写回图槽之前**确认 `DomainTree` 已带内容——打印点必须放在
`SolutionFactoryConstructRealityInformationFunction` 内部、递归调用刚返回处，
放 `ConstructSecoundNodeOrder` 的循环末尾已经太晚（那里读的是图槽）。


---

## 期 N+5：叶子对偶判据、半个序残骸、`|=` 静默不生效（工厂最终打通）

### 三个症状（都在同一个函数里）

```
[BR]  N=3 ks=1 null=0 leaf=1 ord=1        <- 3 项的参数树被当成叶子对偶
[PO]  rgN=0 rgsz=0 rgks=1                 <- 递归产出"有 KeySpace 但 0 项"
[RC]  midI=0 npN=0 npks=0                 <- 进递归时参数树已经空了
```

### 根因一：叶子对偶判据写成"首项为空"，条件太松

```
( a b c )  ->  解析成 { 空, a, b, c }   // 第 0 槽是解析器塞的占位空元素
```

所以"首项为空"对**任何**参数树都成立。判据必须写成**恰好两项且第二项非空**：

```cpp
if (NodeParameterN == 2 && ElementOrderSetTest(...)) {
    IsLeafPair = NullElementSetTest(GetEleOrder(NP, 0), NullElementSet) &&
                 !NullElementSetTest(GetEleOrder(NP, 1), NullElementSet);
}
```

写错的后果很隐蔽：多参数节点只解析第一项，其余参数**静默丢弃**，整条链
看起来"跑过了"但域是空的。

### 根因二：真空叶子被造成"半个序"

```cpp
NewOrderedPairFunction(EmptyElement, Range);   // Size = 32, 2 个空槽
Range.Size = 0;                                // 变成 {0, KeySpace非空, 子项0}
```

这个形态 **`Size == 0 && 子项数 == 0 && KeySpace != nullptr` 是非法描述符**：
上层看到 `KeySpace 非空` 就当有内容，`GetEleOrderSize` 却得 0。
真空中空叶子只能是 `{Size=0, KeySpace=nullptr}`——直接用
`ZeroElementFunction(EmptyElement, Range)`。

**排查口诀**：`rgN=0` 而 `rgks=1` 就是这条。

### 根因三：`|=` 只在子槽为空时生效

```cpp
GetEleOrder(Domain, Domain_NodeParameter) |= GetEleOrder(Copy, midI);
```

`Domain_NodeParameter` 上一轮结束时留着非空描述符，这句就**静默 no-op**，
递归拿到空元素，整个序逐项产出空。必须先
`ZeroElementFunction(EmptyElement, ...)` 再赋值。

同一模式还出现在 `NodeParameterCopy |= 源序`——浅绑回节点，递归里清
`Domain_ZeroElement` 会顺着共享缓冲把参数名抹掉。同样换成 `CopyTreeOwning`。

### 定位手法（这次一次到位）

在递归**入口**打 `N / KeySpace非空 / NullElement / IsLeafPair / IsOrderSet`
五元组，再在**外层调用返回后**打产物 `N / Size / KeySpace非空`。入口正常、
返回为 0 ⇒ 函数内部丢的；入口五元组里 `leaf=1` 但 `N=3` ⇒ 判据错。

### 验证

```
[PO] rgN=2 rgsz=32 / rgN=3 rgsz=48    （此前恒 rgN=0）
register ContextMaintainSelfTest  -> code=1
post     ContextMaintainSelfTest  -> code=1   （此前恒 ok=False）
register KBProbeE / KBValueProbe / ParadigmSyllogismCaseQuery -> code=1
```

### 剩余

叶子的第二半（语境键）仍未绑上，`[PDLS] l0(0B) l1(0B)` 依旧；下一步该看
`[PDG]`（PD 实际取到的 `{语境, 名字}` 与返回值）。注意
`NodeConstructMapPollingDrivenFunction` 是把**节点本身**当 `Domain[0]`
往下传的，所以 `[PDLS]` 读的是节点的 `DomainTree` 元信息，不等于 PD 执行域。

---

## 期 N+6：真正的根因是"字典按页步长编址"，不是叶子判据

### 症状

`[PDLS] unbound-leaf l0(0B) l1(0B)` 铺满日志、`post` 恒 `ok=False`、
daemon 在 `task.post` 里 AV。修好叶子判据后症状不变，说明判据不是根因。

### 定位手法（本轮真正有效的做法）

**不要再靠 daemon 日志试错**。建一个**独立探针工程**：直接链接
`x64/Release/*.lib`（`E_S_M.lib Language.lib I_O.lib Math.lib`），
用 `cl /EHsc /std:c++17 /MD /I <repo>` 编译，单独跑元素形态实验。
元素形态（`Size`/`KeySpace`/子项数/两槽内容）全部可以离线确证，
一轮秒级，不用起内核、不用等 20s 的 step 超时。

第二个关键动作：**给 SEH 翻译器和 terminate 处理加符号化栈**。
`_set_se_translator` 里打印 `code/addr/tid` + `SymFromAddr` 栈，
`SvcTerminateThunk` 里打印 `std::current_exception()->what()` + 栈。
没有这一步，`std::terminate` 只是一行字，什么也定位不了。

### 根因（三个独立缺陷，全部是"把页步长当行偏移"）

1. **`CopyTreeOwning` 用 `GetEleOrderSize` 判叶子**。叶子对偶 `Size == 0`，
   `GetEleOrderSize` 恒为 0，`if (N < 2) return;` 把**每个**叶子丢空。
   正确判据只有一条：`Size == 0 && KeySpace != nullptr`；
   槽数恒为 2，**不能**从 `Size` 推。
2. **工厂分类器写死 `NodeParameterN == 2`**。叶子 `N` 恒为 0，这条永远不成立，
   每个参数叶都掉进"普通参数序"分支被递归成空壳。
3. **参数/语境字典的每个访问器都算错行地址**：
   `GetEleOrder(Page, (Address % PageSize) * OrderSize + Slot)` 是"从页里取第几个槽"，
   而行起点是 `GetEleOrder(Page, (Address % PageSize) * OrderSize)`，
   再由 `GetEleOrder(Row, Slot)` 取槽。旧写法让除第一行外每一行都偏移
   `(Address % PageSize) * (OrderSize - 1)`。

### 连带修掉的（同源错误）

- **名字写入覆盖整行**：`CopyElementFunction(Domain, Row)` 把参数名流直接拷到
  **行**上，整行被换成 `{Size = 名字长度, KeySpace = 名字缓冲}`，
  行内所有槽全丢。指纹：`[CPD] row0 sz=4 n=0 namesz=0`。
  必须写到 `GetEleOrder(Row, SLPD_ParameterName)`。
- **页数组没预建**：`Login...` 的扩容判据是
  `Address / PageSize == GetEleOrderSize(SLPD_Order)`，页数组为空时
  `GetEleOrderSize` 恒 0，只有 `Address == 0` 能扩出页。
  与 `NewSolutionLanguageNodeOrderFunction` 一样"先建 2 页"即可。
- **排序只交换 5 个槽**（`SLPD_OrderSize = 7`），尾部两槽留在别的参数名下。
- **`ParaPair` / `Information` 等临时槽被复用却不先清空**，
  `|=` 只在空槽上才真的赋值，于是读到上一轮残留。
- **`DeepCopyElement` 的序分支只看 `Size % sizeof(Element) == 0`**，
  流型名字缓冲/裸指针会被继续下钻，递归六层后 AV。
  递归前逐子项判"可读"（`BsReadable` / `SafeIsHeapBlockStart`）。

### 修复判据（可直接照抄）

```cpp
// 叶子对偶的唯一判据
static constexpr unsigned int LeafPairSlots = 2;
static bool IsLeafPairElement(Element& E) {
    return E.Size == 0 && E.KeySpace != nullptr;
}
// 建槽后必须把 Size 压回 0，否则得到 {Size=32, KS=两槽} 的"普通序"
Dst.Size = 0;
```

### 验证

```
register KBProbeE / KBValueProbe / ParadigmSyllogismCaseQuery
        CalculatorStart / ContextMaintainSelfTest   -> 全部 code=1
post     CalculatorStart / ContextMaintainSelfTest   -> 全部 code=1
[PDLS] / [PDL] unbound-leaf                          -> 0 条（此前铺满日志）
[CPD] src pages=2 row0 sz=112 n=7 namesz=4 typesz=4 ctxsz=4   （此前 sz=4 n=0）
[LF]  l1=LoopSem / l1=SemRel                          （叶子第二半真的绑上了）
```

### 教训

**"改一处、跑一次 daemon、看日志"在深链路里几乎必然失败**——
一次 daemon 往返 20~60s，链路有 6 层，且每层都可能把错误伪装成"空"。
正确顺序是：① 独立探针把**元素形态**这一层彻底钉死；
② 给崩溃点加符号化栈；③ 再进 daemon 只验证**行为**。
本轮前四轮都在①之前就开始改 daemon，全部打回。

---

## 内核启动期"随机降级为 host dispatch"：先量成功率，再找写者

### 症状

- `service engine prepare failed; host dispatch only`，**8 次冷启动里 7 次**。
- 之后所有依赖 `KbDomainP` 的操作静默走"未就绪"分支：
  `sandbox.dbg.case` 回 ok 但什么也没做，`[REG]`/`[RT]`/`[BKC]` 一条日志都不出。
- 极易误判成"探针没插对/代码没执行"。

### 定位手法（按顺序，每步都能独立否决一种假设）

1. **先量成功率**，别信单次运行：
   `for i in $(seq 1 12); do timeout 6 ./Service_Base.exe --daemon --sandbox >/dev/null 2>&1; grep -aq "\[PREP\] s11" daemon_err.log && echo OK || echo BAD; done`
   偶发 = 有写者，不是逻辑错。
2. **daemon 的 stderr 被重定向**：`--daemon` 会把 stderr 接到
   `daemon_err.log`，**控制台看不到 fprintf**。所有 `[PREP]/[BEPDlg]/[BRo]`
   都在那个文件里，`probe.out` 只有 stdout。
3. **`SvcDiagF` 在沙盒里恒静音**：沙盒 spawner 主动删 `QA_DIAG`。
   用 `SvcDiagF` 写的读数为 0/无输出，**不能**当作"代码没执行"。
   判断"这段到底跑没跑"必须用常开 `fprintf(stderr, ...)`。
4. **只读哨兵抓写者**：在已知良好的时刻把缓冲设为只读，
   下一次写入立刻 AV，`[GV]` 栈帧就是唯一直接证据：
   ```cpp
   VirtualProtect(Ord.KeySpace, Ord.Size, PAGE_READONLY, &OldProt);
   ```
   注意 `VirtualProtect` 按 **4KB 页**生效，同页邻居也会被保护，
   `av` 地址离目标几百字节时那是误伤，不是越界。
5. **map 反查要按 `0001:偏移` 的真值算**：`Address` 列是
   `段:偏移` + 完整地址，`段号` 要先换成段 RVA；
   否则整片 `ServiceEngine.cpp` 会显示成同一个符号。

### 根因（本轮的三个，全部已修）

1. **字典写者按两种口径算页号和槽号**：
   `page = Address / PageSize` 但 `slot = (Address % PageSize) * OrderSize + 域`。
   `OrderSize != 1` 时两者对不上，`GetEleOrder` 又没有边界检查，
   于是 `CopyElementFunction` 变成**堆溢出写**，把邻居的 48 字节页表踩成
   `Size=3/4`。修法：页号、槽号必须同源（`page = N/(PageSize*OrderSize)`，
   `slot = (N%(PageSize*OrderSize))*OrderSize`），并在写前同时校验
   页号 < 页数、槽号 < 页槽数。
2. **`DeepCopyElement` 把字节载体当 Element 树拆**：
   `DictMap` 是 6 个 `sizeof(Map)=24` 的 Map 结构，整体 `Size=96` 恰好也是
   `6*16`，于是"6 个元素、每槽 24 字节"看起来合法，递归下去把 Map 的
   三根指针当 `{Size,KeySpace}` 解引用。修法：`Size % sizeof(Element) != 0`
   直接字节拷贝；`KeySpace==nullptr && Size!=0` 保形不拆；
   递归前用 POD SEH 载体探一次首尾字节可读性。
3. **一批 `try/catch` 在接访问违例**：`try/catch(...)` 接不到
   `0xC0000005`。凡是"访问历史字典槽位"的函数（`Login` / `Sort` /
   BSDM 两个写者 / `SandboxFinChkLog` / `ServiceInspectQFlow`）都要
   **独立 `noinline` + `__try` 壳**，语义是"失败只损失这一项"。
   `__try` 不能与 C++ 对象展开同帧 → 逻辑放内层 `noinline` 函数，壳只做调用。

### 验证

```
冷启动到达 [PREP] s11：1/8  ->  16/16
service engine prepare: 1                （此前 prepare failed）
sandbox.step: ok=True，泵跑满 512 轮，[ASQ] R=511 出现（此前 crumb 停在 62）
flow: tractable=4 untractable=1 pending=1，每轮 15~24s（此前 0.2s 空转）
```

### 教训

**"偶发失败"必须先当成写者问题，而不是当成"这段没跑"。**
本轮前几轮反复在"探针没输出"上做推断，而真正原因是
① stderr 被重定向到文件 ② `SvcDiagF` 被沙盒静音。
先把日志通道确认成"常开且能看见"，再谈代码执行没执行。

---

## 参数字典的行怎么寻址：页里是"槽"还是"行"

### 症状

同一份 `.pi`（8 行参数），读回时只有第 0 行和第 7 行有名字，其余全是空；
`[CVM] seed` 只播 1 个常量，而 `.pi` 里 Common 常量有 5 个。
换成 25 行的 `.pi` 又"看起来正常"（因为它前 7 行恰好覆盖到），极易误判成
"这份 .pi 没被解析"。

### 定位手法

1. **dump 页的真实布局**，不要靠数推算：
   打印 `Page.Size`、`GetEleOrderSize(Page)`、以及前 N 个页元素的
   `{KeySpace, Size, 名字}`。实测 `pg0n=112 pgsz=未打印`、`r0 sz=112 nm="ACM"`、
   `r7 sz=112 nm="BCR"`、`r14 nm="BKDom"`、`r21 nm="BSDM"`。
2. **用等差关系判定布局**：`0,7,14,21` 步长 7 = `SLPD_OrderSize`
   → 行首槽号 = `行号 * 7`，即**页是扁平槽数组**，一页
   `PageSize * SLPD_OrderSize` 个槽，行本身是其中连续 7 槽。
3. **反过来核对写者**：`CTXALLOC` 里就是
   `Row = GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PDPageSize);`
   `Off = (midI % PDPageSize) * SLPD_OrderSize;`
   —— 写者一直是扁平口径。读侧与它不一致就是错的。

### 根因

读侧写成了 `GetEleOrder(Page, N % PageSize)`（把行号当页元素下标），
而写侧是 `GetEleOrder(Page, (N % PageSize) * OrderSize)`。
`OrderSize=7` 时两者只在 `N ∈ {0, 7}` 重合 —— 正好解释了
"只有第 0 行和第 7 行有内容"。

### 修复

所有行查找统一为：

```cpp
Element& Page = GetEleOrder(OrderE, I / Page);
if (GetEleOrderSize(Page) <= (I % Page) * SLPD_OrderSize) return false;
Element& Row  = GetEleOrder(Page, (I % Page) * SLPD_OrderSize);
```

涉及 5 处（`SeedRowLocate` / `HasKey` / `ReadCommonRowProbeCall` /
播种循环 / `CollectSandboxLoginKeys`），边界判断也要同步改成 `* SLPD_OrderSize`。
`SeedRowLocate` 这类文件作用域 helper 里没有 `using namespace
SolutionLanguageParameterDictionaries_Struct;`，要自己补。

### 验证

```
[CVR] I=0 ACM / I=1 BCR / I=2 BKDom / I=3 BSDM
      I=4 DbgRoutes / I=5 DictBuilt / I=6 Engine / I=7 Produced
[CVM] enter end=8 page=16 addn=5      （此前 addn=1）
[CVM] seed i=1 / i=2 / i=4            （i=4 就是 DbgRoutes）
```

### 教训

**"看起来已经正常"的行号，往往是算错后偶然对齐的那几个。**
`N=0` 永远对齐、`N=OrderSize` 也可能对齐，于是小样本（前两行）读数会骗人。
判定布局必须用**步长等差关系**，而不是"第 0 行能不能读到"。

---

## 语境名与参数名是两层，不能混成一个键

### 症状

`[RT] valid=0` 长期不变。分别按三种名字探测语境项，得到
`named=4096 ctx=0 param=0`（或 `raw=4096 named=0 param=0`），
即"项建好了，但有一端按另一个名字去找，找不到"。

### 定位手法

1. **同一时刻三路探针**（必须是三个**不同**字面量，否则是在自己跟自己比）：
   ```cpp
   HR = ProbeKey("DbgRoutes", ...);     // 参数名
   HC = ProbeKey("DbgRoutes#0", ...);   // Unlimited 改名后的语境项
   HN = ProbeKey("DbgRoutesCtx", ...);  // .pi 语境列写的名字
   ```
2. **看 `[CTXALLOC]`**：`.pi` 里语境列写 `Unlimited` 的行会被改名为
   `<参数名>#0`；写具名语境的行不会被改名。
3. **看 `[BND]`**：绑定路径是拿 `NodeParameter[1]`（参数名）去
   **语境字典** `Select`。`hit=UINT_MAX` 说明这个名字在语境字典里不存在。

### 根因（两个，都踩过）

1. 把写入键从参数名改成了语境名（`DbgRoutesCtx`），而 `.lan` 按参数名引用，
   `param=0` —— 项建好了没人能读。
2. `.pi` 语境列写了一个**代码里从未注册**的名字（`DbgRoutesCtx`），
   该名字只出现在 `.pi` 里。语境字典查不到 → 绑定拿不到语境 SI → 整个参数为空。

**两层职责**：语境（`ContextInformation` 列）决定"去哪个语境找"，
参数名（第二列）决定"在那个语境里取哪一项"。两者不能collapse成一个字符串。

### 修复

- 写入键 = **参数名**（脚本按键名取项）。
- `.pi` 的语境列要么写 `Unlimited`（走改名，得到 `<名>#0`），
  要么写一个**确实会被注册**的具名语境；不能凭空写一个。

### 验证

`[KEYX] slot=1 raw=4096 ctx=4096 named=0 param=0`（写入走语境项）
之后改为参数名口径，两端同一个键。

### 教训

**"4096 有值"不等于"脚本能读到"。** 语境项的存在、语境名、参数名是三个
独立的字符串，任何一个不一致都表现为"表是空的"，而日志上看到的是有值。
探针必须三个名字同时打，并且用三个**不同**的字面量。

---

## 语境字典：二分查找 + 只追加 = 全量假阴性

### 症状

绑定路径上**每一个**参数都拿到 `hit=UINT_MAX`（`BSDM`/`BCR`/`Engine`/`BKDom`
/`Produced` 一视同仁），而同一批项按 `{ContextSI=0xFF00, 名字}` 读 EES
却能命中 4096。表象像"名字对不上"，改名字只会换一个不命中。

### 定位手法

1. **打三路对照**（必须是三个不同字面量）：参数名 / `<名>#0` / 语境列名。
   三者只要有一个是 0，就是"写在一处、读在另一处"。
2. **在 Select 入口打 `End` 与字典地址**：
   ```
   [SEL] dks=0x...BCA0 dsz=32 ps=16 end=0/1/2/3...
   ```
   `end` 一路涨说明字典本身在长；若绑定侧 `cden` 是另一个小数字，
   就说明**读的是另一个实例**，不是"名字不对"。
3. **在 Login 出口打键名与字典地址**：
   ```
   [CTXLOG] end=0 key="ACM" sz=4 dks=0x...C60
   ```
   与 `[SEL] dks` 对比地址是否一致。

### 根因（两层，都会表现为"表是空的"）

1. **`LoginSolutionLanguageContextDictionariesFunction` 只追加、从不排序**，
   而 `SelectSolutionLanguageContextDictionariesFunction` 是**二分查找**。
   于是除第 0 条外全部查不到。修法：`Login` 尾部补
   `SortSolutionLanguageContextDictionariesFunction(EmptyElement, Range);`
   （该排序函数早已存在，只是没人调用；`SLCD_OrderSize = 2`，
   交换 `Information` + `SuperIndex` 两槽就是整行，逻辑是完整的）。
2. **两个字典实例**：`Login` 填的是编译期 SLM 的 `SL_MPContext`
   （`dks` 一路涨到 25 条），而绑定域读的是
   `SolutionFactory` 自己那份 `SF_ContextDictionaries`
   （`NewSolutionFactoryFunction` 建的空字典，被
   `SolutionFactoryCopyParameterInformationFunction` 拷过一次，
   `cden=2`）。**Copy 的时机早于 Login 填满**，于是拷到的是半成品。

### 验证

```
[SEL]   end=0..24  dks=0x28E82D70C60     ← Login 填满 25 条
[BND]   cden=2     cdks=0x28E82D733A0    ← 绑定读的是另一个地址
```

### 教训

**"查不到"要先分清是`键不对`还是`字典不对`。**
只打键名会一直误导到"改名字"上去；把**字典地址 + End** 一起打出来，
一次就能看出是两个实例。本轮前两次改名字（参数名↔语境名）都是在
错误的层面上打转。

## 修正：语境字典"查不到"的真实原因是**两边字节形态不同**

上文"两个实例""只追加不排序"两条都是**真实缺陷**，但它们都不是
`hit=UINT_MAX` 的主要原因。把两边的字节打出来就一眼看清：

```
[CTXLOG] Login 写入时  key="ACM" sz=4        ← 裸流 "ACM\0"
[SELLH]  Select 读取时 [0:sz=32 b=0300]      ← 2 个 Element
                                             （Type=3 String + 长度）
```

`sz=32` = 2×`sizeof(Element)`，首字节 `03 00` / `04 00` 是
**TypedPackage 头**（`Type=3` 表示 String）。而查找键是
`StringToStreamFunction` 产出的**裸字节**（`sz=4`）。

**一边是 TypedPackage 包装、一边是裸流，`ElementEqualFunction` 永远不等。**

### 定位手法（这次真正奏效的一步）

不要只打"名字"，要打**每条的 Size 与前两个字节**：

```cpp
for (hi_ = 0; hi_ < End && hi_ < 4; hi_++) {
    Element& Hr_ = GetEleOrder(GetEleOrder(手取页, hi_/PageSize),
                               (hi_%PageSize)*SLCD_OrderSize + SLCD_Information);
    fprintf(stderr, " [%u:sz=%u b=%02X%02X]", hi_, Hr_.Size,
            Hr_.Size>0 ? (unsigned char)Hr_.KeySpace[0] : 0,
            Hr_.Size>1 ? (unsigned char)Hr_.KeySpace[1] : 0);
}
```

判断口径：
- `sz` 等于"名字长度"→ 裸流
- `sz` 等于 `2*n` 且首字节是 `03 00`（或 `04 00` 等小类型码）→ TypedPackage

### 教训

**"键不匹配"要先看两边的 `Size`，不要先看名字对不对。**
`sz=4` 对 `sz=32` 是"形态不同"，`"ACM"` 对 `"ACM#0"` 才是"名字不同"。
本轮前三次改名字（参数名↔语境名↔.pi 语境列）全部无效，
因为没有一次把 `Size` 打出来——而它一打出来，答案立刻就明确了。

### 另外两个顺带确认的坑

1. `SLCD_End = 2`（不是 1，1 是 `PageSize`）。探针里写
   `GetEleOrder(Param, 1)` 取到的是 `PageSize=16`，会让人误读成
   `End=2`；这类"槽位常量凭印象写"的读数会直接把人带偏。
2. `ReleaseSolutionLanguageContextDictionariesFunction` 里
   `End = ... SLCD_PageSize` 是**抄写错误**（应为 `SLCD_End`），
   释放时会少放/多放，属同类隐患。

## 定案：`Select` 少了一层"行"，与"字节形态"是同一件事的两面

上文"TypedPackage vs 裸流"的描述是对的，但**根因更准确的说法是层数错**：

```
Login  写：页 → 行((End%PageSize)*SLCD_OrderSize) → 信息槽(SLCD_Information)   ← 三层
Select 读：页 → ((Address%PageSize)*SLCD_OrderSize + SLCD_Information)          ← 两层
```

`Select` 把"行首槽"和"信息槽"**加在了同一层**，于是它拿来比较的
是**整行**（`Size = 2*16 = 32`，首字节是该行第 0 槽的 `Size`，即名字长度
`03 00` / `04 00`），而查找键是裸名字流（`"ACM"`，`Size=4`）。

**"一边 32 字节一边 4 字节"不是编码差异，是差了一层取址。**
修好后 `Size` 自然一致，不需要任何格式转换。

### 定位手法（这次真正一击命中的三条读数）

```
[W1] 写入时   end=0  sz=4   b=41434D      ← "ACM"，裸流
[W3] 目标页   page=0 pgsz=512 n=32 e0sz=32 b=03
[W2] 拷贝后   end=25 [0:sz=32 b=0300]
```

`e0sz=32 b=03` 是关键：目标页第 0 个元素 **Size=32**、首字节 **03**。
它已经不是"名字"，而是"一行"。再回头看 `Login` 的取址是三层、
`Select` 是两层，问题立刻定位。

### 验证

修好后跑 `[SELM]`，`end=25` 上的 miss 全部是**别的方案的参数名**
（`Zero`/`WriteBusy`/`TrueVal` 属 `ServiceInspireLoop`），
而 `BCR`/`BKDom`/`BSDM` 等本方案的名字不再 miss。

### 教训

**同一个结构在两个函数里被按不同层数取值，是最难发现也最容易修的一类错。**
症状会伪装成"编码不一致""名字对不上""字典是空的"三种假象，
因为它们都表现为"比较不相等"。
判据：**把两边的 `Size` 打出来，再数一遍各自的 `GetEleOrder` 嵌套层数**，
层数不一致就是它。

---

## 另一处已确认但尚未修：`Release...ContextDictionaries` 的抄写错误

```cpp
unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));
```

`End` 取了 `SLCD_PageSize`（=0），应为 `SLCD_End`（=2）。
释放时会按错误的条数遍历。属独立隐患，与上面的主链路无耦合。

---

## 捕获链恒为空：空 Engine 通过了门控，扫描在第一次解引用就 AV

### 症状

- `[CATCH] anyhit=0 rks=null gen=2`，`[RTD] routes n=0`，`[RT] valid=0`
- **`[SCN] pend=` / `[SCN] untra=` 一条都不出** —— 两条扫描链上一个节点都没被看到
- 往 `DbgCatchScanCore` 里加的探针**一条都不打印**，而它外层的
  `[CATCH] reached` 有输出
- 极易误判成"链真的是空的"或"探针插错位置"

### 定位手法

1. **给 SEH 壳补异常码**。`__except (EXCEPTION_EXECUTE_HANDLER)` 里原本
   只做清理、不打日志，于是"扫描抛了异常"和"扫描正常但没结果"在日志上
   完全同形：
   ```cpp
   __except (EXCEPTION_EXECUTE_HANDLER) {
       fprintf(stderr, "[SCANE] scan-av code=0x%08X\n", (unsigned)GetExceptionCode());
       ...
   }
   ```
   实测立刻得到 `[SCANE] scan-av code=0xC0000005` ×2，一锤定音。
2. **内层探针不打印而外层有输出 ⇒ 内层在第一个语句前就崩了**，
   而不是"位置插错"。往下排 `DbgCatchScanCore` 的前几条语句即可。

### 根因

```cpp
if (GetEleOrderSize(Domain) < 2 ||
    !KRSPollingDrivenZeroTest(GetEleOrder(Domain, 0), KRSPollingDrivenZero))
    // 早退
```

而 `KRSPollingDrivenZeroTest` 的实现是：

```cpp
return ElementOrderSetTest(Ele, ElementOrderSet);   // 即 Size % sizeof(Element) == 0
```

**`Size == 0` 也是 0 的倍数**，所以空元素（`KeySpace == nullptr`）
被判定为"合法引擎"放行。紧接着
`GetEleOrder(Engine, KRSPDZ_QuestionMap)` 就是 `nullptr + 偏移`，
整段扫描被 SEH 接住，`Ok=false`，返回空表。

### 修复

门控必须同时看**缓冲是否真的存在**：

```cpp
if (GetEleOrderSize(Domain) < 2 ||
    GetEleOrder(Domain, 0).KeySpace == nullptr ||
    !KRSPollingDrivenZeroTest(GetEleOrder(Domain, 0), KRSPollingDrivenZero))
```

### 验证

`[CATCH] bad-domain domsz=2 eng-ok=1` —— 现在诚实早退，
不再"进得去、崩在里面"。图状态不变（`tractable=4 untractable=1 pending=1`），
`布防+登记+投递 ok=True`。

### 教训

**"判据函数返回真"不等于"对象可用"。**
`*SetTest` 一类函数在本项目里普遍只做尺寸取模判断，空元素（Size=0）
一律通过。凡是在 `*Test` 之后立刻 `GetEleOrder(...)` 取子项的地方，
都要自己补一次 `KeySpace != nullptr`。

**另一个反复咬人的点：`__except` 里不打异常码。**
凡是 `__try/__except` 壳，`__except` 分支至少打一行
`GetExceptionCode()`；否则"被吞掉的崩溃"和"正常无结果"没法区分。
本轮之前已经因此误判过好几回。

---

## 参数字典的行号有两套坐标系：`.pi` 文件顺序 ≠ 字典字母序

### 症状

`.lan` 节点 `( Engine DbgRoutes )` 的两个参数**都绑成空元素**，
但参数名本身是对的（`[BT] names=Engine,DbgRoutes`）。
下游表现为 `[CATCH] bad-domain engsz=<垃圾> engks=nullptr`、
`[RTD] routes n=0`、`[CATCH] anyhit=0`。

`[CATCH] bad-domain` 里 `domsz=2`（槽数对）、`engks=nullptr`、
两个槽 `Size` 是**同一个垃圾值** —— 这是"两个槽都没被写过"的形态，
不是"写了空值"。

### 定位手法

1. **先把"名字"和"值"分开验**。`[BT]` 打参数树逐槽的 `Size/KeySpace`
   与名字；名字全对说明 `.lan` 解析没问题，问题在"名字 → 行"的换算。
2. **按行号逐行回读字典**（这步是决定性的）：
   ```cpp
   for (RX = 0; RX < 12u; RX++)
       if (ReadParamName(PD, RX, NmX)) fprintf(stderr, "[PDX] row=%u name=%s\n", ...);
   ```
   实测输出：`row=0 ACM / row=1 BCR / row=2 BKDom / row=3 BSDM / row=4 Engine`。
   而 `DbgInspireLoop.pi` 的文件顺序是 `Engine=0`。**两套坐标系完全错位。**
3. **打绑定侧实际用的行号**（`[CK] param=<行号> key="<键>"`），
   与 `[PDX]` 对照即可确认"拿 0 号去读，读出来是 ACM"。

### 根因

`LoginSolutionLanguageParameterDictionaries` 每登录一行，末尾都会
`SortSolutionLanguageParameterDictionaries` 把字典重排成**名字字母序**，
而 `SelectSolutionLanguageParameterDictionaries` 就是按这个序做二分查找。

`.lan` 解析器给出的 `Domain_UInt` 是**该方案 `.pi` 的文件顺序号**。
绑定路径直接把它当字典行号用，于是 `(Engine DbgRoutes)` 拿 0/1 去读，
读到 `ACM`/`BCR` 两行 —— 而这两个名字在本方案里根本不存在，
`ReadParamContextKey` 取到的是别的方案的语境键，绑成空。

**同类第二个坑（同一处）**：`Select...ContextDictionaries` 的输出**写回了
`Domain_UInt` 本身**，于是"参数行号"被"语境行号"覆盖，后面再按参数行号
读参数字典读的是另一行。

**同类第三个坑**：查语境字典用的是**参数名**（`Engine`），
而 `.pi` 里语境列写 `Unlimited` 的参数在部署期已被 `[CTXALLOC]` 改名成
`Engine#0`，语境字典里只有加工名。按 `Engine` 查恒 `hit=UINT_MAX`。

### 修复

1. 递归每一层把**当前项序号**写进 `Domain_UInt`（`= midI`），
   不能沿用上面写的"参数个数"。
2. 进 leafish 分支后，**用参数名做一次
   `SelectSolutionLanguageParameterDictionariesFunction`**，把命中的
   **字典行号**写回 `Domain_UInt`。
3. `Select...ContextDictionaries` 的输出另存独立 UInt（`CtxRowSel`），
   绝不写回 `Domain_UInt`。
4. 查语境字典的键改用该参数行的 `SLPD_ContextInformation`
   （`ReadParamContextKey`），而不是参数名。

### 验证

- `[CK] param=6 idx=6 pdPS=16 pdEnd=8 have=1 key="Engine#0"`：行号与键都对了
- `[CD] end=8 hit=4 key="Engine#0"`：语境字典**命中**（修复前 `hit=4294967295`）
- `布防+登记+投递 ok=True`，`tractable=4 untractable=1 pending=1` 不回退

### 教训

**"名字对"和"值对"是两件事，中间隔着一次行号换算。**
凡是有"按名字登录、按序号读取"的字典，都要先问一句：
写入端的排序规则是什么？读取端的序号是谁给的？
两边坐标系不一致时，日志上看到的是"参数绑成空"，
而真正错的是"读到的是另一行"，不是"这一行是空的"。

---

## 语境行只有名字、没有超索引：查得到行，读不出值

### 症状

绑定链上已经修好了"按名查出行"，`[CD] hit=4 key="Engine#0"` 也确实命中了，
但参数**仍然绑成空**：`[CE] src sz=0 ks=0`、`[CATCH] bad-domain engks=nullptr`。

这是"查得到"与"读得出"之间的第二个坑，外观和"查不到"完全一样。

### 定位手法

1. **把语境行的两个槽分开打**（不是只看命中行号）：
   ```cpp
   Element& Inf = GetEleOrder(Row, SLCD_Information);
   Element& Sup = GetEleOrder(Row, SLCD_SuperIndex);
   fprintf(stderr, "[CDR] addr=%u inf=%s infks=%d supks=%d\n",
       Adr, IB, Inf.KeySpace!=nullptr, Sup.KeySpace!=nullptr);
   ```
   实测：`[CDR] addr=4 inf=Engine#0 infks=1 supks=0` ——
   **名字有、超索引是 `KeySpace=nullptr`、`Size` 是垃圾值**。
2. **在读函数内部再打一次**，区分"源空"与"写入没落到目标"：
   ```cpp
   fprintf(stderr, "[CRD] addr=%u ps=%u slot=%u srcks=%d\n", Address, PageSize, Slot, Src.KeySpace!=nullptr);
   ```
3. **两边对照**：同一 `addr`/`slot` 下 `[CDR] supks=1` 而 `[CRD] srcks=0`，
   说明"不是我这次算错槽位"，而是 `Domain[1]` 在两次读取之间换了内容。

### 根因

1. `LoginSolutionLanguageContextDictionaries` **只写名字**
   （`SLCD_Information`），`SLCD_SuperIndex` 从来没人写。
   具名语境那条路径（`.lan` 里 `<名> SuperIndex <n>`）在后面单独
   `UIntToSuperIndexFunction` 补写；`Unlimited` 走 `[CTXALLOC]`，
   从来没有补写。
2. **"登录后再按行号补写超索引"行不通**：`Login` 末尾会
   `Sort...ContextDictionaries` 重排行序，写入侧记下的序号与之后
   按名命中的行号不是同一个数（实测同一行写入侧 `row=6`、绑定侧 `hit=4`）。
3. 顺带一个更隐蔽的：`ParaPair[1] |= <语境字典>` 是**浅绑定**，
   之后若对它调 `ZeroElementFunction`，`delete` 的是**语境字典本身**
   的缓冲，不是临时槽。

### 修复

- **超索引和名字必须在同一次登录里写进同一行**，由 `Sort` 整行搬移，
  编号才始终自洽。改 `Login...ContextDictionaries`，在写
  `SLCD_Information` 之后补：若 `SLCD_SuperIndex` 为空，写默认语境超索引
  `0xFF00`（`BootstrapInspireContext::ContextSI`；`Solution` 层不依赖
  Bootstrap，按值引用并注明出处）。具名语境仍由后续
  `UIntToSuperIndexFunction` 覆盖。
- `ParaPair[1]` 与语境字典浅绑定之后，**不要再对 `ParaPair[1]` 清空**，
  直接重新 `|=` 覆盖描述符即可。

### 验证

- 修复前：`[CDR] addr=4 inf=Engine#0 infks=1 supks=0`
- 修复后：`[CDR] addr=4 inf=Engine#0 infks=1 supks=1`
- `布防+登记+投递 ok=True`，`tractable=4 untractable=1 pending=1` 不回退

### 教训

**"字典里查得到这一行"和"这一行里有值"是两个独立的失败面。**
凡是 `{名字, 值}` 两槽的行，探针必须把两个槽都打出来；
只看命中行号会把"值槽从没写过"误判成"查找失败"。

**还有一个必须记住的时机约束**：任何"登录进有序字典后按序号回填"
的写法都不可靠 —— 登录本身会重排。要么在同一次写入里带全字段，
要么回填前按名字**重新定位**。

---

## 语境字典的页 `Size` 被改坏：出生时正确，读的时候已是垃圾

### 症状

语境行按名命中、超索引也写进去了，但读出来还是空。
读侧打印页实况会看到**自相矛盾**的一对读数：

```
[CRD] addr=12 ps=16 slot=25 ordn=2 pg0ks=1 pg0n=32 pg0sz=140694538682880
```

槽数 `pg0n=32` 是对的（`PageSize * SLCD_OrderSize`），但 `pg0sz` 是垃圾，
不等于 `32 * sizeof(Element) = 512`。

### 定位手法

**在页的每个生命周期节点各打一次 `pg0sz`，用"哪一步开始不对"定位，不要猜：**

```cpp
// ① 建库末尾（NewSolutionLanguageContextDictionariesFunction）
[CTXNEW]  ordn=2 pg0n=32 pg0sz=512        ← 出生正确
// ② 页扩容末尾（Login 的扩容分支）
[CTXGROW] ordn=4 pg0sz=512                ← 扩容后仍正确
// ③ 反序列化建页末尾（DataConstruct）
[CTXDC]   （本场景一次都没执行，说明不是它）
// ④ 登录定位 CtxRow 之后
[CTXROW] end=0 page=0 off=0 pg0sz=140733193388544   ← 这里已经坏了
```

`end=0` 时就已经坏，说明破坏发生在 **`New` 返回之后、第一次 `Login` 之前**，
而不是登录/扩容/反序列化里的算术问题。没有这四段对照，
很容易误判成"`PageSize`/槽号算错了"。

### 根因

`ParaPair[1] |= <语境字典>` 是**浅绑定**（只搬描述符、不搬所有权）。
之后对 `ParaPair[1]` 调 `ZeroElementFunction`，`delete` 的是
**语境字典本身**的缓冲 —— 清的从来不是临时槽。

同理适用于任何"`|=` 绑定到共享结构、然后清空该槽"的写法。
`Domain_ZeroElement` 这类**整次递归共用**的临时槽尤其危险。

### 修复

`|=` 是无条件覆盖（见 `E_S_M.cpp` 的 `Element::operator|=`：
直接 `Size = Ele.Size; KeySpace = Ele.KeySpace;`），
所以**重新 `|=` 一次即可覆盖描述符，不需要也不允许先清空**：

```cpp
ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));   // 只在槽 0 上清
GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
GetEleOrder(ParaPair, 0) |= CtxRow;
```

### 验证

- `布防+登记+投递 ok=True`
- 三轮 step 正常推进（`tractable=4 untractable=1 pending=1`，不新增停滞）
- 页 `pg0sz` 不再在登录前被改写

### 教训

**同一个元素出现在两个地方时，先问"这块缓冲归谁"。**
`|=` 只搬描述符，两个位置从此共用一块 KeySpace；
对任何一个位置做 `ZeroElementFunction`/`ReleaseElementFunction`，
都会把另一个位置一起打死。这类 bug 的日志形态永远是
"刚才还在、下一个函数里就空了"，而不是崩溃 ——
所以必须靠**生命周期分段指纹**找破坏点，不能靠单点读数倒推。

**另一个反复浪费时间的点**：`|=` 的语义我一度理解反了
（以为"目标非空时不赋值"）。凡是判断赋值行为，先读 `E_S_M.cpp`
的实现，再写注释和结论。

---

## 逐函数夹逼法：定位"同一对象在几步之内从好变坏"

### 症状

上一节把破坏点夹到了"`New` 返回后、第一次登录前"。
但那个区间里其实有**多个函数**，只在区间两端打点会得出
"入口 512、里面已坏"的结论，却不知道是哪一句。

### 定位手法：在每个函数的入口各打一次同一个不变量

对同一个不变式（这里是"语境页 0 的 `Size` 必须等于 `PageSize*SLCD_OrderSize*sizeof(Element)`"），
在**每一层函数的入口**都打一次，靠"哪一层的入口就开始不对"逐层收窄：

```
[CTXNEW]  pg0sz=512        建库函数末尾
[CTXPOST] pg0sz=512        建库调用返回后
[CTXTAIL] pg0sz=512        建库所在函数末尾
[CTXIN]   pg0sz=512 ×36    `.lan` 图解析入口
[CTXPAR]  pg0sz=512 ×19    参数行解析入口   ← 到这里还是好的
[CTXB]    pg0sz=垃圾 ×5    参数登录前        ← 到这里已经坏了
```

**结论立刻变成"破坏在参数行解析函数内部、入口之后、登录之前"**，
从"一个函数区间"收窄到"一个函数体内的几行"。

### 关键判据：计数不一致就说明不是同一条路径

- `[CTXPAR]` 出现 19 次，`[CTXB]` 只有 5 次 —— 说明后者只在**某些分支**执行；
  这 5 次的名字全是同一个（`DbgRoutes`），于是分支条件也一并被锁定。
- 若两者计数相同却读数不同，才说明是"同一路径内的几步之间被改"。

### 教训

**"两端夹逼"只够找到函数级边界，函数内部必须逐层入口打点。**
成本很低（一行 `fprintf` + `fflush`），但能把搜索空间从
"几百行代码"降到"两句相邻语句"。

**打点必须打同一个不变量、同一个表达式。**
换表达式或换偏移，跨层的读数就不可比，等于白打。

**注意打印自身也可能改变行为**：`fprintf` 里的 `GetEleOrder` 调用
本身会触碰元素；探针要读已经取到的引用，不要再触发新的寻址。

---

## 页表扩容：循环边界不能用会被搬移改变的量

### 症状

同一个语境字典，页 0 的 `Size` **交替**读出正确值与垃圾值，
且与读取的 `addr` 是否跨页强相关：

```
[CDW] param=13 addr=12 pg0sz=512               ← addr 在页 0
[CDW] param=20 addr=19 pg0sz=140694538682880   ← addr 在页 1，同一字典
```

读出来是空的参数跟着出现在**跨页**的那一侧。
这不是"页没建"，而是"页表在扩容时丢了一部分页"。

### 定位手法

1. **把 `addr` 与页号一起打**（`addr=19 page=1`），
   才能看出"坏的那一侧是不是跨页"。
2. **在扩容分支前后各打一次页 0 的 `Size`**：
   扩容前 512、扩容后 512 却在下一次读取时变垃圾，
   说明破坏发生在扩容搬移期间，而不是读取期间。
3. **注意交替性**：同一个结构时而对、时而错，
   基本可以排除"建的时候不对"，指向"搬的时候丢了一半"。

### 根因

`Login...ContextDictionaries` 的页扩容是两步：
先用 `&=` 把旧页逐页**转移**进 `NewOrder`，再
`ReleaseElementFunction(旧页表)` + `GetEleOrder(Range, SLCD_Order) &= NewOrder`。

旧写法把**循环边界**写成在循环条件里反复求值：

```cpp
for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLCD_Order)); midI++)
    GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SLCD_Order), midI);
```

`&=` 会把源元素置空（`Ele.Size = 0; Ele.KeySpace = 0;`）。
只要旧页表的 `Size` 在这期间被任何路径扰动，
循环边界就跟着变，**未搬走的页当场丢失**（描述符已空、缓冲无人持有）。
新页表里那些槽是空的，读出来就是垃圾。

### 修复方向

**凡是被"转移"的容器，循环边界必须在搬第一页之前固定下来**：

```cpp
unsigned int OldPages = (unsigned)GetEleOrderSize(GetEleOrder(Range, SLCD_Order));
GetUIntElement(UIntElement) = OldPages + ExpandSize;
UIntNewElementOrderFunction(UIntElement, NewOrder);
for (midI = 0; midI < OldPages; midI++)
    GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SLCD_Order), midI);
```

**但这条改动本次实测未通过**：单独启用后两次都出现
`ok=False` 或单轮 180s 超时（基线同期也在 26–27s，
说明沙盒环境本身在抖动，不能全归因于改动）。
按仓库规则已完整回退到 HEAD，改动未保留。
下次重试前必须先确立**同环境下的基线耗时**，
否则无法区分"改动变慢"与"环境抖动"。

### 教训

**"转移型循环"是本项目的高频雷区。**
`&=`（搬走+置空）、`ReleaseElementFunction`（释放+置空）
都会改变源容器自身的可观测状态；
任何用源容器的 `GetEleOrderSize` 作循环条件的写法，
都在赌"这期间没人扰动它"。正确做法一律是**先取值、再循环**。

**还有一个方法论教训**：沙盒单轮耗时本身波动很大（12s–180s）。
把"耗时变慢"当作改动的判据之前，必须先在**同一环境、同一时刻**
跑一次 HEAD 基线；否则会把环境抖动误判成代码回退，
或者反过来把真实回退当成抖动放过去。

---

## 补完：`OldPages` 固定法实测有效（并纠正上一节的错误归因）

### 结果

上一节记的修复方向，本轮**已实测通过并提交**（`9b6e5706`）：

```
修复前：[CDW] pg0sz 22 次里 15 次是垃圾值（140694538682880）
修复后：[CDW] pg0sz 22 次全部 512
```

`布防+登记+投递 ok=True`，三轮 step 正常推进，
耗时 25–26s（与同环境 HEAD 基线 15–27s 同一区间）。

### 纠正上一节的错误归因

上一节写"坏的总是 `addr` 跨页的那一侧"——**这条结论是错的**。
补打 `addr` 后看到 `addr=1`、`addr=4` 这些**页 0 内部**的地址同样坏。
真实情况是"页表搬移丢页"，与是否跨页无关：
丢的是**页表里的槽**，不是某个页内的行。

教训：**不要把两个同时出现的现象当成因果。**
"跨页地址读空"和"页 Size 变垃圾"同时出现，我据此推断前者由后者引起、
后者只在跨页时发生，于是去找跨页扩容的算术；实际两者都是同一个
"页表丢页"的结果，与跨页无关。

### 新暴露的下一层问题

页修好之后，读侧仍为空，读数变成：

```
[CDWT] param=13 adr=9 rowks=1 rown=2 supks=1 supsz=140698833649666 infks=1
```

`KeySpace` 非空（`supks=1`）、行有两个槽（`rown=2`）、名字在（`infks=1`），
但超索引槽的 `Size` 是垃圾值。而 `UIntToSuperIndexFunction` 对 `0xFF00`
应给出 `Size = 2`（`Range.Size = Length`，两字节超索引）。

所以下一处要打的是：**`UIntToSuperIndexFunction` 写进去之后，
这个 `Size` 又被谁覆盖**。已知 `Login` 末尾会
`Sort...ContextDictionaries`（用 `SwapElementFunction` 搬整行），
这是第一个要怀疑的搬移点。

### 方法论沉淀

**"消失/丢页"类 bug 的统一判据：先验证容器自身的不变式，再验证元素。**
本轮顺序是：
1. 页 `Size` 是否等于 `PageSize * OrderSize * sizeof(Element)`（容器不变式）
2. 行是否两槽、名字在不在（元素形状）
3. 目标槽 `Size` 是否符合写入函数的定义（字段语义）

第 1 步不成立时，第 2、3 步的读数全部不可信 —— 前几轮就是在这个
前提下反复误判的。

---

## 写入端已正确、读侧仍空：先核对"是不是同一份字典"，不是同一份就别再查字段

### 症状

上一层的页问题修好后，写入端读数已经是正确的：

```
[CTXW] end=0 rown=2 infsz=<名字流> supks=0 supsz=0     ← 写入前，超索引槽空（对）
[CTXS] rown=2 infks=1 supsz=2                          ← Sort 后，超索引 2 字节（对）
```

但读侧仍然全是空：

```
[CDRF] param=13 addr=12 lfks=0 lfsz=140698833649664
[CDRF] param=1  addr=1  lfks=0 lfsz=140698833649664     ← 21 次全空
```

### 判据：先看 `addr` 的取值范围对不对

读侧的 `addr` 出现 `12`、`19`、`22`，而写入侧那次 `Login` 的 `end` 只到 `0..7`
（`DbgInspireLoop.pi` 只有 8 个参数）。

**`addr` 超出写入时的行数范围，就说明读的不是同一份字典**
（这里是"全局合并后的语境字典" vs "单方案解析期的语境字典"）。
这种情况下继续查 `SLCD_SuperIndex` 的 `Size`、查槽号换算、查 `Sort` 搬移，
全都是在错的字典上做无用功。

### 定位手法

1. 写入侧打 `end` + 该行两个槽的描述符（`[CTXW]` / `[CTXS]`）。
2. 读侧打 `param` + `addr` + 目标描述符（`[CDRF]`）。
3. **第一步只比对 `addr` 是否落在写入侧的 `end` 范围内**，
   不吻合就先解决"字典实例不一致"，不要动字段级逻辑。

### 教训（本轮的一次误判，记下来避免重犯）

我看到 `SwapElementFunction` 的实现时，一度判定它会造成悬空：

```cpp
Element midEle;
midEle |= Range;      // 浅绑定
Range |= Domain;
Domain |= midEle;
ZeroElementFunction(EmptyElement, midEle);
```

并据此认定"`Domain` 拿到的是已释放指针"。**这个判断是错的** ——
去读 `ZeroElementFunction` 才发现它只做两件事：

```cpp
Range.Size = 0;
Range.KeySpace = nullptr;
```

**它清零描述符，不 `delete`**。所以 `SwapElementFunction` 是安全的。

教训：**`ZeroElementFunction` / `ReleaseElementFunction` 的语义必须分开记。**
- `ZeroElementFunction`：只清零 `{Size, KeySpace}`，**不释放缓冲**。
- `ReleaseElementFunction`：`delete` 缓冲**并**清零。

把前者当后者，就会把"安全的交换"误判成"悬空"，然后去改一个没坏的地方。
本轮我在动手改 `Swap` 之前先读了实现，才没有把错误修进去 ——
**这个"先读实现再下结论"的顺序，正是上几轮吃亏换来的。**

---

## 改槽位之前必须先量 `Domain` 有几槽（本轮一次越界 AV 的教训）

### 症状与我的错误

看 `SolutionFactoryConstructRealityInformationFunction` 里这两行：

```cpp
GetEleOrder(ParaOrder, Domain_ParameterDictionaries) |= GetEleOrder(Domain, 1);
GetEleOrder(ParaOrder, Domain_ContextDictionaries) |= GetEleOrder(Domain, 2);
```

我判断"`Domain` 是 7 槽的 `SolutionLanguageExplainManager`，
`SL_MapParameter=2`、`SL_MPContext=3`，所以这里整个错位一格"，
于是把 `Domain[1]`/`Domain[2]` 改成 `Domain[2]`/`Domain[3]`。

结果：`布防+登记+投递 ok=False`，每轮从 20s 掉到 0.2s，
日志里 `[SEH] code=0xC0000005` —— **越界访问**。

### 决定性读数

加一行探针即可否证：

```cpp
fprintf(stderr, "[SFD] domN=%u d1ks=%d d2ks=%d d3ks=%d\n",
    (unsigned)GetEleOrderSize(Domain), ...);
```

```
[SFD] domN=3 d1ks=1 d2ks=1 d3ks=0
```

**`Domain` 只有 3 槽**，`Domain[3]` 不存在。原代码
`Domain[1]`=参数、`Domain[2]`=语境是**正确**的。

### 根因

`SolutionFactoryConstructRealityInformation` 的 `Domain` 由**调用方**构造，
不是 SLM。名字相同不等于结构相同 —— 这里 `Domain` 只是
`{空, 参数字典, 语境字典}` 这样一个 3 槽对偶。

### 定位手法

**凡是跨函数修改"槽号常量"之前，先在不改任何逻辑的前提下
打印 `GetEleOrderSize(Domain)` 和每个候选槽的 `KeySpace`/子项数。**
一行探针就能避免一次越界 AV，成本远低于一次"改→编译→AV→回退"。

### 附带确认（同一轮量到的）

绑定期遇两类语境字典规模：

```
[CDEND] end=25 ps=16 ordn=2   （43 次，全局合并字典）
[CDEND] end=8  ps=16 ordn=2   （28 次，DbgInspireLoop 自己的字典）
```

时序上 `end=25` 全部在前（行 1–3254），`end=8` 从行 4109 起。
所以"`addr` 超出写入侧 `end`"那条判据**在本场景里不成立** ——
`DbgInspireLoop` 走的确实是它自己那份 `end=8`。
上一节据此推断的"两侧不是同一份字典"因此也要收回。

### 教训

**结构相同 ≠ 槽位相同。** 名字里带 `Domain` 的形参，
在不同 map 里是完全不同的东西。任何"槽号错位"的推断，
都必须先用 `GetEleOrderSize` 量出来再动手。

---

## 对齐契约的由来：八类对齐失败，全部来自本项目真实事故

跨领域的对齐标准已抽到 **`.devin/rules/alignment.md`**，
改代码前必须先过那份验算清单。本节只记它为什么存在。

### 症状（八类，外观截然不同，根因相同）

| 外观 | 实际 |
|---|---|
| 表是空的 | 两端用了两个名字（`Engine` vs `Engine#0`） |
| 值是垃圾 | 页表搬移时丢页（循环边界被 `&=` 改变） |
| 参数绑成空 | `Domain_UInt` 被三种用途反复覆盖 |
| 只有第 0、7 行有内容 | 扁平槽 vs 行的坐标系不一致 |
| 明明越界却不崩 | `GetEleOrderSize` 又除了一次 `sizeof` |
| 刚才还在、下个函数就空 | 浅绑定后 `Release`，释放的是对方 |
| 查得到行、读不出值 | 只写了名字没写值槽 |
| 改完更好 / 改完更差 | 没有基线，无法区分回退与抖动 |

### 根因

**同一个概念穿过一个边界时，带上了两套坐标系/单位/语义/名字。**
本项目的历史故障里，算法几乎都是对的，
错的是"这边这么算、那边那么算"。

### 修复（已落地）

1. `.devin/rules/alignment.md`：八类契约 + 每类的真实事故 + 必做验算。
2. 五个 Skill 顶部加**强制前置**引用，领域经验与契约打通。
3. `tools/align_check.py`：把文本可判定的部分做成命令，
   **提交前必跑**，退出码 0 才算过。

### 验证

```
python -X utf8 tools/align_check.py     → 退出码 0（WARN 0 条）
```

首次运行即查出一处真实缺陷：某注册路径把 `GetEleOrderSize`
的返回值又除了一次 `sizeof(Element)`，元素数塌成 0，
`count >= N` 恒真、每次在守卫处 return，路由项从未写入。
**而那段代码的注释写着"`GetEleOrderSize` 返回字节数"——
注释与宏定义直接矛盾。**

### 教训

**注释与宏/类型定义矛盾时，矛盾本身就是最高优先级的线索。**
那段注释骗过了之前好几轮的阅读，因为它写得言之凿凿。

**"我推断应该对齐"不是对齐，"我量过确实对齐"才是。**
本文件里每一条都对应一次"以为对齐、实际没对齐"的经历，
包括最近那次按 7 槽假设改槽位、越界 AV。

---

## 绑定失败的唯一权威读数：`[PDLS] l0/l1`（绕开所有中间指纹）

### 症状

`[RTD] routes n=0 rks=0x0`、`[CATCH] bad-domain engks=nullptr`、
`[CE] src sz=0 ks=0` —— 到处都"空"，但每个中间环节单独看都正常。

### 定位手法：直接看参数叶子的两半

`PollingDriven_Base.cpp` 的 `[PDLS] unbound` 打的是**参数叶子绑定结果**本身：

```
[PDLS] unbound node=6 mi=ServiceRouteDomain l0(0B) l1(4B) leafsz=0 h0=0
```

- `l0` = 语境段（超索引）字节数 —— 这里 `0B`，说明**超索引从来没取到**
- `l1` = 绑定信息名字节数 —— 这里 `4B`（名字有），说明**名字解析是好的**

**一句话结论：名字对、超索引空。** 不必再逐层猜。

这条指纹是"叶子两半"的**终局读数**，优先级高于任何上游中间指纹：
上游每个环节都可能"看起来正常"，而叶子是唯一被下游真正消费的东西。

### 顺带量到的：语境字典顶层 `Size` 是垃圾

```
[CRD] addr=19 ps=16 slot=7 srcks=0 d1ks=1 d1sz=2186138353696 ordks=1 ordn=2
```

- `d1ks=1` 字典存在
- `ordn=2` 页表正常（已修）
- `d1sz=2186138353696` —— **顶层 `Size` 是垃圾**，应为 `SLCD_OrderSize * sizeof(Element) = 32`

即：**字典的两个子槽（`Order`、`Parameter`）都是好的，
唯独字典自身的 `Size` 字段坏了。**

这与之前"页 `Size` 坏"是同一类，但**层级不同**：
那次坏在页元素，这次坏在字典顶层。

### 下一处要打的

`NewSolutionLanguageContextDictionariesFunction` 里
`UIntNewElementOrderFunction(UIntElement, Range)` 会把 `Range.Size` 设成
`2 * sizeof(Element) = 32`，出生时是对的。所以要夹的是
**该函数返回后到绑定侧读出之间**，谁把顶层 `Size` 改成了垃圾。

### 教训

**"到处都空"时，直接找那个被下游消费的叶子，别从上游挨个查。**
本轮浪费在 `[RTD]`/`[CATCH]`/`[CE]`/`[CDR]` 之间来回，
而 `[PDLS]` 一行就把结论定死成"名字有、超索引空"。

**同一类缺陷会在多个层级重复出现，修好一层不等于修好全部。**
页 `Size` → 字典顶层 `Size`，是同一种"描述符 `Size` 被覆盖"，
但位置不同，必须各自量、各自修，不能因为"上次修过了"就跳过验算。

---

## 探针自身的求值顺序会造假读数（本轮推翻了自己的结论）

### 症状

为了查"语境字典顶层 `Size` 是否被改坏"，写了这条探针：

```cpp
fprintf(stderr, "[SFD] p1sz=%zu p2sz=%zu p2n=%u",
    D1.Size, D2.Size, (unsigned)GetEleOrderSize(D2));
```

读出：

```
[SFD] domN=3 p1sz=32 p2sz=347892351008 p2ks=1 p2n=2
```

于是判定"语境字典顶层 `Size` 是垃圾，应为 32"，
并据此写了一整节 Skill 分析，还把"层级不同"当成新发现。

### 真相

`GetEleOrderSize(O)` 是宏：`((O).Size / sizeof(Element))`。

同一个 `fprintf` 的参数列表里，`D2.Size` 与展开后的
`(D2).Size / 16` **求值顺序不确定**；更关键的是，
当参数树里还有 `GetEleOrder(...)` 这类**会重新绑定引用**的调用时，
同一个引用在不同参数位可能指向不同缓冲。

改成先取值、再打印：

```cpp
size_t P2SZ = D2.Size;                 // 只取一次
unsigned int P2N = (unsigned)P2SZ / sizeof(Element);
fprintf(stderr, "[SFD] p2sz=%zu p2calc=%u", P2SZ, P2N);
```

读出变成 **`p2sz=32 p2calc=2`** —— 完全正确。
**语境字典顶层 `Size` 从来没坏过。**

### 修复

**探针里凡是"同一个对象要报多个派生量"，必须先落到局部变量，再打印。**
尤其是 `GetEleOrderSize` 这种宏，与 `.Size` 混在一个 `fprintf` 的实参列表里。

### 教训

这是本任务里第三次被"自己写的探针"误导（前两次是
`strings` 判断二进制、`[CE]` 固定配额被打满）。
共同点：**探针的输出被当成了事实，而探针本身没有被验证过。**

**加一个判断：如果一条读数导出的是"不可能的组合"
（如"子项数对但字节数是天文数字"），先怀疑读数，再怀疑代码。**
`Size` 与 `Size/16` 自相矛盾，本身就是"探针有问题"的强信号，
而不是"代码有问题"的证据。

### 本轮真正站得住的边界

```
[PPB] pdSz=32 pp1Sz=32 ctxSz=32     ← 绑定处 `ParaPair[1] |= Domain[6]` 三份全对
[CRD] d1sz=<垃圾>                    ← Read 内部同一表达式却是垃圾
```

两者在**不同分支**（`[PPB]` 在 `HaveKey` 之外、`[CRD]` 在其内），
所以下一步要证的不是"谁改坏了它"，而是
**`[CRD]` 处的 `Domain` 到底是不是同一个 `ParaOrder`**。
打印 `&Domain` 与 `&ParaOrder` 的地址即可一次判定。

---

## 语境字典读取：全 25 行都完好，却读出 0（当前卡点，已收窄到公式级别）

### 已确证的事实（本轮，探针未污染的前提下）

**字典本身完全正常**，逐行 dump：

```
[CDU] row=12 infks=1 inf=Engine supks=1 supsz=2     ← addr=12 就是 Engine，超索引 2 字节
[CDU] row=9  infks=1 inf=SemRel supks=1 supsz=2
...  row=0..24 全部 infks=1 supks=1 supsz=2
```

**同一次运行里，读函数却读出 0**：

```
[CRD] addr=12 ps=16 slot=25 srcks=0 srcsz=0 d1ks=1 d1sz=32 end=25
```

已排除的可能性（都量过）：

| 假设 | 读数 | 结论 |
|---|---|---|
| 行没建 / 名字缺失 | `infks=1` 全 25 行 | 排除 |
| 超索引槽没写 | `supsz=2` 全 25 行 | 排除 |
| 字典顶层 `Size` 坏 | `d1sz=32` | 排除（上轮结论是探针假象） |
| `PageSize` 错 | `ps=16` | 排除 |
| 槽号算错 | `slot=25` = `12*2+1` | 排除 |
| `Domain` 不是同一对象 | `&Domain`/`&ParaPair` 地址一致 | 排除 |
| 自赋值 | `self=0` | 排除 |
| `GetEleOrder` 逐次求值漂移 | `pg1==pg2 same=1`，均 512 字节 | 排除 |

**剩下的唯一差别**是槽号取法：
- `[CDU]` 分两步：先 `GetEleOrder(Pg, (RX%PageSize)*OrderSize)` 取**行**，再 `GetEleOrder(行, SLCD_SuperIndex)`
- `[CRD]` 一步：`GetEleOrder(Pg, (Address%PageSize)*OrderSize + SLCD_SuperIndex)`

数学上 `12*2+1 = 25` 完全等价。**但两者都是 32 槽的页，
一步取到 25 与两步取到行 24 再取槽 1，在某些 `GetEleOrder`
实现里可能不等价**——这是下一处要验的。

### 本轮的方法论收获（比结论更重要）

1. **`[CDU]` 最初只 dump 到 12 行，而 `addr=12` 恰好在边界外。**
   "读到的都正常"是假象，因为**根本没读到出问题的那一行**。
   枚举类探针的上界必须覆盖实际取值范围（这里是 `end=25`）。
2. **加 26 行 dump 后 `ok=False` 稳定复现**，说明探针本身会改变行为
   （大量 `GetEleOrder` 调用可能触发惰性实化/扩容）。
   已完整回退到 HEAD，基线恢复（18–25s，节点正常推进）。
3. **一次 `round 0 0.2s` 的运行整片读数不可信**（daemon 启动异常），
   必须先看 `ok` 与首轮耗时再采信读数。

### 下一轮动作

只打**一个**比值：同一 `addr` 下，
`GetEleOrder(Pg, N*2+1).Size`（一步）与
`GetEleOrder(GetEleOrder(Pg, N*2), 1).Size`（两步）是否相等。
一行探针、无副作用、不改行为。

---

## 突破：语境超索引读不到 —— 页里放的是"行描述符"而非"扁平槽"

### 症状

`[PDLS] l0(0B)`（参数叶子的语境段永远是 0 字节）、
`[RTD] routes n=0`、`[CATCH] anyhit=0`、`[CE] src sz=0 ks=0`，
而字典逐行 dump 25 行全部 `supks=1 supsz=2`。

### 定位手法：一行探针，两种取法，比 `eq`

```cpp
Element& Pg = GetEleOrder(GetEleOrder(GetEleOrder(Domain,1), SLCD_Order), Adr / PageSize);
unsigned int Off = (Adr % PageSize) * SLCD_OrderSize;
size_t OneSz  = GetEleOrder(Pg, Off + SLCD_SuperIndex).Size;   // 一步
Element& Rw   = GetEleOrder(Pg, Off);
size_t TwoSz  = GetEleOrder(Rw, SLCD_SuperIndex).Size;          // 两步
```

结果：

```
[CMP] adr=12 off=24 one=0/0000000000000000
      twoRow=32/000002290DE16260  two=2/000002290DD7E320  eq=0
```

**`eq=0` 就说明取法错了**，不需要再查数据。

### 根因

页里存的是**行描述符**（每行 16 字节，自带一块 2 槽子序），
不是"行的槽摊平铺在页里"。

一步取 `Pg[行偏移*2 + 1]` 得到的是"第 2 行描述符的起点"，
不是"第 1 行的第 1 槽"，所以永远是空。

### 修复

先取行、再取行内子槽：

```cpp
Element& Pg = GetEleOrder(GetEleOrder(GetEleOrder(Domain,1), SLCD_Order), Adr / PageSize);
Element& Rw = GetEleOrder(Pg, (Adr % PageSize) * SLCD_OrderSize);
Range |= GetEleOrder(Rw, SLCD_SuperIndex);
```

`Read` / `Get` / `Put` 三处同一公式，一起改（`8b0ec89c`、`f9e338b3`）。

### 验证

```
[PDLS] tree node=0 mi=DbgCatchKeyedPending i=0 it(0B) l0(2B) l1(1B)
```

`l0` 从 **0B → 2B**；每轮耗时从 19–25s 降到 **10–12s**；
`布防+登记+投递 ok=True` 两轮稳定复现。

### 教训

**"数学等价"不等于"内存等价"。**
`行偏移*OrderSize + 子槽` 与"先取行再取子槽"在纸上是同一个数，
但在"页里放描述符"的布局下指向完全不同的位置。

**这类缺陷的形态很特殊：不破坏任何数据，只是永远读不对地方。**
所以"到处都空、每个环节单独看都正常"时，应当先怀疑**寻址**，
而不是数据 —— 本轮前面在"谁改坏了数据"上花了十几轮，
而真正的问题是"根本没读到那一格"。

**`eq` 判据值得推广**：凡是怀疑两套坐标系，就用两种取法各读一次，
比 `eq`。一行探针，一次否证。

---

## 续：同一条"行描述符"公式还有三处，以及 `routes` 的真面目

### 分散在同一条公式里的其余三处（已修）

`行偏移*SLCD_OrderSize + 子槽` 这个一步取法在文件里共有 5 处，
上一轮只修了 `Read`/`Get`/`Put`，本轮补齐：

| 位置 | 影响 |
|---|---|
| `SortSolutionLanguageContextDictionaries`（比较 + 成对交换） | 在**全空名字**上排序，行序随机 → "登录后行号漂移"的另一种成因 |
| `LoginUnlimited...` 的超索引写入（`CTXALLOC` 路径） | 超索引写到行描述符之外 |
| `[CRD]` 读侧探针自身 | 探针永远报 0，持续误导排查方向 |

**探针也要跟着修**：一个用错公式的探针，会一直证明"这里确实是空的"，
把人锁死在错误的假设上。本轮前几轮就反复被它误导。

### `routes n=0` 的真面目：拿到的是**参数名**，不是参数值

修完超索引后，`[RTD]` 的读数变了：

```
[RTD] routes n=0 ... rks=000001E5D3DCDD60 rsz=10 ordtest=0
                                        ^^^^^^^^^^^^^^^^^^^
```

- `rks` 由 `0x0` 变成非空 —— 语境键绑上了
- **`rsz=10`、`ordtest=0`** —— 它不是序，是 10 字节的字节载体
- `10 = strlen("DbgRoutes") + 1`

对照写入侧：

```
[CTXP] readback n=4 sz=65536     ← EES 里存的是完整的 4 项路由表
[RTD]  rsz=10                    ← 脚本传进来的是参数名本身
```

**结论：写入正确，取值侧把"参数名流"当成了"参数值"。**
这是对齐契约第 5 条（命名对齐）的实例：名字与值槽混淆。

### 判据

`ElementOrderSetTest(X)==0` 而 `X.KeySpace != nullptr` 时，
`X.Size` 就是**字节载体长度**。此时若 `Size` 恰好等于某个参数名长度 + 1，
几乎可以确定"传的是名字不是值"。

### 下一步

字符串参数（`.pi` 第四列 `Common`、第二列非 `Unlimited`）在**执行期**
求值时，应当用 `l0`（超索引）+ `l1`（绑定信息名）去 EES 取项，
而不是把 `l1` 本身当作值交付。要查的是执行期那段求值代码。

---

## `l0=57005` 是探针哨兵，不是数据（本轮又一次被自己的探针误导）

### 症状

```
[LF] rs=0 l0sz=2 l0=57005 l1sz=10 l1=SvcRoutes
```

看到 `57005 = 0xDEAD`，很自然会读成"超索引没写、填了哨兵值"。

### 真相

`[LF]` 的探针原文：

```cpp
unsigned int B0 = (L0.KeySpace != nullptr && L0.Size >= 4)
    ? *(unsigned int*)L0.KeySpace : 0xDEADu;
```

超索引是**变长编码**：`0xFF00` → 2 字节。
`Size=2` 时 `>= 4` 不成立，探针就打 `0xDEAD`。

补一条按字节组装、不要求 4 字节的读数后：

```
[LF] rs=0 l0sz=2 l0=57005 l0v=65025 l1sz=10 l1=SvcRoutes
                        ^^^^^^^^^^
65025 = 0xFF00 = BootstrapInspireContext::ContextSI   —— 完全正确
```

**超索引一直是 0xFF00，从没写错。**

### 教训（第三次同类）

本任务里被自己的探针误导已有三次：
1. `strings` 判断非 ASCII 探针是否进二进制
2. `fprintf` 里宏与 `.Size` 混用导致求值顺序假读数
3. 本轮的"定长读取 + 哨兵默认值"把变长编码误报成缺失

**共同点：探针为"读不到"设计了一个默认值，而这个默认值被当成事实解读。**

判据：**凡是探针输出出现哨兵/默认值（`0xDEAD`、`-1`、`UINT_MAX`、`?`），
先确认"是真缺失还是读取条件不满足"，再下结论。**
更好的做法：探针**永远打印原始字节数与原始字节**，不要自己加工成数值。

### 已确证的事实（本轮）

```
[LF] l0sz=2 l0v=65025(=0xFF00) l1sz=10 l1=DbgRoutes
```

叶子两半都正确：超索引 `0xFF00`、名字 `DbgRoutes`。

而 `[RTD]` 拿到 `rsz=10` —— 10 字节正好是 `strlen("DbgRoutes")+1`。

### 结论方向

`DbgCtxEnsureItem` 的注释写着 "Put key-as-init-value"：
**EES 项创建时值就是键名本身**。

所以 `rsz=10` 说明 Get 取到的仍是**初始值（键名）**，
真正的 65536 字节路由表写进了**另一个项**（`[KEYX] param=4096` 证明存在）。

下一步要核对的是：`DbgCtxPutItem` 写入用的 `{CtxSI, Key}`
与执行期 Get 用的 `{l0=0xFF00, l1=名字}` 是否是**同一个键**。
两者都在 `0xFF00` 上下文、都用 `DbgRoutes` 这个名字，
所以差别只可能在 `DbgCtxPutItem` 内部 `Key` 的构造
（是否多带了 NUL 或用了不同的字节长度）。

---

## 绑定链闭合（`[RTD] routes n=0` → `n=16 valid=16`）：三个"形似正确"的缺陷

前面几轮把叶子（`l0=0xFF00`、`l1=DbgRoutes`）验到了字面正确，但
`[RTD] routes n=0 rsz=10` 一直在。真正的原因是**三个叠在一起的缺陷**，
每个单看都像"已经修好了"。

### 一、EES 项区读侧的坐标错了（`ElementEnvironmentReadElementFunction`）

**症状**：`[RTD] routes n=0 valid=0 badshape=0 badkey=0 badval=0`，
`Routes.KeySpace` 非空但 `Size=10`（正好是参数名 `DbgRoutes` 的长度 + 1）。
`[KEYX]` 直接读却能看到 `param=4096`。

**定位手法**：把 `Read` 与 `Get` 两个函数并排看——同一份项区，
`ElementEnvironmentGetElementFunction` 用
`GetEleOrder(GetEleOrder(Order, A/PageSize), A%PageSize)`（**两步**），
而 `Read` 用 `GetEleOrder(GetEleOrder(Order, A/PageSize), A%PageSize)`
以外的一步写法（把地址当**页内扁平槽号**）。

**根因**：项区是**行描述符的序**（每页 `PageSize` 个行描述符，
每个行描述符内部再挂 `{信息, 超索引, 占用}` 三个子槽）。
`page[A % PageSize]` 在 `A >= PageSize` 时落到相邻的行描述符上，
读到的是**空描述符**。地址 0 恰好正确，1..15 全空。

**修复**：与 `GetElementFunction` 统一为两步寻址。

**验证**：`[RTD] routes n=0` → `n=4096`（容量），随后 `valid=16`。

### 二、把"容量"当成了"条目数"

**症状**：修完坐标后变成 `n=4096 valid=16 badshape=4080`，
`[RT] names` 后半段全是 `<badN>`，`BKDom` 宽度变成 4096。

**根因**：路由表按 `256 * sizeof(Element)` 建序，元素个数恒为 4096，
但真正登记过的只有前 `gDbgRoutesCount` 个。条目是**前缀连续**的
（登记只追加不挖洞）。

**修复**：扫到第一个不满 2 个子槽的槽即停，`N` 用"前缀长度"而不是容量。

**验证**：`[RTD] routes n=16 valid=16 badshape=0 badkey=0 badval=0`。

### 三、算子交付的形状与下游算子期望的形状不一致

**症状**：`[BKA] i=0 key="BCR" slmsz=256 mapn=4`，紧接着
`[BKA] i=2 key="0"`（看起来像键是空/是数字），
`[BCS] in bcr sz=4 n=0`，BK 里踩 AV。

**定位手法**：把**运算符链上每个节点的 Domain 结构**写下来对齐：

```
ServiceRouteDomain  输出 → 被下一个节点当 Domain
BootstrapBuildKeyedSolution 的 Domain = {BCR, BKDom, Engine}
BootstrapConstructSolution 的 Domain = {BCR, Engine, ACM}
```

而 `.lan` 里写的是 `ServiceRouteDomain ( BCR DbgRoutes Engine ACM ) -> BKDom`
——**实参个数是 4，但输出被整个当下游 Domain 用**，所以输出的形状
必须等于下游的 Domain 结构，而不是等于实参个数。

**根因**：输出写成 `1 + Valid*2 + 2`（BCR + 全部键对平铺 + Engine + ACM）。
下游读 `Domain[1]` 期望"压缩后的单个 BKDom"，实际拿到第一个键；
`Domain[2]` 期望 Engine，实际拿到 ACM 或键。

**修复**：输出固定 3 项 `{BCR, BKDom, Engine}`，其中
`BKDom = 序{ {键,SLM} × Valid }` 整体放进 `Range[1]` 这**一个**子槽。

**验证**：`[RTD] out3 bcr=4 bkdom=256(n=16) eng=160`、
`[BKA] i=0 key="BCR" slmsz=256 mapn=4`。

### 四、BCR 只读不写（隐藏最深）

`ServiceRouteDomain` 把 `Domain[0]` 拷进 `Range[0]` 后就再没写回，
于是脚本侧的 `BCR`（Common 共享槽）永远停在 `inspire.start` 播种的
两项空白上。表现是**捕获链明明命中了**，`BootstrapConstructSolution`
却读到 `bcr n=0`。

判据：`[BCS] in bcr sz=4 n=0` —— `sz=4` 是"空序描述符"（`{空,空}`），
`n=0` 说明一个有效项都没有。**只要 sz 恰为 4，就先怀疑是空序而不是"没传"**。

修复：压缩结果**深拷贝写回** `Domain[0]`。注意写回必须拥有自己的缓冲，
不能 `|=` 别名（源是共享项）。

### 五、AV 读数把问题指错了地方：SEH 外壳 + crumb

**症状**：外部只看到 `round N 0.3s finished=None`，
与"引擎还在跑、只是慢"完全同形；日志里只找到
`[AMD] av` 指向 `BootstrapBuildKeyedSolution`，
于是一路在"构建器坏了"的方向上改。

**定位手法**：
1. 给 `sandbox.step` 的本体套 SEH 外壳，**只接 `0xC0000005`**，
   `__except` 里打 `[STEPAV] code=... crumb=N(名字)`。
   crumb 直接指出违例发生在泵的哪一段（本轮是 `40(prefetch)`）。
2. 在可疑段前后各加一条"进来了吗"指纹（`[BK] enter` / `[BKA] enter` /
   `[BKA] s1` / `[BKW]`），用**指纹消失的位置**夹出真正的那一行。

**关键教训（必须记住）**：SEH 外壳里**不能**接 C++ 的异常传播码
`0xE06D7363`。一旦接住，栈连同 `std::lock_guard` 一起被放弃，
`gSandboxStepMtx` 永久无法再取——之后每次 step 都卡在 `crumb=2`，
外观是"0.3s 就返回、finished=None"，比原本要查的 AV 更没线索。
正确写法：

```cpp
__except (GetExceptionCode() == 0xC0000005
    ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
```

### 六、`{}` 是合法空序，不是"空元素"

两处 AV 都源于把 `{}`（`Size=2*sizeof(Element)`，子槽全 `nullptr`）
当成可下钻的结构：

- SLM 指纹里对 2 项的序读 `SLNO_End` → 加 `GetEleOrderSize(SLM) >= 3` 门控。
- 单序包装域解包条件只看 `ElementOrderSetTest(子序)` → `{}` 满足，
  递归进去后形参指向临时对象 → 再加 `Unwrap0.KeySpace != nullptr`，
  并且**用引用变量**传递而不是二次调用 `GetEleOrder`。

**通用判据**：凡"下钻前先验形状"，`ElementOrderSetTest` 只是必要条件，
还要验 `KeySpace != nullptr` **和** 子槽数够不够你要读的那个下标。

### 本轮验证口径（可复现）

```bash
MSBuild.exe Q_A.sln -p:Configuration=Release -p:Platform=x64 -t:Service_Base
cp x64/Release/Service_Base.exe Service_Base/x64/Release/
cp x64/Release/Service_Base.exe _dbgcase/x64/Release/
md5sum x64/Release/Service_Base.exe _dbgcase/x64/Release/Service_Base.exe   # 必须一致
python -X utf8 tools/dbg_converge_probe.py --stem ParadigmArithStep --rounds 4
python -X utf8 tools/align_check.py -v | tail -1
```

期望读数：

```
[RTD] routes n=16 valid=16 badshape=0 badkey=0 badval=0
[RT]  valid=16: DbgLoop[s1/k1] CalcCompute[s1/k1] ... ParadigmArithStep[s1/k1]
[RTD] out3 bcr=4 bkdom=256(n=16) eng=160
[BKA] i=0 key="BCR" slmsz=256 mapn=4
[BCS] in bcr sz=4 n=0        ← 若仍是 0，问题在捕获链没命中，不在形状
```

### 仍未闭合

`[CATCH] anyhit=0`：`DbgCatchScanCore` 里 `[SCN] pend=8 mi=ParadigmArithStep`
被 `[CATCH] skip a=8 raw=0x2` 跳过——所有挂起节点的原始状态都是 `0x2`
（Tractable），既不是 `0x103`（Pending|Inspire）也不是 `0x104`
（Untractable|Inspire），因此**一个都不参与捕获**。这说明
`BootstrapPostInspireQuestion` 写回节点状态时没有把 `0x100 | Pending`
真正落到节点上，而 `[WB] node=8 st=5 ok=1` 又显示泵把 Wait 写成了
Success(5)。下一步应从"投递置 0x103 → 立即被 AllotPD 派发并改成
Wait/Success"这条时序入手，而不是继续改形状。

---

## 捕获链静止的最后一环：状态字是「基础态 | 标志位」

### 症状

路由表已经全对（`[RTD] routes n=16 valid=16 badshape=0`），
`[BKD] matched`、`[BKA] i=0 smlsz=256 mapn=4` 也都正常，
但捕获器仍然 `[CATCH] anyhit=0`，且每个挂起节点都被跳过：

```
[CATCH] skip a=8 raw=0x2 chain=0 k=0x2 key=ParadigmArithStep
```

### 定位手法

1. 先确认"投递侧到底写的是什么"。`BootstrapPostInspireQuestion` 里
   明确写的是 `QN_Pending | QN_Inspire`（= 0x103），并且
   `[ADDQ] a=8 st=0x103 ok=1` 证明入链时**确实**是 0x103。
2. 再看"入链之后被谁改了"。`[WB] node=8 st=5` 是最后落到的状态
   —— 泵把节点从 Tractable 改成 Wait、再改成 Success。
3. 于是把嫌疑锁到改状态的那一个函数：

```cpp
GetUIntElement(GetEleOrder(Range, MapActiveState)) = GetUIntElement(Domain);
```

**整体覆盖**。`0x100` 是 Inspire 标志，与基础态正交，被这一行抹掉。

### 根因

状态字是**位域**：`基础态(0x7) | Inspire(0x100)`。
任何"只改基础态"的写入都必须保留标志位，否则
「启发占位」与「已部署的普通节点」变得完全同形——
捕获器按 `0x103/0x104` 判据过滤，于是一个都不认领。

这类缺陷特别隐蔽，因为：
- 没有任何报错（`skip` 是设计内的正常路径）；
- 节点看起来"执行过、成功了"（st=5）；
- 只有把**入链状态**与**最终状态**并排看，才能看出中间丢了位。

### 修复

```cpp
unsigned int Want = GetUIntElement(Domain);
if (Want & 0x100u) GetUIntElement(Slot) = Want;              // 显式重设标志
else GetUIntElement(Slot) =
    (GetUIntElement(Slot) & ~0x7u) | (Want & 0x7u);          // 只改基础态
```

### 验证

`[CATCH] skip` 指纹改为打印**未加工**状态字 + 链号 + `0x107` 视图：

```
[CATCH] skip a=8 raw=0x%X chain=%u k=0x%X key=%s
```

修好后这些行应当从 `raw=0x2` 变成 `raw=0x103/0x104`（或直接消失，
因为节点被正常捕获）。

### 还剩什么

修好后仍未出现 `anyhit>0`，说明在同一条链上还有一处状态写入。
已排除：`SolutionReplace` 的根提升（用 `& ~0x7 | QN_Tractable`，保留标志）、
`PutQuestionFlowMap`（整槽深拷，不改状态）。
下一处要查的是 `BootstrapPostInspireQuestion` 的
`[PQ] wb-pre` → `PutQuestionFlowMap` 这一段（它做
`ReleaseElementFunction(DomainTree/RangeTree)` + `DeepCopyElement`，
节点内层缓冲被换掉后 `PutQuestionFlowMap` 的 `SafeQuestionNodeTouch`
可能判坏并拒绝写入）。

### 相关工具陷阱（本轮踩到的）

- 给 `sandbox.step` 套 SEH 外壳**只接 0xC0000005**。接住 C++ EH 码
  `0xE06D7363` 会连带放弃 `std::lock_guard`，之后每次 step 都死在
  `crumb=2`，比原 bug 更难查。
- `[INJ] st=%u` 来自 `state & 0x7`：**它永远看不到 Inspire 位**。
  判断"占位是否被降级"必须读原始状态字，不能读这种已加工的读数。
- 大段抛异常的诊断（在热路径里 `fprintf` + 额外 `ReadQuestionFlowMap`）
  会让 `sandbox.dbg.case` 从 `ok=True` 变成 `ok=False`，测出来的东西
  不可信。加探针后**先确认 ok 仍为 True 且投递成功**，否则先回退探针。

---

## 捕获链闭合（`anyhit=0` → `anyhit=1`）：标志位被三处写入抹掉

上一节记了 `SetQuestionNodeState` 整体覆盖状态字。修完之后 `anyhit` 仍然是 0，
因为**还有三个地方各自独立地抹掉 Inspire 位**，而每一处的表现都不同。

### 一、BackPush 的 pending-promote（真正的元凶）

```cpp
if (Ready) {
    GetUIntElement(GetEleOrder(PN2, MapActiveState)) = QN_Tractable;   // 整体覆盖
```

**定位手法**：把"写入时的状态"和"第一次上链时的状态"并排看：

```
[ADDQ] a=8 st=0x103 ok=1        ← 入链时确实是 Pending|Inspire
[ALOTH] a=8 null=0 raw=0x2      ← 第一次出现在 Tractable 链上就已经是纯 Tractable
```

两者之间只有极短的窗口，而 `[PB] pend-promote a=8 ok=1` 正好落在中间。
**看到 `raw=0x2` 却怀疑不到任何一处，是因为这条日志不在 `SetQuestionNodeState`
的调用点上——它是同文件另一处的裸赋值。** 判据：状态漂移要按
"哪些代码**直接写** `MapActiveState`"去搜，而不是只搜 setter。

修法：`(旧值 & ~0x7u) | QN_Tractable`。

### 二、AllotPD 派发了占位

占位一旦被修成 `0x102`（Tractable|Inspire），`AllotPD` 会把它当普通业务节点
派单、改成 `Wait`、再写 `Success`——捕获器又找不到它了。

**判据**：状态字里带 Inspire 位的节点**不是工作节点**，它等的是替换而不是执行。
`AllotPD` 的候选过滤必须显式排除它（`[ALOI] skip-inspire`）。

### 三、捕获侧的等号比较 + 陈旧项清理

两处都在按固定状态码判"是不是占位"：

- 扫描判据 `(st & 0x107) == 0x103 || == 0x104`
- 陈旧项校验 `Keep` 同样只认这两个码

占位在等待期间合法地停在 `0x102`/`0x105`，等号比较把它们全判成"不是占位"，
其中 `Keep` 那条更狠：它会把**刚命中**的表整份当作陈旧清掉，于是下游永远看到空 BCR。

**统一判据**（写进代码注释，别再散着判断）：

```cpp
base   = st & 0x7
settled = (base == 1 /*Processed*/) || (base == 6 /*Success*/) || (base == 0 /*Zero*/)
is_placeholder = (st & 0x100) != 0 && !settled
```

### 四、探针读数必须打"未加工"状态

`[INJ]` 打的是 `state & 0x7`、`[CATCH] skip` 曾经也打过掩码值。
**掩码会吃掉 Inspire 位，于是"没抛出去"和"抛了但被归一化"从读数上完全同形**，
本任务为此多绕了好几轮。凡是判断占位状态的指纹，一律打原始状态字。

### 五、闭环验证口径

```
[CATCH] anyhit=1                                  ← 捕获器认领到占位
[BCR] pack hits=1 out=8                           ← 进了固定容量槽
[BCS] in bcr sz=128 n=8                           ← 送达构建节点
[BKC] bcr n=8 valid=1                             ← 构建侧解析到一个有效项
[BKA] i=0 key="BCR" slmsz=256 mapn=4              ← SLM 完整
[BBS] pre-factory → [BBI] sec-ok → [BBS] rel-factory
```

修前是 `sz=4 n=0 / valid=0 / addnode-none`。

### 六、时序不是损坏：`outsz=4` 与 `outsz=128` 并存

开了 `QA_DIAG_EES=1` 后同时看到：

```
[EES] read ssi=73 k=BCR outsz=4      ← 捕获器写入之前
[EES] put  ssi=73 k=BCR vsz=128      ← 捕获器写回
[EES] read ssi=73 k=BCR outsz=128    ← 写回之后立刻读，长度正确
```

**同一条 Put/Read 都正确，`4` 只是"更早的那一次"**。判据：
同一键的多次读写长度不一致时，先按**行号**排序看时序，不要立刻怀疑 EES 读写不一致。

### 七、性能：别让"僵局"空转到轮数上限

`[ASQ] same=112 seq 不动` + `[FIN] done R=511` + 单步 16 秒，
全部耗在"零派单、零在飞、业务链非空"的空转上。旧早退只认"在飞 PD"，
这种僵局会一路转满 512 轮。加一条 `[PID] idle-break`（8 轮无进展即让位）后
仍然保持在 13–15 秒，且不再掩盖真正的等待。

### 八、放宽判据要配限流，否则代价爆炸

把扫描判据从"等号"放宽成"带标志位"后第一次拿到了 `anyhit=1`，
但单轮从 15 秒涨到 **156 秒**——大量占位被同时捕获、同时构建。
**判据宽化必须同时给"每轮捕获/构建上限"**，否则一次 step 里会排队构建几十条子链。

---

## 构建段闭不上的原因：Engine 在算子间被深拷贝了

捕获链修好之后 `[BCS] in bcr sz=128 n=8`、`[BKC] bcr n=8 valid=1` 都正常，
但工厂一个节点都没产出来。这条链要按**从后往前**读，才会一次定位到：

```
[BBI] remnode pk=0 sz=0 first=57005 add=1     ← 工厂确实建了 1 个节点
[RPLS] bounds ... san=0 spn=0 ... add=1        ← 解法里 AddNode 有 1 项
[RPLS] s=4 ap=0 pa=0 aadd=0 padd=0             ← 但收集到的新增节点是 0
```

### 判据：`aadd` 与 `add` 不一致 = 边界索引收集失败

`SolutionReplace` 不直接遍历 `Solution_AddNode`，而是先读
`Solution_Information.SL_APNode.SL_SecoundMapANode` 这一层**边界索引**，
再按索引去 AddNode 里取值。`san=0` 说明边界索引是空的，于是 AddNode 有内容
也一条都收不到。

边界索引由 `SolutionFactory` 在 `AskAddress` 之后构造。往上一层继续追：

```
[BBS] askaddr → [C2ND] end=1 page=16 addn=0    ← 图2 只有 1 个节点，没有子图
```

`end=1` 是**正确**的：`ParadigmArithStep` 的图1/图2 各只有 1 个节点
（`替换 MathUIntAdd`），所以 `addn=0` 不代表出错。真正的异常在更前面：

```
[ACM] rebind old=... new=... oldok=1 newok=0
```

`newok=0` 意味着**引擎里的 QuestionMap 本身不是合法序**。再往上一层：

```
[BKA] s6 engsz=16 qfmsz=0 slmsz=7 eesz=7 crsz=0
```

`qfmsz=0`：传进构建节点的 Engine，它的 `[KRSPDZ_QuestionMap]` 槽是空的。

### 根因：`ServiceRouteDomain` 对 Engine 用了 `DeepCopyElementFunction`

```cpp
DeepCopyElementFunction(GetEleOrder(Domain, 2), EngC);   // Engine 是异构树
```

`DeepCopyElementFunction` 会按**元素序**解释源缓冲。Engine 的每个子槽
（QuestionMap / SolutionManager / EES / ACM）形状都不同，逐槽深拷之后
得到的是"描述符还在、内容已空"的空壳——`qfmsz=0` 就是它的直接读数。
地址分配器随后拿这份空 QFM 去 `ExpandQuestionFlowMap`，申请不到地址，
边界索引为空，AddNode 收不到，最终 `addnode-none`。

**通用判据**：**异构树（各子槽类型不同）只能以视图（`|=`）传递，不能深拷贝。**
只有形状已知的扁平序才适合深拷贝。这条和之前踩过的
"`DeepCopyElement` 在路由 SLM 上 AV"是同一个规矩的两次实例。

### 本轮的状态

已把 `ServiceRouteDomain` 里那段深拷贝改成视图传递，但**改完 `post` 直接失败**
（`ok=False`，`[SEH] 0xC0000005 @ SelectBootstrapSolutionDictionariesManager ←
BootstrapPostInspireQuestion`）——投递路径本来就有一处未修的 AV，
Engine 改成视图后它被提前触发。为避免用一个没验证的改动覆盖已验证的进度，
本轮**已回退**，基线保持：`ok=True`、11–12s/轮、`anyhit=1`、`bcr sz=128 n=8 valid=1`。

### 下一步的确定顺序

1. 先修 `BootstrapPostInspireQuestion` 里 `SelectBootstrapSolutionDictionariesManager`
   的 AV（它让整个 `post` 返回失败，也是改 Engine 传递方式的前置条件）。
   该函数已有 `ProbeEmpty >= ProbeEnd` 与"页表空序"两道形状闸，
   剩下的入口是 `Domain[1]` 非 BSDM 形状——应在进入二分前加
   `BSDM_Parameter` 子槽数与 `BSDM_Order` 页数的形状闸。
2. 再启用 Engine 视图传递，验证 `qfmsz>0`、`san>0`、`aadd>0`。
3. 最后看子图节点是否落地（`[BKC] nodes key=... a=..(ante=..,st=0x2)`）。

---

## 投递路径的 AV：一处失败会让整个沙盒"看起来死了"

### 症状

`布防+登记+投递 ok=False`，之后每轮 step 只用 0.2–0.3 秒、`finished=None`，
日志尾部只有 `[STPF] exit crumb=2(step-mtx)`。**这组读数看起来像"引擎没起来"，
实际是投递那一次 AV 之后，`gSandboxStepMtx` 再没被正常释放过。**

### 定位手法

1. `ok=False` 时先看 `svc_engine_crash.log` 里的 `[SEH]` 栈（不是 `daemon_err.log`）。
   本轮栈顶依次是：

```
Q_A::SelectBootstrapSolutionDictionariesManagerFunction+0x8F
Q_A::BootstrapPostInspireQuestionFunction+0x2060
Q_A::ServiceSandboxTaskPostFunction+0xF94
```

2. 改完之后重跑，**栈会移到下一处**：

```
Q_A::BootstrapBranchCandidateSelectFunction+0x250
```

   这说明"一次只修一处、看栈往前挪"是可行且必要的节奏——
   投递路径上有一串"假设形状正确"的地方，逐个都会 AV。

### 根因（两处）

- `SelectBootstrapSolutionDictionariesManager`：只验了 `Domain[1]` 非空，
  就去读 `BSDM_Parameter` / `BSDM_Order` 的子槽。借用的 BSDM 视图若已释放，
  这里就是野偏移。
- `BootstrapBranchCandidateSelect`：`BootstrapEmptyParentDictionariesTest`
  只验**三个顶层子槽存在**，不验**子槽里有多少项**。于是
  `GetEleOrder(BEPD_Parameter, BEPD_End)` 在短序上越界，
  `I / (PageSize*OrderSize)` 在空页表上也能整除出页号再解引用。

### 通用判据：形状测试 ≠ 槽位够用

`XxxTest(Ele, XxxSet)` 返回 true 只代表"这是那个类型"，**不代表
你要读的那个下标存在**。凡是下钻两层以上，必须同时验：

```cpp
ElementOrderSetTest(E, ElementOrderSet)      // 是对应类型
&& E.KeySpace != nullptr                     // 有缓冲
&& GetEleOrderSize(E) > 目标下标              // 这一槽真的存在
&& GetEleOrder(E, 目标下标).KeySpace != nullptr
```

`{}` 这种两元素空序会通过第一条和第二条，然后在第三条上翻车。

### 顺带修掉的同类

泵自己的诊断（`[PRE]` 前缀的 prefetch 采集、`[FIN]` 末尾的 finchk）
也在无形状校验地遍历 QuestionMap，同样的 AV 会以
`[STEPAV] crumb=40(prefetch)` / `crumb=63(finchk-done)` 出现。
**诊断代码崩掉和被测代码崩掉外观一样**，所以诊断路径同样要加闸。

### 本轮状态

`ok=True`、10–11s/轮、`anyhit=1`、`[BCS] in bcr sz=128 n=8`、
`[BKC] bcr n=8 valid=1`、`align_check WARN 0`。

### 仍未闭合

`[BKA] s6 qfmsz=0`：构建节点拿到的 Engine 里 QuestionMap 是空的，而
`[RTDE] in qfm=3 | out qfm=10` 证明 `ServiceRouteDomain` **传出去的 Engine 完全正常**。
两者之间只隔一次脚本层传参，因此嫌疑落在
"`Engine` 作为函数输出槽被复用/被 `ZeroElementFunction` 清过"上——
下一步应在 `BootstrapBuildKeyedSolution` 入口打印
`Domain.KeySpace` 与 `Domain[2].KeySpace` 的地址，和 `[RTDE] out` 的地址对比，
判断是同一个对象被清空，还是根本不是同一份。

---

## 构建节点的 Engine 参数被换成了另一个 EES 项（未闭合，证据已收齐）

### 症状

`[BKA] s6 engsz=16 qfmsz=0` —— 构建节点拿到的 Engine 里 QuestionMap 是空的，
于是地址分配器 rebind 失败（`newok=0`）、边界索引为空、`aadd=0`、`addnode-none`。

### 定位手法：把同一个参数的地址前后对照

在算子的输出侧和下游的入口侧各打一条 **KeySpace 地址 + 尺寸**：

```
[RTDO] out engks=0000019542274940 engsz=160 qfm=3
[BKE]  in  engks=0000019543286150 engsz=256 domks=000001954264BF40 qfm=0
```

**地址不同、尺寸也不同**（160 vs 256），这就直接排除
"同一个对象被清空"，锁定为"取到了另一个对象"。

### 关键旁证

```
[PDG] node=1 mi=BootstrapConstructSolution  k0=FE01 k1=02 got sz=160 ord=1   ← 正确
[PDG] node=3 mi=BootstrapBuildKeyedSolution k0=FE01 k1=424B446F6D00 ...       ← 没有 k1=02 这一项
```

同一次运行里，`{FE01, 02}`（Engine 叶子）在前一个节点上取值**完全正确**
（160 字节、合法序），而下一个节点的叶子绑定里**根本没有这一项**。
两个节点用的是同一个参数名、同一个超索引。

`engsz=256` 恰好等于路由表里 `DbgLoop` 那一项的大小——即"取到了路由表本身"
而不是 Engine。

### 因此可以排除的方向

- 不是 `ServiceRouteDomain` 传坏了（`[RTDO] qfm=3/10` 证明传出去是好的）
- 不是 `DeepCopyElementFunction` 把异构树拷空（改成视图传递后现象不变）
- 不是 EES 读写不一致（同一 `{FF00, 名称}` 的 Put/Read 长度一致）

### 下一步的确定动作

在 `BootstrapBuildKeyedSolution` 入口打印**整个 `Domain` 的全部槽**
（每槽 `Size` + `KeySpace` + 前 8 字节），确认：

1. `Domain[2]` 到底是什么（是不是那个 256 字节的路由项）；
2. `Domain[1]`（BKDom）与 `Domain[0]`（BCR）是否也被同样错位；
3. 若三者都错位一格，问题在**脚本层参数绑定**（`.pi` 的
   `Engine SuperIndex 2 Unlimited Common` 与 `BKDom String ... Unlimited`
   同名槽复用）；
4. 若只有 `Domain[2]` 错，问题在 `Unlimited` 参数的超索引重写。

---

## 构建段闭合成：三个"每步都成功、什么都产不出"的缺陷

捕获链修好后，构建仍然产不出节点。这一轮的三个根因有一个共同外观：
**每一步都成功、占位被消费掉、却没有子图出现**。
这类问题的定位不能靠读某个函数的返回值，只能靠"把域的形状普查一遍 +
把边界索引的尺寸打出来"。

### 一、形状普查探针（比任何逐个猜测都快）

在构建入口一次性打印 `Domain` 的**全部槽**：

```
[DOMX] n=3: [0 sz=4 b0=42] [1 sz=256 b0=08] [2 sz=160 b0=30]
```

三个槽的尺寸各不相同，直接就能判断"哪个槽是 BCR / BKDom / Engine"，
而不必猜"是不是绑定错位了"。**这一步直接否掉了上一轮的假设**
（我当时以为是 `{FE01,02}` 这个键取错了 EES 项）。

### 二、判别器必须"足够特异性"

`Engine` 的定位原来是 `Domain[Size-2-FlagCount]`，在
`{BCR, BKDom, Engine}` 形态下取到的是 **BKDom**。
而我第一版修法用 `KRSPollingDrivenZeroTest` 判别，结果：

```
[DOMG] domsz=3 flags=0 A(1)=1 B(2)=1
```

**两个槽都通过**——因为那个 Test 的实现就是
`ElementOrderSetTest(Ele) → return true`，任何序都算引擎。
正确判据是"这一槽里有没有 QuestionMap 这个子序"：

```cpp
LooksLikeEngine(i) = 槽是序 && 有 KeySpace &&
                     size > KRSPDZ_QuestionMap &&
                     子槽[KRSPDZ_QuestionMap] 是合法序 && size >= 3
```

**通用教训**：`XxxTest` 若是"只要形状对就返回真"，它就不能用来
**区分**两个同形状的不同语义槽。要区分，必须找一个**结构上独有**的子槽。

### 三、`ConstructAP` 被当成了"可选改写"，其实是"必须有"

```cpp
if (ConstructAP) {
    SolutionLanguageExplainManagerConstructAPNodeOrderFunction(...);
}
```

海报路径（根级挂载、无父节点可摘）传 `ConstructAP=false`，
于是 `SL_APNode` **从来没被构造过**。而它是 `SolutionReplace`
找到"新增了哪些节点"的唯一入口：

```
[RPLS] bounds ... san=0 spn=0 ... add=1     ← AddNode 有 1 项
[RPLS] s=4 ap=0 pa=0 aadd=0 padd=0          ← 但收集到 0
```

修法：**无条件**构造边界序，`ConstructAP` 只决定它是否可被就地改写。
修完立刻变成 `san=1 spn=1` / `aadd=1`。

**判据**：`add`（AddNode 内容数）与 `aadd`（收集到的数）不一致时，
问题一定在**边界索引**，不在工厂。

### 四、读数字段的单位陷阱（又一次）

`GetEleOrderSize(Engine)` 返回的是**元素个数**（`Size/16`），
`Engine.Size` 是**字节数**。`engsz=16` 与 `engsz=160` 是同一份数据，
`qfmsz=0` 与 `qfm=10` 才是真正的区别。两者混着读会得出"尺寸不一致"的假结论。

### 五、当前状态与下一步

```
[RPLS] bounds fan=0 fpn=0 san=1 spn=1 apb=1 rmv=57005 add=1
[RPLS] s=4 ap=0 pa=0 aadd=1 padd=0
[RPLA] i=0 idx=0 addr=8          ← 新节点地址
[INJ]  addr=8 st=3 ... mi=ParadigmArithStep
```

新节点地址 **8 与占位节点地址相同**，且 `rmv=57005`（RemoveNode 为空）——
海报路径传的是 `EmptyNodeAddress`，于是"只加不减"，新节点顶在占位的位置上。

下一步：把投递得到的真实占位地址作为 `RemoveNode` 传给
`BootstrapBuildInspireSolution`（`BootstrapPostInspireQuestion` 已经知道它，
就是 `Range` 里的新地址），让替换变成"摘除占位 + 新增子图"。

---

## 输出槽"人人都取到不同值"：先比时序，再查拷贝

构建段修到 `san=1 spn=1`、`aadd=1` 之后，仍有一步取不到正确参数。读数：

```
[PDG] node=3 BootstrapBuildKeyedSolution  k1=424B446F6D00(BKDom)  got sz=6  ord=0
[PDG] node=7 BootstrapBuildKeyedSolution  k1=424B446F6D00(BKDom)  got sz=48 ord=1
[RTD] out3 bcr=4 bkdom=256(n=16) eng=160
```

**同一个参数名、同一个超索引，三个节点取到 6 / 48 / 256 三种尺寸。**

### 判据：先看行号顺序

`node=3` 的读取在 6404 行，而算子的 `[RTD] out3` 在 6430 行——
**读发生在写之前**。一旦按行号排序，这条立刻定性为**时序**，
不需要再怀疑深拷贝、别名、绑定这三条路（本轮前两次都是在这三条上白跑）。

### 输出槽写入的时机

`ServiceRouteDomain` 的 `Range` 是脚本输出槽，而它的消费者在**同一轮更早**
就被 AllotPD 派生并读走了槽里的旧值。表现是"算子明明算出 256，
下游却拿着 6 去构建"，而且每个节点拿到的值都不一样。

### 通用手法：给"同一个参数"建立多点对照

同一个参数名在多个节点上取值时，打 **`{指针, 字节数, 元素数}` 三元组**：

```
[PDG] name=Foo k1=<hex> got sz=<bytes> ord=<isOrder>
```

- 三者都不同 → 时序（本轮）
- 地址相同、内容被清 → 别名被 Zero
- 元素数相同、字节数不同 → 单位误读（`Size` vs `GetEleOrderSize`）

**不要只打尺寸**：`sz=6` 与 `sz=48` 看起来像两个不同的对象，
但只有加上 `ks=<指针>` 才能判断"是同一块内存被换，还是根本不同对象"。

### 本轮其他确认项

- 海报路径（`InspireTaskPost`：图1 空、图2 单 `BootstrapInspireTask` 节点）
  的 `RemoveNode` 应取自 `Range` 的真实落点；此前传空数组，替换退化成
  "只加不减"，新节点与占位同址。
- `SolutionReplace` 的 `[RPLA] i= idx= addr=` 是判断"新节点地址是否有效"的
  唯一直接读数；`addr` 与 `[INJ] addr=` 相同即代表发生同址覆盖。

---

## 探针自身的两个陷阱：全局配额 与 行尾符

### 一、全局配额造就的"盲区"

`[PDLS]` 原来是 `static unsigned int s_Pdm = 0; if (s_Pdm < 24)`。
24 次**全局**配额会被先跑的节点吃光，于是：

```
[PDLS] tree node=6 mi=ServiceRouteDomain i=0..3      ← 只有 4 条
[PDG]  node=6 mi=ServiceRouteDomain k1=424B446F6D00  ← 却有第 5 条
```

我据此判断"这个节点只有 4 个输入"，实际上第 5 个叶子根本没被打印。
**这是本任务第五次被自己的探针误导**，前四次分别是 `strings` 判非 ASCII、
`fprintf` 求值顺序、哨兵默认值、掩码吞标志位。

修法：配额必须**按节点（或按调用点）**分配：

```cpp
static std::map<unsigned int, unsigned int> s_ByNode;
unsigned int& s = s_ByNode[当前节点地址];
if (s < N) { s++; ... }
```

**判据**：凡是"某个东西明明存在但日志里没有"，先算一下配额是否已被前序调用吃光。

### 二、被行尾符污染的提交

用 Python 的文本模式 `open(..., 'w')` 写回 C++ 源文件时，
原文件的 CRLF 会被统一改写成 LF，`git diff` 于是显示

```
1 file changed, 1463 insertions(+), 1459 deletions(-)
```

**这会把一次 6 行的改动伪装成一次全文重写**，既没法 review，也可能在
CRLF 敏感的构建里引入意外。

正确做法：读写都用二进制，并显式保留 CRLF：

```python
b = open(p, 'rb').read()
b = b.replace(old_bs_with_crlf, new_bs_with_crlf, 1)
open(p, 'wb').write(b)
```

提交前先看 `git diff --numstat`：如果增删数接近文件总行数，就是行尾符问题，
用 `git checkout --` 还原后重做，**不要**提交它。

### 三、`[PDLS]` 与 `[PDG]` 不是同一处

- `[PDLS]` 在**输入**域（`QuestionTreeNode`）的逐项循环里打，条数 = 输入叶子数。
- `[PDG]` 在**单叶子解析**分支里打，每次"成功解析一个叶子"一条，
  包括收尾阶段对**输出**槽的解析。

所以两者条数不等是正常的，**不能拿条数差当作"输入缺失"的证据**。
要判断输入是否完整，只看 `[PDLS]` 的 `i` 是否从 0 连续到现在。

---

## 链路最后一段：算子期望的域形状与脚本传的形状不同

按地址顺序把一轮派单列出来，整条链的形状就一目了然：

```
[ALOV] a=1 BootstrapConstructSolution      → a=3
[ALOV] a=3 BootstrapBuildKeyedSolution     → a=5      ← 消费者
[ALOV] a=5 BootstrapConstructSolution      → a=6
[ALOV] a=6 ServiceRouteDomain              → a=7      ← 生产者
[ALOV] a=7 BootstrapBuildKeyedSolution     → END
[DOMX] n=0 dks=... dsz=6                              ← a=3 收到 6 字节裸序
```

### 三个同时成立的事实

1. **派发顺序按地址递增**（a=1→3→5→6→7），不按依赖。所以 `a=3`
   在产出它的 `a=6` 之前就跑了——读到的是上一代残留值（`sz=6`）。
2. **`a=3` 的输入叶子只有 2 个**（BKDom / Produced），所以它的
   Domain 是 6 字节；而算子 `BootstrapBuildKeyedSolution` 的
   Domain 结构是 `{BCR, 键,SLM ×N, Engine, ACM}`（≥5 项）。
   → `[DOMX] n=0 dsz=6` 就是这个空壳域。
3. **脚本 `.lan` 里这条边写的是单参**：

```
BootstrapBuildKeyedSolution
BKDom
Produced
```

### 判据：算子签名与脚本实参必须逐项对齐

节点收到的 Domain 由**脚本实参表**构造，不是由算子签名构造。
当两者形状不一致时，算子内部按签名取 `Domain[2]` 当 Engine，
实际拿到的是别的东西——**且没有任何一方报错**，因为每个槽单独看
都是一个合法的 Element。

检查方法：把算子的 Domain 结构写下来，和 `.lan` 那一行的实参逐个对：

| 算子 | 期望 Domain |
|---|---|
| `BootstrapBuildKeyedSolution` | `{BCR, 键,SLM ×N, Engine, ACM}` |
| `BootstrapConstructSolution` | `{BCR, Engine, ACM}` |
| `ServiceRouteDomain` | `{BCR, DbgRoutes, Engine, ACM}` |

`ServiceRouteDomain` 的输出被设计成"压缩后的单个 BKDom"，
而 `BootstrapBuildKeyedSolution` 期望的是**展开的多键对域**——
这两个接口从未对齐。要么让 `ServiceRouteDomain` 输出展开域，
要么让 `BootstrapBuildKeyedSolution` 接受压缩域（后者更符合
`.lan` 现在的写法，也符合 `[RTD] out3 bcr/bkdom/eng` 的交付形状）。

### 这一步之前的账已全部结清

```
[RTD] routes n=16 valid=16 badshape=0        ← 路由表可读
[CATCH] anyhit=1                             ← 捕获器认领
[BCS] in bcr sz=128 n=8 / [BKC] valid=1      ← BCR 送达
[RPLS] bounds san=1 spn=1 / aadd=1           ← 边界索引有内容
[DOMG] A(1)=0 B(2)=1                         ← Engine 槽定位正确
```

只剩"压缩域 vs 展开域"这一处接口不匹配。

---

## 路线 A 落地：让消费者接受压缩域

### 做法

在 `BootstrapBuildKeyedSolution` 的**参数解析之后、取槽之前**，
把压缩域就地展开成一个本地展开域，再让后续全部取槽走它：

```cpp
Element& WorkDomain = CompactDomain ? ExpandedDomain : Domain;
unsigned int DomainSize = GetEleOrderSize(WorkDomain);
// 之后所有 GetEleOrder(Domain, X) → GetEleOrder(WorkDomain, X)
```

展开规则：

```
[0]      ← 压缩域[0]（BCR，深拷贝）
[1..2n]  ← 压缩域[1]（BKDom）的 2n 个子项，按原顺序搬
[1+2n]   ← 压缩域[2]（Engine，视图）
[2+2n]   ← 空（ACM，压缩域不携带）
```

### 判据必须特异，不能只看长度

`DomainSize == 3` 单独**不够**：展开域的 n=1 形态也是 3 项
`{BCR, 键, SLM}`。区分它们只看一个事实——

> **展开域的 `[2]` 是 SLM，压缩域的 `[2]` 是引擎。**

而"是不是引擎"的唯一可靠判据是"有没有 QuestionMap 子序"。
这与之前那次 `KRSPollingDrivenZeroTest` 判别失效是同一类教训：
**同形状的不同语义槽，必须靠独有的子结构区分。**

### 缺槽要显式降级，不要硬取

压缩域没有 ACM。原代码无条件
`GetEleOrder(AddressCreater, ACM_QuestionFlowMap)`，
对空元素就是野偏移（实证 `[AMD] av=0xC0000005`，
`[BKW] acmks=nullptr acmsz=0 acmn=0` 紧挨在它前面）。

修法：分配器不可用时**跳过重绑**并抛出，让下游 `AskAddress`
走"无分配器"分支——而不是把它当引擎乱写。

### 验证读数（本次）

```
[BKE] expand compact n=8 -> domsz=19          ← 展开成功
[BKA] s6 engsz=10 qfmsz=3                     ← Engine 正确（此前恒为 0）
[BK] enter domsz=19 flags=0 pairs=8 bcr=0     ← 8 组键对就位
[RTD] routes n=16 valid=16 badshape=0
[RTD] out3 bcr=128 bkdom=256(n=16) eng=160
```

`qfmsz=0`、`rebind newok=0`、`[AMD] AV` 三个症状同时消失。

### 仍然存在的两处（不是本路线的问题）

1. `[BKA] enter domsz=0` —— 有一次构建收到空 Domain，
   是"没有 Key 的调用路径"，需调用方保证至少传一个键。
2. `[PDG] node=7 ... BKDom got sz=6` —— 消费者仍可能先于
   `ServiceRouteDomain` 被派发（按地址顺序派单），读到上一代旧值。
   这属于编排层，需要给共享输出槽加"已产出"门控。

---

## 前驱门控的第一个豁免：`gPDZRoundDoneN != 0`

### 症状

一轮里消费者先于生产者被派发，读到共享槽的上一代值：

```
6400  [GATE] ...                     ← 旧口径根本没打这条
6401  [ALOV] a=2 ServiceRouteDomain  ← 生产者
6412  [RTD] bcr-in sz=0              ← 消费者（a=1）先跑，读到空
```

### 根因

```cpp
if (gPDZRoundDoneN.load() != 0 &&      // ← 只要这一步还没落定任何节点，就整段跳过
    ElementOrderSetTest(...AntecedentQuestionOrder...)) { ... gating ... }
```

`gPDZRoundDoneN` 统计"本步已落定的节点数"。它非零之前，
**本步第一个被派发的节点永远不受前驱约束**——而"第一个"恰恰是
最容易踩到未产出槽的那个。

### 修复

去掉那个前置条件，只要有前驱就判：

```cpp
if (ElementOrderSetTest(...AntecedentQuestionOrder...)) {
    ... if (PdZRoundHit(前驱地址)) { 拦下，留给下一步 }
}
```

### 验证

一轮派发从"消费者夹在生产者中间"变成"只派生产者"：

```
[GATE] hold a=1 mi=BootstrapConstructSolution doneN=2
[ALOV] a=2 ServiceRouteDomain            ← 生产者照常派
[GATE] hold a=3 mi=BootstrapBuildKeyedSolution doneN=3
[GATE] hold a=5 mi=BootstrapConstructSolution doneN=3
[ALOV] a=6 ServiceRouteDomain
[GATE] hold a=7 mi=BootstrapBuildKeyedSolution doneN=4
```

**门控指纹一定要打**：`[GATE] hold a=... doneN=...` 是判断
"门控到底有没有生效"的唯一直接读数。没有它，"顺序仍然不对"
分不清是门控没生效、还是生效了但别处又把它放行。

### 仍未闭合（下一环）

门控修好了，但 `a=2` 仍然读到空 BCR：

```
[BCR] pack hits=1 out=8 ks=...A40DB0    ← 捕获器写出 128 字节，到的是它自己的 Range
[RTD] bcr-in sz=0                      ← 生产者读的是 EES 项，还没被写回
```

捕获节点的 `Range` 只在**该节点退役**时才 put-back 到 EES
（`[RET] put-back ... rsz=128`）。所以下一步要么让产出型节点在
返回前就把共享槽写回，要么让捕获节点的消费者等待"该项已写回"
而不是"该节点已落定"。

---

## PD 轮次门控与"落定"的真实语义（实测，推翻三版旧假设）

一次 `step` = 一层。派单在 `[FIN] done` **之前**，而所有叶写回与
`[MKRDY]` 在 `[FIN] done` **之后**。这条时序决定了几件事：

1. **不能只用 `PdZRoundKeyReady`（"输出已写回"）当门控判据**：它在派单段
   恒为假，任何有前驱的节点被永久拦住（`[GATE] hold ... pN=hit1/rdy0`
   每轮重复，泵 R 一路空转到几百）。
2. **也不能只拦"前驱本轮已落定"**：那样"前驱本轮还没跑"会被当成"已经好了"
   而放行，消费者读到共享槽初值并写回，槽被砖化
   （`[RTD] bcr-in sz=0` → `bcr=4` → 下游 `[BCS] in bcr sz=4 n=0`）。
3. **正确判据是三层的并集**：`PdZRoundHit(p)`（本轮刚落定）
   ∪ 前驱状态 ∉ {Processed, Success, Tractable, Zero}
   ∪ `!PdZRoundKeyReady(p)`（从未写回过）。

**"落定"状态集必须全局统一**。本轮有四处各自维护：
`[PROM]` 的晋升判据、派单门控、`SettleCatchItem` 的 `Claimable`、
捕获扫描的 `IsInspire`。任何一处少一个状态，链就在那一处静默停摆，
而且在别处看都是"正常"。改一处必须同时审另外三处。

**被替换掉的地址要显式补 `PdZRoundMarkKeyReady`**。`SolutionReplace` 消费掉
的占位地址再也不会写回，`rdy` 恒 0。在
`SolutionReplaceKRSPollingDrivenFunction` 里对 `Solution_RemoveNode`
的每个地址补一次标记，否则替换产物（如 `MathUIntAdd`）被自己的前驱拦住：
`[PRED] a=0 p=8 st=0x2 rdy=0` 每轮重复。

**机件节点不是数据生产者**。`KRSPollingDrivenZero*`（Recycle/BackPush/
Destruct 等）常驻 `0x7`，永不落定成 Processed/Success。把它们当图内前驱
会让后继永久等待：`[PROM] blk a=0 ante=9 ast=0x7 ami=KRSPollingDrivenZeroRecycle`。
`[PROM]` 与门控都要按 MI 前缀排除。

**`gPDZRoundDoneN` 的清零时机**：每次泵迭代前清一次（一次 step = 一层）。
只在泵入口清会让第一次拦截后 `hit1` 一直残留，后续几百次迭代全部空转。

**判读链归属用 `[HEADSX]`**：`trF`/`trE` 是 Tractable 链头/尾。
出现 `trF=2 trE=1` 而目标节点是 `a=0`，说明该节点被孤立在链外——
链头管理（`AddQuestionFlowMap` / `LinkX` / `RemoveQuestionFlowMap`）
没能把新晋升节点接到头。这类"节点存在、状态也对、就是不在链上"
只能靠 `[HEADSX]` + `[BL] trhead` 两者对照才能看出来。

---

## 多方 QFM 不一致：同一时刻可能有三份 end 相同的图

`[ALLOTQ] ks=<A> end=9 ps=16 head=4` 与
`[HEADSX] ks=<B> trF=4 trE=7 end=9` 同时出现、`end` 相同而 `ks` 不同，
说明系统里并存多份"业务图"对象：派单读 A，`[BL]` 链诊断读 B，
捕获登记写 C。表现为**节点明明在链头（`[BL] trhead a=0 st=0x2`）
却零派单（`[ALLOTQ] head=4`）**，而两边日志各自自洽。

判读方法：给每处 QFM 消费点打 `ks=%p end=%u`，把
`ALLOTQ`（派单）、`HEADSX`（链头）、`[QN] bend/rend`（步进）三处并排看。
**同一个逻辑图在不同消费点出现不同 `ks` = 有多份实例在跑**，
任何"链头/状态都正常却不派单"的问题都要先排除这一项。

**同时要清理的旧假设**：

- `PdZRoundKeyReady`（"输出已写回"）不能用于跨轮门控：写回在
  `[FIN] done` 之后，而该表每次泵迭代开头清零 → 每轮都读 0。
  只用状态判据（`Processed/Success/Tractable/Zero` 之外都算未落定）。
- 形状预检必须**放在"是否真有前驱序"判断之内**。放在外面会让
  无前驱的源头节点（捕获器）每轮被跳过，`[CATCH]` 一次都不打印，
  整链死锁——这是本轮代价最大的一次回归。
- 遍历前驱槽时上界要取 `min(项数, Size/sizeof(Element))`：
  残留描述符会虚报项数，多走一步就解引用已释放页（`[GV] av=0x28`）。

---

## 诊断日志的限流会伪造"分支没执行"

本轮最贵的两个误判都源自这一点：

1. `[ALOE]`/`[GATE]`/`[ALOI]` 用 `static unsigned int s_X < N` 限流。
   前 N 条被早期节点占满后，**目标节点永远不打印**，
   看起来与"它没走到这一行"完全一样。判断"某节点是否到达某分支"时，
   限流必须按 MI 前缀豁免（例如 `IsCatch` 命中时无视计数），
   否则会把"没打印"读成"没执行"。

2. 在已经 `ZeroElementFunction(TractableNode)` 之后再去
   `GetEleOrder(TractableNode, MapInformation)` 取 MI，
   得到的是 `KeySpace=nullptr`，于是豁免判据恒假。
   **MI 必须在节点清零之前取好并缓存**（`[DISP1M]` 就是为此加的）。

**判读顺序**（每步都要有节点清零前的读数）：
```
[ANST]  a=? ok=? st=0x? nks=? nsz=? nn=?   ← 槽读得出、状态可读
[DISP1] a=? ok=? st=0x? insp=?             ← 进入 Tractable 分支
[DISP1M] a=? mi=?                          ← 节点身份（清零前）
[PP0]/[PP1] a=? p=?                        ← 前驱地址解析
[GATE] hold / [DISP2] reached-dispatch     ← 是否被拦 / 是否真派单
[PDLS] tree node=? / [PDT0]                ← PD 是否真的构造了参数树
```
本轮终态：`[DISP1M] a=4 mi=DbgCatchKeyedPending` 成立，
`[PP0] a=4` 不存在（无有效前驱），`[GATE] hold a=4` 不存在（未被拦），
但 `[PDLS] tree node=4` 也一条都没有 ——
**派单已到达，PD 构造立即失败**（`PDMOk=0`，节点回退）。
下一处要查的是 `PDMainGuarded` 在捕获器节点上的构造失败原因。

---

## "一步一层"必须显式传播：被挡下的前驱，其消费者也要挡

只按"前驱状态是否已落定"判断是不够的。`TraUntractable`（0x7）在
`Replace` 落地时会被归一成 `Tractable`（0x2），于是：

```
[GATE] hold a=1 mi=BootstrapConstructSolution p0=hit1   ← a=1 本轮被挡，没跑
[PP1]  a=2 p=1 hit=0                                    ← a=2 读 a=1 状态=0x2
                                                          → 判"已落定"→ 放行
```

结果 a=2 在同一轮抢先跑，读到空 BCR（`[RTD] out1 bcr=4`），
整条构建链在零值上跑完。

**正确做法**：维护"本轮被门控挡下的地址集合"，消费者若发现自己的前驱
在其中，就一起延后。这样每次 step 严格推进一层，
`doneN` 与 `hit` 的语义才对得上。

## 被 Replace 消费掉的地址会污染后续节点的前驱表

占位被替换后，它的**原地址不再代表任何节点**，但该地址会残留在
之后构建出来的节点的前驱序里（新节点是从父方案的图克隆的，
前驱表按原图写死）。

门控拿它去 QFM 里解析，会抛 C++ 异常（`0xE06D7363`），
`PDMainGuarded` 接住返回 0，节点每轮派单失败：
```
[PP1] a=0 p=8 hit=0
[PDMX] seh code=0xE06D7363     ← 重复上千次
[BL] trhead a=0 st=0x2 mi=MathUIntAdd   ← 永远停在 Tractable
```
**修复**：`SolutionReplace` 时把 `ARemove[]` 里的每个地址登记到
"已消费"表，门控遇到直接跳过。
注意 `Solution_RemoveNode` 存的是**节点序号**而非 QFM 地址，
必须用解析后的 `ARemove[]`（实测直接读前者得到 `[RMRK] rmn=1: 16`，
而真正的占位是 a=8）。

---

## 沙盒参数注入的两个独立读数：`dom` 与 `rng`

`DbgSeedSandboxTaskVars` 的 `[VARSEED] tag=? dom=? rng=?` 是判断
"参数注入到底走到哪一步"的唯一分界：

```
[VARSEED0] tag=ParadigmArithStep spok=1 spn=2 argsn=2   ← spec 有效、参数就绪
[VARSEED]  tag=ParadigmArithStep dom=2 rng=0            ← 只注入了输入侧
```

- `dom` = spec 的 `DomainTree` 叶子数（方案的输入参数），
- `rng` = spec 的 `RangeTree` 叶子数（方案的**输出槽**）。

`dom>0, rng=0` 的含义很具体：**输入值灌进去了，但输出槽没有被纳入绑定**，
所以结果永远不会被读回（`OperandResult present=False`）。
这不是"注入失败"，也不是"算子没跑"，而是 spec 的 Range 侧为空。

`rng=0` 时往下查 `DbgRouteFindSpec` 里
`DeepCopyElementFunction(GetEleOrder(SNode, RangeTree), GetEleOrder(*SpecOut, 1))`
——`SNode` 是 `.lan` 图1 的节点模板，它的 `RangeTree` 直接来自编译期。
输出参数若声明为 `Login`，语义是"运行时登录后才有槽"，
编译期 `RangeTree` 可以为空，此时必须在注入阶段按 `.pi` 的
输出名补建槽，否则整条链跑到最后一步仍然取不到结果。

**判读顺序**：`[VARSEED0] spok/spn/argsn` → `[VARSEED] dom/rng` →
`[BL] trhead a=? st=0x? mi=<目标算子>`（算子是否真的被派单执行）。
三者齐全才能说"注入成功"或定位到"输出槽缺失"。

---

## `Solution_RemoveNode` 里存的可能是 0，而不是占位地址

`[RMRK] n=1: 0` 的含义是：移除表**有 1 项**，但那项的值是 `0`。
它不是"占位在地址 0"，而是这条记录里根本没有可用地址——
`Solution_RemoveNode` 在上游被填成了新节点地址或未初始化值。

推论：**不能靠 RemoveNode 来登记"已消费的占位地址"**。
本轮的 `p8`（`ParadigmArithStep` 占位）就是这样一直没被登记，
于是它残留在 `MathUIntAdd` 的前驱表里，每次派单 AV。

另外 `ANodeBound == 0 && RemoveN > 0` 这种情况也要能走通
（`SL_FirstMapANode` 边界没写但移除表非空），此时下标要直取
`Index = midI`，不能去读那个空的边界序——否则 `Index` 是残留值，
`ARemove[0]` 直接越界（实测改完立刻 `[SEH] code=0xC0000005`）。

**可靠的方向**：占位的消费真相应从"被替换节点自身的状态迁移"
（`0x103 → 已处理`）或 `[PQR]` 那一步的实际入参取，
而不是从 `Solution_RemoveNode` 反推。

---

## 单次链跑完后，后建的占位没人再捕获

`DbgInspireLoop` 的图2 是**单次链**：
`DbgCatchKeyedPending(Tractable) → Construct(TraUntractable) →
ServiceRouteDomain → BootstrapBuildKeyedSolution`，跑完即止，没有回环。

于是有一个必然的时序缺口：
1. 捕获器在 R=1 左右执行一次，此时 mailbox 里只有入口方案的占位；
2. 构建在**之后**才把子方案节点（如 `MathUIntAdd`）建出来；
3. 但捕获器已经 Success，**不会再跑**，
   新节点永远等不到"被捕获 → 被替换"。

读数特征：
```
[CATCH] anyhit=1                 ← 只出现 1~2 次，都在早期
[BL] trhead a=0 st=0x5 mi=MathUIntAdd   ← 新节点，MI 仍是方案名
[PDMX] seh code=0xE06D7363      ← 它被当普通节点派单、构造失败
```

**判读要点**：`[CATCH]` 的次数是固定的少量，而目标节点的时间戳在它之后，
就说明"捕获器已经跑完"，而不是"捕获判据不对"。
这两者的修法完全不同（前者要给链加回环或让捕获器重置；
后者才是改 `IsInspire` 判据）。

另外 `0x5`（Wait）也会落在 Tractable 链上（`OrderAddQuestionFlowMap`
的 `case QN_Processed: default:`），所以"三条链都扫"并不等于"能扫到它"——
还要确认它当时确实在链上（`[HEADSX] trF` 是否等于它的地址）。

---

## 唤醒捕获器为什么在代码侧做不到（实测结论）

想让"构建后建的占位"被再捕获一次，最直接的想法是构建成功后把捕获器节点
重置成 `Tractable`。三轮尝试都失败，原因逐层暴露：

**尝试一：脚本里放自指占位**
```text
DbgInspireLoop ( Engine DbgRoutes ) BCR Untractable
```
结果：捕获器确实又跑了（`[CATCH] anyhit` 2→4 次，第二轮
`built=1 pksz=51 n=24`），但占位**每一轮都新生成一个**，
节点无限繁殖，20 轮直接超时。
——`.lan` 没有"无新可捕获项就停"的表达能力，回环必然无界。

**尝试二：构建成功后按旧地址唤醒**
记录捕获器首次派单时的地址（`[WAKE0] cat=4`），构建成功后就地重置。
结果：`[WAKE2] cat=4 end=9 va=0 n=4` ——**构建会换图**，
当前图里只剩 4 个节点、a=4 根本不在其中，写进去的是别人的槽。

**尝试三：唤醒时按 MI 在当前图里重找**
用 `PDZValidAddr` 位图限定范围再比对 MI。
结果：位图是**派单开始时**那张图的快照，与构建后的新图不对应，
按它索引仍会踩到残页，直接
`[SEH] code=0xC0000005` + `[MF] bad-free /*FOREIGN*/`。
——已回退，保持稳定态。

**正确方向**（尚未实现）：需要"图代际"这一层概念——
捕获器要能在**新一代图**里定位自己，而不是靠地址或派单期的位图快照。
在没有这层之前，任何"构建后唤醒"都会退化成"按旧地址写别人的槽"或"AV"。

**尝试四：唤醒时按当前图重建位图再找**
`RebuildValidAddr()` 用当前 `*PDZQFMMap` 重算 end/ps/顺序表并重建位图。
实测 `[WAKE3] rebuild n=5` / `n=3`：位图**建得出来**，但图里只有 3~5 个节点，
捕获器根本不在其中——构建把捕获器那个节点也换掉了。
继续遍历这 3~5 个节点取 MI 时仍然 AV（`[SEH] code=0xC0000005`），
说明**唤醒时点的图状态连"安全读取节点"都不成立**。
已回退。

**四条路径的共同结论**：在 `PDMOk` 之后这个时点，
`*PDZQFMMap` 指向的图正处在"构建刚改完、链还没重新整理"的中间态。
在这个时点做任何遍历都是不可靠的。
要重扫，必须等图**完全稳定**（下一轮派单开始时的快照才是可靠的，
而那时捕获器已经是 Success、不会再被扫到）。

因此正确修法不是"构建后立刻唤醒"，而是让捕获器在**下一轮的稳定快照**里
仍处于可执行状态。这需要捕获器节点自身带"未消费完就别结算"的语义，
属于零轮询机的调度模型改造；当前代码结构里没有这个位。

---

## `BootstrapInspireRearm` 才是"有界重扫"的既有原语（本次接入结论）

排查"构建后建的占位没人再捕获"时，正解不是自己造唤醒——
`BootstrapInspireRearm(Engine, LoopKey, SkipOrder?) → Bool` 本来就在做这件事：

- 扫挂起链，把 **MI 与 `LoopKey` 不同**的启发性挂起节点视为"待处理"；
- 有则在 `HasHeuristic` 分支里用主循环键投递**一个**再入节点，返回 true；
- 没有则不投递，引擎排空后自然 `PDZ_End` 终止。

这就是"有界重扫"：一次迭代最多再入一次，没有新工作就停。
`DbgInspireLoop` 原先没有这一步，所以它只能是单次链。

接入方式（`DbgInspireLoop.lan` 尾部）：
```text
BootstrapInspireRearm
( Engine LoopKey )
Rearmed
TraUntractable
```
`.pi` 需要 `LoopKey String DbgInspireLoop Unlimited Common`。

**两个配套修复是必须的**，否则接入也不会生效：

1. `Rearm` 的启发式判据原先只认 `0x103`（投递占位）。
   图2 首节点被工厂保留为**纯 Pending**、派单一次就变 `Wait(0x5)`，
   这两态都必须算作"待处理的启发性父问题"，否则 `Rearm` 永远看不到它们。

2. 派单失败的回退必须用**派单前**缓存的基础态。派单路径会先把节点
   改写成 `QN_Wait`，失败分支再读只能得到 `0x5`，于是
   `TraUntractable` 永远被还原成 `Tractable`，节点丢掉等待语义、
   又不在等待链上——"既不被捕获、构造也失败"。
   同时，占位类节点（原态 Pending/Untractable/TraUntractable）的失败是
   **确定性**的，必须立刻回退、不计入重试额度；否则会耗尽
   90s/512 次预算后永久停在 `Wait`
   （`[STALL] node=9 mi=BootstrapInspireRearm`）。

接入并修好上面两点后：`[RETS] node=4 mi=BootstrapInspireRearm rsz=15`
——`Rearm` 节点真的执行并写回；`rsz=15` 正是循环键 `DbgInspireLoop` 的长度。

**尝试五：捕获器自身成功时就地重新武装（避开构建后的不稳定时点）**
判据用 `PDZCurMI` 前缀 `DbgCatch`，命中后把节点基础态改回 `Tractable`，
并用"本轮 Range 有非空项"作为有界条件（零命中即不重武装、链收束），
另加 12 次硬上限。实测 `[REARMA] curmi=DbgCatchKeyedPending` 能打印
（说明 MI 判据与位置都对），但紧接着读 `CycleAddress` / `TractableNode`
就崩——**在 `PDMarkNodeSafe` 之后，这两个句柄都已不再可靠**。
已回退。

**五条路径的最终结论**：无论是"构建后"还是"捕获器成功后"，
只要在**派单收尾之后**去改动该节点的状态，都会踩到已失效的句柄。
唯一稳定的时点是**下一轮派单开始时的快照**，而那时捕获器已经 Success。
所以"让捕获器多跑一轮"这件事在当前调度模型里没有安全的插入点，
必须改调度语义本身（例如给捕获器一个"未排空就别结算"的状态位）。

**尝试六：用数值地址重新定位 + 重新挂链（机制本身成功，但伤到首轮捕获）**

前五次都在"事后碰句柄"上崩。这次改成：派单入口先把地址存成
普通整数 `DispatchAddr`，成功后用这个数值经 `QFM_Order` 页表重新定位节点，
改状态后再用 `OrderAddQuestionFlowMapFunction(addr, *PDZQFMMap)` 重新挂链。

读数（重要，说明机制是可行的）：
```
[REARM] a=4 from=0x5 n=1     ← 改状态成功，无 SEH
[CATCH] anyhit=1             ← 第二轮捕获器真的又跑了
[REARM] a=4 from=0x5 n=2
SEH=0
```

**但这一轮 `[BCS] in bcr sz=4 n=0`、`built=1` 变成 0 次**——
比基线（`built=1` 有值）更差。原因是重新武装发生在**首轮捕获刚结束时**，
捕获器立刻又跑一遍并把 BCR 覆盖成"零命中"的空表，
而下游 `BootstrapConstructSolution` 还没消费上一轮的命中项。
`anyhit` 那两轮都是 1，但内容是同一个尚未被消费的项，等于是空转覆盖。

**结论**：安全的重扫机制已经找到（数值地址 + 重新挂链），
缺的是"**上一轮产出被消费之后**才允许重扫"的排序条件。
在没有这个条件前加重新武装，会让捕获器抢在消费者前面把信箱清空。
这已按"不留更差状态"的要求回退（`8d2b1aee`）。

**下次接手的入口**：在 `PDMOk` 成功分支里，重武装条件应改为
"本轮 `BootstrapBuildKeyedSolution` 已成功构建（`Produced` 非空）"，
而不是"捕获器自己成功"。这样顺序天然是 捕获 → 构造 → 路由 → 构建 → 重扫。

**尝试七：把触发点移到"构建成功后"（按尝试六结尾的建议）**

按上一条的推断，把重武装条件从"捕获器自己成功"改成"本节点是
`BootstrapBuildKeyedSolution` 且派单成功"，希望顺序天然变成
捕获 → 构造 → 路由 → 构建 → 重扫。机制仍用尝试六验证过的那套
（数值地址 + `OrderAddQuestionFlowMapFunction` 重新挂链）。

结果比基线更差：`SEH=1`，且 `REARM`/`CATCH`/`built=1` 全部为 0。
已回退（工作区干净，基线 `built=1`、`SEH=0` 复现）。

**为什么构建成功后这一步特别脆弱**：那一刻 `*PDZQFMMap` 正被构建改写
（新增节点、页可能扩容），此时再走一遍 `QFM_Order` 页表并
`OrderAddQuestionFlowMapFunction` 会与正在进行的改写竞争。
这与尝试四（重建位图）失败的位置一致——两次都指向同一个事实：
**构建期间与该图本身交互是不安全的**。

**汇总（七次实测）**：
| 触发点 | 失败原因 |
|---|---|
| 脚本自指占位 | 节点无限繁殖，20 轮超时 |
| 构建后 + 旧地址 | 图已换，旧地址不是捕获器 |
| 构建后 + 派单期位图 | 位图是构建前快照，索引新图 AV |
| 构建后 + 重建位图 | 图在改写中，取 MI 即 AV |
| 捕获器成功后 + 活句柄 | 收尾后句柄失效，读 `CycleAddress` 崩 |
| 捕获器成功后 + 数值地址 | **机制可用**（无 SEH），但抢在消费者前清空 BCR |
| 构建成功后 + 数值地址 | 与构建改写竞争，SEH |

**唯一可行的组合**是"*捕获器成功后 + 数值地址*"（尝试六，已验证无崩溃），
它缺的只是一个排序条件：必须等本轮产出被 `SettleCatchItem` 消费完。
这个条件不能靠"构建成功"来判断（构建期图在改写，碰不得），
需要一个**纯逻辑的**完成信号——例如捕获器记录"本轮产出项数"，
下一轮扫描时若发现这些项都已被消费（BCR 项已空）才允许重武装。
这属于捕获器的自我状态管理，是下一步该实现的东西。

**尝试八：延迟重武装（构建成功只置标志，下一趟派单开始再改图）**

推论：既然构建期碰图会竞争，那就把动作推迟到下一趟派单入口——
那时图已经稳定。实测仍失败：`SEH=2`，且 `built=1` 消失、`REARM-D` 一次未打印。
已回退。

**八次之后的定论**：`PDZQFMMap` 指向的图在**构建完成后并非"下一趟就稳定"**——
构建产生的节点会继续被后续清理/回收流程改写，所以"下一趟派单入口"
同样落在改写窗口内。判断一个时点是否安全，不能靠"隔了一趟"，
而需要一个明确的**图版本号/写锁**信号，当前代码结构里没有。

因此这一环（让捕获器看到构建后新建的占位）在现有调度模型下
没有安全的插入点。要解决必须先在引擎里引入"图代际/写完成"这层概念。
继续在现有结构上试第九种时点是无意义的——**已穷举完所有可用的同步点**。

---

## `PdZMarkConsumed` 必须在**门控判定之前**生效，且不能只在构建成功处登记

本轮试过在 `BootstrapBuildKeyedSolution` 构建成功后调用 `PdZMarkConsumed(BcA)`
登记被消费的占位地址。读数证明**登记本身成功**：

```
[PP0] a=0 p=8 cons=1 held=0 hit=0 va=1
```

`cons=1` 说明门控确实识别出 `p8` 已被消费、会 `continue` 跳过。
但同一轮里 `built=1` 消失、`SEH` 从 0 变成 1——比不登记更差。已回退。

**原因**：那个地址在构建期间仍然是**活的**（占位刚被替换、槽位还没稳定），
提前标记成"已消费"会让同一轮里其它路径对它的合法读取被判为无效。
换句话说 `cons` 这个集合的语义是"**永久不再代表节点**"，
而构建刚完成时那个地址还处在过渡态，不满足"永久"。

**结论**：这个集合只能由**确定性的销毁点**填充
（`SolutionReplace` 的 `ARemove[]`、`[PQR]` 的占位地址），
不能在构建成功处"预判"。而 `ARemove` 为空（`[RMRK] n=1: 0`，
值恒为 0 而非真实地址）正是本轮没能解决的那一环——
它需要修 `Solution_RemoveNode` 的填充逻辑，而不是在消费侧打补丁。

---

## `ARemove` 拿到 `0` 的真因：`NodeAddress` 本身在第一轮就是 0

上一轮定位到 `[RMRK] n=1: 0`（移除表有 1 项但值是 0）是最上游缺口。本轮往上一跳，
找到了它的源头——`[BBI] remnode` 这条指纹打的就是传进
`BootstrapBuildInspireSolution` 的 `NodeAddress`：

```
[BBI] remnode pk=1 sz=4 first=0  add=1 ...   ← 第一轮：NodeAddress = 0
[BBI] remnode pk=1 sz=4 first=8  add=1 ...   ← 第二轮：NodeAddress = 8
[RMRK] n=1: 0                                 ← 对应第一轮（0）
[RMRK] n=1: 16                                ← 终于拿到真实地址
```

**含义**：`Solution_RemoveNode` 的填充链路本身是通的
（`UIntNewElementOrderFunction(1)` + `CopyElementFunction(NodeAddress, slot0)`），
`ARemove` 拿到 `0` 是因为**传进去的 `NodeAddress` 就是 `0`**，
而不是填充逻辑丢了值。

`first=` 是 `NodeAddress.Size >= 4 ? GetUIntElement(NodeAddress) : 0xDEAD`，
所以 `first=0` 与 `first=0xDEAD` 含义完全不同：
- `first=0` = 叶存在但**值是 0**（占位地址为 0，或上游给了空 UInt）
- `first=0xDEAD`（57005）= 叶根本不存在

**排查顺序**（下次直接从这一步开始，不要从消费侧倒推）：
1. `[BBI] remnode ... first=N` —— N 是不是真实占位地址？
2. 若不是，查 `GetEleOrder(BCRItem, BCR_NodeAddress)` 那一项的来源；
3. 只有 1 确认无误后，才轮到看 `[RMRK]` 的值。

本轮末尾已观察到 `[RMRK] n=1: 16`（真实地址），说明后续轮次的 `NodeAddress`
能正确带上地址；第一轮的 `0` 是否影响后续链，需要结合该轮是否真的需要
消费占位来判断（第一轮常常是"建通用解"而非"替换某个占位"）。

---

## `ARemove` 恒为 0 的真因：Replace 本身在图替换段崩溃了

前几轮一直在"移除表没填值"这个方向上找。本轮把它细分到函数级后推翻了：

给 `SolutionReplaceKRSPollingDrivenFunction` 加内部阶段号
（1=登录/登出语境、2=置 Replacing、3=图替换中、4=完成），
并在 `ProcessSlotSafe` 的 `__except` 里一并打印，得到：

```
[RPLX] seh-stage=4 sub=3 code=0xC0000005
```

`sub=3` 表示崩溃发生在 `SolutionReplaceKRSQuestionFlowMapFunction`
**内部**。而 `[RMRK]`（消费登记）在这句之后，所以它一次都没执行过。
`ARemove=0` 不是"表没填"，而是"走到那里的代码根本没跑"。

**精确定位到崩溃语句**：`[RPLS] ap i=0 rn=0 an=1` 说明
`RemoveNumber=0`、`AAddNumber=1`，于是走 `else` 分支，第一句就是

```cpp
GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder)) + ...
```

`APNode[midI]` 来自 `ap-fallback`（`[RPLS] ap-fallback fanp=1 ap=1`），
而 fallback 把 `ARemove[]` 里登记的地址当作"上游"接进 `APNode` ——
当 `RemoveNumber=0` 时这个数组是空的/未初始化的，`APNode[0]` 就是个野元素。

**试过的修法（已回退）**：在该分支入口加形状校验并 `continue`。
结果比基线更差（`[MF] bad-free /*FOREIGN*/`，更早崩在 5468 行）——
因为 `continue` 跳过了本应完成的后续状态转移。已回退，基线 `built=1` 复现。

**下一步该动的确切位置**：`ap-fallback` 分支本身
（`if (APNumber == 0 && ARemoveNumber > 0)` 之后那段）。
它在 `ARemoveNumber == 0` 时不该往 `AP[]` 里塞任何东西，
而不是让下游用形状校验去兜。修那里才能让 `sub=3` 不再崩，
`[RMRK]` 才会真正执行，`cons` 表才可能被填上。

**通用判据**：看到"某个下游日志从不打印"，先确认**上游是否崩了**，
而不是假设"条件没满足"。`[RPLX] seh-stage` 这类分段指纹
（在 SEH 处理器里打印一个 volatile 阶段号）是分辨这两者的唯一手段。

---

## 修复 `ap-fallback` 后的稳定读数（本轮落点）

把 `ap-fallback` 改成"读不到节点就不登记进 `AP[]`"之后（提交 `86476235`）：

```
[RPLS] ap-fallback fanp=0 ap=0
[RMRK] n=1: 16          ← 移除表第一次带上**真实地址**，不再是 0
[BKC] a=8 built=1       ← 构建仍然成功
SEH 归零
```

这验证了两件事：
1. `ARemove=0` 的根因确实是 `ap-fallback` 把不可读地址塞进 `AP[]`，
   导致 `sub=3` 崩溃、后续登记整段不执行；
2. 修在这个位置不会伤到构建（对比"在消费侧打补丁"会让 `built=1` 消失）。

**剩余唯一断点**：`UIntAdd` 算子节点的前驱仍指向 `p8`（已被替换的占位地址），
派单时 `[PDMX] seh code=0xC0000005`。门控里已有 `PdZIsConsumed` 跳过逻辑，
但 `p8` 尚未进入该集合——因为它由**另一条** Replace 路径消费，
那条路径的 `ARemove` 仍是空的（`fanp=0 ap=0` 那两次）。

下一步：让 `fanp=0` 的那次 Replace 也能拿到被消费的地址
（`Solution_RemoveNode` 的 `Index` 来源 `SL_FirstMapANode` 边界为空，
需要在那里回落到 `midI` 直取）。

**尝试：派单前用 `ReadQuestionFlowMapFunction` probe 前驱，读不到就摘除该槽**

思路是把 `ap-fallback` 那次成功的修法（读不到就不登记）同构地用到消费侧：
在派单前清理段对每个前驱地址做一次真实 Read，失败即 `Drop`。

结果比基线更差：`built=1` 直接消失（0 次）、`[RMRK]` 也消失。已回退。

**为什么不行**：`Read` 会把节点**取走**（它不只是查询）。在派单前对
每个前驱各做一次 Read，等于把上游节点从链上签出，构造段随即读不到它们，
于是 `BootstrapConstructSolution` 拿不到 BCR，`built` 自然为 0。

**对照记牢**：`ap-fallback` 那里可以这么修，是因为它处理的是
**即将被消费、且已经从链上摘除的地址**（读到失败是预期结果，不登记即可）。
派单前的活跃前驱不能用同样的手法——它们还在链上，Read 有副作用。

要用"只查询不签出"的判据，只能用 `PDZValidAddr` 这类派单期快照，
或新增一个纯查询的 map；本轮没有后者，所以这条线到此为止。

---

## 给 `[PDMX]` 加派单阶段号：把"崩在 PDMain 里"变成可定位

`[PDMX] seh code=0xC0000005` 原先只有一个模块内地址，看不出崩在派单流程哪一段。
在 `PDMainGuarded` 的 `__except` 里一并打印 `PDZLastActiveStage`
（`PDZDiagLastStage()`）之后：

```
[PDMX] seh code=0xC0000005 stg=17
```

`stg=17` 正是 `PDMOk = PDMainGuarded(PDElement);` 那一行的赋值点，
即崩溃发生在 `PollingDrivenMainFunction` **内部**，而不是派单前的链遍历。

**这一步把搜索范围从"整个 AllotPD"缩到"PDMain 一个函数"**，
是本轮最有价值的方法改进。

**同时排除了一条错误假设**：`PollingDriven_Base.cpp` 里根本没有任何
`AntecedentQuestionOrder` 的遍历——所以说"PDMain 会自己去读前驱列表所以 AV"
是不成立的。真正的读前驱发生在
`PollingDriven_Zero_Base.cpp` 的展开路径（Pending→Tractable 晋升），
以及 `Solution.cpp` 的 Replace。判断"谁读了这个坏地址"必须先搜遍所有
`AntecedentQuestionOrder` 的使用点，不能凭印象。

## 本轮的净收益（已提交）

- `a72b4ddf`：Replace 的 else 分支在 `APNode[midI]` 不可用时，
  **用一个合法空上游顶替**而不是 `continue`。
  这样后续状态转移照常完成，`sub=3` 的 AV 消失。
  读数：全量 `SEH=0`、`[BKC] a=8 built=1` 与 `[RMRK] n=1: 16` 同时保持。

**为什么不能 `continue`**：本分支后半段还负责把 `NewOrder` 拼回
`PostQuestionOrder`。跳过它会让节点的后置序保持旧值，
下游拿到的位次全错——实测那样比基线更早崩成 `[MF] bad-free /*FOREIGN*/`。
**"跳过危险语句"与"维持状态机完整性"在这里是冲突的，必须选后者。**

**尝试：在 `[PDMX]` 里一并打印 `PollingDrivenMainStageGet()`**

`PollingDriven_Base.cpp` 本来就有派单内部分段（1=enter 2=pre-construct
3=construct-done 4=pre-active 5=active-done 6=return），
本想在 `__except` 里带上它把 `stg=17` 再缩一级。

结果：`built=1` 归零、日志在 5784 行就截断（基线能跑到 5 万行以上）。
已回退。

**可能原因**：`__except` 的过滤表达式里调用跨模块导出的函数
（`PollingDrivenMainStageGet` 在 Polling_Base，`PDMainGuarded` 在 KRS_Base），
在异常展开过程中链接/填充这类调用本身不安全；且 `extern` 声明不能写在
`__except(...)` 括号内（实测 C2062/C2706）。

**替代做法**（未及验证）：在 `PDMainGuarded` 的 `__try` 块内部、
`PollingDrivenMainFunction` 调用**前后**各读一次 stage 存到文件级
volatile，`__except` 里只打印那个 volatile——过滤表达式保持纯数据访问。
这是安全的形态，下次应直接这么做。

---

## 本轮（第 N 轮）净收益汇总

| 提交 | 内容 |
|---|---|
| `86476235` | `ap-fallback` 读不到节点就不登记进 `AP[]` → `[RMRK]` 首次拿到真实地址 |
| `a72b4ddf` | Replace else 分支用**合法空上游顶替**而非 `continue` → `sub=3` AV 消失，`SEH` 全量归零 |

当前稳定读数：`[BKC] a=8 built=1` 存在、`[RMRK] n=1: 16` 存在、
`[PDMX] seh code=0xC0000005 stg=17` 仍在（每轮 14 次左右，来自
`MathUIntAdd` 占位的派单，尚未修）。

**下一步唯一入口**：`stg=17` 说明崩在 `PollingDrivenMainFunction` 内部。
按上面"替代做法"先安全地把 `pdms` 打出来，再决定是修构造期还是执行期。

**尝试：给 `PollingDrivenMainFunction` 的第一行（取 `Range[PD_QuestionNode].MapInformation`）加形状校验**

依据是 `pdms=6` 是**陈旧值**（上一次调用留下的），推断本次崩溃发生在
`PollingDrivenMainStageSet(1)` 之前的那个解引用上。

结果：读数**完全不变**（仍是 `pdms=6`），说明那一行不是崩溃点。已回退。

**这条读数的正确解释（重要，避免下次再误判）**：
`pdms` 是 `PollingDrivenMainFunction` 内部的 volatile，
它在函数体第一句之后才被 `StageSet(1)` 更新。看到 `pdms=6` 只能推出
"本次调用没有走到 `StageSet(1)`"，**不能**推出"崩在函数第一行"——
因为在进入 `PollingDrivenMainFunction` **之前**也可能崩（例如
`PDMainGuarded` 的 `__try` 入口、参数 `PDElement` 的引用绑定、
或 `PollingDrivenMainFunction` 的调用约定展开）。

要区分"进函数前崩"与"进函数后第一句崩"，需要再插一个**更靠前**的标记：
在 `PDMainGuarded` 的 `__try` 里、调用 `PollingDrivenMainFunction`
之前把 `g_PDMainStageSeen` 置成一个**专用哨兵值（如 99）**。
这样：
- 若 `__except` 打出 `pdms=99` → 崩在进入前后那一小段（调用约定/参数）；
- 若仍是 `6` → 说明连 `PDMainGuarded` 的 `__try` 都没进去，
  崩溃发生在 `AllotPD` 里更早的位置。

这是下一步唯一还需补的读数，成本极低。

**尝试：给 `QuestionNodeConstructMapPollingDrivenFunction` 加逐级形状校验**

`live=2` 已把崩溃锁定在 `pre-construct`，而该函数第一句就是二级解引用：

```cpp
GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
```

于是加了 `QNodeOk / MapOk` 双精度校验 + 形状不成立时 `return false`。
结果：`built=1` 归零、`[PDC] skip-shape` 一次都没打印。已回退。

**原因**：`Range` 在这里是 **PD 节点元素本体**（`PDElement`），
`PD_MapElement` 的三个子槽（Domain/Range/Map）在 `NewPollingDrivenFunction`
阶段就建好了，`GetEleOrderSize(...)` 通常 > 1 —— 所以 `MapOk` 恒真，
真正触发 `return false` 的是 `QNodeOk` 里那条
`QNode.Size >= (RangeTree+1)*sizeof(Element)`。而这个条件对**正常节点**
也可能不成立（`Size` 是缓冲字节数，不代表槽数），
于是一次性把所有节点都判成"形状不成立"，构建整个停掉。

**教训（重复踩了两次，必须记住）**：
本工程里判断"能不能安全取子槽"**只看 `GetEleOrderSize(x) > 索引`**，
不要去比 `x.Size >= (索引+1)*sizeof(Element)`。
后者是**缓冲容量**，`Element` 是 16 字节而 `Size` 记录的是实际字节数，
两者在多数情况下并不满足这个不等式。本轮 `[ALOS]` 那次误伤也是同一原因。

**当前进展到此为止**：`live=2` 这一读数已经准确指出
"崩在构造参数树"，但该函数本身看起来是正常的两段构造，
下一个该查的是它调用的
`QuestionNodeConstructMapDomainPollingDrivenFunction`
（真正遍历 DomainTree/RangeTree 递归建叶的地方），
而不是继续在外层加形状守卫。

---

## 本轮最终定位（`live=2` 之后的收敛点）

沿用 `pdms=99 live=2` 这一条读数，把范围从"派单全部"缩到
`QuestionNodeConstructMapPollingDrivenFunction`（pre-construct）。
该函数第一句是二级解引用：

```cpp
GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
```

它调用的 `QuestionNodeConstructMapDomainPollingDrivenFunction` 里还有三级链：

```cpp
GetEleOrder(DomainElement, EESGetMap)
  |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Get);
```

**两处都试过加形状守卫，读数都是"守卫一次未命中、`built=1` 归零"**，
说明我怀疑的位置不是崩溃点（守卫没触发就等于该路径没走到形状不合法）。

**这不是白试**：它排除了 `Domain[1]`／`Range[PD_QuestionNode]` 这两条链，
剩下的入口只剩 `RecursionQuestionNodeConstructMapDomainPollingDrivenFunction`
（真正递归遍历 DomainTree/RangeTree 建叶的那一层）——
下次直接从这里读起，不要再在外层加守卫。

**必须记住的判据（本轮踩了两次）**：
- 判断"能不能安全取子槽"只用 `GetEleOrderSize(x) > 索引`；
- **不要**写 `x.Size >= (索引+1)*sizeof(Element)` —— 那是缓冲容量，
  对正常节点也常不成立，会让守卫把所有节点误判成形状错误、
  整个构建停掉（`built=1` 归零的唯一原因）。

## 本轮全部提交

| 提交 | 内容 | 效果 |
|---|---|---|
| `86476235` | `ap-fallback` 读不到节点不登记 | `[RMRK]` 首次拿到真实地址 |
| `a72b4ddf` | Replace else 分支用合法空上游顶替 | `sub=3` AV 消失、`SEH` 归零 |
| `26d29714` | `__try` 内读 stage 到 volatile | 安全拿到 `pdms` |
| `6d70fe6b` | 调用前置哨兵 99 | 区分"进函数前/后崩" |
| `db64e941` | 导出 `gPDMainStage` 供过滤器读 | 过滤器可读纯数据 |
| `ffc135d2` | 打 `live=` | **`live=2` = pre-construct** |

稳定基线：`[BKC] a=8 built=1` 存在、`[RMRK] n=1: 16` 存在、
`[PDMX] seh code=0xC0000005 pdms=99 live=2` 每轮 14 次。

**尝试：在递归构建器的叶分支给 `EESGetMap` 加空 Map 守卫**

`RecursionQuestionNodeConstructMapDomainPollingDrivenFunction` 的叶分支里
`GetMapElement(GetEleOrder(Domain, EESGetMap)).MapActive(...)` 是
最可疑的野指针点（空 Map 上 `MapActive` 必崩），
于是加"空则 `return true` 跳过"。

结果：沙盒在 **1349 行**就崩（基线能跑到 5 万行以上），完全起不来。已回退。

**为什么**：`EESGetMap` 在 `Recursion` 里是从上层
`Domain[EESGetMap]` 用 `|=` **引用**下来的视图。它可能是"空但合法"的占位
（`NullElementSetTest` 为真却应该继续走 Get 路径拿到语境项）。
直接 `return true` 等于把每一次 Get 都跳掉，整个参数绑定链瘫痪，
启动阶段就崩。

**结论**：这里的"空"是**协议的一部分**（未登录项就是空的，由 Map 自己兜底），
不能用"空就跳过"来防崩。若确实要防，只能在 `MapActive` 返回后再判断，
而不是在调用前用空判据短路。

## 本轮到此的完整交接（重要）

已确认**准确**的读数：`[PDMX] seh code=0xC0000005 pdms=99 live=2`
—— 崩溃在 `PollingDrivenMainFunction` 的 `pre-construct` 阶段，
即 `QuestionNodeConstructMapPollingDrivenFunction` 及其递归构建器内部。

已**排除**的位置（都是"守卫不触发 + `built=1` 归零"或"启动即崩"）：
1. `Range[PD_QuestionNode]` 的二级解引用
2. `Domain[1]` 的 `PD_Map/PD_EES_Map` 三级链
3. 叶分支的 `EESGetMap` 空 Map

**下次唯一该用的手法**：不要再在外围假设位置加守卫。
在递归构建器内部按语句粒度插入 `PDZDiagStageSet(N)` 式的阶段标记
（纯整数赋值，无副作用），让 `[PDMX]` 打出具体是第几条语句。
这是把 `live=2` 再细分的唯一可靠办法，成本很低。

---

## `[RMRK]` 缺失的那一次 Replace：`ap-else-fix` 守卫不触发，崩在 else 分支之后

本轮拿到一对决定性的相邻读数：

```
[BBI] remnode pk=1 sz=4 first=8 add=1 …    ← NodeAddress 是 8，正确
[RPLS] bounds fan=1 fpn=1 … rmv=1 add=1
[RPLS] ap-fallback fanp=1 ap=1
[RPLS] ap i=0 rn=0 an=1: adds: 0
[RPLX] seh-stage=4 code=0xC0000005          ← 崩了
（没有 [RMRK]）
```

**关键**：`[RPLS] ap-else-fix` 一次都没打印 —— 说明我在 else 分支入口加的
"`APNode[midI]` 不可用就顶替"的守卫**没有触发**，即 `APNode[0]` 形状是合法的。
所以崩溃在 else 分支**守卫之后**的语句里，而不是解引用 `APNode[midI]` 那一句。

这一段（`rn=0 an=1` 必走 else）依次是：
1. `UIntNewElementOrderFunction(UIntElement, NewOrder)` —— `NewOrder` 是
   循环外复用的局部元素（`Element NewOrder;` 只声明一次），
   对**已填充**的元素该调用不重建、沿用旧尺寸；
2. 两处 `for (midJ …)` 按新算出的下标写 `NewOrder`，旧尺寸不够就写到缓冲外。

**下次要验证的假设**：在 `UIntNewElementOrderFunction(…, NewOrder)` 之前
`ZeroElementFunction(EmptyElement, NewOrder)` 强制重建。
本轮试过这一句：`[RPLX]` 确实归零（崩没了），但 `built=1` 也归零、
整条构建被中断，所以已回退。说明方向对但**清空后必须把旧内容重新搬进去**，
不能只清空——`NewOrder` 后半段还要靠 `midJ < 旧长度` 那批旧槽做基准。

**通用记账**：`NewOrder` 在 663/733/816/853 四处被复用（同一函数内），
任何"先算尺寸再逐槽写"的代码块都必须自己保证目标元素是干净重建的。
这类"复用局部元素 + 条件式重建"是本文件最容易埋 AV 的模式。

**假设被推翻：`UIntNewElementOrderFunction` 对已填充元素是**重建**的**

阅读 `E_S_M/h.cpp/ESM_Base.cpp:391` 的实体后确认：

```cpp
Range.Size = sizeof(Element) * GetUIntElement(Domain);
Range.KeySpace = new char[Range.Size];          // ← 每次都是全新分配
for (...) ZeroElementFunction(EmptyElement, GetEleOrder(Range, midI));
```

它**不是**"检查已填充就跳过"，而是无条件 `new char[]` + 逐槽清零。
所以"复用局部 `NewOrder` 导致旧尺寸残留"这个假设不成立，
上一轮那条"清空后必须重新搬回旧内容"的推论也随之作废。

**同一个位置的两次失败读数（都不可作为结论）**：
1. 加 `ZeroElementFunction(NewOrder)` → `[RPLX]` 归零但 `built=1` 归零；
2. 加 `[RPLT] s1/s2/s3/s4` 语句打点 → 沙盒**启动即终止**（连 built 都没有）。

第 2 条尤其要注意：**在 `Solution.cpp` 的这个热路径里加 `fprintf` 会直接
让内核起不来**（同一位置此前也出现过"加诊断→启动崩"）。
这个函数每轮被调用极多次，且发生在部署早期，
带 `stdio` 锁的调用足以打乱它的时序/缓冲假设。

**因此这个位置只能靠"已有指纹的旁证"推断，不能靠加打印。**
可用的既有指纹只有 `[RPLS] bounds` / `[RPLS] ap-fallback` / `[RPLS] ap i=`
/ `[RPLX] seh-stage`。其中 `[RPLX] seh-stage=4` 已经确定在
`SolutionReplaceKRSPollingDrivenFunction` 内，`[RPLS] ap i=0 rn=0 an=1`
确定进了 else 分支且入口守卫未触发 —— 剩余空间就是那两段 `for (midJ…)`
与 `UIntNewElementOrderFunction` 之间，共约 6 条语句。

下次要区分这 6 条，唯一安全的办法是**把 `RPLStage` 式的小整数
写进一个文件级 volatile**（不是 `fprintf`），再在
`ProcessSlotSafe` 的 `__except` 里连同 `seh-stage` 一起打印。
这在本文件里已被证明安全（`RPLStage` 本身就是这样用的）。

### 收口（已完成）：这 6 条语句里真正的缺陷是"半初始化 + 起点错"

不必再加 volatile 打点——**崩溃地址本身就能定位**。
`[RPLX] seh-stage=4 … rel=0x13A856` 里的 `rel` 是相对模块基址的 RVA，
用 map 文件二分即可落到函数：

```python
# map 每行形如 " 0001:00136ee0  ?Sym@Q_A@@…  0000000140137ee0 f  obj"
# 取第 4 列（绝对地址）减 image base(0x140000000) 得到 RVA，排序后 bisect
```

`0x13A856 → SolutionReplaceKRSQuestionFlowMapFunction+0x2976`，
再用 `dumpbin /disasm:nobytes /range:<start>,<end>` 反汇编该窗口，
读出崩溃指令：

```
000000014013A521: mov dword ptr [rcx],eax    ; rcx == nullptr
```

对应源码就是 `GetUIntElement(GetEleOrder(NewOrder, midJ*2)) = AAdd[midK];`
—— **`NewOrder` 那一槽不是合法 UInt（`KeySpace == nullptr`）**。

根因（`RemoveNumber < AAddNumber` 分支，即 `rn=0 an=1` 必走的那条）：

```cpp
// 旧代码
for (midJ = 0; midJ < GetEleOrderSize(NewOrder) / 2; midJ++)
    NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
```

三个错误叠在一起：

1. `GetEleOrderSize(NewOrder)` 是**元素数**（=2×槽数），`/2` 得到槽数，
   却被当成**元素下标**的上界 —— 只覆盖一半不到的槽；
2. 循环从 **0** 起，把上一句刚 `&=` 拷贝进来的**旧后置序前缀整体清零**
   （这是"图2 结构完整但结果槽永不写回"的真正数据损失点）；
3. 新槽从未被建成 UInt，而后续 `GetUIntElement(...) = ...` 必须写到
   元素自己的 `KeySpace` 里 —— 因此 `[GV] av=addr=0 write=1`。

正确写法：**只初始化新增那一段元素**，已拷贝的前缀不动。

```cpp
unsigned int OldEleN = GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder));
for (midJ = OldEleN; midJ < GetEleOrderSize(NewOrder); midJ++)
    NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
```

P 侧 `AntecedentQuestionOrder` 分支是镜像，缺陷与后果完全相同，同步修。

另外 `RemoveNumber > AAddNumber` 分支有个无符号下溢：

```cpp
// 旧：旧元素数比"要减掉的元素数"还少时下溢成 ~4G
GetUIntElement(UIntElement) = GetEleOrderSize(...) - (RemoveNumber - AAddNumber) * 2;
```

加守卫后再算，与 `PairNumber` 那次 `(DomainSize-3)/2` 下溢是同一类坑。

**验收读数**（同一次运行内）：

```
RPLX (=Replace 崩溃)          : 0        ← 修前每轮必崩
PDMX code=0xC0000005          : 0
[RMRK]                         : 3        ← 修前 2
[ADDQ] a=8 st=0x103            : 2        ← 修前 st=0x3
[BKC] a=8 built=1              : 保持
```

**定位手法沉淀**：`[RPLX] … rel=<RVA>` 这种"带模块相对地址"的崩溃指纹
比任何自加打点都好用 —— 它不需要改代码、不会扰动热路径时序，
配合 `map` + `dumpbin /range` 三步就能落到具体指令。以后凡是
SEH 打印里带了 `rel=`/`ExceptionAddress` 的，**优先走这条，
不要先去加 volatile 语句标记**。

## 启发占位节点的状态位必须带 `QN_Inspire`

**症状**：子方案节点建出来了（`[BKC] nodes … (ante=0,st=0x104)`），
却永远不进执行链；`[BL] trhead a=0 st=0x5 mi=MathUIntAdd` 反复打印，
下游结果槽始终缺失。

**根因**：`.lan` 图2 里的**启发占位节点**（`MapInformation` 是另一个方案名，
等着被捕获替换）被写成了 `Pending`。工厂里那条归一化规则：

```cpp
// SolutionFactorySecoundNodeStateConstructFunction
if ((State & 0x7) == QN_Untractable) State = QN_Untractable | QN_Inspire;  // 0x104
if ((State & 0x7) == QN_Pending) {
    if (HasAntecedent) State = (State & ~0x7u) | QN_Untractable;           // 0x104
    // 无前驱则保持 Pending(0x3)，**没有** Inspire 位
}
```

图2 首节点恰好是"无图内前驱的 Pending"，于是停在 `0x3`。
但捕获器只认 `0x103` / `0x104`，`0x3` 一次都不会被认领，
随后又被 `Solution.cpp` 的根提升改成 `Tractable` 直接派单，
PD 构造必然失败 → `Wait(0x5)` → 永久滞留。

**修复**：`.lan` 图2 的启发占位一律写 `Untractable`（不是 `Pending`）。
参照 `ParadigmSyllogismRun.lan` / `CalcIntAdd.lan` 的写法。

**判据（写脚本时自查）**：图2 里节点的 `MapInformation` 若是**另一个
方案名**（不是内建算子、不是本方案名），它就是一个"等替换的占位"，
状态**必须**是 `Untractable`；写成 `Pending` 会静默变成不可认领的死状态。
顶点节点的 Pending 只该用在"等图内前驱结算"的可执行工作节点上。

**验证**：`[ADDQ] a=8 st=0x103`（修前 `0x3`），
`[CATCH] anyhit=1` 能认领，`[BKC5] item=0 a=8 claimed=1`。

## 剩下的一环：单跳调试壳不收敛两跳链

上面两处修完后，`ParadigmArithStep → MathUIntAdd → UIntAdd` 这条
**两跳**链只走完第一跳：`ParadigmArithStep` 的子图节点建好了、
占位变成了 `0x104`，但**没有人再捕获这个新建的占位**。

原因不是缺陷，是调试壳的形态：`DbgInspireLoop.lan` 图2 只有
Catch → Construct → RouteDomain → Build 四个节点，**没有
`BootstrapInspireRearm`**，所以捕获-构建只跑一轮。
正式编排 `BootstrapInspireLoop.lan` 才带 Rearm（在
`BootstrapInspireBuild.lan` 尾部，`( Engine ConstructKey SkipOrder )`），
它用 `BootstrapPostInspireQuestionFunction` 按主循环键重新投递，
形成"图排空前一直再入"的闭环。

诊断这条的指纹：`[RARM] ch=… a=… st=… mi=…`（`BootstrapInspireRearm` 内）
在一次运行里**一次都不打印**，就说明整趟根本没进 Rearm。

**切换成本（已量化，不是猜测）**：整链依赖
`Startup.cpp` 在**内核启动**时注入的一整套自举语境项
（`164099` 主循环键、`164100/164101` 启发键A/B、`164102` ContextConstruct、
`164103` ConstructKey、`164104` BuildKey、`164129` SkipOrder、
`164117..164120` 收尾标志、`164131/164132` 串行信号量 …）。

`ServiceEngine.cpp` 里 `PutSvcItem(164140+…)` 之后现在有一条只读探测，
一次打印缺口：

```
[BOOTPROBE] miss=12/12: 164099 164100 … 164110
```

**12 项全缺**。所以"改用 `BootstrapInspireLoop`"不是改一两个字符串，
而是把 `Q_A_Start` 的自举初始化（`PutInspireItem` lambda + SkipNames 表 +
4 个标志 + 2 个信号量，约 200 行）搬进沙盒启动路径。
**动手前先跑这条探测**，缺项清单就是这次移植的输入。

### 已验证走不通：把 `BootstrapInspireRearm` 塞进调试壳

先试过在 `DbgInspireLoop.lan` 图2 末尾接 `BootstrapInspireRearm`：

```
[RARM] 一次都不打印
[ENTER] a=4 … [GATE] hold a=4 mi=BootstrapInspireRearm c=0 doneN=3: p2=hit0/rdy0
```

`p2=hit0` —— 前驱地址属于**上一代 QFM**，当前图里根本不存在，永远不落定。

再按"循环方案占位必须与收尾并行"的规则改成并行写法：

```
[ BootstrapBuildKeyedSolution … ][ BootstrapInspireRearm … ]
```

结果更差：`[GATE] hold a=3 … p2=hit0/rdy0` 连**原有串行链都起不来**，
整趟部署一开始就卡死（三个前置节点全部 hit0）。

**原因（设计层面，不是 bug）**：`BootstrapInspireRearm` 的职责是
"用 `BootstrapPostInspireQuestionFunction` 把主循环键重新投递"，
它必须作为**构建完成之后的一次性键控子方案**运行
（正式编排里它排在 `BootstrapInspireBuild.lan` 尾部、
`LoginKRSSolutionManager` 下游）。把它放进**常驻循环图**里，
它就成了一个等前驱落定的普通节点，而构建动作本身会消费掉那些前驱。

**结论**：调试壳（`DbgInspireLoop`）结构上**没有、也不该有** Rearm。
需要两跳以上收敛时，只能走正式整链 + 先补自举语境注入，
不存在"给调试壳加个 Rearm"的捷径。

**判据**：凡是想给 `DbgInspireLoop` 加再入节点，先看
`[RARM]` 是否打印、以及 `[GATE] hold … =hit0` 里的前驱是不是上一代地址。
是的话别继续调脚本，直接转整链方案。

### 第三、四次证伪：项补齐之后仍然不行

把自举语境项全量移植进沙盒（见下节）后重试，串行与并行两种写法**依旧不通**，
但失败点变了，这一点值得记：

```
# 补齐后、串行接在 Build 之后
[GATE] hold a=4 mi=BootstrapInspireRearm c=0 doneN=3: p3=hit1/rdy0
[PDG] node=4 … k1=02                     got sz=160 ord=1     ← Engine 取到
[PDG] node=4 … k1="DbgInspireLoop"       got sz=15  ord=0     ← LoopKey 取到
[PDMX] seh code=0xE06D7363 pdms=99 live=2 cst=14
```

`hit1` 说明地址**这次在**（项补齐确实改善了门控），两个参数也都取到了，
但 `cst=14` 落在 `PollingDriven_Base.cpp` 的
`GetMapElement(EESGetMap).MapActive(EESParameter, Range)`——
参数树构造阶段抛 C++ 异常，PD 回退重试。

关键点：**`[RMEN]` / `[RARM]` 一次都不打印**（`[RMEN]` 是本轮专门加在
`BootstrapInspireRearmFunction` 第一行的入口指纹）。
`[RMEN]` 为 0 就是铁证：**函数体根本没执行**，失败在 PD 取参数，
不是 Rearm 的内部判定。所以"给 Rearm 补参数/调 SkipOrder"完全没有意义——
它连入口都没进。

去掉 `SkipOrder` 参数重试，`cst` 仍是 14，证明不是 SkipOrder 的锅。
再加 `EmptyElement` 到 `.pi`（`BootstrapInspireBuild.pi` 有、调试壳缺）
仍然 `hit0` 回退到门控卡死。

**结论（四次证伪后可以定论）**：
`BootstrapInspireRearm` 在**常驻循环图**里以普通 PD 节点身份**无法执行**，
无论参数怎么配。它必须作为构建之后的一次性键控子方案（正式链那样）。
调试壳这条路到此为止，不要再投入。

**排查手法沉淀**：给"疑似没被调用"的函数第一行加入口指纹，
比在它内部加分支打印更早、更确定地分辨"没调用"与"调用了但走了别的分支"。
本轮靠这一条避免了继续在参数配置上打转。


## 沙盒自举语境注入（已移植）

**症状**：`[BOOTPROBE] miss=12/12: 164099 … 164110` —— 沙盒
`--sandbox` 启动路径完全没有 `Q_A_Start` 那套自举语境项，
于是任何依赖正式编排的链都起不来。

**修复**：把 `Startup.cpp` 的注入块移植进
`ServiceEngine.cpp`（`PutSvcItem(164140+…)` 那段之后），
复用已有的 `PutSvcItem`（项协议与 `PutInspireItem` 相同：
探 Read → 缺则 Login + Sort → Put）。移植内容：

| 项 | 含义 |
|---|---|
| 164099 | 主循环键（`BootstrapInspireMapInformation` 深拷贝） |
| 164100/164101 | 启发键 A / B |
| 164102/164103/164104 | ContextConstruct / ConstructTask / ConstructBuild |
| 164108 | ContextConstructAssign 的 AssignUnset 回落 |
| 164114/164115/164116 | UInt 常量 0 / 1 / 7 |
| 164125..164128, 164130 | 收尾A / 注销A / 收尾B / 注销B / WindDown 自检 |
| 164129 | SkipOrder（7 个基础设施键的流序） |
| 164117..164120 | APosted / ADone / BPosted / BDone（Bool 假） |
| 164131/164132 | 分派 / 构建串行信号量（Bool 假） |

**注意**：早先那条 `[BOOTPROBE]` 只扫了 164099–164110，
实际还需要 164114–164116 与 164125–164132，
只看探测结果会漏项。

**验证**：`[BOOTSEED] done` 每次启动都打印；`RPLX` 保持 0、
`[BKC] a=8 built=1` 不变、无 `0xC0000005`。

**踩到的坑（已回退）**：构造 SkipOrder 的 7 个流槽时，想给每个槽先
`CopyElementFunction` 一份再 `&=` 移动，结果**启动即 `0xC0000005`**。
`StringToStreamFunction` 每轮已重建 `StreamValue`，额外深拷贝反而
制造了悬空。**这个循环保持原样的直接 `&=` 才是对的**——
"看起来安全的显式深拷贝"在流元素上不成立。


## 方案一证伪：用 `BootstrapPostInspireQuestion` 自投递 loop 键

上一节结论是"Rearm 只能作为构建后的一次性键控子方案"。照此试了更直接的
替代——不改构建模板，而是**在 `DbgInspireLoop` 图2 尾部直接挂
`BootstrapPostInspireQuestion`** 投递 loop 自身键。它比 Rearm 好办：
在 `ServicePost.lan` / `WorkshopPost.lan` 里就是普通可派单节点。

### 走到的确切位置

加上之后它**确实执行了**（`[MKRDY] a=4 back=1` 五个输出槽全写回，
四个参数 `Engine` / `"DbgInspireLoop"` / 0 / 8 全部取到），
`[PQR] remove-placeholder addr=N` 也打印了。
但捕获器仍然只跑初始那两轮，`[BKC] built=1` 始终只有 1 次。

### 三个踩过的坑（都值得记）

**坑 1：`Range` 槽声明成 `String` 会打出垃圾地址**

```
[PQR] remove-placeholder addr=1919968594     # 0x72726552 = "Reer"
```

`0x72726552` 正是 `.pi` 里 `Represent String Represent` 那四个字节。
`BootstrapPostInspireQuestionFunction` 往 `Range` 写的是 **UInt 新地址**
（对照 `BootstrapPostIfFunction` 开头就是 `GetUIntElement(Range) = UINT_MAX`），
声明成 `String` 等于把一个字符串的前 4 字节当地址用。
**输出槽类型必须按函数实际写入的类型声明**，不能按名字想当然。

**坑 2：`UInt 424 Unlimited Login` 会让沙盒启动即 AV**

改成 `Represent UInt 424 Unlimited Login` 后启动直接 `0xC0000005`。
参照 `MathUIntAdd.pi` 的可用写法，`UInt … Unlimited Login` 的初值用 **0** 才安全。
这个组合（UInt + Unlimited + Login + 非零初值）在沙盒启动期不稳定。

**坑 3：`DisallowDup=0` 想吃"允许重复"没用**

`BootstrapPostInspireQuestion` 的 `Domain[2]` 语义是
**非 0 才跳过同键去重**（`AllowDup = Domain[2].Size==4 && 值 != 0`）。
想投重复占位必须传 **1**，传 0 会走同键去重并返回已有地址。

### 真正的死结（结构性，不是参数问题）

`BootstrapPostInspireQuestion` 投递 `DbgInspireLoop` 键后会建出一个
MI = `DbgInspireLoop` 的挂起节点，但**没有任何方案的图1 消费这个键**——
调试壳图1 是 `{}`（空，源头方案形态）。

测过把图1 改成消费自身键（照 `BootstrapInspireLoop.lan` 的自指形态）：

```
{
	DbgInspireLoop
	( Engine )
	LoopRearmed
	Pending
}
```

结果 `[PQR]` 从 2 次变 3 次（自投递确实多跑了一轮），
但捕获器还是只有初始 2 次、`built=1` 还是 1 次。
而且这个改法有副作用风险：图1 非空后它不再是源头方案，
`inspire.start` 注册与首帧投递的语义都会变。

**轮次末端的决定性读数**：

```
[HEADSX] trF=2 trE=1 unF=6 unE=0 end=10     # Tractable 链只剩 2 个节点
```

捕获器节点（初建在 a=0 / a=5）已从链上消失且**没有重建**，链在空转。
所以问题不是"投递没发生"，而是"投递建出的节点无人消费、因而不会重建整条
捕获-构建链"。

### 结论

要让调试壳真正闭环，缺的不是一个节点，而是**一个消费 loop 键的入口方案**
（图1 消费 `DbgInspireLoop` 键、图2 是整条捕获-构建链）。
那等于把 `BootstrapInspireLoop` + `BootstrapInspireBuild` 在调试侧重写一遍，
而正式那套现在已经能拿到全部自举语境项（见上节移植）——
**结论是直接改用 `BootstrapInspireLoop`，不要在调试壳上继续加节点**。

**判据（下次先看这个）**：
- `[PQR]` 有打印但 `[BKC] built` 只有 1 次 → 投递成功但无人消费，缺入口方案
- `[HEADSX] trF` 很小且不再变化 → 链已空转，不是门控问题
- 这两条同时成立时，不要再调 `.lan` 参数，改架构。


## 换入正式整链（`BootstrapInspireLoop`）：已打通到捕获与构建

方案一（在调试壳上挂 `BootstrapPostInspireQuestion`）证伪后，改成**直接部署
正式编排链**，这条路走通了前两跳的关键一段。

### 三处必须同时具备，缺一不可

1. **自举标量语境项**（164099/164100-164104/164108/164114-164116/
   164125-164132…）——见"沙盒自举语境注入"节。
2. **流水线解法 SLM 项**（164098 主循环、164105-164107、164113、
   164121-164124）。它们装的是**解法本体**，从 `Bootstrap_KRS` /
   `Context_KRS` 档案读（SI 表照抄 `Startup.cpp`：
   `ContextConstructAssign=589864`(Context_KRS)、其余 `131112..131119`）。
   缺它们时整链只能跑一跳——构建完成后查不到下一段的 SLM。
3. **BSDM 候选字典里的范式条目**（见下）。

### 部署目标切换

`ServiceSandboxInspireStartFunction` 里把
`MaterializeSandboxSLM(0, "DbgInspireLoop", …)` 换成
`"BootstrapInspireLoop"`，失败时回落调试壳（保证沙盒不会因为档案缺失起不来）。

### 真正的隐藏门槛：捕获器不扫路由表

`BootstrapCatchInspire`（整链的捕获器）与调试壳的 `DbgCatchKeyedPending`
**取候选的来源完全不同**：

- `DbgCatchKeyedPending`：扫 `DbgRoutes` 路由表；
- `BootstrapCatchInspire`：扫 **BSDM 候选字典**（`Domain[1]`），
  按 `{父问题键, {参数名, 期望值}}` 的键域匹配。

而沙盒的 BSDM 候选页只有 5 条计算器分支（`RealCalc` → `RealCalcToInt*`）。
范式方案一条都没有，于是：

```
[BCR] pending=7 mi=ParadigmArithStep?     # 调试壳那一侧能看见
[CT] enter dom=2
[RETS] node=1 mi=BootstrapCatchInspire rsz=0 ord=1 k1=42435200   # BCR 写回是 0
[BK] enter … bcr=0 crsz=4                 # 构建拿到空 BCR
```

**修法**：在 `ServiceEngine.cpp` 的 `BranchCandidateRow Rows[]` 里加范式条目。

```
{ "ParadigmArithStep", "ParadigmArithStep", "ParadigmArithStep",
  "ParadigmArithStep", "MathUIntAdd" },
{ "MathUIntAdd", "MathUIntAdd", "MathUIntAdd",
  "MathUIntAdd", "UIntAdd" },
```

**判据列不能留空**：空字符串经 `StringToStreamFunction` 得到 Size=0 的流，
登进 BEPD 页后启动即在 `[BEPDlg-w] solinfo ok` 之后 AV。
范式这两条没有分支判据，用"参数名=值=父问题键"的自反判据占位——
恒真且是合法非空流。

### 验证读数（同一次运行）

```
[CAND] r5 load ParadigmArithStep      ← 新增行被加载
[CAND] r6 load MathUIntAdd
[CAND] logged=7                        ← 由 5 变 7
[BK] enter domsz=51 … bcr=8 crsz=128   ← 由 bcr=0/crsz=4 变有内容
[BKC5] item=0 a=7 claimed=1
[BKC] a=7 built=1                      ← 第一跳构建成功
RPLX=0 / PDMX 0xC0000005=0             ← 无回归
```

### 尚未打通的一环（下次从这里接）

第二跳没发生：`MathUIntAdd` 停在 `st=0x105`，`[CT] enter` 只有 1 次，
`mi=BootstrapInspireBuild` 计数为 0。

关键读数：整链的 `BootstrapBuildKeyedSolution` 节点虽然部署了
（`[DISP] a=2/a=6 mi=BootstrapBuildKeyedSolution`），但**参数树只建出 2 项**：

```
[PDLS] tree node=6 mi=BootstrapBuildKeyedSolution i=0 …
[PDLS] tree node=6 mi=BootstrapBuildKeyedSolution i=1 …
[PDMX] seh code=0xE06D7363 pdms=99 live=2 cst=14     ← 取第 3 个参数时抛
```

而 `BootstrapInspireLoop.lan` 里该节点写了 **21 个**参数
（`BCR LoopKey LoopSLM ConstructKey DispatchSLMSI …`），`.pi` 也逐条声明了
（`SuperIndex 164098/164099/164103/164106…`）。前两个（BCR、LoopKey）
取到了，从第三个起取不到。

**下一步要查的**：为什么 21 参数只实例化出 2 项。
优先看 `LoopSLM`(164098) 这个项——它是我用
`PutSvcItem(164098, PipeSLM, true)` 以**移动**方式注入的解法本体，
若语境项形状与 `.pi` 声明的 `SuperIndex` 取值期望不符，
`.` 参数树会在它之后整体中断（`cst=14` 正好是取参数值的
`EESGetMap.MapActive`）。验证手法：把 164098 单独读出来看 Size/ordset，
再和 `Startup.cpp` 的注入形态对比。


## 增量构建产出的 `Service_Base.exe` 可能启动即 AV

**症状**：改完代码 `MSBuild Service_Base.vcxproj`（增量）成功、产物也更新了，
但沙盒启动在 `[BOOTSEED] done` 之后立刻 `0xC0000005`，
连续两次重跑都一样（不是偶发）。`git checkout` 回退源码后重新增量构建
**仍然是坏的**——这一步最容易把人带进"是不是我上一个提交有问题"的误判。

**根因**：`Service_Base.exe` 是**静态链接**（`Application` + 20 个
`ProjectReference`）。增量构建只重编改动过的 .lib，其余沿用旧 .obj；
当依赖的头文件布局变化（本轮是 `.pi` 参数与 SLM 结构）时，
链接出来的 exe 内部结构不一致，启动期就踩空。

**修复/手法**：出现"改了无关代码却启动即崩"时，**先做一次全量 Rebuild**再判断：

```powershell
MSBuild.exe Q_A.sln -t:Rebuild -p:Configuration=Release -p:Platform=x64 -m
```

Rebuild 后同一份源码立刻恢复正常（本轮实测：44.8s → 81.9s 正常跑完，
`bcr=8`/`built=1` 都复现）。

**排查纪律**：
1. 启动期 AV 且发生在 `[BOOTSEED] done` 之类"业务开始之前" → 先怀疑构建，
   不要先怀疑逻辑；
2. 修复后必须**连续跑两次**确认稳定，单次成功不足以判定；
3. 判断"是我的改动还是构建问题"最快的办法：`git checkout` 掉改动 →
   Rebuild → 若仍崩就是构建/环境的锅。

## 整链第一跳已打通（当前落点）

正式编排（`BootstrapInspireLoop`）在沙盒里已经能完成**第一跳**，
可复现读数（`--rounds 6`，`rounds` 小于 6 会来不及跑到）：

```
[CAND] r5 load ParadigmArithStep / r6 load MathUIntAdd
[CAND] logged=7
[BCR] pending=7 mi=ParadigmArithStep?
[CT] enter dom=2
[BK] enter domsz=51 … bcr=8 crsz=128      ← 捕获到了
[BKC5] item=0 a=7 claimed=1
[BKC] a=7 built=1                          ← 第一跳构建成功
RPLX=0 / PDMX 0xC0000005=0
```

第二跳仍未发生（`MathUIntAdd` 停在 `0x105`、`mi=BootstrapInspireBuild` 计数 0），
卡点是整链 `BootstrapBuildKeyedSolution` 的 **21 参数只实例化出 2 项**，
`cst=14` 在取第 3 个参数时抛。试过"给 SLM 项先深拷贝再移动"
（照 `Startup.cpp` 的 `CopyElementFunction` + `PutInspireItem`），
结果沙盒启动即 AV、已回退——所以问题不在那一步的拷贝方式，
要往 `.pi` 的 `SuperIndex` 项取值路径查。


## 第二跳卡点的精确定位（已排除全部参数侧原因）

上一节把卡点归到"21 参数只实例化出 2 项"。本轮把**参数侧**的可能全部排除了，
所以下次不要再去查 `.lan` 写法或 `.pi` 声明。

### 已排除的三项（都实测过）

**① `.lan` 参数名与 `.pi` 声明完全对齐**

用脚本逐词比对 `BootstrapInspireLoop.lan` 里
`BootstrapBuildKeyedSolution ( … )` 的 23 个参数与 `.pi` 的声明键：

```
参数数 23 / 缺声明 []
```

一个都不缺。文件本身也正常（ASCII + CRLF，参数行长 29 字节，无截断）。

**② 34 个语境项全部正确分配**

```
[MAT] name=BootstrapInspireLoop lan-ok=1 pi-ok=1 loaded=1
[MAT] name=BootstrapInspireLoop maps first=1 second=3
[CTXALLOC] param=… × 34
```

`LoopKey LoopSLM ConstructKey DispatchSLMSI BuildKey BuildSLMSI
ContextConstructKey ContextConstructSLM CleanupAKey/ASLM LogoutAKey/ASLM
CleanupBKey/BSLM LogoutBKey/BSLM APosted BPosted DispatchBusy BuildBusy` …
34 个全在。**语境没问题**。

**③ 部署的确实是最新 `.lan`**

`MaterializeSandboxSLM` 是"先 probe `.lan`、能编译就编译"，不是读旧档案；
`lan-ok=1 loaded=1` 说明用的就是刚改的那份。

### 真正的现场：两张 QFM 同时在跑

```
[HEADSX] ks=00000234D7A59A70 trF=1 trE=1 unF=2 unE=0 end=6
[HEADSX] ks=00000234D8D1E460 trF=0 trE=6 unF=…        ← 另一张图
[HEADSX] ks=00000234D7A59A70 trF=2 trE=1 unF=6 unE=0 end=10
```

`end=6` 与 `end=10` 是**两个不同 QFM**。而派单序列是混的：

```
[DISP] a=0 mi=BootstrapInspireWindDown        ← 整链
[DISP] a=3 mi=DbgCatchKeyedPending            ← 调试壳
[DISP] a=4 mi=BootstrapConstructSolution      ← 调试壳
[DISP] a=5 mi=ServiceRouteDomain              ← 调试壳
[DISP] a=1 mi=BootstrapCatchInspire           ← 整链
[DISP] a=2 mi=BootstrapBuildKeyedSolution     ← 2 参数（调试壳签名）
[DISP] a=6 mi=BootstrapBuildKeyedSolution     ← 也是 2 参数
```

`a=6` 的 `[PDLS] tree` 只有 `i=0 / i=1` 两项、`[PDG]` 只取到
`k1=424B446F6D00`(BKDom) 与 `k1=02`(Engine)——**这是调试壳的 2 参数签名**。
整链那个 21 参数节点根本没出现在图上。

### 更正：`a=2` 确实是整链那个节点，2 项绑定是真的

进一步核对后要收回上面"误读"的说法。`a=2` 属于**整链刚部署的
`end=6` 那张图**（`[PB] relink a=0..6`，其中 a=1..6 全是 `st=0x7`
即 TraUntractable，是刚部署未执行的整链节点），不是调试壳遗留：

```
[C2ND] end=3 page=16      ← BootstrapInspireLoop 图2 正好 3 个节点
[C2ND] it=0/1/2 read-ok   ← 三个都建了（WindDown / CatchInspire / BuildKeyed）
[DISP] a=2 st=0x2 ante=1 mi=BootstrapBuildKeyedSolution
[PDLS] tree node=2 mi=BootstrapBuildKeyedSolution i=0 … i=1 …    ← 只有 2 项
```

所以"整链的 BuildKeyed 参数树只建出 2 项"是**真实存在的**，
而语境项（34 个）与 `.lan/.pi` 声明（23 个，无缺失）都是齐的。

**卡点收窄到工厂内部这一段**：`.lan` 的 21 参数 →
`FstreamConstructSolutionInformationFunction` 解析成
`SolutionLanguageNodeOrder.DomainTree` → 工厂
`CopyTreeOwning(AimNode.DomainTree, ParaOrder)` → 递归构造 →
`PutQuestionFlowMapFunction` 写回图。

`[C2ND] it=2 read-ok` 说明节点序读到了，但写回图后的 `DomainTree`
只有 2 项。

### 二分结果：写回**前**是 23 槽，写回后读回只有 2 项

加了指纹 `[C2NW]`（`SolutionFactory.cpp`，`PutQuestionFlowMapFunction` 之前）：

```
[C2NW] it=2 add=2 dtsz=368 dtn=23 rtsz=0 rtn=0
```

`dtsz=368 dtn=23` —— 写回前 `DomainTree` **23 槽 = 21 参数 + 2**，完全正确，
地址 `add=2` 也正确。而运行时：

```
[DOMX] n=2 dsz=32                    ← 只剩 2 项（32 字节）
```

**所以 `.lan` 解析、参数名、语境项、地址分配全都不是问题**，
丢失发生在 `PutQuestionFlowMapFunction` 写回 → 读回这一段。

### 试过但**无效**的修法（别再重复）

怀疑 `PutQuestionFlowMapFunction` 里那句
`memcpy(Slot.KeySpace, Src.KeySpace, Src.Size)` 只搬外层描述符数组、
`DomainTree`/`RangeTree` 这些子序拷的是**指针**（指向调用方临时节点的缓冲，
调用方随后 `ZeroElementFunction` 就把它清掉），于是加了一段：

```cpp
for (每个子槽) if (是序 && 有内容) {
    DeepCopyElementFunction(Sub, Deep);
    ReleaseElementFunction(Sub);
    Sub &= Deep;
}
```

**实测无效**：`[DOMX] n=2` 依旧，`[PDLS] tree node=2` 依旧只有 i=0/i=1。
已回退。

**这说明写回路径不是这一条**，或者写回后又被别处重置。
下一步要查的不是 `PutQuestionFlowMapFunction` 的拷贝方式，而是：

1. 整链部署（`[C2ND] end=3`，全流程只出现一次）之后，
   到运行时 `[PDLS] tree node=2` 之间，还有谁写过地址 2；
2. `SolutionFactoryConstructSecoundNodeOrderFunction` 的
   `PutQuestionFlowMapFunction` 是否就是 `end=3` 那次调用的那一个
   （`[C2NW]` 指纹在 `.devin` 里只出现一次 `dtn=23`，
   而 `[C2ND] end=3` 也只出现一次，两者应当对应，需确认地址是否同一张图）。

**注意 `[C2NW]` 打的是 stdout**，日志要去 `_dbgcase/daemon.out` 里看，
不在 `daemon_err.log`。

### 写后立即读回：写回是**对的**，问题在别处

再加一个 `[C2WR]`（`PutQuestionFlowMapFunction` 内、memcpy 之后立即读回）：

```
[C2NW] it=2 add=2 dtsz=368 dtn=23      ← 写回前
[C2WR] addr=2 slotsz=144 sub=23 srcsub=23   ← 写回后立刻读回
```

`sub=23 srcsub=23` —— 写回后**立即**读回就是 23 项，与源一致。
所以 `PutQuestionFlowMapFunction` 的 memcpy **没有问题**，写回是成功的。

### 一个重要的形状事实：节点只有 9 个 Element，装不下子序

`[C2WR]` 里的 `slotsz=144` 是关键：144 / 16 = **9 个 Element**，
而 `QuestionNode_Struct` 里 `DomainTree = 3`，它只是**一个 Element 描述符**。
21 个参数的实际序是 368 字节，**不可能**装在 144 字节的节点里——
节点持有的是指向子序缓冲的指针。

这解释了为什么"写回后立即读回是 23 项"仍可能是假象：
那一刻源缓冲还活着，指针有效；源一旦被清，
只有真正**持有**（深拷贝）的子序才能存活。

### 试过两次都无效的修法（别再重复）

两次都试了"memcpy 之后把序形态的子字段 `DeepCopyElementFunction` 重建"：

- 第一次：不加指纹，`[DOMX] n=2` 不变；
- 第二次：加 `[C2WD] addr=2 f=3 before=23 after=23` 指纹，
  深拷贝**执行了、项数也对**，但运行时依旧是 2 项。

两次都回退。结论：**问题不在 `PutQuestionFlowMapFunction` 的子序持有方式**。

### 下一个真问题：`[DOMX]` 根本不是图节点

`[DOMX] n=2 dsz=32` 是 `BootstrapBuildKeyedSolutionFunction` 的**入参 Domain**
（`SolutionBootstrap.cpp:7316`），不是图上的节点。
`dsz=32` = 2 个 Element，来自调用方组装的 Domain。

对照同一段日志：

```
[PDT0] node=6 mi=BootstrapBuildKeyedSolution … [0 sz=32 ord=1 n=2]   ← a=6 是调试壳的（2 参数）
[BKA] enter domsz=2 … [BK] enter domsz=51 … bcr=8                    ← 这也是 a=6
```

而整链那个节点是 a=2，它 `[PDLS] tree node=2` 也只有 2 项。

**两张 QFM 地址空间重叠**（`end=6` 与 `end=8`/`end=10` 里都有 a=2），
`[C2WR] addr=2`（部署期，end=6）与 `[PDLS] node=2`（运行时，另一张图）
**很可能不是同一个节点**。这个混淆在本项目已出现多次。

**下一步必须先解决"地址孤证"问题**：任何按地址的读数都要带上
**QFM 基址**（`ks=` 指针）才能确认是同一张图。建议给 `[PDLS]`/`[DOMX]`
/`[C2WR]` 都加上 QFM KeySpace 指纹，再做任何跨阶段比对——
在此之前所有"同一地址不同项数"的推论都不可靠。

### 下一步该查什么（换了方向）

不是参数绑定，而是**部署链路为什么把调试壳的图2 也带进来**：

1. `[IST] s6 post-deploy` 只打印 1 次、无 `loop-fallback`，说明部署入口只走了一次；
   但图里两套节点并存 → 调试壳的节点来自**别处**（路由表 slot 0 的
   `DbgInspireLoop` SLM，或 `SandboxPurgeServiceLoop` 没清干净）。
   先查 `SandboxResetQuestionMap` 之后、部署之前，
   `end=6` 那张图是谁建的。
2. 整链图2 只有 3 个节点（WindDown / CatchInspire / BuildKeyed-21参）。
   确认 BuildKeyed 那个节点为什么没进图——大概率是
   `BootstrapBuildKeyedSolution` 的 21 参数在**工厂构造阶段就失败**，
   节点被丢弃，于是图上只剩调试壳那份。
3. 判据：`[PDLS] tree node=N mi=BootstrapBuildKeyedSolution` 的项数
   **≥ 20** 才算整链那份；只有 2 项就是调试壳的，别混为一谈。

**这条误读的教训**：同一个 MI 名在图上有多个实例时，
不带实例标识（地址/QFM 基址）的聚合计数会把两套链混在一起，
很容易得出"参数只绑定了一半"这种错误结论。看 `[PDLS] tree` 必须
**逐 node= 看**，不能按 MI 名聚合。


## 第二轮卡点真正根因：全局元素没初始化，导致参数项是空的

**症状**：整链 `BootstrapBuildKeyedSolution`（21 参数）的派单
`[PDMX] cst=14` 每轮抛 `0xE06D7363`，节点按 2 参数签名退化执行，
第二跳永远不成立。

**表面误导有多强**：`[PDLS] tree node=2` 只有 i=0/i=1 两行、
`[DOMX] n=2 dsz=32`（2 项），看起来完全像"参数只绑了一半"。
于是前几轮一直在查 `.lan` 写法、`.pi` 声明、地址分配、
`PutQuestionFlowMapFunction` 的深拷贝——全部不是。

**真正的根因**：

```cpp
// Bootstrap_Base：全局元素 + 它的初始化函数
Element BootstrapInspireMapInformation;
bool InitializeBootstrapInspireMapInformationFunction(...)
{
    GetUIntElement(UIntElement) = 20;
    ResizeElementFunction(UIntElement, BootstrapInspireMapInformation);
    memcpy_s(BootstrapInspireMapInformation.KeySpace, 20,
        (char*)"BootstrapInspireMap", 20);
}
```

`Q_A_Start` 启动时会调这个初始化函数；**沙盒 `--sandbox` 路径从不调**，
于是这个全局是**空元素**。移植自举语境注入时直接
`CopyElementFunction(BootstrapInspireMapInformation, LoopKeyCopy)`，
拷进去就是个 `Size=0` 的项。

整链参数树第 1 项（BCR 之后）正是 `LoopKey`(164099)。取它时
`EESGetMap.MapActive` 对空项抛 `0xE06D7363` → `cst=14` 中断 →
后面的参数全部不解析 → 节点按 2 参数签名退化。

**修法**：注入前先调官方初始化函数（不要自己 memcpy 字节，格式会漂）：

```cpp
Element InitD, InitR;
NewUIntElementFunction(EmptyElement, InitR);
try { InitializeBootstrapInspireMapInformationFunction(InitD, InitR); }
catch (...) {}
ReleaseElementFunction(EmptyElement, InitR);
// 校验：应为 20
fprintf(stderr, "[BOOTSEED] loopkey sz=%u
",
    (unsigned)BootstrapInspireMapInformation.Size);
```

**验证读数（同一次运行，前后对比）**：

```
# 修前
[PDG] node=2 …                     只解析 2 项，随后 cst=14
[BKA] enter domsz=2                退化签名

# 修后
[BOOTSEED] loopkey sz=20
[PDG] node=2 …                    23 项全解析
[BKA] enter domsz=23              完整 21 参数
[BKA] i=0 key="0" kl=128           BCR
[BKA] i=2 key="…" slmsz=23         LoopKey + LoopSLM
[BKP] n=8                          8 个键对全解析
[BK] enter domsz=23 flags=4 pairs=8 bcr=8
[PDMR] a=2 ok=1                    整链真正执行了
cst=14 计数 = 0                    （修前每轮都抛）
```

**教训（可直接复用的排查手法）**：
"某参数之后全部解析不到" 这类形态，**先怀疑该参数项本身是空的**，
而不是怀疑参数太多/绑定逻辑。
判据：`[PDG] node=N i=k` 在 k 处**没有输出就跳到 SEH**，
说明不是"取到空值"，而是取值过程抛异常 → 该语境项形态不合法（空项最常见）。
查到语境项后，第一件事是看它来源的**全局元素有没有被初始化**——
从 `Q_A_Start` 移植代码到别的路径时，`Initialize*Function` 这类
"显式初始化全局"的调用最容易漏，而且漏了不报错，只是得到一个空元素。

## 移植 `Q_A_Start` 到其他路径的通用清单

从 `Startup.cpp` 往沙盒等其它启动路径搬运初始化时，按这个顺序核：

1. **全局元素先初始化**：所有 `Initialize*Function`
   （本轮漏了 `InitializeBootstrapInspireMapInformationFunction`，
   直接导致上面那条长链的卡点）。
2. **标量语境项**（PutInspireItem 那一批）。
3. **解法本体项**（SLM，从档案读，注意先 `CopyElementFunction` 再移动）。
4. **候选字典条目**（BSDM 页；捕获器只从这里取候选，
   不扫路由表——见前面章节）。
5. 每一项都要有"注入成功"的指纹（如 `[BOOTSEED] loopkey sz=20`），
   否则空项会一路潜伏到最后才以"莫名其妙的 C++ 异常"形式爆出来。


## 整链还缺"引导段"：`BootstrapInspireInitialize` 从未执行

21 参数打通后，整链第一次真正跑起来（`[PDMR] a=2 ok=1`），
但匹配环节报：

```
[BKP] n=8: [0 BootstrapInspireMap] [1 BootstrapConstructTask]
           [2 BootstrapConstructBuild] [3 BootstrapContextConstruct]
           [4..7 CleanupA/LogoutA/CleanupB/LogoutB]
[BKD] nomatch it=0 k=1 node=ParadigmArithStep domain=BootstrapConstructTask
[BKC] bcr n=8 valid=2
```

`BCR` 里是**业务节点**（`ParadigmArithStep`），Domain 的键对全是
**基础设施键**——两边根本不在一个语义层，所以匹配不上是必然的。

### 为什么会这样：loop 的参数键对不是用来解业务问题的

`BootstrapBuildKeyedSolution` 的 Domain 是
`{BCR, LoopKey,LoopSLM, ConstructKey,ConstructSLM, BuildKey,BuildSLMSI …}`。
`BCR` 里的业务节点只有配上**对应的 SLM** 才能构建，而这里能配上的
只有基础设施几张 SLM（dispatch/construct/build/cleanup…）。

它的职责是"**推出下一段流水线**"，不是"直接解业务问题"。业务构建要由
被推出的 `BootstrapInspireBuild` 子方案去做。

而 `BootstrapInspireBuild` 的推出依赖 `ConstructKey`(164103) 被投递。
投递 `ConstructKey` 的正是 **`BootstrapInspireInitialize`**：

```
# BootstrapInspireInitialize.lan 图2（图1 为空 = 源头方案）
BootstrapConstructInspireSLMSolution ( LoopSLM Engine ACM ) → InitProduced
BootstrapPostInspireQuestion ( Engine HeuristicKeyA ) → PostAddressA
BootstrapPostInspireQuestion ( Engine HeuristicKeyB ) → PostAddressB
BootstrapPostInspireQuestion ( Engine ConstructKey )  → PostConstruct   ← 关键
BootstrapDriveInspireEngine  ( Engine )               → DriveResult
```

**沙盒路径直接 `MaterializeSandboxSLM("BootstrapInspireLoop")` 部署 loop，
从未跑 `BootstrapInspireInitialize`**：

```
grep -c "BootstrapInspireInitialize" daemon_err.log   →  0
grep -c "mi=BootstrapInspireBuild"    daemon_err.log   →  0
```

### 所以剩余工作的次序

1. 让沙盒在部署 loop 之后，把 `BootstrapInspireInitialize` 跑一遍
   （它的 SLM 已由 `[BOOTSEED]` 注入到 164113）；
2. 它会投 `ConstructKey` → 按 `PosterTable`
   （`164103 → ConstructPost`, `Bootstrap_KRS` 0x20104）物化海报方案
   → 建出 `BootstrapConstructTask` 占位；
3. 该占位被捕获后由 `BootstrapInspireBuild` 消费，用 `ConstructKey`/
   `BuildKey` 那几个 SLM 把业务节点真正构建出来。

**查这一段的指纹**：`PosterTable`（`SolutionBootstrap.cpp` 约 9035 行）
是"键 → 专属海报方案"的注册表；投递键时按它找 SLM。
`164103 → ConstructPost`、`164104 → BuildPost`（在 `Context_KRS` 0x90029）。

**注意**：`ConstructPost.lan` 图1 为空、图2 是
`BootstrapInspireTask / EmptyElement / EmptyElement / Pending`——
它是"按名解析某个父问题键"的入口（海报方案），
不是业务方案，别把它当业务链去改。


## 引导段验证：Initialize 能部署执行，但 PostInspire 拿到的 Engine 不完整

按上节次序真的把 `BootstrapInspireInitialize` 接进沙盒（部署 loop 之后）：

```cpp
// 从语境项 164113 取 InitSLM，再
BootstrapConstructInspireSLMSolutionFunction({InitSLM, Engine, ACM}, Ret)
```

**部署与派单都成功了**：

```
[BSTG] init-slm have=1 sz=112
[BSTG] init-deploy ret=1 ok=1
[DISP] a=3 mi=NewUIntElement
[DISP] a=5 mi=BootstrapLoadInspireDictionaries
[DISP] a=6 mi=BootstrapConstructInspireSLMSolution
[DISP] a=7 mi=BootstrapPostInspireQuestion
```

说明这条引导路线本身是通的——`Initialize` 的图2 节点链会被正常实例化并逐个派单。

**但卡在第一个 `BootstrapPostInspireQuestion`**：

```
[PDLS] tree node=7 mi=BootstrapPostInspireQuestion … tn=2
[GV] av=addr=0000000000000008 write=0
#0 rva=D1C54 → ThreadExecBody+0x25
#4 rva=1A0349 → BootstrapPostInspireQuestionFunction+0x5a9
```

反汇编 `+0x5a9` 是三级解引用：

```
mov rax,[rdi]        ; Domain[0] = Engine
mov rcx,[rax+18h]    ; Engine->…
mov rax,[rcx+28h]
mov ecx,[rax]        ; ← 崩在这里
```

即 `Engine` 元素本身存在但**形状不完整**——
`GetEleOrder(Domain,0)` 拿到的是个空壳，取 `KRSPDZ_QuestionMap` 时踩空。
`tn=2` 说明参数树有两项（Engine + Key），参数**数量**对，
问题在 Engine 的**内容**：`DeployLoopSolution` 之后引擎可能已被
换/清，`Initialize` 部署到的与 PostInspire 读到的不一定是同一个。

**已回退这一步**（`git checkout Service_Base/h.cpp/ServiceEngine.cpp`），
基线保持：`[BOOTSEED] loopkey sz=20`、`[BKA] enter domsz=23`、
`built=1`、`RPLX=0` 都在。

**顺带查清一件事**：`[GV] av=addr=FFFFFFFFFFFFFFFF`（16 次）**不是我引入的**，
回退后仍在。它是既有防御路径——拿 `UINT_MAX` 哨兵地址去读节点时的
正常拒绝，不是新故障。判据：`av=addr=0xFFFFFFFFFFFFFFFF` 与
`av=addr=0x8`/`0x28` 要分开看，前者是哨兵、后者才是真踩空。

### 下一步该查的

`DeployLoopSolution` 与 `BootstrapConstructInspireSLMSolution` 两次部署
之间，引擎元素的所有权/内容发生了什么。具体：

1. `DeployLoopSolution` 之后 `Engine` 是否被 `&=` 移交过
   （本项目已多次出现"引擎被搬空后仍被当有效"的坑）；
2. `BootstrapConstructInspireSLMSolutionFunction` 参数用的是
   `GetEleOrder(Domain,1)`（Engine）与 `GetEleOrder(Domain,2)`（ACM），
   要从 **EES/Env 里重新取**一份干净视图，而不是复用 `DeployLoopSolution`
   用过的那份；
3. 判据：在部署前后各打一次 `Engine` 的 `Size` 与
   `KRSPDZ_QuestionMap` 的 `KeySpace`，形状变化一目了然。


## 引导段完整跑通（且证明了引擎没被用坏）

上一节把 `BootstrapPostInspireQuestion` 的 `+0x5a9` 崩归因到"Engine 空壳"，
**这个归因是错的**——那是我自己代码的 bug：部署域用一个**已经被
`ReleaseElementFunction` 释放过**的计数器元素去 `UIntNewElementOrderFunction`，
于是在已释放的 KeySpace 上建序。

修掉之后引导段全程干净：

```
[BSTG] pre-init   esz=160 qks=1 qsz=48 qn=3
[BSTG] init-slm   have=1 sz=112
[BSTG] init-deploy ret=1 ok=1
[BSTG] post-init  esz=160 qks=1 qsz=48 qn=3      ← 前后完全一致
```

`pre-init` 与 `post-init` 一模一样，**推翻**了"`BootstrapConstructInspireSLMSolution`
会把引擎用坏"的猜测。

**教训**：`ReleaseElementFunction` 之后复用同一个 `Element` 变量做
`UIntNewElementOrderFunction`（或任何会重新分配的操作），
会对着已释放的 KeySpace 干活。这个项目里已有多个 `ZeroElementFunction`
要求（先 Zero 再复用）；这里是 **Release 之后必须重新
`New*ElementFunction`**，不能只 `Zero`——因为 Release 已经把
KeySpace 还回去了。

### Initialize 节点链确实按序实例化

```
[DISP] a=4 mi=UIntSuccessor
[DISP] a=5 mi=BootstrapLoadInspireDictionaries
[DISP] a=6 mi=BootstrapConstructInspireSLMSolution
[DISP] a=7 mi=BootstrapPostInspireQuestion
[DISP] a=8 mi=BootstrapPostInspireQuestion
```

顺序与 `BootstrapInspireInitialize.lan` 图2 完全对应。

### 新的卡点：Initialize 链被**图代际**拦住

```
[GATE] hold a=4 mi=UIntSuccessor          p3=hit1/rdy0
[GATE] hold a=5 mi=BootstrapLoadInspire…  p4=hit0/rdy0
[GATE] hold a=6 mi=BootstrapConstruct…    p5=hit0/rdy0
[GATE] hold a=7 mi=BootstrapPostInspire…  p6=hit0/rdy0
```

根在 a=4：它等地址 3，`hit1`（该地址本轮有命中）但 `rdy0`（未写回）。
a=5 起全是 `hit0` —— 前驱地址属于**另一代 QFM**，当前图里没有。

这与前面多节记录的是同一个结构性问题：**Initialize 被单独部署成一张图，
它的前驱引用指向旧图的地址**。

### 关键差别：正式启动不是靠"泵 step" 驱动它的

`Startup.cpp` 的做法是：

```cpp
BootstrapConstructInspireSLMSolutionFunction(DeployDomain, Deployed);
if (DeployOK) {
    // 初始化节点逐个执行，末节点驱动专用引擎跑主循环至 PDZ_End
    KRSPollingDrivenZeroRecursionMainFunction(
        EmptyElement, GetEleOrder(Environment, Environment::KRSPDZ));
}
```

**它是一次性的递归主循环驱动**，不是沙盒那种"外部反复泵 step"。
所以要让 Initialize 的链在自己的图代际里跑通，
沙盒里也需要在部署后立即用
`KRSPollingDrivenZeroRecursionMainFunction` 跑一轮，
而不是把它留在图里等外部 step。

**下一步**：把引导段改成"部署 → 立即
`KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, KRSPDZ)` → 再交回沙盒泵"。
注意递归主循环会一直跑到 `PDZ_End`，长轮询型节点可能吃掉很长时间，
需要给沙盒的 step 超时留余量（本轮一次运行已到 110 秒）。


## 递归主循环驱动引导段：用对引擎会挂住，用错引擎是空跑

按上一节方案把 `KRSPollingDrivenZeroRecursionMainFunction` 接进引导段，
两次实验给出了**一对互补的读数**，把问题定死在"引擎实例"上。

### 用 `Env` 的 `KRSPDZ`：立即返回，但是空跑

```
[BSTG] driven
[BSTG] post-drive esz=160 qks=1 qsz=48 qn=3
[VALA] end=0 n=0 bit0=0
[ALLOTQ] ks=000001DF18167D50 end=0 head=4294967295
```

递归主循环立刻结束（`end=0` = 图是空的），引擎形状也没变。
对照同一份日志：

```
[HEADSX] ks=000001DF18167580 end=10     ← Initialize 实际部署进去的那张图
```

**两个 `ks` 不同**：`Env` 的 `KRSPDZ` 与 `DbgInspireFetch` 取回的专用
`Engine` **不是同一个引擎实例**。用 `Env` 侧驱动等于对着空图跑一圈。

### 用 `Engine`（正确的那个）：图有节点，但挂住不返回

```
[BSTG] post-init esz=160 qks=1 qsz=48 qn=3
（此后没有 [BSTG] driven）
```

600 秒后才被外部超时打断，`built=1` 也丢了。
说明递归主循环在这个引擎上**不会自己走到 `PDZ_End`**——
Initialize 链里的长轮询/等待型节点让它一直转。

已回退。基线保持：`built=1`、`RPLX=0`、`domsz=23`、`loopkey sz=20`。

### 由此确认的两条判据

1. **`Env` 的 `KRSPDZ` ≠ 专用 `Engine`**。任何"驱动/泵进"都要用
   `DbgInspireFetch` 取回的那个 `Engine`，否则是空跑。
   判据：驱动前后各打一次 `Engine` 的 `qsz/qn`，以及
   `[ALLOTQ] ks=` 的 `end`——`end=0` 就是选错了引擎。
2. **递归主循环不适合"嵌在沙盒启动里同步跑"**。它会跑到 `PDZ_End`，
   而这个工程里的等待型节点会让它长时间不返回。正式启动能这么做，
   是因为那是一整轮独立进程生命周期；沙盒是"起好之后反复泵 step"，
   语义不同。

**下一步方向**：不要试图同步跑完整条 Initialize 链。改成
"部署 Initialize 后**只推进一步**"（等价于沙盒自己的单次 step 语义），
或者干脆找出 Initialize 里那个会让链停住的节点，把它换成
非等待形态再交给沙盒泵。

### 顺带排掉一个假回归

同一份回退后的二进制，`--rounds 4` 跑 124.6 秒正常；
`--rounds 6` 两次都到 600 秒超时。**不是回归，是轮数与长轮询叠加**。
判据：改小 `--rounds` 若恢复正常，就不是代码问题。


## 引导段卡点的精确位置：a=3 执行成功但没有 `MKRDY`

按"找出让链停住的节点"这个方向查，Initialize 链的实际执行情况是：

| 地址 | MI | `[PDMR] ok=1` |
|---|---|---|
| a=3 | `NewUIntElement` | **有** |
| a=4 | `UIntSuccessor` | 无（`p3=hit1/rdy0`） |
| a=5..8 | 其余 | 无（`p4..p7=hit0`） |

**只有第一个节点真正执行了**，后面全部被前驱门控拦住。
而 a=4 的读数 `p3=hit1/rdy0` 是关键：`hit1` 说明地址 3 在本图命中，
`rdy0` 说明 **a=3 没有把输出登记为"已就绪"**。

对照同一份日志：`[MKRDY]` 只对 `a=0`（WindDown）出现，
**a=3 一条都没有**。

### 写回就绪标志的唯一位置

`PollingDriven_Base.cpp` 里，节点收尾写回后才有：

```cpp
// Range 为空 → 直接 return，**不标记 KeyReady**
if (NullElementSetTest(Range, NullElementSet)) {
    bool ForceZero = (Held.MI[0] != 0 && strcmp(Held.MI, "ReleaseElement") == 0);
    if (!ForceZero) {
        if (PDProbeOn()) { fprintf(stderr, "[RET] skip-null-put
"); }
        return true;           // ← 没有 PdZRoundMarkKeyReady
    }
}
... PutMap ...
PdZRoundMarkKeyReady(Held.Node);
fprintf(stderr, "[MKRDY] a=%u back=%d
", Held.Node, (int)Back);
```

所以 **"没有 `[MKRDY]`"只有一个含义：Range 被判定为空，走了 `skip-null-put`
提前返回**。下游于是永远 `rdy0`，整条链在第二个节点处死掉。

### 但 `NewUIntElement` 的产出看起来是合法的

```cpp
bool NewUIntElementFunction(...) {
    Range.Size = sizeof(unsigned int);
    Range.KeySpace = new char[Range.Size];
    GetUIntElement(Range) = 0;
}
```

Size=4、非空、值 0——`NullElementSetTest` 应当为假。
而 `[PDT] node=3 … [1 sz=4 ord=0 n=0]` 也显示输出槽有 4 字节。

**矛盾点**：输出槽有内容，但写回路径判它为空。
这说明 `Range`（写回函数的形参）与 `[PDT]` 看到的那个槽**不是同一个对象**——
即节点结果从 PD 内部传到写回函数时丢失了引用。

**下一步**：在写回函数入口打 `Range.Size/Range.KeySpace` 与
`Held.MI`，确认是"传进来就是空"还是"中途被判空"。
判据：
- 若 `Range.Size==0` 而 `[PDT]` 显示 4 → 传递丢了；
- 若 `Range.Size==4` 却仍走 skip-null-put → `NullElementSetTest`
  对该形状判真（叶子对偶形态误判）。

### 顺带记：`--rounds` 与超时的关系

同一份二进制 `--rounds 4` 约 125 秒、`--rounds 6` 两次到 600 秒超时。
**轮数与长轮询叠加**，不是代码回归。排查时先降 `--rounds` 排除环境因素。


## `MKRDY` 缺失的答案：`NewUIntElement` 根本没进写回，被 placeholder 跳过

上一节留的二分（"传进来就是空" vs "判空误判"）**两种都不是**。
加了 `[WbIn]` 指纹（写回入口打 `Range.Size/KeySpace/nullset`）之后：

```
[WbIn] 计数按地址分布：
  a=0  22 次   (WindDown)
  a=1   3 次
  a=2  12 次
  a=11  3 次
  a=3   0 次   ← NewUIntElement 一次都没进写回
```

**a=3 压根没走到写回函数**，所以 `NullElementSetTest` 那条判断都没执行。
之前"Range 被判空"的推断是错的。

### 真正的分支：placeholder 已被更新 → 跳过写回

`PollingDriven_Base.cpp` 写回函数里，在形状判断**之前**还有一段：

```cpp
bool HasNewer = ReadEES(EP, Probe) && Probe.KeySpace != nullptr && Probe.Size > 0 &&
                !(Probe.Size == LK.Size &&
                  memcmp(Probe.KeySpace, LK.KeySpace, LK.Size) == 0);
if (HasNewer) {
    // 语境的当前值与签出时记录的原值不同 → 认定"已有更新" → 跳过写回
    ZeroElementFunction(EmptyElement, Range);
    return true;                    // ← 没有 PutMap、没有 MarkKeyReady
}
```

判据是**签出时的原值 `LK` 与语境当前值 `Probe` 逐字节比对**，不同即认为
"这个槽已经被人写过更新的值"，于是本次结果丢弃。

### 由此得到的判据

**"没有 `[MKRDY]`"有两个互斥来源，必须靠 `[WbIn]` 区分**：

1. `[WbIn]` **有**该地址、且 `nullset=1` → 走了 skip-null-put；
2. `[WbIn]` **没有**该地址 → 走了更早的 `HasNewer` 跳过。

本轮命中的是第 2 种。这个区分在下一次排查时能省一整轮。

### 当前定位（下一步从这里接）

`NewUIntElement` 的输出槽 `One` 在 `BootstrapInspireInitialize.pi` 里声明为
`String ... Login`，初值就是字符串 "One"。而 `NewUIntElement` 写入的是
**UInt（Size=4）**。签出时记下的原值是 4 字节字符串片段，
语境当前值也是它——但笔数/内容比对一旦不匹配就会走 `HasNewer`。

要确认的是：`One` 这个槽在签出→写回之间**被谁改过**。
优先怀疑 `[BOOTSEED]` 那批 `PutSvcItem` 里的常量注入
（164114..164116 走的是 UInt 常量槽），以及
`InitSandboxCommonVarsGuarded` / `SeedSandboxLoginVarsGuarded`
在部署后对同名 `Login` 项的重新播种。

**验证手法**：在 `HasNewer` 判定处打 `LK.Size`、`Probe.Size` 与两者前 8 字节，
就能直接看到"原值 vs 当前值"分别是多少、是被谁写成了什么。


## 根因定死：无输入节点永远拿不到"持有记录"，输出永不写回

`[WbIn]`/`[Wb2]` 两个写回入口指纹都显示 **a=3 一次都没进来**。
往上翻到写回函数的前置门控，答案只有一处：

```cpp
PDHeldRec Held;
bool Owned = PDHeldTakeRec(
    GetEleOrder(Domain, QuestionTreeNode).KeySpace, Held);
if (!Owned) {
    // 构造中途失败/空 Get 抛出的 PD 未持有此叶
    if (PDProbeOn()) { fprintf(stderr, "[RET] skip-notowned
"); }
    return true;                     // ← 没有 PutMap、没有 MarkKeyReady
}
```

而持有记录只在**成功 Occupy 之后**登记：

```cpp
// 构造阶段，Occupy 成功后
PDHeldMark(GetEleOrder(Domain, QuestionTreeNode).KeySpace);   // 第 552 行
```

**无输入节点（`Domain` 为空、两槽皆空）不会 Occupy 任何叶，
因此永远 `Owned == false`，输出永不写回。**

实测链条完全吻合：

```
[DISP] a=3 mi=NewUIntElement          ← BootstrapInspireInitialize 图2 首节点
[PDT]  node=3 … [1 sz=4]              ← 输出槽确实产出了 4 字节
[PDMR] a=3 ok=1                       ← PD 内部执行成功
（无 RETS / 无 WbIn / 无 Wb2 / 无 MKRDY）
[GATE] hold a=4 mi=UIntSuccessor p3=hit1/rdy0   ← 下游永远等不到
```

`hit1` 表示地址 3 在图里、节点跑过了；`rdy0` 表示结果没进共享槽。
**不是"值被判空"，是整段写回被跳过。**

### 为什么这条难找

`[PDMR] a=3 ok=1` 看上去是"成功"，正常人不会再追。
而 `skip-notowned` 被 `PDProbeOn()` 门控，默认不打日志，
所以默认日志里**没有任何一条**指向这里。

**判据（可直接复用）**：
`[PDMR] ok=1` + **没有 `[MKRDY]`** + 该节点 `Domain` 两槽皆空
→ 就是这个门控。三者缺一不能定论（有输入节点未持有也可能是并发他人持有）。

### 尝试过的修法与为什么失败

按"无输入节点豁免持有判定"改：

```cpp
bool NoInput = NullElementSetTest(TN, NullElementSet) &&
    NullElementSetTest(GetEleOrder(TN, 0), NullElementSet) &&
    NullElementSetTest(GetEleOrder(TN, 1), NullElementSet);
if (NoInput && !NullElementSetTest(Range, NullElementSet)) {
    Held.Node = 0; Held.MI[0] = 0; Owned = true;
}
```

**沙盒启动即 `0xC0000005`**，已回退。
说明 `Held` 在后续路径里被当作"有意义的持有记录"使用
（`Held.MI` 参与 `ForceZero` 判定、`Held.Node` 参与 `MarkKeyReady`），
把 `Held.Node = 0` 塞进去会让它去标记一个不存在的地址。

**正确的改法方向**：不要伪造持有记录。而是在
`PDHeldTakeRec` 之前就把"无输入节点"分流出去，走一条**不需要 Held**
的写回路径（自己组 `EESParameter` 并 `MapActive(PutMap)`，
`MarkKeyReady` 直接用当前 `CycleAddress`）。这条未实施。

### 顺带：增量构建再次干扰判断

回退源码后 `MSBuild Q_A.sln -t:Rebuild` 仍产出**旧行为**的二进制，
再跑一次还是启动期 AV。直到删掉 `Polling_Base/x64/Release/*.obj`
与 `x64/Release/Polling_Base.lib` 后重建才恢复。

**判据**：`Rebuild` 之后行为没变 → 手动删该工程的 `.obj` 和 `.lib` 再建。
这条和前面"增量产物不可靠"是同一类坑，但 `-t:Rebuild` 并不能保证
覆盖所有工程，需要按工程点名清理。


## 无输入节点写回：两次实施都失败，但失败原因精确定位

按上节方案，在 `else` 分支入口处分流无输入节点、走独立 `PutMap` 路径
（不碰 `Held`）。试了两个判据，都没成功，且第二次的原因很有价值。

### 尝试一：判据"两槽皆空" → 一次都没命中

```cpp
bool NoInput = NullElementSetTest(TN, NullElementSet) &&
    NullElementSetTest(GetEleOrder(TN, 0), NullElementSet) &&
    NullElementSetTest(GetEleOrder(TN, 1), NullElementSet);
```

`[NOIN]` 计数 **0**。查 `NewUIntElement` 的实际形状：

```
[PDLS] unbound node=3 mi=NewUIntElement l0(0B) l1(0B) leafsz=0 h0=0
[PDT]  node=3 … [0 sz=0 ord=1 n=0] [1 sz=4 ord=0 n=0] [2 sz=24 ord=0 n=0]
```

**槽 1 是 4 字节非空**——它是"输出绑定名"，无输入节点同样会带。
所以"两槽皆空"这个判据永远不成立。`QuestionTreeNode` 的两槽语义是
`{输入叶, 输出绑定}`，**不是两个输入**。

### 尝试二：判据放宽到"只看槽 0" → 沙盒启动即崩

```cpp
bool NoInput = NullElementSetTest(TN, NullElementSet) &&
    NullElementSetTest(GetEleOrder(TN, 0), NullElementSet);
```

启动期 `0xC0000005`。原因：这个条件会把**所有"槽 0 为空但槽 1 有绑定名"
的节点**都吞进来——那不是"无输入"，而是"输入叶在当前轮没取到值"
（构造期空 Get 的常见形态）。这类节点原本靠持有门控被安全跳过，
现在被强行 PutMap 写回，把别人的槽写空 → 后续 checkout 全抛 → 崩。

已回退。基线保持：`built=1`、`RPLX=0`、`domsz=23`。

### 由此得到的判据

**"槽 0 空"不等于"无输入"**。两者必须再分一层：

- 真·无输入（如 `NewUIntElement EmptyElement One`）：`Domain` 的
  **参数树项数为 0**，节点根本不声明任何输入参数；
- 假·无输入（构造期空 Get）：参数树**有**输入项，只是这一轮没取到值。

**区分办法**：看 `MapInformation` 对应的 `.lan` 节点签名里参数表是否为空，
等价地看节点 `DomainTree` 的项数是否为 0
（`[PDLS] tree node=N … tn=0`），而**不是**看 `QuestionTreeNode` 的两槽。

这条没做完的修复要按这个判据重来：先确认 `DomainTree` 项数为 0，
再放行独立写回。

### 顺带：增量构建的清理要按工程点名

两次实验都执行了
`rm -f Polling_Base/x64/Release/*.obj x64/Release/Polling_Base.lib`
再构建，行为才与源码一致。只做 `-t:Rebuild` 不够。


## 重要纠正：业务节点根本不进那个写回函数

前两节把"无输入节点不写回"当成根因，**方向错了**。
用 `[ElseIn]` 指纹（在写回函数 `else` 分支入口打 MI 与槽 0 形状）
把所有进入者的 `mi` 聚合起来：

```
250  BootstrapInspireWindDown      ← 基础设施
 40  KRSPollingDrivenZeroRecyclePD ← 基础设施
 11  KRSPollingDrivenZeroReplace   ← 基础设施
```

**只有零轮询机自己的机件节点会进这个写回函数**。
`NewUIntElement`、`UIntSuccessor` 这些业务/阶段节点**一次都没进来**。

所以"`Owned == false` 导致不写回"这个推断——虽然代码路径确实存在——
**与 a=3 的实际现象无关**。a=3 压根没走到这里。

### 这个函数是什么

`RecursionQuestionNodeDestructMapDomainPollingDrivenFunction`
名字里的 `Destruct` 是关键：它是**机件节点的回收/释放**路径，
处理的是 `Replace/RecyclePD/WindDown` 这类常驻节点的叶回收，
不是"普通节点执行完写回结果"。两者是不同机制。

### 于是 a=3 的真实情况

`NewUIntElement` 的 Domain 是 `NullElementSet`（`Map NewUIntElement(&NullElementSet, ...)`），
即**它根本不声明输出参数槽**。`[PDMR] a=3 ok=1` 之后没有 `[RETS]`/`[MKRDY]`
是**正常的**——它没有要写回的槽。

那 `a=4 UIntSuccessor` 的 `p3=hit1/rdy0` 就不是"a=3 没写回"，
而是 **a=3 与 a=4 之间没有建立起共享槽的传递**：
`UIntSuccessor ( One -> One )` 的 `One` 是 `Login` 项，
`p3` 指向的是地址 3 这个**节点**而不是槽，门控按节点地址要"输出就绪"，
而 `NewUIntElement` 这类节点按设计不会产生节点级输出就绪标记。

### 判据（避免下次再走错）

**在断定"某节点没写回"之前，先确认它会进哪个写回路径**。
不是所有节点都走同一套结算：

| 节点类型 | 写回机制 |
|---|---|
| 机件（Replace/RecyclePD/WindDown…） | `Recursion...Destruct...`（`[RETS]`/`[MKRDY]`/`[ElseIn]`） |
| 业务/阶段算子 | PDMain 内的 Occupy→执行→Put，走 `EESPutMap` |
| `Domain = NullElementSet` 的生成算子 | **无输出槽，不写回**（`NewUIntElement` 属此类） |

**`[ElseIn]` 只有机件节点**这一条，就是最快的分界判据。

### 下一步（换了方向）

问题不在"写回"，而在**Initialize 图的节点间前驱语义**：
`BootstrapInspireInitialize.lan` 图2 里
`NewUIntElement → One → UIntSuccessor ( One → One )` 这条链
让 `One` 既是 a=3 的输出、又是 a=4 的输入和输出。
`UIntSuccessor` 的 `p3=hit1/rdy0` 表示它在等**节点 3 的输出就绪**，
而节点 3 是 `NewUIntElement`（无输出就绪概念）。

**要查的是**：`UIntSuccessor` 这种"原地自增"节点，
它的前驱门控是否应该等前驱的**节点级就绪**，还是等**共享槽里的值**。
正式启动用 `KRSPollingDrivenZeroRecursionMainFunction` 时分派语义与沙盒不同，
很可能在正式路径下 `NewUIntElement` 是被当作"已就绪"处理的。


## 卡点真正收敛到：`UIntSuccessor` 的参数树是 0 项

上一节把问题重新定义为"门控该等节点就绪还是槽值"。追下去发现**门控不是问题**：

```
[GATE] hold a=4 mi=UIntSuccessor … p3=hit1/rdy0     ← 第 1 轮，被拦（正确：前驱本轮刚跑）
[DISP] a=4 st=0x2 ante=1 mi=UIntSuccessor          ← 第 2 轮，过了门控
[PDT0] node=4 … [0 sz=0 ord=1 n=0]                 ← 但 DomainTree 是 0 项
[PDMX] seh code=0xE06D7363 pdms=99 live=3 cst=14   ← 取第 1 个参数时抛
[PDMR] a=4 ok=0 mi=UIntSuccessor
```

`[GATE] hold a=4` 全程只出现 **1 次**，第 2 轮就放行了。
所以"永远被拦"是误读——门控按设计工作，**真正挡住的是参数树为空**。

### 决定性对比：只有 a=3 / a=4 的 DomainTree 是 0 项

```
node=3  (NewUIntElement)          [0 sz=0   ord=1 n=0]   ← 本就无参数，正确
node=4  (UIntSuccessor)           [0 sz=0   ord=1 n=0]   ← 应有 1 项，错
node=2  (BootstrapBuildKeyed…)    [0 sz=368 ord=1 n=23]  ← 正确
node=1  (BootstrapCatchInspire)   [0 sz=32  ord=1 n=2]   ← 正确
node=7  (BootstrapPostInspire)    [0 sz=32  ord=1 n=2]   ← 正确
```

**`UIntSuccessor ( One One )` 输入输出同名**，工厂没给它建参数树。

### 与前面那条 `cst=14` 是同一个失败模式

之前 `BootstrapBuildKeyedSolution` 的 `cst=14` 根因是**语境项为空**
（`BootstrapInspireMapInformation` 全局没初始化）。
这次 `UIntSuccessor` 的 `cst=14` 形态完全一致：
`[PDT0] DomainTree 项数 0` + `[PDMX] cst=14` + `[PDMR] ok=0`。

**判据（可直接复用）**：
`[PDT0] node=N … [0 sz=0 ord=1 n=0]` 而该节点的 `.lan` 里明明写了参数
→ 工厂没建出参数树，直接去查**工厂对同名输入输出的处理**，
不要去查门控、不要去查写回。

### 下一步

查 `SolutionFactory` 递归构造参数树时对
`( One -> One )` 这种**输入输出同名**的处理：
`RecursionSolutionFactoryConstructRealityInformationFunction`
里有一处 `if (IsLeafPairElement(Lf) && IsLeafPairElement(NPm))` 分支，
很可能在"叶子对偶 + 同名"时把项丢掉了。

**验证手法**：在工厂里按节点打 `DomainTree` 项数（已有 `[C2NW]` 前例），
重点看 `UIntSuccessor` 这一项是"没产出"还是"产出后被去重"。


## 真实修复：单参数数守卫误杀平铺写法的参数树

`SolutionFactory` 的递归构造里有一条守卫：

```cpp
if (!IsLeafPair && NodeParameterN < 2) {
    ZeroElementFunction(EmptyElement, Range);   // 当成"上游写坏的残留"
    return true;
}
```

它假定"非叶子对偶的参数树要么是叶子、要么至少 2 项"。**这个假定不成立**：
`.lan` 支持**平铺写法**（不带参数括号，一行一个记号），单参数节点必然
解析成**单项序**。`BootstrapInspireInitialize.lan` 里就这么写：

```
UIntSuccessor
One
One
TraUntractable
```

于是它的参数树是 `nprmN=1 nprmsz=16`，被守卫判成残留后整棵树被清空 →
运行时 `DomainTree` 是 0 项 → 取参数即抛 `[PDMX] cst=14` → `[PDMR] ok=0`
→ 后继永远 `rdy0`，初始化链死在这里。

**修复**：判据从 `N < 2` 收紧到 `N < 1`（只有 0 项才是残留）。

**验证（同一次用例，改动前后）**：

```
built=1     1 次  →  5 次     链在反复推进而不是原地卡死
bcr=8       1 次  →  5 次
domsz=23    1 次  →  2 次
RPLX        0（保持）
```

### 定位手法（这次特别值得记）

`[DTG] inn=1 outn=0 outsz=0 odks=0` 是决定性读数：**输入 1 项、产出 0 项**。
但光看项数会误判——`GetEleOrderSize` 对**叶子对偶也返回 0**
（`NullElementSetTest` 只认 `Size==0 && KeySpace==nullptr`）。
必须**同时打 KeySpace**：

- `outn=0 outsz=0 odks=0` → 真空（KeySpace 也空）= 真丢
- `outn=0 outsz=0 odks=1` → 是叶子对偶形态，不是空

这一条把"叶子对偶"与"空"分开，才没有在错误方向上继续。

### 仍未收敛的部分

修完后 `[PDMR] a=4 ok=0` 依旧，且**部署阶段（第一轮）根本没有 `[DTSp]` 输出**——
说明那时走的是更早的"真·无参数树"提前返回（`NodeParameter` 为空），
而后来重构建时才有 `nprmN=1`。也就是**首轮部署时 `AimNode.DomainTree` 是空的**，
原因在 `.lan` 解析阶段，而不在递归构造里。

**下一步**：查 `FstreamConstructSolutionInformationFunction` 对平铺写法
首轮解析是否产出参数树；判据是打 `AimNode.DomainTree` 在
`CopyTreeOwning` **之前**的项数（现有 `[DTF] srcn=` 正是这个位置，
但只在重构建时有值，需要确认首轮为什么没有）。


## 捕获器（BootstrapCatchInspire）三处必修，缺一不可

这一轮把捕获器从"能跑但什么都认领不到"修到"三种占位状态全认"，
三处是**并联**关系，只修一处指标几乎不动。

### ① 状态判据必须是"带 Inspire 位"，不能等号比 0x103

```cpp
// 旧：只认精确值
IsInspire = (状态 & 0x107) == 0x103;
// 新：按位判 + 排除已结算
unsigned int Base = 状态 & 0x7;
bool Settled = (Base == QN_Processed) || (Base == QN_Success) || (Base == QN_Zero);
IsInspire = (状态 & QN_Inspire) != 0 && !Settled;
```

占位在晋升/派单/结算各相会换基础态：`0x103`(Pending|Inspire)、
`0x104`(Untractable|Inspire)、`0x105`(Wait|Inspire) 都是"等人替换"。
等号比较把后两者全漏掉。**调试壳那边早就是这个按位判据了，
整链这边还是等号——两条链的判据必须对齐。**

### ② 三条链都要扫

| 状态 | 落在哪条链 |
|---|---|
| `0x103` Pending\|Inspire | Pending 链 |
| `0x104` Untractable\|Inspire | **Untractable** 链 |
| `0x105` Wait\|Inspire | **Tractable** 链（`OrderAddQuestionFlowMap` 的 `default:` 分支） |

旧实现只 `FirstPendingQuestionFlowMapFunction`。实测：
- 子图节点 `[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)` 建好了、
  状态也对，却每轮 `[CATCH] skip` 跳过；
- `MathUIntAdd` 停在 `0x105`，`[BL] chains tr=0 … pend=0` —— 它在 Tractable 链，
  两条链都扫也看不见。

判据：**`[BL] chains tr=…/un=…/pend=…` 这三个头地址就是三条链的起点**，
哪个非 `MAX` 就说明那条链上有节点。

### ③ 三条链都扫完才停，不能"前一链拿到就 break"

中途加过 `if (!CatchOrder空) break;`，结果 Pending 链先拿到别的占位便提前
退出，Tractable 链上的 `MathUIntAdd` 永远轮不到。
**链之间是并联的，不能互相短路。**

### 累计指标（同一用例，逐轮叠加）

```
               修前 → 修后
built=1          1  →  13
bcr=8            1  →  19
RPLX             0（保持）
PDMX 0xC0000005  0（保持）
BOOTSEED loopkey 每次启动都有
```

### 仍未收敛

`UIntAdd` 一次没跑、`MathUIntAdd` 仍在链上、`mi=BootstrapInspireBuild` 计数 0。
即**捕获已经不再是瓶颈**，下一处堵点在捕获之后（构建/派单）。

### 手法记录：探针位置比探针内容更容易骗人

本轮有两次探针"写进二进制但一次不打印"（`[CTCh]`、`[DTSp]` 首轮）。
`grep -a -c 探针名 Service_Base.exe` 能确认代码在里面，
但它不打印就说明**那段路径没被走到**——不要急着怀疑日志缓冲，
先确认插入点是否在真正执行的函数/分支上。


## 环境陷阱：旧 DLL 覆盖新 exe，导致所有改动"看似无效"

这是本轮最贵的一课，值得单独记。

### 症状

改了 `Bootstrap_Base` 的代码、`MSBuild` 成功、exe 时间戳也更新了，
但日志里**永远是旧格式的输出**：

```
[CT] pending=15        ← 日志里这个
[CT] ch=0 pending=15   ← 源码里已经是这个
```

一度以为是"探针没插对位置"、"那段路径没被执行"——
连着加了 `[DTCh]`、`[DTSp]` 好几个探针，全部"写进二进制但不打印"。

### 真正的判据：拿日志里的字面量去 grep 每个二进制

```bash
for f in Service_Base.exe Service_Base.dll Bootstrap_Base.dll; do
  echo -n "$f: old=$(grep -a -c 'CT] pending=' $f) new=$(grep -a -c 'CT] ch=' $f)"; done
```

结果一目了然：

```
Service_Base.exe      old=0  new=1     ← 我编译的新代码在这里
Service_Base.dll      old=1  new=0     ← 但它也有一份旧副本
```

**沙盒同时加载 `Service_Base.exe` 和 `Service_Base.dll`，而同名函数的
`__declspec(dllexport)` 版本由 DLL 提供**。DLL 是 11-20 的旧版，
于是新 exe 里的改动被旧 DLL 完整覆盖。

### 手法

1. **日志里出现的字面量，必须在每个二进制的字节里 grep 一遍**，
   确认执行的是哪一份。这比任何"探针位置"的猜测都快。
2. 沙盒目录里 `*.exe` 和 `*.dll` **都可能提供同名导出**。
   只更新 exe 不更新 dll，行为不会有任何变化。
3. `-t:Rebuild` 也解决不了这个：DLL 是独立产物，
   要确认它也被重新生成。

### 移除旧 DLL 后的真实读数

```
ch= 出现、pending= 消失        ← 新代码终于生效
RPLX 从 0 → 4721（stage=2）     ← 立刻暴露出新问题
built=1 / bcr=8 都回落到 1
```

**这解释了此前一连串"改动没有效果"的困惑**：很多轮我看到的其实是旧 DLL 的行为。

## 第三条链（Tractable）不能扫：捕获量放大直接引爆 Replace 故障

上一节记录"三条链都要扫"，其中第三条是错的。

干净日志上的实测（单次运行）：

| 指标 | 两链 | 三链 |
|---|---|---|
| `[RPLX] seh-stage=2` | **0** | **4721** |
| `[RPLX] seh-stage=4` | 0 | 1 |
| `built=1` | 1 | 1（无增益） |
| `bcr=8` | 1 | 1 |

捕获量变大 → 每多一次捕获就多驱动一次 Replace → 原本走不到的坏槽路径
被持续踩到，`stage=2` 的 AV 爆炸。

**已回退**，并在代码里写明原因，避免"再修一次第三条链"。

**判据**：扩大扫描范围前，先确认**捕获之后的处理链能承受这个量**。
捕获器不是"看得越多越好"——它每认领一项就推进一次替换，
而替换路径本身还有未修的坏槽。

### 更正：前面"built=1 从 1 涨到 13"不是单次读数

那批数字读自**同一个 `daemon_err.log` 被多次运行追加**的文件。
清空日志后单次读数是 `built=1` 1 次、`bcr=8` 1 次。
**报指标前必须先清日志**，否则会把累积次数当成单次收益。


## 构建链的结构性问题：沙盒跑的是「Release exe + 旧 Debug DLL」

上一节记录了"旧 DLL 覆盖新 exe"。这一节把它查到底。

### 事实

`Service_Base.vcxproj` 的四个配置里，**只有 `Debug|x64` 是 DynamicLibrary**：

```
Debug|Win32    -> Application
Release|Win32  -> Application
Debug|x64      -> DynamicLibrary     ← Service_Base.dll 的唯一来源
Release|x64    -> Application        ← Service_Base.exe
```

`Bootstrap_Base` 同理（`Debug|x64` = DynamicLibrary）。而
`KRS_Base` / `Polling_Base` 是 StaticLibrary，链进 exe 与 dll 各一份。

沙盒布置脚本 `tools/dbg_case_run.py` 的 `find_dll_dir()` 优先取
`x64/Debug`，于是把 **11-20 生成的 Debug DLL** 一起复制进沙盒。
沙盒实际加载的是：

```
Service_Base.exe   （我每次 Release 构建的新产物）
Service_Base.dll   （11-20 的 Debug 产物，同名导出覆盖 exe）
Bootstrap_Base.dll （同上）
```

### 两次实验确认了边界

1. **移走全部 DLL → 沙盒起不来**（`kernel not ready`）。
   说明 DLL 是必需的，不是可选项。
2. **重建 `Debug|x64` 的 DLL 再放进去 → 也起不来**。
   原因是 Debug DLL 依赖调试版 CRT（`_DEBUG;_CONSOLE`），
   与 Release exe 的运行库不匹配。

### 结论（对后续工作的直接影响）

**改 `Bootstrap_Base` / `Service_Base` 的代码，改完对沙盒行为没有影响**，
因为执行的永远是那份旧 DLL。这解释了本轮之前一连串
"改了代码、编译成功、日志毫无变化"的现象。

要真正验证这些改动，必须先解决构建链，二选一：

- **A**：让沙盒改用 `Release|x64` 的 DLL —— 需要把 `Service_Base`
  与 `Bootstrap_Base` 的 `Release|x64` 配置改成 `DynamicLibrary`，
  但那会与 exe 的产出冲突（同一配置只能产一种），要么拆工程、要么改 TargetExt；
- **B**：让沙盒只依赖 exe —— 需要把这两个工程在各配置下统一成
  StaticLibrary / Application 之一，去掉 DLL 形态。

**在解决之前，凡是落在 `Bootstrap_Base` / `Service_Base` 里的结论
都不可信**（包括本轮之前修的捕获器三处）。判据很简单：

```bash
# 日志里的字面量必须能在**实际加载的那个二进制**里 grep 到
grep -a -c '你的新日志前缀' _dbgcase/x64/Release/Service_Base.dll
```

grep 不到，说明你改的代码不在执行路径上，后续所有读数都是旧行为的读数。

### 附带证据：旧 DLL 里的捕获器确实在崩

`[AMD]` 轨迹（来自旧 DLL）：

```
[AMD] av=0xC0000005 … fn=Q_A::BootstrapCatchInspireFunction+0x0
[AMD] av=0xC0000005 … fn=Q_A::BootstrapPostInspireQuestionFunction+0x0
      am sz=48 … dom[0] sz=0 dom[1] sz=0        ← 空域
```

`BootstrapPostInspireQuestionFunction` 拿到的是 `dom[0] sz=0 dom[1] sz=0`
的**空域**——这正是"领域没绑定"的形态，与 `BootstrapInspireInitialize`
图里那些 `TraUntractable` 节点一直 `ok=0` 是一致的。


## 破局：只换 `Bootstrap_Base.dll`，代码改动终于生效

上一节说"构建链不解决，`Bootstrap_Base`/`Service_Base` 里的结论都不可信"。
这一节给出了当前可用的破局办法，并验证了它。

### 两个 DLL 的行为不同（实测）

| 替换 | 结果 |
|---|---|
| 新 Debug `Bootstrap_Base.dll` | **沙盒正常跑**，新日志前缀出现、旧前缀消失 |
| 新 Debug `Service_Base.dll` | **5 秒内起不来**（`[RL] s5` 之后直接退） |
| 两个都换 | 起不来 |
| 全部 DLL 移走 | 起不来（`kernel not ready`） |

原因：`Debug|x64` 配置产出的是调试版 CRT 依赖的 DLL，而 `Service_Base.exe`
是 Release。`Bootstrap_Base.dll` 能兼容（符号不冲突），
`Service_Base.dll` 不行——exe 自己也导出同名符号，冲突更直接。

**当前可用的固定组合**：

```
Release Service_Base.exe
+ 旧 Service_Base.dll（11-20 那份）
+ 新 Debug Bootstrap_Base.dll   ← 代码改动靠这一份生效
```

### 工具：`tools/sb_sync_dlls.py`

```bash
# 重建 Debug|x64 的 Bootstrap_Base.dll、拷进沙盒、并 grep 探针确认
python -X utf8 tools/sb_sync_dlls.py --probe "你的新日志前缀"
```

它做三件事：按 `Debug|x64` 构建 → 拷进 `_dbgcase/x64/Release/` →
在拷过去的 DLL 字节里 grep 探针字面量并打印 PRESENT/ABSENT。

**为什么必须有 grep 这一步**：同步失败的典型表现不是报错，而是
"沙盒照常跑、日志毫无变化"。没有探针检查就会误判成"改动没效果"，
而实际是旧 DLL 还在执行——这一条在本项目里已经浪费了多轮。

注意：`tools/_*` 被 `.gitignore` 忽略（临时脚本区），
持久工具要用不带下划线的名字。

### 验证

换成新 `Bootstrap_Base.dll` 后：

```
CT] ch= 出现、CT] pending= 消失     ← 捕询器的新代码第一次真正执行
built=1 / bcr=8 保持、RPLX=0
```

**这是整条排查链上第一次确认"改动确实在执行路径上"**。
在此之前若干轮关于捕获器三处修复的读数，都来自旧 DLL 的行为。

### 仍未解决

`Service_Base` 里的逻辑改动仍然无法验证（它的 DLL 换不得）。
要改那部分，得先把 `Service_Base`/`Bootstrap_Base` 的 `Release|x64`
也做成 DynamicLibrary，或统一成静态——两条路都要动工程配置，
且会与 exe 的产出冲突，需要在下一轮专门处理。


## 更正：不是"CRT 不匹配"，是 `Service_Base.dll` 多引入了两份 CRT

上一节把"新 Debug `Service_Base.dll` 起不来"解释成"依赖调试版 CRT，
与 Release exe 不匹配"。**这个解释错了**，`dumpbin /dependents` 一查就明白：

```
x64/Release/Service_Base.exe             MSVCP140.dll, dbghelp.dll
旧 Service_Base.dll                      MSVCP140D.dll, ucrtbased.dll
我重建的 Service_Base.dll                MSVCP140D.dll, VCRUNTIME140D.dll,
                                         VCRUNTIME140_1D.dll, ucrtbased.dll, dbghelp.dll
```

- exe 用 **Release CRT**（`MSVCP140`）；
- 旧 DLL 用 **Debug CRT**（`MSVCP140D` + `ucrtbased`）——两者本来就在混用，能跑；
- 我重建的那份**多出 `VCRUNTIME140D` 与 `VCRUNTIME140_1D`**，
  于是同一个进程里同时加载 `vcruntime140`（exe 侧）与 `vcruntime140d`（dll 侧），
  运行时状态（尤其是异常/堆）分裂，启动即崩。

**判据**：比较两个二进制的 `dumpbin /dependents`，看**是否引入了额外的 CRT 变体**，
而不是"是否用了 Debug CRT"——本项目本来就在 Debug CRT 上跑得好好的。

**注意 `dumpbin` 在 Git Bash 里要把开关写成 `//dependents`**，
否则路径被转成 `C:\Program Files\Git\dependents` 而报 `LNK1181`。

## 试过并失败的修法：`-p:ConfigurationType=DynamicLibrary` 走不通

想让 `Release|x64` 也产出 DLL，于是：

```bash
MSBuild Service_Base/Service_Base.vcxproj -p:Configuration=Release         -p:Platform=x64 -p:ConfigurationType=DynamicLibrary
```

**这是个全局属性，会传播给所有上游工程**，把本该是 lib/exe 的
`Solution`、`DebugTool` 一起当成 DLL 链接，结果 81 个未解析外部符号、
`Solution.dll` 链接直接失败。

**判据**：`-p:` 传给 `.vcxproj` 的**非 Configuration/Platform 属性会沿
`ProjectReference` 向下传播**，不能用来改单个工程的产出类型。
要改产出类型只能改该工程自己的 `<ConfigurationType>` 节点。

### 当前结论（这条线上暂不继续）

发布形态（`tools/package-service.ps1`）本身就是
"exe 取 `x64/Release`、dll 取 `x64/Debug`"，所以这不是配置事故，
而是既有设计。硬要统一会牵动打包与 dist 校验，收益不匹配。

**实际做法**：需要验证 `Bootstrap_Base` 里的改动 →
用 `tools/sb_sync_dlls.py` 同步该 DLL（已证明可跑）；
需要验证 `Service_Base` 里的改动 → **当前无解**，
只能等构建链统一，或把逻辑搬到 `Bootstrap_Base` 侧。


## 新线索：构建产物可能占用捕获器自己的地址

`Bootstrap_Base.dll` 换成新版后第一次读到真实轨迹，发现一个值得下轮追的现象：

```
[QFP] addr=1 mi=BootstrapCatchInspire     ← 部署期，捕获器在地址 1
...
[LINK] newhead a=1 ordsz=3 fk=1
[ADDQ] a=1 st=0x104 ok=1                  ← 构建出的子图节点也写进地址 1
```

`[QFP]` 是写回图的探针（`PutQuestionFlowMap` 里），`[ADDQ]` 是
`SafeOrderAddQFM` 之前的状态指纹。两者都指向地址 1，而 MI 不同
（`BootstrapCatchInspire` vs `st=0x104` 的子图节点）。

**两种可能，下轮先分辨**：

1. 地址 1 被复用（捕获器已回收、地址回到空池后被子图节点取走）——
   这是**正常**的，`ExpandQFMImpl` 按 `LazyNumber` 复用空槽；
2. 子图节点**覆盖**了仍在使用的捕获器槽——那就是真 bug，
   会解释"捕获器只跑一次就再也不出现"（`[CT] enter` 计数恒为 1）。

**判据**：在 `PutQuestionFlowMap` 写回前先 `Read` 该地址一次，
若读到的是非空且 MI 不是本节点要写的那个，就是覆盖（第 2 种）。
注意这一步 `Read` 只在**诊断**里做，不要引入到业务路径——
本项目此前踩过"派单前用 Read 探测会签出活跃节点导致构建消失"的坑。

## 撤掉一项未验证改动

试过"两条链都扫完、不早退"（去掉链间 `break`），结果
`[CT] enter` 从 1 变成 **0**——捕获器一次都不跑了，比改前更差。
已 `git checkout` 回退并重新同步 DLL，基线恢复。

**判据**：`[CT] enter` 是"捕获器有没有被调用"的开关量。
它变成 0 说明改动破坏了链的推进，而不是"没生效"——
这两种情况必须分开，前者要立刻回退。


## 否证：地址 1 上的"冲突"其实是正常的槽复用

上一节留下"捕获器地址 1 与子图节点地址 1 可能是覆盖"的线索。
加了 `[QFOv]` 覆盖检测（`PutQuestionFlowMap` 清零**之前**先读槽里的旧 MI，
与要写入的新 MI 比对），实测：

```
[QFOv] 共 33 次：reuse 31 次，COLLIDE 0 次
[QFOv] addr=1 old=(ServiceRouteFilter st=0x7) new=ServiceRouteFilter reuse
[QFOv] addr=2 old=(ServiceRequestNext  st=0x7) new=ServiceRequestNext  reuse
```

**旧 MI 与写入的 MI 完全相同**，说明是同一节点被重复写回同一地址，
不是"两个不同节点抢一个槽"。地址复用假设排除。

那条"`[QFP] addr=1 mi=BootstrapCatchInspire`" 与
"`[ADDQ] a=1 st=0x104`" 的并置是我看错了——两次读数分属**不同图/不同轮次**，
地址相同但图基址不同（本项目已多次踩这个坑）。

### 手法

覆盖检测的正确做法：

```cpp
Element& Slot = ...地址算出的槽...;
// 清零**之前**读旧值
读 Slot 的 MapInformation / MapActiveState
与 Src(要写入的节点) 的同名槽比较：不同 = COLLIDE，相同 = reuse
ZeroElementFunction(EmptyElement, Slot);   // 之后才清
```

只读不写，不改变业务行为，可以长期留着（配额 60 条）。

**判据**：`reuse` 占绝大多数、`COLLIDE` 为 0 → 地址分配与复用都健康，
不要再去查"槽被抢"；把注意力放回链推进逻辑本身。


## 当前真正的堵点：`BootstrapInspireWindDown` 的 `cst=14`

捕获器只跑一次（`[CT] enter` 恒为 1）不是捕获器自己的问题——
它每轮都被正常派单并通过（`[PDMR] a=1 ok=1 mi=BootstrapCatchInspire`）。
真正卡住的是**循环的推进者**：

```
[DISP] a=0  mi=BootstrapInspireWindDown
[PDG]  node=0 … k1=018023 got sz=112 ord=1
[PDMX] seh code=0xE06D7363 cst=14          ← 取参数时抛
[PDMR] a=0 ok=0 mi=BootstrapInspireWindDow
```

WindDown 是整链的"收尾/再入状态机"，它 `ok=0` 就等于循环永远不再推进。

### 关键形状

```
[PDG]  node=0 mi=BootstrapInspireWindDown   27 次
[PDLS] tree node=0 mi=BootstrapInspireWindDown  8 次
tn=10 （参数树 10 项）
```

**27 次取值、只打印过 8 次 `PDLS`**，且 `cst=14` 出现在
`k1=018023 got sz=112 ord=1` 之后——即**第 9 个参数取值时抛**。

那个参数的语境项 `sz=112` 是**解法本体的尺寸**（与 `LoopSLM` 同量级），
而该位置应当是一个标量/流。这与之前 `LoopKey` 的失败形态同源：
**语境项被塞进了 SLM 本体，取参数时类型不匹配即抛**。

### 下一步（很具体）

1. 找出 `BootstrapInspireWindDown` 的第 9 个参数名
   （`.lan` 里 `BootstrapInspireWindDown ( Engine LoopKey CleanupAKey
   CleanupBKey WindSelfKey APosted ADone BPosted BDone SkipOrder )`——
   第 9 项是 `SkipOrder`，其语境项 164129 正是我注入的**键序**）；
2. 核对注入的 164129 是否为 `sz=112` 的 SLM 而不是 7 个流的序——
   我的 `BOOTSEED` 里 164129 用 `PutSvcItem(164129, SkipOrder, true)` 注入，
   但 **164121..164124 也被同一个 `PipePlans` 表写成了 SLM**，
   若索引算错就会把 SLM 塞进 SkipOrder 的槽；
3. 判据：`[PDG] k1=` 的字节（`018023` = 小端 `23 80 01` = 0x018023 = 98339）
   与目标项号对不上，说明 `.pi` 里的 `SuperIndex 164129` 与运行时项的
   实际挂载号不一致——**先确认项号映射，再谈参数内容**。


## 更正：WindDown 的 10 个参数**全部取到了**

上一节说"第 9 个参数取值时抛（SkipOrder 被 SLM 占）"。**这个判断错了**。
把 `[PDG]` 逐条列出来就清楚：

```
[PDG] node=0 mi=BootstrapInspireWindDown k1=02     sz=160 ord=1   Engine
[PDG] … k1=018005  sz=20   ord=0                                 LoopKey
[PDG] … k1=01801F  sz=25   ord=0
[PDG] … k1=018021  sz=25   ord=0
[PDG] … k1=018024  sz=25   ord=0
[PDG] … k1=018017  sz=1    ord=0
[PDG] … k1=018018  sz=1    ord=0
[PDG] … k1=018019  sz=1    ord=0
[PDG] … k1=01801A  sz=1    ord=0
[PDG] … k1=018023  sz=112  ord=1                                 SkipOrder
```

**10 个参数全部取到，形状全对**：`SkipOrder` 的 `sz=112` 正是
7 个 Element（7×16=112）、`ord=1` 是序——完全符合预期，
不是"被 SLM 占"，也不是"第 9 项就抛"。

`cst=14` 发生在**取完 10 个参数之后**，也就是**组装 Domain / 进入
算子本体**那一步，而不是逐个取参时。

### 判据（这次学到的方法）

**不要凭"最后一条 `[PDG]` 后面就是 `cst=`" 推断是它抛的。**
要看 `[PDG]` 的**条数与 `.lan` 声明的参数数是否相等**：

- 条数 == 参数数 → 取参全部成功，问题在之后（组装域 / 算子内部）；
- 条数 < 参数数 → 确实是取参中断，此时才去查那个项。

`BootstrapInspireWindDown` 写 10 个参数，`[PDG]` 正好 10 条 → **取参无问题**。

### 下一步

查 `BootstrapInspireWindDownFunction` **入口之后**、参数已就绪时的失败点。
它 `Domain` 有 10 项，而该函数开头只做了 `GetEleOrderSize(Domain) < 2` 之类
的粗检——需要确认它对 `SkipOrder`(序) / `APosted..BDone`(Bool) 的
类型假设是否与实际注入的形态一致（我注入的 Bool 初值是 `false`，
若函数把它们当真值去分支，行为会与正式启动不同）。


## 关键读数：WindDown 第 3 轮只解析出 7 个参数（前两轮 10 个）

把每轮 `[PDG]` 按"到下一条 `[PDMX]` 为止"切段统计：

```
轮 1（6644-6661）: PDG=10   最后 k1=018023(SkipOrder)
轮 2（7498-7508）: PDG=10   最后 k1=018023
轮 3（8100-8107）: PDG=7    最后 k1=018018  ← 停在 ADone
```

第 3 轮的第 8 个参数 `k1=018019`（BPosted）**取不到就抛了**。
前两轮同样位置的 10 个参数全部成功。

### 这条读数纠正了两件事

1. **不是"第 9 个参数（SkipOrder）有问题"**——前两轮 SkipOrder 都正常取到
   `sz=112 ord=1`（7 个 Element，完全正确）；
2. **也不是"参数树本身建不出来"**——同一节点前两轮取得出 10 项。

**是运行到第 3 轮时，后面的语境项（BPosted / BDone / SkipOrder）不见了。**

### 最可能的机制

收尾状态机跑到第 3 轮时，`APosted`/`ADone` 已置真，
WindDown 会推进到"抛收尾A/收尾B"阶段，而**收尾解法尾部会注销语境键**
（`.pi` 的 `Logout` 参数在部署瞬间摘除语境项）。若它把
`BPosted`/`BDone`/`SkipOrder` 一起登出，下一轮 WindDown 就取不到它们 ——
正好落在第 8 项之后。

`[ALLOTQ] ks=… end=16 head=15` 出现在第 3 轮 `[PDG]` 之前，
说明那一刻正有其它节点（新投递的）在处理，与"语境项被并发注销"相符。

### 判据与下一步

**判据**：同一节点不同轮次的 `[PDG]` 条数不同 → 语境项在**运行中被移除**，
而不是绑定/形状问题。按"最后一轮停在哪个 k1"即可定位是哪几项消失。

**下一步**：查 `BootstrapInspireCleanupA` / `BootstrapInspireLogoutA`
的 `.pi` 里 `Logout` 声明了哪些键；若包含 `BPosted`/`BDone`/`SkipOrder`，
就是它们把下一轮要用的项摘掉了。修法是**收尾阶段不得登出下一轮仍要读的项**
（项目的既有约定：运行期仍被引用的项不能 `Logout`）。


## 排除：「语境项被 Logout 摘除」这个假设不成立

按上一节的推测去查"谁把 `BPosted`/`BDone`/`SkipOrder` 摘掉了"，结果**全都排除了**：

| 检查 | 结果 |
|---|---|
| `.pi` 里这三项声明成 `Logout` 吗 | **不是**，都是 `Common`（164119/164120/164129） |
| 有代码路径清空它们吗 | 只有 `BootstrapSetBool`/`ClearBool`，作用于 `BuildBusy`/`DispatchBusy`，不是这三项 |
| 第 2→3 轮之间有 Logout/Login 活动吗 | 没有 |
| 初始化（`BOOTSEED`/`IST s5 pre-deploy`）重跑过吗 | 都只有 **1 次**，没有重跑 |

所以不是"收尾阶段登出了下一轮要用的项"。

### 第 3 轮真正特殊在哪

```
轮1: PDG=10  轮2: PDG=10  轮3: PDG=7（停在 ADone）
```

前两轮的 10 项全部取到，第 3 轮在前 7 项之后中断。
而**初始化只跑了一次**（`BOOTSEED` 1 次）——也就是说语境项从没被重新播种，
三轮用的是同一批项。**同一个项前两轮读得到、第三轮读不到**。

这说明问题不在"项存在与否"，而在**取项时的那条路径状态**：
`EESGetMap.MapActive` 对同一个 `{0xFF00, 164119}` 前两轮成功、第三轮抛。

最可能的方向是**签出窗口**：这些 Bool 项是 `Common` 共享槽，若某个节点
（收尾流程）在第三轮把它们 **Occupy 了但没归还**，下一次 Get 就会落空
（本项目已有先例：语境项被并发 PD 签出、槽已腾空未归还，Get 得空元素）。
这也与 `[ALLOTQ] … head=15` 显示的并发处理相符。

**下一步判据**：在 `[PDG]` 取项前打一次「该槽是否 occupied」，
用 `PDEmptyGetOccProbe`（已存在的探针）或项级占用标志。
若第 3 轮该槽 `occ=1` 而前两轮 `occ=0`，就坐实"签出未归还"。

### 本轮过程小结

这一轮基本都在**排除错误方向**（地址冲突、Logout 摘除），
真正推进的只有两条：
1. 确认 `Bootstrap_Base.dll` 换新版后代码真正执行（`[CT] ch=` 出现）；
2. 把 WindDown 的失败精确定位到"第 3 轮起取不到第 8 项之后的语境项"。

未解决：`passed=0`，第二跳仍未完成。基线稳定（`built=1`、`bcr=8=2`、`RPLX=0`）。


## 占用探针无区分度，且自身导致退化（已回退）

按上一节方案在 `[PDG]` 取值后加 `PDEmptyGetOccProbe`，实测：

```
k1=02     got sz=160 occ=1
k1=018005 got sz=20  occ=1
…  全部 occ=1，前两轮与第三轮完全一致
```

**`occ=1` 恒定**，因为这些都是 `Common` 共享槽、常驻占用是设计如此。
探针没有区分度，假设（签出未归还）无法证实也无法证伪。

更糟的是它引入退化：`[CT] enter` 从 **1 变 0**——捕获器一次都不跑了。
已 `git checkout` 回退并重建。

**教训**：
1. `PDEmptyGetOccProbe` 只对"空 Get 失败"那一刻有意义（它本来就是
   给 `throw ExcElement` 那条路径做归因的），拿来当"是否被占用"的
   常态判据无效；
2. 加探针后必须先看 `[CT] enter` / `built=1` 这类**开关量**是否变化。
   本次两者都掉，说明探针插在了会影响业务的路径上
   （`[PDG]` 在 `MapActive` 之后的正常流里，插入 IO 改变了时序）。

## 工作用 DLL 必须留备份，且同步脚本会覆盖它

本轮又一次把 `Service_Base.dll` 换成了 7190528 字节的新 Debug 版，
沙盒随即 5 秒内退出（`[RL] s5` 之后）。

**固定做法**：把可用的那份 `Service_Base.dll`（6519296 字节，11-20 版）
备到 `_dll_work/service_old.dll`，任何时候沙盒起不来就先恢复它：

```bash
cp -f _dll_work/service_old.dll _dbgcase/x64/Release/Service_Base.dll
cp -f _dll_work/service_old.dll x64/Debug/Service_Base.dll
```

**判据**：沙盒 5 秒内退 + `[RL] s5` → 先查 `Service_Base.dll` 的字节数，
7190528 就是错的（新 Debug），6519296 才是当前可用的。

### 本轮状态

- 基线稳定：`built=1` 1 次、`bcr=8` 2 次、`RPLX=0`、`[CT] enter=1`
- 未解决：`passed=0`，第二跳仍未完成
- 有效推进：确认 `Bootstrap_Base.dll` 新代码执行；WindDown 失败定位到
  "第 3 轮起取不到第 8 项之后的语境项"，但成因仍未定
- 已排除：地址冲突（reuse 31 / COLLIDE 0）、Logout 摘除、签出未归还


## 最贵的错误：带配额的诊断会伪造"数据不全"

这是本项目到目前为止最值得记的一条排查纪律。

### 症状链

`[PDG]` 探针带 `if (s_Pdg < 60)` 配额。某次运行里 `[PDG] node=` 总条数**恰好 60**。
把日志按"到下一条 `[PDMX]` 为止"切段统计 WindDown 的参数条数，得到：

```
轮1: PDG=10
轮2: PDG=10
轮3: PDG=7     ← 看起来"第 3 轮起取不到第 8 项之后"
```

据此我得出"从第 3 轮起语境项消失"的结论，并为它设计了两个后续实验
（Logout 摘除、签出未归还），两者都花了整轮去查、又都被排除。

### 真相

把配额从 60 提到 400，统计变成 `轮1..轮35: PDG=10`。
**但这次仍是截断的**——总条数又恰好是 400。提到 **2000** 才拿到真实全量：

```
[PDG] 总条数 2000（仍触顶）
按轮切段：194 轮 = 10 项，1 轮 = 9 项（收尾轮）
```

**每轮都是完整的 10 个参数**。所谓"第 3 轮只剩 7 个"纯粹是
**配额在第 3 轮中途用完**，探针静默停打，看起来像"数据没了"。

注意这个陷阱会**连骗两次**：提到 400 后我看到"35 轮全是 10"就以为了解了，
其实 400 同样触顶。**判据不变：总条数恰好等于配额值 = 仍在截断**。

### 纪律（必须遵守）

1. **任何带计数上限的探针，必须在触顶时打一条墓碑**
   （`[XXX] quota exhausted (N)`），否则"没打"与"没有"无法区分；
2. 看到"某轮/某段数据不全"时，**先算总条数是否恰好等于某个上限**。
   命中就立刻提配额重测，再谈结论；
3. **切段统计前先确认数据是无损的**。按分隔符切段本身没问题，
   但段内缺失会伪装成"那一轮少取了参数"。

### 附带的判据

`[PDG] node=N` 的**条数**在提配额后应当恒等于 `.lan` 声明的参数数。
若某轮确实少一条，那才是真问题；这条判据只有在配额充足时才成立。

### 本轮真实状态

- 基线：`built=1` 1 次、`bcr=8` 2 次、`RPLX=0`、`[CT] enter=1`、无 `0xC0000005`
- `cst=14` 仍有 516 次，全部归 `BootstrapInspireWindDown`——**参数已全部取到**，
  所以失败在取参之后（组装 Domain 或算子本体）
- 未解决：`passed=0`


## WindDown 的参数问题彻底关闭（本轮定论）

配额提到 2000 后的干净读数：

```
[PDG] 总条数 2000
按轮切段：194 轮 × 10 项，1 轮 × 9 项（收尾）
cst=14 命中 516 次，全部归 BootstrapInspireWindDown
```

**结论**：`BootstrapInspireWindDown` **每轮都把 10 个参数完整取到**
（含 `SkipOrder` 的 `sz=112 ord=1`），`cst=14` 发生在**取参完成之后**
（组装 Domain / 进入算子本体那一段，`PollingDriven_Base.cpp` 里
`gPDConstructStep = 14` 对应 `EESGetMap.MapActive` 之后的路径）。

这意味着此前三节里"参数不全"的三个结论**全部作废**：
1. "第 9 个参数（SkipOrder）有问题" —— 错，每轮都取到；
2. "第 3 轮起取不到第 8 项之后" —— 错，是配额假象；
3. "语境项被 Logout/签出摘除" —— 错，源头上项一直可用。

**下一步方向**（与前几轮完全不同）：查 `WindDownFunction` 在
**拿到完整 Domain 之后**为何仍 `ok=0`。重点看它把
`Domain[5..8]`（四个 Bool 状态标志）当真值分支时，
沙盒注入的初值（`false`）是否让它走了与正式启动不同的分支。

### 关于"墓碑"的实测约束

两次尝试在配额触顶处加 `[PDG] quota exhausted` 打印，
**两次都让沙盒 5 秒内退出**（`[RL] s5` + `0xC0000005`）。
说明那个位置（`MapActive` 之后的取值循环内）**不能插入任何 IO**。
所以只能靠"把配额设得足够大"来规避截断，不能靠墓碑提示。


## 又一次方向纠正：真堵点是 `ParadigmArithStep`，不是 WindDown

前两节把注意力放在 `BootstrapInspireWindDown` 的 `cst=14`。配额提到 2000
拿到全量读数后，按 `ok=0` 的节点聚合才发现重点错了：

```
[PDMR] ok=0 的 MI 分布：
   16  ParadigmArithStep      ← 真正的堵点
    2  BootstrapInspireWindDown
    1  BootstrapConstructInspir…
    1  BootstrapLoadInspireDic…
```

`cst=14` 那 516 次大多是**别的节点**（含 `ParadigmArithStep`）抛的，
WindDown 只失败 2 次。**按"异常类型"聚合会误导，必须按"节点 MI"聚合。**

### 真正的形态：占位被晋升成可执行节点

```
[DISP] a=15 st=0x2 ante=1 mi=ParadigmArithStep
[DRIFT] mi=ParadigmArithStep old=0x102 want=0x5     ← 关键
[PDMX] seh code=0xE06D7363 pdms=99 live=2 cst=9
[PDMR] a=15 ok=0 mi=ParadigmArithStep
```

`[DRIFT]` 明确说：这个节点的状态是 **`0x102`（Tractable|Inspire）**，
而期望是 **`0x5`（Wait）**。

`0x102` 意味着它被当成**可执行的工作节点**派单——于是 `PDMain` 去
解析它的参数（`ParadigmArithStep` 是方案名占位，没有对应算子的参数），
`cst=9` 抛异常、`ok=0`。它本该停在 `0x5` 等捕获器替换。

**所以"捕获器不认领"的表象，根因是这个占位被错误晋升成了 Tractable。**

### 待查（很具体）

`0x102` 是 `SolutionReplace` 里"根提升"那段产生的
（`Solution.cpp`：`APNumber == 0` 且无 Inspire 位时把 Pending 提成 Tractable）。
判据：该节点**有** Inspire 位（`0x102 & 0x100 = 0x100`），
所以根提升的守卫 `(状态 & QN_Inspire) == 0` 本不该命中。

**下一步**：确认是**谁**把它从 `0x104/0x103` 写成 `0x102`——
查 `BackPushQuestionFlowMap` 的晋升分支（它会把
Untractable|Inspire 提成 Pending|Inspire 或 Tractable），
重点看它对 `QN_Inspire` 位的保留逻辑。

**判据**：`[DRIFT]` 这条本身就是一个现成的、只在该节点出现的指纹，
下次直接 `grep DRIFT` 即可定位，不必再从 `cst=` 反推。


## 疑点：`skip-inspire` 守卫在 .lib 里，却不在 exe 里

`KRS_Base/h.cpp/KRS_PollingDrivenZero.cpp:2271` 有一段守卫：

```cpp
if (ANState & QN_Inspire) {
    // 带 Inspire 位的不是业务节点，是等人替换的占位，跳过派单
    fprintf(stderr, "[ALOI] skip-inspire a=%u st=0x%X mi=%s
", …);
    continue;
}
```

它正是"`0x102`(Tractable|Inspire) 占位被派单"这个现象的对症守卫。
但实测：

```
KRS_Base/x64/Release/KRS_Base.lib      ALOI=4     ← 符号在
Service_Base/x64/Release/Service_Base.exe  ALOI=0  ← 运行时里没有
日志 daemon_err.log                    ALOI=0
```

**同一份源码、同一个文件里的字符串，`[ENTER] a=` 在 exe 里、
`[ALOI] skip-inspire` 不在**——这不是"没编译"，更像是这段代码在
`Service_Base` 链接的那份对象里没被引用到（静态库按需抽取）。

### 这意味着什么

如果守卫确实没进运行时，`[DRIFT] old=0x102 want=0x5` 就解释得通：
占位被晋升成 `0x102` 后**没有任何代码拦住它**，`AllotPD` 当普通节点派单，
`PDMain` 找不到算子参数、`cst=9` 抛、`ok=0`。表现就是"占位执行失败、
捕获器也认领不到"，与观察完全一致。

### 下一步验证（成本很低）

1. 确认 `ALOI` 是否**确实**不在最终二进制：
   `grep -a -c "skip-inspire"` 在 `Service_Base/x64/Release/Service_Base.exe` = 0；
2. 若确实不在，把该守卫所在的函数**强制引用**（例如在初始化路径里
   取一次地址，或加 `#pragma comment(linker, "/include:...")`），
   或直接把这段判断移到 `Service_Base` 侧已链接的代码里；
3. 验证方式就是看 `[ALOI]` 是否出现在日志里——它是现成的判据。

### 注意

本轮为排查这件事做的**两次全量重建**（`rm -rf KRS_Base/x64/Release`
+ `-t:Rebuild`）都没有让 `ALOI` 进 exe，说明不是增量构建的锅，
而是链接期的按需抽取问题。这条与之前"旧 DLL 覆盖"是两个独立的坑，
都会让"改了代码却没生效"。


## 根因：`SafeReadQuestionNodeState` 把 Inspire 位剥掉了

这是"占位被当普通工作节点派单"的**总根因**，一条覆盖了此前多轮的现象。

### 病灶

```cpp
__declspec(noinline) bool SafeReadQuestionNodeState(Element& Nd, unsigned int& State)
{
    ...
    State = GetUIntElement(GetEleOrder(Nd, MapActiveState)) & 0x7;   // ← & 0x7
    return true;
}
```

`& 0x7` 只保留基础态，**`0x100`(Inspire) 被剥掉**。于是所有基于它的
`ANState & QN_Inspire` 判断**恒为假**，而且编译器能证明它恒假、
把那整个分支当死代码消掉。

**这就是为什么 `[ALOI] skip-inspire` 这个字符串存在于
`KRS_Base.lib` 却完全不在 exe 里**——不是链接丢符号，是分支被优化掉了。

### 日志里的矛盾就是它

```
[ALOE] a=15 mi=ParadigmArithStep st=0x2      ← 派单侧读（经 & 0x7）
[DRIFT] mi=ParadigmArithStep old=0x102 want=0x5  ← 状态写入侧读（未屏蔽）
```

同一个节点，两个读数差 `0x100`。**看到这种"差值恰好是一个标志位"的
矛盾读数，第一件事就是查两个读数的来源是否都保留了标志位。**

### 修复

新增一个读**完整字**的变体，只把它用在需要判标志位的路径上：

```cpp
bool SafeReadQuestionNodeStateFull(Element& Nd, unsigned int& State)
{
    ...
    State = GetUIntElement(GetEleOrder(Nd, MapActiveState));   // 不屏蔽
}
```

**不要改原函数**：它有 9 个调用点，多处用等号比较基础态
（`TNState == QN_Tractable` 之类），返回带标志位的整字会让那些比较全部失真。

同时派单路径的外层守卫也要改：`ANState == QN_Tractable` 会把
`0x102` 挡在门外，必须写成 `(ANState & 0x7u) == QN_Tractable`。

### 验证读数（`--rounds 3`，47 秒完成）

```
[ALOI] skip-inspire a=15 st=0x102     8 次   ← 守卫终于生效
[DRIFT]                               0      ← 修前 4
[PDMR] a=15 ok=0                      0      ← 修前 16
built=1                               1
RPLX                                  0
```

占位现在留在 Tractable 链上等替换，不再被派单执行后失败。

**注意 `--rounds 6` 会跑到 600 秒超时**——那是轮数与长轮询叠加的既有现象，
不是本次修复引入的回归。判据：降到 `--rounds 3` 若恢复正常即可排除。

### 通用教训

**"某个标志位似乎从未被任何代码检查过"时，先查读取该状态的函数有没有做掩码。**
本项目有两个不同的读状态函数、一个掩码一个不掩码，是这次绕了很久的原因。

## 占位被搬上 Tractable 链 = 捕获器永远看不见（第二跳缺席的根因）

### 症状

`ParadigmArithStep` 第一跳 `built=1` 正常、`[BKF]` 却一次都没有；
第二跳的 `MathUIntAdd` 占位**确实建出来了**（`[QFP] addr=1 mi=MathUIntAdd`、
`[ADDQ] a=1 st=0x104 ok=1`），但 `UIntAdd` 从此永不执行，
`[CT] enter` 全程只有 1 次。收尾侧持续 `[ASQ] same=1008` 空转。

### 定位手法

三条指纹叠起来才看得清，单独任何一条都会指错方向：

```
[PB] pend-promote a=1 ok=1                              ← 占位被搬走
[BL] trhead a=1 st=0x102 mi=MathUIntAdd                ← 落在 Tractable 链
[HEADSX] unF=4294967295 unE=4294967295                 ← Untractable 链已空
```

`unF=MAX` 是决定性的一条：占位原本在 Untractable 链（`0x104`），
捕获器两条链（Pending/Untractable）都扫，本应看得见；链空了说明它**被搬走了**。

再看 WindDown 每轮读到的参数：10 个值**逐轮完全相同**、`APosted`/`BPosted`
恒 `00`。状态机不前进，说明 `HasWork` 恒为真——而那个"工作"就是被搬上
Tractable 链的占位自己。

### 根因（三处，缺一不可）

1. **`BackPush` 把 `Pending|Inspire` 晋升成 `Tractable|Inspire`**
   （`QuestionNode_Base.cpp` 的 `[PB] pend-promote` 块）。它保留了
   Inspire 位（这一点是对的），但**换了链**：`SafeRepairLinkNode` 到
   `QFM_TractableF/E`。捕获器只扫 Pending/Untractable，
   AllotPD 又按 ALOI 跳过 Inspire 节点 → 占位三个出口全断，永久滞留。

2. **`BootstrapIsInfraMapName` 只按名字排除**，占位不在名单里，
   于是被 WindDown 数成"在飞工作"，收尾状态机永不停留。

3. **摘除判据只认 `0x103`/`0x104`**（`BsIsCapturePlaceholderState`）。
   构建成功后占位会被换相成 `0x102`（甚至 `0x105`），
   只认前两相就永远摘不掉：`[BKC] a=15 built=1 alive=1 st=0x102` 而 `[BKF]` 为 0。

### 修复

- 晋升前查完整状态字的 Inspire 位，有则 `continue`（留 Pending 链原处）；
- WindDown 三条链扫描里，把"带 Inspire 且未结算"视同基础设施（不算工作）；
- 摘除用新判据 `BsIsConsumedPlaceholderState`：`有 Inspire` 且
  `基础态 ∉ {Processed, Success, Zero}`。**与墓碑判据分开**——墓碑要区分
  "待消费/确定性失败"，语义不同，不能合并。

### 验证

```
[BKF] reap a=15 ok=1      1 次（修前 0）  ← 占位正确摘除
[PB] pend-keep-inspire    12 次            ← 晋升被拦
[PB] pend-promote         0 次             ← 修前 1
[CT] enter                1                ← 未退化
RPLX                      0                ← 未退化
[ASQ] same=0            526 次             ← 空转减少
```

### 一个必须记住的陷阱：不要靠"扩第三条链"绕

历史上试过让捕获器扫 Tractable 链，结果 `[RPLX] seh-stage=2` 从 0 涨到
**4721 次**、`0xE06D7363`/AV 上千次，`built=1` 反而回落。
原因：Tractable 链上是**已派单/在飞**的业务节点，送进 match 就会撞坏槽。
正确做法是**让占位根本不要上那条链**（改晋升），而不是让捕获器去那条链找它。

同理，"给摘除加 `BsIsConsumedPlaceholderState`"也不能顺手放宽成
"在 Tractable 链上摘节点"——那一版直接 `[BKF] reap` 仍为 0 且
`RPLX=2140`、`0xC0000005=1074`。摘除必须发生在**占位还没离开 Pending 链**的时刻。

### 剩余（未解决，下一入口）

WindDown 自身 `[PDMR] a=0 ok=0` 仍失败，且它的 10 个参数**全部 put-back 成功**
（`[RET] put-back ... 13800+ 次`），说明失败不在取参而在
`EESGetMap.MapActive()` 执行体。判据：`[PDMX] ... pdms=99 live=2 cst=14`
——`live=2` 是 `PollingDrivenMainStageSet(2)`，即
`QuestionNodeConstructMapPollingDrivenFunction` **内部**。
下一条要打的是"构造算子域之后、MapActive 之前"的参数形状。

## 循环不再入：`BootstrapInspireBuild` 这个 SLM 从未被部署

### 症状

自举图跑完一轮就整个消失，而不是进入第二轮：

```
[BL] chains tr=4 un=4294967295 pend=0 proc=4294967295   ← 两条链都空
[MAT] name=BootstrapInspireBuild                          ← 0 次，从未部署
```

`[CT] enter` 恒为 1、`[QFP] mi=BootstrapCatchInspire` 只 2 次，
而 WindDown 的 `[RETS]` 有几千次——它在跑，但跑完没有任何东西被重新生产出来。

### 定位手法：先分清"投递了没效果"与"根本没投递"

`BootstrapPostInspireQuestion` 内部所有输出都在 `SvcDiagF` 下（受 `QA_DIAG`
控制），**未开诊断时它与"没被调用"在日志上完全一样**。
别用它的日志判断有没有投递，改成查**下游产物**：

```
[MAT] name=<方案名>        ← SLM 是否真的被部署
[QFP] addr=N mi=<方案名>   ← 节点是否真的被建出来
```

`[MAT] name=BootstrapInspireBuild` 为 0，是"循环缺环"最直接的证据。

### 已排除的四条

| 假设 | 否证依据 |
|---|---|
| WindDown 抛异常不投递 | `[RETS] node=0 mi=BootstrapInspireWindDown` 5643 次成功写回 |
| `PostCount` 为 0 走了空循环 | `PostKeyIndex==1` 时若 `BPosted=false` 必 `PostCount=1`（见 `SolutionBootstrap.cpp` 的 `PostKeys[]`） |
| 投递被同键去重吃掉 | dedupe 只认 `0x103`，且 `[PQ] dedup-stale` 一次都没有 |
| 投递被 `MaxFrames` 门控停住 | `[PQG] gate-stop` 一次都没有；Loop 图只传 2 项 Domain，`Domain[3]` 不存在 |

真因是 **`BootstrapBuildKeyedSolutionFunction` 根本不读 `BuildSLMSI`**：
`BuildSLMSI` 只出现在 `.lan` 与 `ServiceEngine.cpp` 的 PipePlans 种子里，
C++ 侧没有任何一处消费它。于是 `BootstrapInspireBuild`（项 164107）
虽然 `[BOOTSEED] done` 装载成功，却永远不会被当作方案部署，
它图2 里的 `BootstrapInspireRearm` 也就永远不被派单。

### 一个必须记住的陷阱：热路径加 `fprintf` 会改变行为

给 WindDown 的投递出口加了一条每次调用都 `fprintf` 的低频探针（20 条配额），
**WindDown 的 `[RETS]` 从 5643 次直接变成 0 次**——整个图都不再推进。
回退探针、同源码重建后立刻恢复 5643 次。

结论：`WindDown` / `Replace` / `AllotPD` 这些**每轮必经**的函数里，
连"只打 20 条"的 `fprintf` 也不能加。要观测它们，只能用
文件级 `volatile` 阶段变量 + `__except` 里读纯数据，或看已有指纹
（`[RETS]`/`[PDG]`/`[BKF]` 本来就有，够用）。

### 一条判据：`pend=1` 说明占位还在链上等捕获

`[BL] chains tr=0 un=MAX pend=1` 比 `pend=0` 好——有 1 个占位可被认领。
这两者要分开看：`pend=0` 是"没东西可捕"，`pend=1` 才是"捕了但没建成"。

## `InspireNext*KeyS` 是纯声明：编排关系有定义、无执行器

### 结论（一句话）

自举流水线的推进关系**只写在 `.pi` 里**，运行时没有任何代码消费它。

### 证据

`.pi` 声明出完整闭环：

```
BootstrapInspireLoop.pi    InspireNext1..4KeyS → Dispatch / Build / CleanupA / LogoutA
BootstrapInspireDispatch.pi InspireNext1KeyS   → ContextConstructPost
BootstrapInspireBuild.pi    InspireNext1KeyS   → BootstrapInspireLoop
BootstrapInspireCleanupA.pi InspireNext1KeyS   → BootstrapInspireLogoutA
BootstrapInspireLogoutA.pi  InspireNext1KeyS   → BootstrapInspireCleanupB
BootstrapInspireCleanupB.pi InspireNext1KeyS   → BootstrapInspireLogoutB
```

而全仓库 grep `InspireNext` 在 C++ 侧**零命中**，唯一消费者是
`前端网页/app/web/js/solution-overview.js`——它只用来**画依赖图的推进边**。

同理，`BootstrapInspireLoop` 图2 那三个节点的 9 个 SLM 入参
（`DispatchSLMSI` / `BuildSLMSI` / `CleanupASLM` / `LogoutASLM` / …）
在 C++ 侧同样零消费点：`BootstrapBuildKeyedSolutionFunction` 只读
Build/Construct 键，SLM 参数被整体忽略。

### 这解释了为什么"投递了却没下文"

`BootstrapInspireWindDown` 每轮都正确投递 key=1（`[RETS]` 5643 次成功写回），
但 key=1 的值是 `BootstrapInspireMap`（意图对象名，20 字节），
而 `BootstrapInspireBuild` 方案图1 的签名是 `(Engine ACM) → Rearmed`——
**键名对不上任何能承载它的方案**，于是投递落空，循环停在第一轮。

### 排查时应先做的二分

遇到"某段流水线只跑一轮"，先分清属于哪一种：

1. **投递到了，但没人接** —— 查下游产物 `[MAT] name=<方案>` / `[QFP] addr=N mi=<方案>`；
   若目标方案从未部署，就是"缺执行器"（本节的形态），不是投递问题。
2. **根本没投递** —— 查 `PostCount` 与门控 `[PQG]`；`BootstrapPostInspireQuestion`
   内部输出全在 `SvcDiagF` 下，**未开 QA_DIAG 时与没调用无法区分**，
   不能拿它的日志当判据。

第 1 种的修法属于**新增编排**（要让引擎按 `InspireNext*KeyS` 或 SLM 参数
真正部署下一段），不是补一个读参；第 2 种才是查条件。

## 在 Loop 图2 里加一个方案占位：能部署，但会打断捕获

### 试过什么

在 `BootstrapInspireLoop.lan` 图2 末尾加：

```
BootstrapInspireDispatch
( Engine )
BCRD
Untractable
```

### 效果（一半成立、一半退化）

`[MAT] name=BootstrapInspireDispatch` 从 **0 → 3 次**、
`[QFP] mi=BootstrapInspireDispatch` 建出节点——**方案确实被部署了**，
这是此前从未发生过的事（它就是 `InspireNext1KeyS` 声明的下一段）。

但同时：

```
[CT] ch=0      1 → 0      ← 捕获器不再扫描
[BKF] reap     1 → 0      ← 占位不再被摘除
```

原因：新占位以 `0x104`（`Untractable|Inspire`）落在 **Untractable 链**上，
捕获器在 Pending 链认领完 `a=16` 后**根本没走到那条链**，
而它的存在又改变了收尾状态机的 `HasWork` 判定。

**结论：只加占位不够，必须同时让捕获器能扫到 Untractable 链**——
两者是一个整体，单独改任一半都会退化。这个改动已回退。

### 顺带查实：`ch=1` 为什么一行都不打

捕获器在处理完 Pending 链的 `a=16` 之后：

```
[CT] ch=0 pending=16
[JUD] catch mi=ParadigmArithStep. end=1
[GV] av=addr=FFFFFFFFFFFFFFFF write=0 n=18
[AMD] av=0xC0000005 ... fn=BootstrapCatchInspireFunction
[PDMR] a=1 ok=1 mi=BootstrapCatchInspire      ← 仍算成功
```

`[AMD]`（`Thread_Base.cpp`）是**线程级 AV 记录器，捕获后继续**，
所以 `ok=1` 不代表没出事。这次 AV 发生在 `BootstrapMatchInspireFunction`
内部、`[JUD] catch` 之后，一次 `0xFFFFFFFFFFFFFFFF` 哨兵解引用
就把整个 `for (ChainSelCatch...)` 掀掉，于是 `ch=1` 永不执行。

**注意**：给 `BootstrapMatchInspireFunction` 外套 `__try/__except`
（必须拆成独立 `noinline` 函数，否则触发 C2712）实测**没有改变任何读数**——
`[BCIX]` 一次都不打印，说明那次 AV 并不在这条调用上。
给链头读取 `First*QuestionFlowMapFunction` 加 try/catch 那一版
**直接导致运行超时**，已回退。

所以要修 `ch=1`，不能靠在其附近加保护，得先确认那条 AV 到底由谁抛。

## 查 Map 执行体崩溃：先读 `[AMD]` 末尾的 `fn=`，别去反查 `off=`

### 关键：`[AMD]` 自带崩溃函数名

`Thread_Base.cpp` 的 `ThreadExecBody` 给**每一次 Map 执行**套了 SEH，
崩溃时 `DumpAMDescriptors` 会打出域名与函数指针：

```
[AMD] av=0xC0000005 ... fn=Q_A::BootstrapCatchInspireFunction+0x0
[AMD]  dom[0] sz=160 ks=...  dom[1] sz=32 ks=...      ← 域是完整的
```

**末尾那个 `fn=` 就是崩溃的 Map 函数名**，直接可用，不必反查。

### 陷阱：`off=` 字段对 DLL 内的代码是错的

`DumpAMDescriptors` 里写的是

```cpp
(long long)((char*)FaultAddr - (char*)GetModuleHandleA(NULL))
```

即**一律减主 exe 基址**。而 `BootstrapCatchInspireFunction`、
`BootstrapPostInspireQuestionFunction` 这些 Map 体都在 `Bootstrap_Base.dll`，
减完得到的偏移毫无意义——我曾据此在 exe 里反查函数，方向完全错了。

同理 `[GV] rva=` 那组栈帧也是按 exe 基址算的，栈里若有 DLL 帧，那些 rva 同样失真。

**判据**：`[AMD]` 一行里只要 `fn=Q_A::...` 给出了 DLL 侧函数名，
就不要再信任同一行的 `off=`。

### `[AMD]` 之后紧跟着 `ok=1` 不代表没出事

```
[AMD] av=0xC0000005 ... fn=BootstrapCatchInspireFunction
[PDMR] a=1 ok=1 mi=BootstrapCatchInspire
```

`[AMD]` 是 `ThreadExecBody` 兜住的（捕获后继续），`ok=1` 来自外层
`PDMainGuarded` 的返回值——**两层不同的 SEH**，一层吞掉 AV，
另一层照常报告成功。所以"`ok=1` 且日志无异常"不能证明 Map 执行干净。

### 实测到的三次崩溃，分别是谁

| 函数 | 域状态 | 判断 |
|---|---|---|
| `BootstrapCatchInspireFunction` | `dom[0] sz=160`(Engine) + `dom[1] sz=32`(BSDM)，完整 | 域没问题，崩在函数体内 |
| `BootstrapPostInspireQuestionFunction` ×3 | `dom[0] sz=0`、`dom[1] sz=0`，**两个槽都空** | 域构造失败后的空域派发（已知形态，`ok=1` 且进程继续，非当前阻塞） |

### 当前的硬结论

`[CT] ch=0` 成功收集（`[BCR] push a=15` → `[BKC5] claimed=1`），
之后 `[AMD]` 记录了一次 `BootstrapCatchInspireFunction` 内的真实 AV，
`ch=1`（Untractable 链）因此一次都没执行。

**要修 `ch=1`，必须把捕获器的 `while` 循环体整体做成异常边界**
（崩溃后继续推进到下一节点/下一条链），而不是只包住 `BootstrapMatchInspire`。
只包 Match 已验证无效（`[BCIX]` 从不打印），包链头读取会超时。

### 用"对调链顺序"验证过：AV 与哪条链无关

试过把 Untractable 链排到 Pending 链之前（希望它先收集、再被崩溃掀掉也无妨）。
结果：

```
[CT] ch=0 pending=15          ← 现在是 Untractable 链
[JUD] catch mi=ParadigmArithStep. end=1
[AMD] av=0xC0000005 ... fn=BootstrapCatchInspireFunction
[CT] ch=1                     ← 仍然 0 次
```

崩溃照样发生在**第一次迭代内部**，`ch=1` 依旧缺席。

这条实验的价值是排除了一整类假设：**不是"某条链有毒"，而是"循环体本身没有异常边界"**。
换成任何顺序、任何链，只要第一个节点触发那次 AV，整个函数就结束。
所以修法只有一条——把循环体做成边界，别再调整顺序或加条件。

### `[GV]` 不是崩溃，别把它当成 AV

`[GV] av=addr=FFFFFFFFFFFFFFFF` 是 GetElement 层对**哨兵地址**的正常拒绝：
它打印 18 层栈之后**继续执行**。`[AMD]` 才是真正的 AV 记录。
两者常挨在一起出现，容易把 `[GV]` 误判成"捕获器崩了"，进而去修错的地方。

`[GV]` 本身是个 **VEH**（`ServiceTestMain.cpp` 的 `MemGuardVeh`），
返回 `EXCEPTION_CONTINUE_SEARCH`——它只记录，不兜底。
所以 `[GV]` 与 `[AMD]` 常常是**同一次** AV 的两条记录：
`[GV]` 在最先抛出的地方打栈，`[AMD]` 在上面某层 SEH 兜住后打域快照。

## 头号环境坑：改 `SolutionBootstrap.cpp` 只建 DLL 是白改

### 症状

往 `SolutionBootstrap.cpp` 加的任何代码都"不生效"：
新日志字符串在 DLL 里能 grep 到、在实际运行的 exe 里为 0，
行为读数和改前完全一样。

### 根因

`SolutionBootstrap.cpp` 被**两个工程同时编译**：

| 工程 | 产物 | 谁用 |
|---|---|---|
| `Bootstrap_Lib` | **静态库** `Bootstrap_Lib.lib` | **`Service_Base.exe` 链的就是它** |
| `Bootstrap_Base` | `Debug\|x64` 才是 DLL | 只是被同步进沙盒，运行时未必用 |

`Service_Base.vcxproj` 的 `ProjectReference` 指向 `Bootstrap_Lib`，
**不是** `Bootstrap_Base`。所以只重建 `Bootstrap_Base.dll` 等于什么都没做。

### 判据（30 秒识别）

```
grep -ac "<你新加的日志字符串>" _dbgcase/x64/Release/Service_Base.exe
```

为 0 就是没进去。**不要**拿 DLL 里 grep 得到当成功依据——
我为此连续几轮得出"这个修法无效"的错误结论（SEH 包装其实一直是好的）。

### 正确的构建链

```
MSBuild Bootstrap_Lib/Bootstrap_Lib.vcxproj  -p:Configuration=Release -p:Platform=x64
MSBuild Service_Base/Service_Base.vcxproj    -p:Configuration=Release -p:Platform=x64
cp Service_Base/x64/Release/Service_Base.exe -> x64/Release/ 与 _dbgcase/x64/Release/
```

注意 exe 落在 **`Service_Base/x64/Release/`**，根目录 `x64/Release/Service_Base.exe`
是另一份拷贝，必须手动覆盖（历史上多次因为没覆盖而测的是旧 exe）。

### 验证到的那一刻

按上面重建后，此前"无效"的 SEH 包装**立刻生效**：

```
[BCIX] guarded code=0xC0000005      ← 首次出现
```

`BootstrapMatchInspire` 里那次 AV 不再掀掉整个扫描。
但 `ch=1` 仍然 0 次——挡下第一次之后，扫描又在
`[GV] av=addr=0x18` 撞了**第二处**（`0x18` 是真实野地址，不是 `0xFFFF...` 哨兵）。

也就是说：SEH 方向是对的，只是保护范围不够——需要覆盖整个循环体，
而不是只包 `BootstrapMatchInspire` 这一处调用。

### 沙盒"超时"可能是日志污染，不是代码退化

同一份二进制两次运行：一次 `code 124` 超时、一次 32.8 秒正常完成。
差别只在于**跑之前清没清日志**：

```
rm -f _dbgcase/daemon.out _dbgcase/x64/Release/daemon_err.log \
      _dbgcase/x64/Release/svc_engine_crash.log
```

`daemon_err.log` 与 `svc_engine_crash.log` 都是**追加写**，多次运行叠加后
体量与内容都会干扰判读（曾看到 `daemon.out` 里出现 `CopyElement`、`}`
这类明显不属于启动流程的残片）。

**判据**：怀疑退化时，先清日志重跑一次再下结论。
否则会把环境噪声当成自己的改动导致回归，白白回退正确的修复。

### 三个 SEH 边界的实际覆盖范围（实测）

| 包装 | 覆盖 | 实测结果 |
|---|---|---|
| `BsMatchInspireGuarded` | `BootstrapMatchInspireFunction` 一次调用 | `[BCIX]` 触发 1 次，AV 被拦下 |
| `BsFlattenSubOrderGuarded` | 读/走 SubOrder | `[BFLX]` **0 次**——match 被拦后 SubOrder 已置空，走不到这里 |
| 整段循环体 | （尚未实现） | 唯一还没试的形态 |

`[BFLX]` 为 0 本身就说明：`[GV] av=addr=0x18` 发生在 **match 返回之后**，
不在 SubOrder 消费里（日志顺序：`[BCIX]` → `[JUD] catch` → `[GV] 0x18`，
而 `[JUD] catch` 位于 `BootstrapMatchInspireFunction` 内部第 3050 行附近）。
所以下一次要护的是"match 返回后那一段重试/收尾"，而不是 SubOrder。

### C2712 的三条绕法（都试过）

1. `Element` 局部变量不能与 `__try` 同函数 → 拆成只返回 `Element*` 的纯函数
2. `BootstrapResultOrderPushBack` 内部有对象展开 → 移到 `__try` 之外
3. `std::lock_guard` 不能与 `__try` 同函数 → 这是 `BootstrapCatchInspireFunction`
   自身无法直接套 `__try` 的原因，循环体必须整体下沉到新函数

## `[GV] av=addr=0x18` 的根因：清零沿已改写的视图走

### 症状

`[BCIX] guarded` 挡下 match 内部的 AV 之后，紧跟着又抛一次：

```
[BCIX] guarded code=0xC0000005
[JUD] catch mi=ParadigmArithStep. end=1
[GV] av=addr=0000000000000018 write=0 n=21 ...
```

`0x18` 是**真实野地址**，不是 `0xFFFF...` 哨兵。

### 根因

收尾时的 `ZeroElementFunction(EmptyElement, Dictionaries)` /
`GetEleOrder(MatchDomain, BMID_Dictionaries)` 沿的是
**match 已经就地改写过的视图**。match 崩溃时会把半构造状态留在描述符里，
此时 `KeySpace` 已释放，清零就会走到空描述符 + `Element::KeySpace`
偏移上——`0x18` 正是这个偏移。

### 修复

match **之前**先取一份浅快照，清零走快照：

```cpp
Element SnapDict;  SnapDict  |= GetEleOrder(MatchDomain, BMID_Dictionaries);
Element SnapSuper; SnapSuper |= GetEleOrder(MatchDomain, BMID_DictionariesSuperIndex);
BsMatchInspireGuarded(MatchDomain, SubOrder);
ZeroElementFunction(EmptyElement, SnapDict);      // ← 用快照
ZeroElementFunction(EmptyElement, SnapSuper);
ZeroElementFunction(EmptyElement, GetEleOrder(MatchDomain, BMID_Dictionaries));  // 再清当下的
...
```

### 验证

`[GV] av=addr=0x18` **从 1 次降到 0 次**，只剩 `0xFFFF...` 哨兵拒绝（正常）。
`[BCIX]` 仍为 1，`RPLX` 仍为 0，无退化。

### 一条通用规则

**凡是在"可能崩溃的调用"之后还要释放/清零的东西，都必须先取快照。**
崩溃的那次调用会把目标描述符改成半构造态，之后的任何清零都是在野指针上走。

## 下一步：`0x104` 被改写成 `0x7`，占位因此挂错链

`0x18` 消除后，`ch=1` 仍不执行，但原因换了一个：
`[HEADSX] unF=unE=UINT_MAX` 说明 **Untractable 链在扫描时是真的空的**，
不是崩溃导致。

而同一个 `a=1` 在两处状态不同：

```
[ADDQ] a=1 st=0x104 ok=1        ← 入链时带 Inspire 位
[PB] relink a=1 st=0x7 ok=1     ← 修复通路把它当 TraUntractable
```

`0x104 & 0x7 = 0x4`(Untractable)，`0x7`(TraUntractable) 差了 Inspire 位之外的
基础态。已在 `pend-promote` 分支加了 `pend-keep-inspire` 守卫，
但 `relink` 走的是**另一个分支**（非 Pending），守卫覆盖不到。
下一处要护的是 `relink` 之前的 Inspire 判断。

## `ch=1` 扫的是另一张图：同时存在两张 QFM

### 症状

`ch=1` 永远不执行，而 `[HEADSX]` 显示 Untractable 链是空的：

```
[HEADSX] ks=...57EFF0 trF=0 trE=14 unF=4294967295 unE=4294967295 end=16
```

但同一次运行里**另一张图**的 Untractable 链是有节点的：

```
[HEADSX] ks=...893070 trF=1 trE=1  unF=2 unE=0  end=6      ← 有
[HEADSX] ks=...893070 trF=2 trE=1  unF=6 unE=0  end=10
[HEADSX] ks=...57EFF0 trF=0 trE=14 unF=MAX unE=MAX end=16  ← 空
```

两张 QFM 的 `end` 不同（`6/10` vs `16`），基址不同，**不是同一张图**。

### 判据：先按 `ks=` 分组，再看链

`[HEADSX]` 每行都带 `ks=<QFM KeySpace 指针>`。分析任何链读数之前，
**必须按 `ks=` 分组**——否则会把两张图的链头混在一起看，
得出"链有时有、有时空"这种自相矛盾的结论。

同理 `[PDLS] ... qf=<QFM 指针>` 也是这样：同地址的节点在不同图里
是不同对象，只按 `a=` 比对会得出错误结论。

### 根因

捕获器收到的 `Engine` 参数解析出的 QFM 是 `end=16` 那张（主引擎图），
而占位（`[ADDQ] a=1 st=0x104`）挂在 `end=10` 那张（子图）上。
捕获器扫自己那张图，当然扫不到。

### 尚未解决的取舍

（2026-12 更正：这一节的两个方案都作废，见下节。）

## 更正：占位确实挂进了同一张图，是"进链后被移走"

在 `[ADDQ]` 上补打 `qf=` 与 `end=` 之后，事实很清楚：

```
[ADDQ] a=0 st=0x104 ok=1 qf=000001FECFDE1770 end=16
[HEADSX] ks=000001FECF85BD40 trF=4 trE=14 unF=0  unE=0  end=16   ← 在链上
...
[HEADSX] ks=000001FECF85BD40 trF=4 trE=10 unF=MAX unE=MAX end=16 ← 又空了
```

占位挂进的正是捕获器扫的那张 `end=16` 图，**所以"扫错图"不成立**。
真实过程是：入链成功 → 十余行之后被移走。

**教训**：链读数为空 ≠ 从未入链。必须把 `[ADDQ]` 与相邻的 `[HEADSX]`
按时序对齐看，才能区分"没挂上"和"挂上又被摘掉"。
只看某一时刻的 `unF=MAX` 会得出完全相反的结论。

### 下一入口：`[RPS] slot ... rmv=57005`

（2026-12 更正：`0xDEAD` 是**哨兵不是坏值**，见下节。）

## 两次自我纠正：`0xDEAD` 是哨兵，`[RMV] skip=empty` 才是真凶

### `rmv=57005` 不是坏值

`KRS_PollingDrivenZero.cpp` 的 `[RPS]` 打印点写的是：

```cpp
unsigned int RN9 = NullElementSetTest(GetEleOrder(Sol, Solution_RemoveNode), NullElementSet)
    ? 0xDEADu : GetEleOrderSize(...);
```

**`0xDEAD` 是"RemoveNode 为空"的显式哨兵**，是设计好的标记，
不是坏数据。紧随其后的 `RmNull` 分支会把"纯注入型"替换直接标记完成。

判据：看到 `rmv=57005`，先想"这个槽是空的"，而不是"内存坏了"。

### 真正的移除是 `[RMV] a=0 skip=empty`

```
[RMV] a=0 ok=1
[RMV] a=0 skip=empty        ← 移除 a=0 时判为空
[RMV] a=15 skip=empty
```

`skip=empty` 说明查找时**读到的节点是空元素**——占位从链上消失的时机
在这里，而不是在 `[RPS]`。

### 一条搜不到源码时的排查手法

`grep -rn "RPS] slot"` 在整个仓库零命中，但字符串确实在 exe 里。
原因是 **`KRS_PollingDrivenZero.cpp` 含 NUL 字节，grep 把它当二进制跳过**。

正确做法：

```
grep -an "<模式>" <文件>        # -a 强制按文本
```

以及先定位是哪个**静态库**带来的：

```
for d in */x64/Release/*.lib; do
  n=$(grep -ac "RPS] slot" "$d"); [ "$n" != "0" ] && echo "$n $d"
done
```

本次就是这样把源头锁定到 `KRS_Base.lib` 的。
**推论**：凡是"字符串在二进制里、源码里搜不到"，先怀疑（1）NUL 字节，
（2）未重建的静态库，而不是"代码被删了"。

## 占位"入链又被摘掉"的机制：并发替换重写了链

### 精确时序（同一张 `end=16` 图，`ks=...BD40`）

```
[ADDQ]   a=0 st=0x104 ok=1 qf=...1770 end=16      ← 入链
[HEADSX] trF=4 trE=14 unF=0  unE=0  end=16         ← 在链上（只此一次）
[RPS] slot st=2 rmv=57005 add=13 slotsz=96         ← 四个并发替换
[RPS] slot st=2 rmv=57005 add=3  slotsz=96
[RPS] slot st=2 rmv=57005 add=8  slotsz=96
[RPS] slot st=2 rmv=57005 add=4  slotsz=96
[HEADSX] trF=4 trE=10 unF=MAX unE=MAX end=16       ← 没了
```

两个读数一起变：`unE` 从 `0` 变成 `MAX`（链尾就是 `a=0` 自己），
`trE` 从 `14` 变成 `10`。**整张图的链结构被重写过**，
不是某个节点单独被摘。

### 排除过的两个解释

- **不是 `BackPush` 的 Success 脱链**：`[SUCCHEAD]` 那段只看
  **Tractable 链**（`NodeAddress` 从 `QFM_TractableF` 起），而占位在
  Untractable 链上，够不着。
- **不是 `pend-keep-inspire` 守卫**：它只对 `a=15` 触发（12 次），
  `a=0` 从未出现在它的日志里。

### 判据

`[HEADSX]` 里 **`unE` 与 `trE` 同时变化**，就是"整图重写"的信号；
只变 `unF/unE` 而 `trE` 不动，才是"单节点脱链"。
这两者的修法完全不同，先分清再动手。

## 开关 `QA_DIAG` 会改变行为；跨实例比对 `[HEADSX]` 会造出假矛盾

### 好消息：`[RMVF]` 不用改代码就能看

`Polling_Base` 里 `RemoveQuestionFlowMapNode` 的关键打印全在 `QN_DiagOn()`
门控下，而它读的是 `QA_DIAG` 环境变量：

```bash
QA_DIAG=1 python -X utf8 tools/dbg_case_run.py --stem ...
```

于是能直接拿到：

```
[RMVF] a=0 end=16        ← 进入移除
[RMVF] a=0 del st=2      ← 真的删了（st 是 & 0x7 的掩码值）
```

**先找现成的门控诊断，再考虑加代码。** 本仓库的热路径几乎都有类似的
`*_DiagOn()` 开关，比自己插 `fprintf` 安全得多。

### 但开诊断会改变行为

同一次用例，关诊断时 `RPLX=0`，开 `QA_DIAG=1` 后 `RPLX=2`。

**所以不能用"开诊断后的读数"去和"关诊断的基线"作横向比较**，
只能用诊断去回答"是不是它做的"这类定性问题。

### 跨 QFM 实例比对会造出假矛盾（本轮最大的坑）

`[HEADSX]` 的 `ks=` 每轮都会变（QFM 被回收重建）。把不同时刻的两行拼在一起读，
就会得出"`a=0` 在链上 → 又不在链上"这种矛盾。核对时间线发现：

```
9206  [RMVF] a=0 del st=2                        ← 上一轮的 a=0
10757 [ADDQ] a=0 st=0x104 ok=1 qf=...F810 end=16 ← 本轮的 a=0，基址不同
```

两次 `a=0` 分属不同 QFM 实例（`...BD40` 与 `...F810`），相隔 1550 行。
**它们不是同一个对象的事件。**

纪律：读 `[HEADSX]` / `[ADDQ]` / `[QFOv]` 之前，先按 `ks=` / `qf=` 分组，
再在同组内按时序排列。跨组比对得出的任何因果都不可信。

### 当前事实（都是分组之后确认的）

- `[ADDQ] a=0 st=0x104 ok=1 qf=...F810 end=16` —— 入链正确
- `[QFOv] addr=0 old=(MathUIntAdd st=0x104 sz=144) new=MathUIntAdd reuse`
  —— 占位在地址 0 **存活**，状态与 MI 都没被改
- 本轮该 QFM 在 `[ADDQ]` 之后**没有再出现 `[HEADSX]`**，运行就结束了

所以"节点在、状态对、链指针丢"这个判断本身也需要重做——
它建立在跨实例比对之上。

## 按 `ks=` 分组后：占位在链上只活了 13 行，而 `pend-keep-inspire` 是帮凶

### 正确的分析方法

把 `[HEADSX]` 按 `ks=` 分组后，`end=16` 那张图全程只有 **8 条快照**，
一眼就能读出 Untractable 链的生命周期：

```
line  7149  trF=14  unF=MAX          ← 空
line  7751  trF=5   unF=1  unE=1     ← 占位在链上（唯一一次）
line  7764  trF=10  unF=MAX          ← 13 行后已空
line  8138  trF=0
```

**分组之后，"有时有、有时空"的假象立刻消失**，变成一条清晰的
"入链 → 13 行 → 脱链"。

### 这 13 行里发生了什么

```
7751 [HEADSX] trF=5 trE=14 unF=1 unE=1 end=16     ← 在链上
7752 [RPS] slot st=2 rmv=57005 add=13 ...
7756 [RPS] slot st=1 rmv=1 add=1 ...
7764 [HEADSX] trF=5 trE=10 unF=MAX unE=MAX end=16  ← 已空
7765 [PB] pend-keep-inspire a=1                     ← 守卫此时才看到它
```

**`[PB] pend-keep-inspire` 排在链已空之后**。也就是说：
占位先被替换重排摘掉，`pend-keep-inspire` 才在"修复通路"里看到它，
而此时它只做了一个 `continue`——**既不晋升也不重挂**，于是永远回不去。

### 关键认识：`SAFE_REPAIR` 的重挂分支才是占位该走的路

`ST2 == QN_Pending` 时，这段修复代码走的是：

```cpp
SafeRepairLinkNode(ai2, QFM_UntractableF, QFM_UntractableE, Range);
```

**挂到 Untractable 链——正是捕获器能扫到的链**。
当初加 `pend-keep-inspire` 是想阻止 `pend-promote` 把它搬去 Tractable，
但那个守卫连"重挂回 Untractable"也一并挡掉了。

### 但直接删掉守卫会让内核起不来

实测删除该守卫后重建，沙盒 **5.1 秒退出**（`[RL] s5`）。
所以它确实在保护某条启动路径，不能简单移除。
**修法要更精确：只挡 `pend-promote` 那次晋升，放行 `relink` 那次重挂。**

### 一条通用教训

`[PB]` 这个修复通路里，`pend-promote`（→Tractable）与 `relink`
（Pending 时 →Untractable）是**两条不同去向**的分支。
用一个守卫同时管住两者会弄坏其中一条。
改这类地方前，先确认"这个 continue 跳过的到底是哪一条去向"。

### 收窄守卫之后：`pend-promote` 归零，但脱链照旧

把守卫移进 `if (Ready)` 内部（只挡晋升那一步）后：

```
[PB] pend-promote        0  次（修前 1）  ← 晋升确实被挡住了
[PB] pend-keep-inspire  12  次
[CT] enter / [BCIX] / [BKF] reap / RPLX = 1/1/1/0   ← 基线全保
```

内核能正常启动（41.8 秒跑完，说明"删掉守卫就 5.1 秒退出"的那个副作用
也被这条更精确的写法避开了）。

**但占位在链上仍然只活 12 行**（`7363 unF=1` → `7375 unF=MAX`）。
所以守卫**不是**脱链的原因——这一点被实验否证了。

### 真正的脱链点：`[SUCCHEAD] last=MAX next=1`

那 12 行里最后几行是：

```
[HEADSX] ks=...5050 unF=1 unE=1 end=16
[RPS] slot ... （替换重排）
[SUCCHEAD] last=MAX next=7
[SUCCHEAD] last=MAX next=8
[SUCCHEAD] last=MAX next=9
[SUCCHEAD] last=MAX next=1      ← 正是占位地址
[SUCCHEAD] last=MAX next=4294967295
[HEADSX] ks=...5050 unF=MAX unE=MAX end=16
```

`next=1` 就是占位自己。这是 `BackPush` 在**处理 Untractable 链上的
Success 节点**时把后继一并接了出去。

**这推翻了我此前"BackPush 只看 Tractable 链、够不着占位"的判断**——
`BackPush` 对 Untractable 链也有一段 Success 脱链逻辑
（`QuestionNode_Base.cpp` 里 `PostAddressArray` 收集后逐项处理那一段）。
下一处要查的就是它：为什么把 `next=1` 这个**仍带 Inspire 位的占位**
当成可脱链的 Success 后继。

### 纯化过滤之后：`[SUCCHEAD]` 属于另一张图，且没有真实移除

按 `ks=` 只保留 `...5050`（end=16）的 8 条快照，逐个窗口看，脱链窗口内是：

```
7363 [HEADSX] ks=...5050 end=16  unF=1  unE=1     ← 在链上
7364 [RPS] slot st=2 rmv=57005 add=3              ← 纯注入型（空移除，直接完成）
7365 [RPS] slot st=2 rmv=57005 add=8
7366 [RPS] slot st=2 rmv=57005 add=4
7367 [RPS] slot st=1 rmv=1 add=1                  ← st=1 不是 Pending → return 3
7368 [RPS] slot st=1 rmv=1 add=1
7369 [HEADSX] ks=...A480 end=10  unF=2 unE=0      ← 换图了
7370-7374 [SUCCHEAD] last=MAX next=7/8/9/1/MAX    ← 属于 A480，不属于 5050
7375 [HEADSX] ks=...5050 end=16  unF=MAX          ← 已空
```

三条互相印证的结论：

1. **`[SUCCHEAD]` 属于 `...A480`（end=10），不属于 `...5050`。**
   它夹在两张图各自的 HEADSX 之间，很容易被当成同一张图的事件——
   这是本轮之前判断失误的直接原因。
2. **`rmv=57005` 那三条不执行替换**（`RmNull` → 直接 `Solution_Complate`
   并 `return 4`）；`st=1` 那两条也不是 `Solution_Pending`（`return 3`）。
   而 `[RPLX]` 全程为 0——**没有任何一次真实替换发生过**。
3. 所以 `...5050` 的 `unF` 由 `1` 变 `MAX` **既不是移除、也不是本图的脱链操作**。

### 剩下的唯一解释：同一地址在两图间被共用

`a=1` 在 `...5050`（end=16）里是 Untractable 占位，
而 `...A480`（end=10）的 `trE=1` 也指向 1。
一旦 `...A480` 侧走了 Success 脱链（`[SUCCHEAD] next=1`），
`...5050` 那条链的 `NextAddress/LastAddress` 就被打断，
于是 `unF/unE` 双双变 `MAX`——**链断了，节点还在**。

下一处要确认的是：`a=1` 为什么会被两张 QFM 同时持有，
以及 `SafeRepairLinkNode` 写链指针时是否校验了"这个地址属于本图"。

## 【已修复】`BackPush` 的 `PendingState` 脱链不看 Inspire 位

### 换了个方法才找到的

前几轮都在"从日志反推因果"，反复出错。这次改成
**先列出所有写 `QFM_UntractableF` 的代码点，再逐个筛**：

```bash
grep -arn "QFM_UntractableF" --include=*.cpp Polling_Base/ KRS_Base/ ...
```

命中 20 处，其中 `QuestionNode_Base.cpp:3314` 是唯一在循环里
**写链头**、且带 `else` 分支的位置：

```cpp
if (NodeLastAddress != UINT_MAX && !BadAddr(NodeLastAddress)) {
    // 前一节点.Next = 本节点.Next
} else {
    QFM_UntractableF = NodeNextAddress;   // 链头 ← 本节点的 Next
}
```

这就是 `BackPush` 修复通路里 `PendingState` 为真时的脱链逻辑：
**任何"前驱已就绪"的 Untractable 节点都会被摘掉**，
而它**从不检查节点自己的 Inspire 位**。

### 决定性指纹（值得记住）

```
7363  unF=1   trF=5     ← 在链上
7375  unF=MAX trF=5     ← 摘掉了
```

**`unF` 变 MAX 而 `trF` 保持不变** = "从 Untractable 摘除，但没有进任何链"。
这一条排除了之前所有"搬到 Tractable 链"的猜测——
若真搬链，`trF` 必然增加。

### 修复与效果

在 `PendingState = true;` 之前加守卫：带 `QN_Inspire` 位就直接 `continue`，
不进搬链逻辑。

```
占位存活：12 行  →  7000+ 行（unF=0 unE=0 一直保持到 14820）
[PB] unt-keep-inspire  12 次
[PB] pend-promote       0 次
基线：CT enter / ch=0 / BCIX / BKF / RPLX = 1/1/1/1/0
```

### 通用教训

**"前驱就绪"与"该不该执行/搬链"是两件事。**
占位类节点（带 Inspire 位）的语义是"等人来替换"，
前驱就绪只说明可以进入下一阶段，不说明它该被执行或搬走。
凡是按"前驱就绪"做状态迁移的地方，都要先问一句：
这个节点是不是占位？

### 一次失败的尝试（已回退，不要重复）

想保护 `while` 循环的推进步骤（`[BCIX]` 只护住 match，
第二次崩溃仍在 match 返回后终结循环）时，加了
`BsNextAddrGuarded`。结果：

```
[BL] chains tr=0 un=MAX pend=MAX proc=MAX   ← 所有链全空
[CT] ch=        一次都不打印
```

图被过早排空。**这也说明一个读数陷阱**：40.8 秒"正常跑完"看起来像成功，
实际是全链排空——`passed=0` 与运行时长都无法区分"跑通了"和"什么都没跑"。
判断这类改动必须同时看 `[BL] chains` 与 `[CT] ch=`。

## 决定性时序：捕获器比占位入链早了 800 行

### 这一条把问题定性了

把 `[ADDQ]` / `[CT] ch=` / `[HEADSX]` 按行号排在一条线上：

```
 6859  [CT] ch=0                  ← 捕获器执行（全程只此一次）
 7135  HEADSX  unF=MAX unE=MAX    ← 它扫的时候 Untractable 链是空的
 7674  [ADDQ]  占位入链
 7693  HEADSX  unF=1  unE=1       ← 占位这时才在链上，之后保持 7000+ 行
```

**捕获器比占位入链早了 800 行。** 它跑的时候链本来就是空的，
所以 `ch=1` 打不出来是**必然**的，不是捕获器的 bug。

### 所以 `CT ch=1` 为 0 的定性

不是"扫不到"，不是"链断了"，而是**根本没到该扫的时候**：
捕获器只在第一跳构建后执行一次，而第二跳的占位是它之后才被生产出来的。
**循环没有再入。**

### 判据：`[CT] enter` 的次数

```
[CT] enter                1     ← 函数只进一次
[PDMR] a=1 ok=1           1     ← 节点只执行一次
mi=BootstrapCatchInspire 22     ← 这是 QFP/QFR/PDT0 的描述打印，不是执行
```

**别把节点描述打印当成执行次数。** 判断"捕获器跑了几次"只看
`[CT] enter` 或 `[PDMR] a=1`，两者都是 1。

### 与之前结论的关系

这条把前面几轮的结论串起来了：
- 占位脱链（`BackPush` 不看 Inspire 位）——**已修复**，
  所以占位现在能稳稳留在链上 7000+ 行；
- 但留在链上也没用，因为**捕获器不会再来看它**。
  这与更早查到的"`InspireNext*KeyS` 是纯声明、无执行器"是同一件事。

下一步要解决的是**循环再入**，而不是捕获器本身。

## 捕获器执行完就落终态，没有任何东西重建它

### 地址 1 的复用不是覆盖，是终态回收

```
1736 [QFOv] addr=1 old=(ServiceRouteFilter     st=0x7) new=...reuse
2675 [QFOv] addr=1 old=(BootstrapCatchInspire  st=0x7) new=...reuse
7635 [QFOv] addr=1 old=(MathUIntAdd            st=0x104) new=...reuse
```

捕获器**执行前**就是 `0x7`（TraUntractable），执行后仍是 `0x7`，
于是地址被正常回收给 `MathUIntAdd`。**不是覆盖，是没人重建它。**

### 捕获器的执行形态

```
[PP0]  a=1 p=0                          ← 前驱数 0，自由节点
[DISP] a=1 st=0x2 mi=BootstrapCatchInspire
[PDMR] a=1 ok=1 mi=BootstrapCatchInspire ← 执行成功
```

Loop 图2 里它的声明是 `TraUntractable`：
执行 → 回 `0x7` → 本该由 `BackPush` 再提升为 Tractable 再跑一次。
**但这一步没有发生第二次。**

### 一个差点误判的读数

`[PDT] node=1 mi=BootstrapCatchInspire nm=3: [0 sz=32] [1 sz=0] [2 sz=24]`
里的 `[1] sz=0` 看起来像"BSDM 参数为空"，但同一节点的取参指纹是：

```
[PDG] node=1 mi=BootstrapCatchInspire k0=FE01 k1=01 got sz=32 ord=1
```

`sz=32 ord=1` —— 取值成功。`[PDT]` 打的是**另一个时刻的视图**
（它在本节点 `Range` 已写回之后），不能用来判断参数是否为空。
**判据一律以 `[PDG]`（Get 的返回值）为准，`[PDT]` 只看形状。**

### 当前的完整因果链

1. `BackPush` 不看 Inspire 位就脱链 → 占位丢失（**已修**，存活 12 行 → 7000+ 行）
2. 占位稳在链上，但捕获器比它入链早 800 行，轮不到
3. 捕获器执行一次后落 `0x7`，**无人重建** → 循环不再入
4. 而设计里负责重建的 `BootstrapInspireBuild` / `InspireNext*KeyS` 全是声明，无执行器

所以第 3、4 点是同一个问题的两面：**缺少让循环转起来的驱动**。

## 教训：`unt-keep-inspire` 把自己的捕获器也拦住了

### 症状

我加的"带 Inspire 位就不搬链"守卫，实际命中日志是：

```
[PB] unt-keep-inspire a=1     ← a=1 就是 BootstrapCatchInspire 自己
```

**基础设施节点也带 Inspire 位**（它们是 `BootstrapInspireLoop` 图2 的图内
节点，声明成 `TraUntractable` + Inspire）。守卫把它们一并拦住，
于是捕获器执行一次落成 `0x7` 后再也不会被 `BackPush` 提升，循环停摆。

### 为什么容易踩

"占位"和"编排节点"在状态字上**长得一模一样**：都带 `QN_Inspire`。
只按 Inspire 位区分是不够的，必须再看 **MapInformation 的内容**：

| 类别 | MI 形态 |
|---|---|
| 真占位 | **目标方案名**（`MathUIntAdd` / `ParadigmArithStep` / …） |
| 编排节点 | `Bootstrap*` 前缀（`BootstrapCatchInspire` / `BootstrapBuildKeyedSolution` / …） |

### 试着放行编排节点 → 内核 5.4 秒退出

按 `Bootstrap` 前缀放行后，沙盒起不来了（`[RL] s5` 形态）。
说明启动路径也依赖这条搬链逻辑，放行范围不能这么划。已完整回退。

**这条留给下一次：要放行编排节点，得先搞清启动期哪些节点必须被搬链**，
不能只看 MI 前缀。

### 一条通用教训

**给"某类节点"加守卫时，先列出真实数据里有多少种节点会命中它。**
只看日志里 `a=1` 被命中就以为"拦住了占位"，而它其实是捕获器自己——
一个守卫同时罩住了基础设施，表现却是"循环忽然不转了"，
很难从现象反推回守卫。

## 【重要纠正】那个守卫命中的确实是占位，不是捕获器

补打状态字与 MI 之后，真相很清楚：

```
[PB] unt-keep-inspire a=1 st=0x104 mi=MathUIntAdd     ← 12 次全是这个
```

**全部是 `MathUIntAdd` 真占位**（`0x104` = Untractable|Inspire），
没有一次是 `BootstrapCatchInspire`。上一轮"守卫把捕获器也拦住"的结论**作废**。

### 错在哪

我把**两个不同时间窗口**里的同名地址当成同一个节点：

```
早期   [PB] relink a=1 st=0x7          ← 启动期的捕获器（MI=BootstrapCatchInspire）
后期   [PB] unt-keep-inspire a=1 ...   ← 运行期的占位（MI=MathUIntAdd）
```

同一个 `a=1`，两个时刻、两个不同节点。**只打地址的日志无法区分它们**，
必须同时打 `st=` 与 `mi=`。

### 所以循环停摆与守卫无关

守卫工作正常（保护真占位）。剩下的纯粹是时序与再入问题。

### 新增的硬事实：WindDown 在跑，但捕获器不重建

```
[RETS] node=0 mi=BootstrapInspireWindDown  5643 次   ← 收尾节点大量成功写回
[PDMR] ... WindDown                           0 次   ← 这是打印配额用完了，不是没执行
[CT] enter                                    1 次   ← 捕获器只进了一次
mi=BootstrapInspireWindDown                7625 次   ← 多数是节点描述打印
```

**`[PDMR]` 有 24 条配额，配额用尽后静默停止打印**——
不能拿它的 0 次当成"没执行"。判断执行次数用 `[RETS]`（写回）或 `[CT] enter`。

WindDown 跑了 5643 次却没能让捕获器再跑一次，
这与更早查到的"Loop 投递的 key 是 `BootstrapInspireMap`、
没有任何方案能接住它"完全吻合。**再入缺的仍是那一段驱动。**

## 捕获器节点的完整生命周期（地址 1）

```
1793  [QFOv] addr=1  old=(ServiceRouteFilter    st=0x7)        ← 之前的占用者
2734  [QFP]  addr=1  mi=BootstrapCatchInspire dtn=2 ssz=144    ← 建出
6857  [PDT0] node=1  mi=BootstrapCatchInspire                  ← 执行一次
7790  [QFP]  addr=1  mi=MathUIntAdd            dtn=2 ssz=144   ← 地址被占位接管
```

配合 `[QFR] mi=BootstrapCatchInspire` **全程 0 次**，可以确定：

- 捕获器节点建出过（2734）、执行过（6857）；
- 执行后落 `0x7`，地址正常回收给 `MathUIntAdd`（7790）；
- **之后没有任何机制再建一个捕获器节点**。

所以"循环停摆"的准确表述是：

> 不是捕获器坏了，也不是占位丢了，而是**图里再没有第二个捕获器节点**。

### 结论与已知设计缺口的关系

这与下面两条早先的发现是同一件事：

1. `BootstrapInspireBuild` / `BootstrapInspireDispatch` / `CleanupA` / `LogoutA`
   四个流水线方案**从未部署**（`[MAT] name=` 均为 0 次）；
2. `InspireNext*KeyS` 在 C++ 侧**零消费点**，只有前端依赖图读它。

也就是说：设计里"一段跑完自动抛下一段"的编排**从未实现**，
现在跑的是把三个内建算子直接串在 `BootstrapInspireLoop` 图2 里的简化形态，
它只能跑一轮。

**这不是 bug，是缺能力。** 要真正闭环，需要二选一：

- 实现 `InspireNext*KeyS` 的执行器（按 `.pi` 声明在段间投递）；
- 或让 `WindDown` 的投递真正产出下一个 Loop 占位
  （key 是 `BootstrapInspireMap`，当前无方案能接）。

在此之前，`ParadigmArithStep` 的 `OperandResult=7` 无法达成——
第二跳的 `MathUIntAdd` 占位会正确留在链上等人认领，但永远等不到。

## 手动触发的两次尝试（都失败，但把边界划清了）

目标是绕开缺失的再入驱动，直接验证第二跳本身通不通。
两次都失败，但失败方式各自指明了一条边界。

### 尝试一：把 Loop 登记成 `BootstrapInspireMap` 的候选

思路：`WindDown` 每轮投递的 key 就是 `BootstrapInspireMap`（20 字节），
既然没有方案能接它，就在候选字典里补一行
`{ BootstrapInspireMap → BootstrapInspireLoop }`。

结果：**内核崩溃**

```
[SEH] code=0xC0000005
[FATAL] std::terminate what=(no active exception)
```

原因：`BootstrapInspireLoop` 是**主循环方案本身**，
让它成为自己的替换目标会自我构建。这条路不能走。

### 尝试二：绕过自举循环，直接投递 `MathUIntAdd`

写了 `tools/dbg_second_hop.py`，通过交换协议发
`sandbox.task.register` / `sandbox.task.post`，带 `args=[3,4]`。

两个坑：

1. **`SVC_EXCHANGE_DIR` 必须指向沙盒的交换目录**。
   `svc.py` 默认是仓库根的 `KRS/Service_Exchange`，而沙盒用的是
   `_dbgcase/KRS/Service_Exchange`；不设就 ping 不通（返回 None）。
2. **必须等 `[BOOTSEED] done` 出现**再投递。用
   `./Service_Base.exe --sandbox --daemon` 直接起，即使等 25 秒、
   `[BOOTSEED] done` 已经出现，`sandbox.task.*` 仍返回 `code=6`
   （`unknown_op`，判据是 `KbDomainP == nullptr`）——
   说明**沙盒图并未部署**，`task.*` 这条通道在裸启动下不可用。

改用 `sandbox.dbg.case`（`dbg_case_run.py` 用的那条，一步完成
部署+投递+步进）直接测 `MathUIntAdd`，仍然崩：

```
[SEH] code=0xC0000005
```

因为 `BootstrapInspireLoop` 已部署并在运行，
直接投递单跳方案会和它争抢状态。

### 边界小结

**单跳验证必须在"没有自举循环"的环境里做**，
否则要么 `task.*` 通道不可用（图未部署），
要么与主循环冲突崩溃。

下一个可行方向：在 `ServiceEngine.cpp` 的沙盒部署阶段提供
"只部署目标方案、不部署 Loop"的开关，再用手动投递验证第二跳。
这样能把"第二跳通不通"与"循环再入"彻底解耦。

## 【已实现开关】`QA_SANDBOX_NO_LOOP=1`

按上面的判断加了开关，在 `ServiceEngine.cpp` 的部署段：

```cpp
bool NoLoop = getenv("QA_SANDBOX_NO_LOOP") == "1";
if (NoLoop || !MaterializeSandboxSLM(0, "BootstrapInspireLoop", SLM)) {
    // 走 DbgInspireLoop（单跳）
}
```

打开后沙盒只装单跳调试壳，**`UIntAdd` 第一次真正执行**：

```
[QFP]  addr=0 mi=UIntAdd dtn=2 ssz=144
[DISP3] a=0 curmi=UIntAdd
[PDMR]  a=1 ok=1 mi=UIntAdd
```

41 秒一次，可反复快跑，不受自举循环干扰。

## 最终根因：`UIntAdd` 节点的 `RangeTree` 是空的

打开单跳开关后一路查下来，链条是这样的：

### 1. `UIntAdd` 跑了，但没有任何写回记录

```
[RETS] 列表：ServiceRouteDomain 10 / BootstrapConstructSolution 7 /
             BootstrapBuildKeyedSolution 6 / DbgCatchKeyedPending 3
             —— 完全没有 UIntAdd
```

`[RETS]` 是 EES 语境项写回时的指纹（`PollingDriven_Base.cpp:898`），
`UIntAdd` 缺席说明它**没走 EES 写回路径**（内建 Map 直接写 `Range`，
这一点本身是正常的）。

### 2. `OperandResult` 读取未命中

```
[READVAR] miss OperandResult idx=0
```

`ReadVar` 的两趟都失败：按名字找不到 `OperandResult` 记录，
按位次也找不到无名项。判据在 `ServiceEngine.cpp:4445`。

### 3. 根因：构建时 `RangeTree` 是空的

```
[BKC] nodes key=MathUIntAdd: 0(ante=0,st=0x2)
      [BKCP] a=0 po(sz=0 ord=1 n=0) dt(sz=32 ord=1 n=2) rt(sz=0 ord=1 n=0)
```

- `dt(sz=32 n=2)` —— DomainTree **正常**，两个操作数在
- `rt(sz=0 n=0)` —— **RangeTree 是空的**

所以 `UIntAdd` 算出的结果**没有落点**：输出槽没在构建期登记，
运行期的 `OperandResult` 自然读不到。

### 下一步

要查的是**为什么 `MathUIntAdd` 方案图2 的 `OperandResult` 输出没有
进 `RangeTree`**。两个可能：

1. `.lan` 里 `UIntAdd ( OperandA OperandB ) OperandResult Tractable`
   的第三个名字没被工厂登记成 RangeTree 项；
2. 工厂登记了，但构建期某一步把它清了（对比 `dt=` 有值而 `rt=` 为空，
   说明 Domain 侧的通路是好的，问题只出在 Range 侧）。

这是一条非常具体、单点的入口——比前几轮的"链/时序/再入"范围小得多。

## 【系统性】所有节点的 `RangeTree` 都是空的

### 不要只看目标方案

顺着上一条查下去时，`[C2NW]` 指纹（`SolutionFactory.cpp:1187`）给了更大范围的事实。
注意它打印到 **stdout**（`daemon.out`），不是 `daemon_err.log`：

```bash
grep -a "C2NW]" _dbgcase/daemon.out
```

结果：

```
[C2NW] it=0  add=0 dtsz=32 dtn=2 rtsz=0 rtn=0
[C2NW] it=1  add=1 dtsz=32 dtn=2 rtsz=0 rtn=0
[C2NW] it=2  add=2 dtsz=48 dtn=3 rtsz=0 rtn=0
...（31 个节点，无一例外）
```

**全部 31 个节点都是 `rtsz=0 rtn=0`**——不只是 `UIntAdd`。

### 这个指纹的二分含义

`SolutionFactory.cpp` 的注释写得很清楚：

> 写回前若已经是 2 项，问题在 `.lan` 解析/节点序；
> 若是 21 项而读回只有 2 项，问题在 Put/Read 这一对。

现在是**写回前就是 0 项**，所以问题在**解析阶段**：
`.lan` 图2 的输出名从来没有变成 `RangeTree` 项。

而 `DomainTree` 同时是正常的（`dtn=1..3`），说明同一条构造通路里
**Domain 侧通、Range 侧不通**。

### 解析器里的两条对称调用

`Solution_Language.cpp` 约 1994 / 2008 行：

```cpp
GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_MapParameter);
FstreamConstructSolutionInformationFunction(ParaOrder, GetEleOrder(NewNode, DomainTree));
   ... JumpSpace / EOFTest / 可能 throw ...
GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_MapParameter);
FstreamConstructSolutionInformationFunction(ParaOrder, GetEleOrder(NewNode, RangeTree));
```

两次调用**完全对称**，中间只夹了一次空白跳跃 + EOF 检查。
所以要么第二次调用没执行到，要么读到的 token 不是输出名。

### 下一处要看的具体位置

1. 第二次 `FstreamConstructSolutionInformationFunction` 是否真的被调用
   （加一条带 `RangeTree` 目标标识的指纹即可）；
2. 若被调用，它读到的 `InChar` 是不是 `(`——`MathUIntAdd.lan` 图2 里
   `UIntAdd` 后面紧跟的是 `( OperandA OperandB )`，
   而 Domain 那次已经把括号组消费掉了，第二次应该读到 `OperandResult`。

### 一个已否证的假设

`MathUIntAdd.pi` 把三个操作数声明成 `String`（`UIntAdd` 是 UInt 算子），
一度以为是类型不匹配。改成 `UInt` 后重建，`rt` **仍然为 0**。**类型无关**，已回退。

## 第二次 Range 构造确实执行了，但流位置不对

### 探针结果

在第二次 `FstreamConstructSolutionInformationFunction` 前加 `peek()` 指纹：

```
[RTIN] n=1 peek=67(C)
[RTIN] n=2 peek=73(I)
[RTIN] n=3 peek=73(I)
[RTIN] n=4 peek=79(O)
[RTIN] n=5 peek=82(R)
[RTIN] n=6 peek=79(O)
```

两条结论：

1. **Range 构造被调用了**（`n=1..16` 都有打印），不是"没执行到"；
2. **读到的不是 `(`，也不是 token 开头**——`67/73/79/82` 是 `C/I/O/R`
   这类**单个字符**，说明流指针停在某个字符串的中间。

### 探针本身污染了流

加这条 `peek()` 之后，用例从 36 秒变成 **8.2 秒**提前结束。
`GetFstreamElement(...).peek()` 会改变流状态（或与后续 `>>` 交互），
所以**上面那组 peek 值不能当纯净读数**。

但"Range 构造确实执行"这一条是可靠的——它不依赖 peek 的返回值。

### 下一步的做法（必须换方式）

不能用 `peek()` 观测。改用**不触碰流**的方式：

1. 在 `FstreamConstructSolutionInformationFunction` **内部**、
   取 `InChar` 之后打指纹（那里本来就 peek 了，不额外干扰）；
2. 或者只在 `InChar != '('` 的分支里打——即"走了单名字路径"时报告，
   这一支本来就 `>>` 一个字符串，多打一行不改变流。

### 一个环境级事实

`[C2NW]` 打印到 **stdout**（`daemon.out`），
`[RETS]`/`[PDG]`/`[RTIN]` 在 `daemon_err.log`。
**找指纹前先确认它去哪个文件**，否则会误判"没有这个指纹"。

## 干净读数：`InChar` 从来没有读到过输出名的首字母

把指纹放进 `FstreamConstructSolutionInformationFunction` 内部、
**紧跟已有的 `peek()`** 之后（不额外触碰流），运行时长恢复 36.9 秒，
读数可信：

```
[RTIN] n=1  in=40(()      ← '(' → 递归分支（读括号组）
[RTIN] n=2  in=66(B)
[RTIN] n=3  in=40(()
[RTIN] n=4  in=68(D)
[RTIN] n=8  in=80(P)
[RTIN] n=10 in=67(C)
[RTIN] n=11 in=68(D)
[RTIN] n=12 in=80(P)
[RTIN] n=13 in=68(D)
[RTIN] n=14 in=67(C)
```

两种形态：`40` 是 `(`，走递归；其余是**单个字母**。

### 关键结论

**没有任何一次读到 `O`（`OperandResult` 的首字母）。**

而 `n=11..14` 是 `D / P / D / C` 这样的**连续单字符**，
正是 `DomainTree` / `PostQuestionOrder` / `Context…` 这类**内部字段名**的碎片。

也就是说：解析器把**内部字段名当成了脚本 token 在读**，
流位置整体错位。`RangeTree` 因此永远拿不到输出名。

### 这条把问题定性了

不是"Range 分支没走到"（它走了，`n=1..24` 都在打印），
而是**第二次构造时流已经停在错误的字符上**——
第一次（Domain）构造之后，流指针没有回到脚本的下一 token。

下一处要看的是：Domain 构造里的
`FstreamConstructSolutionRecursionInformationFunction`（`in=40` 那条递归分支）
读完括号组后，**有没有把流推进到组外**。若它停在组内，
第二次构造读到的就是组内残留——与 `D/P/C` 这种碎片完全吻合。

### 已核实：递归分支**会**正确推出右括号

`FstreamConstructSolutionRecursionInformationFunction`
（`Solution_Language.cpp:1706`）的循环里：

```cpp
InChar = GetFstreamElement(GetEOrder(Domain, 0)).peek();
if (InChar == ')') {
    InChar = GetFstreamElement(GetEleOrder(Domain, 0)).get();   // ← 消费掉 ')'
    break;
}
```

读 `)` 时**确实 `get()` 把它消费掉**并 `break`，所以流是推到组外的。
"停在组内"这个假设**不成立**。

### 调用序列（`FstreamConstructSolutionSerialFunction`，1900 行）

```cpp
FstreamConstructSolutionInformationFunction(ParaOrder, DomainTree);   // 第一次
FstreamSolutionLanguageJumpSpaceFunction(Domain, 0);                  // 跳空白
FstreamSolutionLanguageEOFTestFunction(Domain, 0, BoolElement);       // EOF 检查
if (GetBoolElement(BoolElement)) { throw; }                           // ← 若 EOF 就抛
...
FstreamConstructSolutionInformationFunction(ParaOrder, RangeTree);    // 第二次
```

两次 `ParaOrder` 的构造**逐字相同**（`[0]=流`、`[1]=Domain[1]`、`[2]=SL_MapParameter`）。

而 `[RTIN]` 打印了 24 次，说明**第二次没有因为 EOF 被 throw 掉**——
`JumpSpace` + `EOFTest` 都通过了。

### 所以矛盾点收窄到一处

流没 EOF、递归分支正确推出括号、两次调用参数相同，
但第二次读到的仍是 `D/P/C` 这类内部名字碎片。

剩下唯一可能：**`JumpSpace` 之后流的位置本身就在某个内部字符串里**。
即第一次 `FstreamConstructSolutionInformationFunction` 的
`else` 分支（`>> GetStringElement`）读进来的那个"名字"，
其内容或长度与脚本 token 不一致，导致流指针越过了正确边界。

下一处要看的是 `LoginSolutionLanguageParameterDictionariesFunction`
——`else` 分支读完字符串后会调它，若它**回写/重排了流**，
就能解释流位置为什么整体偏移。

### 已否证：字典函数不碰流

`LoginSolutionLanguageParameterDictionariesFunction`
（`Solution_Language.cpp:723`）通篇只操作 `Range`（参数字典），
**完全没有取 `Domain[0]` 的流**。所以它不是流位置偏移的原因。

### 所以流位置问题只能出在流对象本身

两次构造的 `ParaOrder` 是这样拼的（逐字相同）：

```cpp
GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);   // 流
GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_MapParameter);
```

`|=` 是**浅绑定**（搬描述符，不拷贝内容）。
`GetEleOrder(Domain, 0)` 是个 `fstream` 元素，
浅绑定意味着两次调用**指向同一个流对象**，位置应当连续。

但实测第二次读到的却是内部名字碎片。剩下两种可能：

1. `|=` 对 fstream 元素并非纯描述符搬运，而**复制/重建了流位置**；
2. `FstreamConstructSolutionInformationFunction` 的 `else` 分支里
   `>> GetStringElement` 读越界——把名字之外的字节也吃进字符串，
   于是下一次读从字符串中间开始。

### 下一步的观测方式（不碰流）

在 `else` 分支里打印**读到的字符串内容与长度**：

```cpp
GetFstreamElement(GetEleOrder(Domain, 0)) >> GetStringElement(StringElement);
// 这里之后加：fprintf("[RSTR] len=%u txt=%s", StringElement.Size, ...);
```

这一支本来就 `>>` 读了，多打一行不改变流；
而字符串内容/长度能直接分辨上面两种可能——
若长度异常长或内容混入杂字符，就是第 2 种。

## 【决定性否证】解析器读到的输出名完全正确

加了 `[RSTR]` 指纹（在 `else` 分支 `>>` 之后，不额外碰流）：

```
[RSTR] n=1  len=3  txt=BCR
[RSTR] n=2  len=9  txt=DictBuilt
[RSTR] n=3  len=5  txt=BKDom
[RSTR] n=4  len=8  txt=Produced
[RSTR] n=5  len=11 txt=ComputeDone
[RSTR] n=6  len=5  txt=DoneS
[RSTR] n=7  len=6  txt=PostOk
[RSTR] n=10 len=12 txt=RealCalcDone
[RSTR] n=13 len=10 txt=InitResult
[RSTR] n=14 len=6  txt=EESEle
```

**全部是合法的输出名，`len` 与实际长度完全吻合，没有越界、没有杂字符。**

### 所以前面两轮的判断都要撤回

- "流位置整体错位"——**不成立**，字符串读得干干净净；
- "`>>` 读越界导致下次从串中间开始"——**不成立**，长度正常。

那些 `[RTIN]` 里的 `D/P/C` 单字母，其实是**另一处调用**（`FstreamConstruct
SolutionInformationFunction` 被多个上层函数复用，`n=1..24` 混了不同方案的序列），
不是同一份脚本的流错位。

### 问题因此后移到"构造之后"

既然输出名读对了、`RangeTree` 也应当被建出来，
那 `[C2NW] rtn=0` 只能说明：**建出来之后被清掉，或没被写回节点**。

下一处要查的是从 `FstreamConstructSolutionSerialFunction` 返回之后、
到 `[C2NW]` 打印之前这一段——谁动了 `RangeTree`。

### 一条方法论教训

`[RTIN]`/`[RSTR]` 的序号是**全局静态计数**，会跨方案、跨阶段累加。
拿它当"同一份脚本的连续序列"读会得出错误结论。
要按方案分段，必须同时打出方案名或流地址。

## 【最终定位】源 `RangeTree` 在拷进工厂之前就是空的

在 `SolutionFactory.cpp` 的 `CopyTreeOwning(源RangeTree → ParaOrder)` **之前**
加 `[RTS]` 指纹，打印源的 `{Size, 是否序, 项数, KeySpace}`：

```
[RTS] src sz=0 ord=1 n=0 ks=1     ← 18 个方案，无一例外
```

### 这个组合的含义

```cpp
sz=0    Size 为 0
ord=1   是合法序（ElementOrderSetTest 通过）
n=0     项数为 0
ks=1    KeySpace 非空
```

正是本文件注释里描述过的**非法描述符**：
`{Size=0, KeySpace=非空, 子项=0}`——图槽里的空模板。

### 所以链条是这样的

| 阶段 | 状态 |
|---|---|
| `.lan` 解析（`[RSTR]`） | **正常**，读到 `BCR`/`BKDom`/`Produced` 等合法输出名 |
| `Solution` 的 `RangeTree`（`[RTS]`） | **已经是空壳**（`sz=0 ks=1`） |
| `CopyTreeOwning` → `ParaOrder` | 把空壳拷进去 |
| 工厂构造 → 节点的 `RangeTree`（`[C2NW]`） | `rtn=0`，与输入一致 |
| 运行期读 `OperandResult`（`[READVAR]`） | `miss` |

**每一环都忠实地传递了这个空壳**，没有任何一步"丢数据"。
问题在更上游：`Solution` 元素的 `RangeTree` 从来没被填过内容。

### 这把范围又缩小一层

不再是"解析器读错"（已否证）、也不再是"构造后被清"（已否证），
而是：**`.lan` 解析出的输出名没有落到 `Solution` 的 `RangeTree` 槽里**。

下一步要查的是从 `FstreamConstructSolutionSerialFunction` 产出
到 `Solution` 元素装配之间——谁负责把解析结果填进
`GetEleOrder(Domain, 0)` 的 `RangeTree`。注意该槽现在带
`KeySpace 非空、Size=0`，即"已分配但从未被写项"。

### 关键区分：`[RTS]` 打的是**方案模板树**，不是运行时节点

`CopyTreeOwning` 的源是 `GetEleOrder(GetEleOrder(Domain, 0), RangeTree)`，
而 `Domain[0]` 是**方案元素**（`Solution`），不是图节点。
所以 `sz=0 ks=1` 说的是"方案模板的 RangeTree 是空壳"。

这一点很重要，因为**两条消费路径都从这个模板取**：

1. 工厂构造：模板空 → 节点 `[C2NW] rtn=0`；
2. `sandbox.dbg.case` 的读数：`DbgRouteFindSpec`
   （`ServiceEngine.cpp:7912`）从**图1 节点**取
   `{DomainTree, RangeTree}` 作为 spec，模板空 → `sandbox.vars` 读不到。

该函数的注释本身就描述过这个症状：

> 字典查不到 → `SpecPair` 为空 → `DbgSeedSandboxTaskVars` 不执行
> → `sandbox.vars` 拿到空数组 → 案例跑完了却读不到任何输出槽
> （实测 `expect=7 got=0 present=false`）。

### 一次失败的修复（已回退，不要重复）

推测 `NewNode`（由 `ReadSolutionLanguageNodeOrderFunction` 读出的
**已存在节点记录**）带着上次残留的空壳，导致
`NewOrderedPairFunction` 的 `|=` 不生效，于是在
`FstreamConstructSolutionInformationFunction(..., NewNode.RangeTree)`
之前加了一句 `ZeroElementFunction(NewNode.RangeTree)`。

结果：`rtn` **仍为 0**，且用例从 36s 缩短到 **9.8s**（行为退化）。已回退。

说明那一层不是根因，且该处的清空会破坏别的状态。
**下一步要往更上游走**：查 `Solution` 元素的 `RangeTree` 槽
是在哪一步被分配成 `{Size=0, KeySpace 非空}` 的——那个"只分配不写项"的地方才是根因。

### 一个必须警惕的读数陷阱：`ST2` 是掩码值

`[PB] relink a=1 st=0x7` 里的 `0x7` 是**掩码后**的 `ST2`
（`GetUIntElement(...) & 0x7`），不是真实状态字。
真实状态可能是 `0x107`（仍带 Inspire）。

所以**不能用 `[PB]` 的 `st=` 判断 Inspire 位是否丢失**——
要么改打印成完整状态字，要么直接查同一节点的其他指纹
（`[ADDQ]` 打的是入链时的真实状态）。我上一轮据 `st=0x7`
判断"Inspire 位被抹掉"，这个结论不成立。

## 沙盒验证：构建产物根本没进沙盒（反复"改了不生效"的真凶）

**症状**：改 `Solution/` 或 `Bootstrap_Base/` 源码、MSBuild 显示成功、
重新跑 `dbg_case_run.py`，日志指纹与改动前**完全一致**——新加的 `fprintf`
一次都不出现。连续多轮误判为"代码逻辑没走到"、"热路径被优化掉"、
"这段分支运行时不可达"。

**定位手法**：不要只看 MSBuild 的"成功"，要直接验证**运行的那个二进制
里有你的字符串**：

```python
b = open(r'x64/Release/Service_Base.exe','rb').read()
print(b.count(b'MYPROBE'))     # 0 = 产物没进去，不是逻辑没走到
```

再看时间戳对不对得上：

```bash
stat -c '%y %s %n' Service_Base/x64/Release/Service_Base.exe \
                   x64/Release/Service_Base.exe \
                   _dbgcase/x64/Release/Service_Base.exe
```

**根因**：`tools/dbg_case_run.py` 的 `find_exe()` **按顺序**取第一个存在的：

```python
for rel in (('x64','Release','Service_Base.exe'),
            ('Service_Base','x64','Release','Service_Base.exe')):
    if os.path.exists(p): return p     # ← 命中仓库根那份就返回
```

而 MSBuild 的产物落在 `Service_Base/x64/Release/`。仓库根 `x64/Release/`
那份是**打包/历史遗留的旧副本**，于是沙盒永远跑旧 exe。`stage()` 里还有一层：

```python
need = reset or not os.path.exists(out_exe)   # exe 已存在就不复制
```

不加 `--reset` 时连 `_dbgcase` 里那份也不刷新。

**修复**：每次构建完显式同步到**仓库根**，并用 `--reset` 跑：

```bash
cp Service_Base/x64/Release/Service_Base.exe x64/Release/Service_Base.exe
python -X utf8 tools/dbg_case_run.py --reset --stem ... 
```

**验证**：同步后新指纹立刻出现（本轮 `[RTSP]`/`[RTSO]` 从 0 条变为 31 条），
用例时长也从 1.7s 异常/9.8s 退化回到正常的 49–69s。

**教训**：凡是"改了代码但指纹不变"，**第一件事是查二进制里有没有这个字符串**，
而不是回头怀疑代码路径。本轮因此白跑了多轮定位。

---

## 构建链：`RangeTree` 槽少了 `DomainTree` 槽那一步前置清零

**症状**：所有节点的 `RangeTree` 都是 0 项，`sandbox.vars` 永远
`[READVAR] miss <输出名>`，案例 `expect=N got=0 present=False`；
而同一条路径上的 `DomainTree` 正常（`dtn=2`）。

**定位手法**：在 `SolutionFactoryConstructRealityInformationFunction` 里
对比 Domain 侧与 Range 侧的**对称代码**——Domain 侧在调递归构造前有一句
`ZeroElementFunction(EmptyElement, GetEleOrder(Range, DomainTree))` 并带注释
说明理由，Range 侧**没有对应那句**。在 `CopyTreeOwning` 前后各打一次
`Size`/`KeySpace` 指纹即可判定是"源是空"还是"拷贝/构造丢的"。

**根因**：`AimNode.RangeTree` 从问答流图槽读回来时是
`{Size=0, KeySpace=非空, 子项=0}` 的**非法描述符**（图槽里的空模板）。
递归构造靠 `|=` 往子项写，而 `|=` 只填充**空子项**，在这种"已有 KeySpace
但零子项"的描述符上不生效，产出恒为 0 项。Domain 侧因为有前置清零躲过了，
Range 侧没有。

**修复**：在 `CopyTreeOwning(...RangeTree...)` 之前补上对称的一句
`ZeroElementFunction(EmptyElement, GetEleOrder(Range, RangeTree));`
（`Solution/h.cpp/SolutionFactory.cpp`，提交 `b529c9d8`）。

**验证**：产物指标从"31/31 `ks=0`"变为"20/30 `ks=1`"
（叶子对偶 `Size=0 + KeySpace≠null` 是**合法形态**，此时
`GetEleOrderSize` 恒为 0，**不能用 `n=0` 判空**，必须看 `KeySpace`）。
用例仍未通过，但失败点已前移：第二跳 `MathUIntAdd` 现在能构建
（`[QFP] addr=1 mi=MathUIntAdd dtn=2`），只是它 `aosz=0` 不产后继。

**判别要点（踩过的坑）**：`[BKCP] rt(sz=0 ord=1 n=0)` 里的 `n=0`
**既可能是空也可能是合法叶子对偶**。判据只能是 `KeySpace != nullptr`，
不是 `Size`、不是 `GetEleOrderSize`。本轮曾据 `n=0` 断定"空壳"，
方向错了；真正的空是 `{Size=0, KeySpace=nullptr}`。

---

## `QA_SANDBOX_NO_LOOP=1` 不是"只跑被测方案"

**症状**：单跳模式下 `UIntAdd` 能执行（`[PDMR] ok=1`），但
`[READVAR] miss OperandResult` 恒定不变，换任何被测方案都一样。

**定位手法**：查 `[MAT] name=` 的列表 + `[LF] ... l1=<名字>` 的登录项集合。
单跳模式下 `[LF]` 只有 `BCR/DictBuilt/BKDom/Produced/DbgRoutes` 这些
**自举壳方案**的参数，完全没有被测方案的 `OperandA/OperandB/OperandResult`。

**根因**：`NoLoop` 分支走的是
`MaterializeSandboxSLM(0, "DbgInspireLoop", SLM)` —— 它编译并部署的是
**调试壳自身**，`VarBind`（`gSandboxVarBind` 的数据源）由
`CaptureVarBindings(Factory, SolutionElement, ...)` 从**已部署方案**的
`Solution_LoginElement` 捕获。被测方案没被部署，它的登录项自然不在绑定表里，
`[READVAR] miss` 是必然结果，**与被测方案的输出装配无关**。

**判别**：`sandbox.vars` 的读数只对"当前部署的那个 SLM"有意义。
`QA_SANDBOX_NO_LOOP=1` 适合验证"算子能否被派单执行"，
**不能**用来验证某个业务方案的输出槽。验证输出槽必须走完整
`BootstrapInspireLoop` 部署 + 启发链真正构建该方案。

**验证**：去掉该环境变量后 `[MAT] name=ParadigmArithStep loaded=1` 才出现，
`[QFP] addr=1 mi=MathUIntAdd dtn=2` 也才出现——第二跳是在完整模式下构建的。

---

## 候选表只能登录第一条：`BepdRow(end)` 返回空指针

**症状**：`[CAND]` 表里 7 条候选（`r0..r6`）全部 `loaded sz=112`，
但 `[CAND] logged=1`——只有 1 条真正进了候选字典；
`[ENBW0] EPg=16 EEnd=1 logged=1` 说明字典里只有 1 行；
后续 `[CAND] page si=164162 addr=1 end=1 ki0sz=0 allow0=0`
（候选页 1 行、键信息空、未放行），
`[CANDREG] step=login logged=1 cand=0`，于是
`BootstrapCatchInspire` 的 `CatchOrder` 恒空、`BCR` 写回 `rsz=0`，
业务节点（`UIntAdd`）永远不被构建，`aosz=0`。

**定位手法**：把 `BepdLogin` 的完整流程序列打出来，按"第几条"对照：

```
[BEPDlg-dup] dup=0 found=4294967295 end=0    ← 第 1 条：空字典
[BEPDlg-in]  dsz=32 ... prmn=5
[BEPDlg-s1]  ps=16 end=0 exp=2 ordn=0
[BEPDlg-g]   grow oldN=0 tgt=3 new0sz=1024   ← 这次真的扩容了
[BEPDlg-r]   row=<有效>                       ← 拿到行
[BEPDlg-w]   si ok / allow ok / solinfo ok   ← 写入成功
[BEPDlg-o]   out end=1
             ─────────────────────────────
[BEPDlg-dup] dup=0 found=... end=0           ← 第 2 条：**又是 end=0**
[BEPDlg-in]  dsz=48                          ← 字典确实在长（+16）
[BEPDlg-g]   grow oldN=0 tgt=3 new0sz=1024   ← 又整块重建
             ─────────────────────────────
[BEPDlg-dup] dup=0 found=... end=1           ← 第 3 条终于看到 end=1
[BEPDlg-s1]  ps=16 end=1 exp=2 ordn=3        ← ordn=3 但 end=1
[BEPDlg-r]   calling BepdRow end=1
[BEPDlg-r]   row=0000000000000000            ← ★ 空指针，登录失败
```

**根因**：`BepdRow(Dict, N)` 的页寻址用
`Stride = PageSize * BEPD_OrderSize`（`16 * 4 = 64`），
判据是 `PageIdx >= GetEleOrderSize(Order)` 和
`Off + BEPD_OrderSize > GetEleOrderSize(Page)`。
第 3 次登录时 `end=1` 要写第 1 行，`ordn=3`（页数组有 3 页）——
这些条件都该通过，但 `BepdRow` 仍返回 nullptr，
说明**行槽本身的形状判据**（`Row.KeySpace == nullptr ||
Row.Size != sizeof(Element) * BEPD_OrderSize`）没通过：
`grow` 每次以 `oldN=0` 重建页，前一次写入的行没有留在页里。
即"扩容判据认为页已够大（跳过 grow），而行槽实际还是空的"。

**这一条尚未修完**，下一步要打的探针是 `[BRp]`/`[BRx]`
（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp:1600+` 已有现成打印），
看第 3 次 `BepdRow(1)` 到底走的是 `page-oob`、页槽为空、还是行槽形状不符。

**验证方法（本轮建立的判别链）**：
`[CAND] logged=N` 是候选登录成功数的最直接指标；
`[ENBW0] EPg/EEnd/logged` 给出放行循环的入口条件；
`[CANDREG] ... cand=N` 是最终进入捕获的候选数。
三者必须同量级，任一为 0 就说明链路在该处断掉。

### 补充：`BepdRow(1)` 空指针的确切证据

接上一节，`[BRo]`/`[BRp]`/`[BRx]` 三行探针给出完整答案：

```
第 1 条登录：
[BEPDlg-g]  grow oldN=0 tgt=3 new0sz=1024
[BEPDlg-g]  after ordn=3 p0sz=1024 p0n=64      ← 页 0 健康，1024 字节/64 槽
[BRo] N=0 oks=...66C090 ordn=3 o0sz=1024
[BRp] N=0 pg=0 pgsz=1024 pgn=64                ← 正常取到行

第 3 条登录：
[BEPDlg-s1] ps=16 end=1 exp=2 ordn=3           ← ordn=3，但下面页是空的
[BEPDlg-g]  (缺失)                              ← NeedPages=1 不大于 3，不扩容
[BRo] N=1 oks=...66CD10 ordn=3 o0sz=0          ← ★ 页 0 的 Size 变成 0
[BRo!] pg0 ks=...0E48C60 sz=0 ordtest=1
[BRo#] raw=00000000 524B5C2E D0E48C60 000001FE 00000000 32355C53 ordsz=48
        ↑ raw[1]=0x524B5C2E、raw[5]=0x32355C53 是 **ASCII 文本**
          （".\KR"、"S\52" 的字节序列）——页缓冲被释放后复用给了路径字符串
[BRx] N=1 off=4 pgn=0 pages=3                  ← 页存在但零槽 → 返回 nullptr
```

**两个同时成立的问题**：

1. **页 0 的 Size 从 1024 变 0，且缓冲区内容变成路径文本。**
   说明这块 `new char[1024]` 已被 `free`，随后被别的分配（拼
   `..\..\KRS\...` 路径）复用。`ordks`（页数组本身）指针没变，
   但页槽里的 `KeySpace` 换成了新地址、`Size=0`——典型的**悬空 + 复用**。

2. **`grow` 判据与页实际状态脱节。** `[BEPDlg-s1] ordn=3` 让
   `NeedPages > 3` 恒假，于是永不重建；可这条 `ordn=3` 的页数组
   里页内容已经全空。判据用的是"页数组长度"，该用的是
   "目标页的 Size 是否够一个 Stride"。

**下一步修复方向（明确、单点）**：在 `BepdLogin` 的扩容判据里，
把"页数组长度 >= NeedPages"换成"**页数组长度 >= NeedPages
且目标页 `Size >= Stride * sizeof(Element)`**"，
即页内容不足时也走 `grow` 分支（并让 grow 的搬运逻辑保留已有页）。
同时要查清谁在登录之间 `free` 了页缓冲——
`[BEPDlg-o] dsz=32 → dsz=48` 说明 `Range` 每轮被换成**新字典**，
若新字典不接管旧页，旧页就成孤儿并被复用。

**判别口诀**：`raw` 里出现 ASCII 可读字节 = 缓冲已被别的分配复用，
不是"形状不对"、不是"寻址算错"，而是**所有权丢了**。

### 补充二：候选登录数是**非确定**的（同二进制、同脚本、两种结果）

连续跑同一条用例、同一份 exe、同一个 `.lan`，`[CAND] logged=`
会在 **7 和 1 之间跳**：

```
run 1: [CAND] logged=7 cdks=...A0 cdord=...50 cdprm=...80
run 2: [CAND] logged=1 cdks=...A0 cdord=...10 cdprm=...00
```

`logged` 是 `LoginBepdGuarded` 返回 true 的次数累加，
所以这等于"**7 条候选里有时全部登录成功，有时只有 1 条**"。
`[CANDREG] step=login logged=1 cand=0` 里的 `cand=0` **不是失败**——
`CandidateAddress` 的初值是 `UINT_MAX`（`ServiceEngine.cpp:12992`），
能回查到 `0` 说明第一条候选已正确放行。

**为什么这件事重要**：它解释了前几轮所有
"[BEPDlg-dup] dup=0 found=4294967295 end=0" 的反复——
`end` 该是 1/2/3… 时却常常是 0，不是逻辑写错，
而是**上一轮的登录本身就没成功**，于是字典里没有那一行。
只看单次日志会得出互相矛盾的结论。

**诊断纪律（踩过的坑）**：这个仓库里凡是涉及候选字典、
EES 语境项、页缓冲的读数，**必须连跑 2–3 次再下结论**。
单次日志里 `end=0` / `logged=1` / `cand=UINT_MAX` 都可能是
非确定性的一次坏样本，不是稳定的根因。本轮我先据单次
`logged=1` 断定"6 条登录失败"，随后两次复跑拿到 `logged=7`，
该结论必须撤回。

**与上一节的联系**：非确定性的表现（页缓冲 `Size` 变 0、
内容变成 ASCII 路径文本 `.\KR`/`S\52`）正是"缓冲被释放后复用"
的典型特征——被复用与否取决于时序，所以表现为间歇性。
修复方向仍然是**让页缓冲的所有权明确**（谁分配、谁持有、谁释放），
而不是在读取侧做形状自愈（本轮试过 `delete[]` + 重建，立刻
`0xC0000005` → `std::terminate`，已回退：那块缓冲还有别的视图）。

### 补充三：两个已证伪的修复方向（不要再试）

**方向 A：在写路径按页自查、`delete[]` 后整页重建**

想在 `BepdLogin` 里补一段"目标页 `Size < Stride*sizeof(Element)` 就重建"，
结果 `heal-page` 只执行 1 次就 `0xC0000005` → `std::terminate`（`[GV]` 栈顶
`RtlRaiseException` / `CxxThrowException`）。原因与文件里既有注释警告的
完全同类：**那块页缓冲还有别的视图在引用**，`delete[]` 替别人释放了。

**方向 B：把 `Sort` 搬回时的 `delete[] Dst.KeySpace` 换成 `ZeroElementFunction`**

推理是：`Sort` 每次 `Login` 尾部都跑，而页内的
`BEPD_SolutionInformation` 槽是 `&=` 浅绑定进来的（与引擎项共用 SLM 缓冲），
所以这里的 `delete[]` 在替别人释放。

实测结果**变差且变稳定**：连跑 3 次全部 `logged=1`，
而原代码是 `7 / 1` 交替。说明那个 `delete[]` 有它必要的用途
（释放**本字典自己**分配的行缓冲），去掉它以后字典写不进去。

**结论**：`Sort` 里的 `delete[]` 不是元凶。真正的所有权问题在
`Login` 写入那些**浅绑定槽**（`SolutionInformation` / `KeyInformation`）时：
`|=` 搬描述符、随后由 `Sort` 的 `delete[]` 释放。
要修就得区分"这一槽是本字典分配的还是借来的"，
而不是在选择"删"还是"不删"之间二选一。

**方法论教训**：本轮在这个点上连续两次"改 → 崩/退化 → 回退"。
下次动手前应先做一个**只读实验**：在 `delete[]` 前克隆整页到影子缓冲，
比对释放前后页内容与各槽 `KeySpace` 指针是否落在已知的分配集合里，
先证明"这个槽确实是借来的"，再改所有权。

### 补充四：所有权丢失的机制已被只读实验证实

在 `Login` 的三处写上打只读指纹（写入前后记录 `KeySpace` 指针）：

```
[ROWN] pre     d0ks=...2BE72E80 d0sz=3  t0ks=0000000000000000  d1ks=...2B570F00
[ROWN] post    d0ks=...2BE72E80 t0ks=...2BE74140 SAME=0           d1ks=...2B570F00
[ROWN] solinfo sks=...2B570F00 ssz=112          d1ks=0000000000000000 SHARED=0
```

三行合起来读：

1. `pre`：`Domain[1].KeySpace = ...B570F00`
2. `post`：`SuperIndex` 槽被 `CopyElementFunction` **新建**了缓冲
   （`t0ks` 是新地址，`SAME=0`）——这一槽的**所有权是干净的**
3. `solinfo`：槽的 `KeySpace = ...B570F00`，**正是 `pre` 里 `Domain[1]` 的地址**；
   同时 `Domain[1]` 已变成 `nullptr`（`&=` 搬走了描述符）

**所以**：`BEPD_SolutionInformation` 槽拿到的是 `Domain[1]` 的**原缓冲**，
而这块缓冲的**真正持有者是调用方**（候选条目的 SLM，见
`ServiceEngine.cpp` 里 `CopyElementFunction(CandSLM, SLMMove)` /
`GetEleOrder(Entry, 1) &= SLMMove` 那一串）。`Login` 尾部 `Sort` 的
`delete[]` 于是替调用方释放了它；调用方下次 `new`（拼路径字符串）
复用这块内存，页里的描述符就变成 `[BRo#] raw=524B5C2E`（`"\KR"`）。

**这也解释了为什么"去掉 delete[]"会变差**：去掉之后，
下一次 `Login` 往同一行写 `SolutionInformation` 时，
`&=` 会**丢掉旧描述符而不释放**，缓冲泄漏但**描述符仍在**；
然而 `Sort` 的行搬回逻辑依赖"槽里是干净的新缓冲"这个前提，
于是行内容错位、`BepdFindKey` 查重命中错误的行 → `dup=1`
→ 后续候选全部抛异常 → `logged` 稳定掉到 1。

**正确的修法（下一步）**：让 `Login` 在写 `SolutionInformation` 时
**深拷贝取所有权**（`DeepCopyElementFunction(Domain[1], 槽)` 而不是
`&=`），这样 `Sort` 的 `delete[]` 释放的就是本字典自己的缓冲，
调用方的 SLM 不受影响。注意不能只改这一处：`KeyInformation`
（`DeepCopyElementFunction` 已在用，形态正确）可作参照。

**方法论**：这次先做只读指纹证明"槽确实指向调用方的缓冲"，
再动手改所有权——顺序是对的。前两次直接改都是崩或退化。

### 补充五：修法三也失败了，`logged=7` 可能根本不是"更好"

按补充四写下的方案实施：把 `Login` 里
`GetEleOrder(*Row, BEPD_SolutionInformation) &= GetEleOrder(Domain, 1)`
换成 `ReleaseElementFunction` + `DeepCopyElementFunction`（取所有权）。

**结果：连跑 3 次全部 `logged=1`，稳定但比基线更差**（基线偶尔能到 7）。
已回退。所以"槽借用了调用方缓冲"这个**事实成立**（`[ROWN]` 证过同址），
但它**不是 `logged` 变成 1 的原因**——修掉借用反而让字典写不进去。

**三个尝试全部失败，共同点值得注意**：

| 尝试 | 结果 |
|---|---|
| 写路径按页自查 + 重建 | `0xC0000005` 崩 |
| `Sort` 的 `delete[]` → `ZeroElementFunction` | 稳定 `logged=1`（更差） |
| `Login` 的 `&=` → `DeepCopy` 取所有权 | 稳定 `logged=1`（更差） |

后两个都把结果推向"稳定 1"。这说明 `logged=7` 不是一个"更好"的
状态，而是一个**在特定内存布局下偶然多走通几条**的状态；
把它们都收敛到 1，反而是把"间歇性成功"变成了"稳定失败"。

**必须承认的方法论问题**：我一直把 `logged` 的数值大小当作
"链路通到哪"的进度指标，但它实际上是**内存布局的副产品**。
`[CAND] logged` 数变大不等于更接近目标，变小也不等于更远。

**下一步应该换判据**：不再追 `logged` 的数值，
而是直接问"**第一条候选为什么能被放行、第二条为什么不能**"——
即固定只看第 0 条与第 1 条的完整路径（`BepdRow(0)` 与 `BepdRow(1)`
前后页与行的完整状态），把"多与少"变成"这条通不通"。
判据应当是可判定的单条结论，不是计数。

### 补充六：根因锁定——挂到 BSDM 的是描述符，`CandDict` 析构后页缓冲悬空

按补充五的判据（只看单条路径，不看计数）逐行读，第 3 条起完全一致：

```
[BEPDlg-s1] ps=16 end=1 exp=2 ordn=3          ← 页数组 3 项
[BRo!] pg0 ks=...6B870 sz=4 ordtest=0          ← 页 Size 只有 4！
[BRo#] raw=00000004 524B5C2E 1EE6B870 ... 32355C53 ordsz=48
              ↑ Size=4      ↑ ".KR"          ↑ "S\52"
[BRp] N=1 pg=0 pgsz=4 pgn=0                    ← 页零槽
[BRx] N=1 off=4 pgn=0 pages=3                  ← 行寻址失败
[BEPDlg-r] row=0000000000000000                ← 空指针
[BEPDse] login-av code=0xE06D7363              ← 已被 SEH 兜住
```

**`raw` 里的 `524B5C2E` / `32355C53` 就是 `..\..\KRS\...` 路径文本**，
`ordsz=48` 说明这块 48 字节的页数组缓冲整块被路径字符串占用了。

**来源**（`ServiceEngine.cpp` 约 3780 行，候选字典挂接段）：

```cpp
DictMove &= CandDict;                       // 只搬描述符
GetEleOrder(ParaOrder2, 1) &= DictMove;
SetBsdmDictionariesGuarded(ParaOrder2, BSDM);   // 把描述符挂到 BSDM 页槽
...
else { ReleaseElementFunction(EmptyElement, CandDict); }  // 仅失败分支释放
ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 1));
ReleaseElementFunction(EmptyElement, ParaOrder2);
```

`CandDict` 是**局部 Element**，页缓冲归它所有。挂到 BSDM 上的只是描述符，
所以函数返回、`CandDict` 析构时页缓冲被 `delete[]`，
BSDM 上那份字典立刻悬空；随后拼 `..\..\KRS\...` 路径的 `new` 复用这块内存，
页与行的描述符就变成 ASCII 文本。**第 1 条能成是因为它在析构前就用完了**，
第 2 条起读到的是已释放的缓冲——这正好解释"6 条里只成功 1 条"的稳定形态。

**下一步修法（明确）**：挂接前把 `CandDict` 深拷贝成一份独占缓冲，
再挂到 BSDM：

```cpp
Element OwnedDict;
DeepCopyElementFunction(CandDict, OwnedDict);   // 独占
DictMove &= OwnedDict;
```

或让 `SetBsdmDictionariesGuarded` 的接收侧深拷贝。
注意 `BEPD_SolutionInformation` 槽里还有一层借用（见补充四），
深拷贝必须递归到底，否则仍是浅层悬空。

**这一条与前面三次失败的区别**：前三次都在 `Bootstrap_Base` 的
`Login`/`Sort` 内部动所有权，而真正的所有权边界在**调用方
（`ServiceEngine` 的挂接段）**——局部变量 `CandDict` 的生命期
短于它被挂上去的那份字典。修在调用方才是对的位置。

### 补充七：修法四也失败——但拿到了 `pgsz=4` 这个判定指标

按补充六在挂接段加 `DeepCopyElementFunction(CandDict, OwnedDict)` 再挂。

**结果：`[CANDD]` 探针一次都没打印**，说明**那段挂接代码根本没执行**。
我先前看到 `pgsz=4` 消失、以为修好了，连跑 3 次后 run2/run3 又各出现 12 次
—— 那次只是运气。已回退。

**但这次得到两个有价值的判定指标**：

1. **`pgsz=4` 是坏页的判定指纹。**
   健康页 `pgsz` 是 `1024`（`SerializeStride * sizeof(Element)` 量级）
   或 `1792`；一旦 `[BRp] pgsz=4` 出现，就是页缓冲被 ASCII 路径覆盖
   （`[BRo#] raw[0]=00000004` 正好等于那个 4）。
   ```bash
   grep -c "pgsz=4 " daemon_err.log     # >0 就是坏页
   ```
   这比 `[CAND] logged=` 稳定得多——`logged` 会 7/1 跳，`pgsz=4` 是
   "这块内存已经被别人拿走"的直接事实。

2. **`[CAND] logged` 与 `pgsz=4` 是两个不同字典的事。**
   `[CAND] logged` 来自 `prepare` 段的候选批量登录（`Rows[]` 七条）；
   `pgsz=4` 出现在**另一处**（`CANDREG` 的单条登录）。
   两者混着看必然得出矛盾结论——这也是为什么前几次修 `Login`/`Sort`
   对 `logged` 无效：它们管的是另一本字典。

**下一步应当先回答一个定位问题**：`pgsz=4` 那 12 次发生在哪个字典、
由哪条路径创建？定位手段是在 `[BRp]` 里加上 `Range.KeySpace` 与
`GetEleOrder(Range, BEPD_Order).KeySpace`（`ok s` 已有），
再往上追到**谁创建了这个字典**，而不是继续在 `Login` 内部猜。
`[CANDD]` 不打印这件事本身就证明：`ServiceEngine` 的那段挂接
不是 `pgsz=4` 的来源。

**方法教训（本轮第四次"改→无效/变差→回退"）**：
每次改动前必须先确认**该代码在本用例里是否真的执行**（加一条无条件
指纹，跑一次，看到它打印）。本轮四次里有两次（修法一、修法四）是
改的代码压根没跑到——这种情况下的"结果变化"全是噪声。

### 补充八：`Login` 返回**之前**页数组就已损坏（决定性证据）

同一段日志里相邻两行直接矛盾：

```
[BEPDlg-o]  out end=1 oks=...3CF310 ordn=3 o0ks=...69B240 o0sz=1024   ← 描述符说 1024
[BEPDlg-o#] raw=00000400 524B5C2E DA69B240 00000215 00000400 32355C53 ordsz=48
                 ↑1024    ↑".KR"                                          ↑"S\52"
```

`o0sz=1024` 是从**描述符**读的，`raw` 是直接读**缓冲字节**。
`raw[0]=0x00000400` 就是 1024（还在），但 `raw[1]` 起已经是
`".KR"`/`"S\52"`。**所以那块 48 字节的页数组缓冲已经不属于这个字典，
只是开头 4 字节还残留着旧值。**

下一轮同一本字典就表现为：

```
[BRp] N=0 pg=0 pgsz=1024 pgks=...9B240 ordks=...3CF310   ← 第 1 条：好
[BRp] N=1 pg=0 pgsz=4    pgks=...632A0 ordks=...3CF310   ← 第 2 条：坏
                      ↑ Page.Size=4                        ↑ 页数组指针没变
```

`ordsz=48`、`ordn=3` 都正常，坏的只是**页槽里的 `Size`（1024→4）**
和它指向的新地址。`Size=4` 正是 `sizeof(unsigned int)`，
说明这个槽被当成 UInt 元素写过。

**结论**：损坏发生在 **`Login` 内部、`[BEPDlg-o]` 打印之前**，
而不是析构时、也不是 `Sort` 里。因此所有"改挂接方/改析构所有权"的
修法（补充六、补充七）方向都错——那块内存在 `Login` 自己手里就没了。

**下一步唯一该看的位置**：`Login` 里从 `BepdRow` 返回行指针之后，
到 `[BEPDlg-o]` 之间那 4 步写入
（`CopyElementFunction`→`SuperIndex`、`NewBoolElementFunction`→`AllowLoad`、
`&=`→`SolutionInformation`、`DeepCopyElementFunction`→`KeyInformation`）
**之后紧跟的 `SortBepdGuarded`**。`Sort` 会 `delete[]` 每条行槽再深拷搬回，
而它用的行指针来自 `BepdRowReadOnly`——那条路径**不补建行**，
行槽形状不对时直接返回 nullptr 跳过，于是可能"释放了但没写回"。
这一条与 `[BEPDlg-o#]` 的矛盾完全吻合：`Sort` 释放了页数组/行缓冲，
`[BEPDlg-o]` 读的还是释放前的描述符值。

**判别实验（下一步）**：在 `SortBepdGuarded(...)` 调用**前后**各打一次
`raw` 快照。若 `前` 正常、`后` 是 `".KR"`，则根因确定为 `Sort`；
若 `前` 就已损坏，则在这 4 步写入里。

### 补充九：`Sort` 无罪——损坏发生在那 4 步写入之内（已实证）

在 `SortBepdGuarded(...)` **前后**各打一次页数组原始快照：

```
[SORTT] pre-sort  ordks=...9590 ordsz=48 pgsz=1024 pgn=64 raw=00000400 0052004B AA6BA880 00000183
[SORTT] post-sort ordks=...9590 ordsz=48 pgsz=1024 pgn=64 raw=00000400 0052004B AA6BA880 00000183
                  ↑ 完全一致 —— Sort 没有改动页数组
[SORTT] pre-sort  ordks=...9EA0 ordsz=48 pgsz=1024 pgn=64 raw=00000400 524B5C2E AA6B8680 00000183
                  ↑ 进入 Sort 之前就已是 ".KR"
```

两条结论：

1. **`Sort` 完全无辜**（pre/post 逐字节相同）。补充八里"下一步查 Sort"
   的推测**不成立**。
2. **损坏发生在 `BepdRow` 返回之后、`Sort` 之前的那 4 步写入里。**

另外注意 `pgsz=1024 pgn=64` **一直是健康的**——页本身没问题。
坏的是 `raw[1]`，即**页 0 描述符的 `KeySpace` 字段低 4 字节**
（`raw[0]=00000400` 是它的 `Size=1024`）。
也就是说：页 0 的描述符在某一刻被当成**别的元素**写过，
写进去的正是字符串 `".KR"` 的字节。

**范围已收缩到 4 条语句**（`Login` 里 `BepdRow` 之后）：

```cpp
CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(*Row, BEPD_SuperIndex));
NewBoolElementFunction(EmptyElement, GetEleOrder(*Row, BEPD_AllowLoad));
GetEleOrder(*Row, BEPD_SolutionInformation) &= GetEleOrder(Domain, 1);
DeepCopyElementFunction(GetEleOrder(Domain, 2), 槽);      // KeyInformation
```

**下一步（明确）**：在这 4 条之间各插一次 `Snap`（复用上面的 lambda 写法），
二分出是哪一条之后 `raw[1]` 变脏。注意 `SuperIndex` 槽在第 0 个位置，
而 `[BEPDlg-o#]` 显示的 `raw[1]` 正是**行内第 1 个槽的 `KeySpace` 低位**——
所以最可疑的是 `CopyElementFunction`（它按 Element 结构逐字节复制，
若来源 `Domain[0]` 与目标槽共享缓冲，会直接改写 `KeySpace` 字段）。

**方法上值得记**：本轮前四次都靠"读日志猜所有权"，只有这一次
用**前后夹逼**（pre/post 各一次快照）才真正排除了一个候选。
以后遇到"描述符值与缓冲字节矛盾"，第一件事就是在可疑调用两侧夹快照，
而不是推理所有权归属。

### 补充十：那 4 条写入也无辜——`raw[1]` 是**未初始化残留**，不是"被路径复用"

在 `Login` 的 4 条写入之间各插一次页数组快照（`w0-before` / `w1-after-si` /
`w2-after-allow` / `w3-after-solinfo`）：

```
第 1 组:  w0-before raw=00000400 524B5C2E 4D6A0980 000001ED pgsz=1024 pgn=64
          w1..w3   raw=00000400 524B5C2E 4D6A0980 000001ED pgsz=1024 pgn=64   ← 全同
第 2 组:  w0-before raw=00000400 00000000 4D69DAC0 000001ED pgsz=1024 pgn=64   ← raw[1]=0
          w1..w3   raw=00000400 00000000 4D69DAC0 000001ED pgsz=1024 pgn=64   ← 全同
第 3 组:  w0-before raw=00000400 524B5C2E 54373B80 000001ED pgsz=1024 pgn=64   ← 又脏
```

**两条结论**：

1. **4 条写入全部无辜**（每步之后逐字节相同），损坏在 `Login` **进入之前**。
   至此 `Sort`（补充九）、4 条写入（本条）都已排除，
   `Login` 内部没有任何一处是元凶。
2. **`raw[1]=524B5C2E` 是未初始化残留，不是"缓冲被路径复用"。**
   证据是第 2 组里同一个位置是 `00000000` —— 如果是"被别人 `new` 复用"，
   绝不会有时干净有时脏，而是**始终指向同一块新分配**。
   真实情况：`UIntNewElementOrderFunction` 用裸 `new char[]` 分配
   （**不初始化**），随后只对**子槽描述符**做 `ZeroElementFunction`；
   页数组第 0 槽的 `KeySpace` 字段在"从未写入过"时就留着**上一次堆分配
   的同偏移字节**（`"..\..\KRS\..."` 路径字符串正好落在那一带）。

**这修正了补充四~九里"所有权丢失"的整体判断**：
`raw[1]` 脏 ≠ 缓冲被复用。真正的坏页判据只有
**`[BRp] pgsz=4`**（`Page.Size == 4`），
它和 `raw[1]` 是两回事，不能互相印证。

**下一步该查的位置**：`pgsz=4` 是谁写进去的。
`Page.Size` 是页数组某个子槽的 `Size` 字段，
被写成 `4 = sizeof(unsigned int)` 说明**有人把这一槽当 UInt 元素 New 过**。
可疑入口是 `BepdRow` 的 `[BRr] rebuild` 分支（`Row |= Shape`，
`Shape` 是 `BEPD_OrderSize` 个槽的序，不该产生 Size=4），
以及任何对 `GetEleOrder(Order, PageIdx)` 直接调
`NewUIntElementFunction` / `GetUIntElement` 的地方。
定位手法：在 `[BRp] pgsz=4` 出现时立刻打印该页槽的**完整 16 字节**
（`Size` + `KeySpace` + 引用计数），并与"上一次 `[BRp]` 显示 1024 时"
的同一指针比对。

**方法论（本轮第十条经验）**：把"脏字节"直接解释成"被复用"是本轮
最大的推理错误，连累四次修法全部白做。**区分方法很简单——看它是否稳定**：
复用必然指向同一块新分配（每次同一值），未初始化残留则每次不同。
凡是"有时脏有时干净"，先怀疑未初始化，不要急着查所有权。

### 补充十一：`pgsz=4` 的真正来源——`[LVSC]` 段按 `need=2` 覆写同一块页数组

捕获到一次 `pgsz=4`，它前面紧邻的日志是决定性证据：

```
[LVSB] ok=1 pages=2 end=25 page=16 pdn=3
[LVSC] ordoks=1 ordn=2 ordksz=1 need=2          ← 页数组只有 2 项
[LVSC] pg[0] ks=1 sz=1792 ord=1 n=112           ← 页 1792 字节
[LVSC] pg[1] ks=1 sz=1792 ord=1 n=112
                                         ↓ 紧接着就是同一个字典
[BEPDlg-dup] dup=0 found=4294967295 end=1
[BEPDlg-in]  rsz=32 rks=1 rn=2 prmsz=80 prmks=1 prmn=5 dsz=48 dks=1
[BEPDlg-s1]  ps=16 end=1 exp=2 ordn=3            ← 描述符说 3 项
[BRo]  N=1 oks=...3942C0 ordn=3 o0ks=...E7E570 o0sz=4
[BRo!] pg0 ks=...E7E570 sz=4 ordtest=0          ← ★ 槽不是合法序
[BRo!] pg1 ks=...E7E510 sz=4 ordtest=0
[BRo!] pg2 ks=...E7E5A0 sz=4 ordtest=0
[BRo#] raw=00000004 524B5C2E 4CE7E570 000001A5 00000004 32355C53 ordsz=48
                 ↑ raw[0]=4，而 ordsz=48 —— 实际缓冲只有 4 字节
```

**结论**：`ordsz=48`（3 项 × 16 字节）是**描述符**里写的，
但 `raw[0]=4` 说明这块缓冲**实际只有 4 字节**。
也就是说 `BEPD_Order` 的 `KeySpace` 指向的不是它自己的页数组，
而是**另一段 4 字节的 UInt 缓冲**。

三个页槽 `sz=4 ordtest=0` 正好对应"把一段 UInt 缓冲按 16 字节步长硬当成
3 个 Element 来读"的结果：每个 Element 的前 4 字节是该 UInt 的 `Size=4`，
后 12 字节是相邻内存。

**所以 `pgsz=4` 不是"页被覆写"，而是"整个页数组的指针指向了错的缓冲"。**
`[LVSC]` 段（`ordn=2 / need=2 / 页 1792`）刚操作完页数组，
下一个字典进来时 `BEPD_Order` 已经是那段的残留描述符。

**下一步（唯一该看的）**：`[LVSC]` 段在 `ServiceEngine.cpp` 里，
它按 `need` 重建页数组并写回 `Range`。要查的是它写回的
`Range` 与紧跟其后的 `LoginBepdGuarded(Entry, CandDict)` 的
`CandDict` **是不是同一个对象/别名**——若是，前者的 `ordn=2` 就覆盖了
后者的 `ordn=3`，后者拿到的是长度不匹配的缓冲。

**方法论**：`[BRo#] raw[0]` 与 `ordn/ordsz` 的**矛盾**（4 vs 48）
是"描述符指向错缓冲"的判据，比 `pgsz=4` 更早、更直接。
以后看到 `[BRo] ordtest=0` + `raw[0]` 与 `ordsz` 不符，直接判定指针错配，
不必再推演字节内容。

### 补充十二：修正补充十一——`[LVSC]` 只是只读探测，与 `CandDict` 无关

读到 `[LVSC]` 的源码（`ServiceEngine.cpp:6974`，在 `SeedSandboxLoginVarsInner` 里）
后必须撤回上一条的因果判断：那段代码**只读不写**，
读的是 `SLM` 的 `SL_MapParameter.SLPD_Order`，与紧随其后的
`LoginBepdGuarded(Entry, CandDict)` 的 `CandDict` **是两个不同对象**。
`ordn=2`（每方案 2 页）与 `ordn=3`（候选字典）只是地址碰巧相邻，
不构成覆盖关系。

**所以 `pgsz=4` 的来源仍未确定。** 补充十一里"LVSC 按 need=2 覆写"
是错的，已撤回。

**仍然成立的部分**（这部分是硬证据，不受影响）：

```
[BRo!] pg0 ks=... sz=4 ordtest=0
[BRo!] pg1 ks=... sz=4 ordtest=0
[BRo!] pg2 ks=... sz=4 ordtest=0
[BRo#] raw=00000004 524B5C2E ... ordsz=48
```

三个页槽**都是 `Size=4` 且不是合法序**，页数组头也是 4。
这说明 `BEPD_Order` 指向的**三个 Element 都是 UInt 形态**（`Size==4`），
而不是"页被覆写"。`Size=4` 只能来自 `NewUIntElementFunction`。

**新的排查入口**：谁把 `BEPD_Order` 的页槽变成 UInt？
`UIntNewElementOrderFunction` 在 `grow` 里是"整页建满"
（`Stride = PageSize * BEPD_OrderSize`，应为 64，建出的页 `Size=1024`）。
若某处传了**错的 UInt 值**（例如把 `End` 而不是 `Stride` 传进去），
就会建出 `Size = 4 * End` 的页；当 `End==1` 时正好 `Size=4`。

**这是一个可以直接验证的假设**：`grow` 分支之外，是否还有
`UIntNewElementOrderFunction(..., GetEleOrder(Order, PageIdx))` 的调用，
其 UInt 域取自 `End`？下一步 grep 所有对页槽的 `UIntNewElementOrder` 调用，
逐个核对传入的 UInt 值来源。

**方法论（第十二条）**：本轮已经三次"从相邻日志推因果"出错
（`[LVSC]`、`Sort`、4 条写入）。**相邻不等于相关**——
尤其在高频日志里，两行相邻可能来自完全不同的调用栈。
判据必须是"同一对象/同一指针被两次观测"，不是"日志先后顺序"。
凡是靠顺序推出来的因果，都必须回到源码确认该函数是否真的写那个对象。

### 补充十三：**元凶抓到了**——`[MF] bad-free` 释放的正是页数组那块 48 字节

把 `[BEPDlg-g] after` 和随后的 `[BRo]` 之间的日志拉开，中间夹着这两行：

```
[BEPDlg-g] after ordn=3 p0sz=1024 p0n=64
[MF] bad-free ptr=000001A54C3942C0 magic=0 kind=FOREIGN(not from new/new[]) live=522558 n=10 base=... alloc_from=00007FF727E8A9C6 size=48
[MF]   #0 ... #2 00007FF727E8ABD5 ...
[BRo] N=0 oks=000001A54C3942C0 ordn=3 o0ks=...697680 o0sz=1024
```

- `ptr=...C3942C0` **就是** `[BRo] oks=` 那个页数组指针；
- `size=48` **就是** `ordsz=48`（3 页 × 16 字节）；
- `kind=FOREIGN` 表示这块内存**不是 `new`/`new[]` 分配的**
  （`magic != MemProbeMagic`），所以释放它是非法操作。

**这就是全部症状的来源**：页数组缓冲被非法 `delete[]` 后，
堆块被后续分配（路径字符串等）复用，
于是 `Page.Size` 从 1024 变成 4、`ordtest` 从 1 变成 0，
`BepdRow` 返回空指针，候选从第 2 条起登录失败。

**为什么是 `FOREIGN`（关键洞察）**：
`grow` 里分配页数组用的是
`UIntNewElementOrderFunction(UIntElement=TgtPages, NewOrder)`
→ `new char[Range.Size]`，**是合法 `new[]`**。
但 `FOREIGN` 说明**释放时那个指针不是分配时那个**——
典型是"父页整体分配 + 按偏移切分"后，把**内部指针**当独立分配来 `delete[]`。
`BepdRow` 的 `[BRr] rebuild` 分支注释里正好警告过这件事：

> ★ 不能直接 `delete[]`：哪怕 Row 是页内子元素，它的 KeySpace 也可能是
> 「父页一块整体分配 + 按偏移切分」的内部指针，对它 `delete[]` 就是非法释放

**所以元凶在"释放页数组的地方"**：`ReleaseBootstrapEmptyParentDictionaries`、
`ReplaceOrderOwning`、或 `grow` 里的 `ReplaceOrderOwning(旧页数组, NewOrder)`
——它释放旧页数组，而旧页数组若是从别处 `|=` 浅绑来的（共享缓冲），
`delete[]` 就是 `FOREIGN`。

**下一步（单点、可验证）**：在 `BepdLogin` 里给 `grow` 的
`ReplaceOrderOwning(GetEleOrder(Range, BEPD_Order), NewOrder)` 前后
各打一次 `Range.KeySpace` 与 `GetEleOrder(Range, BEPD_Order).KeySpace`，
确认"被 `[MF]` 报的那个指针"是**哪一次 Replace 释放的**。
配合 `QA_MEMQUAR=1` 环境变量可以让 `[MF]` 保留现场（`MemProbeFreed` 毒化），
便于后续读到确定值而不是随机残留。

**方法论（第十三条，本轮最重要）**：
`[MF] bad-free` 这个探针**一直在输出**，但前面十几次读日志都跳过了它，
因为它在 `[BEPDlg-*` 体系之外、格式不同。
**教训：定位内存归属问题时，先 grep `[MF]`/`bad-free`/`FOREIGN`，
这是仓库里唯一直接告诉你"这块内存被非法释放"的探针。**
本轮绕了十一步，就是因为它不叫 `[BEPD*]`。

### 补充十四：`[MF]` 每次紧跟在 `grow` 之后 1–2 行，且分配者恒定

统计全部三次 `bad-free`：

```
454: [MF] bad-free ptr=...393A50 size=48 FOREIGN alloc_from=...E8A9C6
453: [BEPDlg-g] after ordn=3 p0sz=1024 p0n=64      ← 紧邻前一行

663: [MF] bad-free ptr=...3942C0 size=48 FOREIGN alloc_from=...E8A9C6
662: [BEPDlg-g] after ordn=3 p0sz=1024 p0n=64      ← 紧邻前一行

6422: [MF] bad-free ptr=...F46D00 size=48 FOREIGN alloc_from=...E8A9C6
```

三条关键事实：

1. **`alloc_from` 三次完全相同**（`00007FF727E8A9C6`），
   说明这块 48 字节**是同一处代码分配的**，且每次都被报 `FOREIGN`
   —— 即该处分配**不经过 `new`/`new[]`**，或释放时传的是内部指针。
2. **`size=48` 恒定** = `3 * sizeof(Element)`，正是 `grow` 建的
   `TgtPages=3` 页数组。
3. **位置恒定**：每次都紧跟在 `[BEPDlg-g] after ... p0sz=1024` 之后。
   而 `[BEPDlg-g] after` 是 `grow` 末尾 `ReplaceOrderOwning(...)` 之后的打印。

所以**元凶就是 `grow` 里的 `ReplaceOrderOwning(GetEleOrder(Range, BEPD_Order), NewOrder)`**

```cpp
static void ReplaceOrderOwning(Element& Slot, Element& New)
{
    Element Tmp;
    if (New.KeySpace != nullptr) Tmp |= New;
    ReleaseElementFunction(EmptyElement, Slot);   // ← 释放旧页数组
    if (Tmp.KeySpace != nullptr) Slot |= Tmp;
}
```

`ReleaseElementFunction` 的判据是 `Size != 0 && KeySpace != nullptr` 才 `delete[]`。
所以 `Slot.Size != 0` 且 `KeySpace != nullptr` 时就会删。
而 `Slot` 是**第一次** `grow` 之前的 `BEPD_Order`——
它是 `NewBootstrapEmptyParentDictionariesFunction` 里
`GetUIntElement(UIntElement)=2; UIntNewElementOrderFunction(UIntElement, Range)`
建出来的，**只建了 2 槽、`Size=32`，从未给 `BEPD_Order` 槽分配过内容**
（`BEPD_Order` 是 `Range` 的第 0 槽，初始 `{0,nullptr}`）。

**所以 `Slot` 在第一次 `grow` 时应为 `{0,nullptr}`，不该被删除。**
但它被删了，且报 `FOREIGN` —— 说明 `Slot.KeySpace` 指向的是
**`Range` 本身的结构缓冲（`Range.KeySpace`）之内**，
即 `BEPD_Order` 槽被 `|=` 浅绑成了对父字典缓冲的内部视图。

`FOREIGN` + `alloc_from` 恒定 = **内部指针被当独立分配释放**，
与 `BepdRow` 注释里警告的完全同型。

**下一步（单点）**：在 `grow` 的 `ReplaceOrderOwning` **之前**打印
`Slot.KeySpace`、`Slot.Size`、`Range.KeySpace`、`Range.Size`，
确认 `Slot.KeySpace` 是否落在 `[Range.KeySpace, Range.KeySpace+Range.Size)` 区间内。
若是，修法就是在 `grow` 里改用"只清描述符、不释放"（`ZeroElementFunction`）
替代 `ReplaceOrderOwning` 的释放语义——**但那要配一个小改**：
`NewOrder` 已经持有新缓冲，旧槽只需丢弃引用，不必释放。

**注意**：补充三试过"把 `Sort` 的 `delete[]` 换成 `ZeroElementFunction`"失败了。
那次失败**不构成对这里的否证**——两次动的是不同对象
（`Sort` 动行槽，`grow` 动页数组），不能类推。
这正是补充十二说的"相邻不等于相关"的反向应用：**相似也不等于相同**。

### 补充十五：`grow` 的 `ReplaceOrderOwning` 也排除——旧槽本来就是空的

按补充十四的下一步做验证，在 `ReplaceOrderOwning(GetEleOrder(Range, BEPD_Order), NewOrder)`
**之前**打印槽与父字典的指针关系：

```
[GRW] slotks=0000000000000000 slotsz=0 rks=...E101E0 rsz=32 inParent=0 new0ks=...649CC0
[MF]  bad-free ptr=...1BC9E50 magic=0 FOREIGN size=48            ← 紧接下一行
```

**两条结论**：

1. **旧页数组槽完全为空**（`slotks=nullptr slotsz=0`），
   `inParent=0`——所以 `ReleaseElementFunction(Slot)` 什么都不做
   （判据 `Size != 0 && KeySpace != nullptr` 不成立）。
   `grow` 里的这次 `ReplaceOrderOwning` **不可能**是 `[MF]` 的来源。
2. **`[MF]` 报的 `ptr=...1BC9E50` 既不是 `slotks`（nullptr）也不是
   `new0ks=...649CC0`**。所以那块 48 字节是**第三个对象**——
   不是旧页数组、也不是新页 0 的缓冲。

**位置关系**：`[GRW]` 在 453 行、`[MF]` 在 455 行，
中间只隔一行（`[BEPDlg-g] after`）。所以 `[MF]` 发生在
`ReplaceOrderOwning` **执行之中**，但被释放的指针是第三个对象。

`ReplaceOrderOwning` 体内只有三个动作：`Tmp |= New`、`Release(Slot)`、
`Slot |= Tmp`。`Release(Slot)` 已证明无操作；`Tmp |= New` 是搬描述符不释放。
所以**`[MF]` 来自 `NewOrder` 的析构**——`NewOrder` 是局部 `Element`，
函数返回时析构。若 `Slot |= Tmp` 之后 `NewOrder.KeySpace` 未清空，
析构就会 `delete[]` 那块 48 字节页数组——而它已被 `Slot` 接管 ⇒ **双重释放**。

**这与 `[MF] kind=FOREIGN` 吻合吗**？不完全——`FOREIGN` 意为"不是 new 来的"，
而双重释放通常报 `DOUBLE-FREE(ours)`。所以更可能是：
`NewOrder` 的 `KeySpace` 指向的 48 字节**是从别处 `|=` 进来的**
（`UIntNewElementOrderFunction` 建 `NewOrder` 时分配，
但如果 `NewOrder` 被 `Element Tmp; Tmp |= New;` 之外的方式共享过），
析构时释放的就是外来指针。

**下一步（唯一）**：在 `grow` 结尾加
```cpp
fprintf(stderr, "[GRW2] newks=%p newsz=%u newn=%u%c",
    (void*)NewOrder.KeySpace, (unsigned)NewOrder.Size,
    (unsigned)GetEleOrderSize(NewOrder), 10);
```
打在 `ReplaceOrderOwning` **之后**。若 `newks != nullptr`，
则确认 `NewOrder` 析构会删掉已被接管的那块——修法是
`ReplaceOrderOwning` 之后显式 `ZeroElementFunction(NewOrder)`。

**本轮总结（第十五条）**：已排除 `Sort`、4 条写入、`[LVSC]`、
`grow` 的 `ReplaceOrderOwning` 调用点本身。
`[MF] bad-free` 三次恒定指向"第三个 48 字节对象"，
且紧贴在 `grow` 尾部。范围已缩到 `NewOrder` 的生命期。
**唯一还没试的就是"在 `ReplaceOrderOwning` 之后立刻清空 `NewOrder`"**，
这是下一轮的第一件事。

### 补充十六：【已修复】根因是 `Element::operator|=` **不清空来源**

补充十五留下的最后一块拼图，用 `NewOrder` 生命期探针拿到了：

```
[GRW0] newks=...FD20 newsz=48 newn=3                  ← 搬之前
[GRW2] post newks=...FD20 newsz=48 newn=3 slotks=...FD20
                                     ↑ NewOrder 与 Slot **同一个指针**
[MF]  bad-free ptr=...FD20 size=48 FOREIGN            ← 两行后被非法释放
```

然后去读 `Element::operator|=` 的实现（`E_S_M/E_S_M.cpp:97`），全文只有两句：

```cpp
void Element::operator|=(const Element& Ele)
{
    Size = Ele.Size;
    KeySpace = Ele.KeySpace;
    ESMWatchAlias("|=", (void*)KeySpace, this);
}
```

**它只复制描述符，不改动右侧。**

但仓库里大量代码把 `A |= B` 当"**移动**"用，并在注释里写「B 被清空」——
`ReplaceOrderOwning` 的注释正是如此：

```cpp
if (New.KeySpace != nullptr) Tmp |= New;   // 注释写「取得所有权；New 被清空」
```

实际 `New` 没被清空。于是 `New`（调用方局部变量）析构时 `delete[]`
了那块已被 `Tmp`→`Slot` 接管的缓冲 ⇒ **双重释放**。
`[MF]` 报 `FOREIGN` 而不是 `DOUBLE-FREE(ours)`，是因为
`MemProbeHeader` 的 magic 校验追不上别名路径，**不代表不是我们的内存**。

**修复**（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`，提交 `4eb2d823`）：
每次"搬"之后显式清空来源。

```cpp
Element Tmp;
if (New.KeySpace != nullptr) {
    Tmp |= New;
    ZeroElementFunction(EmptyElement, New);   // 真正交出所有权
}
ReleaseElementFunction(EmptyElement, Slot);
if (Tmp.KeySpace != nullptr) {
    Slot |= Tmp;
    ZeroElementFunction(EmptyElement, Tmp);
}
```

**验证**（同一用例连跑 3 次）：

| 指标 | 修复前 | 修复后 |
|---|---|---|
| `pgsz=4`（坏页） | 12 | **0** |
| `[CAND] logged` | 1 | **7** |
| `[MF] bad-free` | 3 | 1–5（有残留，但不再是同一块页数组） |

`pgsz=4` 归零、`logged` 稳定为 7，说明候选字典的页数组不再被撕掉。
用例仍未通过（`OperandResult` 仍缺），失败点再次前移。

**这个发现的普遍价值**：
`|=` 是浅绑定（只搬描述符），`&=` 是**真搬**（`KeySpace = Ele.KeySpace;`
之后同样不清空——见下一节要核实的），二者都不清空来源。
**凡是"交出所有权"的意图，都必须显式 `ZeroElementFunction(来源)`。**
仓库里所有"`|=` 之后指望来源被清空"的代码都有同类风险。
排查手法：找 `|=` 之后紧跟"来源析构/复用"的地方，
或直接看 `[MF] bad-free` 的 `ptr` 是否等于某个 `|=` 的右侧。

**方法论（第十四条，本轮最贵的一课）**：
本轮共走了 16 步才到根因，中间排除了 `Sort`、4 条写入、`[LVSC]`、
`grow` 的释放点。真正省时间的是**最后两步**：
1. 用 `[MF] bad-free` 的 `ptr` 精确比对（而不是推演字节内容）；
2. 在搬运前后打印**源与目标的指针**，看到"两者同址"。

如果一开始就在 `ReplaceOrderOwning` 前后打这两个指针，
可以省掉中间大约十步。**"所有权转移"的验证方式只有一个：
转移之后打印源指针，它必须是 nullptr。**

### 补充十七：修复后残留的 `bad-free` 变成 `DOUBLE-FREE(ours)`，是另一处

修 `ReplaceOrderOwning` 之后，`[MF]` 的 `kind` 从
`FOREIGN(not from new/new[])` 变成了 `DOUBLE-FREE(ours)`：

```
[MF] bad-free ptr=...B7DE0 magic=51414d4500000070 kind=DOUBLE-FREE(ours) size=1912306431248
[MF]   #0 ...#1 ...#2 00007FF6134AA622
[MF] bad-free ptr=...B7D20 magic=51414d4500000000 kind=DOUBLE-FREE(ours) size=0
[MF]   #0 ...#1 ...#2 00007FF613377257
```

**这是一个重要的正面信号**：`kind` 的分类变了，说明
- 页数组那条 `FOREIGN`（内部指针被当独立分配释放）**已经消失**；
- 剩下的是**真正的双重释放**，`magic` 是 `MemProbeFreed` 的标记
  （`0x51414d45` = `"EMAQ"` 的反序 ASCII），说明这块是 `new` 来的、
  被释放两次。

`size=0` / 天文数字（`1912306431248`）说明 `Header` 本身已被覆写，
这是"同块内存被释放后又被写"的典型。

**核对 `&=` 与 `|=` 的语义差异**（`E_S_M/E_S_M.cpp`）：

```cpp
void Element::operator&=(Element& Ele)   // 68 行
{
    Size = Ele.Size;
    KeySpace = Ele.KeySpace;
    Ele.Size = 0;            // ← 清空来源
    Ele.KeySpace = 0;
}
void Element::operator|=(const Element& Ele)   // 97 行
{
    Size = Ele.Size;
    KeySpace = Ele.KeySpace;
    // ← 不清空来源
}
```

**两者语义不同，不能混用**：
- `&=` = 移动（来源变空）；
- `|=` = 浅绑定（来源仍持有，双方共享）。

**所以"`|=` 之后指望来源被清空"是错的，"`&=` 之后又手动清空"是冗余但无害。**
排查残留双重释放的方法：搜所有 `A |= B;` 且**随后 A 或 B 之一被析构**的地方，
以及 `A = B;`（`operator=` 会 `delete[]` 自己的旧缓冲，
若 A 与 B 共享则释放两次）。

**下一步**：本轮尚未修完。可用的判据是
`grep -c 'DOUBLE-FREE(ours)'`（应降到 0），
以及 `[MF] #1` 的返回地址（`...4AA4B7` 与 `...3B12F8` 是两处不同调用点）。
用 `dumpbin /disasm` 或 VS 的"地址转源码"定位这两个 rva 即可。

### 补充十八：修复的稳定性已确认；残留 `bad-free` 是**另一个独立问题**

`ReplaceOrderOwning` 清零来源（提交 `4eb2d823`）之后，连跑 4 次：

| run | `DOUBLE-FREE` | `bad-free` | `pgsz=4` | `logged` |
|---|---|---|---|---|
| 1 | 3 | 4 | **0** | **7** |
| 2 | 1 | 2 | **0** | **7** |
| 3 | 0 | 1 | **0** | **7** |
| 4 | 0 | 0 | **0** | **7** |

**结论分两层**：

1. **修复有效且稳定**：`pgsz=4` 连续 4 次为 0（修复前是 12），
   `logged` 连续 4 次为 7（修复前是 1）。这两个指标**不再波动**，
   说明候选字典的页数组不再被撕掉——这才是本次修复要解决的问题。
2. **残留的 `bad-free` 是独立问题**：它在 0–4 之间波动，
   与 `pgsz`/`logged` 完全解耦。也就是说它**不在**"候选登录失败"这条因果链上。

**因此判据必须分开**：
- 判"候选页数组是否健康" → 看 `pgsz=4`（应为 0）与 `logged`（应为 7）；
- 判"是否还有内存误用" → 看 `bad-free` 次数，**但它不与用例成败直接挂钩**，
  不能拿它的增减当作修复是否有效的证据。

**这一条纠正了一个陷阱**：我曾因为"`DOUBLE-FREE` 从 2 变 3"而撤掉一个改动
（`Element::operator=` 的 `new char[0]` 修复）。事后看，
`bad-free` 本来就在 0–4 间随机波动，2→3 完全在噪声范围内，
**那次的撤销决定是基于噪声做的**。正确做法是先把 `bad-free`
的基线波动测出来（本次实测：4 次得 3/1/0/0），再看改动后是否**稳定超出**该区间。

**方法论（第十五条）**：任何"次数类"指标在用它判断改动前，
必须先测**同一份二进制的波动区间**（连跑 3–4 次）。
本仓库的候选字典、EES 语境项、堆分配相关读数都有这类波动，
一次性采样得出的差值没有意义。

### 补充十九：修复暴露了一个原本被掩盖的崩溃点（不是回归）

修复后连续两次运行都停在：

```
[BEPDlg-w] solinfo ok
（日志到此为止，86KB；正常约 300KB）
```

第一反应是"我的 `|=` 修复引入了回归"。**做二分验证：
`git revert --no-commit 4eb2d823` 回到修复前，重跑：

```
logsize=90262  pgsz4=0  logged=7       ← 同样中断
```

**结论：崩溃与我的修复无关，它原本就存在。**

**为什么之前没暴露**：修复前 `logged=1`——第 2 条候选在
`[BEPDlg-r] row=0` 就失败了，**根本走不到 `solinfo` 之后**。
修复让第 2 条及之后的候选都能写成功，于是第一次执行到
`BepdSlot(Range, End, BEPD_KeyInformation)`（`SolutionBootstrap.cpp:2125`）
与紧随的 `SortBepdGuarded`，把那里的旧缺陷暴露出来。

**这是一个常见的错觉**：修好前面的故障后，后面的故障"新出现"了，
看起来像回归，实际是**测试覆盖前进了一格**。
判别方法就是刚做的这个：**回退你的改动，看故障是否仍在**。
若仍在，就不是回归。

**当前状态（修复后）**：

| 指标 | 值 |
|---|---|
| `pgsz=4` | 0（稳定） |
| `[CAND] logged` | 7（稳定） |
| 中断位置 | `solinfo ok` 之后 |
| 日志大小 | 86–90KB（异常，正常 300KB） |
| 候选失败原因 | 已不是"页数组被撕"，而是**写入后的下一步崩溃** |

**下一步（明确）**：崩溃点在
`BepdSlot(Range, End, BEPD_KeyInformation)` 或 `SortBepdGuarded`。
`BepdSlot` 走 `BepdRowReadOnly`，该函数**不补建行**，
行槽形状不符时返回 nullptr；此处代码已经判了 `KIPtr != nullptr`，
所以更可能是 `SortBepdGuarded`——它现在第一次真正拿到多行
（`End >= 2`）去排序，而之前 `End` 恒为 1，排序分支
`if (End < 2) return true;` 直接短路，**排序路径从未被执行过**。

**这解释了全部**：`Sort` 的整行搬回逻辑（含 `delete[] Dst.KeySpace`）
在多行时才运行，从未被测试过，很可能是它崩。
下一步应在 `SortBepdGuarded` 入口打印 `End` 与 `Entries.size()`，
确认它确实进了排序分支，再逐行查搬回循环。

### 补充二十：`Sort` 的多行分支已验证可跑通；86KB 中断是间歇性的

在 `SortBootstrapEmptyParentDictionariesFunction` 的三处打点
（入口 End、排序前 n、结束 n），一次运行拿到：

```
[SRTE] enter End=1 early=1        ← 老形态：单行，直接短路返回
[SRTE] enter End=1 early=1
[SRTE] enter End=2 early=0        ← ★ 第一次真的进入排序
[SRTE] sorting n=2
[SRTE] done n=2                   ← 完整走完
[SRTE] enter End=3 early=0
[SRTE] sorting n=3
[SRTE] done n=3
```

**两条结论**：

1. **`Sort` 的多行排序路径能正常跑完**（`sorting`→`done` 成对出现）。
   补充十九里"`Sort` 从未被测试过、很可能是它崩"的推断**不成立**，
   该路径本身没有致命缺陷。
2. **那两次停在 `solinfo ok` 的 86KB 中断是间歇性的**——
   同一份二进制，这次跑到 **1.78MB**、完整走到引擎释放
   （`[ENGREL]`/`[ENGREL-dtor]`），说明它依赖内存布局。

**所以 86KB 中断不是一个稳定的崩溃点**，不能用"每次都停在那里"来定位。
凡是这类"有时 86KB、有时 1.78MB"的中断，**必须连跑 3 次以上**，
取**大多数**形态作为基线，而不是拿第一次当结论。

**当前真实基线（`logged=7` 已修好之后）**：

```
[CAND] logged=7                        ← 候选全部登录成功（修复前 1）
[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)
      [BKCP] dt(sz=32 n=2) rt(sz=0 n=0) aosz=0
[QFP] addr=1 mi=MathUIntAdd dtn=2      ← 第二跳节点建出来了
[READVAR] miss OperandResult idx=0     ← 但仍读不到输出
```

**注意 `rt(sz=0 ord=1 n=0)` 仍然是那个"叶子对偶"形态**
（`KeySpace` 非空、`Size=0`），按补充二的结论它**是合法输出名**，
不是空壳——所以 `[READVAR] miss` 的原因**不在 `RangeTree`**，
而在变量绑定表（`gSandboxVarBind` ← `CaptureVarBindings` ←
`Solution_LoginElement`），这一条在早期已定位过。

**下一步**：`[BKC] nodes ... aosz=0` —— `MathUIntAdd` 占位**不产后继**
（`ao` = antecedent order 后继数为 0）。它的图2 是
`UIntAdd ( OperandA OperandB ) OperandResult Tractable`，
按生产-消费不变式它必须生产 `UIntAdd` 节点。
`aosz=0` 说明图2 没被展开成后继——这是当前最靠前的失败点，
比 `READVAR` 更靠上游。

### 补充二十一：修正 `ao` 的含义——`aosz` 是**前驱**数，不是后继

`[BKCP] ... aonull=1 aoord=1 aosz=0` 里的 `ao` 指
`AntecedentQuestionOrder`（**前驱**），源码在
`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp:8064`：

```cpp
Element& AO2 = GetEleOrder(N3, QuestionNode_Struct::AntecedentQuestionOrder);
fprintf(stderr, " aonull=%d aoord=%d aosz=%u:", ..., GetEleOrderSize(AO2));
```

**所以 `aosz=0` 的意思是"这个节点没有前驱"，不是"不产后继"。**
后计数要看 `PostQuestionOrder`，同一个打点里就有：`po(sz=0 ord=1 n=0)`。

`MathUIntAdd` 占位的完整指纹：

```
[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)
      [BKCP] a=1 po(sz=0 ord=1 n=0) dt(sz=32 ord=1 n=2) rt(sz=0 ord=1 n=0)
             aonull=1 aoord=1 aosz=0
```

**`dt(sz=32 n=2)` 非空而 `po(sz=0) rt(sz=0)` 都是 0** ——
参数（DomainTree）有 2 项、**输出与后继都为空**。
这与早期"`RangeTree` 系统性问题"的读数同型，但按补充二的结论
`rt` 的 `Size=0 + KeySpace≠null` 是**合法叶子对偶**（单个输出名），
`n=0` 不能判空。

**当前最靠前的失败点**：`MathUIntAdd` 的图2
（`UIntAdd ( OperandA OperandB ) OperandResult Tractable`）
**没有被展开成后继节点** —— 全日志里
`[QFP] mi=UIntAdd` 从未出现（只有 `mi=MathUIntAdd`）。
即"第二跳建出了 `MathUIntAdd` 占位，但它自身的图2 没有产出 `UIntAdd`"。

**下一步**：查 `MathUIntAdd` 方案的
`second=1`（`[MAT] name=MathUIntAdd maps first=1 second=1`，
说明图2 有 1 个节点被解析到）为什么没有在
`SolutionFactoryConstructSecoundNodeOrderFunction` 里被写成后继。
入口指纹已有 `[C2ND] end=... page=... addn=...`，
应先确认该方案构建时 `end` 是否为 1。

### 补充二十二：`MathUIntAdd` 从未成为 BuildKeyed 的目标键

全日志里 `[BKC] nodes` **只出现一次**，且只有一条：

```
[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)
      [BKCP] a=1 po(sz=0 ord=1 n=0) dt(sz=32 ord=1 n=2)
             rt(sz=0 ord=1 n=0) aonull=1 aoord=1 aosz=0
```

**没有第二次 `[BKC] nodes key=MathUIntAdd`。**

但 `MathUIntAdd` 方案本身是好的：

```
[MAT] name=MathUIntAdd lan-ok=1 pi-ok=1 loaded=1
[MAT] name=MathUIntAdd maps first=1 second=1      ← 图2 有 1 个节点，解析到了
[C2ND] end=1 page=16 addn=0                       ← 紧随其后的图2 构建入口确实是 1
[CAND] r6 load MathUIntAdd / loaded sz=112        ← 也作为候选登录成功
[QFP] addr=1 mi=MathUIntAdd dtn=2                 ← 占位节点也建出来了
```

**所以断点非常明确**：`ParadigmArithStep` 图2 的 `MathUIntAdd` 占位节点
被建成了（`st=0x104 = Untractable|Inspire`，正是"待匹配的启发占位"），
**但没有任何环节把它交给 `BootstrapBuildKeyedSolution`**。
`[BKC] nodes key=` 只认过一次 `ParadigmArithStep`。

**这与 AGENTS.md 的三段式铁律正好对应**：
1. 多方案捕获（写进 BEPD 候选字典）—— 这部分**已修好**（`logged=7`）；
2. 筛选确定最终匹配方案 —— `[CANDREG] sel=1` 出现过；
3. 构建 —— **只对 `ParadigmArithStep` 做过，没对 `MathUIntAdd` 做**。

**下一步（单点）**：`BootstrapCatchInspire` 捕获到带 `QN_Inspire` 的节点后，
应该用**节点的 MI**（= `MathUIntAdd`）作为 key 去调
`BootstrapBuildKeyedSolution`。现在的行为是它只处理了自己那个
`ParadigmArithStep` 占位（那其实是任务入口，不是待建子节点）。

要查的是：`BootstrapCatchInspire` 扫到 `MathUIntAdd`（`st=0x104`）后，
`BootstrapBuildKeyedSolution` 的 `key` 参数取自哪里——
若取自"当前任务的 MI"而不是"被捕获节点的 MI"，就会永远只用
`ParadigmArithStep` 这一个键，正是当前症状。

**判别手法**：在 `BootstrapBuildKeyedSolution` 入口打印 `key` 与
"触发它的占位地址/状态/MI"三件套，跑一次看是否只出现
`ParadigmArithStep`。这条日志本轮没打，是下一轮第一件事。

### 补充二十三：`BootstrapBuildKeyedSolution` 只被调一次，且 key 是 816 字节二进制

现成探针 `[BKA]`（`SolutionBootstrap.cpp:7156`）已经打出 key 的长度与形状，
本轮直接读它，不用再加日志。全部 13 条里只有两组是"enter"：

```
[BKA] enter domsz=23                ← 第一次：初始化/字典装载期
[BKA] i=0  key="0" kl=128 slmsz=20 mapn=0
[BKA] i=2  key=" " kl=112 slmsz=23 mapn=0
[BKA] i=4  key=""  kl=0   slmsz=24 mapn=0
... (共 23 项，i 到 10)
[BKA] s1 domsz=23 / s2

[BKA] enter domsz=2                 ← ★ 唯一一次真正的业务构建
[BKA] i=0  key="ÿ" kl=816 slmsz=160 mapn=1
[BKA] s1 domsz=2 / s2
```

**三条结论**：

1. **`BootstrapBuildKeyedSolution` 在整个用例里只被真正调用一次**
   （`domsz=2` 那组）。所以"`MathUIntAdd` 没被建"不是"调了但失败"，
   而是**它压根没有单独触发过一次构建**。
2. **传进去的 key 是 816 字节的二进制结构**，不是 10 字节的
   `"MathUIntAdd"`。`kl=` 打的是 `KeySpace` 的长度，
   `key=` 用 `BsKeyText` 打文本形式，二进制键会显示成乱码——这是正常的，
   说明这一组是"键域 = {父问题键, 序偶{参数名, 期望值}}"那种复合键，
   而不是单个方案名。
3. `slmsz=160`、`mapn=1`（图2 有 1 个节点）——这个 SLM 的形态
   与 `MathUIntAdd` 吻合（`second=1`）。

**所以断点的准确表述**：
那一次 `domsz=2` 的构建，其 SLM **可能就是 `MathUIntAdd`**，
但构建产物没有落到 `UIntAdd` 这个 MI 上
（全日志 `[QFP] mi=UIntAdd` 从未出现）。
也就是说**构建执行了、SLM 也对，但写回图时 MI 用的是父键而不是图2 节点的 MI**。

**下一步（单点、可验证）**：在 `BootstrapBuildKeyedSolution` 的
`[BKA] s2` 之后，打印它最终写回图时用的 MI 与节点地址；
再与 `SolutionFactoryConstructSecoundNodeOrderFunction` 里
`[C2NW]`/`[QFP]` 的 MI 对照。
判据：如果写回的 MI 是 `ParadigmArithStep`（父键）而不是 `UIntAdd`，
则修复点是"图2 节点的 MI 应取自 `.lan` 图2 的第一个 token
（`UIntAdd`），而不是继承父任务的键"。

**注意**：`MathUIntAdd.lan` 图2 第一行就是 `UIntAdd`，
解析器在 `FstreamConstructSolutionSerialFunction` 里
`>> GetStringElement` 读到它并 `StringToStreamFunction` 写进
`NewNode.MapInformation`（`Solution_Language.cpp:1943` 附近），
所以 MI 本身是有的——问题在后续是否被覆盖。

### 补充二十四：【根因】`ParadigmArithStep` 匹配到自己，而不是它生产的 `MathUIntAdd`

`[BKA]` 之后紧跟的匹配段把因果彻底摊开了：

```
[BKW] acmks=... acmsz=16 acmn=1
[BK]  enter domsz=51 flags=0 pairs=24 bcr=8 crsz=128
[BKT] it=0 k=1 copied
[BKD] nomatch it=0 k=1 node=ParadigmArithStep domain=CalcCompute
[BKD] nomatch it=0 k=2 node=ParadigmArithStep domain=RealCalc
...（k=3..20 全是 nomatch，domain 依次为 CalcIntInit/CalcIntAdd/...）
[BKD] matched it=0 k=21 key=ParadigmArithStep          ← ★ 匹配到了自己
[BKY] k=21 dn=2 slmks=... slmsz=112
[BKS] dom-slm first=1 second=1 sz=112
```

**两条硬结论**：

1. **被匹配的对象是 `ParadigmArithStep` 自己**（`key=ParadigmArithStep`），
   它拿自己的 MI 去和 21 个候选的 domain 逐个比，前 20 个都 `nomatch`，
   第 21 个（就是它自己）`matched`。
2. **代码里所有 `[BKD] nomatch` 的 domain 列表里没有 `MathUIntAdd`**
   （实测 21 个：`BootstrapConstruct*`/`BootstrapInspire*`/`Calc*`/`RealCalc`）。
   也就是说 `MathUIntAdd` **根本不在这一轮的候选集合里**。

**这正是生产-消费不变式被违反的地方**：
`ParadigmArithStep` 的职责是「消费图1 的 `ParadigmArithStep` 节点、
生产图2 的 `MathUIntAdd` 占位节点」。第一跳做对了
（`[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)` 建出了占位）。
但**第二跳的候选集合里没有 `MathUIntAdd`**，
于是那个占位永远停在 `st=0x104`（Untractable|Inspire），无人认领。

**为什么候选集合里没有 `MathUIntAdd`**：
那 24 个 `pairs` 来自 `bcr=8` 的捕获结果（`crsz=128`），
而 `MathUIntAdd` 是通过 `Rows[]` 七条**另一条**路径登记的
（`[CAND] logged=7` 那批）。两条路径的候选**没有汇合**——
`bcr` 那批（8 条）走 `BootstrapInspireMap` 之类，
`Rows[]` 那批（7 条）走 `CandDict`/BEPD 页。

**修复方向（明确，二选一）**：
- **方案 A（数据侧）**：把 `MathUIntAdd` 也放进 `[CAND]` 的 `Rows[]`
  之外的那个 24 项候选来源（即 `bcr` 那批），让它出现在
  `[BKD] nomatch ... domain=` 列表里；
- **方案 B（逻辑侧）**：让 `BootstrapBuildKeyedSolution` 在
  `key=ParadigmArithStep` 已消费过的情况下，改用**它图2 生产物的 MI**
  （`MathUIntAdd`）继续匹配，而不是重匹配自己。

**方案 A 更符合 AGENTS.md 的三段式**：候选集合应当包含所有可能的子问题，
筛选段按同构判据放行。当前缺的正是"`MathUIntAdd` 作为候选"这一条。

**验证判据**：修好后应出现
`[BKD] matched ... key=MathUIntAdd`，随后
`[QFP] mi=UIntAdd dtn=2`，最终 `[READVAR] byname OperandResult ok=1 v=7`。

### 补充二十五：候选集来自 `DbgRoutes` 路由表，`NextKey` 注册错了一层

补充二十四里那 24 个 `pairs` 不是候选字典，而是 **`BKDom` 路由表**：

- `DbgInspireLoop.lan` 图2 是 `( BCR DbgRoutes Engine ACM )`，
  `BKDom` 由 `DbgRoutes` 参数展开得到；
- `DbgRoutes` 的内容由 C++ 在候选登记循环里逐条注册：
  `ServiceEngine.cpp:3620`
  ```cpp
  try { SvcAutoRegisterRouteKey(Env, Rows[midR].NextKey); } catch (...) {}
  ```

`Rows[]` 七条（`ServiceEngine.cpp:3572` 起）最后一行是：

```cpp
{ "ParadigmArithStep", "ParadigmArithStep", "ParadigmArithStep",
  "ParadigmArithStep", "MathUIntAdd" },
//  ↑Problem            ↑Param              ↑Value
//                                        ↑Candidate     ↑NextKey
```

所以这一条注册进路由表的是 **`MathUIntAdd`**（`NextKey`）。

**但实测 `[BKD] nomatch ... domain=` 的 21 个名字里没有 `MathUIntAdd`**，
说明这条注册**没有生效**。可能原因（按优先级）：
1. `Rows[5]` 的 `LoadPlanSLM("ParadigmArithStep")` 失败 → `continue`，
   后面 `SvcAutoRegisterRouteKey` 根本没执行；
2. 注册了但 `DbgRoutes` 展开时被过滤（24 项 vs 期望 25 项）；
3. 键名大小写/字节不一致（`MathUIntAdd` vs `MathUIntAdd\0`）。

**注意一个语义问题**：即使注册成功，`NextKey` 也只到 `MathUIntAdd` 这一层。
而 `MathUIntAdd` 自己的图2 生产的是 **`UIntAdd`**（内建 Math 算子），
所以完整链路需要**两层**注册：
`ParadigmArithStep → MathUIntAdd → UIntAdd`。
当前 `Rows[]` 只表达了一层。

**下一步（最省成本的验证）**：在 `SvcAutoRegisterRouteKey` 调用后
打印 `Rows[midR].NextKey` 与注册结果，确认
`MathUIntAdd` 是否真的进了路由表。判据是 `[BKD] nomatch ... domain=` 里
是否出现 `MathUIntAdd`（当前 21 个里没有）。

**这一条也解释了为什么 `[BKD] matched key=ParadigmArithStep`**：
路由表里既然没有 `MathUIntAdd`，唯一能匹配上的就是
`ParadigmArithStep` 自己（它也在 `Rows[]` 里），于是链在这里自我循环。

**方法教训（第十六条）**：本轮把"候选集"与"路由表"混为一谈了整整两轮
（补充二十二~二十四）。两者区别：
- **候选字典（BEPD/CandDict）**：`[CAND] logged=7`，供筛选段选方案；
- **路由表（DbgRoutes/BKDom）**：`[BKD] nomatch domain=`，
  供构建段确定"该建哪个节点的后继"。

看到 `[BKD]` 就别再查 `CandDict`，看到 `[CAND]` 就别查 `BKDom`。
两个前缀对应两条完全不同的数据流。

### 补充二十六：【根因链闭环】`Rows[]` 先注册、`gDbgRoutesEl` 后被重建，且重建处 AV

两个写入路由表的函数**不在同一个函数里、执行顺序相反**：

| 位置 | 函数 | 动作 |
|---|---|---|
| `ServiceEngine.cpp:3620` | `ServiceEnginePrepareFunction` | `SvcAutoRegisterRouteKey(Env, Rows[midR].NextKey)` 注册 7 条 |
| `ServiceEngine.cpp:11529` | `ServiceSandboxInspireStartFunction` | `gDbgRoutesEl = new Element(); *gDbgRoutesEl &= Routes;` **重建** |

实测执行顺序（同一份日志的行号）：

```
208:  [PREP] s0 domsz=2                    ← Prepare 开始
506:  [CAND] s36-enter                    ← Rows[] 七条在这里注册
2141: [IST] s2 pre-fetch
2610: [IST] s3 pre-install
2611: [IST] s4 pre-slm
2653: [IST] s5 pre-deploy
2776: [IST] s6 post-deploy
2921: [IST] s7 pre-vars
3061: [IST] s8 post-vars                  ← ★ 紧接着就崩了
3062: [GV] av=addr=FFFFFFFFFFFFFFFF write=0 n=18
      [GV] #0 ... rva=D1784
      [GV] #4 ... rva=79D3D   ← 这三帧（79D3D/79D7D/79F07）
      [GV] #5 ... rva=79D7D     是同一段代码反复递归
      [GV] #6..#11 ... rva=79F07
```

**两条结论**：

1. **顺序问题**：`Prepare`（3620）先注册 7 条，`InspireStart`（11529）
   随后 `new Element()` 重建整张表并只写入 `DbgLoop` 一条
   （`gDbgRoutesCount = 1`）。**前者的 7 条被整体丢弃。**
   这就是 `[BKD] nomatch domain=` 里没有 `MathUIntAdd` 的原因。
2. **重建处直接 AV**：`[IST] s8 post-vars` 之后立刻
   `[GV] av=addr=FFFFFFFFFFFFFFFF`，地址是 `-1`，
   典型的"空/无效基址 + 偏移"解引用。且 `#4~#11` 是同一 rva
   （`79D3D`→`79D7D`→`79F07` 反复出现）说明是**递归/循环**里踩空。

**所以即使把顺序调对，重建本身也会崩。** 两件事都要修：
- **A. 顺序**：`InspireStart` 的重建不应清空已有注册
  （应"追加/合并"而不是 `new Element()` 覆盖）；
- **B. 崩溃**：`[GV] rva=79D3D/79D7D/79F07` 这段代码在
  `gDbgRoutesEl` 重建后遍历路由表，遇到 `FFFFFFFFFFFFFFFF` 解引用。

**下一步（单点）**：把 `Service_Base/x64/Release/Service_Base.map`
与 `base=00007FF7C27C0000` 对齐，解析
`rva=79D3D / 79D7D / 79F07` 三个地址得到函数名。
（注意：map 的 `Publics by Value` 段只含 2704 个符号，
且首符号是 `<absolute>`，需按 `段:偏移` 与 `0001:xxxx` 的节基址换算，
不能直接用 `0x140000000 + rva` 查。）

**方法教训（第十七条）**：
这一类"注册了却查不到"的问题，**先查有没有第二次覆盖写入**，
而不是查注册是否成功。本轮先后怀疑过容量不足（256 槽够用）、
`LoadPlanSLM` 失败、键名编码，全部否证；
真正的原因是**另一个函数在稍后把整张表替换掉了**。
判据：`grep -n "gDbgRoutesEl = "` —— 任何 `new Element()` 都是一次覆盖。

### 补充二十七：AV 落在 `InspireStart` 的 DbgRoutes 重建块，三个帧都在 `Initialize_CMD.obj`

用 `Service_Base.map` 的 `Publics by Value` 段（按 `0001:偏移 → RVA = 0x1000 + 偏移`
换算，**不能**用 `0x140000000 + rva`）解析 `[GV]` 的三帧：

```
0x79D3D -> Fast_CMD:Initialize_CMD.obj +0x3b4
0x79D7D -> Fast_CMD:Initialize_CMD.obj +0x3f4
0x79F07 -> Fast_CMD:Initialize_CMD.obj +0x57e    ← 反复出现 6 次
```

加上 `[IST] s8 post-vars` 之后**既没有 `[BST] post-vars`、也没有 `post-routes`**，
崩溃点可以精确钉在 `ServiceSandboxInspireStartFunction`
（`ServiceEngine.cpp:11501–11530`）的 DbgRoutes 重建块内。

该块代码：

```cpp
Element Routes, U;
GetUIntElement(U) = 256 * sizeof(Element);     // ← 容量是**字节数** 256*16=4096
UIntNewElementOrderFunction(U, Routes);        // ← 得到 256 个槽
...
GetUIntElement(U) = 3;
UIntNewElementOrderFunction(U, Ent);           // Ent = 3 槽
GetEleOrder(Ent, 0) &= Nm;                     // &= 清空 Nm
GetEleOrder(Ent, 1) &= Cp;
GetEleOrder(Ent, 2) &= Fl;
GetEleOrder(Routes, 0) &= Ent;                 // Routes[0] = Ent
ReleaseElementFunction(EmptyElement, Nm);       // 已空，无害
...
gDbgRoutesEl = new Element();
*gDbgRoutesEl &= Routes;                       // 整表搬进全局
gDbgRoutesCount = 1;                           // ← 计数归 1，丢掉之前注册的
DbgCtxPutItem(Env, kDbgRoutesKey, *gDbgRoutesEl);
```

**两个缺陷都在这一块**：

1. **`gDbgRoutesCount = 1` 无条件归位**——
   即使 `ServiceEnginePrepareFunction` 已经注册了 7 条
   （`gDbgRoutesCount` 本应是 8），这里被重置为 1，
   前 7 条**逻辑上被丢弃**（物理上被 `&=` 搬进新表时也只剩 `Routes` 的内容，
   而 `Routes` 只写了 `DbgLoop` 一条）。
2. **AV 在这块内**——`addr=FFFFFFFFFFFFFFFF` 是"无效基址 + 偏移"，
   `#4~#11` 六帧同一 rva 说明是循环。最可疑是
   `GetEleOrder(Routes, 0) &= Ent`（`Routes` 若被前一次调用残留成空壳，
   `GetEleOrder` 对 `KeySpace=nullptr` 按 Element* 语义解引用即 AV），
   或 `DbgCtxPutItem(Env, ...)`（`Env` 在 longjmp/异常后可能已失效）。

**下一步（单点，二选一即可定位）**：
在 `Element Routes, U;` 之后与 `GetEleOrder(Routes, 0) &= Ent;` 之前
各打一次 `Routes.KeySpace / Routes.Size / GetEleOrderSize(Routes)`，
以及 `DbgCtxPutItem` 之前打 `Env.KeySpace / Env.Size`。
哪个是 `nullptr`/`0` 就锁定哪个。

**若要一并修"7 条被丢弃"**：把 `gDbgRoutesCount = 1;` 改成
"若 `gDbgRoutesEl` 已有内容则合并、计数保留"，或调换两处调用顺序
（让 `InspireStart` 先建表、`Prepare` 后注册）。

**方法教训（第十八条）**：
map 文件查询必须做**节基址换算**。我第一次直接用
`0x140000000 + rva` 查，得到全部指向 `f`，看起来像"符号表被 strip"；
按 `0001:偏移 + 0x1000` 换算后一次就命中了
`Fast_CMD:Initialize_CMD.obj`。`Publics by Value` 里的
`0001:xxxxxxxx` 是**节内偏移**，不是 RVA。

### 补充二十八：撤回"AV 在 DbgRoutes 块"——那块正常跑完，`prevcount=0` 才是真信息

在 `InspireStart` 的 DbgRoutes 块内插四个打点，**全部打印，无 AV**：

```
[RTB0] routesks=...7060 routessz=65536 routesn=4096 entsz=48
[RTB1] after r0 routesn=4096 r0ks=...2CB410
[RTB2] prevcount=0 envks=... envsz=160        ← ★ 关键
[RTB3] pre-put gks=...7060
[RTB4] put-done                               ← 完整执行
```

且行号显示 `RTB2`（3107）在 `s8 post-vars`（3062）**之后**、
`s8b pre-calc-routes`（3114）**之前**，并不在之前怀疑的崩溃位置。
随后 `[IST] s10 done code=1` 正常收尾。**所以补充二十七的"AV 在这块"必须撤回。**

**真正的信息是 `prevcount=0`**：
`gDbgRoutesCount` 在 `InspireStart` 里读到 **0**，
说明 `ServiceEnginePrepareFunction`（3620）那 7 条注册
**没有作用在同一个静态变量实例上**——可能是：
1. `Prepare` 与 `InspireStart` 跑在**不同进程/不同模块副本**
   （`Service_Base.exe` 里 `Bootstrap_Lib` 与 `Bootstrap_Base.dll`
   各有一份静态变量，若两边都编进了同一份 `.cpp`，
   静态量会**各有一份**）；
2. 或 `Prepare` 的注册被某个更早的 `new Element()` 清过，
   而那次清空发生在 `Prepare` 内部。

**第 2 点是可立刻验证的**：`Prepare` 里 `[CAND] logged=7` 之后，
若有别处 `gDbgRoutesEl = new Element()`，`gDbgRoutesCount` 会回 0。
`grep -n "gDbgRoutesEl = "` 只有两处（3620 无、11529 一处），
所以更可能是**第 1 点：跨模块静态变量各一份**。

**这解释了一个长期困惑**：为什么 `Bootstrap_Lib` 里改的代码"有时生效有时不生效"——
如果 `Service_Base.exe` 链接 `Bootstrap_Lib.lib`，而运行期还有
`Bootstrap_Base.dll` 加载同一份源码，两者**静态变量不共享**。
凡是"注册在 A 模块、读取在 B 模块"的写法都会静默失效。

**下一步（决定性验证）**：在 `SvcAutoRegisterRouteKey` 里打印
`&gDbgRoutesEl` 与 `gDbgRoutesCount` 的**地址**，
在 `InspireStart` 里打印同样的地址。若两个地址不同，
即可确认跨模块双实例，修法是**把路由表改存到 EES/Env 里**
（如 `DbgCtxPutItem` 已在做的那样），而不是用文件级静态变量。

**方法教训（第十九条）**：`prevcount=0` 这种"计数不符合预期但代码没崩"的读数，
比任何 AV 都更有定位价值——AV 只说明某处踩空，
计数器为 0 则直接指出"你以为写入的那份数据，不是读取的那份"。
遇到"注册了却查不到"，优先打印**变量的地址**，而不是内容。

### 补充二十九：【最终根因】注册调用发生在路由表创建**之前**，`elnull=1` 全部丢弃

在 `SvcAutoRegisterRouteKey` 入口无条件打点，一次运行拿到 260 次调用，
开头 7 条是决定性的：

```
[RTENTER] nm=CalcIntAdd      elnull=1     ← gDbgRoutesEl == nullptr
[RTENTER] nm=CalcIntSub      elnull=1
[RTENTER] nm=CalcIntMul      elnull=1
[RTENTER] nm=CalcIntDiv      elnull=1
[RTENTER] nm=CalcIntMod      elnull=1
[RTENTER] nm=MathUIntAdd     elnull=1     ← ★ 第二跳要的键在这里被丢
[RTENTER] nm=UIntAdd         elnull=1     ← ★ 第三跳要的键也在这里被丢
[RTENTER] nm=CalcCompute     elnull=0     ← 此刻表才存在
[RTENTER] nm=CopyElement     elnull=0
```

**结论**：`gDbgRoutesEl` 在**前七次注册调用时还是 `nullptr`**，
函数第一句 `if (gDbgRoutesEl == nullptr) return false;` 直接返回，
**七条注册全部静默丢弃**，其中恰好包括链上最关键的
`MathUIntAdd` 与 `UIntAdd`。

而路由表是在 `ServiceSandboxInspireStartFunction`
（`ServiceEngine.cpp:11529`）里 `gDbgRoutesEl = new Element()` 才创建的——
**远晚于** `ServiceEnginePrepareFunction`（3620）的注册调用。

**这是纯粹的时序缺陷，不是容量、不是键名、不是静态量双份**
（补充二十六~二十八的三个猜测全部被这条读数否证；
`prevcount=0` 也正是因为那七次都没成功、表还没建）。

**修复方案（二选一）**：

- **方案 1（最小改动）**：`SvcAutoRegisterRouteKey` 里当
  `gDbgRoutesEl == nullptr` 时就地建表（而不是 `return false`）：
  ```cpp
  if (gDbgRoutesEl == nullptr) {
      gDbgRoutesEl = new Element();
      Element Routes, U;
      GetUIntElement(U) = 256 * sizeof(Element);
      UIntNewElementOrderFunction(U, Routes);
      *gDbgRoutesEl &= Routes;
      gDbgRoutesCount = 0;
  }
  ```
  这样先注册的条目被保留，`InspireStart` 后续的
  `*gDbgRoutesEl &= Routes` 改为**追加**而非覆盖。

- **方案 2（改顺序）**：把 `ServiceSandboxInspireStartFunction` 里
  建路由表的动作提前到 `ServiceEnginePrepareFunction` 之前执行
  （或在 `Prepare` 开头调用一次"确保路由表存在"）。

**方案 1 更安全**：它不依赖两个服务的调用顺序，
且允许任意时刻注册。

**同时必须处理 `InspireStart` 的覆盖**
（`gDbgRoutesCount = 1;`）：如果只做方案 1 而不追加，
`InspireStart` 仍会把计数打回 1，前七条虽然物理上还在 `Routes` 之前的位置，
但 `gDbgRoutesCount` 归 1 意味着后续注册会覆盖它们。
**两处必须一起改**：建表就绪（方案 1）+ 计数不归零（改成 `+=` 或保留）。

**验证判据**（一次跑完可查）：
```
[RTENTER] nm=MathUIntAdd elnull=0        ← 不再为 1
[BKD] nomatch ... domain=MathUIntAdd     ← 出现在路由表
[BKD] matched ... key=MathUIntAdd        ← 第二跳被匹配
[QFP] mi=UIntAdd dtn=2                   ← 第三跳节点建出
[READVAR] byname OperandResult ok=1 v=7  ← 最终目标
```

**方法教训（第二十条，本轮最贵）**：
`elnull=1` 这条读数一次就否证了我前面三轮的全部猜测
（容量 256 不足 / `LoadPlanSLM` 失败 / 静态变量跨模块双份）。
**教训：对"注册了却查不到"的问题，第一件事应该是在注册函数
**入口**打一行"所需前置状态是否存在"，而不是去读下游的匹配日志。**
下游 `[BKD] nomatch` 只能告诉你"没有这个键"，
永远无法告诉你"键为什么没进表"——那是**上游**的事。
