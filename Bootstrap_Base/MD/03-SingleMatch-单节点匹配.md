# 03-SingleMatch——单节点匹配器

`SingleMatch.cpp` 是**轻量级**匹配模块——当父任务只是问题流图中**单个挂起节点**时，用它替代完整的 `SolutionMatch` 分层匹配。复杂度 `O(节点数)` 线性扫描，无需构建 SMIO/SMMO/SMMAO/SLMIO 分层结构。

## 与 SolutionMatch 的取舍

| | `SolutionMatch` | `SingleMatch` |
|---|---|---|
| 父任务形态 | 多节点连通子图 | 单节点 |
| 前置结构 | SMIO+SMMO+SLMIO+SMMAO 全链 | 无 |
| 枚举 | 组合×排列 | 逐个节点 |
| 参数绑定 | SMPP 引用计数+回滚 | 同 SMPP（复用 `SMFRMFRecursionParameterTest`） |
| 入口 | `SolutionMatchFactoryMain` | `SingleMatchMain` |

## 数据结构

### `SingleMatch`（SM·5 槽）

| 槽 | 常量 | 类型 | 说明 |
|---|---|---|---|
| 0 | `SM_QuestionFlowMap` | QFMap | 目标问题流图 |
| 1 | `SM_NodeAddress` | UInt | 挂起节点地址（`UINT_MAX`=未设→`SingleMatchMain` 直接 `false`） |
| 2 | `SM_SolutionManager` | `SolutionLanguageExplainManager` | 解法语言管理器（含 `SL_FirstMap` 节点序 + `SL_MapParameter` 参数字典） |
| 3 | `SM_ParameterPackage` | SMPP | 参数绑定包 |
| 4 | `SM_Result` | SMR | 输出结果 |

### `SingleMatchResult`（SMR·2 槽）

| 槽 | 常量 | 类型 | 说明 |
|---|---|---|---|
| 0 | `SMR_SolutionIndex` | UInt | 命中解节点在 `SL_FirstMap` 的索引（`UINT_MAX`=未命中） |
| 1 | `SMR_ParameterPackage` | SMPP | 共享引用 `SM_ParameterPackage`（绑定终态） |

## Map API

### 构造与生命周期

```cpp
Map NewSingleMatch(&NullElementSet, &NullElementSet, NewSingleMatchFunction);
```
建 5 槽 SM 序——`SM_NodeAddress` 初始 `UINT_MAX`、`SM_ParameterPackage` 建空 SMPP、`SM_Result` 建 `SMR`（SolutionIndex=UINT_MAX）。

```cpp
Map ReleaseSingleMatch(&NullElementSet, &SingleMatch, ReleaseSingleMatchFunction);
```
逐槽释放：`NodeAddress`（UInt）→ `SM_ParameterPackage`（SMPP 全释放）→ `SM_Result.SMR_SolutionIndex`（UInt）→ `SM_Result` 序 → SM 序。

### 装配

```cpp
Map SetSingleMatchQuestionFlowMap   (&QuestionFlowMap, &SingleMatch, ...);   // |= 引用
Map SetSingleMatchNodeAddress       (&UIntSet, &SingleMatch, ...);          // &= 转移所有权
Map SetSingleMatchSolutionManager   (&SolutionLanguageExplainManager, &SingleMatch, ...); // |= 引用
Map SetSingleMatchParameterPackage  (&SolutionMatchParameterPackage, &SingleMatch, ...);  // |= 引用
Map GetSingleMatchResult            (&SingleMatch, &NullElementSet, ...);   // Range &= SM_Result
```

**注意**：`SetSingleMatchNodeAddress` 用 `&=`——把调用方的 UInt 元素所有权转给 SM（调用方变量失效）；其它 `Set*` 用 `|=` 共享引用。

### 匹配核心

```cpp
Map SingleMatchSelectCandidate(&OrderedPairSet, &UIntSet, ...);
```
Domain = `<TestNodeMapInformation, SolutionManager>`——线性扫 `SL_FirstMap.SLNO_Order` 页×槽找 `MapInformation` 相等的节点 → Range=SLNO 索引或 `UINT_MAX`。仅做**类型初筛**（不验参数）。

