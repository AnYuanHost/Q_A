# UIntFromStream

***

映射 `UIntFromStream` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map UIntFromStream(&ElementOrderSet, &UIntSet, UIntFromStreamFunction);
```

- **功能概述**：将 ASCII 数字字节流解析转换为 32 位无符号整数（UInt）元素。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] NumStream（Stream：如 `"123\0"`）
- **值域（`UIntSet`）输出结构**：
  UIntSet（解析得到的 UInt 值，空或非法流返回 0）

## 映射特点与边界/所有权语义

纯值转换不修改源流。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UIntFromStream
( NumTextS )
ValU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ValU UInt 101 Unlimited Login
```
