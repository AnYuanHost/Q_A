# UiRenderItemRect

***

映射 `UiRenderItemRect` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiRenderItemRect(&ElementOrderSet, &ElementOrderSet, UiRenderItemRectFunction);
```

- **功能概述**：按控件 `Id` 查询最近一次渲染采集到的屏幕包围盒矩形坐标。
- **归属知识库**：UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）
- **导出与引擎转发通道**：UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ItemId（Stream：目标控件在 `UiFrame` 树中的 `Id` 字符串流）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（5 槽序：`[0] found:Bool, [1] x0:Double, [2] y0:Double, [3] x1:Double, [4] y1:Double`）

## 映射特点与边界/所有权语义

消除自动化 UI 回归对硬编码像素坐标的脆弱依赖：先渲染一帧采集真实布局矩形，再取中心点喂给 `ImGuiInjectClick`，天然免疫字体/边距/DPI 变化。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiRenderItemRect
( ItemIdS )
RectOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ItemIdS String btn_submit Unlimited Common
RectOrd String RectSlot Unlimited Login
```
