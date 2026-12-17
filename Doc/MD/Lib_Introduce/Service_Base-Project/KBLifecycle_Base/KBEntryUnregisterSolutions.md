# KBEntryUnregisterSolutions

***

映射 `KBEntryUnregisterSolutions` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryUnregisterSolutions(&UniversalSet, &ElementOrderSet, KBEntryUnregisterSolutionsFunction);
```

- **功能概述**：在知识库卸载或热更新前，按该库私域超索引段 [ISIOffset, ISIOffset+0xFFFF] 从全局自举启发字典（BSDM）中干净摘除其注册的全部解决方案。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  2 槽 ElementOrder：[0] Engine（KRSPollingDrivenZero 引擎元素或空元素）；[1] KBId:Stream
- **值域（`ElementOrderSet`）产出输出元素**：
  2 槽 ElementOrder：[0] ok:UInt(0/1)；[1] detachedCount:UInt（从 BSDM 摘除的方案条目数）

## 映射执行机制与所有权语义

调用 BootstrapDetachInspireSolutions 精确释放该库所属 BEPD/SMIMD 条目，防止卸载后命中悬空方案。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryUnregisterSolutions
( Arg0 Arg1 )
OutElem
Tractable
```
