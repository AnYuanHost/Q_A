# ServiceGateMark

***

映射 `ServiceGateMark` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceGateMark(&ElementOrderSet, &NullElementSet, ServiceGateMarkFunction);
```

- **功能概述**：在认领到写类服务请求时置位写操作门闩（响应写盘完成时由 ServiceRespond 自动释放）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] FoundWrite（Bool：本轮认领的是否为写请求）
- **值域（`NullElementSet`）输出结构**：
  Bool（门闩最新状态）

## 映射特点与边界/所有权语义

成对门闩机制的加锁端。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceGateMark
( FoundWriteB )
GateStateB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
GateStateB UInt 101 Unlimited Login
```
