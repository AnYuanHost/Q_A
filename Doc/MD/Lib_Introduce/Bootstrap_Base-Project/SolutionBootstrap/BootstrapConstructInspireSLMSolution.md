# BootstrapConstructInspireSLMSolution

***

映射 `BootstrapConstructInspireSLMSolution` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapConstructInspireSLMSolution(&ElementOrderSet, &UIntSet, BootstrapConstructInspireSLMSolutionFunction);
```

- **功能概述**：在 `ElementOrderSet` 输入元素上对 解决方案实例 执行「构造装配」任务，向 `UIntSet` 输出结果。源码说明：Domain = {解释管理器, KRSPDZ, AddressCreater}；Range 预建/空 UInt。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 解决方案实例）
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 解决方案实例 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapConstructInspireSLMSolutionFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapConstructInspireSLMSolution
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
