# MapOverviewQuery

***

映射 `MapOverviewQuery` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MapOverviewQuery(&UniversalSet, &ElementOrderSet, MapOverviewQueryFunction);
```

- **功能概述**：在专属映射概述知识库群中沿『映射实体 → 关联概述 → 关联文档手册』意向性网络边检索指定映射，合并实时检索器签名输出其在哪些元素上执行什么任务及手册路径。
- **归属知识库**：MapOverview_KRS（映射概述知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] MapNameStream（UTF-8 字符串流：待查询的映射符号名，如 'SelectIntentionalityObject' 或 'UIntAdd'）
- **值域（`ElementOrderSet`）产出输出元素**：
  5 槽 ElementOrder：[0] ok:UInt(0/1)；[1] mapEntitySI:UInt（映射实体超索引）；[2] overviewSI:UInt（概述实体超索引）；[3] manualSI:UInt（手册实体超索引）；[4] cardJson:Stream（完整概述卡片 JSON 流）

## 映射执行机制与所有权语义

带互斥锁缓存与动态失效机制，同时支持已挂载语境与单文件 merged.txt 意向性图谱解析，单次检索延迟 < 0.5ms。

***

## 案例（`.lan` 问答流图节点模板）

```lan
MapOverviewQuery
( Arg0 Arg1 Arg2 Arg3 Arg4 Arg5 Arg6 Arg7 )
OutElem
Tractable
```
