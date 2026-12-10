# ServicePack

***

映射 `ServicePack` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServicePack(&ElementOrderSet, &ElementOrderSet, ServicePackFunction);
```

- **功能概述**：将类型标签（0..4）与内容元素封装为标准二元 TLV 类型包（TypedPackage）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Tag（UInt：`0=Empty, 1=Bool, 2=UInt, 3=Stream, 4=Order`）；[1] Content（对应内容元素）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（2 槽类型包 `{TagUInt, ContentCopy}`）

## 映射特点与边界/所有权语义

前后端零共享内存交换的数据基元，深拷贝内容元素保证生命周期独立。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServicePack
( TagU ContentS )
TypedPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
TypedPkg UInt 101 Unlimited Login
```
