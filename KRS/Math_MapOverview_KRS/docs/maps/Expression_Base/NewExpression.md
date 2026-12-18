# NewExpression

***

映射 `NewExpression` 接受 `UIntSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map NewExpression(&UIntSet, &NullElementSet, NewExpressionFunction);
```

- **功能概述**：接收 `UIntSet` 定义域元素，围绕 `NewExpression` 目标数据元素 执行「新建初始化」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UIntSet`）作用输入元素**：
  4 字节无符号整型元素（uint32_t，小端序 Size=4） —— 承载待执行「新建初始化」操作的 `NewExpression` 目标数据元素 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 `NewExpression` 目标数据元素 实例或视图）

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Expression_Base.cpp`（函数 `NewExpressionFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
NewExpression
InElem
OutTarget
Tractable
```
