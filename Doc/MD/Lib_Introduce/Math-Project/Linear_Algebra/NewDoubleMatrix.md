# NewDoubleMatrix

***

映射 `NewDoubleMatrix` 接受 `TwoIntPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map NewDoubleMatrix(&TwoIntPairSet, &NullElementSet, NewDoubleMatrixFunction);
```

- **功能概述**：接收 `TwoIntPairSet` 定义域元素，围绕 矩阵 执行「新建初始化」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`TwoIntPairSet`）作用输入元素**：
  二元有序对元素（OrderedPair，承载 `TwoInt` 相关双分量输入） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 矩阵）
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 矩阵 实例或视图）

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Linear_Algebra.cpp`（函数 `NewDoubleMatrixFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
NewDoubleMatrix
( ArgFirst ArgSecond )
OutTarget
Tractable
```
