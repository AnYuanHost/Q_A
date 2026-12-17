# AssistKBOpCall

***

映射 `AssistKBOpCall` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map AssistKBOpCall(&ElementOrderSet, &ElementOrderSet, AssistKBOpFunction);
```

- **功能概述**：辅助知识库服务请求统一分发算子（处理 `assist.kb.*` 与 `kb.obj.*` 知识库运维指令）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SvcPackage（已解码的服务请求 TLV 类型包）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（可直接交由 `ServiceRespond` 写回的 3 槽响应类型包序）

## 映射特点与边界/所有权语义

现已同步补入 `SvcUmsFwdTable` 同模块转发，使 `AssistKBOp.lan` 脚本模式与 daemon 直派模式行为严格一致。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
AssistKBOpCall
( SvcPackage )
RespOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
RespOrder UInt 101 Unlimited Login
```
