# ContextEnsure

***

映射 `ContextEnsure` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map ContextEnsure(&ElementOrderSet, &BoolSet, ContextEnsureFunction);
```

- **功能概述**：幂等确保指定固定超索引的语境（SubEES）已创建并挂载。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：期望确保的固定语境超索引，如 0xFF00）；[1] EES/Engine（总环境检索器或引擎对象）
- **值域（`BoolSet`）输出结构**：
  BoolSet（已挂载或本次成功新建挂载返回 true，参数非法返回 false）

## 映射特点与边界/所有权语义

将 0xFF00 固定引导语境模式通用化：先线性扫描 EES[EESSubEES] 探测目标 SI，已存在则零开销直接返回 true；未存在则构造默认 SuperIndexSubEES 直接登录（不消耗 Apply 动态号段），天然幂等。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextEnsure
( CtxSI Engine )
ReadyB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 65280 Unlimited Common
Engine SuperIndex 2 Unlimited Common
ReadyB Bool 0 Unlimited Login
```
