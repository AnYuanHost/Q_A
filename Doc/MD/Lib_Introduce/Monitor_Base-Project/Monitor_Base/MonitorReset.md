# MonitorReset

***

映射 `MonitorReset` 接受 `NullElementSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorReset(&NullElementSet, &BoolSet, MonitorResetFunction);
```

- **功能概述**：清空监控库内已配置的规则表、筛选器与历史告警队列（保留 Provider 挂接）。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`BoolSet`）输出结构**：
  BoolSet（重置完成返回 true）

## 映射特点与边界/所有权语义

用于测试案例收尾或监控策略全量重装前的干净复位，不会断开 `MonitorAttachProvider` 已注入的宿主回调表。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorReset
EmptyElement
ResetOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
ResetOk Bool 0 Unlimited Login
```
