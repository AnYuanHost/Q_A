# SetPollingDrivenZeroEES

***

映射 `SetPollingDrivenZeroEES` 接受 `OrderedPairSet` 为定义域，`PollingDrivenZero` 为值域，C++ 原型定义如下：

```C++
Map SetPollingDrivenZeroEES(&OrderedPairSet, &PollingDrivenZero, SetPollingDrivenZeroEESFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 `SetPollingDrivenZeroEES` 目标数据元素 执行「清零解绑视图」核心原语任务，并将产出写回 `PollingDrivenZero` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `SetPollingDrivenZeroEES` 目标数据元素）
- **值域（`PollingDrivenZero`）产出输出元素**：
  `PollingDrivenZero` 结构元素 —— 产出经「清零解绑视图」处理后的 `SetPollingDrivenZeroEES` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `SetPollingDrivenZeroEESFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetPollingDrivenZeroEES
( ArgFirst ArgSecond )
OutElem
Tractable
```
