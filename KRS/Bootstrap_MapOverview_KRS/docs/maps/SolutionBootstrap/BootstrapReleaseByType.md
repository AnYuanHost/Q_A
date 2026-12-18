# BootstrapReleaseByType

***

映射 `BootstrapReleaseByType` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapReleaseByType(&NullElementSet, &NullElementSet, BootstrapReleaseByTypeFunction);
```

- **功能概述**：在 `NullElementSet` 输入元素上对 自举流水线 `ReleaseByType` 结构 执行「释放回收」任务，向 `NullElementSet` 输出结果。源码说明：Domain 为待释放元素本体；Range 未用。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 自举流水线 `ReleaseByType` 结构 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapReleaseByTypeFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapReleaseByType
EmptyElement
OutTarget
Tractable
```
