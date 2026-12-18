# ServiceResponseMake

***

映射 `ServiceResponseMake` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceResponseMake(&ElementOrderSet, &ElementOrderSet, ServiceResponseMakeFunction);
```

- **功能概述**：将 `(ok, payloadPkg, errStream)` 组装为 `ServiceRespond` 所需的标准三槽响应序。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] OkBool（Bool）；[1] PayloadPkg（载荷类型包）；[2] ErrStream（错误描述字节流）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽响应类型包序）

## 映射特点与边界/所有权语义

自动为 `OkBool` 与 `ErrStream` 补齐 TagBool/TagStream 类型包外壳。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceResponseMake
( OkB PayPkg ErrS )
RespOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
RespOrder UInt 101 Unlimited Login
```
