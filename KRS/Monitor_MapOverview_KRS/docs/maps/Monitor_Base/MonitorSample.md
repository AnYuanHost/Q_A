# MonitorSample

***

映射 `MonitorSample` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorSample(&NullElementSet, &ElementOrderSet, MonitorSampleFunction);
```

- **功能概述**：经已挂接的 Provider 即时采集一帧受监控指标样本（不触发告警入队）。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（采样结果条目序列，每项含目标作用域、指标键、当前数值与时间戳）

## 映射特点与边界/所有权语义

纯观测采样：不推进告警序号、不改写告警历史，未挂接 Provider 时安全返回空序。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorSample
EmptyElement
SampleOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
SampleOrd String SampleSlot Unlimited Login
```
