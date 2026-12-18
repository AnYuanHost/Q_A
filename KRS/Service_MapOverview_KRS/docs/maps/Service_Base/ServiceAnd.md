# ServiceAnd

***

映射 `ServiceAnd` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceAnd(&ElementOrderSet, &NullElementSet, ServiceAndFunction);
```

- **功能概述**：对两个布尔条件执行逻辑与（AND）组合判定。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] BoolA（Bool）；[1] BoolB（Bool）
- **值域（`NullElementSet`）输出结构**：
  Bool（两者皆真返回 true）

## 映射特点与边界/所有权语义

服务路由与门闩双重条件合取原语（如 `请求命中 && !WriteBusy`）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceAnd
( CondA CondB )
BothTrueB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
BothTrueB UInt 101 Unlimited Login
```
