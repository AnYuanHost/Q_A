# MapSearcherEnum

***

映射 `MapSearcherEnum` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MapSearcherEnum(&UniversalSet, &ElementOrderSet, MapSearcherEnumFunction);
```

- **功能概述**：实时扫描内核内存中的 KRSPDZ_MapSearcher、KRSPDZ_PMapSet、KRSPDZ_UMapSet 与 ESM_Lib_Manage 四大映射检索器，并通过 Map* 的 Set* 指针反查还原每个映射的定义域与值域元素集合。
- **归属知识库**：MapOverview_KRS（映射概述知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] FilterStream（UTF-8 字符串流：检索器过滤名 'all' / 'krspdz' / 'pmap' / 'umap' / 'esm'，空元素默认 'all'）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] totalMaps:UInt（命中映射总数）；[2] itemsJson:Stream（含各映射符号名、真实 C++ DomainSet/RangeSet 与所属检索器通道的 JSON 流）

## 映射执行机制与所有权语义

只读遍历四大检索器内存结构与静态集合地址字典，不夺取任何 Map* 或 UMS 视图所有权，线程安全。

***

## 案例（`.lan` 问答流图节点模板）

```lan
MapSearcherEnum
( Arg0 Arg1 Arg2 Arg3 Arg4 Arg5 Arg6 Arg7 )
OutElem
Tractable
```
