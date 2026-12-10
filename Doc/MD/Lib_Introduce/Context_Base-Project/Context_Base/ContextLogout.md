# ContextLogout

***

映射 `ContextLogout` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map ContextLogout(&ElementOrderSet, &BoolSet, ContextLogoutFunction);
```

- **功能概述**：从总环境检索器摘除指定语境并释放其 SubEES 存储本体。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：待注销的语境超索引）；[1] EES（总环境检索器）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功摘除并释放返回 true，语境不存在或受保护返回 false）

## 映射特点与边界/所有权语义

依次执行 LogoutSubEESEES 摘除登记项与 ReleaseSuperIndexSubEES 释放底层页表；调用前须确保无在途轮询节点正签出该语境中的元素，禁止对内核根语境调用。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextLogout
( CtxSI EES )
LogoutOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 65281 Unlimited Common
EES SuperIndex 1 Unlimited Common
LogoutOk Bool 0 Unlimited Login
```
