# KBEntryLoadIntentionality

***

映射 `KBEntryLoadIntentionality` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryLoadIntentionality(&UniversalSet, &ElementOrderSet, KBEntryLoadIntentionalityFunction);
```

- **功能概述**：将目标知识库 merged.txt（或字典文件）中的全部意向性对象装载至新建的独立 SuperIndexSubEES 语境，并初始化其超索引分配管理器与区间目录映射。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：已完成登记项分配的目标知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] contextSI:UInt（分配并挂载成功的 SubEES 语境超索引）；[2] objectCount:UInt

## 映射执行机制与所有权语义

内部驱动 CoreKRSEnsureKRSContextDependFirst 按依赖拓扑挂载并自动登记 [ISIOffset, ISIOffset+0xFFFF] 私域段路径。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryLoadIntentionality
( Arg0 Arg1 )
OutElem
Tractable
```
