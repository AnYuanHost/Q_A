# ConstantLoginEmpty

***

映射 `ConstantLoginEmpty` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ConstantLoginEmpty(&ElementOrderSet, &UIntSet, ConstantLoginEmptyFunction);
```

- **功能概述**：在目标语境预注册空占位项（仅建键不赋非空值）。
- **归属知识库**：Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）
- **导出与引擎转发通道**：Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] EES（总环境检索器，共 3 槽）
- **值域（`UIntSet`）输出结构**：
  UIntSet（成功返回 1，失败返回 0）

## 映射特点与边界/所有权语义

三参形态（无值元素槽）：专用于预先开辟跨方案共享输出信箱或待填结果槽，使下游节点签出前键已存在于有序 SubEES 中。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ConstantLoginEmpty
( CtxSI MailboxKeyS EES )
LoginOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 65280 Unlimited Common
MailboxKeyS String OutSlotKey Unlimited Common
EES SuperIndex 1 Unlimited Common
LoginOk UInt 101 Unlimited Login
```
