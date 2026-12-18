# MapOverviewSync

***

映射 `MapOverviewSync` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MapOverviewSync(&ElementOrderSet, &ElementOrderSet, MapOverviewSyncFunction);
```

- **功能概述**：在目标 <Provider>_MapOverview_KRS 知识库中幂等更新指定映射的『映射实体—任务概述—文档手册』三元意向性对象质料槽，并原子持久化至 merged.txt。
- **归属知识库**：MapOverview_KRS（映射概述知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  8 槽 ElementOrder：[0] OverviewKBId:Stream；[1] MapName:Stream；[2] SearcherChannels:Stream；[3] DomainSet:Stream；[4] RangeSet:Stream；[5] DomainElems:Stream；[6] RangeElems:Stream；[7] TaskSummary:Stream
- **值域（`ElementOrderSet`）产出输出元素**：
  4 槽 ElementOrder：[0] ok:UInt(0/1)；[1] mapSI:UInt；[2] overviewSI:UInt；[3] manualSI:UInt

## 映射执行机制与所有权语义

采用临时文件写入 + MoveFileExA(MOVEFILE_WRITE_THROUGH) 原子落位，写后自动刷新内核映射概述索引缓存。

***

## 案例（`.lan` 问答流图节点模板）

```lan
MapOverviewSync
( Arg0 Arg1 Arg2 Arg3 Arg4 Arg5 Arg6 Arg7 )
OutElem
Tractable
```
