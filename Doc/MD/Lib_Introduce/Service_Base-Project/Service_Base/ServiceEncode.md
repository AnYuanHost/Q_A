# ServiceEncode

***

映射 `ServiceEncode` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceEncode(&ElementOrderSet, &NullElementSet, ServiceEncodeFunction);
```

- **功能概述**：将嵌套 TLV 类型包树序列化为紧凑二进制字节流（不含文件帧头）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TypedPkg（`ServicePack` 产出的根类型包）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（TLV 编码流）

## 映射特点与边界/所有权语义

与 `ServiceDecode` 严格互逆，递归编码任意深度的 TagOrder 子树。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceEncode
( TypedPkg )
TlvBytes
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
TlvBytes UInt 101 Unlimited Login
```
