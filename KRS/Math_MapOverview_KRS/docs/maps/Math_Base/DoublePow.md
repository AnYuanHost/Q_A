# DoublePow

***

映射 `DoublePow` 接受 `OrderedPairSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map DoublePow(&OrderedPairSet, &UniversalSet, DoublePowFunction);
```

- **功能概述**：双精度浮点幂运算映射（计算 `base ^ exp`）。
- **归属知识库**：内核基础库（Math-Project / Math_Base，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`OrderedPairSet`）槽位结构**：
  OrderedPairSet（`<DoubleSet, DoubleSet>`：`[0]` 底数，`[1]` 指数）
- **值域（`UniversalSet`）输出结构**：
  DoubleSet（64 位双精度幂结果）

## 映射特点与边界/所有权语义

底层调用 `std::pow`，供 `MathDoublePow.lan` 方案直接封装为可复用数学子任务。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
DoublePow
( BaseD ExpD )
PowOutD
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
BaseD Double 2.0 Unlimited Common
ExpD Double 8.0 Unlimited Common
PowOutD Double 0.0 Unlimited Login
```
