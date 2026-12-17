# ServiceRouteLoad

***

映射 `ServiceRouteLoad` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceRouteLoad(&ElementOrderSet, &ElementOrderSet, ServiceRouteLoadFunction);
```

- **功能概述**：从服务路由表对象（524335）装载并物化全部 `op → SLM` 内存路由表。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] EES（总环境检索器）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（首槽合成 `ServiceLoop`、末槽合成 `ServiceDefault` 的 `{键名流, SLM, 标志}` 路由序）

## 映射特点与边界/所有权语义

支持工作坊注册新路由后在线重跑实现热加载。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceRouteLoad
( EES )
RoutesOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
RoutesOrd UInt 101 Unlimited Login
```
