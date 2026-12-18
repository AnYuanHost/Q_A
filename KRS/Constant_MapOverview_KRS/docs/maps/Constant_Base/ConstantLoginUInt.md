# ConstantLoginUInt

***

映射 `ConstantLoginUInt` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ConstantLoginUInt(&ElementOrderSet, &UIntSet, ConstantLoginUIntFunction);
```

- **功能概述**：向目标语境幂等登录并写入 32 位无符号整型（UInt）常量。
- **归属知识库**：Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）
- **导出与引擎转发通道**：Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] Val（UInt：4 字节无符号整数）；[3] EES/Engine（总检索器或零轮询机引擎）
- **值域（`UIntSet`）输出结构**：
  UIntSet（成功返回 1，失败返回 0）

## 映射特点与边界/所有权语义

Service_Base 内置同构加速实现并同步导出于 Constant_Base.dll；支持直接传入 Engine 自动解包 KRSPDZ_EES，先探测后 Login+Sort+Put 独立 UInt 副本，避免共享常量缓冲在收尾阶段被二次释放。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ConstantLoginUInt
( CtxSI NumKeyS InitValU Engine )
LoginOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 65280 Unlimited Common
NumKeyS String LimitKey Unlimited Common
InitValU UInt 42 Unlimited Common
Engine SuperIndex 2 Unlimited Common
LoginOk UInt 101 Unlimited Login
```
