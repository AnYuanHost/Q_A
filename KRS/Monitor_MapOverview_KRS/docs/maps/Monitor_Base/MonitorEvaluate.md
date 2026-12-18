# MonitorEvaluate

***

映射 `MonitorEvaluate` 接受 `NullElementSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorEvaluate(&NullElementSet, &UIntSet, MonitorEvaluateFunction);
```

- **功能概述**：执行单步监控闭环：采集一帧指标 + 按生效规则逐条判定 + 将违例追加至告警队列。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`UIntSet`）输出结构**：
  UIntSet（本轮评估新触发并追加的告警条数）

## 映射特点与边界/所有权语义

既可由 `.lan` 方案（如 `MonitorRound.lan`）显式编排调度，也可由 daemon 节拍器周期触发；内部互斥保护，多线程安全。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorEvaluate
EmptyElement
AddedAlertsU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
AddedAlertsU UInt 101 Unlimited Login
```
