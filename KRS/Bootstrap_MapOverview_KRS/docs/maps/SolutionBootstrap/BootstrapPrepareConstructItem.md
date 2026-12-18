# BootstrapPrepareConstructItem

***

映射 `BootstrapPrepareConstructItem` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapPrepareConstructItem(&ElementOrderSet, &ElementOrderSet, BootstrapPrepareConstructItemFunction);
```

- **功能概述**：在 `ElementOrderSet` 输入元素上对 自举流水线 `PrepareConstructItem` 结构 执行「构造装配」任务，向 `ElementOrderSet` 输出结果。源码说明：Range = {NodeAddr, Package, SLM, Bool 可替换}。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 自举流水线 `PrepareConstructItem` 结构）
- **值域（`ElementOrderSet`）产出输出元素**：
  5 槽 ElementOrder 元素序列（写入 自举流水线 `PrepareConstructItem` 结构 执行「构造装配」后的状态码与结果分量）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapPrepareConstructItemFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapPrepareConstructItem
( Arg0 Arg1 )
OutElem
Tractable
```
