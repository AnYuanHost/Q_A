# MonitorReport

***

映射 `MonitorReport` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorReport(&ElementOrderSet, &ElementOrderSet, MonitorReportFunction);
```

- **功能概述**：按告警序号游标增量拉取已触发的告警记录序列。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  空定义域或 `[0] SinceSeq（UInt：仅拉取序号大于 SinceSeq 的新增告警）`
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（告警记录序列，每项含 seq、指标键、实测值、阈值与级别）

## 映射特点与边界/所有权语义

只读增量游标语义，不销毁历史记录（清理走 `MonitorReset`）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorReport
( SinceSeqU )
AlertOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
SinceSeqU UInt 0 Unlimited Common
AlertOrd String AlertSlot Unlimited Login
```
