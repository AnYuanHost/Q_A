# MonitorSetPlan

***

映射 `MonitorSetPlan` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorSetPlan(&ElementOrderSet, &UIntSet, MonitorSetPlanFunction);
```

- **功能概述**：配置或替换监控阈值判定规则计划表。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] RuleOrder（Order：监控规则条目序列，每条含指标键、比较算子、阈值与级别）
- **值域（`UIntSet`）输出结构**：
  UIntSet（解析通过并正式生效的规则条数）

## 映射特点与边界/所有权语义

整体原子替换当前生效的规则集，非法规则条目自动过滤不致崩溃。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorSetPlan
( RuleListOrd )
ActiveRulesU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
RuleListOrd String RulesSlot Unlimited Common
ActiveRulesU UInt 101 Unlimited Login
```
