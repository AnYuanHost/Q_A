# UiFrameIde

***

映射 `UiFrameIde` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameIde(&NullElementSet, &ElementOrderSet, UiFrameIdeFunction);
```

- **功能概述**：构造与前端工作台同构的标准四区 IDE 界面根节点树（活动栏/侧栏/编辑区/底部面板）。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（层次化 UI 节点树根元素）

## 映射特点与边界/所有权语义

开箱即用的标准宿主布局模板，可直接喂给 `UiFrameValidate` 校验或 `UiRenderTree` 渲染。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameIde
EmptyElement
IdeTree
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
IdeTree String TreeSlot Unlimited Login
```
