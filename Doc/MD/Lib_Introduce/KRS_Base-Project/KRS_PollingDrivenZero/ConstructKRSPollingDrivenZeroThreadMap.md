# ConstructKRSPollingDrivenZeroThreadMap

***

映射 `ConstructKRSPollingDrivenZeroThreadMap` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ConstructKRSPollingDrivenZeroThreadMap(&NullElementSet, &NullElementSet, ConstructKRSPollingDrivenZeroThreadMapFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 KRS 零轮询机主引擎 执行「构造装配」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`NullElementSet`）产出输出元素**：
  3 槽 ElementOrder 元素序列（写入 KRS 零轮询机主引擎 执行「构造装配」后的状态码与结果分量）

## 映射执行机制与所有权语义

C++ 实现位于 `KRS_Base/h.cpp/KRS_PollingDrivenZero.cpp`（函数 `ConstructKRSPollingDrivenZeroThreadMapFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ConstructKRSPollingDrivenZeroThreadMap
EmptyElement
OutTarget
Tractable
```
