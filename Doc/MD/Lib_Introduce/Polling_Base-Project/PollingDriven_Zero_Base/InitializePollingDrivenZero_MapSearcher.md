# InitializePollingDrivenZero_MapSearcher

***

映射 `InitializePollingDrivenZero_MapSearcher` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map InitializePollingDrivenZero_MapSearcher(&NullElementSet, &NullElementSet, InitializePollingDrivenZero_MapSearcherFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 `InitializePollingDrivenZero_MapSearcher` 目标数据元素 执行「初始化」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 `InitializePollingDrivenZero_MapSearcher` 目标数据元素 实例或视图）

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `InitializePollingDrivenZero_MapSearcherFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
InitializePollingDrivenZero_MapSearcher
EmptyElement
OutTarget
Tractable
```
