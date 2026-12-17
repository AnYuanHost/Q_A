# RandomUniformRealInRange

***

映射 `RandomUniformRealInRange` 接受 `DoublePairSet` 为定义域，`DoubleSet` 为值域，C++ 原型定义如下：

```C++
Map RandomUniformRealInRange(&DoublePairSet, &DoubleSet, RandomUniformRealInRangeFunction);
```

- **功能概述**：接收 `DoublePairSet` 定义域元素，围绕 `RandomUniformRealInRange` 目标数据元素 执行「执行映射变换」核心原语任务，并将产出写回 `DoubleSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`DoublePairSet`）作用输入元素**：
  二元有序对元素（OrderedPair，承载 `Double` 相关双分量输入） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `RandomUniformRealInRange` 目标数据元素）
- **值域（`DoubleSet`）产出输出元素**：
  8 字节双精度浮点元素（double，IEEE-754 Size=8） —— 产出经「执行映射变换」处理后的 `RandomUniformRealInRange` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Math_Base.cpp`（函数 `RandomUniformRealInRangeFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
RandomUniformRealInRange
( ArgFirst ArgSecond )
OutElem
Tractable
```
