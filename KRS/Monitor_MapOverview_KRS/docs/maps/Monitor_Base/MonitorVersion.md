# MonitorVersion

***

映射 `MonitorVersion` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorVersion(&NullElementSet, &NullElementSet, MonitorVersionFunction);
```

- **功能概述**：返回监控知识库插件版本标识流。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（忽略输入）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（版本字符串流）

## 映射特点与边界/所有权语义

无状态连通性探针。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorVersion
EmptyElement
VerS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
VerS String VerSlot Unlimited Login
```
