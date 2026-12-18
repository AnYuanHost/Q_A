# UiFrameInspire

***

映射 `UiFrameInspire` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameInspire(&ElementOrderSet, &UIntSet, UiFrameInspireFunction);
```

- **功能概述**：遍历界面节点树并将尚未派发的业务区域作为 `ui/<Kind>/<Id>` 启发性问题投递入引擎。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine（KRSPollingDrivenZero 引擎实例）；[1] NodeTree（界面节点树，成功后就地标记 Inspire 已投递位）
- **值域（`UIntSet`）输出结构**：
  UIntSet（本次新投递进问答流图的启发性节点个数）

## 映射特点与边界/所有权语义

自带去重幂等位（Inspire flag）：同一棵树重复调用返回 0，不会重复抛出相同面板的构建任务。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameInspire
( Engine IdeTree )
PostedCountU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
IdeTree String TreeSlot Unlimited Common
PostedCountU UInt 101 Unlimited Login
```
