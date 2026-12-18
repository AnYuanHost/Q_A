# UIntPow

***

映射 `UIntPow` 接受 `OrderedPairSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map UIntPow(&OrderedPairSet, &UIntSet, UIntPowFunction);
```

- **功能概述**：在 `OrderedPairSet` 输入元素上对 无符号整数（UInt） 执行「执行映射变换」任务，向 `UIntSet` 输出结果。源码说明：幂：快速幂（指数为 0 得 1；无符号自然溢出语义）。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet|KRSPDZ_UMapSet|ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 无符号整数（UInt））
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 无符号整数（UInt） 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Math_Base.cpp`（函数 `UIntPowFunction`），经内核映射检索器 `KRSPDZ_PMapSet|KRSPDZ_UMapSet|ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
UIntPow
( ArgFirst ArgSecond )
OutElem
Tractable
```
