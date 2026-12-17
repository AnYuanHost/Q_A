# StreamOrderToStream

***

映射 `StreamOrderToStream` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map StreamOrderToStream(&ElementOrderSet, &NullElementSet, StreamOrderToStreamFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 字节流 执行「执行映射变换」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 字节流）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 字节流 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `Language/h.cpp/Stream_Base.cpp`（函数 `StreamOrderToStreamFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
StreamOrderToStream
( Arg0 Arg1 )
OutTarget
Tractable
```
