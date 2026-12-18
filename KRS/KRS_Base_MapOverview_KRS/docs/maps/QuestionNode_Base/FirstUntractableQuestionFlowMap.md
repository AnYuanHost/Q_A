# FirstUntractableQuestionFlowMap

***

映射 `FirstUntractableQuestionFlowMap` 接受 `QuestionFlowMap` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map FirstUntractableQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstUntractableQuestionFlowMapFunction);
```

- **功能概述**：接收 `QuestionFlowMap` 定义域元素，围绕 问答流图容器（QFM） 执行「执行映射变换」核心原语任务，并将产出写回 `UIntSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`QuestionFlowMap`）作用输入元素**：
  问答流图容器元素（QFM：分页节点表 + Processed/Pending/Untractable/Tractable 四条状态双端链表 + 空闲地址分配器） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 问答流图容器（QFM））
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 问答流图容器（QFM） 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/QuestionNode_Base.cpp`（函数 `FirstUntractableQuestionFlowMapFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
FirstUntractableQuestionFlowMap
( Arg0 Arg1 )
OutElem
Tractable
```
