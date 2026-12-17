# PDZDestructMapDomain

***

映射 `PDZDestructMapDomain` 接受 `OrderedPairSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map PDZDestructMapDomain(&OrderedPairSet, &ElementOrderSet, PDZDestructMapDomainFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 `PDZDestructMapDomain` 目标数据元素 执行「解构拆解」核心原语任务，并将产出写回 `ElementOrderSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `PDZDestructMapDomain` 目标数据元素）
- **值域（`ElementOrderSet`）产出输出元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 产出经「解构拆解」处理后的 `PDZDestructMapDomain` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `PDZDestructMapDomainFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PDZDestructMapDomain
( ArgFirst ArgSecond )
OutElem
Tractable
```
