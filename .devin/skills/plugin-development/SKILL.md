# Q_A 插件开发——向内核注册插件知识库

本 Skill 说明"向系统内核添加插件需要提供哪些基础信息、如何提供"。概念模型来自 `KRS/Data/Obsidian/Q_A` 质性/质料图谱与 `KRS/KRS_Base` 实测；落地实现参照 `Bootstrap_Base` 插件（`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`、`BootstrapIntentionalitySuperIndex.h`）。

## 1. 意向性对象的信息模型（质性 / 质料）

- **意向性对象** = `<质性, 质料>` 有序对表（ordered-pair table），每个序偶一个"槽"。
- **质性（Quality）提供结构**：槽的类型超索引，即 `IntentionalitySuperIndex`/`BootstrapIntentionalitySuperIndex` 常量（`ShowStream`、`CannedData`、`E_Belong_S`、`SBRQAFM` 等），决定"这一槽是什么"。
- **质料（Material）提供实体**：槽的内容——可以是原始字节流（地址、名称、序列化数据），也可以是**另一个意向性对象的超索引**。

### 图的查询方式

`Obsidian` 图谱中每个节点是一行 `质性：[[X]] 质料：[[Y]]`；KRS 中完全同构：

```
当前对象 ──Select(质性=类型超索引)──> 槽位序号 ──Read──> 质料
                                                       │
              质料是超索引 ──ReadElementEnvironmentSearcher──> 下一个意向性对象（继续向右查询）
              质料是字节流 ──> 叶节点，本槽即数据
```

即：**除最左根节点外每个节点都是一条质性边；向右走一步 = 取出该质性槽的质料（超索引）→ 从 CoreKRS SubEES 读出质料对应的意向性对象**。代码模板：

```cpp
GetEleOrder(ParaPair, 0) |= 质性超索引;   // UIntToSuperIndex(ISIOffset + 类型码)
GetEleOrder(ParaPair, 1) |= 当前对象;
SelectIntentionalityObjectFunction(ParaPair, IndexElement);   // 查槽位
GetEleOrder(ParaPair, 0) |= IndexElement;
GetEleOrder(ParaPair, 1) |= 当前对象;
ReadIntentionalityObjectFunction(ParaPair, 质料);             // 取质料
// 质料若为超索引：ReadElementEnvironmentSearcherFunction({CoreKRSSuperIndex, 质料, EES}, 下一对象)
```

### 类型对象与实例对象（结构 vs 数据）

**内核 KRS 中的这部分意向性对象只提供"意向性网络如何构建"的结构（schema），本身不承载任何插件数据**。它们是类型/质性标记节点——实测 65577/65589/65590 均只有 `ShowStream` 槽（`pairs=1`）正是如此：**类型对象只需要名字，不需要 CannedData**。

| 类型对象（内核 KRS，仅结构） | 超索引 | 语义 |
| --- | --- | --- |
| 系统内核知识库动态链接库信息 | 65577 | "动态链接库地址信息"这一质性类型 |
| 文件夹地址 | 65589 | "文件夹地址"这一质性类型 |
| 系统内核用知识库字典意向性对象相对地址 | 65590 | "对象相对地址"这一质性类型 |

**具体的知识库信息由新创建的意向性对象实例承担**。实例以"质性=类型对象超索引 → 质料=实例对象超索引"的方式挂接到宿主对象上：

```
知识库启动信息实例（插件创建的意向性对象）
  ├─ 质性: 65577 ──> 质料: 动态链接库信息实例的超索引 ──> 该实例的 CannedData = DLL 地址
  ├─ 质性: 65589 ──> 质料: 文件夹地址实例的超索引     ──> 该实例的 CannedData = 文件夹路径
  └─ 质性: 65590 ──> 质料: 相对地址实例的超索引       ──> 该实例的 CannedData = 相对地址
```

即：往右查一步取到的是**实例对象的超索引**（质料），读出实例对象后再取其 `CannedData` 槽才是实际地址数据。类型对象（65577/65589/65590）作为槽的**质性**标记"这条边是哪种信息"；实例对象作为**质料**承载实体数据。

