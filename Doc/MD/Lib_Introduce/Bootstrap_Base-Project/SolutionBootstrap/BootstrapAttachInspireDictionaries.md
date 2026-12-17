# BootstrapAttachInspireDictionaries

***

映射 `BootstrapAttachInspireDictionaries` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapAttachInspireDictionaries(&ElementOrderSet, &NullElementSet, BootstrapAttachInspireDictionariesFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 自举流水线 `AttachInspireDictionaries` 结构 执行「执行映射变换」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 承载待执行「执行映射变换」操作的 自举流水线 `AttachInspireDictionaries` 结构 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 自举流水线 `AttachInspireDictionaries` 结构 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapAttachInspireDictionariesFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapAttachInspireDictionaries
( Arg0 Arg1 )
OutTarget
Tractable
```
