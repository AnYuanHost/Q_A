# ServiceOrderItemKeep

***

映射 `ServiceOrderItemKeep` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceOrderItemKeep(&ElementOrderSet, &ElementOrderSet, ServiceOrderItemKeepFunction);
```

- **功能概述**：按 UInt 下标从元素序列中提取子元素并完整保留原序列不被消费清空。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] OrderEle（目标序列元素）；[1] Index（UInt：零基下标）
- **值域（`ElementOrderSet`）输出结构**：
  子元素独立副本

## 映射特点与边界/所有权语义

在需要对同一复合返回序多次提取不同槽位（如依次取第 0、1、2 槽）的脚本链中避免源序列被置空。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceOrderItemKeep
( ListOrd IdxU )
KeptItem
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
KeptItem UInt 101 Unlimited Login
```
