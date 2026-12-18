# WorkshopGuard

***

映射 `WorkshopGuard` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopGuard(&ElementOrderSet, &BoolSet, WorkshopGuardFunction);
```

- **功能概述**：校验目标语境是否允许工作坊写入（拦截对内核根语境的误写）。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TargetCtxSI（SuperIndex：待写目标语境 SI）；[1] CoreCtxSI（SuperIndex：内核根语境 SI）
- **值域（`BoolSet`）输出结构**：
  BoolSet（目标非空且不等于内核根语境时返回 true，否则返回 false）

## 映射特点与边界/所有权语义

所有写操作的前置安全门：强制拒绝直接篡改 `KRS_Base` 内核根语境（0x10000 段），确保业务写操作隔离在插件/领域知识库自身私域内。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopGuard
( TargetCtxSI CoreCtxSI )
WritableB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
TargetCtxSI SuperIndex 655360 Unlimited Common
CoreCtxSI SuperIndex 65536 Unlimited Common
WritableB Bool 0 Unlimited Login
```
