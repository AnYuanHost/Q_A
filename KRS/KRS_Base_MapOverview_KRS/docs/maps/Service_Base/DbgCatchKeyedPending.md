# DbgCatchKeyedPending

***

映射 `DbgCatchKeyedPending` 接受 `OrderedPairSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map DbgCatchKeyedPending(&OrderedPairSet, &ElementOrderSet, DbgCatchKeyedPendingFunction);
```

- **功能概述**：沙盒调试循环专用的挂起启发节点扫描捕获原语（以 DbgRoutes 登记键表为权威判据）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`OrderedPairSet`）槽位结构**：
  [0] Engine（KRSPollingDrivenZero）；[1] DbgRoutes（已登记的调试路由表）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（BCR 捕获结果序；本轮零命中时保留上一代未消费命中项不覆盖为空）

## 映射特点与边界/所有权语义

内置 SEH 扫描防护与「零命中不抹除待消费 BCR」防抖逻辑，确保子任务启发占位稳定触发子图替换。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
DbgCatchKeyedPending
( Engine DbgRoutes )
BCR
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
BCR UInt 101 Unlimited Login
```
