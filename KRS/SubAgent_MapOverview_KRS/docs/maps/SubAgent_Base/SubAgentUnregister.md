# SubAgentUnregister

***

映射 `SubAgentUnregister` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentUnregister(&ElementOrderSet, &BoolSet, SubAgentUnregisterFunction);
```

- **功能概述**：注销指定子智能体身份并清空回收其双向信箱队列。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] AgentId（UInt：子智能体编号）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功摘除返回 true，编号不存在返回 false）

## 映射特点与边界/所有权语义

注销前若子智能体仍在运行会先尝试停止；信箱中尚未被 Take 的残留载荷由本函数统一安全释放，防止内存泄漏。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentUnregister
( AgentIdU )
UnregOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AgentIdU UInt 1 Unlimited Common
UnregOk Bool 0 Unlimited Login
```
