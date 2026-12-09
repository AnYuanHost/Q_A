# SubZpdMetric

***

映射 `SubZpdMetric` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdMetric(&ElementOrderSet, &ElementOrderSet, SubZpdMetricFunction);
```

- **功能概述**：按指标键名读取指定子零轮询机的单项量化运行指标。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）；[1] MetricKey（Stream：指标键名流，如轮次、队列深度、错误数）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽序：`[0] code:UInt, [1] value:Double, [2] unit:Stream`）

## 映射特点与边界/所有权语义

与 `MonitorProvider` v2 按作用域采集接口直接对齐，未知指标键或无效句柄通过 `code != 0` 显式报错而非静默回 0。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdMetric
( ZpdHandle MetricKeyS )
MetricOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
MetricKeyS String rounds Unlimited Common
MetricOrd String MetricSlot Unlimited Login
```
