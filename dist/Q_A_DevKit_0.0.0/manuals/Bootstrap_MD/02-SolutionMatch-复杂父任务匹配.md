# 02-SolutionMatch——复杂父任务匹配引擎

`SolutionMatch.cpp` 是核心模块——把解的 `SL_FirstMap`（多节点解法图）在目标 `QuestionFlowMap` 中做**分层子图同构枚举**。

## 匹配管线（设计意图）

```
①  CalculateSolutionMapMatchOrder          扫 QFMap pending 节点 → 按 MapInformation 分桶（SMMO）
②  SolutionNodeOrderCalculateMatchInformationOrder
                                            解图节点按 MapInformation 分组（首层入口）
③  RecursionCalculateSolutionLevelMatchInformationOrder
                                            沿 AddNode 后继逐层扩展 → SLMIO（分层序）
④  ConstructSMRPAddressOrder               每层建 SMMAO 游标（Offset/SOffset/Address 三元组）
⑤  SolutionMatchFactoryMain                SMFRMFirstLevelTest（首层参数预检）
    └─ SolutionMatchFactoryRecursionMatch  逐层递归：
         SMFRMFirstLevelAddress            建本层游标
         SMFRMFLevelAddressCalculate       沿上一层选中节点的 PostQuestionOrder 算本层候选地址
         SMFRMFLinkTest                    校验层间链接与候选地址一致性
         SMFRMFParameterTest               参数树递归比对 + 绑定/计数/回滚
         SMFRMNextLevelAddress             推进排列游标（next_permutation 变体）
         SMFRMFLevelAddressFirstTest       检测游标回卷（枚举耗尽）
```

## 核心 Map 参考

### 构造/生命周期

| Map | 签名 | 功能 |
|---|---|---|
| `NewSolutionMatchInformationOrder` | `(&NullElementSet,&NullElementSet)` | 建 SMIO 外壳（Order 空序 + End=0） |
| `SolutionNodeOrderCalculateMatchInformationOrder` | `(&SolutionLanguageNodeOrder,&SolutionMatchInformationOrder)` | 把 SLNO 入口节点按 MapInformation 分组——统计+分组+回填 |
| `SolutionMatchInformationOrderToInformation` | `(&SolutionMatchInformationOrder,&NullElementSet)` | 序列化 SMIO → Range 字节流 |
| `InformationToSolutionMatchInformationOrder` | `(&ElementOrderSet,&SolutionMatchInformationOrder)` | 反序列化字节流 → SMIO |
| `SelectSolutionMatchInformationOrder` | `(&OrderedPairSet,&UIntSet)` | Domain=`<MapInformation,SMIO>` → Range=组索引或 `UINT_MAX` |
| `ReleaseSolutionMatchInformationOrder` | `(&NullElementSet,&SolutionMatchInformationOrder)` | 释放全部组元素 |

### SMMO（图侧哈希桶）

| Map | 签名 | 功能 |
|---|---|---|
| `NewSolutionMapMatchOrder` | `(&NullElementSet,&NullElementSet)` | 建 SMMO（Order 空 + Parameter 5 槽） |
| `ConstructSolutionMapMatchOrder` | `(&SolutionMapInformationManager,&SolutionMapMatchOrder)` | 从 SMIM 参数建 SMMO |
| `SelectSolutionMapMatchOrder` | `(&OrderedPairSet,&UIntSet)` | Domain=`<MapInformation,SMMO>` → 哈希探测→Range=页内地址或哨兵 |
| `SolutionMapMatchOrderOutTest` | `(&OrderedPairSet,&BoolSet)` | Domain=`<UInt,SMMO>` → `Address >= PageSize*PageNumber` 判越界 |
| `CalculateSolutionMapMatchOrder` | `(&QuestionFlowMap,&SolutionMapMatchOrder)` | 两遍扫描：tractable→pending 节点按 MapInformation 分桶 |
| `Zero/Destruct/Release` 系列 | — | 状态清零/字段清/全释放 |

### SMMAO（匹配游标——组合×排列枚举器）

