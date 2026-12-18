# CutStreamByRange

***

映射 `CutStreamByRange` 接受 `CutStreamByRangeOrder` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map CutStreamByRange(&CutStreamByRangeOrder, &NullElementSet, CutStreamByRangeFunction);
```

- **功能概述**：接收 `CutStreamByRangeOrder` 定义域元素，围绕 字节流 执行「按区间切片截取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`CutStreamByRangeOrder`）作用输入元素**：
  `CutStreamByRangeOrder` 结构化多槽元素序列（ElementOrder） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 字节流）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 字节流 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Language/h.cpp/Stream_Base.cpp`（函数 `CutStreamByRangeFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
CutStreamByRange
( Arg0 Arg1 Arg2 )
OutTarget
Tractable
```
