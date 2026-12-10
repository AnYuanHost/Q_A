# SolutionLanguageExplainManagerConstructAPNodeOrder

***

映射 `SolutionLanguageExplainManagerConstructAPNodeOrder` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionLanguageExplainManagerConstructAPNodeOrder(&ElementOrderSet, &BoolSet, SolutionLanguageExplainManagerConstructAPNodeOrderFunction);
```

- **功能概述**：在解决方案解释管理器（SLM）上预构造前后图的边界交接点索引（ANode / PNode 序）。
- **归属知识库**：内核基础库（Solution-Project / SolutionFactory，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  SLM 元素
- **值域（`BoolSet`）输出结构**：
  BoolSet

## 映射特点与边界/所有权语义

自举构建首步算子：识别局部子图中无前驱入口（ANode）与无后继出口（PNode）以协调 `SolutionReplace` 四边界拼接。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SolutionLanguageExplainManagerConstructAPNodeOrder
( SlmObj )
ApOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
SlmObj String SlmSlot Unlimited Common
ApOk Bool 0 Unlimited Login
```
