# SubZpdPrivateMap

***

映射 `SubZpdPrivateMap` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdPrivateMap(&ElementOrderSet, &BoolSet, SubZpdPrivateMapFunction);
```

- **功能概述**：向指定子零轮询机的私有映射检索表（PMapSet）注入专属原语映射。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）；[1] MapName（Stream：映射符号名流）；[2] MapView（Map 元素视图，Size == sizeof(Map)）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功注入子机私有表返回 true，句柄或 Map 视图非法返回 false）

## 映射特点与边界/所有权语义

作用域严格受限于该台子机：注入的映射不会污染宿主全局 `UniversalMapSearcherElement`，是赋予不同子智能体差异化私有能力的核心机制。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdPrivateMap
( ZpdHandle MapNameS MapViewE )
BindOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
MapNameS String CustomOp Unlimited Common
MapViewE String MapViewSlot Unlimited Common
BindOk Bool 0 Unlimited Login
```
