# ContextAssign

***

映射 `ContextAssign` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map ContextAssign(&ElementOrderSet, &BoolSet, ContextAssignFunction);
```

- **功能概述**：对语境指派字典（SLCD）中已存在的单个键显式指派语境超索引。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SLCD（目标语境指派字典）；[1] Key（Stream：语境信息键）；[2] CtxSI（SuperIndex：目标语境超索引）
- **值域（`BoolSet`）输出结构**：
  BoolSet（键存在于 SLCD 且成功写入返回 true，键不存在返回 false）

## 映射特点与边界/所有权语义

覆盖式单点指派（Put 语义）：仅当条目已在 SLCD 中声明时才更新其语境 SI 槽，防止拼写错误的幽灵键污染字典。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextAssign
( CtxDict KeyNameS CtxSI )
AssignOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxDict String CtxDictSlot Unlimited Common
KeyNameS String LocalBuf Unlimited Common
CtxSI SuperIndex 65280 Unlimited Common
AssignOk Bool 0 Unlimited Login
```
