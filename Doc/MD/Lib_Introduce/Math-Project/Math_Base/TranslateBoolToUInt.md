# TranslateBoolToUInt

***

映射 `TranslateBoolToUInt` 接受 `TwoUIntPairSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map TranslateBoolToUInt(&TwoUIntPairSet, &BoolSet, TranslateBoolToUIntFunction);
```

- **功能概述**：接收 `TwoUIntPairSet` 定义域元素，围绕 无符号整数（UInt） 执行「跨语境转译」核心原语任务，并将产出写回 `BoolSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`TwoUIntPairSet`）作用输入元素**：
  二元有序对元素（OrderedPair，承载 `TwoUInt` 相关双分量输入） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 无符号整数（UInt））
- **值域（`BoolSet`）产出输出元素**：
  1 字节 Bool 元素（true=成功完成/满足 无符号整数（UInt） 判定条件，false=未命中或不满足）

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Math_Base.cpp`（函数 `TranslateBoolToUIntFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
TranslateBoolToUInt
( ArgFirst ArgSecond )
OutElem
Tractable
```
