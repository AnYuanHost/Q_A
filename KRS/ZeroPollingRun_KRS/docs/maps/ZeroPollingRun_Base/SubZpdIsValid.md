# SubZpdIsValid

***

映射 `SubZpdIsValid` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdIsValid(&ElementOrderSet, &BoolSet, SubZpdIsValidFunction);
```

- **功能概述**：判定子零轮询机句柄在句柄表中是否存活有效。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：待测子机句柄）
- **值域（`BoolSet`）输出结构**：
  BoolSet（存活返回 true，0 或已销毁句柄返回 false）

## 映射特点与边界/所有权语义

O(1)/O(logN) 句柄表只读查询，不触碰子机引擎内部锁。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdIsValid
( ZpdHandle )
ValidB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
ValidB Bool 0 Unlimited Login
```
