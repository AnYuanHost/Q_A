# UIntSuccessor

***

映射 `UIntSuccessor` 接受 `UIntSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map UIntSuccessor(&UIntSet, &UIntSet, UIntSuccessorFunction);
```

- **功能概述**：无符号整数后继映射（输入 UInt 值加 1 写入值域 UInt）。
- **归属知识库**：内核基础库（E_S_M-Project / ESM_Base，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`UIntSet`）槽位结构**：
  UIntSet（单个 32 位无符号整数 `n`）
- **值域（`UIntSet`）输出结构**：
  UIntSet（`n + 1`，32 位无符号回绕语义）

## 映射特点与边界/所有权语义

皮亚诺算术基础后继算子；支持输入与输出绑定同一语境槽做自增计数（`SolutionFactory` 已专门针对同名输入输出槽做防空树保护），但常规方案推荐分离输入输出槽以提升可读性。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UIntSuccessor
CountIn
CountNext
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CountIn UInt 1 Unlimited Common
CountNext UInt 101 Unlimited Login
```
