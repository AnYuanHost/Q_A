# ZeroPollingVersion

***

映射 `ZeroPollingVersion` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ZeroPollingVersion(&NullElementSet, &NullElementSet, ZeroPollingRunVersionFunction);
```

- **功能概述**：返回零轮询机运行库版本标识流 `"zpd-run/1.0"`。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（忽略输入）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（`"zpd-run/1.0\0"`）

## 映射特点与边界/所有权语义

无副作用桥接探针，用于确认 ZeroPollingRun_Base.dll 已挂载且 UMS 转发可达。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ZeroPollingVersion
EmptyElement
VerS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
VerS String VerSlot Unlimited Login
```
