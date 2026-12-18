# MonitorGetPlan

***

映射 `MonitorGetPlan` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorGetPlan(&NullElementSet, &ElementOrderSet, MonitorGetPlanFunction);
```

- **功能概述**：回读当前生效的监控规则计划表快照。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（当前生效的全部规则条目序列深拷贝）

## 映射特点与边界/所有权语义

只读快照，供前端监控面板或审计方案核对当前阈值配置。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorGetPlan
EmptyElement
PlanOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
PlanOrd String PlanSlot Unlimited Login
```
