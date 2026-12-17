# PutSubExpression

***

映射 `PutSubExpression` 接受 `ExpressionSet` 为定义域，`ExpressionIndexPair` 为值域，C++ 原型定义如下：

```C++
Map PutSubExpression(&ExpressionSet, &ExpressionIndexPair, PutSubExpressionFunction);
```

- **功能概述**：接收 `ExpressionSet` 定义域元素，围绕 `PutSubExpression` 目标数据元素 执行「写入存放」核心原语任务，并将产出写回 `ExpressionIndexPair` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ExpressionSet`）作用输入元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 承载待执行「写入存放」操作的 `PutSubExpression` 目标数据元素 输入载荷
- **值域（`ExpressionIndexPair`）产出输出元素**：
  `ExpressionIndexPair` 结构元素 —— 产出经「写入存放」处理后的 `PutSubExpression` 目标数据元素 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutSubExpression
InElem
OutElem
Tractable
```
