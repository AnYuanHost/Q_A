# ServiceFormReceipt

***

映射 `ServiceFormReceipt` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceFormReceipt(&ElementOrderSet, &NullElementSet, ServiceFormReceiptFunction);
```

- **功能概述**：向前端写入只读结果回执卡片（无需用户二次输入，立即完成）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] FormId/Title（Stream）；[1] Label（Stream）；[2] ValueText（Stream）
- **值域（`NullElementSet`）输出结构**：
  UInt/Bool（回执落盘完成标志）

## 映射特点与边界/所有权语义

用于方案尾端非阻塞呈递计算结论或校验报告。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceFormReceipt
( ReceiptTitleS LabelS AnswerS )
ReceiptDone
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ReceiptDone UInt 101 Unlimited Login
```
