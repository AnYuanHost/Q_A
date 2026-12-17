# KBDependCheckReverseRefs

***

映射 `KBDependCheckReverseRefs` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBDependCheckReverseRefs(&UniversalSet, &ElementOrderSet, KBDependCheckReverseRefsFunction);
```

- **功能概述**：扫描全部当前已挂载的知识库，统计有多少个活动上游知识库直接依赖目标库，用于卸载前阻断（409）或级联卸载决策。
- **归属知识库**：KBDepend_KRS（知识库依赖分析知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：拟卸载的目标知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] activeDependentCount:UInt（当前已挂载且依赖本库的上游库数量）；[1] firstDependentKBId:Stream；[2] isSeedProtected:UInt(0/1)

## 映射执行机制与所有权语义

同时检查 DependKBIds 符号列表与 AnchorUid 数值依赖表，确保零漏判。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBDependCheckReverseRefs
( Arg0 Arg1 )
OutElem
Tractable
```
