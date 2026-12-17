# RandomPopElementOrder

***

映射 `RandomPopElementOrder` 接受 `ElementOrderIndexPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map RandomPopElementOrder(&ElementOrderIndexPairSet, &NullElementSet, RandomPopElementOrderFunction);
```

- **功能概述**：接收 `ElementOrderIndexPairSet` 定义域元素，围绕 元素序列（ElementOrder） 执行「执行映射变换」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderIndexPairSet`）作用输入元素**：
  序列与下标二元序偶（<[0] ElementOrder 目标序列, [1] UInt 目标槽位下标>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 元素序列（ElementOrder））
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 元素序列（ElementOrder） 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `E_S_M/h.cpp/ESM_Base.cpp`（函数 `RandomPopElementOrderFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
RandomPopElementOrder
( ArgFirst ArgSecond )
OutTarget
Tractable
```
