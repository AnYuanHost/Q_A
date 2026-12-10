# SolutionFactoryGetSolution

***

映射 `SolutionFactoryGetSolution` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionFactoryGetSolution(&ElementOrderSet, &ElementOrderSet, SolutionFactoryGetSolutionFunction);
```

- **功能概述**：从已完成装配的解决方案工厂移出最终构建好的 Solution 实例供 `SolutionReplace` 拼入全局流图。
- **归属知识库**：内核基础库（Solution-Project / SolutionFactory，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  SolutionFactory 元素
- **值域（`ElementOrderSet`）输出结构**：
  Solution 元素

## 映射特点与边界/所有权语义

`BootstrapInspireBuild.lan` 构建链收官算子。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SolutionFactoryGetSolution
( FactoryObj )
BuiltSolution
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
FactoryObj String FacSlot Unlimited Common
BuiltSolution String BuiltSolSlot Unlimited Login
```
