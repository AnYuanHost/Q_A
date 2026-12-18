# BootstrapConstructSolution

***

映射 `BootstrapConstructSolution` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapConstructSolution(&ElementOrderSet, &ElementOrderSet, BootstrapConstructSolutionFunction);
```

- **功能概述**：按 BCR 捕获项与已指派语境字典构造待拼入全局流图的局部子图实例。
- **归属知识库**：Bootstrap_KRS（自举构建知识库，私域偏移 0x020000，入口 65595）
- **导出与引擎转发通道**：Bootstrap_Lib 静态链接进宿主 SvcPMapTable（无跨 DLL 堆边界）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] BCR；[1] BSDM；[2] Engine；[3] ACM
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（构造结果包）

## 映射特点与边界/所有权语义

自举基础设施级原语：严格遵守「启发性父任务节点在捕获期零状态变更、唯经 SolutionReplace 按 RemoveNode 物理移除完成消费」的生命周期不变式。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
BootstrapConstructSolution
( Engine )
BootOut
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
BootOut UInt 101 Unlimited Login
```
