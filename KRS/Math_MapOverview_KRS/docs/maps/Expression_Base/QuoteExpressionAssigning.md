# QuoteExpressionAssigning

***

映射 `QuoteExpressionAssigning` 接受 `ExpressionSet` 为定义域，`ExpressionSet` 为值域，C++ 原型定义如下：

```C++
Map QuoteExpressionAssigning(&ExpressionSet, &ExpressionSet, QuoteExpressionAssigningFunction);
```

- **功能概述**：接收 `ExpressionSet` 定义域元素，围绕 `QuoteExpressionAssigning` 目标数据元素 执行「执行映射变换」核心原语任务，并将产出写回 `ExpressionSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ExpressionSet`）作用输入元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 承载待执行「执行映射变换」操作的 `QuoteExpressionAssigning` 目标数据元素 输入载荷
- **值域（`ExpressionSet`）产出输出元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 产出经「执行映射变换」处理后的 `QuoteExpressionAssigning` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Expression_Base.cpp`（函数 `QuoteExpressionAssigningFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
QuoteExpressionAssigning
InElem
OutElem
Tractable
```
