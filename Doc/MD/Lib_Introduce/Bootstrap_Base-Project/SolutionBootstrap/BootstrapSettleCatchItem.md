# BootstrapSettleCatchItem

***

映射 `BootstrapSettleCatchItem` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapSettleCatchItem(&ElementOrderSet, &NullElementSet, BootstrapSettleCatchItemFunction);
```

- **功能概述**：在 `ElementOrderSet` 输入元素上对 自举流水线 `SettleCatchItem` 结构 执行「设置属性槽」任务，向 `NullElementSet` 输出结果。源码说明：Domain = {引擎, Buildable(Bool), NodeAddr(UInt)}；Range 未用。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 自举流水线 `SettleCatchItem` 结构）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 自举流水线 `SettleCatchItem` 结构 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapSettleCatchItemFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapSettleCatchItem
( Arg0 Arg1 Arg2 )
OutTarget
Tractable
```
