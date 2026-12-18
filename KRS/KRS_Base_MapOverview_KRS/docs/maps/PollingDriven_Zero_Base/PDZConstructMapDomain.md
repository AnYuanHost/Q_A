# PDZConstructMapDomain

***

映射 `PDZConstructMapDomain` 接受 `OrderedPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map PDZConstructMapDomain(&OrderedPairSet, &NullElementSet, PDZConstructMapDomainFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 `PDZConstructMapDomain` 目标数据元素 执行「构造装配」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `PDZConstructMapDomain` 目标数据元素）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 `PDZConstructMapDomain` 目标数据元素 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `PDZConstructMapDomainFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PDZConstructMapDomain
( ArgFirst ArgSecond )
OutTarget
Tractable
```
