# KBDependDrainMidPrereqs

***

映射 `KBDependDrainMidPrereqs` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBDependDrainMidPrereqs(&UniversalSet, &UIntSet, KBDependDrainMidPrereqsFunction);
```

- **功能概述**：按拓扑顺序遍历计划中除末尾根目标库以外的所有未挂载中间前置依赖库（含必要远端拉取）并依次完成单库挂载，确保根目标库挂载前全部依赖 100% 就位。
- **归属知识库**：KBDepend_KRS（知识库依赖分析知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  2 槽 ElementOrder：[0] Engine（KRSPollingDrivenZero 或空元素）；[1] PlanId（拓扑计划句柄）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（本次排空并成功挂载的中间前置依赖知识库数量）

## 映射执行机制与所有权语义

支持任意深度多层依赖 DAG，若任一前置库远端同步或挂载失败则立即中止并保留错误现场。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBDependDrainMidPrereqs
( Arg0 Arg1 )
OutElem
Tractable
```
