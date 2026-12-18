# ServiceRequestNext

***

映射 `ServiceRequestNext` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceRequestNext(&ElementOrderSet, &ElementOrderSet, ServiceRequestNextFunction);
```

- **功能概述**：扫描服务交换目录认领序号最小的待处理请求文件（`.req`）并解码。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ExchangeDir（Stream：交换目录路径）；[1] TimeoutMs（UInt：超时毫秒数，0 为单次非阻塞扫描）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽序：`[0] hit:Bool, [1] reqPkg:TypedPackage, [2] reqPath:Stream`）

## 映射特点与边界/所有权语义

原子认领防重放：按最小递增序号读取解码后立即删除 `.req` 文件，防止并发循环重复消费同一请求。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceRequestNext
( SvcDirS TimeoutU )
ClaimOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ClaimOrd UInt 101 Unlimited Login
```
