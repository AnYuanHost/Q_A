# ServiceRespond

***

映射 `ServiceRespond` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceRespond(&ElementOrderSet, &NullElementSet, ServiceRespondFunction);
```

- **功能概述**：从请求包提取 seq 并将响应三元组原子编码写入 `responses/<seq>.rsp`。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ExchangeDir（Stream）；[1] ReqPkg（原请求类型包）；[2] RespOrder（`ServiceResponseMake` 产出的 `{okPkg, payloadPkg, errPkg}`）
- **值域（`NullElementSet`）输出结构**：
  Bool（写盘并原子改名成功返回 true）

## 映射特点与边界/所有权语义

采用先写 `.tmp` 临时文件再原子重命名为 `.rsp` 的协议，确保前端轮询绝不会读到半写文件；写完同时自动释放写门闩。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceRespond
( SvcDirS SvcPackage RespOrder )
RespDone
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
RespDone UInt 101 Unlimited Login
```
