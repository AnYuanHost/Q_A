# SubAgent_Base-Project

## 归属与桥接架构

- **对应知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **动态库与转发机制**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

## 映射集完备性评估

严格遵循「子智能体 = 依附于主智能体的子零轮询机载体 + 身份/能力登记 + M1 进程内双向信箱」模型：生命周期启停委托给 `ZeroPollingRun_Base`（Start / Stop），本库专注于注册注销（Register / Unregister）、点对点与广播任务投递（Post / Broadcast）、一次性结果出队（Take）及状态监控（Heartbeat / List），11 个原语职责正交完备，彻底规避共享语境槽砖化风险。

## 导出原语清单（共 11 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`SubAgentVersion`](./SubAgent_Base/SubAgentVersion.md) | `NullElementSet` | `NullElementSet` | 返回子智能体插件库版本标识流 |
| [`SubAgentAttachHost`](./SubAgent_Base/SubAgentAttachHost.md) | `ElementOrderSet` | `BoolSet` | 向子智能体 DLL 注入宿主全局通用映射检索器（UniversalMapSearcherElement）真表视图 |
| [`SubAgentRegister`](./SubAgent_Base/SubAgentRegister.md) | `ElementOrderSet` | `UIntSet` | 将一台已创建的子零轮询机句柄登记为具名子智能体并分配信箱 |
| [`SubAgentUnregister`](./SubAgent_Base/SubAgentUnregister.md) | `ElementOrderSet` | `BoolSet` | 注销指定子智能体身份并清空回收其双向信箱队列 |
| [`SubAgentStart`](./SubAgent_Base/SubAgentStart.md) | `ElementOrderSet` | `BoolSet` | 启动指定子智能体绑定的底层子零轮询机 |
| [`SubAgentStop`](./SubAgent_Base/SubAgentStop.md) | `ElementOrderSet` | `BoolSet` | 停止指定子智能体绑定的底层子零轮询机（保留身份与信箱） |
| [`SubAgentPost`](./SubAgent_Base/SubAgentPost.md) | `ElementOrderSet` | `UIntSet` | 向指定子智能体入站信箱投递一条按键命名的异步任务请求 |
| [`SubAgentTake`](./SubAgent_Base/SubAgentTake.md) | `ElementOrderSet` | `ElementOrderSet` | 按 `(agentId, taskId)` 从子智能体出站信箱一次性取出任务执行结果 |
| [`SubAgentHeartbeat`](./SubAgent_Base/SubAgentHeartbeat.md) | `ElementOrderSet` | `ElementOrderSet` | 采集指定子智能体的存活状态、待处理队列深度与底层子机运行态心跳 |
| [`SubAgentList`](./SubAgent_Base/SubAgentList.md) | `NullElementSet` | `ElementOrderSet` | 获取当前已登记的全部子智能体全量状态快照列表 |
| [`SubAgentBroadcast`](./SubAgent_Base/SubAgentBroadcast.md) | `ElementOrderSet` | `UIntSet` | 向当前所有存活子智能体的入站信箱广播同一任务键与载荷 |
