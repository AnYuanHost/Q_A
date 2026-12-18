# UiFrameFlatten

***

映射 `UiFrameFlatten` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameFlatten(&ElementOrderSet, &ElementOrderSet, UiFrameFlattenFunction);
```

- **功能概述**：按深度优先（DFS）前序遍历将界面节点树展平为线性摘要列表。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] NodeTree（界面节点树根元素）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（每项为 `{Kind:Stream, Id:Stream, Depth:UInt, Path:Stream}` 的 4 槽序）

## 映射特点与边界/所有权语义

便于脚本按序审计界面树结构、统计特定控件数量或导出大纲快照。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameFlatten
( IdeTree )
FlatList
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
IdeTree String TreeSlot Unlimited Common
FlatList String FlatSlot Unlimited Login
```
