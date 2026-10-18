# 04-SolutionBootstrap——字典管理器与捕获编排

`SolutionBootstrap.cpp` 是外围管理层——为匹配引擎提供**多态分页字典**（BSDM）与**挂起节点捕获**（CatchInspire）能力，同时含自举知识库生成（见 05 篇）。

## 模块划分

```
SolutionBootstrap.cpp
├── BootstrapCaptureDictionaries (BCD)     捕获字典：MapInformation→启发信息 分页字典
├── BootstrapSolutionDictionariesManager (BSDM)  解法字典管理器：超索引→<字典,操作表>
├── BootstrapSDMLoginoutDictionaries (BSDMLD)    BSDM 登录/登出暂存队列
├── BootstrapBranchControl*               分支控制：Normal/Login/Logout/Defragment/Release
├── InitializeBootstrapInspireMapInformation   启发信息初始化
├── BootstrapCatchInspire                  挂起节点捕获（遍历 QFMap→查 BSDM）
├── BootstrapConstructSolution             由捕获结果构造 SolutionFactory
└── IntentionalityCreater                  自举知识库（另见 05 篇）
```

## 1. BCD（捕获字典）

| Map | 签名 | 功能 |
|---|---|---|
| `NewBootstrapCaptureDictionaries` | `(&NullElementSet,&NullElementSet)` | 建 BCD（Order+Parameter 4 槽） |
| `LoginBootstrapCaptureDictionaries` | `(&OrderedPairSet,&UIntSet)` | Domain=`<Key,BCD>`→查页登录→Range=槽位地址 |
| `LogoutBootstrapCaptureDictionaries` | `(&OrderedPairSet,&BoolSet)` | Domain=`<Key,BCD>`→查并登出 |
| `SelectBootstrapCaptureDictionaries` | `(&OrderedPairSet,&UIntSet)` | 键查→地址或 `UINT_MAX` |
| `SelectAllBootstrapCaptureDictionaries` | `(&BCD,&ElementOrderSet)` | 返回全部键值序 |
| `ReleaseBootstrapCaptureDictionaries` | `(&NullElementSet,&BCD)` | 释放 |
| `BootstrapCaptureOutTest` | `(&OrderedPairSet,&BoolSet)` | 地址越界判定 |

## 2. BSDM（解法字典管理器）——多态字典

BSDM 的每页槽位是 `<SuperIndex, Dictionaries, DictionariesMap>` 三元组——`DictionariesMap` 是 **6 元素 Map 序**（`BSDMDM_*` 子表），每种字典自带操作实现：

| `BSDMDM_*` 槽 | 语义 |
|---|---|
| 0 `BSDMDM_Read` | 读字典内容 |
| 1 `BSDMDM_NewAddress` | 申请新地址 |
| 2 `BSDMDM_NextAddress` | 下一有效地址 |
| 3 `BSDMDM_ReleaseAddress` | 释放地址 |
| 4 `BSDMDM_OutTest` | 地址越界判定 |
| 5 `BSDMDM_Release` | 字典全释放 |

| Map | 功能 |
|---|---|
| `New/ReleaseBSDMDictionariesManager` | 构造/释放（Parameter 5 槽：PageSize/ExpandSize/End/EmptyNumber/RetainSize） |
| `SelectBSDMDictionariesManager` | 超索引**二分查找**（依赖升序） |
| `LoginBSDMDictionariesManager` | 分页登录（页满扩容、`EmptyNumber` 维护） |
| `LogoutBSDMDictionariesManager` | 登出（释放字典、清空槽位） |
| `Read/Set/Get BSDMDictionariesManager(Dictionaries\|DictionariesMap)` | 读/写槽位的 Dictionaries / DictionariesMap 子字段 |
| `SortBSDMDictionariesManager` | 按超索引**升序**排序（Select 二分的前提） |
| `DefragmentBSDMDictionariesManager` | 空占比超 `RetainSize` 阈值时整理（紧凑化） |
| `RetainBSDMDictionariesManager` | 保留前 N 条——页数按**向上取整**分配（`ceil(End/PageSize)`） |

**已修复关键 bug**：`SortBSDMDictionariesManager` 原为降序（与 Select 二分升序假设矛盾）；`RetainBSDMDictionariesManager` 原为 floor 除法（丢尾页）——均已修正。

## 3. BSDMLD（登录/登出暂存）

BSDM 的批量操作缓冲——先把变更攒在暂存表，分支控制判断后统一提交。

| Map | 功能 |
|---|---|
| `New/Zero/ReleaseBSDMLoginoutDictionaries` | 构造/清零/释放（Order 3 槽/页 + Parameter 3 槽） |
| `LoginBSDMLoginoutDictionaries` | Domain=`<SuperIndex,Dictionaries,DictionariesMap>` 暂存三元组 |
| `BSDMLoginoutDictionariesLogin` | 把暂存表全部条目 `Login` 进 BSDM（`LoginBSDMDictionariesManagerMap` 逐条迁移） |
| `BSDMLoginoutDictionariesLogout` | 从 `BSDMLD_Order` 读暂存条目并 `Logout`（**注意**：访问的是 `BSDMLD_Order` 非 `BSDMLD_Parameter`——已修正） |

