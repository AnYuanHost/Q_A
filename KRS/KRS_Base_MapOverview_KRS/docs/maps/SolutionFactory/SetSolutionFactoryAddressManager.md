# SetSolutionFactoryAddressManager

***

映射 `SetSolutionFactoryAddressManager` 接受 `OrderedPairSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SetSolutionFactoryAddressManager(&OrderedPairSet, &BoolSet, SetSolutionFactoryAddressManagerFunction);
```

- **功能概述**：向解决方案工厂实例绑定问答流图节点地址创建管理器（ACM）。
- **归属知识库**：内核基础库（Solution-Project / SolutionFactory，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`OrderedPairSet`）槽位结构**：
  OrderedPairSet（`<AddressCreaterManager, SolutionFactory>`）
- **值域（`BoolSet`）输出结构**：
  BoolSet

## 映射特点与边界/所有权语义

注意 ACM 内部的 QuestionFlowMap 引用必须与当前实时引擎流图一致，避免新节点扩页落入旧图。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SetSolutionFactoryAddressManager
( AcmObj FactoryObj )
BindAcmOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
AcmObj String AcmSlot Unlimited Common
FactoryObj String FacSlot Unlimited Common
BindAcmOk Bool 0 Unlimited Login
```
