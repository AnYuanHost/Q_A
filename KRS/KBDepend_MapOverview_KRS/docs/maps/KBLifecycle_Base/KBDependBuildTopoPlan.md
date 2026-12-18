# KBDependBuildTopoPlan

***

映射 `KBDependBuildTopoPlan` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBDependBuildTopoPlan(&UniversalSet, &ElementOrderSet, KBDependBuildTopoPlanFunction);
```

- **功能概述**：递归解析目标知识库在名录中的所有直接与传递前置依赖（A → {B,C} → D），执行三色 DFS 环检测并生成『被依赖者优先、无重复』的线性拓扑挂载序列。
- **归属知识库**：KBDepend_KRS（知识库依赖分析知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：请求加载的根目标知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(1=无环合法,0=缺失或存在环)；[1] planId:UInt（计划句柄）；[2] totalSteps:UInt（拓扑序列长度）

## 映射执行机制与所有权语义

自动跳过已处于挂载态的静态种子库，将拓扑队列暂存于 planId 会话句柄供脚本循环逐项消费。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBDependBuildTopoPlan
InElem
OutElem
Tractable
```
