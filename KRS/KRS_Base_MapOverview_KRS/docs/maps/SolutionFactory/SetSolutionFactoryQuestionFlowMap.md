# SetSolutionFactoryQuestionFlowMap

***

映射 `SetSolutionFactoryQuestionFlowMap` 接受 `OrderedPairSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SetSolutionFactoryQuestionFlowMap(&OrderedPairSet, &BoolSet, SetSolutionFactoryQuestionFlowMapFunction);
```

- **功能概述**：向解决方案工厂实例绑定目标全局问答流图（QuestionFlowMap）视图。
- **归属知识库**：内核基础库（Solution-Project / SolutionFactory，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`OrderedPairSet`）槽位结构**：
  OrderedPairSet（`<QuestionFlowMap, SolutionFactory>`）
- **值域（`BoolSet`）输出结构**：
  BoolSet

## 映射特点与边界/所有权语义

构建流水线装配算子，浅视图绑定不复制整张全局流图。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SetSolutionFactoryQuestionFlowMap
( QfmView FactoryObj )
BindOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
QfmView String QfmSlot Unlimited Common
FactoryObj String FacSlot Unlimited Common
BindOk Bool 0 Unlimited Login
```
