# ReadContex

***

映射 `ReadContex` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ReadContex(&ElementOrderSet, &NullElementSet, ReadContexFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 `ReadContex` 目标数据元素 执行「只读借用读取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 承载待执行「只读借用读取」操作的 `ReadContex` 目标数据元素 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 `ReadContex` 目标数据元素 实例或视图）

## 映射执行机制与所有权语义

采用 `|=` 只读共享视图语义：不复制底层缓冲区，调用方使用完毕须调 `ZeroElement` 解绑而非 `ReleaseElement`。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ReadContex
( Arg0 Arg1 )
OutTarget
Tractable
```
