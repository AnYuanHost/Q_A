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
