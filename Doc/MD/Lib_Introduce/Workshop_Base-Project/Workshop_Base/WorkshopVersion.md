# WorkshopVersion

***

映射 `WorkshopVersion` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopVersion(&NullElementSet, &NullElementSet, WorkshopVersionFunction);
```

- **功能概述**：返回工作坊插件库版本标识字节流（桥接连通性探针）。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（忽略输入）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（固定返回 `"workshop/0.2\0"`）

## 映射特点与边界/所有权语义

无状态纯函数，用于校验内核 UMSO 符号表装载、GetProcAddress 解析与同模块转发链路是否完好。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopVersion
EmptyElement
VerS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
VerS String VerSlot Unlimited Login
```
