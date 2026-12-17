# KBDependReleasePlan

***

映射 `KBDependReleasePlan` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBDependReleasePlan(&UniversalSet, &UIntSet, KBDependReleasePlanFunction);
```

- **功能概述**：在拓扑加载流水线收尾阶段销毁临时依赖分析计划缓冲区，释放内存会话资源。
- **归属知识库**：KBDepend_KRS（知识库依赖分析知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] PlanId（4B UInt 或数字字符串流：待回收的计划句柄）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=成功释放，0=句柄不存在）

## 映射执行机制与所有权语义

幂等清理 gLcTopoPlans 映射表条目。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBDependReleasePlan
( Arg0 Arg1 )
OutElem
Tractable
```
