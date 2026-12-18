# WorkshopRouteRegister

***

映射 `WorkshopRouteRegister` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopRouteRegister(&ElementOrderSet, &BoolSet, WorkshopRouteRegisterFunction);
```

- **功能概述**：向服务路由表（524335.txt）幂等追加或更新 `op → 方案档案SI` 映射条目。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] OpName（Stream：服务操作名，如 `"workshop.echo"`）；[1] ArchiveSI（UInt：处理该请求的方案档案 SI）；[2] Flags（UInt：路由标志位，bit0=1 表示写操作）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功更新路由表文件返回 true，参数非法或写盘失败返回 false）

## 映射特点与边界/所有权语义

若同名 `op` 已存在则原地更新其 `ArchiveSI` 与 `Flags`，不产生重复路由项；配合 `ServiceRouteLoad` 可实现零重启热更新服务处理器。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopRouteRegister
( OpNameS ArchSIU RouteFlagU )
RegOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
OpNameS String workshop.echo Unlimited Common
ArchSIU UInt 655400 Unlimited Common
RouteFlagU UInt 0 Unlimited Common
RegOk Bool 0 Unlimited Login
```
