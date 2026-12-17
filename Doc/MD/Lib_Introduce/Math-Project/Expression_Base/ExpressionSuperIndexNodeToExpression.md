# ExpressionSuperIndexNodeToExpression

***

映射 `ExpressionSuperIndexNodeToExpression` 接受 `ExpressionSuperIndexNode` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ExpressionSuperIndexNodeToExpression(&ExpressionSuperIndexNode, &NullElementSet, ExpressionSuperIndexNodeToExpressionFunction);
```

- **功能概述**：接收 `ExpressionSuperIndexNode` 定义域元素，围绕 Bijective-256 超索引 执行「执行映射变换」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ExpressionSuperIndexNode`）作用输入元素**：
  `ExpressionSuperIndexNode` 结构元素 —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 Bijective-256 超索引）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 Bijective-256 超索引 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Expression_Base.cpp`（函数 `ExpressionSuperIndexNodeToExpressionFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ExpressionSuperIndexNodeToExpression
( Arg0 Arg1 Arg2 )
OutTarget
Tractable
```
