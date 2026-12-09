# SolutionFactoryConstructLoginOut

***

映射 `SolutionFactoryConstructLoginOut` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionFactoryConstructLoginOut(&ElementOrderSet, &BoolSet, SolutionFactoryConstructLoginOutFunction);
```

- **功能概述**：按参数表（SLPD）的 Login/Logout/Common 属性构造该解决方案实例的语境项生命周期表。
- **归属知识库**：内核基础库（Solution-Project / SolutionFactory，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  SolutionFactory 元素
- **值域（`BoolSet`）输出结构**：
  BoolSet

## 映射特点与边界/所有权语义

决定方案部署时哪些局部槽需自动在语境登录、收尾时哪些临时槽可安全回收。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SolutionFactoryConstructLoginOut
( FactoryObj )
LoginOutOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
FactoryObj String FacSlot Unlimited Common
LoginOutOk Bool 0 Unlimited Login
```
