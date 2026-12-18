# SubAgentBroadcast

***

映射 `SubAgentBroadcast` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentBroadcast(&ElementOrderSet, &UIntSet, SubAgentBroadcastFunction);
```

- **功能概述**：向当前所有存活子智能体的入站信箱广播同一任务键与载荷。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TaskKey（Stream：广播任务键名流）；[1] Payload（Element，可选：广播载荷，每个接收方各获一份深拷贝）
- **值域（`UIntSet`）输出结构**：
  UIntSet（本次成功接收广播入队的子智能体数量）

## 映射特点与边界/所有权语义

一对多扇出原语：内部对每个存活子智能体分别深拷贝载荷入队，互不共享底层缓冲区。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentBroadcast
( TaskKeyS PayloadS )
SentCountU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
TaskKeyS String SyncEpoch Unlimited Common
PayloadS String Epoch1 Unlimited Common
SentCountU UInt 101 Unlimited Login
```
