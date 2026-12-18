# SetZeroInBoolMatrix

***

映射 `SetZeroInBoolMatrix` 接受 `TwoUIntPairSet` 为定义域，`BoolMatrixSet` 为值域，C++ 原型定义如下：

```C++
Map SetZeroInBoolMatrix(&TwoUIntPairSet, &BoolMatrixSet, SetZeroInBoolMatrixFunction);
```

- **功能概述**：接收 `TwoUIntPairSet` 定义域元素，围绕 矩阵 执行「清零解绑视图」核心原语任务，并将产出写回 `BoolMatrixSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`TwoUIntPairSet`）作用输入元素**：
  二元有序对元素（OrderedPair，承载 `TwoUInt` 相关双分量输入） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 矩阵）
- **值域（`BoolMatrixSet`）产出输出元素**：
  `BoolMatrix` 类型约束元素（隶属 `BoolMatrixSet` 集合） —— 产出经「清零解绑视图」处理后的 矩阵 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Linear_Algebra.cpp`（函数 `SetZeroInBoolMatrixFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetZeroInBoolMatrix
( ArgFirst ArgSecond )
OutElem
Tractable
```
