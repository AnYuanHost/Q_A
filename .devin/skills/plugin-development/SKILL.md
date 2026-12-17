---
name: plugin-development
description: 向 Q_A 内核注册插件知识库——质性/质料信息模型、私有偏移段分配、公开映射最小导出原则、意向性对象条目设计、方案归档对象结构与归属裁决（solutionOwnerTable）、依赖图构造及双环境验证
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

### 2.1 公开映射设计准则：最小完备

每个知识库都是插件，其绑定 DLL 的公开映射集 = 对外命令接口。**只要指令（公开映射）满足了功能需求、是完备的，就不要再增加新的额外映射**——完备性看"组合表达力"，不是"每种用法一条命令"。

- **成本观**：新增一个映射 = 函数本体 + ESMLib 名序槽位（须保二分有序）+ DLL 符号表条目 + 跨库符号化/转译 + 持久化 + 长期 API 维护面。
- **判别**：纯元素级原语（脚本不可达：线程/IO/内存/检索器构造等）才值得导出；"读元素→调已有映射→写回"的编排组合一律做成**脚本/解决方案**登记进字典。
- **反例**：Bootstrap_Base 曾一次性导出十余个编排型映射填满 ESMLib 名序 21–32 空洞槽——大量是可脚本表达的编排，属设计缺陷。等效表达原则与 C++/脚本同步实现纪律见 `kernel-runtime-logic` §9.1/§9.2。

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

持久化约定：`IntentionalitySuperIndexToTxtAddressFunction`（`Intentionality_Manager.cpp:13`）把超索引映射为 `..\..\KRS\KRS_Base\<UInt>.txt`——工作目录须锚定到 exe 所在目录（`x64\Release` 下两级即为 `KRS\`）。**注意**：此为多文件散存路径，仅内核库等沿用；业务知识库持久化第一优先级为 `merged.txt` 单文件合并模式，见 §3.20。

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

### 3.12 运行时映射桥接（Constant_Base 已端到端验证）

插件的映射符号表在挂载时被自动消费，`Fast_CMD/h.cpp/Dictionaries_CMD.cpp` `CoreKRSBridgeKRSMaps`（`CoreKRSEnsureKRSContext` 尾部对每个登记项调用，幂等：槽已填即跳过）：

1. **Dll 槽**（`CoreKRSM_Dll`）：空则 `CoreKRSResolveKRSDllAddress` 沿启动信息链（质性 65577）解析 DLL 路径 → `NewWinDll`+`LoadWinDll` → `PutCoreKRSManagerDll`。地址实例 CannedData 应为**绝对路径**（相对路径 `Bootstrap_Base\x64\Debug\...` 会随 cwd 失效——Bootstrap 因此 `dll-after=0` 静默跳过，属合法形态）。
2. **UMap 槽**（`CoreKRSM_KRSDictionaries`）：空且 Dll 已就位 → `CoreKRSReadBaseInformationMapTable`（`KRS_Lib`，质性 `Offset+76`，仿 ElementTable 版）读基础信息实例 → 得符号表实例 SI → `CoreKRSLoadElementTable` 读实例 CannedData → `DataToDllElementManager` 重建 DEM → `SetDllElementManagerDll` 挂 HMODULE → 逐符号 `GetProcAddress` 写入 `DEM_Element` 槽 → `CoreKRSConstructMapUMS` 构两份 `{TableSI, {名流键,Map视图}×N, {Number}}` → 一份 `PutCoreKRSManagerUMap` 进登记项、一份 `LoginUniversalMapSearcherOrder` 进全局 `UniversalMapSearcherElement`（KRSPDZ_UMapSet 即其视图，`KRSPollingDrivenZeroConstructMap` 第二级查询路径）。

**关键前提**：DLL 必须真导出符号——`extern "C" __declspec(dllexport) Map ConstantLoginX;`（`dumpbin /exports` 验证，Bootstrap_Base.dll 目前导出表为空，其指针槽桥接从未生效）。UMS 键形态是**符号名流**（`StringToStream`，含 NUL）——与脚本节点 `MapInformation` 名流经 `ElementEqual` 直接匹配；UMS 结构必须过 `UniversalMapSearcherTest`（`MapSearcher/UniversalMapSearcher.cpp:13`）：3 槽序，`UMS_Parameter[0]`=UInt 条目数=`UMS_Order` 元素数/2。

### 3.13 Constant_Base 常量库插件（参照实现）

`Constant_Base/`（私有偏移 `0x70000`，对象 `458752-458757`）是"纯常量库"最小参照：**不提供解决方案**，只向通用映射管理提供符号表。导出 5 个基础类型注册映射 `ConstantLogin{String,UInt,SuperIndex,Bool,Empty}`（Domain=`{目标语境SI, 键名流, 值元素, EES}`，Empty 版 `{语境SI,键,EES}`；Range=UInt 1）。脚本节点 `MapInformation` 直接写导出符号名即可命中 UMS。生成器 `ConstantKRSData.cpp` 用真实序列化函数（`IntentionalitySuperIndexDictionariesToInformation`/`CoreKRSDictionariesToData`/`UIntNewElementOrderToData`）写插件对象+内核登记链（`65618-65622`），追加 65558 条目并扩端点（65539/65537 尾 SI 到 `ff57`）；幂等：先查 65558 是否已含登记项。

### 3.14 分支可判定字典的提交约定（Branch Control）

同一父任务节点被多个解决方案匹配即"分支"——选哪一个不由引擎写死，而由**分支控制启发问题**计算调控（机制详见 `kernel-runtime-logic` §7 分支控制启发问题）。插件侧约定：

- **分支候选条目初始 `AllowLoad=false`**：向 Inspire BSDM 提交 BEPD 字典时，凡属"同一分支点多候选"的条目应登记 `AllowLoad=false`——分支节点即使被提前捕获也零命中，待分支控制子任务计算后 `SetBootstrapEmptyParentAllowLoad` 放行所选，再捕获即唯一命中（时序安全）。普通单候选条目仍可 `AllowLoad=true`。
- **分支控制解法同样走 Inspire BSDM 提交流程**：`BootstrapAttachInspireDictionaries`（见 `kernel-runtime-logic` §7 提交/装载协议）——控制解法只是"MapInformation 键=分支控制键"的普通解法字典条目，无特殊登记通道；使用它的 KRS 照例声明对自举库 DependOrder。
- **SMIMD 字典的分支不经 AllowLoad**：用参数绑定区分——分支控制子任务按计算结果 Post 带不同绑定值的挂起节点，绑定参与复杂匹配，天然收敛到预期解。插件设计 SMIM 时把"分支判别量"放进匹配约束（参数树叶子绑定）即可。
- 字典操作原语对控制脚本可达：`SetBootstrapEmptyParentAllowLoad`/`GetBEPDDictionariesMap`/`GetSMIMDDictionariesMap` 已在 `BootstrapScriptMapTable`；活字典元素经 BSDM 页 `BSDM_Dictionaries` 槽取视图就地写，BSDMDM 六槽操作表随页 `BSDM_DictionariesMap` 槽交付。

### 3.15 自举构建：任务拆分后的组装（解法如何接入流水线）

插件把"一个大任务"拆成小任务，不是靠引擎识别子任务关系，而是靠**挂起键节点 + 解法字典组装**：父任务发出挂起键节点 → `BootstrapCatchInspire` 捕获 → `BootstrapBuildKeyedSolution` 按捕获项 MI 匹配键构建对应解法 → 替换图挂回流图。插件侧约定（脚本细节见 `solution-script-writing` skill）：

- **解法提交走 Inspire BSDM**：`BootstrapAttachInspireDictionaries`（kernel-runtime-logic §7 装载协议）；解法 MapInformation 键 = 提交时的键名，`ElementEqual` 名流比对。
- **跨解法交接=语境共享槽**：键项/SI 项在 Startup 或 init 解法注册（**深拷贝移交**——共享全局缓冲会被收尾释放致静态析构二次释放）；解法间通过 `SuperIndex <SI>` 叶子引用同一项。
- **并发安全**：会并发运行的解法声明自己的 Busy Bool（BuildKeyed CAS 认领、尾节点 `BootstrapClearBool` 复位）；解法内再捕获用**私有 BCRx 项**而非共享 BCR。
- **控制面可见性**：插件解法若属基础设施（循环/收尾/自管理），其 map 名须入 `BootstrapIsInfraMapName`/`QuestionFlowQuiesceBypass`，否则被 WindDown 计为业务工作、被 quiesce 阻断。
- **结算语义**：父节点被分派即由 `SettleCatchItem` 摘链——插件不能假设父问题会再次被捕获。
- **空父任务 → 子任务组替换必须经启发性问题缓冲**：知识库希望在满足条件时把一个空父任务替换为一组子任务时，**必须**设计为——先由脚本抛出一个**启发性父问题**（挂起节点），再由自举构建捕获该启发性父问题并推出子任务组；**禁止**从空父任务中直接推出一组复杂子任务。相应地，"是否由空任务推出复杂子任务"的条件判断，一律转移到"是否需要先推出启发性问题"上——脚本解释逻辑（条件求值、节点走向）基本不变，但构建动作必须隔在自举构建组件这一缓冲之后，由捕获→匹配→构建的标准流水线承接，不能在本解法节点内一步生成子任务群。
- **启发性父任务节点的生命周期不变量**：父任务节点在整个捕获过程中**不得发生任何状态改变**——抛出即 `QN_Pending|QN_Inspire(0x100)`（低 3 位保持 Pending 语义，`state&0x7==QN_Pending` 全兼容；0x100 启发标志位使其跳过展开/迁链；`QN_Wait` 是轮询机占用态非挂起态，禁用）；捕获/结算阶段**不得修改其任何信息**（含链指针）；唯一的消费点 = `SolutionReplace` 按其 `Solution_RemoveNode` 字段将父任务节点**物理移除**——至此消费完成。任何"消费"需求一律走 RemoveNode 移除路径，不做 `Pending/Inspire` 与其他状态间的迁移（`Untractable` 与挂起态语义不可逆）。
- **A/P 节点语义（子图替换边界）**：`ANode` = 局部子图中 `AntecedentQuestionOrder` 为空的边界节点，`PNode` = `PostQuestionOrder` 为空的边界节点——它们只是局部↔全局交界的标记（拼接协调点），不是待移除/待添加节点。替换动作的对象由 `Solution_RemoveNode`（全局图中待移除节点，如 posted 父任务）与 `Solution_AddNode`（局部新增节点）承担——移除父任务、挂接子任务组，由 `SolutionReplace` 以四边界索引（`SL_First/SecoundMap×A/P`）协调完成。


### 3.16 后端服务插件（Service_Base）——内核向前端供数

`Service_Base` 是参照 `Constant_Base` 建的服务型插件：私域偏移 `0x80000`（524288-524293），
登记链 65623-65627，私库 `KRS\Service_KRS`，协议全文见 `kernel-service-protocol` skill。

- **服务=文件交换 + TLV 类型包**：前端写 `requests\<seq>.req`，内核 `ServiceRequestNext`
  扫描认领并解码，`ServiceRespond` 写 `responses\<seq>.rsp`（`.tmp→改名` 原子可见）。
  前后端零共享内存；两侧可用不同语言实现（前端 Node 端见 `前端网页/app/server`）。
- **导出即指令**：`extern "C" __declspec(dllexport) Map` 共 12 个——
  Pack/Encode/Decode/RequestNext/Respond/Field/FieldEq/OrderItem/ResponseMake/Or/And/Not。
  DLL 符号表对象 524293 的 `CannedData` 名流列表必须与导出保持一致（漏登则运行时
  桥接静默跳过）。`dumpbin -exports` 验证未修饰名。
- **生成器幂等**：`ServiceGenerateKRSData` 先探测 65558 字典是否已含 65623——
  已含则跳过全部内核侧写并就地**去重**登记表（早期探测偏移 bug 曾造成重复追加；
  登记表帧区起始偏移是 16 字节——`[u32 count][12B 保留头][{u32 size}{bytes}×N]`，
  见 `BootstrapKRSLoadTest.cpp:151-160`）。
- **脚本体系**：`KRS\Data\KRS_Solution\ServiceInspireLoop`（轮询认领→FieldEq 路由→
  PostIf 各 op 键→Catch+BuildKeyed 构建处理器→尾抛 LoopKey 自再入）；
  `ServicePing/Echo/Default/Shutdown` 为 op 处理器解法。键/SLM 项占 SI 164140-164154。
- **构建验证**：sln 构建 `Service_Base` → Debug 出 dll、Release 出回环测试 exe；
  测试在 `x64\Release` 跑全 PASS 即协议闭环（生成+认领+字段+响应+解码）。


### 3.17 语境抽象与语境库（Context_Base）

**语境信息的两条来源**——解法参数字典（SLPD）中每个参数的语境指派（SLCD 条目
`{语境信息键 → 语境SI}`）只可能来自以下两处，插件设计脚本语言时必须显式区分：

1. **父任务节点继承**：挂起的父任务节点是**已经得到解释的**——其参数已被
   绑定到具体语境项，故携带具体语境信息。参数若出现在父任务中，其语境
   指派沿匹配结果继承（匹配包 `SMRP→SMPP→SMPP_Context` 是这条通道的
   数据载体）；子解法同名参数使用父参数所在语境，保证父子共享同一语境项。
2. **语境构造启发性父问题**：不在父任务节点中出现的参数无法由父任务指明。
   此时须在**参数信息二次加工的启发性父问题附近**（自举流水线中即
   `BootstrapSFLoadParameters`/`BootstrapFillInspireContext` 所在的
   构建启发节点之前）投递一个**语境构造启发性父问题**（挂起键节点）。
   该父问题被捕获后替换为**脚本语言专门提供的语境构造解法**——由它指明
   未指明参数的语境（申请新语境/指派固定语境/按库自有规则指派）。
   语境库只提供基本方法，各库据此实现自身的指明规则。

**流水线接线**（自举库实现）：分派解法产出构造输入后先投 `ContextConstructKey`
（不再直投 `BuildKey`）→ 语境构造解法读取 `CurPackage`/`CurCtxDict`（
`BootstrapPrepareConstructItem` 备好的 SLM 语境字典副本）执行
`ContextInherit + ContextAssignUnset` 后尾投 `BuildKey` → 构建解法消费
已指派的语境字典。即"先语境、再构建"。

**Context_Base 插件**（私域偏移 `0x90000`，对象 589824-589829，登记链
65628-65632，私库 `KRS\Context_KRS`）参照 Constant_Base 结构，导出
语境生命周期与语境信息加工两组原语映射：

| Map | Domain | Range | 语义 |
| --- | --- | --- | --- |
| `ContextApply` | `{EES}` | 语境SI | 动态申请：`ApplySubEESSuperIndex`→`NewSuperIndexSubEES`→`LoginSuperIndexSubEESMapSet`→`LoginSubEESEES`（Apply 预留三槽项，Login 填充） |
| `ContextEnsure` | `{语境SI, EES}` | Bool | 固定语境幂等确保——0xFF00 先例通用化：扫 `EES[EESSubEES]` 探测→未注册则构 SubEES 直登（不走 Apply）；已注册返回 true |
| `ContextLogout` | `{语境SI, EES}` | Bool | `LogoutSubEESEES` 摘项 + `ReleaseSuperIndexSubEES` 释放检索器本体 |
| `ContextSelect` | `{SLCD, 语境信息键}` | SI元素(未指派为空) | 查单参数语境指派 |
| `ContextAssign` | `{SLCD, 键, 语境SI}` | Bool | 单参数指派（条目存在才写，覆盖式 Put） |
| `ContextAssignUnset` | `{SLCD, 语境SI}` | UInt | 全部未指派（SI 槽为空）条目统一填语境——"只填空缺"语义，不覆盖继承结果 |
| `ContextInherit` | `{源(SMRP/SMPP/SLCD), 目标SLCD}` | UInt | 来源一的可执行原语：源中同名已指派项复制到目标未指派项；SMRP 源自动取 `SMRP→SMPP→SMPP_Context` |
| `ContextNew` | 空 | SLCD | 空语境字典构造（自建指派表用） |

**设计准则**：语境库管"语境（SubEES）本身的生命周期 + 语境字典（SLCD）
的指派加工"；语境项级读写仍走既有 EES 映射/叶子绑定机制，不重复导出。
`AssignUnset`/`Inherit` 一律只写未指派项——先继承后兜底，两来源不互踩。

### 3.18 启发性父问题的解法供给义务与兜底收尾（分解者/解决者分工）

**分工原则**：知识库**不保证**解决自己抛出的问题——它可以只做分解：
抛出足够多的启发性父问题，由**更深入的知识库**负责解答。解法提供库
在 `DependOrder` 中声明对抛出库的依赖（先挂抛出库后挂解决库），即可
读到抛出库的父问题键并提交对应解法。这一分工是应用向解法的常态
（替换链细化规则见 `solution-script-writing` §9）。

**悬空风险**：若环境中**没有任何**能提供解法的库被加载，抛出的启发性
父问题将永远滞留挂起链——不能被捕获替换、不能被结算回收，WindDown
恒见"工作"，替换链永不收敛。因此抛出库负有**回收义务**：

1. **空映射可执行兜底（必配）**：启发性父任务并不实际执行——将其
   绑定的映射设为**空映射**，允许把启发性父任务转化为一个可执行态
   的**空映射节点**，通过执行空任务完成收尾。这保证：即使没有任何
   外部解法参与，父问题也必然存在一个"自我消费"的出口，链路必然
   能够收敛。
2. **未匹配收尾报错解法（必配）**：抛出库还须额外提交一份"解决方案
   未被匹配时"的收尾报错解法——其子任务负责把**问题未解决的信息
   反馈给内核知识库**（让上层/内核知道此分支无实际解，而非静默吞掉）。
   与空映射兜底的分工：空映射保证结构收敛，报错解法保证信息上达。
3. **兜底优先级最低（硬约束）**：上述兜底性解法一律按**最低匹配优先
   级**登记——一旦存在任何更可行的解决方案（本库或他库提供），兜底
   解法不得触发。实现上沿用 §3.14 BEPD 调控语义：兜底条目只在无更
   优候选时才应成为唯一命中——即"任何时刻至少兜底命中"与"有更优解
   必不触发"两条同时成立。

**设计推论**：插件库抛出任何启发性父问题前，先回答"没有解法库时谁
消费它"——答案必须落在上述两条必配上，而不是指望调用方环境恰好
装了对应解决库。

### 3.19 意向性对象手册（强制约定）

**规则：知识库建立的每一个意向性对象都必须在本库手册中有对应条目，
明确其描述信息；后续对对象的任何调整（注册/注销/改名/质性槽改动）
必须同批维护手册，保持手册与对象一一对应。**

- **手册位置与形态**：`KRS/<库目录>/意向性对象手册.md`，UTF-8，
  表格式 `| SI | 名称 | 描述 |`，按 SI 升序全量收录本库对象
  （含未命名的基础设施/归档伴随对象，名称列写 `—`）。
- **同步义务**：新建对象入库（生成器落盘、`assist.kb.create`、
  `SolutionArchiveWriteObjects` 归档、CMD 菜单注册）的同一改动里
  必须更新手册；漏更视为缺陷，与"增删改不同步写回字典"同级。
- **再生成工具**：`python tools/krs_manual_gen.py [--lib <dir>]`
  经 daemon `kbase.list`/`kbase.objects` 全量枚举重排手册；`--offline`
  读 `tools/_krs_objects.json` 缓存。人工修订描述时**在描述前加 `*`**
  （锁定标记）——未加 `*` 的行视为自动行，重生成时被规则刷新；
  消失对象移入"已注销"附注区不静默删除。
- **描述要求**：描述须说明对象**角色**（管理器/存储页/ISID 字典/
  基础信息/符号表/归档对象/归档伴随/参数登录记录/领域对象等）与
  **用途**，不能只复读名称；领域对象至少标注其类型引用
  （refs[0] 解析名）。
- **前端联动**：前端知识库浏览页（`app/web/js/workspace-browse.js`）
  经 `/api/v1/files/read?scope=krs` 读本手册，在对象列表与详情栏
  显示描述——手册即前端"描述信息"数据源，改手册即改前端展示；
  未登记/无手册的库前端描述列为空属正常，不视为错误。

### 3.20 知识库持久化：merged.txt 单文件合并模式（第一优先级）

**规则：知识库的持久化第一优先级选择 `merged.txt` 单文件合并存储模式。
新建知识库在建库/首批对象落盘后应尽早执行合并；存量多文件库迁移时
走 `kbase.merge` 转换。`<SI>.txt` 多文件散存只用于内核库等特殊场景，
不再是业务知识库的默认形态。**（附带收益：散文件在小簇无效的
exFAT-128KB 分配单元盘上每对象浪费一个簇——单文件化同时消除
包目录的簇占用膨胀，见 `.devin/rules/packaging.md` 簇浪费分析。）

- **合并操作**：daemon op `kbase.merge {entry}` →
  `CoreKRSMergeKRSStorageFunction`（`Dictionaries_CMD.cpp`）：
  ① 按 ISID 区间收集库内全部对象（已挂载取语境活值、未挂载读文件）；
  ② `CoreKRSWriteRecordsToFile` 写 `merged.txt`（记录 = `E{对象SI}` +
  对象体，与 `<SI>.txt` 同格式）；③ 登记项相对地址改写为
  `merged.txt`、回填字典SI（数据化 KRIR 项就地更新）；④ 删除 ISID
  覆盖的全部 `<SI>.txt`——**ISID 外的边车数字文件（如路由表
  `524335.txt`）与非数字文件（`_version.txt`、手册）保留**。
  `kbase.merged {entry}` 只查询不修改；`kbase.dirs` 列表带
  `merged` 字段。
- **写路径分叉**：合并库的对象增删改（`kb.obj.*` 通道）
  `if (!Merged)` 跳过 `CoreKRSWriteObjectToFolder`（**不再写
  `<SI>.txt`**），改由 `CoreKRSSnapshotMergedIfNeeded` 快照全库记录、
  `CoreKRSWriteRecordsToFile` 整体重写 `merged.txt`——串行点 =
  `KRSWriteMutex` 内快照 + `KRSMergedFileMutex` 内落盘，保证落盘
  顺序=快照顺序。**例外**：`ws.sol.archive`/seed 等直写侧仍落
  `<SI>.txt`（最新数据），合并库中残留/重现的散文件属正常中间态，
  由定期再合并（`kbase.merge` 或 `tools/krs_fold_si.py`）回收。
- **读路径双存储兼容**：一切读取按"`<SI>.txt` 优先、merged 记录兜底"
  （`SvcWsLibReadObject`/`ReadMergedObjectRecord`/
  `SolutionArchive.cpp::ReadMergedRecord`）；枚举按 `*.txt` 扫描 +
  `SvcWsMergedSISet` 并集。由此导出两条纪律：**① 散文件可能新于
  merged（直写侧产物）——删除前必须逐条核对 merged 记录与散文件
  一致/更新，有差异先再合并；② 核对一致的散文件是遮蔽物，应删。**
  `kbase.merge` 自动完成"收集活值→写 merged→删 ISID 覆盖散文件"，
  优先走它；手工/离线合并必须自行核对覆盖后删除。
- **迁移核对清单**（离线/手工合并适用）：merged 记录 SI 集 ==
  `<SI>.txt` 文件名集、且记录体逐字节一致后，方可删除散文件；
  备份先行（`tools/_backup/`）；冷重启 daemon 验证 `kbase.dirs`
  `mounted=1 merged=1` 且 `kbase.list` 对象数与记录数一致。
- **参照**：Calc_KRS（entry 66139，429 对象）、MathInit_KRS
  （entry 66136，370 对象）、Math_KRS（entry 66055，340 对象）
  已于期十五转为单文件模式，散文件备份在
  `tools/_backup/pre_merge_20261109/`。

### 3.21 新库登记项必须按 KRIR **v2 字典流**追加（期七十五·二期实证）

**症状**：照抄旧生成器（`ConstantKRSData.cpp` / `WorkshopKRSData.cpp`
末段"追加登记项到 65558"）给新库写登记项 → 该库在 `kbase.list` 里
完全不出现，且内核装载期可能出现登记表错位/异常。

**根因**：`65558.txt` 的 CannedData 早已是 **v2 流**：

```
[u32 登记数 | 0x80000000][u32 页容量][u32 扩容量][u32 保留容量]
逐项 [u32 SI 长, SI 字节][u32 记录长, KRIR 记录字节]
```

而旧生成器写的是 **v0 布局** `[count][{u32 size, SI}...]`——没有
版本位、没有页/扩/留三元组、没有记录槽。把 v0 追加体拼到 v2 流尾部，
消费侧（`DataToCoreKRSDictionaries`）按 v2 解析时会把三元组
（16 / 2 / 3）当成第一个 SI 项的长度和内容，后续全部错位。

**修复（本仓现行正确做法，`ImGuiCoreKRSData.cpp::AppendDictEntryV2`）**：
1. 读 `65558.txt` → `ObjectReadSlot(CannedData)` 取流；
2. 校验 `*(u32*)Base & 0x80000000` 为真（否则**拒写并报错**，
   不猜格式）；
3. 幂等探测：按 `[u32 len, SI]` + `[u32 reclen, rec]` 逐项走完，
   命中目标 SI 即返回成功不重写；
4. 新流 = 原流 + `[len, SI][len, KRIR 记录]`，并把首字改写为
   `(count+1) | 0x80000000`（**版本位必须保留**）；
5. `ObjectPutSlot` 回写 + `WriteObjectFile` 落盘。

**KRIR 记录布局**（与 `Fast_CMD/h.cpp/Dictionaries_CMD.cpp` 的
`CoreKRSBuildEntryRecord` 逐字节兼容）：
`'K''R''I''R' | u8 ver=1 | u8 flags=0 | u16 字段数 | 字段*`，
字段 := `u8 tag | u32 len | payload`；
tag `0x01` 名(GBK含NUL)、`0x02` 文件夹、`0x03` 相对地址、
`0x04` 字典对象 SI（3 字节超索引）、`0x05` Dll 地址、
`0x06` 依赖流（`[u32 n]{u32 len, SI}*`）、`0x07` 附属实例链。

**落地清单（新增一个库要改的内核数据只有三处）**：
- `KRS/KRS_Base/65558.txt`：追加一条 v2 登记项（本文修正点）；
- `KRS/KRS_Base/65539.txt`（ISID）与 `65537.txt`（首页）：**末元素**
  即末区间端点，就地改写为目标登记 SI——只可前进不可回缩
  （先解码比对，`>=` 目标则跳过）；
- `KRS/<Lib>_KRS/`：六个基础对象 + `merged.txt`（合并单文件，见 3.20）。

**验证配方（Python 解包，必做）**：
```python
# 解 65558 顶层（序列表）→ 找质性 65538(CannedData) 的质料
# 校验：raw count 高位 0x80000000 为真；逐项走完后 offset == len(流)；
# 目标 SI 存在；KRIR 记录 tag/字段数正确；SI 序列升序。
```

**踩坑旁记**：
- `si_dec`/`si_enc` 是 bijective base-256，`3473408` → `33ff02`，
  `66176` → `000182`（**3 字节**）。目标 SI 与既有末元素编码长度
  不同（2 字节 → 3 字节）时，`65539.txt` 的就地改写会改变流长度，
  必须整体重建流再用 `ObjectPutSlot` 覆写，不能原地 memcpy。
- 内核装载会在挂载成功时 `LoadLibrary` 登记项 `0x05` Dll 地址——
  验证桥接是否真的通了，最直接的证据是
  `Get-Process -Id <daemon> | %{$_.Modules}` 里出现你的 dll。
- 挂载成功后 `kbase.objects {context:<ctx>}` 能逐对象列出 SI/名/大小/引用，
  这是核验六个基础对象内容是否正确（尤其 `+4` 的 `refs` 是否指向
  `+5` MapTable）的最短路径。

**参照实现**：`ImGuiCore_Base/h.cpp/ImGuiCoreKRSData.cpp`（期七十五·二期，
私域 `0x350000` / 3473408，登记项 66176，Dll 六符号原语）。

**零轮询机三库参照**（期七十六）：`ZeroPolling_Base`（纯概念库，无 DLL，
`0x380000`/66191）、`ZeroPollingRun_Base`（子机生命周期，`0x390000`/66192）、
`SubAgent_Base`（子智能体与信箱，`0x3A0000`/66193）。三库共用
`KRSGen_Shared/h.cpp/KrsGenSupport.h`（六基础对象 + merged.txt + KRIR v2
登记一体化），新增库直接复用它即可，别各抄一份。**带 DLL 的库务必先读 §3.22**
（跨 DLL 全局变量陷阱），否则库能装上但原语全部不可用。

### 3.22 跨 DLL 的「普通全局变量」陷阱（期七十六·零轮询机三库实证）

**症状**：插件 DLL 自检全 PASS，装载进 daemon 后也「看起来正常」——库挂上了、
对象数对了、探针 found=1，但一调用就废：

| 表现 | 真实原因 |
|---|---|
| `SubZpdStep` 恒返回 `PhaseFault(3)`，daemon 日志毫无异常 | 相位函数按名查 `KRSPollingDrivenZero_MapSearcher`（五条机件映射名）→ 本 DLL 那份是空 Element → `GetEleOrder(空, i)` AV |
| `SubAgentStart/Stop` 恒 false，而 Register/Post/Take 全正常 | `CallUMSByName` 用本 DLL 的 `UniversalMapSearcherElement`（空序）查表，恒找不到 |
| 子机 Create 成功但一步都泵不动 | 子机 `KRSPDZ_UMapSet` 挂的是本 DLL 的空 UMS |

**根因**：`UniversalMapSearcherElement`、`KRSPollingDrivenZero_MapSearcher`、
`ESMLibOrder/NameOrder`、`RecursionMapSuperIndex` 等都是**普通全局变量**，
不是进程单例。每个 DLL 各编译一份、各持一份副本；宿主进程初始化的只是它
自己那份。插件 DLL 那份从 `LoadLibrary` 起永远是空/零。

**修法（本轮已落地）**：每个插件库新增一条 **AttachHost** 原语，
在**第一次使用前**由宿主调用：

```cpp
// 顺序要紧：初始化会重建本 DLL 的 UMS 序，宿主视图必须在其之后挂上
bool XxxAttachHostFunction(Element& Domain, Element& Range)
{
    // ① 初始化本 DLL 自己的静态表
    InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);
    // ② 再把宿主的真表视图记下来（只共享 KeySpace/Size，绝不释放）
    HostUMS().Size     = Src.Size;
    HostUMS().KeySpace = Src.KeySpace;
}
```

配套：`SubZpdCreate` 在 `!HostUMSReady()` 时**明确返回 0 失败**，不静默降级——
空表的子机装配得出来却一步也泵不动，静默失败会让人以为是参数问题。

**形状判据要精确（易错）**：

| 结构 | 槽数 | 槽语义 |
|---|---|---|
| `UniversalMapSearcher` | **3** | `UMS_SuperIndex` / `UMS_Order` / `UMS_Parameter` |
| `UniversalMapSearcherOrder`（即全局 `UniversalMapSearcherElement` 本体） | **2** | `UMSO_Order` / `UMSO_Parameter` |

拿 3 槽判据去验 2 槽结构永远不过；且**不能**用「槽 0 的 KeySpace 非空」当
「已挂载」判据——槽 0 存的是序本身，可能是合法的空序。

**相位错误必须分类**（同一批踩出来的）：

```cpp
// SEH 只能捕 AV；引擎自己 throw 的 C++ 异常会穿过 __except 一路向上，
// 到 DLL 边界时 std::terminate 杀掉整个进程（无任何日志）。
__declspec(noinline) int PhaseSafe(Fn, Eng) {
    __try { Fn(EmptyElement, Eng); return 0; }
    __except (EXCEPTION_EXECUTE_HANDLER) { /* 按进入深度补解锁 */ return 1; }
}
__declspec(noinline) int PhaseGuarded(Fn, Eng) {
    try { return PhaseSafe(Fn, Eng); } catch (...) { return 2; }
}
```

Step 返回码据此区分 `Ok(0)` / `PhaseFault(1=AV)` / `PhaseThrow(2=异常)`。
混成一种会把「图空」和「真坏了」混为一谈——本轮最初就是靠这个分类才
定位到「不是图的问题，是静态表没初始化」。

**另一条同源坑**：`std::thread` 放在 `unique_ptr` 里，析构时若仍 `joinable()`
会调 `std::terminate` **直接杀进程**（`RC=127/139`，函数内一路打印正常，
`erase` 之后进程无任何输出即死，崩溃日志无记录）。凡「线程已自然退出」
的分支也必须 `join() + reset()`，不能只 `return`。

**验证配方**：
1. DLL 内自检跑「Create→Step→Destroy」，Step 必须是 `0`；
2. `dumpbin /exports` 与符号表实例 `CannedData` 清单**逐条比对**（漏一条即桥接不到，probe 显示 found=0）；
3. daemon 侧 `zpd.probe` 全 found=1；
4. 打包态再跑一遍——DLL 若漏进打包清单，**只在打包态复现**。

## 4. 常见坑

- **`DEM_Order` 是平铺序不是子序集**：`DllElementManager` 条目按 `midI*DEM_OrderSize + DEM_Information/DEM_ElementCategory/DEM_Element` **平铺索引**（`CoreKRSLoadElementTable:1913` 即此约定）；写成 `GetEleOrder(Order, midI*3)` 再对槽当子序 `GetEleOrder(槽, DEM_*)` 是把名流 buffer 当 Element 数组解引用——必崩（桥接首次运行即踩此坑）。同类平铺约定：UMS `UMS_Order`（键/Map 交替）、`BootstrapScriptPMapSet`。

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
- **dllexport 必须放在 Map 定义上**：`extern "C" { __declspec(dllexport) extern Q_A::Map X; }` 写在头文件只算声明——**定义处无 dllexport 则 DLL 导出表为空**，内核 `GetProcAddress` 取不到符号、解法节点 Map=null 即节点线程 `0xC0000005`。常量库范式：定义行直接写 `extern "C" { __declspec(dllexport) Q_A::Map X(&DomSet,&RngSet,XFunction); }`。验证：`dumpbin /EXPORTS <dll>` 必须列出未修饰符号名。

- **`CopySolutionLanguageContextDictionaries` 要求 Range 已是 SLCD**：它直接写 `Range[SLCD_Parameter]` 等槽位不做分配——对 null 槽调用即 AV。拷贝前必须先 `NewSolutionLanguageContextDictionariesFunction(EmptyElement, 目标槽)`（`BootstrapPrepareConstructItem` 产 `CurCtxDict` 即踩此坑）。`Read` 系函数返回的是条目 **SI 槽视图**（非整条目）；`Login` 签名是 `(语境信息元素, 字典)`（Domain=元素本体、Range=字典），与 `Select({信息,字典}→idx)`/`Put({idx,元素}→字典)` 的序偶域不同，勿混。

- **SLCD/SMRP/SMPP/SLM 判别只能用集测试，不可用尺寸启发式**：SLM 本身是 7 槽序偶，`GetEleOrderSize>=2` 永远成立——用尺寸区分"序偶域{SLM,字典} vs SLM 本体"或"SMPP vs SLM"都会误判后按错布局解槽 → AV。正确判别：`SolutionLanguageExplainManagerSetTest(Domain)`（SLM 本体）→ `SolutionLanguageContextDictionariesTest(槽)`（SLCD）逐级排除；SMRP/SMPP 判别用"槽[1]是否 SLCD"的结构特征（`Context_Base::ContextSourceDictionaries` 范式），不可为判别引 Bootstrap 库（分层反向依赖）。

- **`BootstrapBuildKeyedSolution` 键对布局自适应**：Domain=`{BCR, 键,SLM ×N, Engine, ACM, flags…}`，原硬编码 `FlagCount=size-17`（假定 6 键对+2 flag）对 21/23 元布局会错位（23 元时把键对误判为 flag → Engine/ACM 指针错 → 静默失败）。已改为**尾部连续 Bool 元素计数**（`BoolSetTest` 从尾向前数 APosted/BPosted/DispatchBusy/BuildBusy）——新增键对/flag 均无需改公式。CleanupStarted 跳过区间 `midK∈[1,3]`（dispatch/build/语境构造三键在收尾启动后不再构建）。

- **SI 编码是 bijective-256**：`UIntToSuperIndex(65628)` = `{FF,5D}`——`ff5d` 在 65558 登记表里**就是** 65628（`ff53`=65618 常量、`ff58`=65623），不是 SI(93)。看登记项 hex 时别按直觉反解；`ApplySubEESSuperIndex` 申请的新语境 SI 是 `Max+1` 的 UInt，与 KRS 对象 SI 编码同规则。

## 9. 解决方案知识化（Solution Archive）——结构规范与当前状态

> **严厉要求：脚本语言统一接受知识库脚本语言字典管理。**
> 任何知识库（内核库及全部插件库）所使用的脚本语言解决方案，**必须**
> 以归档意向性对象组的形式写入该库自己的 KRS，纳入其 ISID（意向性
> 超索引字典）区间管理；禁止"只在 `KRS\Data\KRS_Solution\` 放散文件、
> 运行时现编译"作为长期形态。具体要求：
>
> 1. **结构统一**：每方案照内核 65576 先例归档为 16 对象组（档案 + Info
>    + 前后双图对象 + 8 图数据 + 4 参数字典），档案槽固定占
>    `ISIOffset+40..47`，伴随对象自 `+48` 起。
> 2. **区间同步**：归档后 SIID 区间与首页 EmptyOrder 的 End 必须随
>    `LibEndSI` 动态推进——不得沿用 `ObjectEnd` 常量，否则挂载/扫描会
>    截断归档对象。
> 3. **加载统一**：运行侧一律 `SolutionArchiveReadFromFolder` 档案优先，
>    `.lan/.pi` 文件编译仅作开发期回落；路由表/引擎按档案 SI 键控，
>    不得在宿主代码里硬编码方案分支。
> 4. **新库准入**：新增知识库若在脚本中表达任何行为（含占位 echo/探针
>    方案），首个方案归档即其脚本语言字典管理能力的准入验收。

**审计结论（2026-10）**：除内核库外，Bootstrap/Constant/Context/Service 四库的
解决方案**此前均不受超索引字典管理**——脚本在运行时经 `CompileSolutionSLM`
从 `.lan/.pi` 文件编译，KRS 里只有基础对象（ISIMI/页/SIID/基础信息/映射符号表）。
内核库的"启动解决方案"（65576）是唯一先例：档案对象 → Info → 图/参数字典 →
CannedData 流，加载时 `DataConstruct*` 反序列化物化。

### 9.1 意向性结构（每方案 11 对象，照内核先例）

```
档案对象 { ShowStream(名流), SolutionInformationManager(39) → InfoSI }
Info 对象 { ShowStream, SBRQAFM(9) → 图SI,
            SRPI(11)/SLIPI(13)/SLOPI(25)/SRCI(15) → 参数字典对象SI }
图对象   { ShowStream, QAFMSMI(5)/QAFMSNSI(6)/QAFMSILI(7)/QAFMSDI(8)
           → 四件套 CannedData 对象SI }
数据对象 { CannedData(2) → 序列化流 }
```

**槽位常量**：档案 SI 固定占 `ISIOffset+40+i`（i=方案序号，照内核 65576=offset+40）；
其余 10 对象自 `ISIOffset+ObjectEnd+1` 顺序分配，写入器自动跳过 40..47 段。
SIID 区间与首页链 End 必须同步扩到最终对象 SI。

### 9.2 序列化/反序列化（Solution 库 `SolutionArchive.h/.cpp`）

| 流 | 序列化（结构→流） | 反序列化（流→结构） |
|---|---|---|
| MapInformation | `SolutionLanguageNodeOrderMapInformationToData` | `DataConstructSolutionLanguageNodeOrderMapInformation` |
| State | `...StateToData` | `...State` |
| InsideLink | `...InsideLinkToData` | `...InsideLink` |
| DomainParameter | `...DomainParameterToData` | `...DomainParameter` |
| Parameter | `SolutionLanguageParameterDictionariesToData` | `DataConstructSolutionLanguageParameterDictionaries` |
| Login/Logout | `LoginOutInformationDictionariesToData` ×2 | `DataConstructLoginOutInformationDictionaries` ×2 |
| Context | `SolutionLanguageContextDictionariesToData` | `DataConstructSolutionLanguageContextDictionaries` |

**模块 API**：`SolutionArchiveSerializeSLM` / `SolutionArchiveDeserializeSLM` /
`SolutionArchiveWriteObjects`（写 11 对象到库文件夹）/ `SolutionArchiveRead`
（EES 语境通道，**域必须 3 元 `{语境SI, 对象SI, EES}`**，遍历 SubEES 列表试读并缓存
语境 SI）/ `SolutionArchiveReadFromFolder`（库文件夹直读）。

### 9.3 踩过的坑（已修）

- **EES 读对象是 3 元域**：`{SI, EES}` 二元会越界崩溃；对象在 SubEES 语境里，
  EES 顶层项是语境本身。读不存在的语境/项抛 C++ 异常（可捕获）。
- **Read 返回视图**：读出的对象只能 `ZeroElementFunction`，`Release` 会释放
  EES 内部内存导致后续崩溃。
- **`EES[EESSubEES]` 是"每项 3 槽子序"列表**（`GetEleOrder(list,i)` 再取
  `SubEESSuperIndex`），不是平铺。
- **CannedData 质性必须用库偏移**：`ISIOffsetValue + CannedData`；全局
  `ISIOffset` 是内核库偏移，会导致 Select 失败。
- **读成功后 EES 索引可能重排**：遍历出的语境 SI 要缓存（CtxHint），后续直读。
- **新建 C++ 文件必须加 UTF-8 BOM**：否则 MSVC 按 CP936 解析中文注释，
  破坏后续语法（`extern Map` 报"缺少类型说明符"）。
- **页对象 EmptyOrder 流含"独立项 SI"前缀，与 SIID 格式不同**：
  `InformationToIntentionalityEmptyOrder` 的流格式 =
  `[count][独立项SI][{Begin,End}×count]`，而 SIID =
  `[count][{Begin,End}×count]` 无独立项。重写区间对象时两种格式
  不可混用——漏写独立项会使后续元素全部错位（曾把 Bootstrap 首页
  写成 SIID 格式 → 空序流损坏）。各库独立项取值不同：Bootstrap
  首页 = ISIMI(131072)，Context 首页 = 页对象自身 SI(589825)，
  重写前须先解码原流确认。
- **Context_Base 已补入 Q_A.sln**（项目 GUID
  `{B3C4D5E6-7F8A-4B9C-AD0E-1F2A3B4C5D6E}`）——此前不在 sln 中，
  只能直接编 vcxproj 产出 `Context_Base\x64\Release\` 三级深
  陷阱产物。改 sln 项目清单时同步检查 Constant/Service 同段。
- **源码与 obj 同秒时间戳会让增量构建跳过编译**：改完必须 `touch` 源文件，
  否则运行的是旧二进制（曾导致探针一直存在）。

### 9.4 双图结构（关键修复，已端到端验证）

**引擎执行的是后图（SL_SecoundMap），不是前图（SL_FirstMap）**：
`FstreamConstructSolutionLanguageExplainManagerMapFunction` 两次解析 `.lan`
（Bool=true→前图、false→后图）；`SolutionFactory`（`SolutionFactoryNewSolution`
等）读的是 **`SL_SecoundMap`**。只序列化前图 → 加载后节点为 0 → 引擎部署空解法。
必须照内核先例双图都存：

- Info 槽 `SBRQAFM(9)` → **前图对象**（`SL_FirstMap` 4 件套）
- Info 槽 `SARQAFM(10)` → **后图对象**（`SL_SecoundMap` 4 件套）
- **每方案 16 对象**：档案 + Info + 2 图 + 8 图数据 + 4 参数字典
- 12 条序列化流：前图 4 + 后图 4 + 参数 4
- **节点数校验读后图**（`SL_SecoundMap` 的 `SLNO_End`），前图可能为 0 属正常

**验证数据**（Service 库 7 方案）：后图节点数 3/4/4/4/3/3/23，
118 对象（6 基础 + 112 方案），引擎 `[PLAN] ... loaded from KRS archive nodes=N`，
ping→pong / echo / inspect.machine / inspect.qflow / unknown_op 全通过。

### 9.5 当前状态

- **生成器**：`ServiceKRSData.cpp` 的 `EnableSolutionArchive = true`——生成 112
  对象、区间扩到 [524288, 524406]。
- **加载**：`ServiceEngine.cpp` 的 `LoadPlanSLM` 优先 `SolutionArchiveReadFromFolder`
  （库文件夹直读，内核 `CoreKRSResolveKRSFile` 同构），失败回落 `.lan/.pi` 编译。
- **EES 语境通道**（`SolutionArchiveRead`）暂不启用：daemon 挂载物化不完整
  （只物化前 48 对象）且读后 EES 索引重排会使 SubEES 视图失效（读第 5 个对象即崩）。
  待修内核挂载/索引稳定性后再启用；当前文件直读已满足"受 ISID 管理 + 从库读"。
- **Bootstrap 库（已接入 2026-10-25）**：8 个自举脚本全部知识化——
  生成器 `Bootstrap_Base/h.cpp/BootstrapKRSArchive.cpp`
  （`Bootstrap_Base.exe gen-krs` 触发，见 `BootstrapTestMain`），
  档案段 `0x20000+40..47`（Loop/Initialize/Dispatch/Build/CleanupA/LogoutA/
  CleanupB/LogoutB），伴随对象自 `+48` 起（`+10..+39` 预留描述单元扩展区），
  128 对象、SIID/页对象区间扩到 `[131072, 131239]`、第二区间
  `{164096,164096}` 保留；加载侧 `Q_A_Start/h.cpp/Startup.cpp` 的
  `LoadBootstrapSLM`（档案优先+`PlanNodeCount` 校验+文件回落）。
  **Q_A_Start.exe 端到端验证通过**：8 方案全部
  `loaded from KRS archive nodes=N`（3/8/6/23/22/1/25/2），
  主循环正常收敛退出。
- **挂载完整性（已修 2026-10）**：`SystemLogin` 空洞容错修复后 118 对象全部
  物化进语境，`kbase.objects` 枚举完整（含 7 方案档案/Info/前后流图/四件套，
  名经段基址 ShowStream 查询显示）。前端知识库页可见全部脚本意向性对象。
- **Context 库（已接入 2026-10-25）**：`ContextConstructAssign` 知识化——
  生成器 `Context_Base/h.cpp/ContextKRSArchive.cpp`（在 `ContextTestMain`
  的 `ContextGenerateKRSData` 后自动执行；`Context_Base.exe` 直接跑即可），
  档案槽 `0x90000+40`=589864，伴随对象 `+48..+62`=589872-589886（16 对象组），
  SIID(589827)/页(589825) 单区间 EndSI 扩到 589886，后图 3 节点。
  加载侧：`Startup.cpp` 的 `LoadBootstrapSLM` 已**段参数化**
  （`ArchiveSI & 0xFFFF0000` 推导库文件夹与 ISIOffset：0x20000→Bootstrap_KRS、
  0x90000→Context_KRS），流水线 `ArchiveSIs[0]`=589864。
  Q_A_Start 端到端验证：`ContextConstructAssign loaded from KRS archive
  nodes=3`，全部 9 方案档案加载 + PASS。
  注：`Context_Base` 项目已补入 `Q_A.sln`（原缺失，仅能直接编 vcxproj）。
- **常量库无脚本方案**（纯符号/常量对象 458752-458757），无需档案化。
  `ServiceInspectContexts.lan/.pi` 是孤儿脚本——对应功能由
  `ServiceInspectContextsFunction`（C++ Map）直连实现，未部署为解决方案，
  不档案化。
- **Workshop 库（已接入 2026-10-25）**：`Workshop_Base` 为第 5 个插件库——
  私域偏移 `0xA0000`（655360-655365），登记链 65633-65637，私库
  `KRS\Workshop_KRS`。符号表实例 655365 挂 `MapTable`(76) 质性，
  仅含 `WorkshopVersion`（符号表勿混入未定义/未导出的符号名——
  GetProcAddress 失败会被桥接静默跳过但属无效条目）。挂载已端到端验证：
  `kbase.list` 见 `65633 工作坊知识库 ctx=7 objs=6`。
  **启动报告语义**：`Q_A_Start` 的 "N Entries, M Contexts Mounted" 中
  N = 65558 CannedData 帧内序列化登记项数（**不含内核自身**），
  M = 语境槽非空项数——5 插件库全挂载即 "5 Entries, 5 Contexts Mounted"
  （不是 6）；`kbase.list` 另合成内核行故显示 6 行。
  **陈旧 daemon 陷阱**：daemon 的 kbase.list 反映其进程启动时的挂载
  快照——登记文件更新后必须重启 daemon 才能看到新库，否则会误判
  "挂载失败"（本轮曾因此追查幻影问题数小时）。
- **Workshop 库脚本语言字典管理（已接入 2026-10）**：`WorkshopEcho`
  （`KRS\Data\KRS_Solution\WorkshopEcho.lan/.pi`，仿 `ServiceEcho`
  自包含结构）已按统一结构归档进 `KRS\Workshop_KRS`——档案槽
  `0xA0000+40`=655400，伴随对象 `+48..` 实际生成 655408-655422
  （16 对象组），生成器在 `WorkshopKRSData.cpp` 归档段调
  `FstreamConstructSolutionLanguageExplainManagerMapFunction` 编译为
  SLM 后 `SolutionArchiveWriteObjects` 落盘；页对象/SIID 区间末改由
  动态 `LibEndSI`（归档成功后 = `CursorSI-1`=655422）控制。
  **路由**：Service 路由表对象 524335 追加 `ws.echo → 655400`
  （写类路由条目），daemon 启动 `service routes loaded: 8 entries`，
  引擎经 ServiceRouteLoad 物化→捕获→BuildKeyed 部署入零轮询机问答
  流图并执行——`ws.echo` 端到端已验证（返回请求 payload 原样回显，
  走引擎非宿主，宿主 dispatch 无该 op 分支）。脚本源文件格式硬性
  要求：**无 BOM + LF**（BOM/CRLF 会令脚本编译器静默失败）。
- **Workshop W5 原语与宿主 op（已端到端验证 2026-10-25）**：DLL 导出
  扩到 11 Map（符号表对象 655365 同步 11 名）——新增
  `WorkshopSolutionCompile{lan流,pi流[,keep Bool]→{ok,fN,sN,err,slm}}`
  （keep=false 时 SLM 在 DLL 内释放）、
  `WorkshopSolutionArchive{offset,archiveSI,cursorSI,slm,name流,folder流→
  {ok,endSI}}`（**Domain[2] 是 in/out**：`SolutionArchiveWriteObjects`
  把推进后游标写回，最后占用 SI=写回值-1；成功后本函数自动扩页对象
  `offset+1` 与 SIID `offset+3` 的区间尾，**SLM 由本函数消费释放**）、
  `WorkshopRouteRegister{op流,archiveSI,flags→Bool}`（改写
  `Service_KRS/524335.txt`，同名幂等覆盖）、
  `WorkshopKRSCreate{folder流,offset,name流→Bool}`（新建数据型库
  4 管理对象+基础信息+空符号表+`_version.txt`，folder 已存在即拒绝）。
  宿主 op（ServiceDaemon dispatch）：`ws.sol.compile`（校验）、
  `ws.sol.archive`（编译+归档原子，档案槽自动分配 offset+40..47、
  伴随对象自 `SvcWsMaxSI+1` 起）、`ws.route.register`、
  `ws.kb.create`。**端到端验证**：compile→archive(655401+655423..437)
  →route.register(ws.testecho2)→重启后 38 对象随扩展 ISID 挂载、
  9 路由加载、`ws.testecho2` 经引擎执行回显成功。
  **三个实测坑**：① `SolutionArchiveWriteObjects` 的 `LibFolder+<SI>.txt`
  直拼不补分隔符——folder 参数必须带尾 `\`（归档 Map 已自规范化）；
  ② SIID/页对象流的 `count` 字段是**区间对数**不是 SI 条数
  （SIID=2*count，页=1+2*count），解析按流到末尾；
  ③ 跨模块堆纪律不变：Map 输出宿主侧一律 `ZeroElement` 不 `Release`，
  DLL 内部分配（SLM 等）必须由 DLL 内函数释放。
- **沙盒插件（`app/plugins/sandbox`，W4 已落地）**：
  `create/start/stop/reset/destroy/applyDraft/run/inspect/log` 命令 +
  `sandbox-state`/`sandbox-trace` SSE 事件。布局 `app/data/sandbox/<id>/`
  = `x64/Release/Service_Base.exe` + `x64/Debug/*.dll` +
  `KRS/`（排除 Obsidian/Adam/Eve/Test_KRS，~55M）+ 空
  `Service_Exchange` + `sandbox.json`。经
  `service-exchange.createClient({dir,exePath,spawnArgs:['--daemon','--sandbox']})`
  建独立客户端并 `kernel-adapter.registerSandboxClient(id,client)` 注册。
  **两个已修的前端 bug（复现即功能全失）**：
  1. `fs.cpSync` 的 filter **对根目录也生效**——`x64/Debug` 按
     `.dll` 过滤会把根目录 `Debug` 拒掉 → 插件 DLL 全失 →
     `WorkshopObjectLogin` 调不到 → `login_failed`；
     规则＝"目录一律放行，只对文件名过滤"。
  2. `listDaemons` 的 PowerShell `Get-CimInstance` 按系统 GBK 输出、
     node 按 UTF-8 解码——路径含中文（`前端网页`）即乱码 →
     `daemonPids` 漏报、`stopDaemon`/`daemonRunning` 失效；
     修法＝命令内 `[Console]::OutputEncoding=[Text.Encoding]::UTF8`。
- **遗留**：EES 语境通道稳定性（`SolutionArchiveRead`）；引擎并发
  请求节拍（并发 ws.echo 超时，串行正常——WindDown 收敛判定相关，
  属既有引擎行为非本库引入）。引擎启动 SEH 竞争已修：
  `SolutionReplaceKRSQuestionFlowMapFunction` 三层防御（入口结构
  校验/Index 槽空校验/固定数组上界守卫），8/8 启动无异常。

### 期九（2026-11-12）：问答流图 Pending/Untractable 「未染蓝」排查与修正

- **症状**：系统调试流图中挂起/占位节点看不出蓝色。
- **定位手法**：先验证数据侧再怀疑渲染——`sandbox.step` 回报
  `qflow.chains[].nodes[]{state,stateText,addr,ante,anteAll,inspire}`，
  投递占位 `MapActiveState=QN_Pending|0x100=0x103`（或 `Untractable|0x100=
  0x104`）→ `Raw&0x7` 查 `StateName[]` 得 `pending`/`untractable`。
  **持久 pending 取证法**：`task.post` 一个不注册的键（NoRouteTask），
  占位永不捕获 → 快照恒呈 `state=pending,inspire=1`。
  前端 `flowGraph` 透传 state，`stateKey` 小写归一 + `trauntractable`
  特例，`COLORS.pending=#2b63d9 / untractable=#9fd4ff`。
- **根因**：数据与色表均正确；卡片底色恒 `rgba(16,20,26,0.95)`，
  状态色只画 2px 虚线边框+标签文字——密集图里蓝色边框不可辨，
  与「整卡蓝色」的预期不符。
- **修复**（`web/js/flow-draw.js`）：新增 `hexA()`，pendFamily
  （pending/untractable）卡片以 `hexA(color,0.30)` 做半透明状态色
  填充，文字提亮 `#e6f1ff` 保对比；虚线边框+inspire 紫条保留。
- **验证**：打包后 `sys-debug.js`/`flow-draw.js` 与源 md5 一致；
  沙盒实跑：`NoRouteTask`→pending、CalcCompute→untractable+inspire
  均发射正确状态名。
- **残留/注意**：`PackDone` 骨架节点恒 `state='done'`（被摘除的占位）
  ——addr 复用（派生投递全落 addr 0）下 `NodeAt/OwnerOf/NodeMI`
  三件套会把非当前占有者的历史槽判为 done，属正确语义；
  若再有「该蓝不蓝」先抓一帧 qflow 核对 state 字段再改渲染。

### 期九-续（2026-11-12）：系统调试流图主轴切换 tb 模式

- **需求**：系统调试问答流图由「链横向展开+派生向下」改为
  「链向下展开+派生向右」。仅改前端渲染，后端 qflow 契约不动。
- **做法**：`flow-draw.js` 新增 `dir:'tb'` 链模式（`layout` 增 tb 分支、
  `render` 增 `rep&&tb`/`join&&tb` 边分支；普通边/箭头复用既有俯视
  竖直贝塞尔与向下箭头），`sys-debug.js` 切 `dir:'tb'`。
  `app.js` 问答流图页保留 `dir:'lr'` 不变（向后兼容，横向单链视图）。
- **tb 布局要点**：层=行（`y=y0+li*84`），层内节点左对齐横排按卡宽累计；
  链带按 graphs 顺序 `cursorX` 向右排；派生链 `y0=y0Of[parent]+anchorRow*84`
  （子链头与父占位**同行**），无锚回退 `padY+depth*48`。
- **边转置**：replace=占位右缘→水平向右入子链头左缘（同行直线/跨行肘折）；
  join=叶链末端左缘→水平左返至父后继列→垂直入其顶/底缘（vdir 上下选择）。
- **无 DOM 验证法**：node 里 stub `window={addEventListener}`+Proxy ctx +
  canvas 桩，`eval(flow-draw.js)` 后调 `FlowDraw.draw` 读 `__flowView.pos`
  断言坐标关系（同列/同行/右偏），不必起浏览器。

### 期九-续2（2026-11-12）：脚本调试区适配沙盒模式——独立沙盒 + 冻结自恢复 + 输出环路由

- **症状**：系统调试工作区落地后，脚本调试区不能正常工作。
- **定位手法**：`ide-panels.js` 的 `dbg.sandboxId='dbg'` 与 `sys-debug.js`
  `st.sandboxId='dbg'` 指向同一沙盒 daemon；`svc.py` 直连沙盒交换目录复现——
  `sandbox.load` 请求文件长期留在 `requests/`、`responses/` 无产出、
  `daemon_out.log` 的 `served op=` 停更 ⇒ 单线程分发器卡死在某个 op 处理器
  内部（请求未被认领文件才在；已认领未响应文件已删），任何后续 op 都排队。
- **根因（三处脱节）**：
  1. 两调试区共享 `dbg` daemon——系统调试的启发循环/捕获链/业务图残留
     与脚本调试的草稿引擎争抢同一分发器；`sandbox.load` 的
     `TeardownSandboxStepEngine` 若在节点线程/锁孤儿状态下挂死，
     分发器随之冻结，全 op 瘫痪。
  2. `debug-console` 插件直连 `service-exchange` 主 daemon——草稿在
     **沙盒进程**内跑 `WorkshopDebugOutput`，写的是沙盒进程内输出环；
     读主 daemon 环永远为空（`ws.debug.*` 各 daemon 进程独立一份）。
  3. 前端对沙盒调用无超时恢复——daemon 冻结只能靠等。
- **修复**：
  - `ide-panels.js`：`dbg.sandboxId` 改 `'script'`——脚本调试独占
    一个沙盒 daemon（与系统调试 `dbg` 并存互不拆引擎）；`sandbox.list/
    create/start` 原生支持任意 id，create 会 copyLayout 全副本。
  - 新增 `dbgRestartSandbox()`：op 调用**返回 null**（传输超时，区别于
    `ok:false` 内核已应答的确定性错误）→ `stop`（service.shutdown×2+
    stopDaemon 按 pid 强杀）→ `start` → 调用方重试一次；step 场景重启后
    `dbg.loaded=false` 提示重新载入（引擎随进程销毁）。
  - `debug-console/main.js`：`output/tail` 接 `{id}`——经
    `adapter.svc(id)`（sandbox 插件 `svcFor` 注册的客户端）路由到沙盒
    daemon；未注册按 `data/sandbox/<id>/` 目录约定 `createClient` 自建；
    `noSpawn:true`（输出环是内存态，daemon 不在读了也空）+ tail 失败静默
    返回空（1.5s 轮询场景）；无 id 仍走主 daemon（向后兼容）。
- **验证**：Node 直接 `require` 插件跑真链路——
  `create({id:'script'})→start→load(MathCase_UIntAdd)→step×6 finished`；
  `debug-console tail({id:'script'})` 命中沙盒 daemon（`served total=9`）；
  `ws.debug.output→tail` 同沙盒环回读一致（seq=1）。
- **残留/注意**：
  - daemon 分发器冻结的引擎层根因未除（疑 `TeardownSandboxStepEngine`
    等在飞节点线程/锁孤儿）——前端重启是唯一恢复手段，已自动化；
    `service-exchange` 客户端侧另有「连续 3 次快 op 超时→回收重拉」看门狗。
  - `warmDbg` 只保活 `dbg`——`script` 沙盒首次进入付冷启动
    （copyLayout+内核初始化 ~20-40s），之后常驻；有意不加第二常驻 daemon
    （单 daemon 长跑 ~4GB）。
  - `script` 沙盒曾出现一次 daemon 静默退出（served total=9 后消失，
    无 [FATAL]、无 exit 行）——死因未定位，靠 ensure+重启路径兜底。

### 期九-续3（2026-11-13）：单脚本调试弃用 sandbox.load，全量切启发流水线（loadTask）

- **症状**：脚本语言工作区单脚本调试「无法连接到沙盒」——续2 的独立
  script 沙盒+重启兜底虽在，但 `sandbox.load` 专用步进引擎路径本身
  仍是冻结/静默死亡高发区（TeardownSandboxStepEngine 在飞挂死=
  分发器冻结根因，属续2 残留项）；且与现行沙盒机制（启发循环+
  任务投递）不同源，衍生启发链无法接续。
- **定位手法**：API 层逐 op 复现（`sandbox.load/step/vars` 实测正常）
  ⇒ 非协议断裂；对照系统调试的 inspire.start→register→post→step
  序列在同一 script 沙盒验证可达（Result1=13）⇒ 机制错位而非连接问题。
- **根因**：`gSandboxStepEngine` 是共享槽位——`sandbox.load` 装专用
  草稿引擎、`inspire.start` 装启发循环引擎，`sandbox.step` 泵「当前
  安装者」。load 路径的引擎形态无捕获-构建-投递能力（启发节点断链），
  其 teardown/部署段是历史冻结源；前端仍调它即「连不上可用沙盒」。
- **修复**：
  1. `plugins/sandbox/main.js` 新增 `loadTask`：草稿写入 →
     `sandbox.inspire.start`（幂等重臂：teardown+qmap reset+清路由）→
     `task.register {name,stem}` → `task.post {count:1}` → 首帧 step 快照；
     每级 code!==1 即 `ok:false`+具体 err。`load` 命令保留未动（兼容）。
  2. `ide-panels.js`：`loadDebug`/`dbgDoReset` 切 loadTask；
     `dbg.solution` 固定草稿名 `_debug_draft`（payload.solution 是
     'DbgInspireLoop' 机件名，本地名优先）。
  3. 任务模式响应差异适配：`allotted` 只含机件节点（DbgCatch*）→
     波次/完成态改由 `qflow.chains` 主链（key=草稿名）状态推导
     （wait/tractable=在飞，success/processed/done=完成，pending 不动）；
     链节点 addr=启发引擎 QFM 槽位≠静态下标 → `renderDbgFlow` 映射
     统一走 `dbgNodeIdByAddr`（槽位+label 校验→标签回退），doneAddr
     双路记（原槽位+静态 id）；占位节点（label=任务名/inspire=1）
     无静态对应自然跳过。
  4. 超时恢复补全：loadTask/step/reset 的**内部 op 超时**
     （`ok:false`+err 含 timeout）与调用层超时（!r）统一走
     `dbgRestartSandbox`——此前只覆盖 !r 一路，内部超时只报错不重试。
  5. qflow 缺省时清空旧帧（对齐 sys-debug 恒赋值）。
- **验证**：干净 daemon 两轮连续 loadTask 收敛（pending→waiting→done→
  finished，vars=4 含 Result1=13）；无路由 post 孤儿 pending 场景
  下一代 inspire.start 自愈；exit→loadTask 重载正常；debug-console
  `{id:'script'}` 输出环路由正确；dbg/script 双沙盒并存互不影响。
- **诊断提示**：`--daemon` stderr 经 `_dup2` 落 `<cwd>/daemon_err.log`
  （[TDN]/[IST]/[REG]/[PQ] 在这），stdout 才进 spawn 重定向文件
  （[PDD]/[PDM] 在那）；沙盒 daemon 开诊断要 QA_DIAG=1 起进程
  （spawnDaemon 不透传 env，须手动起）。
- **残留**：`sandbox.load` daemon op 仍在但 UI 已不用（archive 场景
  仍可经 API 调）；派生启发链不在单脚本调试图着色（主链之外属
  系统调试视图）；`sandbox.load` 旧调用方（文档/测试）未迁移。

### 续4：script 沙盒未纳入预热——单脚本调试冷启动 ~20s（期三十四）

- **症状**：打包实例中「脚本语言调试」loadTask 长时间不返回；dbg 沙盒秒开。
- **根因**：`warmDbg` 只预热 `dbg` 沙盒（系统调试用）；单脚本调试走
  `script` 沙盒，daemon 仍是懒拉起——内核字典加载 8-20s 全额落在用户
  第一次点调试上。server `listening` 时 `host.activate('sandbox')` 已
  主动激活插件（预热定时器从服务启动就跑），缺的只是预热目标。
- **实测各阶段**（daemon 已热）：ping 0.2s / `sandbox.inspire.start` 3.2s
  （重臂=teardown+部署，loadTask 每次必付）/ register 0.2s / post 0.2s /
  step ~0.2s——**冷启动的唯一大头就是 daemon 内核初始化**。
- **修复**：`warmDbg` 泛化为 `warmSandbox(id)`，`warmTargets=['dbg','script']`；
  daemon 已活时再发一次 `sandbox.inspire.start`（noSpawn，失败下轮重试）
  预部署 DbgInspireLoop——把首次冷部署的字典/SLM 物化前置到启动期，
  用户侧只剩重臂成本。注意 flag 先置位再异步调、失败复位。
- **验证**：W4.51 实例实测 loadTask 3.6s、step×9 收敛（pending→占位
  重播种→0→13→0xFFFFFFFF→done）。`script/daemon.log` 的
  `served op=sandbox.inspire.start` 计数可确认预热命中。
- **注意**：`client.call` 须带 `noSpawn:true`——warm 路径语义是
  「已在跑才预热」，不能替用户路径承担 spawn 职责。

### 续5：调试面板「下一步/播放无反应」的浏览器侧复现法（期三十七）

- **铁律**：前端状态机问题不要只看 API——`pageerror` 只在浏览器里。
  用 Playwright headless 驱动真实 UI（导航→脚本页签→填 #ws-lan/#ws-pi
  →点 #ws-view-debug→点 #dbg-next/#dbg-play），监听 pageerror 堆栈 +
  拦截命令响应统计 null。
- **典型链**：payload 里混入 null 元素 → 渲染函数抛 TypeError →
  外层 async（loadDebug/dbgDoStep）中断 → `loaded/stepping` 状态卡死 →
  后续所有按钮「没反应」。修法两层：数据清洗（滤 null）+ 状态先落位
  （`dbg.loaded` 在渲染前赋值）+ 渲染包 try/catch。
- **Playwright 版本坑**：npx 缓存 `playwright-core` 与
  `ms-playwright` 浏览器版本不匹配时，直接给 `executablePath` 指向
  已装的 `chromium_headless_shell-<ver>/chrome-headless-shell-win64/*.exe`。
- **页面结构速查**：`.nav-item[data-view="workspace"]` → `#ide-tabs
  [data-tab="script"]` → `#ws-lan`/`#ws-pi` → `#ws-view-debug` →
  `#dbg-next`/`#dbg-play`/`#dbg-stat`/`#dbg-vars-list .dbg-var`。

### 续6：升级包后调试仍失效——缓存旧 JS + server 静默死亡（期三十八）

- **症状**：新版包内 JS/二进制都正确，但用户浏览器里调试仍「不能推进、
  取不到变量」。
- **两个根因**：
  1. **静态文件无 Cache-Control**：`server.js` 静态分支只写 Content-Type，
     浏览器按启发式缓存长期复用旧 `ide-panels.js`（旧版含 null 崩溃 bug）
     ——升级包形同无效。修复：静态响应加
     `Cache-Control: no-store, no-cache, must-revalidate`。
  2. **web server 静默死亡**：Node 15+ 对 unhandledRejection 默认退出，
     而 `server.js` 无任何进程级兜底——插件/SSE/请求路径任一异步异常即
     杀进程；沙盒 daemon 是 detached 会存活成孤儿，前端转 offline →
     调试面板无法推进、变量恒空，且无崩溃转储/事件日志可查。修复：
     `process.on('unhandledRejection'|'uncaughtException')` 记录到
     `webapp/app/data/server-error.log` 并保持存活；`sendJSON` 加
     `res.writableEnded` 与 try/catch（响应已结束二次 writeHead 会抛）。
- **判读**：`netstat :3789` 无监听 + 沙盒 daemon 仍存活 = server 已死
  （孤儿 daemon 是强指纹）；查 `data/server-error.log` 定位异常来源。
- **验证**：W4.55 打包实例 Playwright 压力（6 轮 重置→下一步×4→播放、
  3 次页面刷新）全收敛、server 存活、error log 为空。
- **用户侧操作**：旧缓存可能仍在浏览器里——升级后首次务必 Ctrl+F5
  硬刷新（no-store 只保证此后不再缓存）。

### 续7：重置按钮需即时重绘流图（期三十九）

- **症状**：点「重置」后流图仍保留上一次执行的完成态着色（绿/琥珀），
  直到 loadTask（~3-4s）返回才刷新。
- **修复**（`dbgDoReset` 开头同步执行）：清 `execSet/waveSet/doneAddr`、
  `qflow=null`、`i=-1`、`step=0`、`finished=false`、`_flowRefit=true`，
  立刻 `applyStep()` 重绘——节点回到 .lan 声明的初态；loadTask 返回的
  快照随后覆盖。变量面板仍按「保留至新捕获到达」策略不动。
- **验证配方**：Playwright 采样 `#dbg-flow-canvas` 绿色像素数 +
  `#dbg-stat`——重置前 308 绿/已执行 8-12 轮，点击后 250ms 内降到 86
  绿（图例底色）/已执行 0 轮，双环境（仓库树 + 打包）一致。

### 续8：轮次与问答流图绑定 + 播放卡顿优化（期四十）

- **症状**：①一次点「下一步」已执行轮次跳好几轮但图不推进；②播放/重置后
  播放有卡顿感。
- **根因**：`sandbox.step` 每调一次 = 引擎内部一轮泵（含捕获/构建空转），
  而 UI 直接把 `p.step`（引擎泵计数）当「轮次」显示；业务图状态只在特定
  泵才变化 → 轮次跑在图前面，中间多次泵既不可见又要各自渲染（DOM 重建 +
  画布重绘），表现为「点了没动/卡顿」。
- **修复**：
  1. **轮次=图推进**：`dbgChainSig()` = 主链节点状态集+finished；仅当签名
     变化才 `dbg.step++`（UI 轮次）；引擎泵计数另存 `dbg.engineStep` 仅作参考。
  2. **点击/播放绑定一步**：拆 `dbgPumpOnce()`（单泵、**不渲染**）与
     `dbgDoStep()`（泵到一次可见推进或完成，上限 24 泵，最后统一渲染一次）
     ——一次点击=图上前进一步，播放每轮=一次可见推进。
  3. **渲染降载**：`renderDebug` 按 `_listSig`（游标/finished/waveSet/execSet）
     跳过 `#dbg-list` 整段 innerHTML 重建；`renderDbgFlow` 按 `_drawSig`
     （节点状态+高亮）跳过画布重绘；载入/退出时清空两签名。
- **实测**（双环境）：载入后 已执行=0 轮；一次点击=1 轮且游标 0/6→2/6；
  播放 4-6 次泵收敛（每泵 47-143ms），已执行=6=6/6 步；6 轮压力
  （重置+步进+播放+刷新）全收敛无卡顿。

---

## 续9（期四十一）：脚本调试冷启动 3.6s → 0.35s——`loadTask` 默认 `attach=0`

### 改动
- `plugins/sandbox/main.js`
  - `loadTask({id, lan, pi, name, attach})`：`attach` 缺省 **0**，下发给
    `sandbox.inspire.start {attach}`；调用方传 1 可走完整挂接。
  - `warmSandbox(id)` 预部署按沙盒区分：`script` → `attach:0`，
    `dbg` → `attach:1`（系统调试要档案解法）。
- `web/js/ide-panels.js`
  - `dbg.attach`（默认 0）贯穿 `loadDebug` / `dbgDoReset`；
    载入成功重置 `dbg._attachTried=false`。
  - `dbgDoStep` 一次性回退：24 泵无推进 + `!finished` + `step===0` + `attach===0`
    + 未试过 → 置 `attach=1` 调 `loadDebug(false)` 重载后重试一次
    （`dbg.stepping` 需先置 false 以免递归被拦）。

### 效果（Playwright 真实点击 + op 计时）
| 场景 | 改前 | 改后 |
| --- | --- | --- |
| 首次进入调试 | 3625ms | **1051ms** |
| 重置（loadTask） | 2703-3040ms | **256-290ms** |
| 重置（端到端） | 3.4-3.7s | **~0.35-0.4s** |

### 诊断脚本（可复用）
- `dbg_lag_probe.js`：`addInitScript` 里包 `QAPluginHost.call` 计时 + rAF 长帧探测，
  输出每次进入调试/重置的 op 耗时表。判「卡顿=等待」还是「卡顿=主线程阻塞」
  （后者看 >120ms 长帧）。
- `probe_stage.py`：线程每 10ms 采样 `sandbox/<id>/x64/Release/daemon_err.log`
  新增 `[` 行，与 op 起止对齐 → 阶段时间轴。

---

## 续10（期四十二）：`loadTask` 切单 op + 附件兼容

- `plugins/sandbox/main.js` 的 `loadTask` 现在先调 `sandbox.loadTask`
  （`{name, stem, attach, count:1}`，timeout 150s）；`payload.code===1` 直接返回。
- **向后兼容**：返回 `unknown_op`（旧内核）时自动回退到原来的四步序列
  （inspire.start → register → post → step），前端无感。
- 前端 `dbg.attach` / `dbg._attachTried` / 一次性回退逻辑保持不变。
- 实测（双环境）：loadTask 86-244ms，UI 请求数 4→1；6 轮「重置→下一步×4→播放」
  全收敛，变量 `6/7 → 13 → 4294967295 → 释放` 正常。

---

## 期六十九：前端三处打包态缺陷（沙盒定位 / 方案关系图 / 知识库残缺）

在打包产物（`dist/Q_A_Service_W4.7x`）里操作前端时暴露的三个问题，成因
分属三个不同层次，都很容易在开发树里被掩盖。

### 一、脚本调试一直"初始化中"、启发任务无法替换执行

**症状**：前端脚本调试点开始后长时间停在初始化，播放/下一步不可用；
启发任务处看不到替换，也执行不下去。

**定位手法**：先分清是内核慢还是前端没把内核拉起来。直接用 `svc.py`
对同一份包发 `service.ping` + `sandbox.inspire.start`，实测：

```
service.ping             ok=True     0.2s
sandbox.inspire.start    ok=True     3.6s   code=1
```

内核只用 3.6 秒就完成初始化，而前端超时是 60 秒 —— 所以问题不在内核。
转向前端沙盒的**目录定位**。

**根因**：`plugins/sandbox/main.js` 的

```js
function repoRoot(appDir) { return path.resolve(appDir, '..', '..'); }
```

在开发树成立（`前端网页/app` → 仓库根），但在包布局里不成立：

```
<pkg>/x64/Release/Service_Base.exe      ← 真实位置
<pkg>/KRS
<pkg>/webapp/app/                       ← appDir
      ↑ 上两级是 <pkg>/webapp，那里既没有 x64 也没有 KRS
```

`copyLayout(repoRoot(appDir), dir)` 因此**复制不到任何东西**，沙盒里没有
`Service_Base.exe` → `startSandbox` 抛「沙盒不存在」/`warmSandbox` 静默
`catch {}` 放弃 → 前端表现为一直初始化。沙盒起不来，启发任务自然无法
替换与执行（第二个现象是第一个的后果，不是独立 bug）。

**修复**：按「`x64/Release/Service_Base.exe` 是否存在」探测候选根，而不是
猜层数：

```js
for (const c of [up2, up3]) if (fs.existsSync(path.join(c,'x64','Release','Service_Base.exe'))) return c;
for (const c of [up2, up3]) if (fs.existsSync(path.join(c,'KRS'))) return c;
```

**验证**：在包内以 `APP_DIR = webapp/app` 调用，解析结果为 `<pkg>`，
`exe`/`KRS`/`KRS_Solution` 三者均存在。

### 二、「全部解决方案问答流图视图」里看不到方案之间的关系

**症状**：视图能列出全部方案，但方案之间一条连线都没有。

**定位手法**：直接调后端接口，把数据打出来，别只盯前端画布：

```js
const d = await adapter.listSolutionGraphs();
// items = 94   edges = 0     ← 一眼看到问题在数据而非渲染
```

**根因**：边判定用的是「子的图1签名 ∈ 父的实现图签名集」，而这两个签名
在真实 `.lan` 里**永远不相等**：

```
父的投递节点签名   CalcPostKeyedTask|(2)|*
子的图1签名        CalcIntInit|(1)|*
```

签名编码的是「映射名 + 参数数量」，其中**不包含"投递了哪个任务"**。所以
94 个方案算出 0 条边。

**真正的关联在 `.pi` 的 String 绑定里**：

```
CalculatorStart.pi:  InitKeyA String CalcIntInit
投递节点 domain = "( Engine InitKeyA )"
  → 取首个非 Engine 的参数名 InitKeyA
  → 查 .pi 得字面量 CalcIntInit
  → 即子方案名
```

**修复要点**：
1. 方案归并时**保留 `.pi` 源码**（原先只存了 `pi: true` 布尔，源码被丢弃，
   这是信息在数据层就被截断的典型）；
2. 解析 `<stem>.pi` 里 `类型 == String` 的行成 `{参数名: 字面量}` 表；
3. 投递算子族（`CalcPostKeyedTask`/`CalcPostKeyedIf`/`BootstrapPostIf`/
   `BootstrapPostInspireQuestion`）节点取其 domain 首个非 `Engine` 参数名，
   查表得任务键，与子方案 stem 匹配成边。

**结果**：94 方案 → 9 条边，且全部通过一致性校验：

```
CalculatorStart → CalcIntInit / CalcIntInitB / CalcCompute
CalcIntAdd / Sub / Mul / DivBody / ModBody → CalcResultForm
CalcIntEmpty → CalcResultError
```

**两条弯路（都实测过，记下来避免重走）**：
| 尝试 | 结果 |
|---|---|
| 只把状态域从 `Pending/Untractable` 放开到全状态 | 306 条边**全部**指向 `AssistEcho`，命中节点全是 `CopyElement`（每个方案都有的通用节点）→ 塌缩 |
| 用算子族筛承载槽但仍比签名 | 仍是 0 条边，因为签名里没有任务键 |

**判据沉淀**：判断"方案 A 是否向方案 B 提任务"，看的是**投递算子的
参数绑定值**，不是节点状态、也不是节点签名。

### 三、正式知识库长期残缺，只有开发沙盒副本是完整的

**症状**：用仓库/包内 `KRS/` 建沙盒，捕获链在 `DbgCatchKeyedPending`
处 `0xC0000005` 崩溃，S4 全部 `post-fail`；换开发树沙盒的 KRS 就正常。

**定位手法**：逐库比对**归档对象数量**（不是目录是否存在）：

```
Assist_KRS        3  vs  99
MathInit_KRS      3  vs 142
Math_KRS          2  vs  93
Service_KRS       9  vs 137
```

**根因**：这些库的归档对象只存在于 `前端网页/app/data/sandbox/dbg/KRS/`
（开发沙盒副本），而该目录被 `.gitignore` 排除，`git ls-files` 计数为 0。
仓库正式目录长期只有 `merged.txt` 和手册。

后果远超"少几个文件"：`Math_KRS`/`MathInit_KRS`/`Service_KRS` 是数学系统
挂接与服务路由的基础，缺失后沙盒启动即崩 —— 这正是"只有开发环境能跑通"
的根源。

**修复**：把沙盒副本中的归档对象补回 `KRS/<库>/`。

**验证**：补齐后包内沙盒不再崩溃，S4 恢复多数用例通过。

**残留（重要）**：即使补齐归档对象，**直接用包内 KRS 新建沙盒仍会崩**，
而用开发树沙盒 KRS 正常。两者归档对象数已完全一致，差异只剩下
沙盒目录里的历史运行产物（开发沙盒另有 `Bootstrap_Base.exe`、
`Workshop_Base.dll` 等）。也就是说 `copyLayout` 的最小布局
（只复制 `Service_Base.exe`）可能不足以支撑捕获链，这一点尚未定论，
需要下一步单独验证。

### 四、方法论

1. **"前端卡住"先量内核**：用 `svc.py` 直接打同一份包，把前端超时与内核
   耗时分开看，避免在前端瞎找。
2. **"画不出来"先取数据**：`edges=0` 是数据层事实，比在画布上猜快得多。
3. **"只有开发环境能跑"要查数据完整性**：把 `git ls-files <dir> | wc -l`
   与目录实际文件数对比，能立刻暴露"只存在未入库副本"的问题。

### 3.23 子智能体独立性的分层与「独立 EES」硬边界（期七十六·三）

**分层判据一句话**：**「世界状态」必须独立，「代码能力」必须共有。**

| 层 | 归属 | 理由 |
| --- | --- | --- |
| 总元素环境检索器 EES | **独立** | 它是智能体的世界；共享世界就不成其为两个智能体 |
| 零轮询机本体 | **独立** | 同上 |
| 知识库语境 | **独立** | 默认私有；共享必须走显式通道 |
| 私有映射集 `KRSPDZ_PMapSet` | **独立** | 「我这个智能体的扩展」，天然不可共享 |
| 通用映射检索器 UMS | **共有** | 静态库/插件符号是**代码能力**，不是世界状态 |

判别法：**「子机读到它，会不会让子机以为世界是父机的？」** 会 → 独立；
不会（纯登记/能力） → 可共享。

**为什么 EES 共享在结构上不成立**（不是"不方便"）：
`LoginElementEnvironmentSearcher` 是写操作。共享时子机新增键宿主立即可见、
子机的子知识库语境会污染宿主 `kbase.list`/`inspect.contexts`、
一方 `Logout` 让另一方地址悬空。

**为什么 UMS 必须共有**：独立则子机连 `ImGuiInit` 都调不到；更致命的是
`SubAgent → SubZpd` 这类跨库转调按名解析会永远对不上。

### 3.23.1 `KRSPDZ_PMapSet` 是两槽结构（易错）

```
KRSPDZ_PMapSet = { 槽0: 键Map 平铺序 {键名流, Map视图}×N
                   槽1: { KRSPDZ_PMapSet_Select } = 私有选择 Map 元素 }
```

把槽 0 当整个结构 churn（`GetEleOrder(PSet, i)` 直接遍历），会把槽 1 的
Map 元素当键名流解引用 → **daemon 静默挂死**：请求已认领、无响应、
无崩溃日志、进程仍存活。正确做法是只替换槽 0，槽 1 原样保留（它是视图，
动了会摘掉引擎的选择器）。

### 3.23.2 独立 EES 的硬边界（本轮实证：两轮都失败）

看似「照抄宿主 `MainInitializeFunction` 五步」即可，实际卡在
**8Bit 自举引用**（`SubEES_8Bit_Code` 的 8 条）：

| 引用 | 值是什么 | 独立 EES 时的问题 |
| --- | --- | --- |
| `Quote_ElementEnvironmentSearcher` | **EES 本体** | 深拷贝 = 自引用递归（指数膨胀/栈溢出）；改视图则引擎读回时拿到半成品 |
| `Quote_PollingDrivenZero` / `Quote_AddressCreaterManager` 等 | 引擎对象 | 子机新 EES 里对应对象**尚不成立**，引擎取回后直接解引用 → segfault |
| `Quote_CoreKRSManager` / `Quote_CoreKRSDictionaries` | 装配信息 | 这些**可以**共享（不构成世界状态） |

两次失败的指纹都是 **`Create` 阶段直接 segfault、自检第一项即崩**：
- 第一次用 `CopyElementFunction` 深拷贝引用值；
- 第二次改 `|=` 视图，仍崩。

**结论**：独立 EES 属**引擎层契约**问题——必须先明确「每条 8Bit 引用在
子机语境该指向谁」以及「引擎读回时如何容忍子机尚无对应对象」。
插件侧单方面兜不住，不要在这条路上反复试。

### 3.23.3 插件侧可安全落地的独立性部分

| 原语 | 说明 |
| --- | --- |
| `XxxAttachHost` | 把宿主 `UniversalMapSearcherOrder`（**2 槽** Order/Parameter）视图交进插件 DLL；先跑 `InitializeStaticEnvironmentElementFunction`，再挂视图（顺序反了会被冲成空序） |
| `SubZpdPrivateMap` | 走两槽结构的槽 0，只追加 |
| `SubZpdListContexts` | 让「子机看到了哪些语境」可查——**没有它独立性无法验证** |

**验收要点**：私有映射注册后宿主 UMS 必须查不到；通用映射必须仍可解析；
`Status` 里 `SubEES` 计数可作独立性的可观测点。

### 3.24 子机构造必须照抄内核 `MainInitializeFunction` 的**顺序**（期七十六·四）

**结论：不能自己发明装配顺序。** 内核建「第一个零轮询机」的代码在
`Fast_CMD/h.cpp/Initialize_CMD.cpp` 的 `MainInitializeFunction`（约 43~245 行），
是一条**严格有序、所有权明确**的链，子机必须逐条对齐：

```
1) NewKRSPollingDrivenZero            → 引擎骨架
2) ConstructThreadMap + Set           → 线程映射
3) NewQuestionFlowMap + Set           → 业务图
4) SetUniversalMapSearcher(宿主UMS)   → 通用映射【共享】
5) ConstructRecursionFlowMap          → 机件图【独立】
6) NewAddressCreaterManager           → ACM【独立】
7) NewElementEnvironment + LoginMap + PutEESEnvironment
8) New8BitSearcher + LoginMap8BitSearcher + 0号子检索器
9) NewLexOrderEES + 词序子检索器
10) 8Bit 自举引用（**必须最后**，见下）
11) ConstructEESMap + SetKRSPDZ_EESFunction   → 引擎回挂 EES
12) PutRef(Quote_PollingDrivenZero, Engine)   → 值就是**引擎本体**
13) PutRef(Quote_CoreKRS*, 宿主 Environment)  → 【共享】
```

**顺序为什么不能反**（上一版在 `Create` 阶段 segfault 的真因）：
`Quote_PollingDrivenZero` 的**值就是引擎本体**。若先把 EES 建完、再建引擎，
这条引用拿到的是空值；引擎后续按该引用取「自己的零轮询机」时解空指针。
同理 `Quote_AddressCreaterManager` / `Quote_FirstContextSuperIndex` 都要等
对应对象建好才能 Put。

**两条所有权细节**（照抄即可，别自己"修正"）：
- `PutEESEnvironmentFunction(Domain, EES)` 会把 `Domain[0]` 移走
  （`&= GetEleOrder(Domain,0)`），所以之后 `Quote_ElementEnvironment`
  拿到的是空 Element —— **内核原本就是这样**，不要试图"修好"。
- `PutElementEnvironmentSearcherFunction` 内部对 `Domain[2]` 也是 `&=`
  （视图，不深拷贝）。改成 `CopyElementFunction` 会把 EES 本体自引用深拷贝
  → 指数膨胀/栈溢出。

### 3.24.1 未解阻塞：独立 EES 在 daemon 下挂死（下次接手的首要假设）

| 环境 | 结果 |
| --- | --- |
| 独立 exe（`ZeroPollingRun_Base.exe --no-gen`） | 自检 **15/15 PASS**，`Create/Status/Step/Start/Stop/Destroy` 全绿 |
| daemon（`zpd.selftest`） | **请求已认领、无响应、无崩溃日志、进程存活** = 挂死 |

**首要假设（未验证）**：daemon 侧 Environment 是经服务类型包**深拷贝**传进来的
临时对象，op 返回即释放。`AssembleSubEngine` 把 `PutRef(Quote_CoreKRS*,
宿主 Env 的槽)` 存成**视图**进子机 EES —— 调用返回后这些视图全部悬空，
后续相位访问即挂死。独立 exe 里 Environment 活在 `main` 作用域，所以不复现。

**验证配方（成本很低，先做这个）**：在独立 exe 自检里，于 `Create` 之后
**显式释放** Environment，再调 `Step`。
```
创建 Env → Create 子机 → ReleaseElementFunction(Env) → Step
```
若挂死 → 假设成立。修法：像 `HostUMS()` 那样把四个共享项**拷进 DLL 静态持有**
（或由 `AttachHost` 一并交接），而不是引用调用方的临时。

**另一条待查**：`zpd.selftest` 里独立段曾出现"加了就挂死、去掉就好"，
与上述假设同源（那段会额外触发一次 EES 语境查询）。

### 3.25 共享通道实现踩到的 bad-free：`Element` 成员不能存外来视图（期七十六·五）

**症状**：`service.ping` 一次请求就出现 **16 条** `[MF] bad-free kind=FOREIGN`
（`size=4294967296`、`magic=0`），但功能全部正常、进程不崩。

**定位手法（二分，很见效）**：

1. 零请求启动 daemon → `grep -c bad-free daemon_err.log` = **0**
2. 发一次 `service.ping` → **16**
   → 随「一次请求」成批出现，说明在某个**响应路径**里，不是业务逻辑
3. 用 `git stash push` 换回 HEAD 的 DLL 重测 → **0**
   → 确认是本轮引入，不是既有基线
4. `grep -B6 "bad-free" daemon_err.log` 看栈帧 + `size/magic`：
   `size=4294967296` 是垃圾值 → 典型的「把某结构体字段当 Element 解引用」

**根因（本轮实证）**：把宿主 EES 存成 `SubZpdEntry` 的 **`Element` 成员**：

```cpp
struct SubZpdEntry {
    Element HostEES;   // ← 错
};
Entry->HostEES.KeySpace = GetEleOrder(Env, Environment::EES).KeySpace;
```

`Element` 的析构会 `delete[] KeySpace`，而这里指的是**宿主的全局材料**
→ 释放外来内存 → `kind=FOREIGN`。

**修法（两层，都要做）**：

1. **成员改裸指针**：`char* HostEESKS; unsigned HostEESSize;`
   裸指针不会被析构自动释放。
2. **局部视图用完必须 `ZeroElementFunction`**：

```cpp
Element HostEesView;
HostEesView.Size = E->HostEESSize;
HostEesView.KeySpace = E->HostEESKS;
Element& Item = GetEleOrder(HostEesView, EESSubEES);
// … 用 Item …
ZeroElementFunction(EmptyElement, HostEesView);  // ← 必须
```

这是同一个坑的第二个入口：局部栈对象作用域退出即析构。

**同类高危写法（本轮还留着的）**：`SubZpdPrivateMap` 里

```cpp
Element& Wrap = GetEleOrder(E->Engine, KRSPDZ_PMapSet);
ReleaseElementFunction(EmptyElement, Wrap);   // ← 释放引擎内部材料
```

`GetEleOrder` 返回的是**引用**（引擎自己的缓冲），对它 `Release` 与上面的
`HostEES` 是同一类错误。应改为只 `Zero` 或原地改写，**不能 Release**。

**通用判据（记牢）**：

> `GetEleOrder(...)` / `GetElementEnvironmentSearcher(...)` 拿到的多半是
> **引擎内部材料的引用或视图**。对它们只能 `ZeroElementFunction`
> （清本地字段），**永远不要 `ReleaseElementFunction`**（会 `delete[]`）。
> 只有自己 `New*ElementFunction` / `CopyElementFunction` 造出来的才能 Release。

**验证配方**：

```
启 daemon → ping → grep -c bad-free x64/Release/daemon_err.log   # 必须 0
```

注意 daemon 的 stderr 被 `_dup2` 重定向到 **`x64/Release/daemon_err.log`**，
不是启动命令里 `>` 的那个文件 —— 排查时别读错日志（本轮因此多绕一轮）。

### 3.26 共享通道两条：`ShareContext` 通、`MountKRS` 卡在内核登录路径（期七十六·五）

**已实测（daemon 下 `zpd.selftest`）**：

| 原语 | 结果 | 证据 |
| --- | --- | --- |
| `SubZpdShareContext` | **通过** | `sharectx:ctx=3 -> ok` |
| `SubZpdMountKRS` | **AV** | `[MK] enter` → `[MK] domok` → `[MK] found E=-4` → `[GV] av=addr=FFFFFFFFFFFFFFFF write=0` |

两条原语都在 DLL 导出表里（`dumpbin /exports` 各 13 条），也都在符号表实例里，
所以不是桥接问题。

**`MountKRS` 的崩点**：`LoginSuperIndexSubEESMapSetFunction` +
`SystemLoginIntentionalitySuperIndexDictionariesFunction` 这条内核登录路径。
AV 地址是 `0xFFFFFFFFFFFFFFFF`、`write=0` → 读到了一个全 1 指针，
典型是 `DictSI`（调用方给的 ISID 超索引流）在这里被当成完整 ISID 结构解引用。

**关键判据（省下弯路）**：`LastError` 恒为 0 说明函数在**设置错误码之前**
就抛/崩了。所以「每个提前返回点给不同错误码」这个习惯很值——
本轮正是靠它排除掉「域槽不足 / ISID 为空」两种可能。

**`ShareContext` 能通的差别**（可作 `MountKRS` 的参照）：
它只做 `ApplySubEESSuperIndex` + `LoginSubEESEES`（挂一个**已存在的**
SubEES 项），不碰 ISID 登录；`MountKRS` 多了一步 ISID 登录，正是那一步崩。

**下一步建议**：照 `CoreKRSMountKRS`（`Dictionaries_CMD.cpp`）里内核自己的
写法核对 `DictSI` 的形态——内核传进去的是**已解码的 ISID**，不是「超索引流」。
若确实如此，`MountKRS` 的 Domain 应该收 `{句柄, 库登记 SI(UInt)}`，
由本库自己读出 ISID，而不是让调用方传流。

### 3.26.1 一个容易误判的既有问题：`zpd.selftest` 处理器自身的 bad-free

- 零请求启动 daemon：`grep -c bad-free daemon_err.log` = **0**
- 发一次 `service.ping`：HEAD 与 WIP 版**都**是 **0**
- 发一次 `zpd.selftest`：HEAD 与 WIP 版**都**是 **16~17**

→ 这 16 条来自 daemon 侧 `zpd.selftest` **处理器自己**（它拼装
`Element` 数组 / `Pack` 时对某些视图做了深释放），**不是** ZeroPollingRun
DLL 引入的，也不是本轮引入的。用 `git stash` 换 HEAD DLL 对照可一次确认。

**教训**：怀疑「本轮引入」之前，先做一个「ping 对照」——
如果连 ping 都有，问题在通用响应路径；如果只有某个 op 才有，
就锁定在那个 op 的处理器里。日志要清空再测，否则数的是历史累积。

**最终交付状态（W4.94）**：`SubZpdMountKRS` 已从**代码 / 导出表 / 符号表
三处全部移除** —— 留着一个会 AV 的入口比没有更坏（调用方无法预判）。
`SubZpdShareContext` 单条交付并双环境验证通过。

**移除一个原语要同步的三处**（漏一处就会 probe 误报 found=0）：
1. `ZeroPollingRun.cpp` 的 `extern "C"` 导出行
2. `ZeroPollingRun.h` 的声明
3. `ZeroPollingRunKRSData.cpp` 的 `kSymbols[]` 清单
移除后**必须** `rm -rf KRS/ZeroPollingRun_KRS` 再跑 `--gen-only` 重生成，
否则 merged.txt 里仍留着旧符号名（`<SI>.txt` 被 gitignore，以 merged 为准）。

### 3.27 `MountKRS` 的 AV 根因已定位到 API 契约层（期七十六·六）

**上一轮猜的方向是对的，但还差一层。** 逐行读内核后确认：

```cpp
// Fast_CMD/h.cpp/Dictionaries_CMD.cpp  CoreKRSMountKRS(:2727)
static void CoreKRSMountKRS(Element& Domain, Element& ISID, Element& ContextSI)
{
    ApplySubEESSuperIndexFunction(...);
    ...
    GetEleOrder(ParaOrder, 1) |= ISID;                       // ← 传的是 ISID
    SystemLoginIntentionalitySuperIndexDictionariesFunction(ParaOrder, ...);
}
```

而 `SystemLoginIntentionalitySuperIndexDictionariesFunction`
（`Intentionality_Manager.cpp:2574`）第一件事就是：

```cpp
Element& LoginOrder = GetEleOrder(GetEleOrder(Domain, 1), ISID_Order);
```

即**把 `Domain[1]` 当完整的 ISID 结构**，直接取它的内部槽 `ISID_Order`。
所以：

| 传入 | 结果 |
| --- | --- |
| 裸超索引（3 字节流） | `GetEleOrder(3字节, 1)` → 越界 → AV(`addr=0xFFFF...FFFF`) |
| 完整 ISID 结构 | 正常 |

**内核那侧 `ISID` 是怎么来的**（`CoreKRSResolveKRSFile:2642`）：
读库字典对象 → 取 `CannedData` 槽 → `InformationToIntentionalitySuperIndexDictionariesFunction`
解码成 ISID。所以调用方**从不传超索引，传的是解码后的结构**。

### 3.27.1 本轮按此对齐后：AV 消失，但换成**挂死**

按上述结论重写 `SubZpdMountKRS`：Domain 改收**库字典对象 SI**，
本库自己 `Read → CannedData → 解码 ISID → 建语境登录`。
编译通过、独立 exe 自检 12 项 PASS，但 daemon 里
**请求已认领、无响应、连 `service.ping` 都不回**（`RC=124` 超时），
且 `daemon_err.log` 无 `[GV] av=` 记录 —— 是**阻塞**不是 AV。

**下一步该查（未做）**：`SystemLoginIntentionalitySuperIndexDictionariesFunction`
内部会 `NewFstreamFunction` 并按目录映射读 `<SI>.txt` 落盘文件
（`IntentionalitySuperIndexToTxtAddress`）。子机语境不在
`LoginKRSFolderDictionaries` 的目录映射登记里 → 它可能阻塞在文件打开上。
内核之所以没事，是因为 `CoreKRSMountKRS` 之前**已经调过**
`LoginKRSFolderDictionaries`（登记整个偏移段 `[Offset, Offset+0xFFFF]`）。

**结论**：`MountKRS` 不是「传对参数」就能成的单点问题，它依赖一条
**目录映射登记前置**：
1. `LoginKRSFolderDictionaries({起SI, 止SI, 文件夹})` 先登记该库段；
2. 再 `SystemLogin...Dictionaries`（此时文件路径才解析得出来）。

这条前置在内核里由 `CoreKRSEnsureKRSContext` 统一完成，插件侧要自己补。

### 3.28 `MountKRS` 挂死的**决定性根因**：合并库不走 `SystemLogin` 路径（期七十六·六）

上一轮说「可能阻塞在文件打开」，这轮已确证，而且根因比"缺目录登记"更根本：
**`SystemLoginIntentionalitySuperIndexDictionariesFunction` 是给散文件库用的**，
合并库（`merged.txt` 单文件）根本不走它。

**两条并列的挂载路径（内核自己也是分开的）**：

| 库形态 | 内核用的函数 | 数据来源 |
| --- | --- | --- |
| 散文件 `KRS/<Lib>/<SI>.txt` | `CoreKRSMountKRS(Domain, ISID, Ctx)` → `SystemLogin...Dictionaries` | 按目录映射**逐个读文件** |
| 合并 `merged.txt` | `CoreKRSMountKRSMerged(Domain, Records, Ctx)` | 把已读入的**记录序**逐条 `Login`+`Put`，**不碰文件** |

`CoreKRSEnsureKRSContext:3198` 就是这么二分的：

```cpp
if (!NullElementSetTest(MergedFileAddress, NullElementSet)) {
    CoreKRSMountKRSMerged(Domain, MergedRecords, NewContext);   // ← 合并库
    ...
}
else {
    CoreKRSMountKRS(Domain, ISID, NewContext);                  // ← 散文件库
}
```

**实证依据**：`KRS/Constant_KRS/` 下**只有 `merged.txt`**，没有任何
`<SI>.txt`（`ls 458755.txt` → No such file）。所以拿它调
`SystemLogin...` 必然卡在读不到那一堆文件上——表现为「请求已认领、
连 ping 都不回、无 `[GV] av`」，正是**阻塞**而非崩溃。

**合并库路径要点（`CoreKRSMountKRSMerged`，:2501~2537，可以直接照抄）**：

```cpp
ApplySubEESSuperIndexFunction(EES, ContextSI);            // 1 新语境号
NewSuperIndexSubEESDefaultParameter + NewSuperIndexSubEES;
LoginSuperIndexSubEESMapSetFunction + LoginSubEESEES;      // 2 建子检索器
for (Rec : Records) {                                     // 3 逐记录注入
    LoginElementEnvironmentSearcherFunction({ContextSI, Rec[0]}, EES);
    PutElementEnvironmentSearcherFunction({ContextSI, Rec[0], Rec[1]}, EES);
}
SortElementEnvironmentSearcherFunction(EmptyElement, EES);  // 4 排序
```

注意它**不需要 ISID**，直接吃 `{SI, 对象}` 记录序——所以我上一版
费劲解码 ISID 的方向对合并库是多余的。

**记录序从哪来**：`CoreKRSReadMergedFile(FileAddress, Records)`（:2392），
把 `merged.txt` 读成记录序；用 `CoreKRSReleaseMergedRecords` 释放。

**下次的正确做法**：

1. Domain 收 `{句柄, 库文件夹地址流}`（或句柄 + 库登记 SI，由本库解析文件夹）；
2. 拼 `merged.txt` 全路径 → `NewFstream` 读记录序；
3. 照 `CoreKRSMountKRSMerged` 四步注入子机 EES；
4. 收尾 `CoreKRSReleaseMergedRecords`。

**通用教训（值得记住）**：
> 内核里凡是「有两套路径」的地方（散文件 / merged），插件侧照抄时**必须
> 两条都抄或明确只支持一种并显式拒绝另一种**。只抄一套、拿另一种形态去跑，
> 结果不是报错就是静默挂死——因为错误处理是按另一套写的。

### 3.29 `MountKRS` 的 `lasterror=0 / ctx=0` 落点：`Max+1` 溢出（期七十六·六，**强假设，未验证**）

上一轮停在 `lasterror=0` 且 `NewCtx=0`——流程走完全程却没拿到语境号。
本轮读了 `ApplySubEESSuperIndexFunction`（`ESM_Manage/h.cpp/EES_Base.cpp:248`）
的完整实现，得到一个**能完整解释该现象**的机制，记下来给下次验证：

```cpp
bool ApplySubEESSuperIndexFunction(Element& Domain, Element& Range)
{
    unsigned int Max = 0;
    for (每一项 SubEES in Domain.EESSubEES)
        SuperIndexToUIntFunction(该项.SubEESSuperIndex, UIntElement);
        if (GetUIntElement(UIntElement) > Max) Max = GetUIntElement(UIntElement);   // ← ①

    // 扩容 +1，新项建 3 槽
    ...
    GetUIntElement(UIntElement) = Max + 1;                    // ← ②
    UIntToSuperIndexFunction(UIntElement, 新项.SubEESSuperIndex);
    UIntToSuperIndexFunction(UIntElement, Range);             // ← ③ Range 是**超索引**
}
```

**假设链**：
1. ① 对每个既存 SubEES 项调 `SuperIndexToUIntFunction` 取 Max。
   若某一项的 `SubEESSuperIndex` 是**空元素**（`Size==0` / `KeySpace==nullptr`），
   该解码可能产出 `UINT_MAX`（或超大值）→ **`Max` 被污染成 UINT_MAX**。
2. ② `Max + 1` 在 `unsigned int` 上**溢出回 0**。
3. ③ `UIntToSuperIndexFunction(0, Range)` 得到的超索引解码回来仍是 **0**，
   于是 `SuperIndexToUIntFunction(ContextSI, UOut)` → `NewCtx = 0`。

这与实测**完全吻合**：`lasterror=0`（没走任何提前返回分支）、`ctx=0`。

**为什么会存在空 SuperIndex 的项**：本库 `BuildOwnEES` 建了两个子检索器——
0 号系统语境、词序子检索器。如果其中任一项的 `SubEESSuperIndex` 没被正确填上
（例如 `LoginSubEESEES` 走的是"命中既存槽"分支、只填 Ele/Map 而不填 SuperIndex），
该槽就留空。**这是最值得先查的一处。**

**下次的最小验证（成本极低，别改 daemon）**：
在 DLL 自检里（独立 exe，stderr 直通）加一段：

```cpp
Element Ctx;
ApplySubEESSuperIndexFunction(E->OwnEES, Ctx);
Element U; NewUIntElementFunction(EmptyElement, U);
SuperIndexToUIntFunction(Ctx, U);
printf("apply: rangeSize=%u ctxUInt=%u\n", Ctx.Size, GetUIntElement(U));
// 再把 OwnEES.EESSubEES 每项的 SubEESSuperIndex.Size 打出来
```

- 若 `ctxUInt == 0` 且某项 `SuperIndex.Size == 0` → 假设成立；
- 修法：`BuildOwnEES` 里对每个 `LoginSubEESEES` 之后**显式校验并补齐**
  `SubEESSuperIndex` 槽，或改用"自己算一个起始号"而不是依赖 `Apply`（后者
  更稳：直接取 `Max(既存) + 1` 或干脆用 EESSubEES 的 `Size()` 作新号）。

**方法论要点**：`unsigned int` 上的 `Max + 1` 这类算术，在"上游值是垃圾"
时不会报错、只会**静默变 0**。凡是"流程走完但结果是 0"的现象，先怀疑
**溢出/钳位**，而不是逻辑分支走错——因为后者一般会留在某个错误码上。

### 3.30 新原语「四面对齐」审计清单（期七十六·七）

**症状**：功能自检全过、daemon 集成也过，但一段时间后回头查，发现
某个原语在某个面上根本不存在——不是坏，是**漏登记**。

**为什么容易漏**：新增一个原语要在 **4 个地方**同时登记，且这 4 处
互相不校验、漏了任何一处都不会编译报错：

| # | 位置 | 漏了的后果 |
|---|---|---|
| 1 | DLL 的 `__declspec(dllexport)` | 符号表能列但 `GetProcAddress` 失败 |
| 2 | `KRS/<Lib>_KRS` 的 `kSymbols[]`（`*KRSData.cpp`） | dll 导出了也按名调不到，probe `found=0` |
| 3 | daemon 的 probe 名单（`ServiceDaemon.cpp` 里 `*Maps[]`） | 缺了不会报错，只是**探针永远不检查它** |
| 4 | 库自检的 `Check(...)` + daemon 的集成测试 | 没有任何回归守卫，退化无人知 |

**一条命令查第 3 面（最容易被忽略的一面）**：

```bash
# 把 DLL 实际导出、符号表、probe 名单三者取出做差集
cd /d/AGI/Q_A/AI0001/Q_A
DB="/c/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/<ver>/bin/Hostx64/x64/dumpbin.exe"
"$DB" -exports <Lib>_Base/x64/Debug/<Lib>_Base.dll | grep -oE '\b<Prefix>[A-Za-z]+'
```

**坑：`dumpbin` 在 Git Bash 里要用 `-exports` 而不是 `/exports`**——
后者被 Git 当成路径（MSYS 路径转换），报
`LINK : fatal error LNK1181: 无法打开文件 C:\Program Files\Git\exports`。

**本轮实测结果（W4.95 交付面）**：

- 运行库 12 条已交付原语里，`SubZpdListContexts` / `SubZpdPrivateMap` /
  `SubZpdShareContext` 三条**不在 probe 名单里**（探测条数仍停在 22）。
- 即 probe 报「全 found=1」是**假全覆盖**——它压根没问这三条。
  这就是「探针全绿」不可直接当交付证据的原因。

**审计动作（新增原语后照做）**：三处取交集，差集必须为空；
probe 条数应等于「本库导出数 + 概念库常量数」，数字对不上就是漏登记。

### 3.31 提交时误删生成物：`--numstat` 里 `0  N` 是删除信号（期七十六·七）

**症状**：某库的对象手册 `KRS/<Lib>_KRS/意向性对象手册.md` 在目录里
不存在，但没人记得删过它。

**定位手法**（一步到位）：

```bash
git log --oneline --diff-filter=D -- "KRS/<Lib>_KRS/意向性对象手册.md"
git show <commit> --numstat | cat        # 看该文件那行的两列数字
```

实测 `0827219` 的 numstat 是 `0  20  ...意向性对象手册.md`——
**左侧新增 0、右侧删除 20**，即这个「新增原语」的提交顺手把手册整篇删了
（多半是脚本重写该目录时把它当旧文件清掉了）。

**为什么危险**：生成物被删**不会让任何测试失败**。手册是给人看的唯一对照表，
删了之后「库内对象 ↔ 手册条目一一对应」这条约定就静默失效了。

**校验配方（每条库都跑，很快）**：

```bash
for d in KRS/*_KRS; do
  m="$d/意向性对象手册.md"; n=$(ls $d | grep -c '^[0-9]*\.txt$')
  [ -f "$m" ] && echo "OK   $d objects=$n" || echo "MISS $d objects=$n"
done
```

**判读**：`MISS` 且 `objects>0` 就是真缺口（有对象无手册）。
`objects=0` 的库（纯 merged、无散文件，如 `Constant_KRS`）`MISS` 属正常。

**本轮实测**：`ZeroPollingRun_KRS`（9 对象）、`ImGuiCore_KRS`、
`ImGuiTheme_KRS`、`ImGuiWidget_KRS`（各 6 对象）四处 MISS；
前者的原文可从 `git show <commit>^:<path>` 原样取回。

**顺带确认打包行为**：`tools/package-service.ps1` 的
`Copy-Tree "KRS\$($_.Name)"` 是整目录递归复制，所以**手册随库一起进包**
——开发树缺失意味着打包环境也缺失。可用
`python -c "import zipfile;..."` 列包内 `.md` 路径确认。

### 3.32 「设计案承诺」vs「代码实况」的双向对账（期七十六·七）

**症状**：设计文档里某能力标着「未实现 / 未启用」，代码里其实早就落地了；
或者反过来，文档说「已实现」，代码里只剩常量定义没有函数体。

本轮两处实证：

| 文档写法 | 代码实况 |
|---|---|
| 增补案 §8 写 `独立 EES`「**未启用（尝试失败）**」 | `AssembleSubEngine` 已接入，自检 `Check("Status EesOwn == 1 (independent EES)", Own == 1)` **通过** |
| 增补案 §8 写 `MountKRS` / `ShareContext`「**未实现**」 | `ShareContext` 已实现并通过 daemon 集成（`sharectx:ctx=2 -> ok`）；`MountKRS` 确实已移除 |
| `Status` 文档写「扩到 **10** 槽」 | 实际 `SZSO_OrderNumber = 11`（0..10，含 `EesOwn`），自检标签还写着旧文案 `"Status returns 8 slots"` |

**对账手法**：文档的状态表条目 → 逐个到代码里找三种痕迹，缺一即不可信：

1. **函数体**：`grep -n "SubXxxFunction" --include=*.cpp`
2. **导出**：`dumpbin -exports`（见 §3.30）
3. **断言**：`grep -oE 'Check\("[^"]*"' <Lib>.cpp` —— 没有 `Check` 的「已实现」等于没人验证过

**教训**：文档状态表是**手写字符串**，改代码时没人会回头改它。
要判断真实现状，永远以「函数体 + 导出 + 断言」三件套为准，文档只当索引用。
反过来，改完代码要顺手把状态表改成与三件套一致，否则下一轮又要重新对账。

**另一个必须警惕的自检假绿**：`Check("Status returns 8 slots", Shape)` 里
`Shape` 实际比的是 `GetEleOrderSize(R) == SZSO_OrderNumber`（=11），
标签里的「8」是硬编码旧文案。**断言表达式对、标签文案错**——这种假绿不会
让测试失败，但会误导所有读日志的人。改槽数时必须同步改标签。

### 3.33 补测试守卫立刻抓到真缺陷：`SubZpdPrivateMap` 从未成功过（期七十六·八）

**症状链**：给一条「有函数体、有导出、有符号表、但零测试」的原语补断言，
第一版就 FAIL。这不是测试写错，是原语本身**从交付起就没有成功过一次**。

**两个独立缺陷**（都在同一条原语上）：

1. **结构错**。旧代码把 `Engine.KRSPDZ_PMapSet` 当成
   `{键Map序, 选择Map}` 两槽，还断言 `Wrap.Size == 2*sizeof(Element)`。
2. **前提不成立**。旧代码只写 `Engine.PMapSet`、预期引擎自带选择器；
   而 `NewKRSPollingDrivenZeroFunction` 根本不建这个槽
   （`KeySpace==nullptr`），于是必然在 `Wrap.KeySpace == nullptr` 处
   提前返回 —— 恒返回 false，且不设任何错误码。

**内核权威契约（三处一手证据必须一致，缺一条就会做错）**：

| 证据位置 | 说明 |
|---|---|
| `ServiceEngine.cpp:975` | `GetEleOrder(Engine, KRSPDZ_PMapSet)` —— **平铺序本体** |
| `ServiceEngine.cpp:978` | `GetEleOrder(Engine.KRSPDZ_Map, KRSPDZ_PMapSet_Map)` —— **选择器 Map 在另一个位置** |
| `SolutionBootstrap.cpp:8178` `BootstrapScriptMapSelectFunction` | `for midI += 2` 遍历 ⇒ 确认是 `[名0, Map0, 名1, Map1, ...]` 平铺 |

**判据**：判断一个「查找表 + 选择器」结构，不要只看写入方怎么塞，
要同时看**读取方怎么遍历**。`midI += 2` 就是平铺序的铁证；
两槽结构的读法会是 `GetEleOrder(Wrap, 0)` / `(Wrap, 1)`。

**修法要点**：
- 平铺序写入 `Engine.KRSPDZ_PMapSet`；名与 Map 必须 `CopyElementFunction`
  成自持副本（旧项按视图 `|=` 搬运，随后 `ZeroElementFunction(旧序)`）。
- 选择器 Map **由本库自造**（`SubZpdPrivateMapSelect`，逐行对齐内核那个），
  挂到 `Engine.KRSPDZ_Map.KRSPDZ_PMapSet_Map`。不能直接挂内核那张——
  内核那张绑定宿主脚本映射表，子机私域就跟着共享了，独立性无从谈起。
- 用 `Entry.OwnPSelect` 记归属，销毁时**只释放自造项**。
- **必须补销毁释放**：`ReleaseKRSPollingDrivenZeroFunction` 刻意不动
  `PMapSet`（属共享/外部持有），子机自建的这两项不走自己的销毁段就是泄漏。

### 3.34 `zpd.selftest` 的 21 条 bad-free：根因已定位，但不能深释放（期七十六·八）

**这条不是「还没查」，是「查清了但不能那样修」，记下来免得下次重走。**

**分段量化手法**（值得复用）：在 op 处理器里用
`MemProbeLiveStats(&Count,&Bytes)` 打点，各段间打印活跃指针数差值。
配合同一次运行的 `grep -c bad-free daemon_err.log`，能把
**误释放**与**漏释放**分开归因——两者是不同 bug，只看 bad-free 会
完全漏掉纯泄漏段。

实测数据（`zpd.selftest` 一次）：

```
enter=372081 → after-attach=372088   (+7)
             → after-subzpd=372108   (+20)
             → after-subagent=372144 (+36)
             → before-pack=372166   (+22)
             → after-pack            (+15)
```

**关键判据**：在 `SvcUMSCall` 内部也打同一对点，得到的结果是
**一条都不打印**（差值恒为 0）。这一条直接排除了「每次调用公有泄漏」，
把范围压到**调用点构造的 `Dom`** 上。

**根因**：`Dom` 是 `UIntNewElementOrderFunction` 建的整块序，
槽内每个 `GetEleOrder(Dom,i) &= X` 都把 `X` 的独立分配**转移进槽**。
而 `ReleaseElementFunction(Dom)` 只 `delete[]` 外框那一块，
**槽内的分配全部漏掉**。每次 `PushLog` 漏 3 块（外框 + 槽0 + 槽1）。

**为什么不能用 `ReleaseOrderDeep(Dom)` 修**（这是本条的要点）：

- 试过了，**daemon 直接卡死**（`zpd.selftest -> TIMEOUT`）。
- 原因：`Dom` 的槽里存的不全是自有分配，还有**引擎视图**
  （`Environment`、`UniversalMapSearcherElement`）。`ReleaseOrderDeep`
  虽有活跃表守卫，但它对「活跃表中的指针」一律深递归——而视图链上的
  对象一旦被递归清空，引擎状态就被破坏。
- 同理，把尾部 `for (auto& L : LogItems) ReleaseOrderDeep(L)` 改深释放，
  虽然泄漏确实转负（`after-pack` 出现 -25），但**响应内容全变成 `None`**
  ——因为 `LogItems` 的槽已被 `ArrPkg` 以视图绑进响应包，深释放把
  响应内容一起毁了。

**结论（下次的起点，不用重试）**：
`LogItems` / `Dom` 与响应包之间是**视图共享**关系，任何一侧做深释放都会
破坏另一侧。要真正修，需要**先把视图换成自持副本**（即在 `ArrPkg`
里对每项做深拷贝，而不是 `|=` 绑定），然后两侧各自深释放。
这属结构改造，不是加一行删一行能解决的，必须整段重写并重测响应内容。

**这属既有问题，非本轮引入**：用 `git show HEAD~2:...ServiceDaemon.cpp`
编译对照，同样是 19 条（本轮因新增判据 7 多做两次调用而变成 21）。
功能完全正常（`ok=True`、16 步全过、`share.ok=True`）。

### 3.35 交叉验证「这锅是不是我背的」：用 `git show <rev>:<path>` 编对照版

**症状**：改完代码跑集成测试，看到一堆告警，无法判断是不是自己引入的。

**手法**（比 `git stash` 更轻，不必改动工作区）：

```bash
cp "路径/文件.cpp" /tmp/cur.cpp                              # 先备份自己的版本
git show HEAD~2:"路径/文件.cpp" > "路径/文件.cpp"            # 换成旧版
MSBuild ...                                                  # 编、部署、跑同一测试
cp /tmp/cur.cpp "路径/文件.cpp"                              # 还原
```

本轮用它得出确定结论：`HEAD~2` 版 **19 条** bad-free，当前版 **21 条**，
差值正好等于新加的判据 7 多做的两次 `SvcUMSCall`——
**问题既有，增量可解释**。

**注意**：`git stash` 在有多个 WIP 时容易串味（本轮栈里还躺着一条
`wip: independent EES (broken)`），且会牵动全部改动；`git show > file`
只动一个文件，隔离更干净。

### 3.36 通道 B 打通全过程：`Max+1` 假设被证伪，真因是符号表没刷新（期七十六·九）

**这是 §3.29 那条「强假设」的最终了结**，结论与当初的猜测**相反**，
照实记下以免有人沿着错假设再走一遍。

**第一步：先把假设测掉，不要先改实现。**
在库自检里（独立 exe，stderr 直通，比 daemon 快得多）直接驱动
`ApplySubEESSuperIndexFunction` 并解码返回值：

```
[ZAP] subees=2 applySize=1 ctxUInt=2
```

`ctxUInt=2` 完全正常 → **`Max + 1` 溢出假设不成立**。
反证极简：通道 A（`ShareContext`）用的是同一个 `Apply` 且一直成功，
若它溢出，A 早就该失败。**一条已有功能的成功，本身就是对相关假设的反证**——
先找这种反证比直接实验更省事。加断言固化：
`Check("ApplySubEESSuperIndex yields non-zero context", CtxUInt != 0)`。

**第二步：真因是旧实现多走了一步必死的路。**
旧版在 `Apply` 之后又调 `SystemLoginIntentionalitySuperIndexDictionariesFunction`，
该函数（`Intentionality_Manager.cpp:2574`）读 `Domain[1].ISID_Order`
（需完整 ISID 结构，传裸超索引即越界 AV），且走「按目录映射读 `<SI>.txt`
散文件」路径——目标库只有 `merged.txt`（§3.28），于是整段跑空、
`NewCtx` 留在 0，而**没有任何错误码**（因为它不是失败，是「读完什么也没有」）。
改为只走 `Apply` + `LoginSuperIndexSubEESMapSet` + `LoginSubEESEES` 三步，
自检立刻得到 `applyUInt=3 → afterLoginSub=3 → newCtx=3`。

**第三步（最有价值的一条）：daemon 报失败但自检成功 —— 先怀疑符号表。**
打通后 daemon 集成测试仍是 `mountkrs:ctx=0 -> fail`，而库自检成功，
且 `lasterror=0`（这一条按 §3.26 的判据意味着**没进函数体**）。
查 `KRS/ZeroPollingRun_KRS/merged.txt` 只有 **12 条符号，缺 SubZpdMountKRS**
——`SvcUMSCall` 按名解析不到，于是函数根本没被调用。

**强制重跑生成器的手法**（`AlreadyGenerated` 会跳过，需先破坏判据）：
该函数检查 `ISIOffset+0..5` 六个对象文件都非空 + `merged.txt` 存在 +
字典登记位为 1。删其中任意一个对象文件即可触发：

```bash
rm KRS/<Lib>_KRS/<ISIOffset+5>.txt      # 例如 ZeroPollingRun_KRS/3735557.txt
x64/Release/<Lib>_Base_selftest.exe --gen-only
# 输出应为 "six base objects written (13 symbols)"
```

`merged.txt` 已被 git 跟踪，删错可直接 `git checkout --` 恢复；
**但要确认新文件没变短**（`git diff --stat` 看字节数只增不减）。

**第四步：把「两条通道语义不同」变成可观测证据。**
`listctx` 期望值从 `n=1 selfbuild=0 shared=1` 改为
`n=2 selfbuild=1 shared=1`：

```
sharectx:ctx=2 -> ok          （通道 A，origin=1 共享）
mountkrs:ctx=3 -> ok          （通道 B，origin=0 自建）
listctx:n=2 selfbuild=1 shared=1 -> ok
```

`selfbuild=1 shared=1` 是这个区分第一次有测试能证明——
在此之前它只存在于设计文档里。**凡「设计上是两种东西」的区分，
都应该有这样一个能把两者同时列出来、且计数可断言的原语。**

**语义边界（不要过度承诺）**：本版 `MountKRS` 只建**空的**独立子检索器，
不搬库内既有对象。要搬内容需移植内核 `CoreKRSMountKRSMerged`
（`Dictionaries_CMD.cpp:2501`）遍历 merged.txt 记录序的注入流程。这一点
必须写进代码注释，否则下一个人会以为「挂上了就有对象」。

### 3.37 `lasterror=0` 的三层判读（期七十六·九补）

同一个 `0`，在排障时可能是三种完全不同的情况，**混淆会导致往错方向查**：

| 现象 | 含义 | 下一步 |
|---|---|---|
| `LastError == 0` 且功能成功 | 正常路径 | 无 |
| `LastError == 0` 且功能失败 | **没进函数体**（按名解析失败 / 提前 return 未设码） | 查符号表、查 `GetEleOrderSize(Domain)` 等前置判据 |
| `LastError != 0` | 进了函数体，在某个显式错误点退出 | 按错误码定位 |

本轮实证：daemon 下 `mountkrs:ctx=0` + `lasterror=0` → 符号表缺项，
函数**压根没被调用**。若当时去查函数内部逻辑，会白费一轮。

**配套习惯**：给每条原语的**每个**提前返回点设独立错误码
（本轮给 MountKRS 设了 31/32/33）。没有这一步，`lasterror=0` 无法区分
「没进函数」与「进了但提前 return」。

### 3.38 新库原语全 found=0 的**首要怀疑**：导出名被 C++ 修饰（期七十六·十）

**这是本轮花了十几轮才找到的根因，务必放在排查顺序第一位。**

**症状**：新建库挂载正常、符号表正确、DLL 能装入，但按名解析全部 `found=0`。
最关键的特征是**「名字在、指针空」**：

```
kbase.dirs      → registered=1 mounted=1 entry=66194     ← 库没问题
ums.dump        → idx=10 n=9 MonitorVersion,MonitorSetPlan,... ← 名字都在
mon.probe       → 9 条全 found=0                          ← 但取不到 Map
```

**根因**：`__declspec(dllexport) Q_A::Map MonitorVersion(...)` 写在
`namespace Q_A` **内部**时，MSVC 对 C++ 全局对象做名字修饰，实际导出名是

```
?MonitorVersion@Q_A@@3UMap@1@A
```

而内核按名解析用的是符号表里的裸名 `MonitorVersion`。`GetProcAddress`
返回 `nullptr`，内核把 Map 槽记成 `{sizeof(Map), nullptr}` ——
**符号名照旧写进 UMS（所以 ums.dump 能列出），但 Map 指针是空的**。

**一条命令自查**（新增库后必跑）：

```bash
dumpbin -exports <Lib>_Base/x64/Debug/<Lib>_Base.dll | grep <首个原语名>
# 错误：?MonitorVersion@Q_A@@3UMap@1@A = ...
# 正确：MonitorVersion = MonitorVersion
```

**修法**：把导出块**移出 namespace**，并用 `extern "C"` 包裹：

```cpp
}   // namespace Q_A 结束

extern "C" {
    __declspec(dllexport) Q_A::Map MonitorVersion(
        &Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::MonitorVersionFunction);
    ...
}
```

**注意反向坑**：只在 namespace 内部加 `extern "C" {` **不行**——它会打断
作用域，其后的 `Element` / `EmptyElement` 等全部变成未声明（实测）。
必须"先闭合 namespace，再开 extern \"C\""。

**为什么既有三库没踩到**：SubAgent / ZeroPollingRun 的导出块本来就写在
`namespace Q_A` 闭合之后（SubAgent.cpp:17 开、863 闭合、866 起才是导出），
所以一直是裸名。抄模板时要**连位置一起抄**，只抄内容不抄位置就会中招。

**定位手法（本次靠它一击命中）**：在 probe 里打印三个值：

```cpp
printf("[MP] %s selSize=%u selKS=%p active=%p\n",
    Nm, Sel.Size, (void*)Sel.KeySpace,
    (*(Map*)Sel.KeySpace).MapActive);
```

判读：`selSize == sizeof(Map)` 说明**形状对了、槽也建了**，
而 `selKS == nullptr` 说明**指针根本没填进去** ——
这时候就不要再去查「库挂载/符号表/依赖顺序」了，直接查导出名。

### 3.39 同一个 DLL 装入两份映像 —— 静态状态割裂（期七十六·十）

**症状**：`mon.provider`（daemon 直接 C 调用）能取到 9 个键，
但 `MonitorSample`（经 UMS 按名调用同一个 DLL）返回 `rows=0`。
同一个 DLL、同一份代码，两个入口结果不同。

**根因**：daemon 自己 `LoadLibrary("..\\Debug\\Monitor_Base.dll")`，
而 `CoreKRSBridgeKRSMaps` 用 KRS 字典记录里的
`"..\\..\\x64\\Debug\\Monitor_Base.dll"`。**两条路径写法不同，Windows
视为两个模块**，装入两份映像：

| 映像 | 谁在用 | 静态状态 |
|---|---|---|
| A 份 | daemon 的 `QaMonitorAttach` / 自走循环 | `S().Provider` 已设置，有数据 |
| B 份 | UMS 按名调用 | `S().Provider == nullptr`，`rows=0` |

**修法两条，缺一不可**：

1. **不要自己 LoadLibrary**，只 `GetModuleHandleA("<Dll名>.dll")` 探测
   桥接装入的那一份。结构上就不可能有两份。
2. **惰性加载**：自走线程启动时桥接可能还没完成（字典加载在其后），
   必须每轮 tick 前探测一次、未就绪就跳过本轮。
   原来写成「启动时取不到就永久 return」，循环根本起不来。

**通用判据**：同一份配置文件里出现两个"看起来等价"的相对路径时，
只要写法不同（`..\Debug` vs `..\..\x64\Debug`），Windows 就当成两个模块。
**凡是「同一个 DLL 两个入口行为不一致」，先怀疑映像重复**，
用 `GetModuleHandle` 统一入口即可根治。

### 3.40 生成器「已登记则跳过」会让依赖/路径改动永不生效（期七十六·十）

`AppendDictEntryV2` 原来对已登记的 SI 直接 `return true`，不更新记录内容。
后果：改了依赖列表或 DLL 路径后重新生成，**输出仍报 "already registered"
但内容还是旧的** —— 且 `AlreadyGenerated` 只查「六个基础对象非空 +
merged 存在 + 字典登记位为 1」，**不查 section end 是否推进**，
于是「字典已登记但 section end 没扩展」的中间态会被永久判成「已完成」。

已改为**原地替换**：定位旧记录区段 → 前段 + 新记录 + 后段重拼，
记录计数不变，只重写顶部标志位（`Count | 0x80000000`），输出 "replaced"。

**验证记录真的更新了**（别信输出文字）：

```python
import io, struct
b = io.open('KRS/KRS_Base/65558.txt','rb').read()
i = b.find(b'Monitor_Base.dll'); s = b.rfind(b'KRIR', 0, i)
off = 8
for k in range(6):
    tag = b[s+off]; ln = struct.unpack_from('<I', b, s+off+1)[0]
    print('tag%d len%d' % (tag, ln))    # 看 tag6（依赖流）长度是否符合预期
    off += 5 + ln
```

**强制重跑生成器**：`AlreadyGenerated` 需要先破坏判据（删掉
`ISIOffset+5` 那个对象文件），或用环境变量开关（本轮给 Monitor 加了
`Q_A_MON_FORCE_GEN=1`）。

### 3.41 「筛选类功能」的三个必踩坑（期七十六·十一）

做「只处理符合条件的子集」这类功能（本轮是监控的变量筛选），有三个坑
会让**筛选看起来生效、实际完全没生效**，且都不会报错：

**坑 1：未指定 = 写成了默认值，而默认值恰好是合法且最严的**

L3 值域筛选的启用判据是 `Min <= Max`。协议层在「没写 `range:`」时把
Min/Max 都写成 0 → `0 <= 0` 成立 → 区间变成 `[0,0]` →
**所有非零变量全被挡掉，alerts 恒为 0**。

> **通用规则**：「未指定」必须编码成**判据明确不成立的形态**
> （这里写 `(0, -1)`），不能依赖默认值 0。任何 `if (a <= b)` 这类
> 启用开关，都要问一句「a、b 都是 0 时算启用还是禁用」。

**坑 2：不写筛选子句 = 沿用上一轮筛选**

第一版只在「有 `select=` 子句」时才投递筛选。于是不写 `select=` 时，
**上一轮的筛选静默残留**，后续所有对照实验全被它挡住——三组对照全部
返回 0，看起来像「功能全坏了」，实际是旧状态在作祟。

> **通用规则**：**每次整体替换，不要条件性投递**。协议里「没说」
> 一律解释为「重置为不过滤」，而不是「保持原样」。

**坑 3：用累计计数器验证增量行为**

`AlertsTotal` 是累计值。不清零就跑多组对照，输出是
`15 → 18 → 22 → 25 → 28` 递增——看起来每级都「生效了」，
实则完全掩盖了哪一级真正拦住了变量。

> **通用规则**：验证「本次操作是否产生效果」之前必须**清零基线**，
> 或在日志里同时打印增量与累计。只看累计值的验收等于没验收。

**配套的可观测设计**：筛选器必须回报**逐级统计**
（Raw → AfterL1 → AfterL2 → AfterL3 → AfterRules）。
否则「为什么只剩这几个变量」无从查起——这是本轮 Status 从 9 槽扩到
14 槽的唯一理由。
### 3.42 「框架 + 渲染」双层知识库的分层要点（期七十六·十二）

把界面（或任何声明式产物）拆成「谁声明」与「谁执行」两个库时，有三条
决定成败：

**① 声明层绝不能碰执行侧的能力**

`UiFrame` 最初直接调 `BootstrapPostInspireQuestion` 投递启发节点，结果
链接期就 `LNK1120`（那个函数在 Bootstrap 库）。改成**只产出键列表**、
由调用方投递后，依赖彻底断开。

> **判据**：如果「声明层」的代码里出现了执行侧的符号，分层就没做到——
> 它只是被拆成了两个文件，不是一个可独立复用的描述。

**② 执行侧用注入而非静态链接**

`UiRender` 需要调 ImGui 原语，但**没有** `#include ImGuiCore`。它只依赖
「按名调 ImGui 原语」这一契约，由 daemon 通过 `QaUiRenderSetUms` 注入
调用器。

**收益是立竿见影的**：14 条自检全部脱离 ImGui 上下文跑——用桩函数记录
调用名、断言 `Begin→Text→Button→End` 序列。若静态链接，光搭 ImGui 上下文
就要几十行。

**代价**：注入点必须由宿主提供。忘了注入的指纹是 `NoContext(12)` +
`drawn=0` 但帧数正常——看起来"跑了但什么都没画"。

**③ 验收判据不能写成「skipped == 0」**

渲染时面板折叠，`ImGuiBegin` 返回 false，按 ImGui 语义**就不该画其子树**。
这被计为 skipped 是**正确行为**。写成 `skipped == 0` 验收会把正确行为判成
失败（实测踩到：drawn=7 skipped=7 被误判 fail）。

> **通用规则**：验收要断言「该发生的发生了」（`drawn >= N`），
> 而不是「不该发生的一次都没发生」（`skipped == 0`）——后者在语义上
> 很容易与合法路径冲突。

### 3.43 `extern "C"` 必须在 namespace **之外**（§3.38 的续坑）

§3.38 记了「导出名被修饰 → UMS 桥接静默失败」。本轮修它时**又踩一次**：

```cpp
namespace Q_A {
    ...
    extern "C" {              // ← 写在 namespace 内部
        __declspec(dllexport) Q_A::Map UiFrameVersion(...);
    }
}                             // ← namespace 在这里才闭合
```

导出名**仍然**是 `?UiFrameVersion@Q_A@@3UMap@1@A`。`extern "C"` 只影响
**语言链接**，不改变符号所在的命名空间作用域。

**正确写法（结构必须是这样）**：

```cpp
namespace Q_A {
    ... 全部实现 ...
}                             // ← 先闭合 namespace

extern "C" {                  // ← 再开 extern "C"
    __declspec(dllexport) Q_A::Map UiFrameVersion(...);
}
```

**一条命令验证**（改完必跑，别看代码）：

```bash
dumpbin -exports <Lib>_Base/x64/Debug/<Lib>_Base.dll | grep <首个原语>
# 裸名   UiFrameVersion = UiFrameVersion     ← 对
# 修饰名 ?UiFrameVersion@Q_A@@3UMap@1@A      ← 错，桥接一定失败
```

**注意**：`-t:Rebuild` 才有意义。普通增量编译在只改结构时偶尔不会重链，
会让人以为"改了没效果"（本轮实测踩到）。

### 3.44 `.cpp` 里混入 NUL 字节会让 grep 变成「Binary file matches」

症状：`grep -n "关键字符串" file.cpp` 返回 `Binary file ... matches`，
看不到行号与内容，排查时完全失去定位能力。

**定位**：

```bash
python -c "b=open('file.cpp','rb').read(); print(b.find(b'\x00'), len(b))"
```

**修法**（先确认只在注释/字符串外）：

```bash
python -c "p='file.cpp'; b=open(p,'rb').read(); open(p,'wb').write(b.replace(b'\x00',b''))"
```

来源多是脚本追加内容时混入了 `\0`。**改完必须重编**——MSVC 对 NUL 后
的内容会当作文件结束，可能静默丢掉尾部代码。

### 3.45 给 ImGui 补控件：两个编译期坑（期七十六·十三）

**坑 1：`ImGuiWindowFlags_AlwaysUseWindowPadding` 在 ImGui 1.93 已迁移**

`BeginChild` 的第三参从 `bool` 变成 `ImGuiChildFlags`，
`AlwaysUseWindowPadding` 也搬到了 `ImGuiChildFlags_Borders`。用旧名会报
`C2065: 未声明的标识符`。

```cpp
// 错（1.93 起）
ImGui::BeginChild("##s", ImVec2(W,H), (Flags&2)!=0, F);
// 对
ImGuiChildFlags CF = 0;
if (Flags & 2) CF |= ImGuiChildFlags_Borders;
ImGui::BeginChild("##s", ImVec2(W,H), CF, F);
```

**坑 2：把代码片段的 BOM 一起插进文件中部**

用 Python 脚本插入片段时，若片段文件本身带 UTF-8 BOM，插入后文件中部
会出现一个 BOM，MSVC 报：

```
error C2014: 预处理器命令必须作为第一个非空白空间启动
```

**一个文件只应有一个 BOM，且只能在文件头**。检测与清理：

```python
b = open(p,'rb').read(); BOM = b'\xef\xbb\xbf'
first = b.find(BOM)
rest = b[first+len(BOM):].replace(BOM, b'')
open(p,'wb').write(BOM + rest)
```

**附带一条**：`Splitter` 在 ImGui 里没有内置控件。本项目的做法是
`InvisibleButton` + `IsItemActive` + `MouseDelta` 自绘，并**必须画出
可见细线**（`GetWindowDrawList()->AddRectFilled`），否则用户看不见
分割条在哪里。

### 3.46 把 GUI 接到 daemon 上：三层各自会静默「成功但没数据」（期七十六·十四）

目标是把 GUI 从「画静态骨架」变成「显示真实数据」。这一轮的四个坑都不
会报错，全表现为「跑了但什么也没有」——所以每个都要有可见断言。

**坑 1：`Stream` 必须补尾部 NUL，否则 op 名被截一个字**

daemon 侧 `RequestOpName` 取 op 名用 `std::string(数据, Size - 1)`，
**它假定流是含 NUL 的 C 串**。GUI 端按「长度=字节数」编码时，
`"kbase.list"` 变成 `"kbase.lis"`：

```
QaGui: kbase.list 失败：unknown_op
```

op 名在源码里是对的、在日志里也是对的，唯一线索是 `unknown_op`。
**判读手法**：op 名拼写与注册表都核对无误却报 `unknown_op`，直接数
一个字节——`Size` 是不是等于 `strlen+1`。

```cpp
inline Node MkStr(const std::string& S)
{
    Node N; N.Tag = TagStream; N.Stream = S;
    if (N.Stream.empty() || N.Stream.back() != '\0') N.Stream.push_back('\0');
    return N;
}
```

**坑 2：`AppendToRoot`/`AppendChild` 是「移动」语义，顺序反了全丢**

`Ch &= Next` 之后**源元素变空**（所有权移交）。所以：

```cpp
AppendToRoot(Root, Tabs);      // Tabs 此刻已空
AppendChildNode(Tabs, Page);   // 加什么都会丢 → drawn=1
```

正确顺序是「装满容器再挂上去」。这个坑的可怕之处是不报错也不崩，
只是节点数从 624 掉到 1——**所以每步都要看 `drawn`**。
`drawn` 是这类布局/所有权 bug 最好用的单一指标。

**坑 3：多页必须用 `TabItem(25)`，不能用 `Panel(1)`**

见 §3.45 补的控件。多个 `Panel` 会各开一个窗口互相盖住，看着像
「只有一个面板」；`Tabs + TabItem` 才是同一窗口内切页。

**坑 4：`w` 与 `h` 必须独立判定**

IDE 骨架里侧栏只写 `AddAttr(Side,"w","280")`、底部面板只写 `h`。
第一版布局写成 `if (W == 0 || H == 0) return;`，结果这些声明**全部
作废**——界面照样渲染成功，只是全用 ImGui 默认 60% 尺寸：

```cpp
if (W == 0 && H == 0) return;   // 正确：有哪个设哪个
```

**验证配方（三条都要看，只看第一条会被骗）**

```powershell
# 1) 数据是否取到
QaGui.exe --headless --op kbase.list
#    → QaGui: kbase.list 共 61 行 (110ms)
# 2) 是否真的画出来（drawn 远大于 2 才算画了表格）
#    → frame 0 drawn=624 skipped=0
# 3) 失败路径必须可见，不能静默画空表
QaGui.exe --headless --op no.such.op
#    → no.such.op 失败：unknown_op，frame 0 drawn=2（只有面板+状态行）
```

`skipped` 的语义：未选中的 TabItem 不画子树（`BeginTabItem` 返回
false），**这是 ImGui 的正确行为，不是缺陷**。单 op `skipped=0`，
两 op `skipped=1`，三 op `skipped=2`。

**中文字体是硬门槛**

ImGui 默认字体只有 ASCII。本平台知识库名/对象名/面板标题几乎全是中文，
不装字体时字会塌成同一个替代字形——**界面看着有内容，实际一个字都认不
出**。在 `CreateContext` 之后、`ImGui::NewFrame` 之前加载：

```cpp
IO.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\msyh.ttc", 16.0f);
```

- 不要传 `GlyphRanges`：1.93 改成按需动态加载字形，
  `GetGlyphRangesChinese*` 已被 `IMGUI_DISABLE_OBSOLETE_FUNCTIONS` 去掉
  （报 `C2039: 不是 ImFontAtlas 的成员`）；硬传范围反而把图集撑到几万字形。
- headless 与真窗口**两条路径都要装**。真窗口的后端在 `Init` 里已建过
  默认图集，换字体后由后端下一帧重建。
- 找不到字体要明确打 `[IMGUI] font: no CJK font found`，不要静默降级。

**为什么要走文件交换而不是直连 `Service_Base.dll`**

`ServiceKBaseListFunction` 的 `Domain` 是「内核语境 + 字典 + 超索引 +
EES」四个元素，**只在 daemon 进程里、内核装载之后才有值**。GUI 是另一个
进程，拿不到那些元素，直调必然传空域必然失败。文件交换是前端网页用的
同一条路——GUI 与网页都是同一个 daemon 的客户端，谁也不该有特权通道。

**新增原语后必须重跑生成器**（同 §3.40）：`Q_A_UIF_FORCE_GEN=1
UiFrame_Base.exe --gen-only`，并把新名字加进 `ui.probe` 的硬编码名单，
否则 probe 只报 12 条（新符号看不见），UMS 里也没有它。

### 3.47 「联动点击」这类功能有五个静默断点（期七十六·十五）

本轮做「点表格里的知识库名 → 查出该库的对象」。业务链本身不难，难的是
**五个断点全都不报错**，每一个的表现都是「界面正常、点了没反应」。

**断点 1：可点击列的声明槽漏传 → 整表退化成只读**

`FromTable` 的第三槽是可点击列声明（`name:kb.open:`）。GUI 侧构造域时
写成 `GetUIntElement(U) = 2` 就只建了 2 槽，"声明"根本传不进去：

```cpp
GetUIntElement(U) = 2;   // 错：第三槽永远不存在
GetUIntElement(U) = 3;   // 对
...
SetS(TD, 2, D.LinkSpec);
```

**这是最难发现的一类**：表格画得完全正常，`drawn` 一个不少，
只是每个单元格都是 Text 而不是 Button。判读手法：把「应该有几个
Button」和 `drawn` 对一遍——`drawn` 对但按钮数为 0 就是参数漏传。

**断点 2：`ImGuiButton` 的返回值是交互态，不是渲染成败**

`ImGuiButton` 未被点击返回 `false`。早先把它当「渲染失败」计 `skipped`，
一张 61 行的可点表格会稳定报 `skipped=61`，看着像 61 个控件坏掉。
`ImGuiTree` 同理（返回「是否展开」）。

修法：一次调用拿两个信息，别靠调两次（TreeNode 每调一次就产一个节点）：

```cpp
bool Clicked = false;
Ok = Call2Both("ImGuiButton", Handle, Title, Clicked);
// Ok      → 画出来了（计 Drawn）
// Clicked → 被点了（决定入不入队）
```

**断点 3：没有 Panel 就没有窗口，控件点不动**

界面树只有 `Root → Tabs → TabItem` 时，`drawn` 照样正常，
但 ImGui 里没有 `Begin/Begin` 的窗口，命中测试没有窗口可落。
数据视图必须在 Tabs 外再包一层 `Panel(1)`。

**断点 4：新原语漏登记符号表 → `ui.probe` 报 found=0**

`ui.probe` 是硬编码名单 + UMS 查表，两处都要动：
- 生成器的 `kSymbols[]`（`UiRenderKRSData.cpp`）
- daemon 的 `UiMaps[]`（`ServiceDaemon.cpp`）

然后**必须在仓库根 `x64/Release` 下重跑生成器**：

```powershell
Q_A_UIR_FORCE_GEN=1 ./UiRender_Base.exe --gen-only
Q_A_UIF_FORCE_GEN=1 ./UiFrame_Base.exe --gen-only
```

在 `UiRender_Base/x64/Release` 里跑会报 `cannot create ..\..\KRS\UiRender_KRS\`
——它用的是相对仓库根的路径。`found=0` 意味着内核按名取不到，
功能静默失效而 `lasterror=0`。

**断点 5：`AppendToRoot` 移动语义 → 先挂后填全丢**

见 §3.46 坑 2。新代码里又踩了一次（把 Tabs 挂进 Root 后再往里加页）。
正确顺序永远是「装满容器再挂上去」。

**GBK vs UTF-8：命令行参数与数据编码不同**

Windows 的 `main(argc, argv)` 按系统 ANSI 代码页解码（中文系统 = GBK），
而 daemon 返回的知识库名是 UTF-8。拿 argv 直接和数据比字节**永不相等**：

```
QaGui: 打开失败：知识库「自举构建知识库」不在列表里
```

名字明明一字不差。修法：两次尝试（先转 UTF-8 比，再原样比），
因为来源不同编码就不同——命令行来的要转，鼠标点击来的本来就是 UTF-8。

```cpp
std::string NameUtf8 = GbkToUtf8(Name);
unsigned int Ctx = Find(NameUtf8) ?: Find(Name);
```

转码用 `MultiByteToWideChar(936,...)` → `WideCharToMultiByte(CP_UTF8,...)`。

**已知限制：headless 下注入点击的 hovered 恒为 0**

`ImGuiInjectMouse` / `ImGuiInjectClick` 能让 `IO.MousePos` 与
`IO.MouseDown[0]` 真的变化（实测 `mouse=(132,177) down=1`），
且控件矩形（`ImGuiItemRect`）也能取到精确位置，
但 `IsItemHovered()` 在 headless 下恒为 0——无真实平台后端时
ImGui 的窗口命中判定不完整。

**因此**：自动化验收以「直接投递命令」（`--link`）为准，
它等价于「逻辑上点了这一行」，验的是业务链；
输入路径（命中测试 + 按钮判定）需要真窗口，属人机验收。
不要为了「看起来自动化」把坐标写死进测试——那条路会随字体/DPI 漂移。

**验证配方**

```powershell
# 业务链联动（可自动化）
QaGui.exe --headless --op kbase.list --link "kb.open:服务知识库"
#   → 打开「服务知识库」的对象页（context=5）
#   → kbase.list 共 61 行 + kbase.objects 共 165 行
#   → frame 0 drawn=625 skipped=1（第二页未选中，ImGui 正确语义）

# 三态必须都看，只看第一条会被骗
#   1) 取到数据了吗：行数
#   2) 真的画了吗：drawn 远大于 2
#   3) 失败了可见吗：--link "kb.open:不存在的库" → 明确报「不在列表里」
```

### 3.48 ImGui 布局模型：Panel 是窗口，不是区域（期七十六·十六）

**症状**：界面「完全看不到布局，只有一个默认窗口」。`drawn` 计数正常、
`skipped=0`，但屏幕上只有一片空白（或几个窗口叠在一起）。

**根因**：`Panel` 经 `ImGui::Begin()` 渲染，**每个 Panel 就是一个独立的
浮动窗口**。一个页面若有多个 Panel 且都不定位，它们会各自开窗、
全部落在默认坐标上互相重叠。这不是样式问题，是布局模型用错了。

**正确模型**（对齐前端 `.shell` 的 `grid-template-columns: 264px 1fr`）：

```
Root
└ Panel app (full=1：全屏固定、无标题栏、不可移动/缩放、WindowPadding=0)
   ├ ScrollRegion side  w=264 same=1   ← 侧栏
   └ ScrollRegion main  w=940          ← 主区
```

- **一个应用主窗口 + 内部子区**，不是「多个 Panel」
- `same=1` 的节点渲染后调用 `SameLine`，否则第二个子区会掉到下一行
- 子区 **ID 必须唯一**：早先 `BeginChild` 写死 `"##scroll"`，
  同窗口两个子区会被 ImGui 认成同一个，内容画到一起

**关键判据：`drawn` 不能证明「用户看得见」**

这一步最该记的教训。`drawn=61 skipped=0` 只说明「调用了 61 次绘制」，
不含任何布局/编码/可见性信息。我那几轮都把它当成功证据，结果：
- 乱码时 `drawn` 正常（编码信息不在计数里）
- 三个窗口叠一起时 `drawn` 正常（重叠也是「画了」）
- 树是空的时候 `drawn` 也可能正常（打印的是返回值，不是树非空）

**唯一可靠的判据是看画面**，或者检查可验证的中间产物（如字面量字节）。

### 3.49 中文字面量被编成 GBK：缺 `/utf-8`（期七十六·十六）

**症状**：界面里每个汉字都是乱码（不是 `?`，是 GBK 字节被当 UTF-8 解释）。

**根因**：源文件是 UTF-8（带 BOM，编译器能正确读），但 `.vcxproj` 里
**没有 `/utf-8`**。MSVC 在未指定执行字符集时，窄字符串字面量按
**系统 ANSI 代码页**转换——中文 Windows 上是 GBK。

**字节级验证**（别靠眼睛看控制台）：

```python
d = open('QaGui.exe','rb').read()
print('UTF8:', d.count('庞杂系统'.encode('utf-8')))   # 修前 0
print('GBK :', d.count('庞杂系统'.encode('gbk')))     # 修前 2
```

**修法**：给相关工程每个 `<ClCompile>` 块加

```xml
<AdditionalOptions>/utf-8 %(AdditionalOptions)</AdditionalOptions>
```

**为什么控制台看不出来**：`printf` 输出走 GBK，日志里中文看着完全正常——
那只证明源文件是 UTF-8，不证明画到 ImGui 的是 UTF-8。

**字体还有第二层坑**（见 §3.46）：即使字面量是 UTF-8，
`CreateContext()` 已自动 `AddFontDefault()` 把内置字体放进 `Fonts[0]`，
`AddFontFromFileTTF` 只是追加成 `Fonts[1]`，必须显式
`IO.FontDefault = F`，否则日志打出 `font: msyh.ttc` 而汉字仍是 `?`。

### 3.50 界面接 daemon：三个「一个成功、后续全 timeout」的坑（期七十六·十六）

**坑 1：`seq` 撞号**

用 `GetTickCount64() % 1e8` 生成请求序号，同一毫秒内的连续调用算出同一个
`seq` → 两次请求共用 `requests/<seq>.req` 文件名 → 前者在队列里就被覆盖，
或读到上一次的残留响应。

**症状极具误导性**：第一个 op 正常、后续 op 全部 timeout，
而同一个 op 用 Python 客户端调就正常（`svc.py` 是「毫秒+1」且每进程只调几次）。

```cpp
static unsigned int SeqCounter = 0;
for (;;) {
    Seq = (unsigned int)((T0 % 100000000ull) + (++SeqCounter));
    if (!FileExists(rspPath(Seq))) break;   // 跳过残留
    Sleep(1);
}
```

**坑 2：半截读取当错误**

daemon 是「写 `.tmp` 再改名」，改名是原子的，但改名之后仍可能短暂读到半截。
早先 `Decode` 失败就立刻 `return "bad response body"` ——
大响应（`ws.sol.list` 数百条）几乎必然踩到，小响应（`service.ping`）永远正常。

**判据**：能解释为「还没写完」的失败，就要继续轮询到超时，
而不是立刻报错。只有 `timeout` 才代表真失败。

**坑 3：`ToDsv` 不认包装对象**

daemon 的返回形状有三种，转换层必须都认：

| 形状 | 例子 | 结构 |
|---|---|---|
| 对象数组 | `kbase.list` | `[{k,v},…]` |
| 单对象 | `inspect.snapshot` | `[{k,v}…]` |
| 单字段包装 | `ws.sol.list` | `[{solutions:[{k,v},…]}]` |

只支持第一种时，后两种会被判成「形状不对」返回空表——
**明明有数据却显示空白**，比报错更难查。

### 3.51 daemon 侧两个真实缺陷（未修，已规避并记录）

1. **`inspect.snapshot` 会让 daemon 假死**
   返回 ~148KB 载荷，生成期间请求队列不响应，连 `service.ping` 都超时，
   只能重启进程。GUI 侧因此改用 `inspect.contexts`（14.4KB，稳定），
   并在界面里写明原因——不该由界面层绕过而假装没发生。

2. **反复调用某些 `ws.*` op 后 daemon 变慢直至假死**
   干净 daemon 上 `ws.sol.list{context:3}` 是 158ms；
   连续多轮测试后会变成超时。界面层对策：默认超时从 20s 降到 **6s**，
   daemon 异常时快速降级而不是整窗卡住。

**验证配方**（每页一次进程 + 干净 daemon，否则会被上一页的残留拖累）：

```powershell
taskkill /F /IM Service_Base.exe; sleep 3
start /b Service_Base.exe --daemon; sleep 11
foreach ($p in 'dashboard','kbase','solutions','cases','workspace') {
  .\QaGui.exe --headless --link "nav.$p" | Select-String 'frame 0'
}
# 期望：51 / 714 / 28 / 604 / 26
```

### 3.52 改双倍行距大文件：宁可插入，不要整体替换

`QaGuiMain.cpp` 是双倍行距（每行间有空行）、上万行。我用「找函数起止
大括号再整体替换」的方式重写 `BuildKbasePage`，结果**把紧随其后的
`BuildCasesPage`/`BuildSolutionsPage`/`BuildWorkspacePage` 一并吃掉了**——
因为大括号匹配跨到了下一个函数（双倍行距下我的匹配逻辑算错了层级）。

**教训**：
- 这类文件改动一律「按行号插入 / 精确串替换」，不做函数级整体替换
- 每次替换后立刻 `grep -c` 数一下被改函数前后的函数是否还在
- 事先 `git commit`（本轮正好有，`git checkout` 一下就恢复了）

### 3.53 「第一帧正常、第二帧起整页塌陷」= 子区 `h=0` 的语义坑（期七十六·十七）

**症状**（最容易误判的一类）：

```
frame 0 drawn=578 skipped=2     ← 看着完全正常
frame 1 drawn=27  skipped=3     ← 内容整块消失
frame 2 drawn=27  skipped=3
```

第一帧画得好好的，从第二帧起节点数暴跌到只剩外壳。`skipped` 只多 1，
说明**不是「画失败」，而是整棵子树没进入渲染**。

**根因链**（三层，缺一层都查不到）：

1. 子区属性 `h=0`。在 ImGui 里 `h=0` 表示「占满剩余高度」，
   而**嵌套子区**到第二帧算剩余高度会得到 **0**。
2. 内容高度超出可视区且不可滚动时，ImGui 给窗口置 `window->SkipItems`。
3. `BeginTableEx` 的**第一行**就是
   `if (outer_window->SkipItems) return false;`
   于是表格从第二帧起恒返回 false，整表连同行内文字一起不画。

第一帧正常是因为布局尚未收敛（内容还没算出超出），第二帧收敛后才触发。

**修法**：所有子区给**确定高度**，不要用 0 表示「占满」。
另外全屏主窗口不要带 `NoScrollbar | NoScrollWithMouse` ——
不可滚动时内容超高即被判裁剪；允许滚动后只是多一条滚动条，不丢内容。

**判读手法**：拿三帧的 `drawn` 对比。三帧一致才算稳定，
只看 `frame 0` 会把这类 bug 全部放过（我前面几轮就是这么被骗的）。

### 3.54 ImGui 表格（Table）的四个必修条件（期七十六·十七）

这些不满足时，最轻的表现是「表格不画」，最重的是**段错误**。

**1. `BeginTable` 失败时不要补 `EndTable`**

`BeginTableEx` 提前 `return false` 的路径（`SkipItems`、被裁剪）
**不会压栈**，此时补 `EndTable` 反而打乱表格栈，
让后续所有表格都开始失败。

**2. 不要给表格加 `ScrollX` / `ScrollY`**

加了会走 `use_child_window` 分支，并在

```cpp
if (use_child_window && IsClippedEx(outer_rect, 0) && !outer_window_is_measuring_size)
    return false;
```

处早退——表格在子区里一旦超出可视高度就被判「被裁剪」。
外层子区（`ScrollRegion`）已有滚动条，表格自己不需要再滚。

**3. 列推进只发生在「TableRow 的子节点」上**

```cpp
bool IsCellParent = (K == UiKindLocal::TableRow);   // 不是 Table！
for (每个子节点) { if (IsCellParent) TableNextColumn(); RenderNode(...); }
```

`Table` 的子节点是**行**。对行推列会把游标推进到单元格里，
`TableRow` 再 `TableNextRow` 就成了「在单元格里开新行」→ **段错误**。

**4. 不要调 `ImGui::TableNextRow`**（本项目实测）

在我们的上下文里它必崩（`BeginTable` 成功、进入 `TableNextRow` 内部即崩）。
改用「行只作为单元格容器，不主动开行」：第一个单元格的
`TableNextColumn` 会自动开新行，后续列进同一行——正是需要的语义。

**5. 单元格内容要截断**

`inspect.contexts` 的 `params` 列是「数组转字符串」，单个值可达数千字符。
一列就撑爆表格宽度 → 触发上面的裁剪链 → 整表消失。
截断到 120 字符（末尾留省略号）比塌陷好。

### 3.55 分层排查：`--spec` 路径是定位界面 bug 的利器（期七十六·十七）

本项目有两个建树入口：
- `--spec <文件>`：DSL 文本 → 固定树，**不碰 daemon**
- `--link nav.<页>`：真实页面，**每帧可能重建**

**排查顺序**（本轮靠它把问题从「表格坏了」缩小到「h=0」）：

1. 先用 `--spec` 复现最小结构。`--spec` 下 8 列 × 60 行表格完全稳定
   → **证明表格本身没问题**，问题在真实页面的环境差异。
2. 再二分真实页面：把子区高度从 0 改成确定值，立刻稳定
   → 锁定 `h=0`。
3. 最后才回改渲染库。

**若跳过第 1 步**，会一直在渲染库里改表格（我改了 6 版：
SetupColumn、ScrollY、outer_size、EndTable 配对…全部无效），
因为缺陷根本不在那里。

### 3.56 插入代码块的位置校验：插完必须看它在哪个函数里（期七十六·十七）

本轮把「对象详情」137 行的块插进了
`if (St.KbIndex.empty()) { ... }` 的分支内部——
那是「库列表为空」的兜底分支，正常情况下**永远不会执行**。
表现是「命令生效了（日志有 `选中对象 si=131072`）但详情面板不出现」。

**校验方法**（插完立刻做，不要等测试）：

```bash
# 列出所有函数定义的行号，确认被插入块落在目标函数区间内
python -c "
import re; s=open(p,encoding='utf-8-sig').read()
for m in re.finditer(r'^\tbool (Build\w+)\(', s, re.M):
    print(s[:m.start()].count(chr(10))+1, m.group(1))
"
```

同 §3.52：双倍行距大文件上做函数级整体替换/按锚点插入，都容易落错位置。
**插完先确认位置，再编译。**

### 3.57 daemon 假死根因：哈希表删除置空会切断探测链（期七十六·十八）

**症状**：`inspect.snapshot` / `inspect.contexts` 连续调用第 4~5 次后，
daemon **不再响应任何请求**，连 `service.ping` 都超时，只能重启进程。

**关键观测**（`mem.stats`）：`leaks` 单调上升 37万 → 47万 → 57万 → 68万。
这个数字就是破案钥匙——它说明有稳定泄漏，而不是「某次请求特别重」。

**根因不是「大载荷 op 太慢」**。一开始我看 `inspect.snapshot` 返回 148KB、
连续调用后超时，很自然会以为是「生成太慢」。但实测：**全新 daemon 上
首次调用只要 281ms**，第 5 次才超时——是累积故障，不是单次开销。

**真正的根因**在分配器探针表（`ServiceTestMain.cpp`），
开放寻址 + 线性探测，删除时把槽位置 `nullptr`：

```cpp
// 错：置空会切断探测链
if (MemProbeLive[J] == P) { MemProbeLive[J] = nullptr; ... }
```

线性探测表的查找是「遇到 nullptr 就判定不存在」。删除置空后，
本该越过该槽继续向后找的查找会**提前终止**，把仍活跃的指针误判为已释放。

**四步后果链**（每步都不报错，这是最难的地方）：

| 步 | 发生什么 |
|---|---|
| 1 | `MemProbeLiveHas` 把**仍活跃**的指针误判为已释放 |
| 2 | `ReleaseOrderDeep` 据此认为「外来视图，不能释放」→ **退化成浅释放** |
| 3 | 内层缓冲泄漏（每次 `inspect.contexts` ~1.9MB / ~6.5 万个指针） |
| 4 | 这些条目再也删不掉（`Del` 也找不到它们），表被渐渐塞满；表满后每次 Add/Has/Del 扫满 1M 槽 → 单次请求数十亿次迭代 → **假死** |

**修复三件事**：

1. 删除写**墓碑**（`(void*)(size_t)-1`），查找只在 `nullptr` 处终止，
   插入可复用墓碑。
2. **遍历表时跳过墓碑**：`MemProbeLiveStats` 把 `(void*)-1` 当指针去减
   `sizeof(Header)` 再读 `Size` 就是 AV —— 改墓碑后 daemon 曾启动即
   `0xC0000005`。凡是遍历哈希表的统计/扫描函数都必须跳过墓碑。
3. 容量 `1<<20` → `1<<23`（838 万槽 / 64MB）：daemon 常驻活跃指针约 37 万，
   单次大载荷 op 再产生 ~6.5 万，原容量十余次调用就接近饱和。
   饱和时要打 `[MP] live table FULL` 痕迹，**不能静默丢弃**。

**验证配方**（必须连调多次，单次测试完全看不出问题）：

```python
for i in range(8):
    ok, _ = svc.call('inspect.snapshot', {}, quiet=True, timeout=25)
    assert ok, 'snapshot #%d failed' % (i+1)     # 修前第 5 次必失败
    ok2, _ = svc.call('service.ping', {}, quiet=True, timeout=10)
    assert ok2, 'ping after #%d failed' % (i+1)
```

修后：8 次 snapshot 全部 280ms 成功；`inspect.contexts` 连调 12 次
+ 20 轮 ping 全过。

**一条通用判据**：开放寻址哈希表的删除**永远不能让槽位「变空」**。
只要查找依赖「空槽 = 探测终点」，就必须用墓碑。
这个 bug 的伪装性极强——它同时表现为「内存泄漏」和「服务假死」两个
看不出关联的症状。

### 3.58 图谱：环形布局是每帧重建界面下的正确选择（期七十六·十八）

**力导向不能用在每帧重建的界面上**：力导向靠多次迭代收敛，
而界面每帧从 State 重建整棵树、没有稳定的迭代容器，
两帧之间节点位置会跳。环形布局是**确定性**的：
同一份数据永远画出同一张图，便于比对，也不会抖。

**画布坐标必须用「局部坐标」**：`DrawLayer` 记下区域左上角，
之后所有 `DrawLine/DrawCircle/DrawText` 的坐标都相对它。
若无此机制，调用方就得每处自己算屏幕坐标——而屏幕坐标依赖
窗口位置与滚动，完全不可控。

**交错类型参数的域必须逐槽手写**：`ImGuiDrawLine` 的域是
`{handle, x1,y1,x2,y2(Double), argb(UInt), thick(Double)}`——
Double 与 UInt 交错。用「先排 Double 再排 UInt」的通用辅助会打乱顺序，
而 ImGui 侧按索引取值，顺序错就是传错参数（画出来的线位置/颜色全乱，
且不报错）。

**绘制顺序**：先画边、再画节点、最后画标签。后画的盖在前面的上面，
节点不被连线穿过才看得清。

**选中态必须靠视觉区分**：当前库用亮琥珀 + 更大半径，其余暗色。
整圈同色时，用户看不出当前选中的是哪个。

### 3.59 改大文件时的两个具体操作纪律（期七十六·十八·补）

1. **带中文的 `.cpp` 可能混有 GBK 字节，不能用 `open(..., encoding='utf-8-sig')` 读**。
   `Service.cpp` 就有这种混合，会抛
   `UnicodeDecodeError: 'utf-8' codec can't decode byte 0xb4`。
   改用 `open(p,'rb')` 按字节定位函数（函数名是 ASCII，安全），
   替换时新代码**也要 encode 成 bytes** 再拼。
2. **写回时新插入片段自带的 BOM 会落到文件中部**，MSVC 报
   `C2144: 语法错误` / `C4430`。本轮又踩了一次（§3.45 坑 2 同款）。
   替换完立刻跑一次 BOM 清理：

```python
raw = open(p,'rb').read(); BOM = b'\xef\xbb\xbf'
first = raw.find(BOM)
rest = raw[first+len(BOM):].replace(BOM, b'')
open(p,'wb').write(BOM + rest)
```

### 3.60 载荷归一化：判据附加条件会被「形状相似」误伤（期七十六·十九）

**症状**：解决方案页 `ok=1` 但只显示 **1 行**，`drawn=28`（表格根本没画）。
而 Python 客户端同一个 op 返回 **22606 字节 / 275 个方案**。

**判读指纹**：`ok=1` 但行数与「Python 侧原始长度」严重不符
→ 不是数据没有，是**转换层漏解包**。

**根因**：`ToDsv` 解包单字段包装时多写了一个附加条件：

```cpp
// 错：!IsObj(Payload) 会被包装本身的形状误伤
if (Payload.Kids.size() == 1 && ... && !IsObj(Payload)) {
    Eff = &One.Kids[1];      // 解包
}
```

`ws.sol.list` 返回 `[{solutions: [{...}, ...]}]`。这个包装的形状
（1 个子项、子项是 `Order[Stream, Order]`）**恰好也满足 `IsObj` 的判据**
（「非空、每个子项都是 [Stream, 值] 序偶」）——于是 `!IsObj` 为假，
**根本没进解包分支**，整个包装被当成 1 个对象 → 只渲染 1 行。

**修法**：先判包装、无条件解包，判据只用结构特征，不叠加「不是什么」的条件：

```cpp
if (Payload.Kids.size() == 1 && Payload.Kids[0].Tag == TagOrder) {
    const Node& One = Payload.Kids[0];
    if (One.Kids.size() == 2 && One.Kids[0].Tag == TagStream &&
        One.Kids[1].Tag == TagOrder && !One.Kids[1].Kids.empty()) {
        Eff = &One.Kids[1];
    }
}
```

**通用教训**：写「归一化/形状识别」这类代码时，
**判据要正向描述目标形状，不要用「排除法」**（`!IsObj`、`!= "x"`）。
排除条件依赖对「其它形状长什么样」的假设，而载荷形状一多，
总有某个形状同时满足排除条件与目标条件，于是静默走错分支。
这类 bug 全部表现为「有数据但显示不对」，且不报错。

**验证配方**（两页对照，缺一页就可能漏掉）：

```
kbase:      kbase.objects 124 行 · drawn=395 · 5 帧一致
solutions:  ws.sol.list   277 行 · drawn=330 · 5 帧一致
            （Python 侧 ws.sol.list{context:3} = 275 个方案，+表头 = 276 行
             + 一行截断提示 = 277，对得上）
```

**上下文=2 返回空是正常的**：内核语境没有归档方案，页面会自动跳到
context=3（Bootstrap 段）。不要把它当缺陷——但要保证界面明确说明
「用的是哪个语境」，否则用户会以为看到的是自己选的那个库的方案。

### 3.61 ImGui 并排布局：`SameLine` 必须发在 `EndChild` 之后（期七十六·二十）

**症状**：明明是「侧栏 + 主内容」的并排结构，实际渲染成**上下两块**——
主内容掉到侧栏下面。用户报的是「后续界面显示在下面而不是右侧」。

**错误写法**（我最初就写错了这个）：

```cpp
BeginChild("side", ...);
if (same) SameLine();      // ← 错：此刻仍在子区内
  ...侧栏内容...
EndChild();
```

`SameLine` 作用于**当前光标所在容器**。发在 `BeginChild` 之后时，
它改的是子区内部光标，对「下一个兄弟节点」毫无影响——
所以侧栏结束后仍是换行，主内容落到下一行。

**正确写法**：

```cpp
BeginChild("side", ...);
  ...侧栏内容...
EndChild();
if (same) SameLine();      // ← 发给父容器：下一个兄弟回到同一行
```

**这类 bug 的共同特征**：「容器开闭与兄弟排列」的调用顺序错位，
渲染完全不报错，只是布局不对。凡是「并排失效」先查 `SameLine`
是否发在了 `EndChild` 之后、`EndTable` 之后、`EndGroup` 之后。

### 3.62 侧栏上下文区：导航固定 + 列表可滚（期七十六·二十）

**需求形态**：侧栏上半是固定页面导航（5 项），下半随当前页变化
（知识库页 → 库列表；解决方案页 → 方案条目），且列表要能滚动。

**错误做法**：把列表直接铺进侧栏（`AppendChildNode(Side, It)`）。
后果是侧栏整体随列表变长——61 个库 + 275 个方案时，页面导航被顶出视野，
用户找不到切页入口。

**正确做法**：列表放进一个**固定高度的嵌套 `ScrollRegion`**：

```cpp
Element Box = ScrollRegion("side.ctx", w=230, h=380);
  ...列表项都挂到 Box...
AppendChildNode(Side, Box);        // Box 挂到侧栏
```

三者分工明确：页面导航固定、Box 自己滚、侧栏不撑长。

**高度必须给确定值**（`h=380` 而不是 `0`）：`h=0` 是「占满剩余高度」，
嵌套子区第二帧会算出 0，内容被裁（见 §3.53）。

**每加一个需要数据的构造函数，就要把 `ExchangeDir` 一路传下去**：
本轮 `BuildSidebar` 要调 `ws.sol.list` 取方案列表，于是
`BuildSidebar` / `BeginPage` / `BuildDashboard` / `BuildStubPage`
四个函数签名都要加这个参数。签名改完必须 `grep` 所有调用点补齐——
本轮漏了 `BuildStubPage` 一处，编译报
`C2065: ExchangeDir 未声明的标识符`。

### 3.63 诊断手法：环境变量从 bash 传到 Windows exe 不可靠（期七十六·二十）

想给 GUI 加一个 `QA_DUMP_RECT=1` 调试开关时，`GetEnvironmentVariableA`
在 exe 内取不到值。同一个坑本轮遇到两次（前一次是 `QA_DBG_BTN`），
而 `QA_MEMPROBE` / `QA_MEMGUARD` 在 daemon 里是正常的。

**不可靠的原因**：bash 的前缀赋值（`VAR=1 ./prog.exe`）经
msys/cygwin 转换层传给孩子进程时可能丢失，尤其是 `start //b` 之类
二次启动的场景。

**建议**：给 GUI 的临时诊断开关一律用**命令行参数**
（`--dump-rect`），或直接「headless 下无条件打印」，不要依赖环境变量。

**另附一条**：`ImGui::GetItemRectMin/Max` 在 `EndChild()` 之后
**拿不到子窗口的矩形**（ImGui 不把子窗口登记为 item，上一个 item
仍是子区内最后绘制的那个）。想测量子区位置必须改用
`ImGui::GetCursorScreenPos` 在 `BeginChild` **之前**取值。
本轮我按「EndChild 后采集」写，转储全空，白折腾一轮。

### 3.64 「识别慢且不准」= 数据源用错，不是算法问题（期七十六·二十一）

**用户报**：「当前识别的解决方案逻辑慢，而且识别不准确，识别到很多其他文件」

**根因**：我用 `ws.sol.list` 枚举方案，而那个 op 枚举的是**归档对象**：

| | 数据源 | 数量 | 耗时 |
|---|---|---|---|
| 前端 `/solutions` | 扫 `KRS/Data/KRS_Solution` 目录的 `.lan/.pi` | **90 份**（180 文件归并） | 毫秒级 |
| 我的 GUI | `ws.sol.list{context}` | **277 条**（混入大量非方案对象） | 200~470ms/次 |

「慢」和「不准」是**同一个错误造成的**：选了错的枚举源。
一旦换回目录扫描，两个问题同时消失（90 份、毫秒级、且不依赖 daemon）。

**判读手法**：用户说「识别不准」时，先与前端做**数量对比**，
而不是去优化匹配算法。前端 14 条（离线快照）/ 服务端 90 份，
我 277 条 —— 数量级差这么多，一定是数据源不同，不是算法能修的范围。

**教训**：复刻前端功能时，**第一步是找到前端的真实数据来源**
（`DataSource.get('/solutions')` → 后端扫目录），
而不是看哪个 daemon op 名字像就直接用。
`ws.sol.list` 名字里有 "sol"，但它的语义是「归档槽里的方案对象」，
与「目录里的脚本文件」是两回事。

### 3.65 扩展名长度不等时不能写死截断长度（期七十六·二十一）

归并同名 `.lan` + `.pi` 时写死 `F.size() - 4` 截 stem：

```
"X.lan" → "X"      ✓   （4 字符）
"X.pi"  → "X.p"    ✗   （3 字符，多切一个）
```

两者永远配不上对，**归并完全失效**：90 份方案被数成 175 份。
界面表现为「数量不对」，但代码逻辑看着完全正常。

**修法**：一律按最后一个 `.` 截断。

```cpp
size_t Dot = F.find_last_of('.');
std::string Stem = (Dot == std::string::npos) ? F : F.substr(0, Dot);
```

**通用规则**：凡是「按固定长度截扩展名」，先确认**所有**扩展名长度相同。
`.lan`(4) 与 `.pi`(3) 混用是典型反例。这类 bug 不报错、不崩溃，
只让数量错掉——只能靠「与实际文件数对账」发现。

**对账配方**（每次改扫描/枚举逻辑后必做）：

```python
import os
d = 'KRS/Data/KRS_Solution'
fs = [f for f in os.listdir(d) if os.path.isfile(os.path.join(d, f))]
lan = [f for f in fs if f.lower().endswith('.lan')]
pi  = [f for f in fs if f.lower().endswith('.pi')]
stems = set(f[:-4] for f in lan) | set(f[:-3] for f in pi)
print(len(fs), len(stems))     # 180  90
```

界面里的 `scanned=N` 必须等于这个 `len(stems)`。

### 3.66 主内容被导航表格挤走 —— 侧栏与主区的职责边界（期七十六·二十二）

**症状**：解决方案工作区里「选中方案的 .lan」看不到，只看到一张 90 行方案表。

**原因不是渲染失败，是排版优先级错了**：我把方案表放在主区顶部，
源码排在它下面 —— 表格吃掉整个可视高度，源码被推到视野外。
用户要的是「选中方案的 .lan」，那才是**主内容**；方案清单是**导航**。

**修法**：清单只留在左侧栏（导航），主区直接给主内容。
主区顺序：标题（方案名 22px 琥珀）→ 元信息（组成/大小/第 N/M 份）
→ 内容标题（`// .lan 内容  658 字节`）→ 只读多行框（w=900 h=520）。

**判据**：一份界面里，把「用户来这一页要看什么」按重要性排序，
只有最重要的一项可以占满主区；其余要么进侧栏、要么折进标题/元信息。
用表格占满主区再让主内容往下排，等于把主内容藏起来。

**顺带一条**：`InputMultiline` 展示源码要设上限（本项目 60000 字符）。
多行框是每帧重绘的，`BootstrapInspireLoop.lan` 之类上万字符的文件
不截断会明显拖慢帧率。截断时必须在末尾写明「已截断」，
不能静默少显示。

### 3.67 图谱层级搞错：库级依赖 vs 库内引用（期七十六·二十三）

**症状**：用户说「知识库图谱视图需要优化」。检查发现图谱上只有 14 个点，
而知识库页明明写着有 124 个对象。

**根因同 §3.64 是同一类错**：数据源选错，导致画的**抽象层级**不对。

| | 数据源 | 节点 | 边 | 语义 |
|---|---|---|---|---|
| 前端 `drawKbGraph` | `kbase.objects{context}` 的 `refs` | 124 个单元 | 单元→被引用单元 | **库内对象引用图** |
| 我的旧实现 | `kbase.list` 的 `depends` | 14 个库 | 库→被依赖库 | 库级依赖图 |

两者都「有节点有边」，看起来都像图谱，但层级完全不同。
用户想看的是「这个库里 124 个对象怎么互相引用」，我给他的是
「这 14 个库谁依赖谁」——**答非所问，却很难一眼看出错在哪**。

**判读手法**：把图谱节点数与「页面上其它地方报的条目数」对账。
图谱 14 个点、旁边写着 124 个对象 → 数字对不上，就是层级错了。

**修法要点**（环形布局下的可读性）：
- 半径按节点数自适应：`Rad = min(W,H)/2 - 70`
- **相邻节点交错半径**（`I%2 ? 0.86 : 1.0`）：同环等距时相邻节点太近，
  连线会叠在一起，交错一圈明显更好读
- 节点 > 60 时缩圆点（6 → 3.5）并**只标前 40 个标签**，
  否则标签盖满画面，比不标还乱
- ghost 节点（跨库引用目标）与它的边都用更暗的色，弱化跨库噪音
- 绘制顺序：边 → 节点 → 标签（后画的在上）

**实测**：ctx=2 → 125 节点/80 边；ctx=3 → 289/265；ctx=5 → 165/150。
数字随库变化且与 `kbase.objects` 条目数同量级，才说明层级对了。

**通用提醒**：复刻「图谱/树/表格」这类可视化时，先确认前端的
**节点是什么、边是什么**，再去找对应数据源。只找「看着像图数据」的字段
（如 `depends`、`children`）很容易画出一个层级错误的图。
### 3.68 力导向布局：参数不能手调，要用 FR 自动标定（期七十六·二十四）

**症状**：图谱切到 289 节点的库后，所有节点贴在画布右下角，布局完全失败。

**根因**：手调「斥力 `c/d²` + 阻尼」两个常数。这类系数与**节点数强相关**：
125 节点时勉强能看，289 节点时斥力总量翻倍，第一轮就把节点甩到边界，
之后被硬钳制堆在角落。诊断指纹：`n0=(870,610)` 正好是 `W-30, H-30`。

**修法：Fruchterman-Reingold 原始公式**，两个力由理想边长自动标定：

```
k  = sqrt(面积 / 节点数)      // 理想边长
fr = k² / d                   // 斥力（所有节点两两）
fa = d² / k                   // 引力（只沿边）
```

力的大小随规模自适应，换库不需要重调参数。

**必须配温度退火**（FR 的核心，最容易漏）：

```cpp
T = min(W,H) * 0.12 * (1 - iter/MaxIters);   // 线性降到 0
step = min(|disp|, T);                        // 位移按 T 截断
```

不限制位移时，第一轮的强斥力会一次性把节点甩出去；
之后边界钳制让它们全堆在角落，看起来像「布局没生效」。

**边界要软收拢，不要硬钳**：硬钳（`if (x < M) x = M`）会把节点压成一排
贴在边上；软收拢（`x = M + (M-x)*0.25`）保留一点回弹，看起来自然。

### 3.69 「每帧迭代」是错的：界面树不是逐帧重建（期七十六·二十四）

我按「每帧跑 12 轮、跨帧累积」写力导向，跑完发现只迭代了 **12 轮**就停。

**根因**：界面树只在**启动与命令变化时**重建（`BuildPage` 被调用时才建），
不是每帧重建。所以「跨帧累积迭代」根本不成立——
`St.GraphIters` 只增了一次页面的那 12 轮。

**修法**：既然单次构建只发生一次，就在这次构建里跑满迭代：

```cpp
const int MaxIters = 300;
const int PerFrame = MaxIters;   // 一次算完
```

代价可接受：N=125 时 O(N²)×300 ≈ 400 万次浮点运算，毫秒级。
若节点数会到几千，才需要改成「按数量分档降迭代次数」。

**通用教训**：给「需要迭代收敛」的组件（力导向、布局优化、自动排版）
写代码前，先确认**渲染循环是每帧重建还是按需重建**。
按需重建时，把迭代放在渲染循环里等于一次都不跑。

### 3.70 画布交互：占位必须用 InvisibleButton，不能是 Dummy（期七十六·二十四）

`ImGui::Dummy()` 只占位、**不产生 item**，因此后续
`IsItemHovered()` / `IsItemClicked()` 取到的是**上一个控件**的结果，
鼠标事件全错。要接收输入必须用：

```cpp
ImGui::InvisibleButton("##canvas", ImVec2(W, H));
```

**交互量必须一次取全**：`hovered / mousePos / delta / wheel / clicked`
这五个量要来自**同一次 item 求值**。拆成多个原语各自重新求值时，
会得到互相矛盾的组合（实测 `hovered=true` 而 `drag=0`），
于是「有时能拖、有时不能」这种难以复现的现象就出现了。

建议合成一条 `ImGuiCanvasInput`，一次返回全部：

```
Order[7]{hovered:Bool, mx,my,dragX,dragY,wheel:Double, clicked:UInt}
```
### 3.71 画布文字不显示中文：AddText 不走排版路径，不加载字形（期七十六·二十五）

**症状**：图谱节点标签里只有中文空白，ASCII 正常 —— 表现为「只有中文不显示」。

**根因**（与字体加载无关，字体已正确设 `IO.FontDefault`）：
ImGui 1.93 改成**按需动态加载字形**，加载由 `FindGlyph` 触发。
而 `ImDrawList::AddText` 直接往绘制列表写文字、**不经过 ImGui 的排版路径**，
因此**不会申请字形** —— 中文字形不在内嵌字体里，结果一片空白。
ASCII 有内嵌字体所以正常，这正是「只有中文不显示」的原因。

**修法双保险**：

```cpp
ImFont* F = ImGui::GetIO().FontDefault;      // 不能用 GetFont() 兜底先
float Sz = ImGui::GetFontSize();
ImGui::CalcTextSize(Text.c_str());           // 预热：内部走 FindGlyph 触发加载
dl->AddText(F, Sz, pos, color, Text.c_str());// 显式传 font + size
```

两条都必须：
- `CalcTextSize` 触发字形申请（图集纹理下一帧生效，首帧可能仍空）
- **显式传 font**：不传 font 的重载用 `dl->_Data->Font`，
  那是「上一帧 Begin 时的 `g.Font`」，与当前 `IO.FontDefault` 可能不同步

**排查顺序**（下次遇到「画布文字不显示」按此走，别从字体文件查起）：

1. 先确认**数据本身**是不是中文 —— 打印字符串字节（本轮实测数据正常：
   `默认意向性知识库管理者`）
2. 确认 `IO.FontDefault` 已设（日志有 `font: msyh.ttc (default)`）
3. 确认是不是**只有画布上的文字**不显示，普通 `Text()` 正常
   → 若是，就是本条：`AddText` 缺字形预热

### 3.72 图谱里一半节点是 ghost：跨库 SI 要按当前 context 回查（期七十六·二十五）

**症状**：图谱 125 个节点里有 **51 个**显示成 `#131149` 这种数字，
看起来像「大部分中文都没了」。

**根因**：`kbase.objects{context}` 只返回**本库登记**的对象。
被它们引用、但不在本库的对象（ghost），列表里没有名字，
我只写了 `"#" + si` 占位。

**关键发现**：`kbase.object{当前库context, si}` **能查到 ghost 的名字** ——
说明 ghost 仍在同一语境的可达范围内，不需要跨库查询。
实测 `si=131149` → `"记录:I=QI=tE$"`。

**修法**：对 ghost 逐个回查 `kbase.object` 的 `name`（即 ShowStream）。

**必须设预算**：单次查询约 200ms，51 个要 10 秒，会把首帧拖死。
只解析前 24 个，其余保留 SI 兜底，并在提示里说明未解析数量。

**教训**：图谱/列表里出现 `#数字` 这类占位，先数它占多少比例。
本轮 51/125 = 41%，用户观感就是「中文大面积显示不出来」——
而实际上既有渲染问题（§3.71）也有数据占位问题（本条），两者叠加。
**先分离再修**：打印节点名列表一眼就能看出「名字是中文还是 `#数字`」，
据此判断该修渲染还是修数据。
### 3.73 画布中文空白的**真根因**：参数槽位错位（期七十六·二十七）

> **本条推翻 §3.71 的结论**。§3.71 认为「`AddText` 不触发按需字形加载」
> 是根因，据此换渲染路径、预热字形、补 ghost 名——**全部无效**。
> 真正原因是**参数根本没进对槽位**，画出来的是颜色字节。
> 保留 §3.71 作为「错误归因的样本」：症状吻合不等于因果成立。

**决定性诊断（一条命令定生死）**：在 `ImGuiDrawText` 里打印收到的字符串字节。

```cpp
fprintf(stderr, "[TXH] len=%d hex=", (int)Text.size());
for (size_t I = 0; I < Text.size() && I < 24; I++)
    fprintf(stderr, "%02X ", (unsigned char)Text[I]);
```

输出：`len=4 hex=DB E4 E8 FF`

**`DB E4 E8 FF` 就是 `0xFFE8E4DB`（默认文字色）的小端字节。**
「默」的 UTF-8 是 `E9 BB 98`、GBK 是 `DB E4` —— 长度 4 且末字节 `FF`
既不是 UTF-8 也不是 GBK，是**整数**。所以不是编码问题、不是字体问题、
不是字形加载问题：**文字槽里装的是颜色，颜色槽里装的是字符串指针**。

**根因**：`UiRender.cpp` 里两条拼域路径约定不同，混用就错位。

| 路径 | 拼出的槽序 |
| --- | --- |
| `CallCanvasOp(name, h, {Doubles}, {UInts}, Text)` | `{h, doubles..., uints..., text}` |
| `ImGuiDrawText` 的读取 | `{h, x, y, **text**, argb}` |

`DrawText` 用 `CallCanvasOp(h, {X,Y}, {Argb}, Title)` → 得到
`{h,X,Y,argb,text}`，与读取顺序**后两槽相反**。

**修法**：像 `CallDrawLine` 那样**显式按索引拼域**，别用通用 helper。

```cpp
bool CallDrawText(unsigned int Handle, double X, double Y,
    const std::string& Text, unsigned int Argb)
{
    // 槽位：0=handle 1=x 2=y 3=text 4=argb —— 必须逐槽显式写
    PutStr(Text, GetEleOrder(D, 3));
    PU(4, Argb);
}
```

**验证判据**（必须是这个，不能是「字体加载成功」）：

```
[VTX] bytes=34 vtxadded=20 cjk=1 cp=U+9ED8 loaded=1
```
- `cp` 必须是**真实汉字码点**（U+9ED8 = 默）
- `loaded=1` 字形已加载
- `vtxadded>0` 确实写进了绘制顶点流

三个条件缺一不可。此前几轮只看 `font: msyh.ttc (default)` 就以为修好了。

**教训**：
1. **先打印数据，再怀疑机制**。「中文不显示」有五种可能（编码/字体/字形加载/
   槽位/坐标），凭症状猜会一路错下去。打印 20 个字节就能排除前四种。
2. **形态可疑就怀疑类型**：`len=4` 对中文名是不可能的长度；
   末字节 `FF` 不是任何文本编码的合法尾字节。这两个信号指向「非字符串」。
3. **通用 helper 的隐式约定是陷阱**。`CallCanvasOp` 的「Doubles→UInts→Text」
   对它自己那批同类原语成立，但 `DrawText` 的签名是「text 在 argb 之前」。
   加新原语时若沿用 helper，必须核对目标函数的**实际读取顺序**。

### 3.74 画布交互全部失效：输入在**帧外**读取（期七十六·二十八）

**症状**：滚轮不缩放、拖动不平移、点击不选中。日志里 `hov=0` 恒成立。
「逐帧重建树」也没用。

**根因**：UI 是**两段式**执行，绘图原语在渲染阶段跑，而脚本读输入在建树阶段。

```
每帧顺序：ImGuiNewFrame → UiRenderTree(渲染,创建 InvisibleButton) → ImGuiRender → BuildPage(建树)
                                                                                    ↑ 脚本在这里调 CanvasInput
```

`ImGuiCanvasInput` 用 `RequireFrame(handle)` 做前置，但建树阶段
`E->InFrame == false`（Render 已把它置 false）→ **直接返回 false，
交互代码一次都没执行过**。这不是频率问题，是时机问题。

**修法**：输入采集放进 `DrawLayer`（`InvisibleButton` 求值之后、帧内），
缓存到 `ContextEntry`；`CanvasInput` 改为 `RequireOwned`（不要求帧内）只读缓存。

```cpp
// DrawLayer 内，InvisibleButton 之后
E->InHovered = ImGui::IsItemHovered();
E->InDown    = IO.MouseDown[0];
E->InDragX   = E->InHovered ? IO.MouseDelta.x : 0.0;
E->InWheel   = E->InHovered ? IO.MouseWheel : 0.0;

// CanvasInput 内
ContextEntry* E = RequireOwned(DomainHandle(Domain));  // ← 不是 RequireFrame
```

**顺带必须修的三个手感缺陷**：

| 缺陷 | 原因 | 修法 |
| --- | --- | --- |
| 单击导致整图平移 | 只看 `MouseDelta` 非零就当拖拽 | 平移额外要求 `InDown` |
| 快速点击漏判 | `IsItemClicked` 要求「上帧已 hover」 | 改判 `IsItemHovered() && IsMouseClicked(0)` |
| 看得见点不中 | 命中半径 8px，节点是 6px 圆 | 提到 `NodeR + 14`，并按缩放放大 |

**坐标系陷阱**：`CanvasInput` 返回的 `MX/MY` 已扣掉画布原点（局部坐标），
`ToScreen` 输出的**也是**局部坐标（绘制时才由 `DrawCircle/DrawText` 加回原点）。
两者同域可直接比。混入屏幕坐标会得到恒定等于画布原点的偏差
（实测 `(874,178)` vs `(602,47)`，差 `(272,131)` = 画布原点），永远命不中。

**自动化验证配方**（新增 `--wheel` / `--drag` 注入参数）：

```bash
# 缩放：dy@frame@x@y（x,y 必须是画布内的**屏幕**坐标）
./QaGui.exe --headless --link nav.kbase --link kb.mode.graph --wheel "1.0@2@700@450"
#   → [GIN] zoom=1.00 → 1.10

# 平移：x1,y1>x2,y2@frame
./QaGui.exe --headless --link nav.kbase --link kb.mode.graph --drag "700,450>780,530@1"
#   → [GIN] pan=(0,0) → (80,80)   （正好等于注入位移）

# 点选：同坐标按下松开（屏幕坐标 = 画布局部坐标 + 画布原点）
./QaGui.exe --headless --link nav.kbase --link kb.mode.graph --drag "1146,309>1146,309@1"
#   → [GIN] sel=0 → 65536 且 pan 不变（证明单击不误触发平移）
```

**注入域必须建足槽数**：`UIntNewElementOrderFunction(N, D)` 的 `N` 是**槽数**，
只建 1 槽然后往 `[1]/[2]` 写是越界（读到 0 / 读瞎值，且不崩）。
`Element X; GetUIntElement(X)=Handle; UIntNewElementOrderFunction(X, out)`
这种写法是**错的**（X 变成槽数=handle 的巨型数组）。


### 3.75 力导向「节点堆积在边缘」：椭圆软边界 + 按度加权（期七十六·二十九）

**症状**：图谱节点全堆在画布矩形边缘，中间反而空。

**先量化，别靠肉眼**。加一个探针输出四个指标（`QA_GRAPH_DIST=1`）：

```
[DIST] n=125 edge=39(31.2%) fill=0.89x1.00 minDist=34.3 overlap=0
```
- `edge%`：落在椭圆外圈 8% 环带内的节点占比（**堆积度**，主判据）
- `fill`：节点包围盒 / 椭圆直径（`<0.4` 说明缩在一角）
- `minDist`：最近节点对距离（小于半径和即重叠）
- `overlap`：重叠对数（**必须为 0**）

**根因一：矩形钳制**。用 `clamp` 把越界节点压回矩形内框，越过越压，
节点就贴在四条边上排成一列。前端 `flow-draw.js` 用**椭圆软投影**：

```js
const e = sqrt(e2);
n.x = BCX + dx / e;   // 投影到弧面
// 再抵消沿外法线的速度分量，防止贴边抖动
const vn = (n.vx*nx + n.vy*ny) / nl;
if (vn > 0) { n.vx -= nx/nl*vn; n.vy -= ny/nl*vn; }
```

**根因二：力模型选错**。FR（`k²/d` 斥力 + `d²/k` 引力 + 温度截断）
在温度衰减到 `0.5` 后位移被截死，被压到边上的节点**永远回不来**。
前端用的是「速度积分 + 阻尼」弹簧模型：

| 常数 | 值 | 含义 |
| --- | --- | --- |
| REP | 4200 | 斥力系数（`f = REP/d² ÷ d`） |
| SPR | 0.02 | 弹簧系数（`f = (d-REST)*SPR`） |
| REST | 95 | 静息边长 |
| GRAV | 0.012 | 向心力 |
| DAMP | 0.82 | 阻尼 |
| PAD | 9 | 抗重叠间距 |

**根因三（前端自身也有）：不按度加权**。
本库 125 节点实测 `deg=0` 有 **35 个**、`deg=1` 有 **54 个** ——
**71% 的节点没有弹簧提供向心约束**，只靠 `GRAV=0.012` 会被斥力推到
椭圆弧上。实测椭圆半径：孤立节点 **0.76**、叶子 **0.78**、hub **0.55**
—— 图上就是「中心一团结、四周一圈散点」。前端同算法在这份稀疏数据上
也是这个形态，**所以不能只照抄**。补两处修正：

```cpp
double GW = (Deg[I] < 0.5) ? 4.0 : (Deg[I] < 1.5 ? 2.0 : 1.0);  // 向心力按度加权
double WA = (Deg[A] < 0.5) ? 0.25 : (Deg[A] < 1.5 ? 0.5 : 1.0); // 斥力按度缩放
```

**根因四：精确投影导致滞留壳层**。投影到弧面 `*1.0` 时，`Bound` 抵消了
向外的法线速度、却没有向内的力 → 节点粘在弧上不动。投影到 **0.94**
留出回流余量。

**根因五：末轮抗重叠扰动**。抗重叠全程满强度时，会在末轮持续互相推挤。
用 `[CONV]` 探针抓到证据：`vavg` 第 200 轮已降到 0.11（基本静止），
到第 300 轮 `vmax` 反而**反弹到 3.4**，把一群节点推成贴边尾巴。
修法：强度随迭代衰减 `1 → 0.25`。

**`[CONV]` 探针（区分「没收敛」与「收敛到边界」）**：

```
[CONV] it=1   vmax=13.05 vavg=5.285
[CONV] it=201 vmax=0.90  vavg=0.123
[CONV] it=300 vmax=0.60  vavg=0.086   ← 末轮不再反弹
```
`vavg` 收敛但 `edge%` 高 → 是**力平衡位置**错（改力），不是迭代不够。
`vmax` 末轮反弹 → 是**某个约束在末轮施力**（改衰减）。

**布局域与画布比例必须一致**。布局在 `LW×LH` 里做、绘制时等比映射；
若 `LH` 照抄前端的 560 而画布是 900×640，比例 1.75 vs 1.41 → 椭圆被压扁，
纵向先撑满、横向留白，节点堆在上下两条弧上（实测 `edge=38.4%`）。
`LH = LW * (H / W)` 才对。映射后 `fill=1.00` 说明没铺满也没溢出。

**结果**（同一数据，改前 → 改后）：

| 库 | 节点 | edge% | minDist | overlap |
| --- | --- | --- | --- | --- |
| ctx=2 | 125 | 31.2 → **18.4** | 34.3 → 28.0 | 0 |
| ctx=3 | 289 | 33.9 → **26.3** | 9.4 → 17.4 | 0 |
| ctx=5 | 165 | 37.6 → **12.1** | 25.3 → 30.6 | 0 |
| ctx=11 | 33 | — → **0** | — → 33.6 | 0 |

前端同算法在 980×560/125 节点下的基线是 `edge≈35%`（本地 Python 复刻验证），
所以这里不是「比前端差」，而是**比前端更好**。
注意 `edge%` 不可能为 0：椭圆边界本来就会让外圈有节点。

**离屏视觉核对（数字好 ≠ 形态好）**：`QA_GRAPH_DUMP=<path>` 导出坐标，
用 PIL 画出来看。两团分布同样能让 `fill` 接近 1，只有看图才能发现。
本轮正是靠图才发现「右下角一撮贴边」和「中心偏移」。

### 3.76 点击与拖拽必须靠「松开时比位移」分离（期七十六·三十）

**症状**：拖动整张画布平移时，起点附近的节点被顺手选中
（实测 `--drag` 平移时 `sel` 从 0 变成 65603）。

**根因**：点击判成「本帧按下 + item hovered」。而**拖拽也是从按下开始**，
那一帧同样满足条件——两者在按下瞬间不可区分。

**修法**：按下的帧只记起点，**松开**时比总位移：

```cpp
bool WasDown = E->InDown;
E->InDown = IO.MouseDown[0];
if (E->InHovered && !WasDown && E->InDown) {        // 按下：只记起点
    E->GestActive = true; E->GestX = IO.MousePos.x; E->GestY = IO.MousePos.y;
}
if (E->GestActive && WasDown && !E->InDown) {       // 松开：比位移
    double Gx = IO.MousePos.x - E->GestX, Gy = IO.MousePos.y - E->GestY;
    if (Gx*Gx + Gy*Gy <= 25.0) E->InClicked = true; // ≤5px 才算点击
    E->GestActive = false;
}
```

与前端 `moved` 标记同语义（`onclick` 里 `if (moved) return;`）。

**测试注入必须三帧**：`--drag` 原本只发「按下 → 移动」两帧，
改成松开判定后**永远不会触发选中**（因为事件里没有松开）。
必须补第三帧 `ImGuiInjectRelease`。这类「改了判定条件导致注入失效」
很容易被误判成「修复没生效」，先确认注入序列是否覆盖了新的判定路径。

**验证三个手势互不串扰**（这是判据，缺一不可）：

| 手势 | 期望 |
| --- | --- |
| `--wheel` 滚轮 | `zoom` 变，`sel` **不变** |
| `--drag` 平移 | `pan` 变，`sel` **不变** |
| `--drag` 同坐标按下松开 | `sel` 变，`pan` **不变** |

### 3.77 画布裁剪 / 标签避让 / 文字阈值：三条约束都要跟着视口走（期七十六·三十一）

**背景**：图谱节点多、标签密，需要「画布外不渲染」「标签不重叠」
「节点太多时不标文字」。三件事看起来独立，实际共用同一个判据——
**画布内可见性**，所以必须先统一算出可见集，再谈后两条。

```cpp
// 第一步：算屏幕坐标 + 可见性（一次遍历，后续全部复用）
for (每个节点)
    Scr[I] = ToScreen(pos);            // 屏幕坐标只算一次
    Vis[I] = (在画布内或余量内);
    if (Vis[I]) VisCount++;
```

**坑一：裁剪余量必须按方向区分**。
最直觉的写法是四边同一个 `CullPad`。但**标签是从节点向右延伸的**
（14 个汉字 ≈ 224px），而节点圆点只有 6px。于是出现这种情况：

```
节点在 x = -50（圆点在画布外） → 判为不可见 → 整个节点+标签都不画
但它的标签本应从 x = -44 画到 x = 180 —— 有 180px 在画布内，被误裁
```
表现是「左边明明有节点却完全没名字」，很容易被当成避让太激进。
修法：左侧余量按标签最大宽度（`260`），右侧只需圆点（`24`）。

```cpp
const double CullPadL = 260.0;   // 左侧：留标签反向伸入
const double CullPadR = 24.0;    // 右侧：标签向右不会再回来
```
实测 3x 缩放下可见数从 48 增到 **54**，多出的 6 个正是这类节点。

**坑二：文字阈值要用「可见数」而不是总数**。
用户放大到 3 个节点时正是最想看标签的时候，此时用总数 125 判断会
一直不标；反之放大到局部但仍有 40 个重叠，标了也是噪声。
判据必须跟着视口：

```cpp
const size_t TextLimit = 20;
bool ShowText = (VisCount < TextLimit);   // 不是 Nodes.size()
```
选中项**例外**：用户主动点选的必须有标签，不受阈值约束。

**标签避让**：用估算矩形做碰撞检测，相交则跳过。
不必调用 `CalcTextSize`（那需要额外原语），按字符类别估即可——
CJK 是等宽方块，ASCII 约半宽：

```cpp
if (B < 0x80)  Wd += FontPx * 0.5;      // ASCII
else if (3 字节) Wd += FontPx;           // CJK
```

**避让的量化效果**（3x / 48 可见节点，同样数据）：
不避让画 **45** 个（大量重叠），避让后画 **32** 个 —— 13 个被跳过。
判据是「标签数 < 可见数」即避让在起作用。

**截断要按字符而不是字节**：`T.substr(0, 14)` 会把三字节的中文码点切碎，
渲染出乱码。必须按 UTF-8 首字节推进：

```cpp
size_t N = (B < 0x80) ? 1 : ((B >> 5) == 6 ? 2 : ((B >> 4) == 14 ? 3 : 4));
```

**验证探针**（`QA_GRAPH_DIST=1`）必须把三个量一起打出来：

```
[VIEW] total=125 visible=125 labels=0 text=0 zoom=1.00
[VIEW] total=125 visible=54  labels=0 text=0 zoom=3.00
[VIEW] total=125 visible=16  labels=15 text=1 zoom=8.00   ← 阈值打开
[VIEW] total=125 visible=10  labels=9  text=1 zoom=10.00  ← 避让跳 1
```
只有 `total` 是看不出问题的——阈值和避让都依赖 `visible`，
不打印它就无法判断「没标签」是阈值关着还是避让全跳过了。

**诊断变量的副作用要当心**：为验证阈值加了 `QA_GRAPH_ZOOM`（每帧强制
设缩放）。结果平移测不出来了——该变量每帧把 `GraphZoom` 覆盖回定值，
而 `ToScreen` 依赖它做鼠标→节点映射，注入的拖拽坐标算不对。
临时诊断入口用完要**删掉**，否则它会污染其它诊断的结论。
改用「放大 + 拖拽」组合时，注意拖拽终点必须在画布内，否则
`hovered=false`，平移会被正确跳过（这是预期行为，不是 bug）。

### 3.78 「画布外仍在渲染」是三处成因叠加，必须逐条排查（期七十六·三十二）

上一轮以为加了裁剪就完事，用户仍报「超出画布还在渲染」。查证后是
**三处独立成因**同时存在，只修一处不会见效。

**成因一（主因）：裁剪余量用错了对象**。
为了让标签能反向伸进画布，我把左侧余量设成 `260`。但同一个常量
也用在了**节点可见性**判定上：

```cpp
// 错的：x = -200 的节点被判为「可见」，照旧绘制
bool In = (P.first >= -CullPadL && ...);   // CullPadL = 260
```
节点圆点只有 6px，用 260 的余量等于完全不裁。
**修法：两套常量分开**，`NodePad=10` 只给节点；标签改按自身矩形
与画布求交（不借用节点余量）。

**成因二：DrawLayer 从未设裁剪矩形**。
没有 `PushClipRect` 时，所有画布图元都画到窗口任意位置——越界部分
直接落在左侧导航栏和工作区上。**而且必须逐个原语加，不能只在
DrawLayer 里加**：

```
DrawLayer  { PushClipRect; 背景板; 网格线; InvisibleButton; PopClipRect }
DrawCircle / DrawLine / DrawText   ← 之后各自独立调用，此时裁剪区已恢复
```
用一个 RAII 小结构在每个绘制原语里 push/pop：

```cpp
struct CanvasClip {
    bool Active = false;
    CanvasClip(ContextEntry* E) {
        if (!E || E->CanvasW <= 0 || E->CanvasH <= 0) return;
        ImGui::PushClipRect({E->CanvasOx, E->CanvasOy},
                            {E->CanvasOx + E->CanvasW, E->CanvasOy + E->CanvasH}, true);
        Active = true;
    }
    ~CanvasClip() { if (Active) ImGui::PopClipRect(); }
};
```

**成因三：布局映射没有内缩边距**。
等比映射后节点**中心**可以正好落在画布边界上，圆点就跨出去一半
（画面是「边缘有半截节点」）。映射时按最大圆点半径留 `Inset`：

```cpp
const double Inset = NodeR + 4.0 + 4.0;      // 含选中放大余量
const double AvailW = W - Inset * 2, AvailH = H - Inset * 2;
const double Scale = (AvailW/LW < AvailH/LH) ? AvailW/LW : AvailH/LH;
const double OffX = Inset + (AvailW - LW*Scale) * 0.5;
```

**连线判定要用「任一端点出界就不画」，不是「线段与矩形相交」**。
后者会把「一端在内一端在外」的边也画出来——视觉上是条从画布内
伸出去、在半空中戛然而止的线，末端悬空指向看不见的节点，比不画更乱。

**验证必须用坐标断言，不能看截图**。本轮我先靠肉眼看缩略图，
一会儿觉得「贴边了」一会儿觉得「没溢出」，来回误判三轮。可靠的判据：

```cpp
// 把要画的圆点外接矩形打出来，与画布比较
[BOUND] canvas=(820,520) circles=(149.7,43.0)-(699.7,477.5) inside=1
```
`inside=1` 即所有圆点完整落在画布内。**同时注意**：像素颜色法在这种
深色 UI 上不可靠——窗口整体背景恰好也是 `(11,14,17)`，和画布背景色
相同，无法用颜色区分画布内外；侧栏文字也会被误判成「画布外的元素」。
`PrintWindow(hwnd, hdc, 2)` 抓 D3D 内容可用，但只适合肉眼终检。

**平移后会「什么都看不见」是正常的**：`pan=(600,300)` 时整个图被推出
画布，`visible` 从 125 掉到 1。这不是 bug，是裁剪生效的证据。
`drawn` 也应同步下降（本例 298 → 119）。

**另：调试截图别提交**。本轮把 `shot*.png` 误 add 进仓库，
`.gitignore` 又写成了 `*.png`（会误伤资源图），改成 `/shot*.png`
这类精确前缀。

### 3.79 卡顿定位：先分段计时，别猜渲染慢（期七十六·三十三）

**症状**：图谱页明显卡顿。

**第一原则**：加 `[FT]/[BT]` 分段计时再动手。本例实测
`render=4~6ms`、`build=70~104ms`、总帧 550ms —— 渲染根本不是瓶颈，
三处开销全在建树阶段反复访问 daemon：

| 阻塞源 | 单次成本 | 原频次 | 合计 |
| --- | --- | --- | --- |
| `kbase.objects` | 172ms | 每帧 1 次 | 172ms/帧 |
| `kbase.object`（ghost 补名） | 172ms | 每帧 8 次 | **1.4s/帧** |
| 重建 338 个树节点 | — | 每帧 | 70~104ms |

三处逐个消除后：**550ms → 6ms（约 90 倍）**。

**阻塞源一：数据请求每帧重发**
逐帧重建是为了读画布输入，但 `BuildPage` 里每次都发 `kbase.objects`。
数据只在换库时变 → 按 context 缓存解析结果（`GraphNodes/GraphEdgeList`）。

**阻塞源二：失败没记缓存 → 每帧重试**
```cpp
QaGuiSvc::Result OR = Call(..., "kbase.object", ...);
if (!OR.Ok) continue;              // ✗ 没记 GhostTried，下帧同一批再试
```
修法：**查到与否都记** `GhostTried`；且补名只在数据加载那一帧做一次。
补名只影响可读性（把 `#131149` 换成名字），不值得为它牺牲帧率。

**阻塞源三（结构性）：不该每帧重建**
`AddNodeAttr` 每次调用都新建整个 `Attrs` 数组并拷贝已有元素，是 O(n)；
338 个节点 ≈ 2570 次 Element 分配/拷贝/释放。但**根因不是它慢，
而是不该每帧做**——逐帧重建的初衷只是「让画布输入被读到」，
而输入已缓存在 `ContextEntry`，且它只改 `GraphZoom/Pan/SelSi` 三个值，
这些值的消费方是**下一帧的绘制**。

正确拆法：把交互处理抽成独立函数由主循环每帧调用，
建树只在状态变化时做：

```cpp
// 主循环内
if (ProcessGraphInput(AppState, CallUi)) Changed = true;  // 每帧，开销与树大小无关
if (Changed) { /* 重建树 */ }                              // 仅状态变化
```

`ProcessGraphInput` 需要复现绘制用的 `ToScreen` 变换，否则命中有偏差。
映射参数（`LayoutScale/OffX/OffY/NodeR`）在建树时算好存进 State，
「上一次建树时的映射」始终有效——布局不随鼠标变化。

**验证配方**：
```bash
QA_FRAME_TIME=1 ./QaGui.exe --headless --link nav.kbase --link kb.mode.graph
# [FT] frame=5.8ms render=5.1ms     ← 目标 <10ms
```
**性能优化后必须重验三手势**——本轮移走输入处理时把 `[GIN]` 打印
一并删了，导致「交互全失效」的假象；加回后才确认真好。
判据：缩放 1.00→1.10、平移 0→(300,150)、点选 →65536，且互不串扰。

### 3.80 阈值类参数怎么验证（期七十六·三十四）

调整「可见节点 < N 才显示标签」这类阈值时，**不能靠缩放去凑区间**
——headless 只有 5 帧、真实滚轮注入也不稳（本例注入 8 次滚轮，
`visible` 仍是 125），根本调不到想验证的 20~29 区间。

**两个可用的验证手段**：

1. **临时环境变量覆盖阈值**，直接验证判定分支的边界：
```cpp
size_t TextLimit = 30;
char TL[16] = { 0 };
GetEnvironmentVariableA("QA_GRAPH_TEXTLIMIT", TL, sizeof(TL));
if (TL[0]) TextLimit = (size_t)atol(TL);
```
  可见数固定 125，扫几个覆盖值即可确认分支正确：
```
limit=30  → text=0  (125 >= 30)
limit=126 → text=1  labels=52
limit=0   → text=0
```

2. **用平移把可见数推进目标区间**（平移量单调可控，比缩放稳）：
```
pan 500,300→640,380 : visible=112 text=0
pan 500,300→850,580 : visible=40  text=0
pan 500,300→880,600 : visible=28  text=1 labels=14   ← 阈值 30 打开
pan 500,300→900,620 : visible=22  text=1 labels=12
```

验证完**必须删掉覆盖开关**，否则它会成为一个隐藏的可变入口
（本轮已删，并确认 `grep QA_GRAPH_TEXTLIMIT` 无残留）。

**阈值取值的取舍**：20 偏保守——稍放大一点整片标签就消失，中文名
很难看到；30 让「可见 20~29」这一档也能显示，同时避开 125 节点
全览时的噪声。密集区靠避让过滤（所以 `labels < visible` 是正常的：
本例 visible=28 只标了 14 个，另外 14 个因重叠被跳过）。

### 3.81 有向图必须有箭头原语；refs 判定的两处一致性（期七十六·三十五）

**症状**：图谱里「意向性对象间的指向」看不出方向。

**根因**：只有 `DrawLine`/`DrawCircle` 两条画布原语，**画不出箭头尖端**，
于是有向引用在界面上退化成无向连线——方向信息完全丢失，而且不看源
代码根本意识不到（连线看起来是对的）。

**修法**：新增 `ImGuiDrawTriangle`（`AddTriangleFilled`）+ UiRender
Kind=36。注意 `KindMaxExt` 必须同步 35→36，否则新 Kind 被当成非法值。

边按前端 `flow-draw.js` 的做法渲染：
```
起点 = a + u * ra          （源圆外缘）
终点 = b - u * (rb + 2)    （目标圆外缘，留 2px 避免被圆盖住）
箭头长 ah、半宽 ah*0.45，尖端在终点，两条后边沿 -u 展开
```
**必须收缩到圆外缘**：不收缩时线段两端被圆点遮住，箭头整颗埋在目标
节点下面，看起来仍然「没有方向」。另需跳过 `(Ex-Sx)·u <= 1` 的退化边
（两节点几乎重合时箭头会反向）。

**验证判据**：`drawn` 应恰好增加 `边数`。本例 298 → **378**（+80），
与 80 条边一一对应；若只增加一半说明有边被退化判断跳过了。

**refs 判定的两处不一致**（同一对象在两个接口会显示不同边数）：

| 位置 | 原条件 |
| --- | --- |
| `kbase.objects`（图谱用） | `Size > 0 && Size <= 4` |
| `kbase.object`（详情用） | `Size == 2 \|\| Size == 3` |

两处都放宽/写死得不对。正确语义是「质性指向」——**该质性序偶的质料
本身就是一个对象超索引，指向另一个已挂载对象**，三条缺一不可：

```cpp
Mat.KeySpace != nullptr
  && Mat.Size >= 2 && Mat.Size <= 4   // 1 字节只能编码 0..255，
                                      // 不可能指向已分配对象（内核段从 0x10000 起）
  && SuperIndexToUIntFunction(Mat, TU)
  && GetUIntElement(TU) != 0
  && GetUIntElement(TU) != SI         // 排除自引用
  && MountedSI.find(GetUIntElement(TU)) != MountedSI.end()  // 必须已挂载
```
「必须已挂载」这条是关键：纯编码启发（「2 字节即 SI」）会把短文本、
UInt 字段误标成边。

**验证方式**：收紧前后对比同一份数据。本例完全一致
（124 对象 / 46 有 refs / 80 边 / 0 自引用）→ 说明现有边本就合法，
收紧只是消除潜在误判；若收紧后边数明显减少，说明之前确实混入了
非指向性数据。

**改 Service.cpp 要按二进制处理**：该文件不是纯 UTF-8（含 GBK 字节），
`io.open(..., encoding='utf-8-sig')` 会抛 `UnicodeDecodeError`。
用 `open(p,'rb')` + 把待替换片段 `encode('utf-8')` 后替换，再写回。

### 3.82 意向性对象的本质是质性序偶集合，详情要按条展示（期七十六·三十六）

**用户要求**：选中节点时展示其全部意向性信息，「按条目展示质性和质料」。

**关键发现**：`kbase.object` 已经返回了 `pairs`，不需要新 op：

```
pay=[['si',65553],['name','...'],['size',160],
     ['pairs', [ [['q',65540],['m',[['t','bytes'],['v',<GBK 字节>]]]],
                 [['q',65545],['m',[['t','si'],['v',65581]]]], ... ]]]
```

每条 = `{q: 质性码, m: 质料}`，质料两种形态：

| `t` | 含义 |
| --- | --- |
| `"si"` | 质料本身是对象超索引 → **该质性指向另一个对象**（即图谱里的边） |
| `"bytes"` | 原始字节 → 名字/描述/结构化数据 |

**质性码是「段基 + 段内偏移」**：实测 `65540 = 0x10004`、`65545 = 0x10009`，
内核段基 `0x10000`。段内偏移对应 `ServiceIntentionalitySuperIndex.h`
里的常量（`ShowStream=4`、`MapTable=5`、`E_Belong_S=38`…）。所以取名字用
`Q & 0xFFFF` 查表，未知的就显示 `(未知)` + 十六进制码，**不要猜**。

**质料渲染要分类型处理**：
- si 型 → 解出目标对象名（`NodeIdx` 里查，查不到显示 `#si`）
- bytes 型 → 先试 GBK 解码且要求**全部字符可打印**，是则显示带引号文本；
  否则显示 `hex[长度] + 十六进制`（最多 32 字节）。
  用 GBK 判断而不是 UTF-8：本库 ShowStream 质料是 GBK
  （实测 `cfb5cdb3...` = 「系统…」的 GBK）。

**这同时印证了「质性指向才连接」**：65553 的 10 条序偶里 9 条 `si 指向`，
与图谱里该节点的 9 条出向边一一对应；`CannedData` 那条是 bytes 质料，
**不产生边**。所以「边数 = si 型质料条数」是可断言的判据。

**表格单元格不是独立 Kind**：`K::TableRow` 只是容器语义，真正的
「进下一列」由 `ImGuiText` 内部的 `TableNextColumn` 驱动
（UiRender 里 TableRow 的注释写了原因：`TableNextRow` 在该上下文会崩）。
所以单元格要用 `K::Text`，不要发明 `K::TableCell`。

**性能**：单次 `kbase.object` 约 160ms，必须按 `(si, context)` 缓存
（`SelPairsSi/SelPairsCtx`），否则每次重建树都要等。

**验证**：`sel pairs si=65553 n=10` 与接口返回的 pairs 条数一致；
`drawn` 增量应等于「表头 4 + 行数×4 + 标题若干」（378 → 394）。

### 3.83 ghost 先入表导致实体名字丢失；ShowStream 三级回退（期七十六·三十七）

**症状**：质性序偶里 si 型质料的目标显示 `#65560` 这类数字，
但这些对象明明是**本库实体**、也确实有 ShowStream。

**根因（这是个隐蔽的顺序缺陷）**：`AddNode` 对已存在的节点直接
`return`。而节点加入顺序取决于引用顺序——某个对象先被**别人引用**
（以 ghost 身份加入，名字 `"#65560"`），等轮到它自己被遍历为实体时，
`AddNode` 发现 `Idx` 已有记录就跳过，名字永远停在 `#数字`。

```
遍历 obj A: refs 含 65560 → AddNode(65560, "#65560", ghost=true)  ← 先入表
遍历 obj 65560 自己      → AddNode(65560, "系统内核…", ghost=false) ← 被 return 跳过
```

**修法**：已存在时不能什么都不做，要按「实体化」升级：

```cpp
if (It != Idx.end()) {
    if (!Ghost && Nodes[It->second].Ghost) {      // ghost → 实体
        Nodes[It->second].Ghost = false;
        Nodes[It->second].Name  = Nm;             // 覆盖 #数字
    }
    return;
}
```
实测 65560 / 65575 / 65588 三个对象正是这个情况。

**ShowStream 三级回退**（用户要求：有 ShowStream 输出它，否则输出 UInt）：
1. 本库节点表已有 → 用它名字（`kbase.objects` 的 `name` 字段**就是**
   ShowStream 质料，即 `q=0x10004`）
2. 否则调 `kbase.object{si}` 取 `name` 字段
3. 都没有 → 输出 `SuperIndex=<UInt>`（不要用 `#si` 占位，用户明确要 UInt 数值）

**必须缓存**：单次 `kbase.object` 约 160ms，解析一个 10 条序偶的节点要
9 次 → 1.4 秒，且每次点选都重来。缓存 `si → name`（**空串也缓存**，
表示查过但没有 ShowStream），否则会反复重查。

**验证要点**：只看「条数对不对」无法区分三级回退是否生效——必须逐条
打印 `q` / 类型 / 解析结果。本轮就是靠这个才发现 3 条本可解析却回退了。

### 3.84 表格会静默裁掉超高的行；drawn 数看不出来（期七十六·三十八）

**症状**：选中节点后质性序偶「只显示一部分」，用户说「不能触发对所有
条目的显示」。

**先分清是数据问题还是布局问题**。本例数据层完全正常：
```
QaGui: sel pairs si=65553 n=10      ← 解析出 10 条
[TB] begin=1 ok=1 id=... cols=4     ← 表格创建成功
QaGui: frame 4 drawn=394            ← 节点数也对
```
三项都对，但屏幕上只有 3~7 行 —— **问题在布局，不在数据**。
所以「看到的不等于渲染的」，必须先证明数据层，再查布局。

**成因一：Table 容器裁掉超高的行，且不能开 ScrollY**。
- 开 `ImGuiTableFlags_ScrollY` 会让 `BeginTableEx` 走 `use_child_window`
  分支，在 `IsClippedEx` 处早退 → 第二帧起 `begin=0`，整页从 604 节点
  塌到 27（这是踩过的坑，注释里已写明）
- 而外层 `ScrollRegion` 只能裁、不能替表格内部滚动
- 结果：行数超过 `Outer` 高度就**静默丢弃**，`drawn` 却看起来正常

**修法：行数可变的列表不要用 Table，直接逐行 `TextWrapped`**。
主区的 ScrollRegion 会正常滚动，条目再多也不丢。表格只适合
「行数固定且能确定高度」的场景。

**成因二：表格的 `h` 属性原先根本没被读取**。
`UiRender` 的 `Table` case 不读 `h`，`CallTable` 也把 `Outer` 高度
写死 `0.0f`。要让高度生效必须两处都改：case 里读 `h` 传给
`CallTable`，`CallTable` 写进域的第 5 槽，`ImGuiTable` 原语再读出来。

**成因三：画布占高太多**。画布 520px 吃掉主区 740px 的大半，详情
被挤出可视区。压到 420 即可。压缩时**布局域必须按比例推导**
（`LH = LW * H / W`），否则椭圆变形、边缘节点被压扁。

**验证要点**：数「屏幕上有几条」而不是看 `drawn`。`drawn` 只反映
树里有几个节点，被容器裁掉的节点**仍在树里**，所以对它们完全不敏感。

### 3.85 滚动渲染：布局预算 + ScrollRegion 自身滚动（期七十六·三十九）

**做法**：可变长列表放进**独立 `ScrollRegion`**，给定固定高度，
条目在该区内滚动；页面其余部分位置稳定，条目再多也不丢。

**关键前提是「布局预算」**。主区高度是固定的，各项必须加起来装得下：

```
顶栏 56 + 画布 H + 状态 28 + 提示 44 + 按钮 36
  + 详情（分隔 30 + 标题 24 + 滚动区 H2） ≤ 主区 740
```
本例 H=420 时详情只剩 142px，滚动区底部**会被窗口下沿直接裁掉**
（实测滚动区根本看不见，不是「滚动不生效」）。压到 H=300 后
详情可留 260，正好约 10 行。

压缩画布时**布局域必须按比例推导** `LH = LW * H / W`，
否则椭圆变形、边缘节点被压扁。

**验证滚动机制（不能只看画面）**：
- `maxY == 0` —— 内容恰好装下，**不需要**滚动（正常，不是缺陷）
- `maxY > 0` —— 可滚动，`SetScrollY(n)` 后 `scrollY` 应变

```cpp
ImGui::GetScrollY(); ImGui::GetScrollMaxY(); ImGui::GetWindowHeight();
```
这三个都是**公开 API**，不需要 `imgui_internal.h`（`GetCurrentWindow()`
需要，会编译失败）。

**`GetScrollMaxY` 要等一帧布局才准**，headless 只跑 5 帧、选中又发生在
第 4 帧，首帧读到恒为 0。真实窗口跑到第 500+ 帧才读到正确值。

**鼠标滚轮注入在后台/headless 窗口不可靠**：实测 `SetCursorPos` 之后
`ImGui::GetIO().MousePos` 仍不变，滚轮永远不生效。要验证滚动位置变化，
用程序 `SetScrollY` 而不是模拟滚轮。

**诊断入口用完必须删**：本轮为验证加了 `QA_SCROLL` / `QA_GRAPH_SCROLLH`
/ `QA_GRAPH_SCROLLY` / `ImGuiScrollState` 四条，验证完全部移除并
`grep` 确认计数为 0。其中删除时两次切坏了函数结构（多删了收尾括号），
最后靠 `git checkout -- <file>` 整体恢复、再改用 `edit` 精确替换才干净
——**删代码块时用 edit 定位首尾，不要用 find/slice 猜边界**。

### 3.86 前后端清单不一致：两端都要查，别只信一端（期七十六·四十）

**症状**：审阅前端同步状态时发现前端 102 份方案、GUI 90 份。

**两边都错**，各差在不同的维度：

| | 扫描范围 | 递归 | 结果 |
| --- | --- | --- | --- |
| 前端 | **整个 KRS** | 是 | 102（混入 12 份 ImGui 控件示例） |
| GUI | `KRS/Data/KRS_Solution` | **否** | 90（漏掉 `cases/` 的 4 份） |
| 正确 | `KRS/Data/KRS_Solution` | 是 | **94** |

**前端的错**：`listSolutions` 递归扫全 KRS，把
`KRS/ImGui_KRS/examples/*.lan|*.pi` 也算成方案。
判定依据应当是「**是否归档为解决方案**」，不是「是否存在 .lan/.pi 文件」。
修法：限定扫描根为 `KRS/Data/KRS_Solution`，并让**读取源码的路径
跟着 scanRoot 走**（只改扫描不改读路径会读不到源码）。

**GUI 的错**：`ScanSolutions` 只扫一层（`Dir\*.lan` + `Dir\*.pi`），
而 `KRS_Solution` 下还有 `cases/` 子目录放 4 份 MathCase 方案。
修法：递归收集（深度上限 6），归并键用「**子目录/stem**」而不是裸 stem
——否则不同子目录的同名方案会被误合并成一份。

**教训：发现两端不一致时，不要假设「前端一定对」或「GUI 一定对」。**
本例如果只改 GUI 去追 102，就会把示例文件也当成方案；
如果只改前端去追 90，就会丢掉 4 份真方案。正确做法是
**回到「什么才算一份方案」的定义**，两端各自校对自己的判据。

**同步状态核对清单**（本次实测结果）：
- `GET /api/v1/kbases`：61 个库、全部 `mounted`、`source=kernel`、无 stale
- `GET /api/v1/kbases/2`：124 条目 / 80 refs / 46 个有引用
  —— 与 GUI 的 `kbase.objects{context:2}` 完全一致
- detail 里还带全库名表（3678 条），跨库 ghost 补名一次全拿、零追加请求
- `GET /api/v1/solutions`：修正后 94 份，与 GUI 一致

**诊断技巧**：本机 curl 被公司代理拦截（响应头有 `via: 1.1 google`，
内容是 `response 404 (backend NotFound)`），会误判成「服务没起」。
必须加 `curl --noproxy '*'` 直连 127.0.0.1。

### 3.87 问答流图校验法 + 同步缓存不能复用同步 ttlCache（期七十六·四十一）

**深入校验 /solutions/graphs 的可靠手法是「用同一解析器重跑再对比」**，
不是数总数对不对。总数对得上但个别方案错了，肉眼永远发现不了。

```bash
# 用服务端同一个解析器重算，逐份对比节点数/边数
node -e "
const lf=require('./server/lan-flow.js');
// 遍历全部 .lan，与 API 返回的 it.g.nodes/edges 长度逐一比对
"
```
实测 94 份 `.lan` **0 处不一致**，才能说解析正确。

**校验清单（都能量化）**：

| 项 | 期望 | 实测 |
| --- | --- | --- |
| 各 .lan 节点/边数 vs API | 全等 | 0 不一致 |
| 节点状态词 | ∈ {Pending, Untractable, Tractable, TraUntractable} | 0 非法 |
| 跨方案边 `check.ok` | 全 true | 9/9 |
| 逆序边（同图内 layer 不递增） | 0 | 0 |
| 重复边 / 自环 | 0 | 0 |
| 同图多节点却无连边（真孤岛） | 0 | 0 |
| 渲染 `_buildScene` 布局 | 全部有 row | 94/94 |

**「孤岛」要先分组再判**：65 个看似孤立的节点全在 `graph=0`（图1 前置图），
而图1 本来就只有 1 个匹配触发节点、结构上没有内部边。
按「同一图内节点数 > 1 却无边」重算，真孤岛是 **0**。

**语义链可追溯性检查**（比数量校验更能发现误连）：
```
CalcIntAdd.lan 的 CalcPostKeyedTask( ResultFormKeyS )
  → CalcIntAdd.pi 把 ResultFormKeyS 绑定为 String CalcResultForm
  → CalcResultForm.lan 图1 的触发节点名就是 CalcResultForm  ✓
```

**性能坑：同步 `ttlCache` 不能包 async producer**。
`ttlCache` 把 `producer()` 的返回值直接存进缓存——对 async 函数存的是
**Promise**，后果是：① 失败也被缓存住（重试也拿到 rejected promise）；
② 并发时无法共享在飞请求，会重复计算。

```js
async function asyncTtlCache(key, producer) {
  if (CACHE_OFF) return producer();
  const hit = _asyncCache.get(key);
  if (hit && now - hit.at < TTL) return hit.value;
  const fly = _asyncInflight.get(key);
  if (fly) return fly;                       // 复用在飞请求
  const p = (async () => {
    try { const v = await producer(); _asyncCache.set(key, {at:Date.now(), value:v}); return v; }
    finally { _asyncInflight.delete(key); }   // 失败不写缓存
  })();
  _asyncInflight.set(key, p);
  return p;
}
```

实测 `/solutions/graphs`（解析 94 份 .lan + 子图同构校验）：
**29.1s 冷 → 329ms → 106ms**（约 100~270 倍）。不缓存时前端每次
打开「全部方案视图」都要重算，用户看到的就是「点了没反应」。

---

# 期七十：前端控制台「连不上后端」——其实是后端答不出话

## 症状

`scripts\start-all.cmd` 起完，浏览器打开页面，左下角与顶栏显示
`OFFLINE SNAPSHOT` / `MODE: OFFLINE`，数据是内嵌快照而非内核实时数据。
可 `curl /api/v1/status` 却返回 `kernelAlive: true`、`kernelReply: pong`。

**这句「后端是好的」最容易把人带偏**：后端进程确实活着，但它在关键时刻
**答不出话**，对前端来说与宕机没有区别。

## 定位手法（按此顺序，别跳）

1. **先分清「没在跑」和「答不出」**
   ```bash
   netstat -ano | grep :3789            # 有没有 LISTENING
   curl -s --noproxy '*' -m 5 http://127.0.0.1:3789/api/v1/health
   ```
   ⚠️ 本机若设了 `HTTP_PROXY=http://localhost:7450`（AnyBridge 之类），
   `curl localhost:3789` 会被代理截走并返回 `response 404 (backend NotFound)`。
   **必须加 `--noproxy '*'`**，否则会把代理的 404 误判成后端故障。

2. **量探活本身的耗时分布，而不是看单次成败**
   `tools/probe_eventloop_lag.js <port> <秒数>`：高频打 `/api/v1/health`，
   统计 `>=2s` 的样本。前端探活超时就是判离线，所以「health 有没有超过
   探活阈值」是唯一有意义的判据。
   ```bash
   node tools/probe_eventloop_lag.js 3789 45
   # 修前：45 样本里 2 次 20021ms；修后：514 样本 0 次 >=2s
   ```

3. **对重接口单独计时**（不设超时，看它到底多久）
   ```bash
   curl -s -o /dev/null -m 180 --noproxy '*' -w "%{http_code} %{time_total}s\n" \
        http://127.0.0.1:3789/api/v1/solutions
   # 修前 149s，期间 health 10s 无响应
   ```

4. **CPU profile 指认到函数**（比猜快十倍）
   ```bash
   node --cpu-prof --cpu-prof-dir="$TEMP/prof" -e "
     require('./server/kernel-adapter.js').listSolutions().then(r=>{console.log(r.length);process.exit(0)})"
   node tools/cpuprofile_top.js "$TEMP/prof"     # self time 排序
   node tools/cpuprofile_tree.js "$TEMP/prof"    # 累计时间 + 调用链回溯
   ```
   本例一眼看出：`stat` 占 ~70s、`open` ~12s，全在 `scanKrs` 的 `walk` 里。

5. **区分「主线程被堵」与「系统 IO 饱和」**
   `tools/diag_scan_block.js <appDir>`：同一进程内测事件循环延迟。
   最大延迟个位数毫秒 → 不是同步阻塞，是**完成回调洪水把 timer/IO 饿死**
   （`setTimeout` 的 3s 上限被拖到 60s，探活的 6s 同样被拖掉）。

## 根因（四条，互相叠加）

| # | 位置 | 问题 | 实测代价 |
|---|---|---|---|
| 1 | `service-exchange.js` `listDaemons()` | `execFileSync('powershell', Get-Process)` 枚举进程，**同步**堵住事件循环 | 空闲 1.4-1.7s；`stop-all` 刚杀完一批进程时 **20s** |
| 2 | `kernel-adapter.js` `kbaseFiles()` | 为取「某库直属文件」每次 `scanKrs(KRS_DIR)` 全树扫；`unitObjects` 对每个库各调一次，`archiveOwnerMap`/`solutionOwnerMap` 又各遍历全部库 → O(库数×文件数) 次全量 stat | `/solutions` **149s** → 加缓存后 18.6s |
| 3 | 同上 | 仍用 `readFileSync` 逐个 `.txt`（`UiFrame_KRS` 一个库 2363 个对象文件） | 冷启动 46s |
| 4 | `data-source.js` | offline 后重探挂在 `get()` 里，用户停在页面上不操作就**永不重探** | 一旦掉离线就永久离线 |

**为什么「加缓存」反而更糟（踩过的坑）**：第一版把 `scanKrs` 加了 30s TTL，
但一次冷扫描本身要 80s —— 缓存「刚填好就过期」，同步路径于是**每个调用方
各重扫一次**，60s 内出 11 次 `>=2s` 尖峰。**TTL 必须远大于单次构建耗时**，
文件树变化要靠显式 `invalidateScanCache()`，不能靠 TTL 收敛。

## 修复要点（可复用规则）

1. **同步路径绝不触发重扫/重新枚举**（铁律）
   ```js
   function scanKrs(baseDir) {
     const hit = _scanCache.get(baseDir);
     if (hit && Date.now() - hit.at < SCAN_TTL_MS) return hit.value;
     warmScanKrs(baseDir).catch(() => { });   // 只踢异步预热
     return hit ? hit.value : [];             // 先给手里的
   }
   ```
   同理进程枚举：`listDaemons()` 恒读缓存，过期只触发 `refreshDaemonList()`
   （`execFile` 异步），模块加载即刷一次、之后 45s 一次。

2. **「看不见」≠「不存在」**：枚举降级时存活判定取保守侧
   ```js
   const daemonRunning = () => daemonPids().length > 0 || enumDegraded();
   // ensureDaemon 在 enumDegraded 时拒绝 spawn
   ```
   误判「没在跑」会重复拉起 daemon，两个进程抢同一交换目录（请求随机认领、
   串包），比漏判严重得多。注意**不要给 `daemonPids()` 造哨兵 pid** ——
   它的返回值会被 `stopDaemon()` 拿去 kill。

3. **扫描不做 stat**：`readdir(withFileTypes)` 已给出名字，size/mtime 只有
   个别接口要；需要时用 `statOne()` 对少量文件按需补。5682 次 stat 是冷启动
   60s 的元凶，去掉后只 readdir。

4. **首屏等待必须有上限**（`Promise.race`），超时降级
   ```js
   const scanned = await Promise.race([ensureKrsScan(), sleep(SOLS_SCAN_WAIT_MS, null)]);
   if (!scanned) return listSolutionsFromStandardDirOnly();   // 零新增 IO
   ```
   降级路径**自己不能再做 IO**（第一版在降级里又 `_walkAsync`，等于没降级）。

5. **降级结果不许进长 TTL 缓存**：否则「空/无归属」被钉住十分钟。
   删除必须放在 `asyncTtlCache` 返回**之后**（它是在 producer 返回后才写缓存的）。

6. **前端必须有独立重探器**（不依赖 `get()` 被调用）
   ```js
   function setMode(m) { ...; if (m === 'offline') startOfflineWatch(); }
   // 每 REPROBE_INTERVAL_MS 探一次，探到即 setMode('live')；UI 侧 onModeChange 重渲
   ```
   探活超时也要放宽到 6s 并带退避重试（`[400, 1200]`）：1-2s 会把「后端在忙」
   误判成「后端没了」。

## 验证配方

```bash
# 双环境都跑（AGENTS.md 强制），且要覆盖「全新解压」这个最冷的状态
node tools/verify_frontend_backend.js 3789
```

判据分两类，**不能混**：
- **硬失败**：连不上 / 非 200 / 载荷 `ok !== true` → 前端真拿不到数据
- **慢**：只记 WARN。前端对数据接口没有超时，慢只是转圈；**只有探活有超时**

核心场景是脚本第二段「重活期间探活」：并发打最重的 `/api/v1/solutions`，
同时按**前端真实逻辑**探活（6s × 重试）。W5.45 全新解压冷启动结果：

```
重活耗时 427ms；期间前端式探活 5 轮，最差单次 12ms，判 OFFLINE 的轮次 0/5
11 项首屏接口全 PASS（health 1ms / kbases 138ms / solutions 1ms / names 1ms）
```

对照修复前：`/solutions` 149s、health 20s 无响应、冷启动首开必 OFFLINE。

## 残留与风险

- 扫描缓存 10 分钟，期间新增/删除的方案文件不会立刻出现在列表里；
  写操作后应调用 `invalidateScanCache()`（目前已导出，尚未在 `ws.commit`
  等路径全部接上）。
- `/api/v1/solutions` 的归属列在冷启动首屏可能为空（走 5s 上限降级），
  刷新一次即齐。`/api/v1/names` 冷启动首屏返回 stale 空表，同理。
- `kbaseFiles` 仍是全树缓存 + 过滤，未改成局部扫描；库数量继续增长时应改。

## 期七十·续：`Promise.race` 的超时上限兜不住 IO 洪水

修完前面四条后，全新解包冷启动仍有 91s（探活 4/5 轮失败）。以为是
「上限设太大」，从 3s 调到 8s 无效；单独 `curl` 却是 0.47s 返回。

**关键认识**：`setTimeout` 的触发同样依赖事件循环。当几万个 IO 完成回调
排在同一队列里时，8s 的定时器会被拖到 90s 才跑——**上限本身也被饿死**。
所以「先发起再 race」这条路在冷启动场景根本不成立。

**正确形态：没就绪就不发起。**

```js
let archives = new Map(), owners = new Map();
if (_asyncCache.has('solArchives') && _asyncCache.has('solOwners')) {
  [archives, owners] = await Promise.all([archiveOwnerMap(), solutionOwnerMap()]);
} else {
  ownerDegraded = true;
  ownerMapsWarm();          // setTimeout(8000) 后台建，错开目录树预热
}
```

配套三条：
- 后台预热要**错开**别的预热批次（目录树 3s、归属图 8s），别三批 IO 叠一起。
- 降级结果不进长 TTL 缓存；删除放在 `asyncTtlCache` 返回**之后**
  （它在 producer 返回后才写缓存，producer 内部 delete 无效）。
- 剩下的小批量 IO 也要并发：306 份源码从逐个 `await` 改成 8 路并发。

最终：全新解压冷启动 `/solutions` **66ms**、重活期间探活最差 **11ms**、
11 项首屏接口全 PASS；后台预热 45s 后归属图补齐（306 条里 254 条带 base），
刷新即见。

## 期七十·再续：缓存键粒度太细 = 自己造 IO 洪水

干掉了进程枚举、全树 stat、归属图、源码读取之后，冷启动仍要 **46s**。
查到最后一处：`listSolutions` 对「标准归档目录 + 每个库目录 + 各自 examples」
分别调 `scanKrs(dir)`，而每个子目录都是**独立的缓存键** → 各自踢一次
`_walkAsync`，几十个并发扫描同时开跑。

**规则**：子目录的条目本来就在全树缓存里，按前缀筛子集即可（顺带落一份
子集缓存），零额外 IO。

```js
if (baseDir !== KRS_DIR && baseDir.startsWith(KRS_DIR + path.sep)) {
  const all = _scanCache.get(KRS_DIR);
  if (all && Date.now() - all.at < SCAN_TTL_MS) {
    const prefix = path.relative(KRS_DIR, baseDir).replace(/\/g, '/') + '/';
    const sub = all.value.filter(f => f.rel.startsWith(prefix))
      .map(f => ({ rel: f.rel.slice(prefix.length), name: f.name, size: f.size, mtime: f.mtime }));
    _scanCache.set(baseDir, { at: Date.now(), value: sub });
    return sub;
  }
  ...
}
```

**最终指标（W5.48，两份全新解压各测一次）**：

```
重活 77ms / 63ms；前端式探活 5 轮最差 8ms / 9ms；OFFLINE 轮次 0/5
11 项首屏接口全 PASS（health 1-3ms、solutions 25ms、names 1ms）
后台预热 50s 后：306 条方案，254 条带归属，293 条带源码
```

**排查这类问题的顺序总结**（从「改代码」到「改数据流」）：
1. 先量分布（探活耗时分位），别信单次成败
2. profile 指认函数，别猜
3. 把「同步 → 异步」
4. 把「重复计算 → 缓存」，但 TTL 必须远大于单次构建耗时
5. 把「首屏要算的」挪到后台预热，且**没就绪就不发起**（race 兜不住）
6. 检查缓存键粒度，避免细粒度键各自预热
7. 最后才考虑降级（会牺牲功能）

## 期七十一：全部方案视图——连接关系与布局的四个「代码看着对、结果全错」

入口：解决方案页右上一个「视图」按钮 → `#sol-ov` 覆盖层 → `GET /api/v1/solutions/graphs`
→ `solution-overview.js:buildScene()` 分层 → canvas 世界坐标绘制。

### 症状

- 打开视图经常是 **153 个空框、0 条边**；刷新几次偶尔正常。
- 正常时也能看出：子方案被排到父方案下方很远（中间隔两三行），
  连线在半路"断掉"（其实是被中间那行的方案框盖住了）。
- 控制台无报错，接口 HTTP 200。

### 定位手法（顺序别跳）

1. **先看接口原始 JSON，不要先看图**。`curl -s /api/v1/solutions/graphs | node -e ...`
   打印 `items.length / edges.length / items.filter(i=>!i.g).length`。
   `g:null` 说明是**没数据**，`g` 齐而边为 0 才是**算错**——两者修法完全不同。
2. **把布局当纯函数测**。`solution-overview.js` 只依赖 `window`，Node 里可直接跑：

   ```js
   global.window = {};
   eval(fs.readFileSync('web/js/solution-overview.js', 'utf8'));
   const sc = window.SolutionOverview._buildScene(data);
   ```

   然后用它算指标（这比截图可靠得多，也能量化回归）：
   - 每行成员数 / 行宽 / 最大 `boxH`
   - 同层框重叠：`s[i].x - s[i-1].x < (w1+w2)/2`
   - **垂直段穿框**：对每条 `kind==='down'` 的段，取其 `x1`，看它是否落在
     中间各行的任一框的 `[x-w/2, x+w/2]` 内
   - **层级违规**：`byStem.get(e.from).row > byStem.get(e.to).row`
   - **交叉数**：同一 gap 内两条段 `(x1a-x1b)*(x2a-x2b) < 0`
3. **父子对照表**：打印每个方案的 `[行号, 全部父方案及其行号]`。
   只要出现「5 个父都在第 1 行、子在第 4 行」，就是分层错了，不用再猜。
4. 需要看图时，headless Chrome 截图对**深色画布**几乎不可判读
   （PNG 有内容、缩略图看着全黑）；用像素统计（`getImageData` 数非背景像素）
   或字符图代替"肉眼验收"。

### 根因

1. **源码拿不到 ⇒ 整张图没有关系**。关系是从 `.lan`（节点/占位）和 `.pi`
   （投递键）里解析出来的，而 `listSolutions` 的 `source` 来自**后台预热缓存**
   （启动 8s 后才开始读）；视图在这个窗口内打开就全是 `null`。
   更糟：`asyncTtlCache('solutionGraphs')` 把它缓存 10 分钟，预热完成后也不自愈。
   **只补 `.lan` 会丢掉全部 `rel='post'`（实测 25 条）**——`.pi` 才是投递键的来源。
2. **孤儿带把层级和父子关系拆开了**。旧算法只给「图1 为空」的方案定层，
   「图1 非空但没有父边」的一律丢进底部带再按**带内**的边分深度。
   153 个方案里 92 个落在这条带里 → `CalcResultForm` 的 5 个父都在第 1 行，
   它自己却在第 4 行。
3. **长边穿框**。跨 3 行的边，垂直段直接穿过中间两行的方案框（实测 48 处），
   而绘制顺序是「先边后框」⇒ 线段被框挡住，看上去是断的。
4. **重心法排序是空转**。`tiers[t].sort(avg)` 里 `avg` 读 `byStem.get(p).x`，
   但 `x` 要到第 ⑤ 步定位才赋值 ⇒ 全是 `undefined` ⇒ 全部返回 0 ⇒
   排序退化成 `localeCompare`（字母序），父子根本不落在一起。
5. **断头边被前端吞掉**。服务端刻意保留「投递键指向不存在的方案」
   （`check.ok=false`，注释写明"不能静默丢弃"），前端 `if (!byStem.has(e.to)) continue`
   把它扔了——用户看不到这条真实的声明错误。

### 修复要点（可复用规则）

- **图布局写成纯函数** `buildScene(data) → {items, cells, segs, ...}`，
  坐标/通道只在里面算，渲染回调只负责画。否则任何布局问题都只能靠眼睛。
- **分层按边做，不按语义条件做**：
  1) Tarjan 求强连通分量（`UiFrameA↔UiFrameB` 这类互指对合成一个分量，
     否则环上松弛不收敛）；
  2) 分量层 = `max(父分量层)+1`，迭代到不动点（分量图是 DAG，必收敛）；
  3) 这样**每条边要么同层（分量内互指）、要么正好下一层**。
- **跨层边一律插哑节点**：在每一中间层放一个 16px 窄槽（`dummy:true`），
  把长边拆成逐层短段。逐层段只会走"行间隙 + 窄槽"，**穿框数必然为 0**。
- **层内排序用邻居序号，不用坐标**（重心法：down-sweep 取前驱序号均值，
  up-sweep 取后继序号均值，各 3~4 轮）；每轮排序后立即重建 `idxOf`。
- **孤岛单独成带**：完全没有边的方案不参与分层（否则 100 个独立方案
  会摊成几十层/一条超宽行），放底部网格带 + 虚线分界 + 数量标注。
- **缺失目标的边要画出来**：短红虚线 + ⚠ + 目标名，别 `continue`。
- **残缺结果不要进长 TTL 缓存**：`degraded` 结果在 `asyncTtlCache` 返回后
  `_asyncCache.delete(key)`（缓存是在 producer 返回后才写入的，删早了没用）。

### 验证配方

```bash
# 1) 冷启动首个请求就有关系（改前 153/0，改后 153/48）
curl -s --noproxy '*' -o /tmp/g.json -w '%{http_code} %{time_total}s\n' \
  http://127.0.0.1:3789/api/v1/solutions/graphs
node -e "const d=require('/tmp/g.json').data;console.log(d.degraded,d.items.length,d.edges.length,d.items.filter(i=>!i.g).length)"
```

```js
// 2) 布局量化（Node 里跑，见"定位手法 2"）
//    期望：overlaps=0  through=0  layerViolations=0  crossings=0
```

实测（W5.50，开发环境与包内 webapp 各一次，JS md5 相同）：

```
items 153 · edges 48（post 25 / placeholder 23）· stubs 4 · g=null 0
scene 7311x4712 · coreH 2208 · rows 26/16/8/4 + 孤岛带 24/27/26/23
overlaps 0 · 垂直段穿框 0 · 层级违规 0 · 交叉 0 · 未连接 100
```

改前同一条路径：`153 方案 / 0 边 / 153 个 g:null`，孤儿带 92 个，
垂直段穿框 48 处。

### 残留与风险

- 单方案「问答流图」抽屉仍取 `listSolutions().source`：页面加载后 8~14s 内
  打开还是空（已让预热完成时失效一次 `solutions` 缓存，刷新即好）。
- `solutionGraphs` 缓存 10 分钟：改完某个 `.lan` 后视图不会立刻变，
  需等 TTL 或重启后端（`QA_NO_CACHE=1` 可在开发时关掉）。
- 依赖图最宽层 26 个框（≈6000px），初始 fit ≈0.21，低于 `LOD_DETAIL(0.42)`
  ⇒ 一进来是缩略图，读文字要放大；这是密度问题，不是 bug。
- 分层只看「有没有边」：语义上「图1 为空」的方案如果被谁投递了，
  现在会跟着边落到下层（旧算法硬放顶层）。改动方向是"跟关系走"，已确认。

## 期七十五：数据接口没有超时，「后端活着但答不出」就永久转圈（2026-11-21）

### 症状

用户报「无法从后端获取服务」，但 `verify-conn` 是 PASS、`/api/v1/health` 3ms。
页面一直转圈，徽标还是 **LIVE**，刷新也不恢复。

### 定位手法

1. **先分清「后端挂了」与「后端答不出」**：`GET /` 静态页 55ms、`/api/v1/*`
   全部 200 —— 事件循环没被堵死，问题不在后端。
2. **再分清「慢」与「挂」**：用 node 直接打接口（绕开浏览器），把
   `timeout` 设成 45s，逐个量。全都在 1s 内 → 后端没问题，问题在**页面侧的状态机**。
3. **检查请求有没有上限**：`data-source.js` 里 `probe()` 有 6s AbortController，
   而 `apiGet()` 的 `fetch` **一个超时都没有**。这是关键差异：
   探活会失败 → 会降级；数据请求不会失败 → 永远挂着。
4. **看挂住之后谁能救**：`get()` 的降级只写在 `catch` 里。fetch 不 reject，
   `catch` 永不执行 → 不降级、不重试、`mode` 永远停在 live。

### 根因

「降级」的触发条件是 `fetch` reject，而 `fetch` 只有在连接失败时才 reject；
服务端**接受连接但不回包**（事件循环被占 / daemon 卡住 / 内核初始化 /
反向代理挂起）时，`fetch` 会一直 pending。于是：
探活正常（它有自己的超时）→ 徽标 LIVE；数据请求永久 pending → 页面空白。
这比「整体挂掉」更难查，因为所有探针都说健康。

### 修复

`apiGet` 用 `AbortController` 加 90s 上限（要**远大于**最慢的合法路径，
否则把「慢」误判成「断」，反而把可用数据换成快照）。超时按**网络层失败**
处理（不带 `apiError`），交给既有 `get()` 降级到离线快照 + 3s 独立重探。

第二个洞：`r.json().catch(() => ({ok:false,error:'bad json'}))` 会把
**读体阶段的 AbortError** 吞成业务错误 → 标 `apiError` → 不降级。
必须让 `AbortError` 原样上抛。

### 验证手法（可直接复用）

把常量改小，用本地「永不响应 / 半截响应」的服务跑**真实的** `data-source.js`
（`new Function(src + '; return DataSource;')`，注入 `location` 和带 base 的
`fetch`），断言三件事：

| 场景 | 期望 |
| --- | --- |
| 接口永不响应 | 1.2s 内抛错 + `mode==='offline'` |
| 500 + `ok:false` | `err.apiError===true` + `mode==='live'`（业务错误不降级） |
| 头已回、体卡住 | 1.2s 内抛错 + `mode==='offline'` |

实测：1214ms / 保持 live / 1216ms 全 PASS。改前第一、三种场景会永久挂住。

### 稳定性基准（改后实测，可作为回归线）

```
冷启动（stop-all → start-all → 立刻 250ms 节奏探活 60s）
  health n=132 失败=0 中位=3ms p90=27ms p99=50ms 最大=81ms
  首次 kernelAlive=true @61ms   （旧脚本要等端口文件 + 不确定）
稳态 60s（1s 节奏）    health n=55 中位=3ms 最大=116ms；status 全部 kernelAlive
数据接口压测 12 轮×8 接口  全部 200，最慢 /api/v1/kbases 中位 333ms
```

### 教训

1. **探活有超时不代表请求有超时**：只给 `/health` 加超时，等于只保护了徽标，
   没保护数据。凡是「降级」逻辑，必须确保它的触发条件（请求失败）真的会发生。
2. **「慢」和「挂」要用同一把尺子量**：能用 `timeout` 一个参数区分，
   否则会把超时当成故障去修错地方。
3. **降级路径要比故障本身可靠**：读体阶段的 abort 被 `.catch` 吞掉这种细节，
   会让降级在最需要它的时候失效。

## 问答流图渲染口径（强制，2026-11-21 起）

前端"全部解决方案视图 / 问答流图"只允许表现**经匹配启发性节点达成的替换关系**，
且必须画成**上层 → 下层**：

- 数据侧：`/api/v1/solutions/graphs` 的 `edges[].rel` 有四种：
  `placeholder`（父方案图2 里 label==子方案名的启发占位节点 → 构建期匹配替换）、
  `post`（`CalcPostKeyedTask` 一类投递，`.pi` 绑定的字面量==子方案名）、
  `branch`（`.pi` 的 `Op<符号>KeyS` 分支候选集）、`task`（任务字典键投递）。
  **视图画 `placeholder` + `branch`**（2026-11-22 用户放开分支：候选方案图1 的
  启发性节点与父方案待消费的占位节点同构，如 `RealCalcToInt*` 的图1 全是同一个
  `RealCalc`，所以候选必须被父方案指向）；`post` / `task` 与断头边仍然不画。
  分支边用琥珀色 + 符号（`+ - * / %`）标注，统计里单列「N 条分支候选」。
- 渲染侧：`js/solution-overview.js` 在边分类处过滤；分层为"分量折叠 + 层号松弛"，
  强制 `layer(from) < layer(to)`，同层/反层关系直接不进入布局。
- 统计侧：`js/app.js` 的"N 条替换关系 · 已隐藏 M 条投递/分支"必须与画面同口径。
- 实测口径：42 条替换关系 + 5 条分支候选（166 方案）、0 条违反方向；放开分支后
  顶层 = 7 个且全部是源头（候选入口归零），链为
  `CalcComputeSource → CalcCompute → RealCalc(问题键海报)`、
  `RealCalcToInt* → CalcInt* → CalcResultForm`、`UiAppRunSource → UiAppRun → …`。
- **生产-消费不变式（2026-11-21 追加）**：任何方案都是"移除图1 前置节点
  （消费）+ 增加图2 后置节点（生产）"。因此**顶层（无入边）必须同时图1 为空**
  —— 那是"源头方案"，抛最开始那个启发性问题；顶层图1 非空 = 断链，必须补
  `<Stem>Source`（图1 空、图2 单节点 = 目标方案图1 的逐字复制）。
  数据侧 `items[]` 已带 `consumes / produces / isSource / isPoster`：
  `solution-overview.js` 依此标「◉ 源头」「◇ 候选入口」「◇ 问题键海报」，
  `app.js` 统计显示「顶层 X/Y 为源头 · N 个候选入口 · M 个问题键海报」。
  海报方案（`RealCalc` 这种图1 空、图2 只声明内建算子的）**允许被指向**，
  不得按"源头不该被指向"判错。细节与验证配方见
  `solution-script-writing` 期七十二。
- **前置/后置分界横线（2026-11-22 追加）**：`.lan` 图1 = 前置问答流图（本方案
  移除的父问题节点）、图2 = 后置问答流图（本方案新增的子任务链），两段在画布上
  纵向堆叠、极易读成一条连续链，因此必须在两者之间画一条**虚线横线**并标
  「前置 ↑ / 后置 ↓」：
  - 全部解决方案视图：`solution-overview.js` 的 `paintInner`（在 clip 区域、
    画边之前），缩略图 `makeThumb` 复用同函数，自动带上；
  - 单方案问答流图：`flow-draw.js` 的 `render`，**仅 `dir!=='tb'` 时画**
    ——`tb` 是系统调试的多链带，没有前置/后置语义，不能画；
  - 判据：**有后置段就画**。前置段存在 → 线在两段之间、标「前置 ↑ / 后置 ↓」；
    前置段为空（`<Stem>Source` 源头方案、`RealCalc` 海报方案）→ 线画在后置段
    顶部之上（绿色虚线）、标「前置问答流图为空」——不要因为"没有前置"就不画，
    否则读者无法区分"前置为空"和"渲染漏了"。
  - 实测（166 方案真实数据）：129 个画两段分界、37 个标"前置为空"、次序异常 0。
- 新增任何流图入口（插件面板、工作区标签页、导出图）都要先遵守本节再谈样式。
- **投递线的渲染路径已删除（2026-11-22）**：`paintSeg` 里不再有 `isPost`/`isTask`
  配色分支，也不再画断头短杆（stub）；`scene` 不构建 `stubSegs`。视图只剩
  占位替换（蓝实线）与分支候选（琥珀虚线 + 符号）两种线。
- **高亮口径（2026-11-22 修订）**：焦点是**顶层**（无入边）→ 向下整棵子树
  （叶子必然在内）；焦点是**中间层** → 只一圈直连（焦点 + 直接父 + 直接子 +
  直连边），不得向下 BFS 扩散。实证：`SubAgentDispatchTask` 旧口径会连带点亮
  `SubAgentEnroll`/`SubAgentKick`（经兄弟 `SubAgentBootstrap` 的后代），
  收敛后为 3 框/2 边。真实数据里 42 个中间层焦点有 8 个受此影响。
- **打包坑（2026-11-22）**：`tools/package-service.ps1` 会先 `rmdir /s /q` 旧包目录，
  若上一轮从 `dist/Q_A_Service_*/scripts/start-all.ps1` 起过实例（含
  `webapp/app/data/sandbox/{dbg,script}` 的沙盒 daemon），`Service_Base.exe`/`*.dll`
  被占用 → 打包报一串"拒绝访问/系统找不到指定的文件"。**先跑该包的 `stop-all.ps1`
  确认 `Get-Process Service_Base` 为空再打包**；注意 dist 的 stop-all 向上探测到的是
  **仓库根**，会把开发树的实例一起停掉。

## 方案归属：为什么"归属"会飘，以及怎么把它钉死（2026-11-22）

### 症状

前端「解决方案」列表里的**归属知识库**不稳定：同一份方案，刷新前在
`ImGuiCore_KRS`，刷新后在 `UiFrame_KRS`；冷启动那几十秒整列显示"未登记归属"，
过一会儿又都有了；同名方案在两个库里各出现一次。

### 定位手法

1. 拉 `/api/v1/solutions` 三次（间隔 > 缓存 TTL），逐文件比对 `base.baseId`
   —— 差异恒为 0 才叫稳；
2. 直接看归属表：`solutionOwnerMap` / `archiveOwnerMap` 的键是 stem，
   在 `unitObjects` 缓存（60s）与 `solOwners`（10min）之上；
3. 审阅接口 `GET /api/v1/solutions/owners`（本轮新增）：给每个 stem 的
   **全部命中**（哪个库、archive 还是 descriptor、SI）、裁决结果、跨库冲突、
   无归属清单与"指向已删脚本"的孤儿归属。

### 根因（四条，都是"顺序决定结果"）

| # | 根因 | 表现 |
|---|---|---|
| 1 | 描述单元（0x0C）与档案对象（0x27+ShowStream）**两套扫描各自先到先得** | 权威的档案被描述单元盖住 |
| 2 | 命中顺序取决于 `buildKnowledgeBases()` 的排序（按 unitCount 降序） | 库文件数一变，归属就变 |
| 3 | `KRS/Data` 被当成独立知识库 | `krs-base` 与 `data-krs-base` 同名双份，归属在两个同号库间摇摆 |
| 4 | 0x0C / ShowStream 槽在别的对象里也放正文 | 书名、问题描述被当成方案名，污染归属表 |

### 修复

- **一次遍历 → 一张表 → 固定裁决**：
  `solutionOwnerHits()` 收集全部命中；`solutionOwnerTable()` 按
  `archive > descriptor` → **库角色优先级** → 目录名字典序 选一个。
  结果与扫描顺序无关，重复请求恒等。
- **库角色优先级**（`OWNER_LIB_RANK`）解决历史重复归档：
  `UiFrame_KRS`(10) > `ImGuiCore_KRS`(20) > `Monitor_KRS`(45) ——
  `UiPage*`/`UiAppRun` 归页面库、`CounterWindow/FormInput/ListPanel` 归控件库；
  `Calc_KRS`(10) > `Calc_Service_KRS`(40)；`Assist_KRS` > `Workshop_KRS`。
- `buildKnowledgeBases()` 跳过 `Data` 及其子目录（数据根不是知识库）。
- `looksLikeSolutionName()`：无空白、长度 ≤96、主体只含字母数字下划线连字符
  中文与点 —— 剔除混进槽里的正文，孤儿归属 19 → 7。
- 归属表建好后**立刻**让 `solutions` 缓存失效；每项带
  `ownerState: 'pending' | 'ok'`，前端把"归属加载中…"与"未登记归属"分开；
  跨库登记带 `⚠N` 角标（title 列出库名与来源）。
- `cases/` 下的用例脚本单独成组「用例脚本（未入库）」，不混进未登记。

### 归档补齐（数据侧）

`ws.sol.archive` 只给 `kbFolder`+`kbOffset` 时，内核会尝试用 folder basename
反查库登记 SI，**常得 0** → 归档对象落在 ISID 末端之外、读回 0 条序偶 →
`archive_unreachable`。**必须显式给 `context` 与 `entry`**：

```bash
python tools/svc.py ws.sol.archive '{
  "lan":"...\KRS\Data\KRS_Solution\<Stem>.lan",
  "pi":"...\KRS\Data\KRS_Solution\<Stem>.pi",
  "name":"<Stem>", "context":48, "entry":66139,
  "kbFolder":"..\\..\\KRS\\Calc_KRS", "kbOffset":917504 }'
```

- `context`/`entry` 从 `kbase.list` 取（`context` 是库语境号，`entry` 是登记 SI）；
- `kbOffset` 用目标库现有对象的 `SI & 0xFFFF0000` 推断；
- 验算：`ws.sol.list {context}` 里能列到新方案，且 `archiveSI` 落在段内。

实测段基：Calc_KRS 0xE0000 / Bootstrap_KRS 0x20000 / Service_KRS 0x80000 /
Assist_KRS 0xB0000 / ImGuiCore_KRS 0x350000 / SubAgent_KRS 0x3A0000 /
Monitor_KRS 0x3B0000 / UiFrame_KRS 0x3C0000 / UiRender_KRS 0x3D0000。

**槽位上限**：自动选槽只在 `offset+40 .. offset+1023`。`ImGuiCore_KRS` 已用
1088 个对象，**没有空槽**（连显式 `archiveSI` 也报 `archive_si_unavailable`），
此时只能换到语义相邻的库（如 `Monitor_KRS`，该库里本来就有这批方案）。

**连续归档会把 daemon 拖死**：本轮连做 ~19 次 archive 后 `service.ping` 超时、
`requests/` 积压（op 处理器内卡住）。**分批 + 中途 ping**，卡了就 `stop-all` →
`start-all` 重启再继续（重启后同一命令立刻成功）。

### 验证

```
GET /api/v1/solutions/owners
→ total 166 / owned 162 / missing 4（全是 cases 用例）/ conflicts 14 /
  orphanOwners 7（历史遗留：库里有登记、脚本已删）
连续三次 GET /api/v1/solutions → 归属差异 0
打包侧（W5.63 重打包）同一份口径：166 / 162 / 4 / 14 / 7
```

### 清理重复归档（2026-11-22 续）

审阅把头两件事做完后，剩下的清理要非常小心：

**不要用 `tools/krs_lib_dedup.py` 清归档**。它靠"文件里最长的可打印 ASCII 段"
猜方案名，伴随数据对象里也可能含方案名字节 → 把**唯一一份根**当成"同名旧版本"
移走。实测在 `Calc_KRS` 上把 `RealCalc`（917792）当成旧版本删掉，整库方案
从 24 掉到 9。回滚方式：把备份目录整个拷回 + 重启内核。

用 `tools/sol_owner_prune.py`（本轮新增），判据是**对象槽**：

```python
# 归档根 = 同时含 SolutionInformationManager(低字 0x27) 与 ShowStream(低字 4)
# 名字取 ShowStream 质料；单对象文件首元素是"对数"，pairs 从 es[1] 起。
python -X utf8 tools/sol_owner_prune.py ls    Calc_KRS
python -X utf8 tools/sol_owner_prune.py dup   ImGuiCore_KRS --apply     # 同库旧版本
python -X utf8 tools/sol_owner_prune.py drop  Monitor_KRS --names UiPageDashboard --apply
```

- 只移动散文件 `.txt` 到 `%TEMP%/krs_prune_trash`（可回滚）；`merged.txt` 里的
  记录不动；
- **清理前后都要复核 `ws.sol.list {context}` 的方案名单**，少一个就整库回滚；
- 本轮实测可清：ImGuiCore_KRS 37、Monitor_KRS 7、Calc_KRS 4、UiFrame_KRS 20
  （更早）、跨库散副本 7，共 75 个；清完各库方案数不变（24/63/48/7）。

**清理边界（重要）**：审阅里剩下的冲突副本分两类，`inMerged` 标记区分：

| 类型 | 能否清理 | 原因 |
|---|---|---|
| 散文件副本 | 可（工具移走） | 只是副本，删了不影响库 |
| **合并存储副本**（`inMerged: true`） | **不建议** | 要改库的 `merged.txt`，重建风险高；裁决层已忽略 |
| 服务侧库副本（`Calc_Service_KRS` 等） | **不建议** | 服务运行期可能按该库加载，删了可能断运行链 |
| 孤儿归属（库里有登记、脚本已删） | 不建议 | 要改对象内容里的 0x0C 质料，收益为零（前端不显示） |

实测收口：166 方案 / 有归属 162 / 用例 4 / 冲突 13（合并存储 6 + 散文件 7）/
孤儿 7；连续三次请求归属差异 0；双环境（W5.63）口径一致。

## 真实循环、自指环与断联审阅（2026-11-22 第三轮）

### 一、真实循环不再折叠：回边摘出 → DAG 分层 → 外圈走线

**症状**：自举 `BootstrapInspireLoop ↔ BootstrapInspireBuild`、UI 家族
`UiFrameA ↔ UiFrameB` 这类真实循环，此前被 SCC 折叠成一层，随后
`if (lb <= la) continue` 把环上的边**整条丢掉**——图上循环消失，看起来断联。

**改法**（`solution-overview.js`）：

1. `findBackEdges()`：DFS 三色法把"指向栈中祖先"的边摘成回边集合；
2. 其余边构成 DAG，做**节点级最长路径分层**（不再按 SCC 折叠）——
   不强制哪个节点在顶层，环内节点照常分布在各层；
3. 回边走 ⑩ 的外圈路径：
   ```
   底部方案框底缘出 → 下方通道 → 侧向(左右取近) → 上到顶部行之上
   → 回横 → 顶部方案框顶缘向下指入
   ```
   固定 4 个圆角拐点（`pcbPath`，r=10），满足"底出顶入 + 最小拐点"；
4. `sceneW` 要把外圈算进去（`p.x + 140`），否则 fit 之后绕行被裁。

实测：7 条回边（自举 1 + UI 6），DAG 层异常 0。

### 二、自指（自我投递）画环

- adapter 输出 `rel='self'` 边（`from === to`）；原来过滤里
  `if (e.from === e.to) continue` 直接丢弃，现在保留并进 `selfEdges`；
- 视图在框右侧画小环：**右缘出 → 外 → 上 → 回框顶**，4 个圆角拐点，标「↺ 自指」；
- 实测 9 个自指方案（AssistRegister、UiFramePage、UiGateTick*、UiLoop*、
  WorkshopDebug*）；自指边不参与 DAG 分层（避免自己把自己顶上去）。

### 三、断联审阅：三类，只有前两类是真断联

诊断脚本口径：图1 节点名 → (a) 是否有同名方案，(b) 是否有方案在图2 里产出它，
(c) 是否被某个 `.pi` 的 `InspireNext*KeyS` 声明指向。

| 类 | 现象 | 处理 |
|---|---|---|
| **A 命名错误** | 图1 引用了**不存在的方案名**（Filter* 写 `FilterSelect`、SyllogismStage1 写 `SyllogismCheck1`、MonitorRound 写 `MonitorSample`） | 改图1 为自身名，或让真实投递者声明指向它 |
| **B 投递未显式化** | 运行期靠 `CalcPostKeyedTask`/`BootstrapPostInspireQuestion` 推进，脚本里没有关系（19 条 post 边） | 在 `.pi` 加 `InspireNextNKeyS String <目标方案>`（无节点引用，运行零影响） |
| **C 合法外部入口** | 图1 是自身入口模板，由服务/字典/演示脚本触发（Math 18 条按名挂接、Calc 服务的 CalculatorStart、UI 演示、Syllogism 算法） | **不改**：它们本来就是源头，只是"图1 非空" |

实测：断联 66 → 48，其中 A 类清零，剩余 48 全是 C 类。
关系覆盖从 70 个方案 / 68 条边提升到 **90 个方案 / 91 条边**
（自环 9、回边 7、DAG 75），从根不可达的方案 **0**。

### 验证配方

```bash
# 回边/分层/连通性：复刻前端 findBackEdges + 最长路径分层
node <脚本> graphs.json
# → 边 91（自环 9 / 回边 7 / DAG 75）、DAG 层异常 0、从根不可达 0

# 断联：
node <诊断脚本> graphs.json
# → [A] 0；[B] 48（全部为外部入口）
```

双环境（W5.63 重打包）：`{self 9, inspire 35, placeholder 42, branch 5, post 19}`
两侧一致，方案/边/回边/不可达计数完全相同。

## 标题栏挤压与自指双环（2026-11-22 第四轮）

### 一、"全部解决方案 · 视图演示"标题栏吃掉画布

**症状**：打开全部方案视图，标题栏高得离谱，画布被压掉几十像素。

**根因**：`.sol-ov-head` 里统计 pill 是一长串文本（方案数 · 替换 · 分支 ·
启发声明 · 顶层 · 海报 · 隐藏 …），它是 flex item、默认 `white-space: normal`
——窄容器下换行成 2~3 行，把 head 撑高（`flex-shrink:0` 的标题与图例也跟着占位）。

**改法**（`css/style.css`）：

```css
.sol-ov-head { min-height: 34px; flex-wrap: nowrap; }
.sol-ov-head b { flex: 0 0 auto; white-space: nowrap; }
.sol-ov-head .pill { flex: 1 1 auto; min-width: 0;
  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; text-align: right; }
.sol-ov-head .ws-btn { flex: 0 0 auto; }
```

配套：`app.js` 里 `stat.title = stat.textContent`（省略后仍可悬停看全）；
图例删掉**已不渲染**的「任务投递 / 任务键投递」，补「启发声明 / 自指·占位 /
自指·投递 / 回路」，gap 18→14、padding 收紧。

### 二、自指画了两个环 = 历史残留

**症状**：9 个自指方案每个框上有**两个**回环。

**根因**：`paintBox` 里还留着早期"框上方绕小回路"的 `it.selfRef` 绘制块
（含 `selfRefCheck` 失配红虚线），与新的 `selfSegs`（框右侧环）叠加。

**改法**：删除 `paintBox` 里整个 `if (it.selfRef) { … }` 块，统一由 `selfSegs`
画一个环；失配仍靠 `edge.check.ok === false` → 环变红。改完 `grep selfRef
web/js/` 应为 0 命中（只剩服务端数据字段）。

### 三、自指按来源配色（UiGateTick2 / UiLoopOnce / UiLoopTest）

**判据**（`kernel-adapter`）：

| 来源 | 判定 | 例子 | 环色 |
|---|---|---|---|
| `post` | 投递算子的键绑定 == 自身（`BootstrapPostIf` / `BootstrapPostInspireQuestion` 的 `SelfKey`/`Tick2Self`） | UiFramePage、UiGateTick、UiGateTick2、UiLoopOnce、UiLoopTest | 青绿（与任务投递同色） |
| `placeholder` | 图2 节点与自身图1 的启发占位**逐字相同**（签名命中） | AssistRegister、AssistUnregister、WorkshopDebugDemo/Solo | 蓝（与占位替换同色） |

实现：`it.selfVia`（先 post 后 placeholder，不覆盖）→ `rel='self'` 边带
`via` → 前端自指环按 `sg.edge.via` 取色，标注「↺ 自指·投递」/「↺ 自指·占位」。
实测 9 条：post 5、placeholder 4（双环境一致）。

> **已废止（同日更晚的「投递清零」轮次）**：自指不再按 `via` 配色。原因：
> 9 条自指全部迁成占位后 `via` 恒为 `placeholder`，"按来源配色"就成了死代码；
> 更关键的是**只要残留一条 `rel='inspire'` 的自指，环立刻变青绿**——与"用占位
> 替换代替投递"的口径冲突（用户实测 `UiFramePage` 见到绿环）。现行口径：
> `kind==='self'` **恒占位蓝**，颜色不跟随 `rel`/`via`，`via` 只留作诊断字段。
> 详见下文「第五轮」。**教训：配色规则一旦依赖"数据当前恰好是什么"，就会在
> 数据迁移后变成第二个 bug 源**——凡是"某类形状只有一种合法来源"，颜色就写死。

## 从「全部解决方案视图」倒推方案改进（2026-11-22 第五~七轮收口）

### 方法论：视图形状只是关系的副产品

前端不创造关系，它只把 `edges[].rel` 画出来。所以"视图里某个形状不对"
恒等于"数据层的某类关系要么缺、要么重"。**排查顺序永远是：
形状 → 关系来源（adapter 的哪条判定）→ 脚本/数据**，不要先去改渲染。

本轮（方案从"自举投递"整体迁到"启发占位"）在视图上暴露的问题，按这个顺序
五处收口，全部改动都在 `.lan/.pi` + `kernel-adapter`，`solution-overview` 只动了
两处配色/标注：

| 视图形状 | 真实来源 | 改法 | 落点 |
|---|---|---|---|
| 方案是孤岛（无入/出边） | 关系只存在于运行期投递（`post`/`task`）里 | 把投递节点整行换成目标方案图1 的占位签名 | `.lan` 图2 |
| 同向"蓝 + 绿"两根线 | 占位节点 + `.pi` 残留的 `InspireNext*KeyS` 指向同一目标 | adapter 按 `(from,to)` 丢掉与占位同向的 `inspire` | `kernel-adapter` |
| 自指环是青绿 | 自指来自投递键；或残留 `inspire` 自指 | 投递改占位 + **自指恒占位蓝**（不看 rel） | `.lan` + `solution-overview` |
| 抛出问题"无人接"（断口） | 图2 的 label 不是方案名（`BootstrapInspireTask` 这类语义签名），普通占位匹配接不住 | 补消费者方案 + 按签名连边 | `.lan` + adapter |
| 条件分派完全没有线 | 条件投递归 `post`，被视图白名单排除 | 条件算子按 `placeholder` + `cond:true` 建模 | adapter |
| 循环方案越跑越慢、节点堆积 | 占位排在图2 收尾链之后，前置深陷循环 | 图内把「占位 ∥ 收尾」拆成并行分支 | `.lan`（见 `solution-script-writing` 期七十五） |

### 数据层四条判定（要改就一起改，漏一条就会出现"双线/绿环"）

1. **占位**：图2 节点 label 命中方案名 → `rel='placeholder'`；签名（label/参数名/
   输出名）与子方案图1 **逐字相同**才 `ok`，否则前端标红、构建期也对不上。
2. **条件占位**：`CalcPostKeyedIf` / `BootstrapPostIf` 的键绑定若是**方案名**，
   语义是"Bool 成立才把这个方案作为占位抛出"——与占位同构，只多一个守卫。
   归成 `post` 就会被视图排除（用户看到的"条件分派没有线"就是这么来的）。
3. **启发声明**：`.pi` 的 `InspireNext*KeyS` → `rel='inspire'`；
   **与占位边同向重复的全部丢弃**。留下的只应是占位替代不了的两类：
   自举阶段推进（12 条）+ `FilterSelectPost`（4 条，目标图1 是问题键不是方案名）。
4. **签名消费者**：图2 出现非方案名的语义签名（`BootstrapInspireTask`）时，
   显式两段扫描连边：生产者 = 图2 含该签名，消费者 = 图1 以它为入口。

### 前端两条硬约束

- 自指颜色**不跟随** `rel`/`via`，`kind==='self'` 恒占位蓝；
- 条件占位线加「⧖」；图例只列**真会渲染**的类型——"图例里有、画面上永远没有"
  会让人以为渲染坏了（本轮就删掉了「自指·投递」与「任务投递」两项）。

### 回归口径（每次改完必跑，比肉眼看图可靠）

```bash
# ① 关系分布：改前改后总量要对得上（并行化类改动尤其重要——它不该改变关系）
curl -s localhost:3790/api/v1/solutions/graphs > "$TEMP/g.json"
node -e 'const g=require(process.env.TEMP+"/g.json");
  const c={};for(const e of g.edges)c[e.rel]=(c[e.rel]||0)+1;
  console.log(g.items.length,c)'
# 期望：items 167（含新增的 InspireTaskConsumer）
#       {placeholder 76, self 9, inspire 16, branch 5, task 4}，post 必须为 0
#       inspire 16 = 自举阶段推进 12（8 个 BootstrapInspire* 出边）+ FilterSelectPost 4

# ② 单方案出边：确认"只剩一种关系"（本轮用户反复看到的都是"多一根线"）
node -e '...g.edges.filter(e=>e.from==="UiLoopSelf")...'
# 期望：仅 placeholder → UiLoopSelf2；无 inspire 同向边

# ③ 自指来源：9 条必须全是 placeholder（出现 post/inspire 自指即回归）
# ④ 包内一致：md5 比对源码与 dist 包内的 solution-overview.js / kernel-adapter.js
```

### 迁移类改动的三段生效（必须分清，否则会误判"改了没用"）

| 段 | 触发 | 谁能看到 |
|---|---|---|
| 源码 `.lan/.pi` | 保存即生效 | 视图/审阅（adapter 直读源码） |
| **归档**（`ws.sol.archive`） | 需要显式执行 | 运行期（内核从库档案实例化） |
| 打包（`tools/package-service.ps1`） | 需要重新打包 | 交付包 |

**最容易踩的坑**：脚本改完、视图已经正确，就以为运行期也变了——实际内核仍在
用旧档案。反过来，**只归档不打包**则包内还是旧脚本。本轮 16 个循环方案就是
"先源码 → 编译 16/16 → 归档 `UiFrame_KRS`(ctx61/entry66195/offset 0x3C0000) →
重打包 → 双环境核对关系分布"四步走完才算完成。归档配方与槽位/超时坑见上文
「归档补齐（数据侧）」。

## 知识库依赖图：两类判定分色 + 多条件间隔双色（2026-11-22 第八轮）

> **第十一轮已修订本节三处口径**（见文末「登记依赖移除 / 节点统一绿色」）：
> ① `registered` 整类移除，不再有"仅登记"边；② 库节点不再按依赖类型描边，
> 统一绿色系；③ 多条件边的 dash 改为 `9 9`、相位差 `9`，并新增 `data-both`。

### 症状

依赖视图（知识库侧栏「视图」按钮）只有一种灰线——它画的是登记项 `DependOrder`
（`kbase.list` 的 `depends`），看不出"为什么"依赖；而依赖判定早在期四十六就按
**两类条件**落位（每库 `ConnInfo` 的 `66170` 意向性 / `66171` 脚本语言 布尔槽），
视图完全没体现。

### 两类条件与数据源（关键：两类不能同源取数）

| 条件 | 语义 | 数据源 | 时效 |
|---|---|---|---|
| `intent` 意向性依赖 | 本库意向性对象引用的 SI **精确归属**其他库 | `kbSnapshot()` 已缓存的每库对象 `refs`（= `kbase.objects` 的 refs） | 实时（60s TTL） |
| `script` 脚本语言依赖 | 本库已归档方案的 `.lan` 映射名命中其他库已归档方案名 | `tools/_kb_depend_result.json` 判定快照（audit 产物）+ 本地档案扫描补充 | 快照时间 |
| `registered` 仅登记 ~~登记项声明了依赖，两类判定都没命中~~ | **第十一轮已整类移除**（登记声明不是依赖） | — | — |

**为什么 script 不能现算**（本轮最重要的实测）：`ws.sol.list {context: 内核文档管理知识库}`
**单次 >15s 并把 daemon 卡死**（之后 `service.ping` 超时、audit 跑 15 分钟无输出）。
`kbase.objects` 反而很快——61 库遍历实测约 15s，而且为了详情视图本来就已拉过。
本地档案扫描（`archiveOwnerMap`）只认得出 14 个库的档案对象（merged 存储的档案不全），
覆盖太窄，只能当补充。

### 渲染口径（颜色只有一个出口）

```js
// 第十一轮起只有两类（registered 已移除）
const KB_DEP_COLOR = { intent:'#5aa9ff', script:'#ffb454' };
```

- 单条件边 → 各自颜色；**多条件边（`kinds` 长度 ≥2）→ 同一条 path 画多遍、
  `stroke-dasharray="9 9"` + 第 n 遍 `stroke-dashoffset="${n*9}"`（错开一个整周期）**，
  得到严格交替的多色，而不是中间混色；每条 path 各带 `data-c` 与 `data-both="1"`；
- ~~库本身两类都满足 → 双色间隔描边~~（**第十一轮废止**：库节点统一绿色系，
  依赖信息只由连线表达）；
- ~~仅登记边 → 灰虚线~~（**第十一轮废止**：建边阶段就丢弃，见文末）；
- 悬停高亮时按每条 path 自己存的 `data-c` 恢复原色（双色边有两条，不能统一按灰恢复）；
- 图例与连线**同源取色**，多条件示例用 `repeating-linear-gradient` 画真实间隔条，
  并显示 `bothEdges`（兼有边数）——**为 0 说明图上没有双色线是数据事实，不是渲染坏了**。

### 打包侧坑（必须遵守）

打包脚本只复制 `KRS/`、`webapp/`、`scripts/`，**不复制 `tools/`**——判定快照放在
`tools/_kb_depend_result.json` 时，包内 script 类恒为 0（W5.73 实测：开发树 4 库、
包内 0 库）。修法：快照随前端放 `app/server/data/kb_depend.json`（入 git、随 webapp 打包），
adapter 按「随包那份 → 工具产物」顺序读；`tools/kb_depend_audit.py` 输出时同步写两份。

### 其它踩到的

- `kbase.list` 行**没有 `dir` 字段**：目录名只有 `kbase.dirs` 与 `kbSnapshot()` 补过；
  按目录名匹配归属（档案例）时必须用快照里的 `row.dir`，否则全部匹配失败。
- `kbase.objects` 的 `refs` 是内核语义引用；本地按字节扫 SI（`inferUnitRefsFromBuf`）
  会误报，不能拿来替代。
- 边级"多条件"在真实数据里可能为 0（两类依赖恰好指向不同库）：61 库实测
  `both` 库 2 个（`认识论来源知识库`、`认识论概念知识库`）、**`bothEdges` 0 条**。
  **别把"没看到间隔双色"当成没实现**：先看图例里的 `兼有（边 N / 库 M）`，
  N=0 就是数据事实；渲染正确性由合成用例断言（两条 path 相位互补 + 各带 `data-c`）。

### 验证配方

```bash
# 纯函数断言（不依赖浏览器，避免旧 JS 缓存误判）
node 前端网页/app/tools/tests/kb-dep-graph.test.js --live 3789
# 期望：合成用例全 PASS；真实接口 path 数 == 边数-相互依赖对数+多条件附加条；
#       相位错开数 == bothEdges（每条 both 边一条互补相位 path）

curl -s --noproxy '*' localhost:3789/api/v1/kbases/depend | python -X utf8 -m json.tool | head -40
# 基线（2026-11-22 第十一轮，开发树）：judged 61 / intent 36 / script 4 / both 2 /
#   bothEdges 0 / edges 98（94 intent + 4 script）/ basis.mode=live
# 双环境：包内同一组数字；md5 比对 kernel-adapter.js / app.js / kb_depend.json

# 打包前必看：包内是否带上判定快照
md5sum 前端网页/app/server/data/kb_depend.json dist/Q_A_Service_W5.78/webapp/app/server/data/kb_depend.json
```

### 大文件编辑的教训（本轮踩过）

用 Python 按"首锚点 + 尾锚点"替换函数时，尾锚点若匹配到**另一段落**的注释，
会把中间上千行（对象字面量里的方法）整段删掉——`node --check` 报的是后面某个方法的
`Unexpected identifier`，很容易误判成新代码语法错。规则：**文件级函数与对象方法
分两次替换，锚点必须同段**；每次替换后立刻 `node --check` + `grep` 关键方法是否还在。

### 相互依赖（A⇄B）：合并成一条双向箭头边（2026-11-22 第九轮）

**症状**：两个库互为依赖时（如 `认识论来源知识库 ⇄ MathInit_KRS`、`基础集合论 ⇄
庞杂系统集合论`），图上出现两条曲线——一条从左指右、一条从右指左，跨度都在两层以上、
互相压线，视觉上极难读。

**根因**：边是按"有向"画的（`from` 库右缘 → `to` 库左缘），反向边自然从左库的右侧
画到右库的左侧，横跨整幅图。

**修复**（`kbDepGraphSVG`，两处）：

1. **合并**：同一无序对若两个方向都存在，只保留一条，`mutual: true`；
   `kinds` 取并集、`intentCount/scriptCount` 相加（第十一轮起这两条是唯一字段，
   没有 `registered`；合并前后 kinds 为空的边直接丢弃）。
   合并后反向边消失，顺带减少环、分层更稳。
2. **只给相互依赖这一对换几何**：`A⇄B` 画「左库右缘 → 右库左缘」的短连线
   （`x1 = L.x + W`、`x2 = R.x`，控制点各外扩 ≤34），两端各一个箭头
   （`marker-start` + `orient="auto-start-reverse"` 自动反向）。
   **其余依赖一律保持原画法**（左缘出、右缘进、只在末端一个箭头），环内回边也不改。

```js
if (e.mutual) {
  const L = pf.x <= pt.x ? pf : pt, R = L === pf ? pt : pf;
  const d = `M${L.x + W} ${L.y + H / 2} C ${L.x + W + c} ..., ${R.x} ${R.y + H / 2}`;
  // 一根线 + marker-start + marker-end
}
// 单向：x1 = pf.x, x2 = pt.x + W，只有 marker-end（原样）
```

> **返工教训（本轮真实发生）**：第一版把「一律左→右 + 方向由箭头所在端表达」
> 当成了通用规则，结果单向依赖的线也变成"从右侧发出、箭头落在左侧"——用户要的
> 只是**相互依赖那一对**改成双向箭头。**"修一个特殊形状"时，改动必须收在产生
> 该形状的分支里**（这里就是 `if (e.mutual)`），不要把规范化提到所有分支之上；
> 一旦提出通用规则，就会顺带改掉一堆没人要求改的线。对应的断言也要能抓住这一点：
> 单向依赖的 path **不得**出现 `marker-start`。

多条件 + 相互依赖 → 两条 dash 交错的 path，**一端一色**（哪个方向由哪个条件成立），
hover 提示加「⇄ 相互依赖」。合并后一条边的 `data-f/data-t` 已是两端节点，
悬停高亮的邻居判定无需额外改动。

**实测**（61 库）：3 对相互依赖 —— `基础集合论 ↔ 庞杂系统集合论`（均意向性）、
`认识论来源 ↔ MathInit_KRS`、`认识论概念 ↔ Calc_KRS`（均脚本语言）；
126 条边渲染成 123 条 path。

**验证断言**（`tools/tests/kb-dep-graph.test.js`）：

```
path 数 == 边数 - 相互依赖对数 + 多条件附加条
data-mutual="1" 的 path 同时含 marker-end 与 marker-start
```

### 高亮：只叠加视觉强调，绝不改动依赖语义（2026-11-22 第十轮）

**症状**：悬停某个知识库时，该库的连线虽然"高亮"了，但画面上出现了与静态图不一致的关系——
单向依赖看着像双向、多条件交错双色变单色、相互依赖那一对只剩一端箭头、未命中的线被统一成
同一宽度后原本的"粗细差异"信息丢失。

**定位手法**（三个自问，逐条对着代码读）：
1. 高亮函数有没有写 `stroke` / `fill` / `d` / `marker-*` / `dasharray`？写了就是在改语义。
2. 它对**没命中的线**做了什么？如果统一改写宽度/颜色，等于把"非焦点区"重新编码。
3. 恢复时依据什么？`data-c`（每条线自己存的原始色）能还原颜色，但还原不了
   "这条线本来有几个箭头、由谁画的"——凡是高亮时没改过的属性，恢复就不需要管，
   这是判断"是否越界"的最快办法。

**根因**：高亮被实现成"重染 + 归一化"——`stroke` 按命中与否重写、`stroke-width` 整体改 1.2。
依赖图的语义信息**编码在属性里**（`marker-start`/`marker-end` 表达方向与相互依赖、
两条 dash 交错表达多条件、`data-mutual` 标记配对关系），任何一次属性重写都可能让
"强调态"和"静态态"表达出不同的图。

**修复**：
- 把高亮抽成顶层纯函数 `kbDepHighlight(svg, nid, on)`（`前端网页/app/web/js/app.js`，
  `bindKbDepView` 的 `setHl` 只做转发），便于单测与生产同源。
- 允许改的只有三类：**尺寸类**（`stroke-width` 按 `data-sw` 乘系数、节点 `opacity`）、
  **滤色类**（`filter: drop-shadow` 光晕）、**未命中降级**（`opacity`）。
  `stroke` / `d` / `marker-*` / `dasharray` / `data-*` 一律禁止触碰。
- 恢复严格对称：宽度回到 `data-sw`（`Number(p.dataset.sw) || 1.4`），`opacity` 回 `1`，
  `filter` 清空；节点 `opacity` 回到 `mounted==='1' ? 1 : 0.45`（与渲染时同一口径，
  不要一律回 `1`，否则未挂载节点会被"点亮"）。
- 邻居集合只取**直连**（`data-f`/`data-t` 命中即双方入集），不做 BFS 扩散。

**验证**（断言比肉眼可靠，`node 前端网页/app/tools/tests/kb-dep-graph.test.js --live <port>`）：
- 高亮前后 `marker-start`/`marker-end` 计数不变、每条 path 的 `d` 逐字不变；
- 相互依赖那条（`data-mutual`）两端箭头仍在；
- 多条件边仍是两条交错 path，颜色没被合并；
- 单向边高亮后仍无 `marker-start`；
- 恢复后所有 `stroke-width` 等于各自 `data-sw`；
- 生产路径确实调用 `kbDepHighlight`（`grep` 转发点，避免"改了但没接上"）。
- 双环境各跑一次（开发树 + `dist/Q_A_Service_<Ver>/webapp`），断言数应逐项相同。

**测试坑（本轮踩过）**：假 SVG 里 `<defs>` 内箭头 marker 也是 `<path>`，若选择器写成
`svg.querySelectorAll('path')` 会把箭头定义当成依赖线，导致"相互依赖多出 3 条线"的假失败。
选择器必须限定 `path.kb-de`。

**顺带修的工具坑**：回归脚本连本地服务时要处理 Node 17+ 的 IPv4/IPv6 解析回退
（服务只监听 IPv4 时 `localhost` 可能先解析到 `::1`），否则报 `ECONNREFUSED`。

**边界**：高亮是纯视觉层，不参与任何判定。若出现"高亮时关系看着不对"，先按上面三条
自问查渲染，再查数据——**不要**为了修视觉去改 `data-*` 或重排 path。

### 登记依赖移除 / 节点统一绿色 / 双色相位互补（2026-11-22 第十一轮）

**用户的三个诉求**（一句话版）：① 双条件边要**看得见**交替双色；② 库节点一律绿色系，
不再跟依赖关系变色；③ 把「登记依赖」这类连线**移除**。

**改动位置与口径**

| 诉求 | 落点 | 口径 |
|---|---|---|
| 移除登记依赖 | `kernel-adapter.kbDependGraph` 的 `bump` + 建边循环 | 不是前端隐藏：`KB_DEP_KINDS=['intent','script']` 白名单，登记声明根本不建边 → edges/kinds/stats/图例/SVG 全都没有 |
| 双条件交替双色 | `kbDepGraphSVG` 的 `paintMulti` | 同一 `d` 画 N 遍，`dasharray="9 9"`、第 i 遍 `dashoffset=i*9`；每条 path 各带 `data-c` 与 `data-both="1"` |
| 节点统一绿色 | 同函数节点循环 | 删除 `hasIntent/hasScript` 描边环；填充 `KB_NODE_FILL #25463a` / 系统库 `#1d3a2f`、描边 `#4aa578`，与依赖无关 |

**双条件边为什么以前"看着没变化"**：两条 path 用 `8 8` + `offset 8` 本身是对的，但
真实数据里 **`bothEdges` 恒为 0**（61 库：`both` 库 2 个、边 0 条）——两种判定恰好
指向不同库（`认识论来源知识库` 意向性→`认识论模式知识库`、脚本→`MathInit_KRS`）。
所以"看不见双色"是数据事实，不是渲染失效。**修法不是造数据，而是把事实显式化**：
`stats.bothEdges` 进图例（`兼有（边 0 / 库 2）`），并用合成用例锁住渲染正确性。

> 判定覆盖也顺手复核过（避免"覆盖不足"被当成原因）：源文件 167 个（`KRS_Solution`
> 163 + `cases` 4），归属表 170 个 stem 里 163 个有源码 → 脚本判定不是"漏扫"，
> 就是只有 4 条跨库命中。

**节点不再编码依赖之后的信息去处**：`<title>` 提示里仍保留
`意向性依赖 + 脚本语言依赖` 两行（`tags`），颜色只表达"这是知识库"。
**不要让颜色同时承担分类与依赖两种语义**——这正是本轮返工的起点。

**新断言（合成用例必须能抓住回归）**

```
无 kinds 的边 → 一条 path 都不画（不是画灰虚线）
data-both 数 == both 边 × 2；dashoffset 数 == both 边数
单向 both 边：两条 path 都不得有 marker-start（否则读成反向依赖）
节点：每库恰好 1 个 <rect>，fill ∈ {普通绿, 系统绿}，stroke 恒为 KB_NODE_STROKE
真实接口：edges 全部至少命中一类；kinds 元数据无 registered；stats 无 registered*
```

**实测基线（第十一轮）**：`judged 61 / intent 36 / script 4 / both 2 / bothEdges 0 /
edges 98（94 intent + 4 script）/ 3 对相互依赖 → 95 条 path`；开发树与包内逐项一致。

**决策记录（2026-11-22，用户确认）**：「两类兼有」保持**严格边判定**——只有真有一条边
同时命中两类才画交替双色；不把库级兼有投射到出边（那会让单条边被误读成"两类都依赖"），
也不为凑出双色去放宽脚本判定语义。兼有信息保留在节点 `<title>`（`意向性依赖 + 脚本语言依赖`）
与图例计数里。


### 新建知识库群：能建、能挂、能归档的完整顺序（2026-11-22 范式库）

需求是"从零新增一组成员知识库"，本条给出**已验证一次的完整顺序**与四个坑。

**顺序**（每步都可回读验收）：

```
1) 设计：偏移段 / 对象清单 / 依赖 / 脚本契约 → Doc/项目资料/<群>-设计方案.md
2) spec 生成器：tools/<群>_kb_gen.py（幂等，逻辑 id → SI 走 manifest）
3) 建库：tools/epi_lib.py <spec>.json   （内部 assist.kb.create + kb.obj.create/put）
   多库有依赖时按序建：P02 的 depends 要 P01 的真实 entry，写脚本串起来
4) 补依赖：tools/kb_depend_set.py --entry <SI> --deps a,b,c   （见坑 1）
5) 手册：python tools/krs_manual_gen.py --lib <dir>
6) 脚本：KRS/Data/KRS_Solution/<Name>.{lan,pi} → ws.sol.compile
7) 归档：ws.sol.archive（见坑 3/4）→ 重启内核 → ws.sol.list --check
8) 双环境：dist/Q_A_Service_<Ver> 侧同样 kbase.list / ws.sol.list
```

**坑 1 —— `assist.kb.create` 吃不到 `depends`**：它把 Params 构造成 5 槽，
而 `CoreKRSRegisterServiceFunction` 从 **Range[5]** 读依赖序；`mk_calc_service_krs.py`
里传 `depends` 之所以"看起来生效"，是因为旧库早先由对象链迁移进 KRIR。
新库必走 `tools/kb_depend_set.py`：停 daemon → 改 `KRS/KRS_Base/65558.txt` 的
KRIR `0x06` → 起 daemon。编码 `V = BE(bytes,n) + off(n)`，`off(1..4)=0,255,65790,16843005`
（与 `Math_Base.cpp` 的 `SuperIndexToUIntFunction` 同式）；工具带 `--check` 先解码
现有 63 条登记项自证。

**坑 2 —— `.pi` 的 Bool 值必须写数字**：`Ok Bool false Unlimited Login` 会让
`ws.sol.compile` 在 `stage_pi` 失败，回包只有 `compile_failed` + `firstNodes:0,
secondNodes:0`（看不出哪一行）。写 `Bool 0` / `Bool 1`。

**坑 3 —— 归档必须显式 `entry`，且不要传 `attachNow`**：
- `ws.sol.archive` 的 ISID 扩尾依赖 `params.entry`；缺省退化成按文件夹 basename
  反查（新建库恒为 0）→ `archive_unreachable`；
- merged 库的 `LI.Offset` 实测为 0，`attachNow=1` 直接必失败；
  不传则走"挂接延后"分支返回 ok，归档对象按 `<SI>.txt` 落盘。

**坑 4 —— `ws.sol.list` 的源名索引是启动时预热的**：新建 `.lan/.pi` 后不重启，
`hasLan/hasPi` 恒 0，方案会被当"内部对象"过滤掉；反复归档还会在归档区留下
**同名多组**对象（`ws.sol.list` 出现同名多条）。收尾固定为：
清归档区（`tools/paradigm_kb_reset_archive.py`）→ 每方案归档一次 → 重启 → `--check`。

**对象质料的另一个坑**：`kb.obj.put` 的 `dataUInt` 会被 `SvcWsStrParam("data")`
按前 4 字符命中，导致 MatMode 恒 0——落盘是**4 字节小端流**（读回 `m.t='bytes'`）。
值仍可被 `GetUIntElement` 正确读取，只是类型标注不是 UInt；需要严格标注时
只能改宿主侧匹配逻辑，不要在前端猜。

**验收口径**（本组实测）：3 库 entry 66197/66198/66199、offset 0x3E0000/0x3F0000/0x400000、
对象 52/42/33、depends 逐级叠加；8 个解法 in-lib 1/3/4 且 hasLan/hasPi=1；
开发树与 W5.79 包内同一组数字。


---

## 前端「全部解决方案视图」加检索定位（2026-11-25）

### 需求形态

在 `#sol-ov`（全部解决方案 · 视图演示）上方加搜索框，按方案名检索并
**在问答流图上直接定位到那个框**。

### 落点（三个文件，缺一不可）

| 文件 | 改什么 |
|---|---|
| `web/index.html` | `#sol-ov-head` 下方插一行 `.sol-ov-search`（输入框 + 计数 pill + ↑/↓ + ✕ + 快捷键提示） |
| `web/css/style.css` | `.sol-ov-search` 系列；**必须与 `.sol-ov-head` 一样 `flex-wrap: nowrap` 且定 `min-height`**，否则换行会吃掉画布高度 |
| `web/js/solution-overview.js` | `mount()` 新增 `search/gotoHit/nextHit/searchState/clearSearch` |
| `web/js/app.js` | `bindSolOverviewSearch(inst)` 绑事件；在 `openSolOverview` 里 `mount` 之后调用 |

### 关键设计点

1. **检索状态必须与 `selStem` 分开**。`selStem` 只亮一个框；检索要
   **同时亮所有命中**，另起 `{query, hits, hitList, cur}`。
   `paintBox` 里分三档：命中（青色细外廓）< 当前定位项（金色粗外廓 +
   更亮框体）< hover/选中（复用原有金色）。
2. **排序口径决定"下一个"能否预期**：
   完全相等 → 前缀命中 → 词首命中（`_` 或大写边界）→ 一般子串；
   同级按长度升序再按字典序。这样输入全名时该框必是第 0 个。
3. **定位复用既有 `focus` 的数学**：`s = clamp(maxS, (vw-120)/boxW, (vh-120)/boxH)`，
   `tx = vw/2 - it.x*s`，`ty = vh/2 - it.y*s`。缩放取 0.75 而非 1：
   太小看不清框内流图，太大丢失周边上下文。
4. **交互**：150ms 防抖边输边搜；回车/↓ 下一个、Shift+回车/↑ 上一个（循环）；
   Esc 清空并 `refit()` 复原全图；每次打开视图重置（视图重建后旧命中集失效）。
5. **不改渲染内容**。检索只动高亮与视口，"只画占位替换 + 分支候选、
   不画 post/task" 的强制口径必须保持——改完要实测 `scene.edges` 的
   `rel` 集合仍是 `self/inspire/placeholder/branch`。

### 无头验证手法（本仓没有 puppeteer）

用 `node:vm` 直接跑前台脚本，给 canvas/document 打最小桩：

```js
const rec = { s: [], tx: [], ty: [] };
function mkCtx() {
  return new Proxy({}, {
    get(_t, k) {
      // 唯一要读回的就是 setTransform —— 视口全在这里
      if (k === 'setTransform') return (a, b, c, d, e, f) => { rec.s.push(a); rec.tx.push(e); rec.ty.push(f); };
      if (k === 'measureText') return () => ({ width: 40 });
      return () => {};
    },
    set() { return true; },
  });
}
// ⚠ requestAnimationFrame 桩必须**同步执行回调**，
//   否则 schedule() 排的帧永远不跑，setTransform 一次都读不到。
requestAnimationFrame: (fn) => { fn(0); return 0 },
// ⚠ 缩略图栅格化会 document.createElement('canvas')，桩里要提供
document: { createElement: () => ({ width: 0, height: 0, getContext: () => mkCtx() }) },
```

断言定位精度：`it.x*s + tx ≈ vw/2 且 it.y*s + ty ≈ vh/2`
（实测 600.0/400.0 vs 期望 600/400）。

数据取 `GET /api/v1/solutions/graphs`，返回体是 **`{ok, data:{items,edges}}`**
包装——直接 `JSON.parse` 外层会得到 `items=0`，必须先取 `.data`。

### 可复用测试

```
node tools/test_sol_overview_search.mjs   # 排序/命中口径（9 项）
node tools/test_sol_overview_locate.mjs   # search/nextHit/gotoHit/clearSearch（11 项）
```
两者默认实时拉服务端，可用 `OV_URL` 改地址、`OV_SNAPSHOT=<file>` 读快照。

### 坑：检索劫持视口——"搜索后下方视图不能自由活动"（2026-11-25）

**症状**：搜索框里一输入，下方问答流图就被拉回第一个命中并钉死缩放，
用户正在看的细节没了；清空或无匹配时还会整图 fit 重置。

**根因**：`search()` 每调用一次都无条件 `gotoHit(0)` 并改写
`view.s/view.tx/view.ty`（目标居中 @0.75），无命中还调 `fit()`。
而输入是**边输边搜**（防抖 150ms），于是每敲几个字就重定位一次，
手动平移/缩放没有任何存活机会。

**修法（三条，缺一条就还会被劫持）**：

1. `search(raw, opt)` 默认**只更新命中集合与高亮，完全不碰视口**；
   只有 `opt.reveal`（回车/↑↓/按钮）才定位。
2. `gotoHit` 加 `opt.onlyIfOffscreen`：用 `isBoxVisible(it)`（含 24px 边距，
   按 `it.x*s+tx` 换算到屏幕坐标）判断目标是否已完整可见，已可见就不重新居中。
3. 无匹配 / `clearSearch` **不调 `fit()`**，只清高亮，保留当前视角。

另外：命中集合内容未变时不要重置 `search.cur`，否则用户选到第 3 个、
继续敲一个不改变结果的字符就被打回第 0 个。

**验证脚本**：`node tools/test_sol_overview_viewport.mjs`（16 项）。
关键手法——用 `setView(0.42,-130,-270)` 模拟用户视角，再 `search()`
断言视口 `(s,tx,ty)` **一字不变**；同时必须保留一条反向断言
"目标原本不可见 → 仍然移动"，否则容易把定位能力一起改没。

**注意**：`requestAnimationFrame` 桩要同步执行回调，否则 `schedule()`
排的帧不跑，读不到 `setTransform`，`rec.s/tx/ty` 全是 null，
断言会以"视口没变"的形式假通过。测试里务必先断言"初始视口已渲染"。

### 坑：孤岛方案从未获得坐标——"检索命中却定位不了"（2026-11-25）

**症状**：搜索框输入 `ServiceInspectContexts`，计数显示 `1/1`（确实命中了），
但视图纹丝不动。看起来像"检索不到"，实际是**命中但没坐标可定位**。
全量 192 个方案里 70 个（36%）都这样，全是"无替换关系"的孤岛，
包括自指方案——恰恰是最需要被审阅的那批。

**定位手法**（别只看计数，要看坐标）：

```js
const scene = SO._buildScene(data);
scene.items.filter(it => !Number.isFinite(it.x)).map(it => it.stem)
// → 70 个；修复前 ServiceInspectContexts 的 x/y 都是 undefined
```

**根因**：`buildScene` 的「③ 连通度」把 `degree===0` 的方案归入 `alone`，
但之后**只记了 `hiddenCount`，从不给坐标**，返回时还写着
`dividerY: null` + 注释"孤岛不渲染，因此没有分界线"。
于是 `scene.cells` 里有它们（`items.concat(dummies)`），
`paintBox` 拿 undefined 坐标画不出来，`gotoHit` 也算不出视口变换。

**教训**：「检索命中集合」与「可定位集合」是两个集合，前者取自
`scene.items`，后者要求 `x/y` 有限。任何"某类对象不渲染"的分支，
都要回头检查它是否同时导致该类对象**不可定位**。

**修法**（⑪ 孤岛带）：在依赖图下方排网格带——
列宽取带内最宽框、按可用宽度算每行个数、逐行下排；
`it.row=null`、`it.alone=true`；真实绘制 + 可点 + 可检索定位；
`dividerY = coreBottom + 56`，`scene.h` 延伸到带底；
`core.h` 仍只框依赖图（初始 fit 不被拉低）；
`hiddenCount` 置 0 且标题栏文案改成"未连接（下方网格带）"，与画面同口径。
强制口径不变：孤岛不参与任何关系线。

**验证**：`tools/test_sol_overview_isolated.mjs`（15 项）。要点是
**逐一**断言每个孤岛都能命中（`for (const it of aloneItems)`），
而不是只测 `ServiceInspectContexts` 一个——只测一个容易漏掉部分失败的实现。

---

## 沙盒投递超时：两个「用文件系统暴力探测」的性能陷阱（2026-11-25）

### 症状

前端系统调试界面点投递没反应 / 报超时。实测冷路径：

```
start 6179ms   inspireStart 22510ms   taskPost 370ms
```

`inspireStart` 吃掉插件 25s 总超时的 90%，后面自然全挂。

### 定位手法：先分层，再逐段打点

**第一步：分清冷/热路径**。杀沙盒 daemon 再跑一遍，如果只有冷路径慢，
问题就在「daemon 重启后必须重建的那批结构」里，与业务逻辑无关。

**第二步：在部署函数里插毫秒阶段链**（`[ISTS]` 风格），一条就够：

```
[ISTS] start      d=0ms
[ISTS] s2-fetch   d=21547ms   ← 100% 在这一段
[ISTS] s3-install d=0ms
[ISTS] s5-deploy  d=31ms
```

**第三步：在慢的那段里继续下钻**（`[ATB]` / `[NLB]`），钉到具体子步骤：

```
[ATB] math-attach   d=3359ms
[NLB] attach 66136  d=4594ms   MathInit_KRS
[NLB] attach 66139  d=12328ms  Calc_KRS      ← 最大单项
```

### 陷阱一：984 次失败的文件打开

`BootstrapAttachInspireSolutionsFunction` 的 `HasArchiveRoot` 对 slot
40..1023 逐个 `fopen("<SI>.txt")`。这些库里大部分 slot 没有档案文件，
于是产生 **984 次失败的文件打开**——Windows 上每次约 12ms，
984×12ms≈12s，与 `Calc_KRS` 实测 12328ms 完全吻合。
只有 18~52 个 slot 真正命中，其余全是白付。

**修法**：进循环前用一次 `FindFirstFileA` 枚举目录建 `std::set<unsigned int>`，
之后查集合。文件不在集合里就直接走原有的 `merged.txt` 兜底路径，
**语义不变**（原本文件不存在时也是落兜底，现在只是不再碰文件系统去确认
"不存在"）。实测 `Calc_KRS` 12328ms → 4640ms。

> 通则：**用 O(n) 次文件打开去回答"哪些文件存在"是反模式**，
> 一次目录枚举永远更快。这类代码在 Windows 上尤其贵，因为失败打开也不便宜。

### 陷阱二：删了再拷的全量复制

`sandbox.reset` 先 `rmSync(KRS)` 再 `cpSync` 1.3GB。删了再拷等于每次
全新复制，而其中绝大多数档案段文件在两次 reset 之间根本没变。
实测 71263ms / 73672ms。

**修法两处，缺一不可**：
1. `cpSync` 的 filter 加增量判断——目标已存在且**大小相同**即返回 false 跳过。
   ⚠ 只比大小不比 mtime：KRS 档案是写一次不再改的段文件，大小相同即内容相同；
   用 mtime 会因为复制保留时间戳而永远命中不了。
2. `reset` 不再整目录删除，只清运行期产物（`Service_Exchange` /
   `Service_Exchange_Test` / `_snapshots` + KRS 根下的裸 `<数字>.txt`）。
   ⚠ 只改 (1) 不做 (2) 是无效的——目录删了，目标文件永远不存在，
   增量过滤 100% miss。

实测 reset 71263ms → 22157ms / 15654ms。

### 验证口径

- 冷路径：杀 daemon → `start` → `inspireStart` → `taskList` → `taskPost`，
  总耗时要留足 25s 上限的余量（修复后 4927ms，余量 20s）
- 功能不许退化：投递后连续 step 必须全部成功且链正确推进（15/15）
- 中途发现过 `inspireStart` 的 `already-ready` 短路会掩盖问题：
  热路径 100ms 不代表冷路径没问题，**必须杀 daemon 测**。

---

## Web 控制台全栈核验与性能优化范式（2026-12-09）

### 诊断手法
- **直连去代理压测**：本机可能存在系统代理劫持 `localhost`，基准与联调脚本统一使用 Node `http.request({ hostname: '127.0.0.1', port })` 或 PowerShell `HttpWebRequest`（`Proxy=$null`），同时采集 `t1`（冷/首跳）、`t2`（热缓存）、5 连刷耗时与响应字节数。
- **Windows 作业对象生命周期**：自动化工具在非守护子命令退出时会回收其派生的进程树；联调脚本应在同一会话内闭环执行 `start-all.ps1 -NoBrowser → verify-conn.cmd → 实盘断言/基准 → stop-all.cmd`。
- **静态自检与实盘隔离**：`check-all.js`、`gen-offline-data.js` 等纯静态工具必须在加载 `kernel-adapter.js` 前置 `process.env.KERNEL_MODE = 'mock'`，且 `kernel-adapter` 内部在 `!serviceExchange` 时严禁懒加载 `service-exchange` 触发 watchdog 意外拉起 `Service_Base.exe`。

### 八类典型根因与修复模式
1. **`/api/v1/inspect` 双倍 IPC 与轮询风暴**：`getInspect()` 原先在调 `inspect.snapshot` 前无条件执行 `listSolutions()`（解析 200+ 份 `.pi`）和 `getPollingState()`（内部已调一次 `inspect.snapshot`），200ms 持续刷新下每次打 2 个交换文件请求、超时双倍累加 `hungStrikes`。修复：优先单次调用带 120ms 微缓存与在飞合并的 `callInspectSnapshot()`，仅在离线或缺字段时回退 30s 缓存的静态底图（5 连刷实测 `2536ms → 343ms`，单包体积 `-51%`）。
2. **`dist/` 全新解包首跑 69.5s 事件循环冻结（`sandbox` 同步预热 `cpSync`）**：打包脚本会清除 `webapp/app/data/sandbox`，新包首次 `start-all` 后 3s `warmSandbox('dbg'|'script')` 触发 `copyLayout()`，旧实现用 `fs.cpSync` 同步复制 `2 × 10030` 个文件（约 6 万次同步 `statSync/copyFileSync`），把 Node HTTP 事件循环彻底卡死 **69.5 秒**，直接拖爆前端 6s `/api/v1/health` 探活导致刚打开的浏览器掉入 `OFFLINE`。修复：改为 `copyLayoutAsync()`（`fs.promises` 8 路限流并发 + 每 32 文件 `setImmediate` 让出事件循环 + `layoutInflight` 共享在飞 Promise + `Service_Base.exe` 最后原子落盘作为布局完整标志），并排除 `_snapshots`/`Service_Exchange_Test`。
3. **`kbase.list` 降频缓存绕过与多级缓存失效不彻底**：`kbSnapshot`、`listKnowledgeBases`、`semantic-snapshot`、`server.js` 启动预热必须统一走 `callKbaseList()` 共享 `KBASE_LIST_CACHE`（避免绕过缓存放大 daemon 每次调用 ~4535 堆对象净增，`/api/v1/kbases` 热响应 `150ms → 0.8ms`）；只读 op（`ws.version`、`ws.sol.compile`）不得列入失效表；`adapter.invalidate()` 必须一次性清理 `_cache`、`_asyncCache`、`_scanCache`、`_srcCache`、`KBASE_LIST_CACHE`、`KB_SNAP` 与 `semantic-snapshot.markDirty()`，并在 `ws.commit`、`ws.snapshot.restore`、`ws.sol.archive`、`script-library.save` 后触发。
4. **语义快照 `bytes` 质料 Base64 未解码导致 `byStableId` 失配**：`svc.kbaseObjectToWire()` 已把 `m.t === 'bytes'` 编码成 Base64，`semantic-snapshot.js` 索引 `STABLE_ID_Q (786463)` 时须按 `Buffer.from(m.v, 'base64').toString('utf8').replace(/\0+$/, '').trim()` 还原 UTF-8 稳定 ID，否则 `/api/v1/sem/object?key=epi:...` 与 `walk(stableId)` 永远查不到。
5. **插件宿主与插件同步扫盘阻塞事件循环**：`plugin-host.activate(id)` 必须**先判 `active.has(id)`** 再查带 TTL 的清单缓存（每次插件命令省去 24 次同步 `readFileSync + JSON.parse`）；`kbase-manager.stats` 仅需 `readdirSync({ withFileTypes: true })` 计数，严禁对上万个 `.txt` 逐一 `statSync`；`capability-index` 直接复用 `server/doc-index.js` 单例索引；所有插件定位 `KRS` 统一走 `KRS_CANDIDATES`（禁止硬编码旧目录 `Q_A_Test-master/KRS`）。
6. **KRS 静态扫描边界、`merged.txt` `NaN` 与 `unitNameMap` 缓存抖动**：`buildKnowledgeBases()` 与 `unitNameMap()` 必须排除 `Data`、`Service_Exchange*`、`Test_KRS` 及 `_` 前缀目录（如 `_snapshots`），防止备份目录虚增数十个伪知识库并污染 `solutionOwnerHits`；mock/离线 `buildKbEntries` 须经 `parseObjectFile` 同时解析 `<SI>.txt` 与 `merged.txt`（避免把 `merged.txt` 文件名转数值产生 `NaN · 未命名对象`）；`unitNameMap()` 须用长 TTL（`SCAN_TTL_MS` + 主动失效），否则 3s 短 TTL 在遍历 71 库中途反复过期会造成数十万次同步读盘。
7. **非标准目录方案源码路径与前端本地流图构建**：`listSolutions()` 为每条方案显式下发 `krsRel`（标准目录 `Data/KRS_Solution/...` vs 库内目录 `<Lib>_KRS/examples/...`），前端 `solSourceOf` 优先按 `krsRel` 补读避免 404；`LanToolkit.buildFlow(lan)` 前后端同源复用，使单方案流图抽屉与工作区实时预览零网络往返且离线可用。
8. **HTTP 协议边界、路径穿越防护与 DOM 转义**：
   - `readBody(req)` 必须累积 `Buffer[]` 并在超 `BODY_LIMIT` 时立即 `req.destroy()` + 返回 `413`，严禁 `data += chunk` 破坏跨 TCP 分片的 UTF-8 多字节中文；
   - `/api/*` 显式响应 `OPTIONS → 204` 与非 `GET/HEAD/POST → 405`；静态资源与插件 `ui.js` 采用 `Cache-Control: no-cache, must-revalidate` + 弱 `ETag`（升级立即可见，未改返回 `304`）；
   - `script-library` 读写源文件前校验文件名白名单与 `path.normalize` 前缀边界防 `../` 穿越；
   - 动态文本写入 `innerHTML`（尤其含 `<质性, 质料>` 尖括号的笔记摘要、映射签名、校验消息）必须统一经 `esc()` 转义。

### 验证配方
```powershell
node "前端网页/app/tools/check-all.js"                      # 11 PASS / 0 FAIL
powershell -NoProfile -ExecutionPolicy Bypass -File tools\launch\start-all.ps1 -NoBrowser
cmd /c verify-conn.cmd                                      # 开发树 PASS
node "前端网页/app/tools/tests/kb-dep-graph.test.js" --live 3789
# 打包并切到 dist/Q_A_Service_<Ver>/scripts/ 重复 start-all + verify-conn + --live 核验
```

---

## 插件映射 100% 同模块转发与 16 个 `<Domain>_Debug_KRS` 原生子图替换检验体系（2026-12-09）

### 1. 跨 DLL 插件 `Map` 完备性转发纪律（`SvcUmsFwdTable`）
- **禁止外模块裸 `Map*` 进 `KRSPDZ_PMapSet`**：12 个 `*_Base.dll` 导出的全部 **191** 个插件 `Map` 必须 100% 在 `Service_Base/h.cpp/ServiceEngine.cpp` 中经 `QA_SVC_UMS_FWD_DEF` / `SvcUmsFwdTable` 定义同模块薄转发（调用 `SvcUMSCallPublic(Name, D, R)`），确保 `missing_from_PMap = 0` 且 `in_UmsExtras_raw = 0`，既让任意 `.lan` 脚本可直接调用全部原语，又杜绝跨 DLL 堆释放（`[MF] bad-free kind=FOREIGN`）。
- **C 导出名无修饰检查**：新增插件原语（如 `UiFrame_Base` 的 `UiDataFetch`）必须包裹在 `extern "C" { __declspec(dllexport) Q_A::Map ... }` 内，避免 C++ 名字修饰导致 `GetProcAddress(H, "UiDataFetch")` 静默失败。
- **双配置产物同步铁律**：`Service_Base.exe` 运行在 `x64\Release\`，但 `CoreKRSBridgeKRSMaps` 符号桥接与 `package-service.ps1` 加载的插件 DLL 来自 **`x64\Debug\*.dll`**（如 `Workshop_Base.dll`、`Bootstrap_Base.dll`、`Service_Base.dll`）。凡改动 `Solution`、`Math`、`Bootstrap`、`Service`、`Workshop` 等公共静态库，**必须同时重编 `Release|x64` 与 `Debug|x64` 并同步至仓库根 `x64\Release\` 和 `x64\Debug\`**，否则 `ws.sol.compile` / `ws.sol.archive` 与沙盒 `_dbgcase` 会运行旧版 `Workshop_Base.dll`。

### 2. `<Domain>_Debug_KRS` ↔ `SandboxDebug_KRS` 原生子图替换协作架构
- **段位与双依赖结构**：16 个专属调试知识库（`Calc_Debug_KRS`..`Constant_Debug_KRS`）统一分配在 `0x600000`..`0x6F0000`（每库 `0x10000` 独立段），每个专属调试库同时声明对**目标本体知识库 `<Domain>_KRS`** 与**沙盒调试知识库 `SandboxDebug_KRS`（`66206`，`0x550000`）** 的双依赖（既有 `p08:c:sim-*` / 目标库非重叠锚点 SI 的意向性依赖，也有归档方案调用本体方案名的脚本语言依赖）。
- **子图替换模拟机制（非外部旁路 mock）**：
  1. 每个 `<Domain>_Debug_KRS` 提供专属模拟原语 `*DebugSim`（`CalcDebugSim`..`ConstantDebugSim`，记录调用次数、所属调试库、最近输出值，并支持按配置写回 4B `UInt` / 1B `Bool` 及伴随副作用槽）与替换解决方案 `KRS/<Domain>_Debug_KRS/solutions/<Child>_DbgReplace.{lan,pi}`（图1 与被替换启发子节点逐字同构，图2 调用 `<Domain>DebugSim`）。
  2. `sandbox.dbg.case` 在登记被测父方案前，先将 `stubs` 中的 `{ChildKey -> <Child>_DbgReplace}` 预登记进 `DbgRoutes`（`MaterializeSandboxSLM` 支持检索 `KRS/*_Debug_KRS/solutions/`）；父方案运行至图2 `Untractable` 子节点晋升 `Pending|0x100` 时，由内核原生捕获-构建-`SolutionReplace` 将启发子节点替换为 `*_DbgReplace` 子图并驱动父方案后继节点自然收敛，用例结束后经 `SvcDbgRestoreStubRoutes` 原地恢复正式路由。
- **归属、依赖意向性对象直读与全部解决方案流图展示（2026-12-09 更新）**：
  - `OWNER_LIB_RANK`（`前端网页/app/server/kernel-adapter.js` 与 `tools/kb_depend_audit.py` 保持一致）为 `*_Debug_KRS` 赋予角色优先级 `55`（低于业务本体库 `10..40`），保证同名或共享引用绝不抢占本体库归属；
  - `ws.sol.archive`（`Service_Base/h.cpp/ServiceDaemon.cpp`）的 `[NORM]` 收编循环必须同时收编**档案根 `Arch`** 与 `[Cursor, CursorAfter2)`（经 `Op=9` `norm-kbobj9` 写入 `SubEES` 与 `merged.txt`），否则重启后档案根仅留在 `.gitignore` 忽略的散落 `<Arch>.txt` 中而不进 `merged.txt`；
  - `assist.kb.create` 必须解析 `params.depends`（第 6 槽 `Params[5]`）传入 `CoreKRSRegisterServiceFunction`，既有库可通过 `assist.kb.depend`（`CoreKRSSetDependServiceFunction`）回写运行时 `DependOrder` 与 `KRS/KRS_Base/65558.txt` 的 `KRIR 0x06` 持久化依赖序；
  - 前端 `decodeSIBytes()` 必须实现与 C++ `Math_Base.cpp::SuperIndexToUIntFunction` 一致的 **1..4 字节双射 base-256 解码**（不能写 `b[0]===0xff` / `b[1]===0xff` 启发式，否则段内偏移 `>= +254`、`66170`/`66171`、`65791..66222` 全部解码为 `null`），并在质料解码 `decodeMaterial()` 中结合 `knownUnitSis()`（2..4B 且命中已知对象 SI）避免把短字符串/UInt 误判为引用；
  - 每库 `ConnInfo`（`连接信息`）除 `66170`/`66171` 布尔槽外，同步写入 `IntentionalDependencyTargets`（`66223`）与 `ScriptLanguageDependencyTargets`（`66224`）目标 entry 计数 JSON 槽，`kernel-adapter.js` 优先从 `SEM.snap` 或磁盘 `unitObjects` 直读各库 `ConnInfo` 意向性对象还原依赖图，且严禁将快照与本地扫描重复相加；
  - 16 个 `*_Debug_KRS` 下的 **105** 个调试解决方案（89 个 `*_DbgReplace` + 8 套 `*VerifyParentSource/*VerifyParent/*VerifyChild`）全量登记进前端「解决方案」与「全部解决方案 · 视图演示」：`*_DbgReplace` 前置图与父方案后置图 `Pending`/`Untractable` 启发槽严格同构，按 `rel='branch'`（`symbol='DBG'`）接入父方案下层；8 个基础设施调试检验父方案均配齐 `*VerifyParentSource` 源头方案（前置图为空），满足生产-消费不变式。
- **建库与目录索引注意事项**：
  - `WorkshopKRSCreate` 要求目标目录尚不存在；若生成脚本预先写入了 `KRS/<Lib>_Debug_KRS/solutions/`，调用 `assist.kb.create` 前须先将 `solutions/` 暂移到 `KRS/` 之外，建库成功后再迁回并执行 `ws.sol.archive`；
  - `ServiceDaemon.cpp` 的 `SvcWsSrcNamesCached()` 必须覆盖 `KRS\Data\KRS_Solution\`、`KRS\Data\KRS_Solution\cases\` 以及各库根、`examples\`、`solutions\`，并在 `assist.kb.create` 与 `ws.sol.archive` 成功后调用 `SvcWsSrcNamesInvalidate()` 刷新缓存。

### 3. 前端系统调试与脚本语言调试对齐沙盒调试模式（2026-12-10）
- **统一八段式交互与闭环双轨链路**：
  - C++ 交互式沙盒接口（`sandbox.inspire.start`、`sandbox.task.post`、`sandbox.loadTask`、`sandbox.step`、`sandbox.exit`）与无头 `sandbox.dbg.case` 完全同构：全部支持 `attach`（默认 `0` 按需路由极速重臂）、具名 `args`（`{Param: UInt|Bool}`，兼容位置数组）、`stubs` 子图替换布桩（`{ChildKey: "<Child>_DbgReplace" | {stem, out, isBool, set}}`）、未打桩 `refs` 批量预登记、`allowAny`（支持任意解决方案父子拆分检验），并在扁平快照载荷 `{code[,name],step,finished,inflight,vars,solution,flow,qflow,allotted,simTrace}` 中实时带回 `simTrace`（`domainLib / taskKey / calls / lastOut / argCount`）。
  - **系统调试（`前端网页/app/web/js/sys-debug.js`，`sandboxId='dbg'`）**：支持「专属调试库检验案例（16 库 · 61 例）」「工作坊顶层启发入口」「任意解决方案拆分检验」三种目标来源，动态渲染图 1 输入参数表单与图 2 `Untractable`/`Pending` 子任务的 `*_DbgReplace` 替换桩开关及可选 `out` 注入值，同时提供交互步进（QFM 父链向右展开 `SolutionReplace` 替换子链 + 实时 `vars`/`varLastGood` + 实时 `simTrace`）、一键 `dbg.case` 闭环断言与按专属调试知识库批量回归检验。
  - **脚本语言调试（`前端网页/app/web/js/ide-panels.js`，`sandboxId='script'`）**：通过 `sandbox.debugCatalog({ lan, pi })` 自动静态解析当前编辑区 `.lan`/`.pi` 的图 1 任务键与形参初值、识别图 2 `Untractable` 启发性子任务并默认勾选对应 `<Domain>_Debug_KRS` 的 `*_DbgReplace` 子图替换桩（可随时切回真实子方案或自定义 `out`），支持单步/播放收敛着色、实时 `simTrace` 轨迹与针对当前编辑草稿的一键 `dbg.case` 闭环断言。
- **沙盒脚本同步、打包数据与三方审计铁律**：
  - `前端网页/app/plugins/sandbox/main.js::syncSolutionSources()` 必须同步 `KRS/Data/KRS_Solution`、`cases/`、`KRS/ImGui_KRS/examples` 以及全部 16 个 `KRS/*_Debug_KRS/solutions/*.{lan,pi}` 到各沙盒实例目录；
  - `tools/domain_debug_kbs_gen.py --generate` 必须双写 `tools/dbg_cases.all.json` 与 `前端网页/app/server/data/dbg_cases.all.json`（`package-service.ps1` 只打包 `webapp/app/server/` 而不打包 `tools/`）；
  - `tools/sandbox_debug_audit.py` 以正则 `sandbox\.[A-Za-z.]+` 全文扫描 `plugins/sandbox/main.js`（含注释），因此 `main.js` 内（含注释）严禁出现非 C++ 分派的 `sandbox.<name>` 词元，确保 `实现(daemon) == 声明(SandboxDebug_KRS) == 调用(main.js)` 恒为 **13 条**精确相等。

### 4. 验证配方
```powershell
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8  # RESULT: PASS (61/61 用例通过)
python -X utf8 tools/sandbox_debug_audit.py                                          # RESULT: PASS 实现 == 声明 == 调用（13 条）
node "前端网页/app/tools/check-all.js"                                                # 11 PASS / 0 FAIL
```


## 知识库自身范畴认识（CategoryInfo）与范畴服务知识库（2026-12-10）

- **每个知识库必须拥有一个 `CategoryInfo`（ShowStream/786464=`范畴信息`，786463=`CategoryInfo`）**，五个槽质性来自 KRS_Base：`CategoryDomain`(66226) / `CategoryConceptScope`(66227, JSON) / `CategoryProvidedServices`(66228, JSON: serviceMode/exportedMaps/ownedSolutions/acceptedTasks/conceptTopics) / `CategoryBoundaryPolicy`(66229, JSON: inScope/outOfScope/delegatedTo/rejectRule) / `CategoryVerifiedFlag`(66230, Bool)。SI 以 `tools/_kernel_category_meta.json` 为准，代码一律按稳定 ID 动态解析。
- **`delegatedTo` 必须与 ConnInfo 依赖目标及挂载 depends 互证**；运行期按名回调（如 UiRender→ImGui 经 UMS）不是声明依赖，裁决为 OutOfScope 是正确结果。
- 新库接入：建库后执行 `category.register {entry, domain, conceptScope, providedServices, boundaryPolicy, merge:true}`，或在 `tools/kb_category_fill.py` 的 `SPECIFIC_PROFILES / EXPORTED_MAPS_BY_DIR` 补一行后整体重跑；然后跑 `kb_category_verify.py`。
- 三值裁决：`category.check {name|entry, query}` → 1=InScope / 2=Delegated（返回 delegateEntry）/ 0=OutOfScope；脚本层用 `CategoryBoundaryCheck`，方案入口 `CategoryBoundaryAdjudicate`。
- 前端：`/api/v1/kbases/categories`、`/api/v1/kbases/category-check`；知识库页「范畴」视图。离线快照 `kbCategories` 由磁盘意向性对象直读。


## 知识库动态加卸载与生态管理知识库群（18 种子解耦 + kb_catalog.json，2026-12-17）

- **18 种子静态边界与零改写铁律**：`KRS/KRS_Base/65558.txt` 严格只保留 **18 个静态种子库**（`Bootstrap`、`Constant`、`Service`、`Context`、`Workshop`、`Assist`、`MaterialType`、`Filter`、`SandboxDebug`、`CategoryService` + 8 个生命周期核心库 `KBEntry`、`KBComm`、`KBSync`、`KBDepend`、`KBLoadFlow`、`KBUnloadFlow`、`KBVersion`、`KBPublish`）；其余 **86+ 个业务与调试知识库**全部驻留 `KRS/Data/KB_Registry/kb_catalog.json`（启动期由 `CoreKRSMountAutoCatalogEntries` 内存挂载）。任何动态加卸载、同步、热更新与发布均**禁止改写** `KRS_Base/65558.txt`、`65537.txt`、`65539.txt`。
- **段位与登记表**：
  - 8 个核心生命周期库：`KBEntry_KRS`（66234，`0x570000`）、`KBLoadFlow_KRS`（66238，`0x580000`）、`KBDepend_KRS`（66237，`0x590000`）、`KBComm_KRS`（66235，`0x5A0000`）、`KBSync_KRS`（66236，`0x5B0000`）、`KBVersion_KRS`（66240，`0x5C0000`）、`KBPublish_KRS`（66241，`0x5D0000`）、`KBUnloadFlow_KRS`（66239，`0x5E0000`）；
  - 8 个配套调试库：`KBEntry_Debug_KRS`..`KBPublish_Debug_KRS`（66242..66249，`0x710000..0x780000`，在 `OWNER_LIB_RANK` 中统一排位 `55`）；
  - 自定义分支筛选：通过各库 `branch_filters.txt` / `0x28102` 声明筛选方案（`KBLoadExecuteFilter`、`KBUnloadExecuteFilter`、`KBSyncPrimaryFilter`、`KBSyncRetryInvertFilter`、`KBVersionActionFilter` 等），由 `Bootstrap_Base` 构建期执行 `FilterApplyAllowLoad` 裁决唯一分支。
- **两条关键底层防踩坑红线**：
  1. **归档 `.pi` 的 `UInt 0/1` 与 `0xFF00` 保留槽位（`SI=1/2/3`）撞值**：`ws.sol.archive` 将 `UInt 0/1` 编码为 1 字节 `\x02`/`\x03`（`Out.IsSI == false`），`ServiceEngine.cpp` 必须在 `BaseE.Size <= 4` 时无条件拦截 `SuperIndexToUInt == 1/2/3`（`BSDM`/`Engine`/`ACM`），并在 `LoginElementEnvironmentSearcherFunction` 后立刻调用 `SortElementEnvironmentSearcherFunction` 维持 `SuperIndexSubEES` 二分有序性；新方案 `.pi` 中 0/1 常量参数优先用 `String 0/1 Unlimited Common`。
  2. **`SolutionFactory` 浅共享 `SLPD`/`SLCD` 叶子缓冲**：`CopySolutionLanguageParameterDictionaries` 与 `CopySolutionLanguageContextDictionaries` 默认浅拷贝 `SLM` 叶子指针，构建前必须调用 `BsOwnParameterDictionariesLeaves` / `BsOwnContextDictionariesLeaves` 深拷贝独立持有（且 `BsBindTreeLeavesToParamDict` 释放 `InfoSlot` 前须检查 `InfoSlot.KeySpace == BaseSlot.KeySpace` 防双重释放），否则会污染 `gDbgRoutesEl`/`BSDM` 缓存的 `SLM`（将 `Login` 篡改为 `Common` 并提前释放参数键名）。
- **打包与前后端入口**：
  - `tools/package-service.ps1` 必须同时打包 `KRS\Data\KRS_Solution` 与 **`KRS\Data\KB_Registry`** 并做 `kb_catalog.json` MD5 对账；
  - 宿主 op：`kb.catalog.list`、`kb.catalog.reload`、`kb.lifecycle.specify`、`kb.lifecycle.load`、`kb.lifecycle.unload`、`kb.sync.route`、`kb.sync.pull`、`kb.version.check`、`kb.publish.register`；
  - Web 前端：`GET/POST /api/v1/kbases/lifecycle` + 知识库视图「生命周期」面板 + 离线快照 `kbLifecycle`。
- **验证配方**：
```powershell
python -X utf8 tools/kb_lifecycle_e2e.py       # 6/6 套沙盒生命周期全链路验证
python -X utf8 tools/kb_lifecycle_web_e2e.py   # Web <-> Node <-> 内核守护进程联机验证
python -X utf8 tools/branch_filter_verify.py   # 9/9 自定义分支筛选验证
```


## 前端全局可折叠面板架构与三条布局防踩坑纪律（2026-12-17）

- **症状 → 根因 → 修复**：
  1. **HTML `[hidden]` 属性被显式 `display: flex / inline-flex / grid` 覆盖失效**：为容器或按钮设置 `display: flex` / `inline-flex` / `grid`（尤其行内 `style="display:flex"`）会压过浏览器 UA 的 `[hidden] { display: none }`，导致非激活页签与收折恢复按钮同时堆叠渲染。修复：`web/css/style.css` 顶层强制声明全局 `[hidden] { display: none !important; }`，动态页签使用 `#pane:not([hidden]) { display: flex; }` 而非行内 `display`。
  2. **工作区 `height: 100vh` 未扣除吸顶 `.topbar` 高度导致底部面板溢出视口**：`#view-workspace.is-active` 须设为 `height: calc(100vh - 68px)` 且 `.ide { height: 100%; }`，确保底部诊断栏（`.ide-bottom`）、调试输出台（`#ide-debug-out`）与状态栏（`#ide-status`）始终完整落在首屏视口内。
  3. **右侧悬浮标签坞 `.ide-tabs:focus-within` 点击后常驻展开遮挡右上角按钮**：点击 `.ide-tab` 切换标签后立即调用 `b.blur()` 让标签坞自动缩回 `12px` 边缘导轨（保留键盘 Tab 聚焦展开无障碍支持），同时为工作区顶栏（`.ws-toolbar` / `.sysdbg-toolbar` / `#debug-root > .plug-row:first-child`）预留 `padding-right: 44px` 安全边距。
- **状态记忆与画布重适配**：所有非必需常驻板块统一通过 `window.QAFold`（`localStorage['qa_ui_folds_v1']`）持久化收折偏好，并在切换后触发 `window.dispatchEvent(new Event('resize'))` 及当前激活画布（知识库图谱 / 解决方案流图 / 脚本调试 / 系统调试）自适应重算。
