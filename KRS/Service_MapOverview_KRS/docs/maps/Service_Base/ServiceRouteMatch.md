# ServiceRouteMatch

***

映射 `ServiceRouteMatch` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceRouteMatch(&ElementOrderSet, &NullElementSet, ServiceRouteMatchFunction);
```

- **功能概述**：将已认领的请求包与内存路由表比对并输出待抛出的处理方案键名流。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ReqPkg（请求类型包）；[1] Routes（路由表序）
- **值域（`NullElementSet`）输出结构**：
  Stream（命中返回对应 `op` 键名流，未命中返回 `"ServiceDefault\0"`）

## 映射特点与边界/所有权语义

保证任何未知 `op` 均收敛到标准错误回包方案而非悬空挂起。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceRouteMatch
( SvcPackage RoutesOrd )
MatchedKeyS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
MatchedKeyS UInt 101 Unlimited Login
```
