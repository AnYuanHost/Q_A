# ExpressionParameterization

***

映射 `ExpressionParameterization` 接受 `ElementOrderSet` 为定义域，`ExpressionSet` 为值域，C++ 原型定义如下：

```C++
Map ExpressionParameterization(&ElementOrderSet, &ExpressionSet, ExpressionParameterizationFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 `ExpressionParameterization` 目标数据元素 执行「执行映射变换」核心原语任务，并将产出写回 `ExpressionSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 承载待执行「执行映射变换」操作的 `ExpressionParameterization` 目标数据元素 输入载荷
- **值域（`ExpressionSet`）产出输出元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 产出经「执行映射变换」处理后的 `ExpressionParameterization` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Expression_Base.cpp`（函数 `ExpressionParameterizationFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ExpressionParameterization
( Arg0 Arg1 )
OutElem
Tractable
```
