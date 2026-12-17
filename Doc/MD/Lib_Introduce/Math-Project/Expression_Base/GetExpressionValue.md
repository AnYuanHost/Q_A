# GetExpressionValue

***

映射 `GetExpressionValue` 接受 `NullElementSet` 为定义域，`ExpressionSet` 为值域，C++ 原型定义如下：

```C++
Map GetExpressionValue(&NullElementSet, &ExpressionSet, GetExpressionValueFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 `GetExpressionValue` 目标数据元素 执行「移出提取」核心原语任务，并将产出写回 `ExpressionSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`ExpressionSet`）产出输出元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 产出经「移出提取」处理后的 `GetExpressionValue` 目标数据元素 结果元素

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetExpressionValue
EmptyElement
OutElem
Tractable
```
