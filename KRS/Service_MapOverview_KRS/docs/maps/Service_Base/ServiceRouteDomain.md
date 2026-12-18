# ServiceRouteDomain

***

映射 `ServiceRouteDomain` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceRouteDomain(&ElementOrderSet, &ElementOrderSet, ServiceRouteDomainFunction);
```

- **功能概述**：将捕获结果（BCR）、有效路由对 `{键, SLM}×N`、Engine 与地址分配器（ACM）打包为单元素紧凑构建域并写回 BCR。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] BCR（捕获结果共享槽）；[1] Routes（路由表）；[2] Engine；[3] ACM（地址创建器）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（奇数长度 `2N+3` 紧凑构建域 `[BCR, Key1, SLM1, ..., Engine, ACM]`，直供 `BootstrapBuildKeyedSolution`）

## 映射特点与边界/所有权语义

自动剔除空槽并将最新 BCR 深拷贝写回输入共享槽，解决 `.lan` 单输出叶限制下的复合构建域交付。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceRouteDomain
( BCR DbgRoutes Engine ACM )
BKDom
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
BKDom UInt 101 Unlimited Login
```
