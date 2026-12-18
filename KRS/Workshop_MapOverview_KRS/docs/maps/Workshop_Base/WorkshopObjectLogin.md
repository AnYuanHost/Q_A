# WorkshopObjectLogin

***

映射 `WorkshopObjectLogin` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopObjectLogin(&ElementOrderSet, &NullElementSet, WorkshopObjectLoginFunction);
```

- **功能概述**：在目标知识库语境的 ISM 分配器中申请新超索引并挂载空意向性对象。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：目标库语境 SI）；[1] Offset（UInt：目标库私域偏移基址，如 0x0A0000）；[2] EES（总环境检索器）
- **值域（`NullElementSet`）输出结构**：
  SuperIndex 元素（新分配并注册入 SubEES 的对象超索引；失败为空）

## 映射特点与边界/所有权语义

自动物化或复用该库缓存的 ISM 分配器，分配新 SI 并向目标语境挂载空意向性对象；后续需调用 WorkshopPersist 将更新后的 ISID/空序落盘。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopObjectLogin
( CtxSI KbOffsetU EES )
NewObjSI
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 655360 Unlimited Common
KbOffsetU UInt 655360 Unlimited Common
EES SuperIndex 1 Unlimited Common
NewObjSI SuperIndex 655400 Unlimited Login
```