| Map | 签名 | 功能 |
|---|---|---|
| `NewSolutionMapMatchAddressOrder` | `(&NullElementSet,&NullElementSet)` | 建外壳（Order 空 + End=0） |
| `ConstructSolutionMapMatchAddressOrder` | `(&SolutionMatchInformationOrder,&SolutionMapMatchAddressOrder)` | 按 SMIO 建组（Number/AddressOrder 三元组槽位） |
| `ConstructFirstSolutionMapMatchAddressOrder` | `(&NullElementSet,&SolutionMapMatchAddressOrder)` | 游标初始化（Offset=SOffset=序号、Address=0） |
| `NextSolutionMapMatchAddressOrder` | `(&OrderedPairSet,&SolutionMapMatchAddressOrder)` | Domain=`<SMIO,SMMO>` → 混合进制推进（SOffset 排列耗尽→进位→Offset 组合推进） |
| `SolutionMapMatchAddressOrderStartTest` | `(&SolutionMapMatchAddressOrder,&BoolSet)` | 检测全组 SOffset=序号且 Offset=序号（初始态=枚举耗尽回卷） |
| `CalculateSolutionMapMatchAddressOrderAddress` | `(&OrderedPairSet,&SolutionMapMatchAddressOrder)` | 把 Offset 转成实际 QFMap 地址填入 Address |
| `SolutionMapMatchAddressOrderMatchFirstTest` | — | 首层专用回卷检测 |
| `Zero/Release` 系列 | — | 清零/释放 |

### SLMIO（分层匹配信息序）

| Map | 签名 | 功能 |
|---|---|---|
| `New/Construct/Put/Get/Read` 系列 | — | SLMIO 槽位操作（按层索引 SMIO） |
| `RecursionCalculateSolutionLevelMatchInformationOrder` | `(&OrderedPairSet,&NullElementSet)` | Domain=`<Solution,LastOrder(SMMAO)>`——沿上一层槽位 SOffset→AddNode→PostOrder 递归构建下一层 SMIO |
| `CalculateSolutionLevelMatchInformationOrder` | `(&OrderedPairSet,&SolutionLevelMatchInformationOrder)` | 入口：从首层起递归全层 |
| `ReleaseSolutionLevelMatchInformationOrder` | `(&NullElementSet,&SolutionLevelMatchInformationOrder)` | 逐层释放 |

### SMPP/SMRP/SMIM2/SMIMD

| Map | 签名 | 功能 |
|---|---|---|
| `NewSolutionMatchParameterPackage` | `(&NullElementSet,&NullElementSet)` | 建 4 槽序（Dictionaries/Context/ParameterNumber/预留） |
| `ConstructSolutionMatchParameterPackageDictionaries` | `(&SLPD,&SMPP)` | 拷参数字典 + 建 ParameterNumber 清零序 |
| `ReleaseSolutionMatchParameterPackage` | `(&NullElementSet,&SMPP)` | 释放 |
| `NewSolutionMatchResultPackage` | `(&NullElementSet,&NullElementSet)` | 建 2 槽 SMR 序 |
| `ConstructSMRPAddressOrder` | `(&SMIM2,&SMRP)` | 按 SLMIO 层数建每层 SMMAO（首层用 FirstLevelInformation） |
| `ConstructSMRPParameterDictionaries` | `(&SLPD,&SMRP)` | 转调 `ConstructSMPPDictionaries` 填 SMRP.ParameterPackage |
| `ReleaseSolutionMatchResultPackage` | — | 释放 |
| `NewSolutionMatchInformationManager` | `(&NullElementSet,&NullElementSet)` | 建 SMIM2（SolutionManager/FirstLevel/LevelInformation） |
| `Set/Get SMIM2` 系列 | — | 槽位读写 |
| `NewSolutionMatchInformationManagerDictionaries` | — | 建 SMIMD（超索引→SMIM2 分页字典） |
| `SMIMD Login/Logout/Sort/Select/Defragment/Read/Get/Put` | — | 分页字典全操作（`Select` 内含二分，先 Sort 再查） |
| `SMIMDToInformation`/`InformationToSMIMD` | — | 序列化/反序列化 |

### SMF（工厂与主匹配）

