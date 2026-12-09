# ConstantLoginSuperIndex

***

映射 `ConstantLoginSuperIndex` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ConstantLoginSuperIndex(&ElementOrderSet, &UIntSet, ConstantLoginSuperIndexFunction);
```

- **功能概述**：向目标语境幂等登录并写入变长超索引（SuperIndex）常量。
- **归属知识库**：Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）
- **导出与引擎转发通道**：Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] Val（SuperIndex：1~4 字节变长超索引）；[3] EES（总环境检索器）
- **值域（`UIntSet`）输出结构**：
  UIntSet（成功返回 1，失败返回 0）

## 映射特点与边界/所有权语义

专用于跨知识库对象引用或语境句柄的常量化落槽；注意 SuperIndex 为窄叶元素而非嵌套元素树，内部采用字节级独立拷贝而非树深拷贝，防止把超索引字节误解释为 Element* 导致访问违例。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ConstantLoginSuperIndex
( CtxSI RefKeyS TargetSI EES )
LoginOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 65280 Unlimited Common
RefKeyS String TargetRef Unlimited Common
TargetSI SuperIndex 65536 Unlimited Common
EES SuperIndex 1 Unlimited Common
LoginOk UInt 101 Unlimited Login
```
