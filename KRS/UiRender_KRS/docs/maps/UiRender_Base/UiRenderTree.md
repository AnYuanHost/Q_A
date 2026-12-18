# UiRenderTree

***

映射 `UiRenderTree` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiRenderTree(&ElementOrderSet, &ElementOrderSet, UiRenderTreeFunction);
```

- **功能概述**：在指定 ImGui 上下文当前帧内递归解释渲染一棵 `UiFrame` 界面节点树。
- **归属知识库**：UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）
- **导出与引擎转发通道**：UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] GuiCtxHandle（UInt：已处于 NewFrame 帧内的 ImGui 上下文句柄）；[1] NodeTree（`UiFrame` 产出的界面节点树）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（渲染报告序：含已绘制节点数、跳过未知 Kind 数、触发按钮数与错误码）

## 映射特点与边界/所有权语义

可观测降级设计：遇到未支持的控件 Kind 不静默丢弃也不崩溃，而是计入 `skipped` 计数并记录名称；若宿主未调用 `QaUiRenderSetUms` 注入 UMS 桥则显式返回 `NoContext(12)` 错误码。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiRenderTree
( GuiCtx IdeTree )
RenderRep
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
GuiCtx UInt 1 Unlimited Common
IdeTree String TreeSlot Unlimited Common
RenderRep String RepSlot Unlimited Login
```
