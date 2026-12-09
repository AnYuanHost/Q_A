# ContextInherit

***

映射 `ContextInherit` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ContextInherit(&ElementOrderSet, &UIntSet, ContextInheritFunction);
```

- **功能概述**：从父任务匹配包（SMRP/SMPP）或源 SLCD 向目标 SLCD 继承同名参数的语境指派。
- **归属知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **导出与引擎转发通道**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Source（SMRP 解决方案匹配结果包、SMPP 参数匹配包或上游 SLCD）；[1] TargetSLCD（当前待构建子方案的 SLCD 副本）
- **值域（`UIntSet`）输出结构**：
  UIntSet（成功匹配并继承语境超索引的参数条目个数）

## 映射特点与边界/所有权语义

多态识别源容器形状：若输入为 SMRP 则自动下钻 `SMRP → SMPP → SMPP_Context` 提取父节点实际绑定语境，仅填充目标 SLCD 中同名且尚未指派的槽位，保障父子任务通过同一语境项零拷贝交接数据。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ContextInherit
( CurMatchPkg CurCtxDict )
InheritedCount
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CurMatchPkg String MatchPkgSlot Unlimited Common
CurCtxDict String CtxDictSlot Unlimited Common
InheritedCount UInt 101 Unlimited Login
```
