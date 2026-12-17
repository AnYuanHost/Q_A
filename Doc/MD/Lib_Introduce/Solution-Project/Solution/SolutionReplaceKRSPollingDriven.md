# SolutionReplaceKRSPollingDriven

***

映射 `SolutionReplaceKRSPollingDriven` 接受 `SolutionSet` 为定义域，`KRSPollingDrivenZero` 为值域，C++ 原型定义如下：

```C++
Map SolutionReplaceKRSPollingDriven(&SolutionSet, &KRSPollingDrivenZero, SolutionReplaceKRSPollingDrivenFunction);
```

- **功能概述**：接收 `SolutionSet` 定义域元素，围绕 解决方案实例 执行「执行映射变换」核心原语任务，并将产出写回 `KRSPollingDrivenZero` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`SolutionSet`）作用输入元素**：
  `Solution` 类型约束元素（隶属 `SolutionSet` 集合） —— 承载待执行「执行映射变换」操作的 解决方案实例 输入载荷
- **值域（`KRSPollingDrivenZero`）产出输出元素**：
  2 槽 ElementOrder 元素序列（写入 解决方案实例 执行「执行映射变换」后的状态码与结果分量）

## 映射执行机制与所有权语义

C++ 实现位于 `Solution/h.cpp/Solution.cpp`（函数 `SolutionReplaceKRSPollingDrivenFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionReplaceKRSPollingDriven
InElem
OutElem
Tractable
```
