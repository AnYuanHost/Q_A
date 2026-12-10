# ContextAssignUnset

***

映射 `ContextAssignUnset` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ContextAssignUnset(&ElementOrderSet, &UIntSet, ContextAssignUnsetFunction);
```

- **功能概述**：将语境指派字典（SLCD）中所有尚未指派的空缺条目统一填为默认语境。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SLCD（目标语境指派字典）；[1] DefaultCtxSI（SuperIndex：兜底语境超索引）
- **值域（`UIntSet`）输出结构**：
  UIntSet（本次实际被填充的未指派条目数量）

## 映射特点与边界/所有权语义

严格遵守「只填空缺、不踩继承」不变式：仅对 SI 槽为空（NullElementSetTest 为真）的条目写入 DefaultCtxSI，必须在 ContextInherit 之后调用以完成自举语境构造闭环。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextAssignUnset
( CtxDict DefaultCtxSI )
FilledCount
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxDict String CtxDictSlot Unlimited Common
DefaultCtxSI SuperIndex 65280 Unlimited Common
FilledCount UInt 101 Unlimited Login
```
