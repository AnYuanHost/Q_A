# SetPollingDrivenZeroRecursionQuestionMap

***

映射 `SetPollingDrivenZeroRecursionQuestionMap` 接受 `QuestionFlowMap` 为定义域，`PollingDrivenZero` 为值域，C++ 原型定义如下：

```C++
Map SetPollingDrivenZeroRecursionQuestionMap(&QuestionFlowMap, &PollingDrivenZero, SetPollingDrivenZeroRecursionQuestionMapFunction);
```

- **功能概述**：接收 `QuestionFlowMap` 定义域元素，围绕 `SetPollingDrivenZeroRecursionQuestionMap` 目标数据元素 执行「清零解绑视图」核心原语任务，并将产出写回 `PollingDrivenZero` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`QuestionFlowMap`）作用输入元素**：
  问答流图容器元素（QFM：分页节点表 + Processed/Pending/Untractable/Tractable 四条状态双端链表 + 空闲地址分配器） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `SetPollingDrivenZeroRecursionQuestionMap` 目标数据元素）
- **值域（`PollingDrivenZero`）产出输出元素**：
  `PollingDrivenZero` 结构元素 —— 产出经「清零解绑视图」处理后的 `SetPollingDrivenZeroRecursionQuestionMap` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `SetPollingDrivenZeroRecursionQuestionMapFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetPollingDrivenZeroRecursionQuestionMap
( Arg0 Arg1 )
OutElem
Tractable
```
