# BootstrapBranchCandidateSelect

***

映射 `BootstrapBranchCandidateSelect` 接受 `OrderedPairSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapBranchCandidateSelect(&OrderedPairSet, &UIntSet, BootstrapBranchCandidateSelectFunction);
```

- **功能概述**：在 `OrderedPairSet` 输入元素上对 自举流水线 `BranchCandidateSelect` 结构 执行「按条件检索定位」任务，向 `UIntSet` 输出结果。源码说明：多个命中取序号最小的一条（确定性收敛）。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 自举流水线 `BranchCandidateSelect` 结构）
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 自举流水线 `BranchCandidateSelect` 结构 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapBranchCandidateSelectFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapBranchCandidateSelect
( ArgFirst ArgSecond )
OutElem
Tractable
```