**地址组合语义**：`对象相对地址` 基于 `文件夹地址`——两实例的 CannedData 拼出插件**意向性字典对象文件**的完整路径，即"存储插件知识库（被系统内核使用）的意向性字典"的文件；`动态链接库信息实例`的 CannedData 定位插件 DLL。内核据此找到并装载插件知识库。

## 2. 向内核添加插件必须提供的基础信息

| # | 基础信息 | 内容 | Bootstrap 参照 |
| --- | --- | --- | --- |
| 1 | **私有意向性超索引基址（ISIOffset）** | 插件独立的编号区间，不得与内核 `0x10000` 或其它插件冲突 | `BootstrapIntentionalitySuperIndex::ISIOffset = 0x20000` |
| 2 | **插件知识库对象集** | 插件的全部意向性对象，每个对象至少含 `ShowStream` 槽（GBK 显示名）；承载数据的含 `CannedData`；引用子对象的槽存其超索引 | 32 个 `CreateIntentionality_SBI*` 对象 |
| 3 | **插件意向性字典对象（SIID）** | 记录插件对象占用的超索引区间 `[起始, 末尾]`；字典对象自身超索引 = `ISIOffset + SIID码`，序列化 ISID 存其 `CannedData` 槽 | `BootstrapSIID = 40` → 对象 0x20028，区间 `[0x20001, 0x20028]` |
| 4 | **插件注册超索引（KRSM 键）** | 插件在 `CoreKRSManager` 中的登记键 | `BootstrapKRSM = 41` → 0x20029 |
| 5 | **知识库启动信息实例 + 三个地址信息实例** | 插件为自身创建的具体实例对象：启动信息实例上以类型对象为质性挂接三个实例——`质性65577→DLL信息实例`（CannedData=插件 DLL 地址）、`质性65589→文件夹地址实例`（CannedData=知识库文件夹路径）、`质性65590→相对地址实例`（CannedData=字典文件相对地址）；文件夹地址+相对地址拼出插件字典文件全路径 | 65577/65589/65590 是内核 KRS 中的**类型对象**（仅结构标记，不填数据），插件创建各自实例承担实际地址 |
| 6 | **知识库基础信息实例（新模型）** | 每个知识库（含插件）构建时应在内部字典申请一个「基础信息实例对象」：以 `E_Belong_S` 质性指向类型对象 `CoreKRSBaseInformation`（77，声明"该对象属于知识库基础信息"）；实例上以 `CoreKRSElementTable`（75，动态链接库符号表）与 `CoreKRSMapTable`（76，通用映射检索符号表）质性挂接两张**符号表实例对象** | 常量见 `Intentionality_SuperIndex.h`；符号表实例与 CannedData 同构——表内序偶 `{符号/键 → 质料}`，具体信息（DLL 公开符号、映射键值）存于符号条目 `CannedData` 槽 |

**基础信息实例查询语义**：定位插件对外公开能力 = 找到该库基础信息实例（`E_Belong_S → CoreKRSBaseInformation` 反向定位）→ `Read(ElementTable/MapTable)` 得符号表实例 → 遍历符号条目取 `CannedData`。与内部符号化占位表（`ISIOffset+0x8100/0x8101`）区分：75/76 是插件**对外接口层**，0x8100/0x8101 是跨库引用落盘时的内部符号映射。

**基础信息实例落地约定**（KRS_Lib 桥接已实现）：
- 登记项 `CoreKRSD_BaseInformation` 槽在库挂载时由 `CoreKRSScanBaseInformation` 自动装填（遍历库 ISID 找 `E_Belong_S → 77` 实例），插件无需手动登记；未建基础信息实例的库该槽留空。
- **符号表实例对象**格式：`{CannedData(库offset+2) → 流}`，流 = `[u32 项数][{u32 符号名长}{符号名}{u32 类型码}×N]`（与 `DllElementManagerToData` 同构）。类型码 0/1/2 = Element/Set/Map。
- 解析地址不落盘：装载经 `CoreKRSLoadElementTable` 按 WinDll 逐符号 `GetProcAddress` 重解析；写回经 `CoreKRSSaveElementTable`。插件 DLL 符号清单即按此结构写入符号表实例对象。

## 3. 提供方式（落地实现）

