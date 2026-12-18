# ContextSelect

***

映射 `ContextSelect` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ContextSelect(&ElementOrderSet, &NullElementSet, ContextSelectFunction);
```

- **功能概述**：在语境指派字典（SLCD）中按语境信息键查询已指派的语境超索引。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SLCD（语境指派字典元素）；[1] Key（Stream：参数或语境信息键字节流）
- **值域（`NullElementSet`）输出结构**：
  SuperIndex 元素（命中且已指派时返回对应语境 SI 副本；键不存在或尚未指派时返回空元素）

## 映射特点与边界/所有权语义

纯只读查询原语，不修改 SLCD 内部顺序与槽位；适合在语境构造脚本中检查特定参数是否已获父任务继承。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextSelect
( CtxDict KeyNameS )
FoundCtxSI
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxDict String CtxDictSlot Unlimited Common
KeyNameS String OperandA Unlimited Common
FoundCtxSI SuperIndex 65280 Unlimited Login
```
