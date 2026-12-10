# BoolNot

***

映射 `BoolNot` 接受 `BoolSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map BoolNot(&BoolSet, &BoolSet, BoolNotFunction);
```

- **功能概述**：布尔逻辑非映射（对单个 Bool 元素求反）。
- **归属知识库**：内核基础库（Math-Project / Math_Base，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`BoolSet`）槽位结构**：
  BoolSet（单个布尔元素 `A`）
- **值域（`BoolSet`）输出结构**：
  BoolSet（`!A` 布尔结果）

## 映射特点与边界/所有权语义

一元布尔求反算子；在三段论校验链尾用于将「任一规则违例 `AnyBad`」翻转为「推理有效 `RuleValid`」。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
BoolNot
( AnyBadB )
ValidB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AnyBadB Bool 0 Unlimited Common
ValidB Bool 1 Unlimited Login
```
