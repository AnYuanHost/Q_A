# SetExpressionMap

***

映射 `SetExpressionMap` 接受 `MapSet` 为定义域，`ExpressionSet` 为值域，C++ 原型定义如下：

```C++
Map SetExpressionMap(&MapSet, &ExpressionSet, SetExpressionMapFunction);
```

- **功能概述**：接收 `MapSet` 定义域元素，围绕 `SetExpressionMap` 目标数据元素 执行「设置属性槽」核心原语任务，并将产出写回 `ExpressionSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`MapSet`）作用输入元素**：
  可执行映射结构体元素（Q_A::Map，Size=24B：{Domain Set*, Range Set*, MapActive 函数指针}） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 `SetExpressionMap` 目标数据元素）
- **值域（`ExpressionSet`）产出输出元素**：
  `Expression` 类型约束元素（隶属 `ExpressionSet` 集合） —— 产出经「设置属性槽」处理后的 `SetExpressionMap` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Math/h.cpp/Expression_Base.cpp`（函数 `SetExpressionMapFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetExpressionMap
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
