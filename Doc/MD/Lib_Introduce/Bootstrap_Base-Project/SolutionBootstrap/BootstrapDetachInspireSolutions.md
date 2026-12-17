# BootstrapDetachInspireSolutions

***

映射 `BootstrapDetachInspireSolutions` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapDetachInspireSolutions(&ElementOrderSet, &UIntSet, BootstrapDetachInspireSolutionsFunction);
```

- **功能概述**：在知识库动态卸载或在线热更新时，将归档超索引落在 [BeginSI, EndSI] 区间内的所有解决方案从自举字典（BSDM）及分支表里干净移除。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  2 槽 OrderedPair / ElementOrder：[0] BeginSI:UInt（起始超索引）；[1] EndSI:UInt（结束超索引）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（从 BSDM 各字典页中成功摘除并释放的解决方案条目数）

## 映射执行机制与所有权语义

安全释放关联缓存页，保障热更新重载新版 merged.txt 后立即命中新版方案流图。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapDetachInspireSolutions
( Arg0 Arg1 )
OutElem
Tractable
```
