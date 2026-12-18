# SortQuestionNodeLinkOrder

***

映射 `SortQuestionNodeLinkOrder` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SortQuestionNodeLinkOrder(&NullElementSet, &ElementOrderSet, SortQuestionNodeLinkOrderFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 问答流图节点 执行「有序化重排」核心原语任务，并将产出写回 `ElementOrderSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`ElementOrderSet`）产出输出元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 产出经「有序化重排」处理后的 问答流图节点 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/QuestionNode_Base.cpp`（函数 `SortQuestionNodeLinkOrderFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SortQuestionNodeLinkOrder
EmptyElement
OutElem
Tractable
```
