# SubAgentStart

***

映射 `SubAgentStart` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentStart(&ElementOrderSet, &BoolSet, SubAgentStartFunction);
```

- **功能概述**：启动指定子智能体绑定的底层子零轮询机。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] AgentId（UInt：子智能体编号）
- **值域（`BoolSet`）输出结构**：
  BoolSet（底层子机成功进入运行态返回 true，agentId 无效或子机句柄失效返回 false）

## 映射特点与边界/所有权语义

内部通过跨库接口转调 `ZeroPollingRun_Base` 启动驱动线程，并同步更新子智能体登记态为 Running。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentStart
( AgentIdU )
StartOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AgentIdU UInt 1 Unlimited Common
StartOk Bool 0 Unlimited Login
```