### 3.1 生成插件对象（落盘为 `<超索引>.txt`）

```cpp
// 每个 CreateIntentionality_<X>Function 的模式：
Element IO;
NewIntentionalityObjectFunction(EmptyElement, IO);                    // 建对象
AddIntentionalityObjectFunction(<质性=类型超索引>, IO);                // 加槽
// …Read 信息 + PutIntentionalityObject({槽序号, 信息}, IO) 填质料…
AddIntentionalityObjectFunction(<ShowStream 超索引>, IO);              // 显示名槽
IntentionalitySuperIndexToTxtAddressFunction(超索引, 地址);            // ..\..\KRS\KRS_Base\<UInt>.txt
FstreamPut/FstreamWriteIntentionalityObjectFunction(IO, Fstream);     // 落盘
```

持久化约定：`IntentionalitySuperIndexToTxtAddressFunction`（`Intentionality_Manager.cpp:13`）把超索引映射为 `..\..\KRS\KRS_Base\<UInt>.txt`——工作目录须锚定到 exe 所在目录（`x64\Release` 下两级即为 `KRS\`）。

### 3.2 生成插件意向性字典对象

参照 `CreateBootstrapIntentionalitySuperIndexDictionariesFunction`（`SolutionBootstrap.cpp:3873`）：

```cpp
NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
// ISID_Order = {区间数=1, ISIOffset+起始槽码, ISIOffset+SIID码}
SetIntentionalitySuperIndexDictionariesSuperIndexFunction(字典自身超索引, Dictionaries);
// 字典对象：CannedData 槽 = IntentionalitySuperIndexDictionariesToInformation(Dictionaries)
// 落盘 ..\..\KRS\KRS_Base\<ISIOffset+SIID码>.txt
```

装载侧参照 `OpenBootstrapIntentionalitySuperIndexDictionariesFunction`（`:3950`）：读字典对象 → `CannedData` 槽 → `InformationToIntentionalitySuperIndexDictionaries` 重建 ISID。

### 3.3 创建知识库启动信息实例（类型对象 → 实例对象）

插件为自身创建"知识库启动信息实例"对象，其槽位以**内核类型对象超索引为质性**挂接各地址信息实例：

```cpp
// 宿主实例：知识库启动信息实例（超索引在插件区间内分配）
AddIntentionalityObjectFunction(<65577=ISIOffset_内核+41>, StartInfoInstance);   // 质性：动态链接库信息
PutIntentionalityObjectFunction({槽, DllInfoInstance的超索引}, StartInfoInstance); // 质料：实例SI

// DLL信息实例（插件创建）：
AddIntentionalityObjectFunction(<CannedData 超索引>, DllInfoInstance);
PutIntentionalityObjectFunction({槽, DLL地址流}, DllInfoInstance);              // CannedData=DLL路径

