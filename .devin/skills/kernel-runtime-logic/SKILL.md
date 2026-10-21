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

入口 `MainCMDFunction`（`Main_CMD.cpp:81`）固定六步：

```
InitializeStaticEnvironmentElement   // 静态设施：ESM库序/名称序/递归超索引/检索器
MainInitialize                        // 构造 Environment 元素序（见 §2）
InitiatorProcedureMain                // 从 KRS 恢复：字典 + 超索引管理器
ConstructEnvironmentMain              // 引用码读取资源 → 固化到 Environment 槽位
MainCMDMain                           // 主菜单循环
MainRecycle + RecycleStaticEnvironmentElement  // 释放 KRSPDZ + 静态设施
```

**新写内核模块/功能时遵循同一顺序**：先确保依赖在 EES 中已登记（`Login+Put`），再用引用码 `Read` 取用；新增系统资源须在 `Initialize_CMD.h` 的 `Environment` 命名空间加槽位常量，并在 `MainInitialize`/`ConstructEnvironmentMain` 中登记。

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

**引用码协议**（`SubEES_8Bit.h:15-27`）：超索引 0 = 系统 8Bit SubEES，其内 8Bit 码映射系统资源：

```
1=EES自身  2=ElementEnvironment  3=KRSPDZ  4=SolutionManager
5=IntentionalityAllotor  6=CoreKRSSuperIndex  7=AddressCreaterManager
8=SystemSubEESSuperIndex  9=FirstContextSuperIndex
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

## 7. 已知源码缺陷（写相关代码时注意）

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
