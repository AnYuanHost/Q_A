# RemoveQuestionFlowMapNode

***

映射 `RemoveQuestionFlowMapNode` 接受 `UIntSet` 为定义域，`QuestionFlowMap` 为值域，C++ 原型定义如下：

```C++
Map RemoveQuestionFlowMapNode(&UIntSet, &QuestionFlowMap, RemoveQuestionFlowMapNodeFunction);
```

- **功能概述**：接收 `UIntSet` 定义域元素，围绕 问答流图容器（QFM） 执行「摘除移除」核心原语任务，并将产出写回 `QuestionFlowMap` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UIntSet`）作用输入元素**：
  4 字节无符号整型元素（uint32_t，小端序 Size=4） —— 承载待执行「摘除移除」操作的 问答流图容器（QFM） 输入载荷
- **值域（`QuestionFlowMap`）产出输出元素**：
  问答流图容器元素（QFM：分页节点表 + Processed/Pending/Untractable/Tractable 四条状态双端链表 + 空闲地址分配器） —— 产出经「摘除移除」处理后的 问答流图容器（QFM） 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/QuestionNode_Base.cpp`（函数 `RemoveQuestionFlowMapNodeFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
RemoveQuestionFlowMapNode
InElem
OutElem
Tractable
```
