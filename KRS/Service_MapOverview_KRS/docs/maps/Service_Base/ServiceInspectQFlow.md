# ServiceInspectQFlow

***

映射 `ServiceInspectQFlow` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceInspectQFlow(&ElementOrderSet, &ElementOrderSet, ServiceInspectQFlowFunction);
```

- **功能概述**：采集零轮询机当前实时问答流图（QuestionFlowMap）的节点、前后驱有向边与状态计数快照。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine（KRSPollingDrivenZero 引擎实例）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（TagOrder 对象：`{nodes, edges, counts}`）

## 映射特点与边界/所有权语义

完整导出每个存活节点的地址、映射名、6 种激活态标志与前驱/后继连接。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceInspectQFlow
( Engine )
QFlowSnapPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
QFlowSnapPkg UInt 101 Unlimited Login
```
