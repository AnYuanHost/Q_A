# BoolOr

***

映射 `BoolOr` 接受 `OrderedPairSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map BoolOr(&OrderedPairSet, &BoolSet, BoolOrFunction);
```

- **功能概述**：布尔逻辑或映射（序偶中任一 Bool 分量为 true 时输出 true）。
- **归属知识库**：内核基础库（Math-Project / Math_Base，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`OrderedPairSet`）槽位结构**：
  OrderedPairSet（`<BoolSet, BoolSet>` 二元布尔序偶）
- **值域（`BoolSet`）输出结构**：
  BoolSet（`A || B` 布尔结果）

## 映射特点与边界/所有权语义

与 `BoolAnd`、`BoolNot` 共同构成功能完备的命题逻辑布尔代数基（`SyllogismStage2` 六条三段论违规规则汇总即由级联 `BoolOr` 完成）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
BoolOr
( CondA CondB )
OrOutB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CondA Bool 0 Unlimited Common
CondB Bool 1 Unlimited Common
OrOutB Bool 0 Unlimited Login
```
