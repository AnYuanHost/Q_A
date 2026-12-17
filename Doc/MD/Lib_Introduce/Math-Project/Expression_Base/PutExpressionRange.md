# PutExpressionRange

***

映射 `PutExpressionRange` 接受 `UniversalSet` 为定义域，`ExpressionSet` 为值域，C++ 原型定义如下：

```C++
Map PutExpressionRange(&UniversalSet, &ExpressionSet, PutExpressionRangeFunction);
```

- **功能概述**：接收 `UniversalSet` 定义域元素，围绕 `PutExpressionRange` 目标数据元素 执行「写入存放」核心原语任务，并将产出写回 `ExpressionSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  通用任意元素（Element，可接受字节流 Stream、4B UInt、变长 SuperIndex 或多槽序列 ElementOrder） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 `PutExpressionRange` 目标数据元素）
- **值域（`ExpressionSet`）产出输出元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 产出经「写入存放」处理后的 `PutExpressionRange` 目标数据元素 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutExpressionRange
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