```cpp
Map SingleMatchParameterTest(&ElementOrderSet, &BoolSet, ...);
```
薄封装：直接把 Domain 转发 `SMFRMFRecursionParameterTest`（RPTF）。Domain = `RPTF_OrderSize=5` 槽序 `<TestOrder, AimOrder, ParameterPackage, AimParameter, TestNumber>` → Range=Bool（参数一致绑定）。

```cpp
Map SingleMatchMain(&SingleMatch, &BoolSet, SingleMatchMainFunction);
```
**主入口**——完整匹配流程：

```
若 SM_NodeAddress == UINT_MAX → Range=false, 返回
ReadQuestionFlowMap(SM_NodeAddress, SM_QuestionFlowMap) → TestNode
对 SL_FirstMap 每节点 AimNode（线性扫 SLNO 页×槽）：
    ① ElementEqual(TestNode.MapInformation, AimNode.MapInformation)    // 类型初筛
    ② SingleMatchParameterTest(TestNode.DomainTree, AimNode.DomainTree) // 参数树绑定+一致性
    ③ SingleMatchParameterTest(TestNode.RangeTree,  AimNode.RangeTree)
    三者全过 → SMR_SolutionIndex = midI; SMR_ParameterPackage |= SMPP; Range=true, break
全失败 → Range=false
```

## 参数绑定约定

- 参数树叶子 = `OrderedPair` 但 `Size=0`（`GetEleOrderSize==0` 视为叶子）：`[0]`=值、`[1]`=参数名
- 空槽→绑定（拷值进 `SMPP.SMPP_Dictionaries` 对应槽 + `SMPP_ParameterNumber[i]=1`）
- 占槽→等值计数 `++`，异值→`Range=false`（不修改字典）
- 调用方先用 `ConstructSolutionMatchParameterPackageDictionaries(SL_MapParameter, SMPP)` 初始化绑定包

## 典型用法

```cpp
Element SM;
NewSingleMatchFunction(EmptyElement, SM);

SetSingleMatchQuestionFlowMapFunction(QFMap, SM);
SetSingleMatchSolutionManagerFunction(SolutionManager, SM);

// 参数绑定包：从解管理器的 SL_MapParameter 建 SMPP
Element SMPP;
NewSolutionMatchParameterPackageFunction(EmptyElement, SMPP);
ConstructSolutionMatchParameterPackageDictionariesFunction(
    GetEleOrder(SolutionManager, SL_MapParameter), SMPP);
SetSingleMatchParameterPackageFunction(SMPP, SM);

// 挂起节点地址
Element NodeAddr;
NewUIntElementFunction(EmptyElement, NodeAddr);
GetUIntElement(NodeAddr) = PendingNodeAddress;
SetSingleMatchNodeAddressFunction(NodeAddr, SM);

// 匹配
Element Result;
NewBoolElementFunction(EmptyElement, Result);
SingleMatchMainFunction(SM, Result);

if (GetBoolElement(Result)) {
    Element SMR;
    GetSingleMatchResultFunction(SM, SMR);
    unsigned int HitIndex = GetUIntElement(GetEleOrder(SMR, SMR_SolutionIndex));
    // HitIndex = SL_FirstMap 中匹配到的解节点索引
}
```

## 测试

`Code_Test::SingleMatchBaseTest`（`SingleMatch.cpp` 末尾）——基础冒烟：`NodeAddress=UINT_MAX` 边界 → `SingleMatchMain` 应返回 `false`（PASS）。

完整用例需构造真实 `QuestionFlowMap`（挂起节点含 `MapInformation`/`DomainTree`/`RangeTree`）+ `SolutionLanguageExplainManager`（`SL_FirstMap` 含节点序、`SL_MapParameter` 含 SLPD 参数字典）——见 [07-测试指南](07-测试指南.md)。
