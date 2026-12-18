# BootstrapBuildKeyedSolution

***

映射 `BootstrapBuildKeyedSolution` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapBuildKeyedSolution(&ElementOrderSet, &UIntSet, BootstrapBuildKeyedSolutionFunction);
```

- **功能概述**：消费紧凑构建域（BKDom）中的捕获项并按匹配键的 SLM 执行子图构建与 `SolutionReplace` 物理替换。
- **归属知识库**：Bootstrap_KRS（自举构建知识库，私域偏移 0x020000，入口 65595）
- **导出与引擎转发通道**：Bootstrap_Lib 静态链接进宿主 SvcPMapTable（无跨 DLL 堆边界）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] BKDom（`ServiceRouteDomain` 产出的奇数长紧凑域）；[1] Engine
- **值域（`UIntSet`）输出结构**：
  UIntSet（本轮完成构建并替换入图的子方案实例数）

## 映射特点与边界/所有权语义

自举基础设施级原语：严格遵守「启发性父任务节点在捕获期零状态变更、唯经 SolutionReplace 按 RemoveNode 物理移除完成消费」的生命周期不变式。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
BootstrapBuildKeyedSolution
( Engine )
BootOut
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
BootOut UInt 101 Unlimited Login
```
