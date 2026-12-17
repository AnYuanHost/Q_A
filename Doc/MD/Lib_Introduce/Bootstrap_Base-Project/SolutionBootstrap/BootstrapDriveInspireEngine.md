# BootstrapDriveInspireEngine

***

映射 `BootstrapDriveInspireEngine` 接受 `OrderedPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapDriveInspireEngine(&OrderedPairSet, &NullElementSet, BootstrapDriveInspireEngineFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 自举流水线 `DriveInspireEngine` 结构 执行「执行映射变换」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 自举流水线 `DriveInspireEngine` 结构）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 自举流水线 `DriveInspireEngine` 结构 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapDriveInspireEngineFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapDriveInspireEngine
( ArgFirst ArgSecond )
OutTarget
Tractable
```
