# BootstrapAdoptSolutionKeys

***

映射 `BootstrapAdoptSolutionKeys` 接受 `NullElementSet` 为定义域，`SolutionSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapAdoptSolutionKeys(&NullElementSet, &SolutionSet, BootstrapAdoptSolutionKeysFunction);
```

- **功能概述**：在 `NullElementSet` 输入元素上对 解决方案实例 执行「执行映射变换」任务，向 `SolutionSet` 输出结果。源码说明：Domain 空；Range = 解法元素。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`SolutionSet`）产出输出元素**：
  `Solution` 类型约束元素（隶属 `SolutionSet` 集合） —— 产出经「执行映射变换」处理后的 解决方案实例 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapAdoptSolutionKeysFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapAdoptSolutionKeys
EmptyElement
OutElem
Tractable
```
