# SolutionFactoryNewSolution

***

映射 `SolutionFactoryNewSolution` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionFactoryNewSolution(&ElementOrderSet, &BoolSet, SolutionFactoryNewSolutionFunction);
```

- **功能概述**：在解决方案工厂内部初始化一个新的待装填 Solution 实例容器。
- **归属知识库**：内核基础库（Solution-Project / SolutionFactory，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  SolutionFactory 元素
- **值域（`BoolSet`）输出结构**：
  BoolSet

## 映射特点与边界/所有权语义

必须在装填节点地址与登录登出表之前调用。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SolutionFactoryNewSolution
( FactoryObj )
NewSolOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
FactoryObj String FacSlot Unlimited Common
NewSolOk Bool 0 Unlimited Login
```
