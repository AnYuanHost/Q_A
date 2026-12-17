# ServiceInspectMachine

***

映射 `ServiceInspectMachine` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceInspectMachine(&ElementOrderSet, &ElementOrderSet, ServiceInspectMachineFunction);
```

- **功能概述**：采集零轮询机本体运行状态（名称、角色、递归状态、轮次、在途派单数及问答流图摘要）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine（KRSPollingDrivenZero）；[1] ServedCount（UInt：已处理请求计数）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（TagOrder 机件状态包）

## 映射特点与边界/所有权语义

前端顶栏连接心跳与机件状态仪表的核心观测原语。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceInspectMachine
( Engine ServedU )
MachSnapPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
MachSnapPkg UInt 101 Unlimited Login
```
