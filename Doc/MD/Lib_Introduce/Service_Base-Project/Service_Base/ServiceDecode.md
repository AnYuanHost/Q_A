# ServiceDecode

***

映射 `ServiceDecode` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceDecode(&ElementOrderSet, &ElementOrderSet, ServiceDecodeFunction);
```

- **功能概述**：将 TLV 二进制字节流反序列化还原为嵌套类型包树。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TlvStream（字节流元素）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（还原后的根类型包；畸形或越界流安全返回空）

## 映射特点与边界/所有权语义

内置帧长度边界核验，抵御截断或损坏输入。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceDecode
( TlvBytes )
DecodedPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
DecodedPkg UInt 101 Unlimited Login
```
