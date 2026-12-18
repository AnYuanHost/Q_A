# SubAgentPost

***

映射 `SubAgentPost` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentPost(&ElementOrderSet, &UIntSet, SubAgentPostFunction);
```

- **功能概述**：向指定子智能体入站信箱投递一条按键命名的异步任务请求。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] AgentId（UInt：目标子智能体编号）；[1] TaskKey（Stream：任务键名流）；[2] Payload（Element，可选：附加输入载荷）
- **值域（`UIntSet`）输出结构**：
  UIntSet（单调递增的 `taskId`，大于 0 表示入队成功，0 表示目标不存在）

## 映射特点与边界/所有权语义

采用深拷贝入队移交所有权：调用方原缓冲不受影响，子智能体消费任务与主智能体后续节点完全解耦，彻底避免共享语境槽签出锁死。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentPost
( AgentIdU TaskKeyS PayloadS )
TaskIdU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AgentIdU UInt 1 Unlimited Common
TaskKeyS String SubVerify Unlimited Common
PayloadS String InputData Unlimited Common
TaskIdU UInt 101 Unlimited Login
```
