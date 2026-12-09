# SubAgentAttachHost

***

映射 `SubAgentAttachHost` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubAgentAttachHost(&ElementOrderSet, &BoolSet, SubAgentAttachHostFunction);
```

- **功能概述**：向子智能体 DLL 注入宿主全局通用映射检索器（UniversalMapSearcherElement）真表视图。
- **归属知识库**：SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）
- **导出与引擎转发通道**：SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] HostUMSView（宿主 UniversalMapSearcherElement 三槽视图）
- **值域（`BoolSet`）输出结构**：
  BoolSet（挂接成功返回 true，否则返回 false）

## 映射特点与边界/所有权语义

跨库调用前提：`SubAgentStart` / `SubAgentStop` / `SubAgentHeartbeat` 需经宿主 UMS 真表转调 `SubZpd*` 原语，挂接后方可驱动底层子零轮询机。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubAgentAttachHost
( HostUms )
AttachOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
HostUms String HostUmsSlot Unlimited Common
AttachOk Bool 0 Unlimited Login
```
