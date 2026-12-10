# SubAgentRegister

***

映射 `SubAgentRegister` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentRegister(&ElementOrderSet, &UIntSet, SubAgentRegisterFunction);
```

- **功能概述**：将一台已创建的子零轮询机句柄登记为具名子智能体并分配信箱。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Name（Stream：子智能体角色名）；[1] SubZpdHandle（UInt：底层子零轮询机句柄）；[2] CapBits（UInt，可选：能力掩码位）
- **值域（`UIntSet`）输出结构**：
  UIntSet（单调递增的 `agentId`，大于 0 表示成功，0 表示参数无效）

## 映射特点与边界/所有权语义

为该子智能体初始化独立的入站请求队列与出站结果信箱（M1 信箱模式），不与任何语境槽共享占用锁。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentRegister
( AgentNameS ZpdHandleU )
AgentIdU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AgentNameS String SolverWorker Unlimited Common
ZpdHandleU UInt 1 Unlimited Common
AgentIdU UInt 101 Unlimited Login
```
