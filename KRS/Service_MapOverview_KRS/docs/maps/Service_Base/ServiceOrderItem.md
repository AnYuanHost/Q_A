# ServiceOrderItem

***

映射 `ServiceOrderItem` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceOrderItem(&ElementOrderSet, &ElementOrderSet, ServiceOrderItemFunction);
```

- **功能概述**：按 UInt 下标从元素序列中提取子元素的深拷贝。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] OrderEle（目标序列元素）；[1] Index（UInt：4 字节零基下标）
- **值域（`ElementOrderSet`）输出结构**：
  子元素深拷贝（越界或下标非 4 字节 UInt 时安全返回空）

## 映射特点与边界/所有权语义

注意下标槽必须是 4 字节 UInt（不能传 2/3 字节裸 SuperIndex）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceOrderItem
( ListOrd IdxU )
ItemCopy
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ItemCopy UInt 101 Unlimited Login
```
