# WorkshopDebugTail

***

映射 `WorkshopDebugTail` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopDebugTail(&ElementOrderSet, &ElementOrderSet, WorkshopDebugTailFunction);
```

- **功能概述**：按序号游标增量拉取工作坊调试日志缓冲区中的新输出行。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SinceSeq（UInt：上次已读行号；传 0 拉取当前缓冲区全部存活行）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽序：`[0] ok:Bool, [1] lastSeq:UInt（最新行号）, [2] lines:Stream（换行拼接的增量日志流）`）

## 映射特点与边界/所有权语义

O(N) 只读快照扫描，不消费/不清空环形缓冲区，允许多个前端观测面板各自维护游标独立轮询。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopDebugTail
( SinceSeqU )
TailRes
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
SinceSeqU UInt 0 Unlimited Common
TailRes String TailOutSlot Unlimited Login
```
