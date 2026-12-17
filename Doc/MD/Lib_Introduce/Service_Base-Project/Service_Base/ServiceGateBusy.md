# ServiceGateBusy

***

映射 `ServiceGateBusy` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceGateBusy(&ElementOrderSet, &NullElementSet, ServiceGateBusyFunction);
```

- **功能概述**：查询服务层全局写操作门闩当前是否处于忙碌占用态。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Dummy（任意占位输入或空序）
- **值域（`NullElementSet`）输出结构**：
  Bool（写操作在途返回 true，空闲返回 false）

## 映射特点与边界/所有权语义

无锁原子读取，配合 `ServiceRouteFilter` 实现读写分离调度。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceGateBusy
( Engine )
IsBusyB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
IsBusyB UInt 101 Unlimited Login
```
