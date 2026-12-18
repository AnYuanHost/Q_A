# ContextNew

***

映射 `ContextNew` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ContextNew(&NullElementSet, &ElementOrderSet, ContextNewFunction);
```

- **功能概述**：构造空的解决方案语境指派字典（SLCD）实例。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域，无需输入参数）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（初始化完毕的空 SLCD 语境字典元素，可供 ContextAssign / ContextInherit 写入）

## 映射特点与边界/所有权语义

分配全新 SLCD 容器并初始化页表参数，调用方或接收语境槽拥有返回元素所有权。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextNew
EmptyElement
CtxDict
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
CtxDict String CtxDictSlot Unlimited Login
```
