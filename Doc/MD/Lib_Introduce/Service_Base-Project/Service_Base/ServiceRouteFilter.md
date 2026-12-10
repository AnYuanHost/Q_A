# ServiceRouteFilter

***

映射 `ServiceRouteFilter` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceRouteFilter(&ElementOrderSet, &NullElementSet, ServiceRouteFilterFunction);
```

- **功能概述**：根据当前写门闩忙碌态从路由表生成本轮允许认领的 `op` 白名单流。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Routes（路由表序）；[1] WriteBusy（Bool：写门闩占用标志）
- **值域（`NullElementSet`）输出结构**：
  Stream（逗号分隔的可认领 `op` 名单流）

## 映射特点与边界/所有权语义

当 `WriteBusy=true` 时自动剔除写类请求，使其留在磁盘队列保序等待而不阻塞并发只读查询。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceRouteFilter
( RoutesOrd BusyB )
AllowOpsS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
AllowOpsS UInt 101 Unlimited Login
```
