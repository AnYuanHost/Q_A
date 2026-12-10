# ConstantLoginString

***

映射 `ConstantLoginString` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ConstantLoginString(&ElementOrderSet, &UIntSet, ConstantLoginStringFunction);
```

- **功能概述**：向目标语境幂等登录并写入 UTF-8/字节流常量副本。
- **归属知识库**：Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）
- **导出与引擎转发通道**：Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（Stream/SuperIndex：常量项键）；[2] Val（Stream：待写入字符串字节流）；[3] EES（ElementEnvironmentSearcher：总检索器，沙盒脚本亦可传 Engine）
- **值域（`UIntSet`）输出结构**：
  UIntSet（成功写入返回 1，参数不足或检索器无效返回 0）

## 映射特点与边界/所有权语义

幂等覆盖写：若键未在目标 SubEES 登录，先执行 LoginElementEnvironmentSearcher + SortElementEnvironmentSearcher，再深拷贝字节流 Put 入槽；不会夺取调用方输入缓冲所有权，跨轮重复调用安全。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ConstantLoginString
( CtxSI ConstKeyS HelloS Engine )
LoginOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 65280 Unlimited Common
ConstKeyS String GreetingKey Unlimited Common
HelloS String HelloQA Unlimited Common
Engine SuperIndex 2 Unlimited Common
LoginOk UInt 101 Unlimited Login
```
