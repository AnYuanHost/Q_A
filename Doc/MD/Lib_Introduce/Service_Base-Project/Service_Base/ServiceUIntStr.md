# ServiceUIntStr

***

映射 `ServiceUIntStr` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceUIntStr(&ElementOrderSet, &NullElementSet, ServiceUIntStrFunction);
```

- **功能概述**：将 32 位无符号整数（UInt）格式化为十进制 ASCII 字符串字节流（含结尾 NUL）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Val（UInt）
- **值域（`NullElementSet`）输出结构**：
  Stream（十进制数字文本流，如 `"42\0"`）

## 映射特点与边界/所有权语义

脚本向表单、报告或日志输出数值结果的标准桥接转换器。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceUIntStr
( ValU )
ValStrS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ValStrS UInt 101 Unlimited Login
```
