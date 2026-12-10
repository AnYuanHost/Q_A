# CopyElementOrder

***

映射 `CopyElementOrder` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map CopyElementOrder(&ElementOrderSet, &ElementOrderSet, CopyElementOrderFunction);
```

- **功能概述**：复制元素序列顶层结构与各槽描述符至目标元素序列。
- **归属知识库**：内核基础库（E_S_M-Project / ESM_Base，静态登记于 ESM_Manage_Lib 名序表）
- **导出与引擎转发通道**：宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  ElementOrderSet（源元素序）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（复制生成的目标元素序）

## 映射特点与边界/所有权语义

复制序列容器骨架与子槽浅描述符；若需递归克隆异构子树应使用 `DeepCopyElement`，对含 SuperIndex 窄叶的异构树则应优先使用本映射或逐槽复制。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CopyElementOrder
( SrcOrder )
DstOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
SrcOrder String SrcOrdSlot Unlimited Common
DstOrder String DstOrdSlot Unlimited Login
```
