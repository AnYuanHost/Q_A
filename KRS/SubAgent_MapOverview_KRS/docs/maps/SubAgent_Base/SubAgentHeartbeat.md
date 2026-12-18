# SubAgentHeartbeat

***

映射 `SubAgentHeartbeat` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentHeartbeat(&ElementOrderSet, &ElementOrderSet, SubAgentHeartbeatFunction);
```

- **功能概述**：采集指定子智能体的存活状态、待处理队列深度与底层子机运行态心跳。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] AgentId（UInt：子智能体编号）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（4 槽序：`[0] state:UInt, [1] queued:UInt, [2] done:UInt, [3] subZpdRunning:Bool`）

## 映射特点与边界/所有权语义

非阻塞O(1)探针：主智能体可在等待长耗时子任务期间轮询本原语判断子智能体是否卡死或掉线。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentHeartbeat
( AgentIdU )
HbOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AgentIdU UInt 1 Unlimited Common
HbOrd String HbSlot Unlimited Login
```
