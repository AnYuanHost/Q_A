# SolutionOverviewSync

***

映射 `SolutionOverviewSync` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionOverviewSync(&ElementOrderSet, &ElementOrderSet, SolutionOverviewSyncFunction);
```

- **功能概述**：在目标解决方案概述知识库 merged.txt 中定位指定方案的『方案实体 ↔ 方案概述 ↔ 脚本手册』三元组，原子更新其角色、前后置参数契约与子任务拆分概述。
- **归属知识库**：Service_KRS（服务知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  8 槽 ElementOrder：[0] OverviewKBId；[1] SolutionStem；[2] SolutionRole；[3] PreSignature；[4] InputElements；[5] OutputElements；[6] TaskSummary；[7] DecompositionFlow
- **值域（`ElementOrderSet`）产出输出元素**：
  4 槽 ElementOrder：[0] ok:UInt(0/1)；[1] solutionEntitySI:UInt；[2] overviewEntitySI:UInt；[3] scriptEntitySI:UInt

## 映射执行机制与所有权语义

采用 .tmp 临时文件刷盘 + MoveFileExA(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) 原子落盘并刷新内存三元缓存。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionOverviewSync
( Arg0 Arg1 )
OutElem
Tractable
```
