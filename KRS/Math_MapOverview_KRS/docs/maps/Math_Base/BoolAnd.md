# BoolAnd

***

映射 `BoolAnd` 接受 `OrderedPairSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map BoolAnd(&OrderedPairSet, &BoolSet, BoolAndFunction);
```

- **功能概述**：布尔逻辑与映射（当且仅当序偶中两个 Bool 分量均为 true 时输出 true）。
- **归属知识库**：内核基础库（Math-Project / Math_Base，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`OrderedPairSet`）槽位结构**：
  OrderedPairSet（`<BoolSet, BoolSet>` 二元布尔序偶）
- **值域（`BoolSet`）输出结构**：
  BoolSet（`A && B` 布尔结果）

## 映射特点与边界/所有权语义

演绎推理（`SyllogismStage2`、`CaseFixtureExpect`、`ParadigmConclusionDerive`）的核心布尔代数算子；无短路副作用，两输入叶均在签出就绪后求值。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
BoolAnd
( CondA CondB )
AndOutB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CondA Bool 1 Unlimited Common
CondB Bool 1 Unlimited Common
AndOutB Bool 0 Unlimited Login
```
