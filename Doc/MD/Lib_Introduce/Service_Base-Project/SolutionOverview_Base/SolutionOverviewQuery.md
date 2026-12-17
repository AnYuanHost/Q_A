# SolutionOverviewQuery

***

映射 `SolutionOverviewQuery` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionOverviewQuery(&UniversalSet, &ElementOrderSet, SolutionOverviewQueryFunction);
```

- **功能概述**：从解决方案概述意向性网络检索指定方案的三元互链对象，返回其所属知识库、角色分类、前置输入参数元素与后置输出元素契约、任务概述、后置图分层拆分流程、所调用原子映射与派生子方案及脚本/手册路径。
- **归属知识库**：Service_KRS（服务知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] SolutionStem（解决方案名称或脚本文件名字符串流，大小写不敏感，如 'CalcEval'、'KBLoadMain'、'UIntAdd'）
- **值域（`ElementOrderSet`）产出输出元素**：
  5 槽 ElementOrder：[0] found:UInt(0/1)；[1] solutionEntitySI:UInt；[2] overviewEntitySI:UInt；[3] scriptEntitySI:UInt；[4] detailJson:Stream

## 映射执行机制与所有权语义

结合 SolutionOverview_KRS 三元索引与磁盘脚本/名录挂载状态做实时对齐。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionOverviewQuery
InElem
OutElem
Tractable
```
