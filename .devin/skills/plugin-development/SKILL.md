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

## 4. 常见坑

- **槽标签撞值**：质性编号就是槽类型，同一对象内不得用同一编号表达两种语义（历史教训：`CoreKRSDllAddress` 曾被误改为 38 与 `E_Belong_S` 撞值，已还原为 55）。
- **`GetUIntElement(X)` 是单参宏**：取"序中第 i 个元素的 UInt"必须写 `GetUIntElement(GetEleOrder(序, i))`；`GetUIntElement(序, i)` 只会读到第 0 个（MSVC C4002 仅警告）。
- **所有权约定**：`|=` 为引用共享（不释放）、`&=` 为移动转移（由接收方释放）；`Release`/`Zero`/`Destruct` 混用会导致 double-free 或泄漏。**`~Element` 析构会 `delete[] KeySpace`（当 `Size!=0 && KeySpace!=nullptr`）**——手动把 `KeySpace` 指到非自有内存（`string::c_str()`、他对象内部视图）的临时 `Element`，析构时会非法释放堆外内存；用毕必须 `ZeroElement` 置 `{0,nullptr}`。**`|=` 共享进容器槽的元素不得再自行 `ReleaseElement`**——专用 `Release*` 函数会递归释放槽位（如 `ReleaseSolutionLanguageParameterDictionaries` 释放每个 `SLPD_ParameterName` 槽），测试端再 `Release` 同一元素即 double-free；应 `ZeroElement` 置空视图（历史教训：`SolutionMatchRPTFLeafBindTest` 的 `ParamName` 双重释放污染 LFH freelist，导致后续测试中首次堆操作处以 `0xC0000374` 漂移崩溃；`HeapValidate` 对 LFH 内部块不可见）。
- **LTCG 增量链接错乱**：`WholeProgramOptimization` 下增量构建偶发崩溃漂移（同一改动每次崩在不同位置）；遇"不可能崩的位置"崩溃先 `-t:Rebuild` 全量重建再判断。
- **分页结构**：`CoreKRSD_Order`/`CoreKRSM_Order`/`SLNO_Order` 等都是分页表，寻址必须 `Order[i/PageSize][(i%PageSize)*OrderSize+Slot]`。
- **空槽防御**：对可能为空的槽先 `NullElementSetTest` 再 `GetUIntElement`，否则解引用空 KeySpace 崩溃。
- **BOM/编码**：无 BOM 源文件中的中文注释，UTF-8 多字节字符尾字节（如 `。` 的 0x82）是 GBK 引导字节，会被 MSVC 按 CP936 吞掉下一行代码；新文件保存为 UTF-8 with BOM。