| Map | 签名 | 功能 |
|---|---|---|
| `NewSolutionMatchFactory` | `(&NullElementSet,&NullElementSet)` | 建 4 槽 SMF 序 |
| `SetSolutionMatchFactory*` | `(&X,&SMF)` | 填 `QuestionFlowMap`/`MatchInformation`/`FirstLevel`（SMMAO） |
| `ConstructSolutionMatchFactoryResult` | `(&NullElementSet,&SMF)` | 建 SMRP（按 SLMIO 层数 + 参数字典） |
| `GetSolutionMatchFactoryResult` | `(&SMF,&NullElementSet)` | Range=SMRP 引用 |
| `SMFRMFirstLevelTest` | `(&ElementOrderSet,&BoolSet)` | 首层参数预检：对 FirstLevel 每槽做 DomainTree+RangeTree 的 RPTF |
| `SolutionMatchFactoryRecursionMatch` | `(&ElementOrderSet,&BoolSet)` | 逐层递归匹配——检查结果→递归下一层/末层返回→耗尽返回 false |
| `SolutionMatchFactoryMain` | `(&SMF,&BoolSet)` | 总入口：先 `SMFRMFirstLevelTest`，再 `RecursionMatch` 从 floor=0 起 |

### SMFRMF 内部子函数（域 Domain 定义）

| Map | 功能 |
|---|---|
| `SMFRMFirstLevelAddress` | 从 `MatchInformation.SLMIO_Order[floor]` 建本层 SMMAO 游标 |
| `SMFRMNextLevelAddress` | 推进本层游标（组内排列 next_permutation） |
| `SMFRMFLevelAddressFirstTest` | 检测回卷（所有 SOffset 回 identity） |
| `SMFRMFLevelAddressCalculate` | 沿上一层游标选中节点的 `PostQuestionOrder`（平铺 2N 序：偶=地址、奇=链接信息）填本层 Address |
| `SMFRMFLinkTest` | 层间链接一致性：对每个上一层选中节点，其后继在本层的候选组中且 Address 匹配 |
| `SMFRMFRecursionParameterTest` | 参数树递归比对：叶子→SLPD 查字典→空槽绑定（拷贝+计数=1）；占槽→等值计数++，异值→false；非叶→同构递归 |
| `SMFRMRecursionReturn` | 回滚：按 `ParameterEnd` 走树、计数--、计数归零释放字典槽 |
| `SMFRMFParameterTest` | 对 `MatchAddress` 游标的每槽节点：DomainTree+RangeTree 双测；失败按 `RangeTestState` 回滚已绑参数 |

## 关键算法：参数绑定与回滚

参数树叶子 = `OrderedPair`（`Size=0`）：`[0]`=值、`[1]`=参数名。
- `RPTF` 叶子：查 `SMPP.SMPP_Dictionaries`（SLPD）→ 空槽→绑定（拷值+计数=1）；占槽→等值则计数++，异值→`Range=false`
- `RR`（RecursionReturn）：从 `RR_ParameterEnd`（=当前层绑定总数）反向走树——每叶子 `RR_ParameterNumber++`、对应槽计数--、归零释放——实现"撤销栈"

## 枚举语义：SMMAO 游标

`NextSolutionMapMatchAddressOrder` 的推进逻辑（混合进制计数器）：

1. 对组 `midI`：找最右可交换的 `SOffset` 逆序对（`SOffset[j-1]<SOffset[j]`）→ 交换 + 反转后缀 = `next_permutation`
2. 若该组排列耗尽（`midJ==0`）→ 重置为 identity → 进位到 `midI+1`
3. 所有组都耗尽 → 进位到 `Offset`（组合基址推进：`Offset[j]++`，约束 `Offset[j] < QuestionFlowMapMatchEnd + j`）
4. `Offset` 也耗尽 → `SMMAOStartTest` 检测回卷（全组回到 `Offset=j,SOffset=j`）→ 枚举终止

**总枚举量** = `∏_组 C(bucket_size, Number) × Number!`（组合×排列独立相乘）。

## 注意事项

- `PostQuestionOrder` 是**平铺 2N 序**（偶数=后继地址、奇数=链接信息）——所有遍历必须 `midK+=2` 且读 `PostQuestionOrder[midK]`
- `ReadQuestionFlowMap` 对 `UINT_MAX` 地址会越界——调用前必须判 `NodeAddress != UINT_MAX`
- `SelectSolutionMapMatchOrder` 的 `% PageSize` 探测依赖 `PageSize != 0`
- `throw ExcElement`（空 Element）是异常信号——调用方需 `try { ... } catch (Element&) { ... }`