// 文件夹地址实例 / 相对地址实例同理：质性 65589 / 65590，CannedData=路径/相对地址
```

内核定位插件字典文件的路径链：`启动信息实例 →质性65589→ 文件夹地址实例(CannedData=文件夹)` + `启动信息实例 →质性65590→ 相对地址实例(CannedData=相对地址)` → 拼出字典文件 → 读出插件 ISID → 按字典装载插件全部对象。

### 3.4 新知识库基础意向性对象初始化（Fast_CMD 自动）

`InitializeNewCoreKRSIntentionalityCMDFunction`（`Fast_CMD/h.cpp/Dictionaries_CMD.cpp`，`Domain = {文件夹地址流, 新KRS超索引偏移 UInt}`）仿照内核 `IntentionalityCreater` 初始化流程，在文件夹地址上创建并初始化 4 个基础对象文件——**文件夹/文件无法打开时不做任何初始化、返回 false**：

| 文件 | 对象 | CannedData 内容 |
| --- | --- | --- |
| `<Offset+0>.txt` | 知识库管理者（ISIMI） | 管理器初始化信息 `[页数=1][{size, SI(Offset+1)}]` |
| `<Offset+1>.txt` | 第一存储页（One_SuperIndex） | 首空序信息：独立项 ISIMI + 占用区间 `[ISIMI, SIIDI]` |
| `<Offset+2>.txt` | 包含信息（CannedData） | 空对象（无槽） |
| `<Offset+3>.txt` | 意向性管理者字典（SIIDI） | 序列化 ISID `{count=1,[SI(Offset+0), SI(Offset+3)]}` |

对象内部槽质性用**新 KRS 自身偏移**（`Offset+CannedData`），SI 用 `UIntToSuperIndex` 变长编码。**接线点**：`LoginCoreKRSDictionariesCMDFunction` New 分支在三个地址实例挂好后，读回文件夹实例的 CannedData，询问偏移并调用——因此 Login→New 流程的 `Folder Address` 必须填可写文件夹、`Relative Address` 应填 `<Offset+3>.txt` 与之对应。注意 `ReleaseFstream` 后 fstream 元素 KeySpace 悬空、不可复用（每文件须重新 `NewFstream`）。

### 3.5 在内核 CoreKRSManager 中登记

`CoreKRSManager`（`KRS_Lib/CoreKRS_Manager.h`）每条登记项三槽：`{SuperIndex, Dll, KRSDictionaries}`。插件接入 = `LoginCoreKRSManager(注册超索引)` → `PutCoreKRSManagerDll(Dll 元素)` → `PutCoreKRSManagerUMap(插件字典/UMap)`。注册超索引即上表 #4（Bootstrap 用 `BootstrapKRSM = 0x20000 + 41`）。装载流程由 `LoadCoreKRSDictionariesCMDFunction` + `DictionariesConstructCoreKRSManagerFunction`（`Dictionaries_CMD.cpp:199`/`KRS_Lib:542`）驱动：先恢复 `CoreKRSDictionaries`（字典登记表，来自内核对象 65558 的 CannedData），再按字典逐项建管理器项。

### 3.6 字典注销会递归释放整个意向性图

`LogoutCoreKRSDictionariesCMDFunction`（`Dictionaries_CMD.cpp`）确认 `Release The Intentionality Objects? 1.Yes` 后，以被注销字典的入口对象为根做**后序遍历**释放整棵意向性子树（`CoreKRSRecursionLogoutObject`）：逐槽检查质料——跳过 CannedData/ShowStream 数据槽，其余 `Size≤4` 且管理器判定已分配（`OutTestIntentionalitySuperIndexManager`=false）的质料视为对象引用递归进入，visited 集合防环防重复；每节点子树释放完后调 `IntentionalityCMDRecursionLogoutFunction` 注销自身。不可读对象（EES 读异常/空）仍执行注销（占用标记独立于可读性）。注销整链后仍执行 `LogoutCoreKRSDictionaries` + `LogoutCoreKRSManager` 移除登记项。**注意**：对共享同一子对象的多个根，先注销者会连带释放共享子树。

### 3.7 增删改必须同步写回

任何修改意向性对象/管理器的操作结束都必须：`UpdateParameter`（重算页参数）→ 退出时把管理器/页 EmptyOrder 序列化进各对象 `CannedData` 槽 → `FstreamPut` 落盘；否则重启丢状态。详见 `kernel-runtime-logic` Skill §4。

### 3.8 Bootstrap KRS 的文件夹式装载与测试

Bootstrap 知识库已按"文件夹地址 + 相对地址"模式落盘（私有偏移 `0x20000`）：

- **存储文件夹** `KRS\Bootstrap_KRS\`：`131072.txt` 管理者 / `131073.txt` 第一存储页 / `131074.txt` 存储数据 / `131075.txt` 意向性管理字典（ISID 区间 `[131072,131075]`）。
- **内核侧登记链**（内核 KRS）：入口 `65595`（ShowStream=自举构建知识库标准名）→ 启动信息 `65596` → 质性 `65577→65597`（CannedData=`Bootstrap_Base\x64\Debug\Bootstrap_Base.dll` 相对地址）/ `65589→65598`（CannedData=`...\KRS\Bootstrap_KRS` 文件夹）/ `65590→65599`（CannedData=`131075.txt` 相对地址）。
- **装载路径**（仿内核 `IntentionalityManageLoad`）：65558 字典 → 入口 → 启动信息 → 文件夹实例 CannedData + 相对地址实例 CannedData 拼出字典文件全路径 → 读字典对象 `CannedData` → `InformationToIntentionalitySuperIndexDictionaries` 得 ISID → 管理者对象 CannedData → `InformationToIntentionalitySuperIndexManager` 得页序 → 页对象 CannedData → `InformationToIntentionalityEmptyOrder` 重建分配器。**私有基址对象的槽质性用 `0x20000` 空间**（`CannedData` 质性=131074），别用内核 `IntentionalitySuperIndexToTxtAddress`（硬编码 `KRS_Base`）。
- **测试**：`BootstrapKRSLoadTestFunction`（`Bootstrap_Base/h.cpp/BootstrapKRSLoadTest.cpp`）完整走上述链并断言各节点值。运行方式：`Bootstrap_Base|Release|x64` 产出 `Bootstrap_Base.exe`（测试应用），`Debug|x64` 产出插件 `Bootstrap_Base.dll`；**工作目录须锚定在 `Q_A\x64\Release` 这类 `..\..`=仓库根 的目录**，使 `..\..\KRS\KRS_Base\` 可解析。

### 3.9 字典登记项记录运行语境（Context）

`CoreKRSDictionaries` 登记项已扩为 `{SuperIndex, Context}` 两槽（`CoreKRSD_OrderSize=2`，`CoreKRS_Manager.h`）——语境槽记录该知识库对象实际挂载的 EES 子检索器超索引。**语境仅驻留内存**：`CoreKRSDictionariesToData`/`DataToCoreKRSDictionaries` 只序列化 SuperIndex 槽，磁盘格式（65558.txt）不变、存量数据兼容。

- **存取 API**（SI 键控，仿管理器三件套）：`PutCoreKRSDictionariesContext({EntrySI, ContextSI}, Dict)`（`&=` 转交；未登记 throw）/ `ReadCoreKRSDictionariesContext({EntrySI, Dict})`（`|=` 共享视图）/ `GetCoreKRSDictionariesContext`（`&=` 移出）。`Logout`/`Sort`/`Defragment`/`Release` 均同步处理语境槽。
- **记录时机**：`LoadCoreKRSDictionariesCMD` 与 `LoginCoreKRSDictionariesCMD` 末尾调用 `CoreKRSRecordDictionariesContext` 逐登记项重探测：解启动信息链（入口→65557→启动信息→65589/65590→CannedData）→ 文件夹+相对地址拼路径 → 读字典对象序偶0质料 → ISID 首区间首 SI → `CoreKRSProbeContext` 逐语境探测挂载位置。
  - 链可解析 + 探测命中 → 记录实际语境（装载已发生）；
  - 链可解析 + 探测 miss → **语境留空**（已登记未装载，等装载路径补写）；
  - 链不可解析（占位启动信息，如内核入口 65591）→ 直接记 `Environment::CoreKRSSuperIndex`（自举内核恒在内核语境）。
- **查询**：`ShowCoreKRSDictionariesCMD`（选项2）每项显示 `Context: <SI>` 或 `Context: -`；程序内用 `ReadCoreKRSDictionariesContext` 取。
- **探测注意**：枚举 `EES[EESSubEES]` 的 `SubEESSuperIndex` 槽；**SI=0 是系统子检索器（8位引用映射），Map 非对象检索布局，探测会崩须跳过**；`ReadElementEnvironmentSearcher` 对未挂载 SI 抛 `Element` 异常属正常 miss。打开文件路径须 NUL 结尾（`StreamOrderToStream` 不补 `\0`，`fstream.open` 越界读）；私有基址对象槽质性用其自身空间（Bootstrap CannedData 质性=131074）。

### 3.10 知识库依赖（Depend）机制

知识库可声明对其他知识库的依赖，运行时按依赖图跨语境检索意向性对象。

- **数据结构**：`CoreKRSDictionaries` 登记项扩为 `{SuperIndex, Context, DependOrder}` 三槽（`CoreKRSD_OrderSize=3`）。`DependOrder` 是被依赖入口超索引的元素序，仅驻留内存；磁盘格式仍只写 SuperIndex 槽。
- **持久化**：启动信息实例挂序偶 `质性=依赖信息类型对象(65600) → 质料=依赖信息实例`；实例 CannedData 槽存流 `[u32 count][u32 size][SI 字节]...`（`CoreKRSDependOrderToInformation`/`CoreKRSInformationToDependOrder` 互转）。
- **运行时 API**（KRS_Lib）：`ReadCoreKRSDictionariesDepend`、`LoginCoreKRSDepend`（拒重复）、`LogoutCoreKRSDepend`；`ReadCoreKRSDependObject({Dict, 入口SI, 目标SI, EES})` 先自身语境、未命中则沿 DependOrder 递归 DFS（Visited 防环）跨语境读对象。
- **类型对象**：`65600`（`ISIOffset + CoreKRSDependInformation`）已建为类型对象文件并计入 ISID/空序覆盖区间，**分配器不会再发出 65600/65601**。
- **菜单**：Core KRS 单项菜单 `6/7/8` = 查看/登录/注销依赖；`10` = Test Depend Read（输入目标 SI，验证级联读取）。
- **持久化注意**：分配新实例 SI 后必须走到 `UpdateIntentionalitySuperIndexDictionaries`（主菜单退出时询问 "Update Intentionality Dictionaries?" 选 1，或管理器菜单退出自动调）才会把 ISID/空序末端推进写盘；否则重启后新对象不在 ISID 内不可装载。logout 对未装载实例已容错（跳过持久清理，仅运行时移除；依赖清空时移除启动信息上的 dep 序偶）。

### 3.11 单知识库意向性对象管理界面（CoreKRSIntentionalityCMDMain）

单项菜单选项 `11`：进入选中知识库自己的意向性对象字典管理（Login/Logout/Select/Update/ShowAll），复用内核 `IntentionalityManageMain` 全套实现。核心机制是**三处运行时切换**，不改 IntentionalityCMD 任何逻辑：

- **语境切换**：把 8Bit 系统引用 `Quote_CoreKRSSuperIndex`/`Quote_IntentionalityAllotor` 的槽值临时换成本库语境 SI 与本库 ISM——`Get`（移出本体备份，**不能用 Put 覆盖**，`PutSuperIndexTo8BitSearcher` 对槽位直接 `&=` 会丢旧值泄漏内核管理器）→ `Put` 新值 → 退出时反向恢复。封装：`CoreKRSRead8BitQuote`/`CoreKRSGet8BitQuote`/`CoreKRSPut8BitQuote`（注意 Get/Read 的 Domain[2]=EES，Put 的 Domain[2]=值元素）。
- **基址切换**：全局 `KRSIntentionalityISIOffset`（`Intentionality_Manager.cpp`，默认 0x10000）——CMD 层算槽质性/固定对象 SI（CannedData/ShowStream/ISIMI/SIIDI）全部以此为基址；进本库管理时切到 `ISID[1]` 的首 SI（=私有偏移），退出恢复。**只改了对象级操作的 8 处使用点**；启动信息链质性（65557/65589/65590/65600）恒为内核空间，未动。
- **目录映射**：`LoginKRSFolderDictionaries({BeginSI,EndSI,Folder})`/`ReadKRSFolderDictionaries`（`Intentionality_Manager.cpp`）——`IntentionalitySuperIndexToTxtAddress` 命中登记区间则用登记的文件夹绝对地址，否则默认 `..\..\KRS\KRS_Base\`。**必须登记整个私有偏移段 `[Offset, Offset+0xFFFF]`** 而非 ISID 现区间——管理器新分配的 SI 在 ISID 末端之后扩展，只登记现区间会导致新对象文件写回 KRS_Base。

挂载（`CoreKRSMountKRS`）：`ApplySubEESSuperIndex`→`NewSuperIndexSubEESDefaultParameter`+`NewSuperIndexSubEES`→`LoginSuperIndexSubEESMapSet`+`LoginSubEESEES`（Domain=SubEES项{SI,Ele,MapSet}）→`SystemLoginIntentionalitySuperIndexDictionaries`（逐 SI 读文件注册，**先登记目录映射再调**）→`PutCoreKRSDictionariesContext` 写登记项语境槽；同进程再进复用语境不重复挂载。管理器物化（`CoreKRSReadKRSManager`）：语境下读 `Offset+ISIMI` 对象 → `Offset+CannedData` 质性 → `InformationToISM` → 逐页读 `ISIMPage_SuperIndex` 对象 → **`NewIntentionalityEmptyOrder` 后** `InformationToIntentionalityEmptyOrder`（Range 必须是已建序，空元素直接写槽位会 segfault）→ `UpdateParameter`。持久化：菜单退出询问时 `UpdateIntentionalitySuperIndexDictionaries`（写 ISID 进 SIID 对象 + `FstreamPut` 全量落盘到本库目录）。

## 4. 常见坑

- **菜单 `cin >>` 输入耗尽死循环**：所有 CMD 菜单循环里 `std::cin >> SwitchUInt` 失败（EOF/非数字输入）时 `SwitchUInt` 保持**上次值** → 无限重入同一 case；且 failbit 置位后后续 cin 全部失败。已统一改为 `if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;`（失败走 default 退出循环）。新增菜单分支/新菜单函数必须沿用此写法。
- **`OpenIntentionalitySuperIndexDictionaries` 不可重复执行**：它向系统 8Bit SubEES 注册 `Quote_CoreKRSSuperIndex` 引用并 `ApplySubEESSuperIndex` 申请新语境、全量重注册 ISID 内对象——重复执行会造成语境漂移（`Environment::CoreKRSSuperIndex` 记录值与新挂载点不一致）。已在函数开头加幂等检测：8Bit 引用已存在则提示 `Already Loaded` 直接返回。**检测必须用 `Select8BitSearcher`**（SI=0 系统子检索器专用查询，返回 `UINT_MAX`=未注册，非抛异常路径）——不可用 `ReadElementEnvironmentSearcher`：其"未注册"语义以 `throw Element(OrderOut)` 表达（`EES_Base.cpp` SubEESOutTest 为 true 时 throw），每次内核启动都会在调试器触发 first-chance 异常中断被误报为崩溃。**同理，一切"探测对象是否挂载于某语境"的代码都必须走 `Select*` 原语而非 Read+catch**：对象语境探测用 `SelectSuperIndexSubEES`（`SubEES_SuperIndex.h`，精确二分匹配，Domain=`{SI元素, SubEESEle(searcher元素)}`，Range=UInt 地址或 `UINT_MAX`）——`CoreKRSProbeContext` 与 `CoreKRSReadDependObjectDFS` 均已改为此模式；searcher 元素取法：遍历 `EES[EESSubEES]` 找 `SubEESSuperIndex`==语境SI 的项取 `SubEESEle` 槽（共享视图，用毕 `ZeroElement`）。**内核启动 `InitiatorProcedure` 已调过一次**，菜单选项1正常场景应只提示已加载。
- **工作目录陷阱（已根治）**：KRS 数据路径 `..\..\KRS\KRS_Base\<UInt>.txt`（`Intentionality_Manager.cpp:24` 硬编码）相对**进程工作目录**而非可执行文件位置，要求 cwd 距仓库根 `Q_A` **恰好两级**（`x64\Debug`、`x64\MCPRun` 等）。
  - `Test.exe` / `Q_A_MCP.exe` 均已自锚定：`main` 启动时 `GetModuleFileNameA` 取 exe 目录并 `SetCurrentDirectory(exe_dir)` → 任意 cwd 启动均正常。
  - `Test.vcxproj.user`：`LocalDebuggerWorkingDirectory=$(TargetDir)`（= `x64\Debug`，两级深）→ VS F5 调试正常。
  - **仍受 cwd 影响的产物**：`Bootstrap_Base.exe` 测试应用（未锚定）——须以 `..\..`=仓库根的目录为 cwd（如 `Q_A\x64\Release`）。
  - 症状特征：进程启动无任何输出即退出/崩溃、菜单出现但登记项全空。诊断先 `ls` 核对 cwd 下的 `..\..\KRS\KRS_Base\65536.txt` 是否存在，再怀疑代码。
- **构建入口决定输出目录（致命坑）**：全仓库 26 个 vcxproj **均无显式 OutDir**，走默认 `$(SolutionDir)$(Platform)\$(Configuration)`——`$(SolutionDir)` 随构建入口变化：sln/VS 构建输出 `Q_A\x64\<Config>`（exe 两级深，锚定正确）；**命令行直接 `msbuild xxx.vcxproj` 输出 `<项目目录>\x64\<Config>`（三级深，锚定失效，exe 必崩）**。**必须始终通过 `Q_A.sln` 或 VS 构建**；单独构建 vcxproj 产生的 exe 是陷阱产物（如 `Test\x64\Debug\Test.exe`），勿用。
- **链接输出被运行实例锁定（LNK1104/LNK1168）**：`.devin/mcp_config.json` 指向的可执行文件若被 IDE/宿主拉起运行，会锁定构建输出路径。解耦方案：构建输出 `x64\Debug\Q_A_MCP.exe` + **运行副本** `x64\MCPRun\Q_A_MCP.exe`（mcp_config 指向后者；两级深同样读主库实时 KRS）。`Q_A_MCP` 源码改动后需手动 `cp x64/Debug/Q_A_MCP.exe x64/MCPRun/` 同步。其他 exe 被锁时 `tasklist | findstr <name>` 找 PID 后 `taskkill //F //PID <pid>`。
- **槽标签撞值**：质性编号就是槽类型，同一对象内不得用同一编号表达两种语义（历史教训：`CoreKRSDllAddress` 曾被误改为 38 与 `E_Belong_S` 撞值，已还原为 55）。
- **`GetUIntElement(X)` 是单参宏**：取"序中第 i 个元素的 UInt"必须写 `GetUIntElement(GetEleOrder(序, i))`；`GetUIntElement(序, i)` 只会读到第 0 个（MSVC C4002 仅警告）。
- **所有权约定**：`|=` 为引用共享（不释放）、`&=` 为移动转移（由接收方释放）；`Release`/`Zero`/`Destruct` 混用会导致 double-free 或泄漏。**`~Element` 析构会 `delete[] KeySpace`（当 `Size!=0 && KeySpace!=nullptr`）**——手动把 `KeySpace` 指到非自有内存（`string::c_str()`、他对象内部视图）的临时 `Element`，析构时会非法释放堆外内存；用毕必须 `ZeroElement` 置 `{0,nullptr}`。**`|=` 共享进容器槽的元素不得再自行 `ReleaseElement`**——专用 `Release*` 函数会递归释放槽位（如 `ReleaseSolutionLanguageParameterDictionaries` 释放每个 `SLPD_ParameterName` 槽），测试端再 `Release` 同一元素即 double-free；应 `ZeroElement` 置空视图（历史教训：`SolutionMatchRPTFLeafBindTest` 的 `ParamName` 双重释放污染 LFH freelist，导致后续测试中首次堆操作处以 `0xC0000374` 漂移崩溃；`HeapValidate` 对 LFH 内部块不可见）。
- **LTCG 增量链接错乱**：`WholeProgramOptimization` 下增量构建偶发崩溃漂移（同一改动每次崩在不同位置）；遇"不可能崩的位置"崩溃先 `-t:Rebuild` 全量重建再判断。
- **分页结构**：`CoreKRSD_Order`/`CoreKRSM_Order`/`SLNO_Order` 等都是分页表，寻址必须 `Order[i/PageSize][(i%PageSize)*OrderSize+Slot]`。
- **空槽防御**：对可能为空的槽先 `NullElementSetTest` 再 `GetUIntElement`，否则解引用空 KeySpace 崩溃；结构化释放（`ReleaseIntentionalityObject`/`Release*Dictionaries`/`Release*Manager`）对空元素同样非法，统一清理路径上须先判空。
- **ProjectReference 无 sln 映射**：sln 未列出的被引用项目，metaproj 构建时回退项目默认平台（Win32），其 ItemDefinitionGroup 若缺 `AdditionalIncludeDirectories` 会编译失败——`Expression_Win` 已加入 sln（x64 映射）并补了 Win32 include dir。
- **BOM/编码**：无 BOM 源文件中的中文注释，UTF-8 多字节字符尾字节（如 `。` 的 0x82）是 GBK 引导字节，会被 MSVC 按 CP936 吞掉下一行代码；新文件保存为 UTF-8 with BOM。