## 4. BranchControl（分支控制）

对 BSDMLD 暂存表做状态判定，决定下一步操作分支：

| Map | 判定 | 返回码 |
|---|---|---|
| `BootstrapBranchControlNormalTest` | 无挂起 | `BBC_Normal` |
| `BootstrapBranchControlLoginTest` | 暂存表非空 | `BBC_Login`（原误为 `BBC_Normal`——已修） |
| `BootstrapBranchControlLogoutTest` | 有登出项 | `BBC_Logout` |
| `BootstrapBranchControlDefragmentTest` | 空占比超阈值 | `BBC_Defragment` |
| `BootstrapBranchControlReleaseTest` | 释放标记 | `BBC_Release` |

调用方按返回码走 `BSDMLDLogin`/`BSDMLDLogout`/`Defragment`/`Release` 分支。

## 5. 捕获与构造

```cpp
Map InitializeBootstrapInspireMapInformation(&NullElementSet,&ElementOrderSet,...);
Map ReleaseBootstrapInspireMapInformation(&NullElementSet,&ElementOrderSet,...);
```
启发信息序的构造/释放（含捕获字典、暂存表等子结构）。

```cpp
Map BootstrapCatchInspire(&ElementOrderSet,&ElementOrderSet,BootstrapCatchInspireFunction);
```
**挂起节点捕获**——Domain=`<QuestionFlowMap, BSDM>`：

```
FirstPendingQuestionFlowMapFunction → NodeAddress（首个挂起节点）
while (NodeAddress != UINT_MAX)：
    NextQuestionFlowMapAddress → 下一挂起地址（维护游标）
    ReadQuestionFlowMap(NodeAddress, Domain[0]=QFMap) → Node    // ★ 已修：原误用 Domain[1]=BSDM
    Range[0] |= Node                                            // 输出捕获节点
    if (OutTest) → ReleaseAddress + continue
    Range[1] = <字典信息>                                       // 输出关联启发信息
```

返回 `Range = <Node, SolutionInformation>` 序偶——捕获的挂起节点 + 关联解法信息。

```cpp
Map BootstrapConstructSolution(&ElementOrderSet,&NullElementSet,BootstrapConstructSolutionFunction);
```
由捕获结果构造 `SolutionFactory`——Domain=`<Node, SolutionInformation>`：

```
QuestionOrder = 1 元素序；QuestionOrder[0] |= Domain[0]（节点）  // ★ 已修：原空序直接传入
SetSolutionFactoryMatchMap(QuestionOrder, Factory)
SetSolutionFactorySolutionInformation(Domain[1], Factory)
SolutionFactoryCopyParameterInformation → 参数拷贝
NormalInformation(SL_MapParameter) → 参数字典规格化
GetSolutionFactoryMatchMap → 回收 QuestionOrder
ReleaseSolutionFactory → 释放工厂（解经 GetSolution 另取）
```

## 6. 已修复的关键缺陷（历史参考）

| 位置 | 原缺陷 | 修复 |
|---|---|---|
| `SortBSDM` | `less(a_j,a_k)` 降序 | `less(a_k,a_j)` 升序（与 Select 二分一致） |
| `RetainBSDM` | `AimSize/PageSize` floor 丢尾页 | `(AimSize+PageSize-1)/PageSize` 向上取整 |
| `BSDMLDLogin` | 第二次误调 `SetBSDMDictionaries` | 改 `SetBSDMDictionariesMap` |
| `BSDMLDLogout` | `BSDMLD_Parameter` 当序容器 | `BSDMLD_Order` |
| `BranchControlLoginTest` | 挂起表非空返 `BBC_Normal` | `BBC_Login` |
| `BootstrapCatchInspire` | `ReadQuestionFlowMap(Domain[1]=BSDM)` | `Domain[0]=QFMap` |
| `BootstrapConstructSolution` | `QuestionOrder` 空序不设节点 | `QuestionOrder[0] \|= Domain[0]` |

## 7. 典型用法

```cpp
Element BCD;
NewBootstrapCaptureDictionariesFunction(EmptyElement, BCD);

Element BSDM;
NewBootstrapSolutionDictionariesManagerFunction(EmptyElement, BSDM);

Element BSDMLD;
NewBootstrapSDMLoginoutDictionariesFunction(EmptyElement, BSDMLD);

// 捕获：Domain=<QFMap, BSDM>
Element CatchDomain;
NewOrderedPairFunction(EmptyElement, CatchDomain);
GetEleOrder(CatchDomain, 0) |= QFMap;
GetEleOrder(CatchDomain, 1) |= BSDM;
Element CatchResult;
BootstrapCatchInspireFunction(CatchDomain, CatchResult);
// CatchResult = <捕获节点, 解法信息>

// 构造解工厂
Element Factory;
BootstrapConstructSolutionFunction(CatchResult, Factory);
```
