# ContextApply

***

映射 `ContextApply` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ContextApply(&ElementOrderSet, &NullElementSet, ContextApplyFunction);
```

- **功能概述**：向总环境检索器动态申请并挂载一个全新 SuperIndexSubEES 语境。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] EES（ElementEnvironmentSearcher：总环境检索器，或含 EES 的宿主元素）
- **值域（`NullElementSet`）输出结构**：
  SuperIndex 元素（新分配并完成 LoginSubEESEES 挂载的语境超索引；失败为空）

## 映射特点与边界/所有权语义

内部串联 ApplySubEESSuperIndex → NewSuperIndexSubEESDefaultParameter → NewSuperIndexSubEES → LoginSuperIndexSubEESMapSet → LoginSubEESEES 五步原子装配；返回的新语境可立即用于承载局部会话参数，用毕须配对 ContextLogout 释放。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextApply
( EES )
NewCtxSI
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EES SuperIndex 1 Unlimited Common
NewCtxSI SuperIndex 65281 Unlimited Login
```
