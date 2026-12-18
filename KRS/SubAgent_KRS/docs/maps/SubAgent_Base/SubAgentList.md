# SubAgentList

***

映射 `SubAgentList` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentList(&NullElementSet, &ElementOrderSet, SubAgentListFunction);
```

- **功能概述**：获取当前已登记的全部子智能体全量状态快照列表。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（每项为 `{agentId:UInt, name:Stream, state:UInt, queued:UInt, done:UInt}` 的 5 槽描述序）

## 映射特点与边界/所有权语义

线程安全全表快照，供协调方案与前端监控视图展示多智能体拓扑。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentList
EmptyElement
AgentListOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
AgentListOrd String AgentListSlot Unlimited Login
```
