# WorkshopISMDrop

***

映射 `WorkshopISMDrop` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopISMDrop(&ElementOrderSet, &BoolSet, WorkshopISMDropFunction);
```

- **功能概述**：作废工作坊 DLL 内部缓存的指定语境 ISM 分配器实例。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：已发生外部快照还原或语境重载的语境 SI）
- **值域（`BoolSet`）输出结构**：
  BoolSet（缓存命中并清理或原本无缓存均返回 true）

## 映射特点与边界/所有权语义

当宿主执行 `ws.snapshot.restore` 或 `SvcWsReloadContext` 从磁盘回滚知识库对象后，必须调用本原语丢弃旧内存分配器缓存，防止下次分配沿用回滚前的旧游标。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopISMDrop
( CtxSI )
DropOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 655360 Unlimited Common
DropOk Bool 0 Unlimited Login
```
