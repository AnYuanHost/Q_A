# BootstrapCatchInspire

***

映射 `BootstrapCatchInspire` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapCatchInspire(&ElementOrderSet, &ElementOrderSet, BootstrapCatchInspireFunction);
```

- **功能概述**：扫描问答流图挂起链并对照 BSDM 解法字典捕获匹配的启发性父问题，生成 BCR 捕获结果项。
- **归属知识库**：Bootstrap_KRS（自举构建知识库，私域偏移 0x020000，入口 65595）
- **导出与引擎转发通道**：Bootstrap_Lib 静态链接进宿主 SvcPMapTable（无跨 DLL 堆边界）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] BSDM；[1] Engine
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（BCR 捕获结果序列，不修改被捕获父节点自身状态）

## 映射特点与边界/所有权语义

自举基础设施级原语：严格遵守「启发性父任务节点在捕获期零状态变更、唯经 SolutionReplace 按 RemoveNode 物理移除完成消费」的生命周期不变式。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
BootstrapCatchInspire
( Engine )
BootOut
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
BootOut UInt 101 Unlimited Login
```
