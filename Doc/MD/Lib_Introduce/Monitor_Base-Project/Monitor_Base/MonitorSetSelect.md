# MonitorSetSelect

***

映射 `MonitorSetSelect` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorSetSelect(&ElementOrderSet, &BoolSet, MonitorSetSelectFunction);
```

- **功能概述**：设置监控变量白名单与量纲掩码筛选器（v2 按需采集）。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SelectOrder（Order：`{白名单指标键序, 量纲掩码 UInt}`）
- **值域（`BoolSet`）输出结构**：
  BoolSet（筛选器设置成功返回 true）

## 映射特点与边界/所有权语义

在指标规模较大时仅采集并评估命中白名单或指定量纲的变量，降低高频轮询开销。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorSetSelect
( FilterSpecOrd )
SelOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
FilterSpecOrd String FilterSlot Unlimited Common
SelOk Bool 0 Unlimited Login
```
