# SubAgentTake

***

映射 `SubAgentTake` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentTake(&ElementOrderSet, &ElementOrderSet, SubAgentTakeFunction);
```

- **功能概述**：按 `(agentId, taskId)` 从子智能体出站信箱一次性取出任务执行结果。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] AgentId（UInt：子智能体编号）；[1] TaskId（UInt：`SubAgentPost` 返回的任务号）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽序：`[0] state:UInt（0=不存在/1=排队中/2=已完成）, [1] payload:Element, [2] kind:UInt`）

## 映射特点与边界/所有权语义

一次性消费语义（consume-once）：当任务已完成时，取出结果的同时从出站信箱摘除该条目，防止下游循环重复消费同一结果。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentTake
( AgentIdU TaskIdU )
TakeResOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AgentIdU UInt 1 Unlimited Common
TaskIdU UInt 1 Unlimited Common
TakeResOrd String TakeResSlot Unlimited Login
```
