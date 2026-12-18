# KBEntryReleaseContext

***

映射 `KBEntryReleaseContext` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryReleaseContext(&UniversalSet, &UIntSet, KBEntryReleaseContextFunction);
```

- **功能概述**：释放目标动态知识库在 EES 中占用的独立 SuperIndexSubEES 语境与全部内存意向性对象，并从 CoreKRSDictionaries 移除其内存态登记项。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：待释放语境的目标知识库 ID）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=语境对象与内存登记项已干净释放，0=受保护静态种子库拒绝释放）

## 映射执行机制与所有权语义

硬门控拦截 18 个静态种子库与 KRS_Base（entry=2），仅回收动态扩展库内存资源且不触碰磁盘文件。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryReleaseContext
( Arg0 Arg1 )
OutElem
Tractable
```
