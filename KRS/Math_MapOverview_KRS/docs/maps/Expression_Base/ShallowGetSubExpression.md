# ShallowGetSubExpression

***

映射 `ShallowGetSubExpression` 接受 `ExpressionIndexPair` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ShallowGetSubExpression(&ExpressionIndexPair, &NullElementSet, ShallowGetSubExpressionFunction);
```

- **功能概述**：接收 `ExpressionIndexPair` 定义域元素，围绕 `ShallowGetSubExpression` 目标数据元素 执行「移出提取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ExpressionIndexPair`）作用输入元素**：
  `ExpressionIndexPair` 结构元素 —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `ShallowGetSubExpression` 目标数据元素）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 `ShallowGetSubExpression` 目标数据元素 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Expression_Base.cpp`（函数 `ShallowGetSubExpressionFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ShallowGetSubExpression
( Arg0 Arg1 )
OutTarget
Tractable
```
