# ConstantLogin8Bit

***

映射 `ConstantLogin8Bit` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ConstantLogin8Bit(&ElementOrderSet, &UIntSet, ConstantLogin8BitFunction);
```

- **功能概述**：向总环境检索器的 8Bit 系统引用子检索器（SI=0）写入单字节/引用槽。
- **归属知识库**：Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）
- **导出与引擎转发通道**：Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] QuoteIndex（1 字节 8Bit 槽号或键元素）；[1] Val（待绑定元素副本）；[2] EES（总环境检索器）
- **值域（`UIntSet`）输出结构**：
  UIntSet（成功返回 1，失败返回 0）

## 映射特点与边界/所有权语义

直接操作 EES 系统级 8Bit 快速引用表（SI=0），调用前需避免覆盖内核保留引用槽（如 Quote_CoreKRSSuperIndex / Quote_IntentionalityAllotor）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ConstantLogin8Bit
( SlotIdxS SlotValU EES )
LoginOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
SlotIdxS UInt 16 Unlimited Common
SlotValU UInt 1 Unlimited Common
EES SuperIndex 1 Unlimited Common
LoginOk UInt 101 Unlimited Login
```
