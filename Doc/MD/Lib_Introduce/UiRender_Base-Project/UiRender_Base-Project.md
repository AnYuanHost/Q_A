# UiRender_Base-Project

## 归属与桥接架构

- **对应知识库**：UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）
- **动态库与转发机制**：UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）

## 映射集完备性评估

作为 `UiFrame_Base` 声明树到 `ImGuiCore_Base` 绘制原语之间的解释器层，刻意不静态链接 ImGui，仅通过宿主注入的 UMS 回调按名调用 ImGui 原语；提供整树渲染（Tree）、状态诊断（Status）、交互命令队列拉取与清空（Commands / ClearCmds）以及控件屏幕矩形反查（ItemRect，支撑 DPI 无关的自动化点击验收）6 个完备原语。

## 导出原语清单（共 6 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`UiRenderVersion`](./UiRender_Base/UiRenderVersion.md) | `NullElementSet` | `NullElementSet` | 返回界面渲染知识库版本标识流 |
| [`UiRenderTree`](./UiRender_Base/UiRenderTree.md) | `ElementOrderSet` | `ElementOrderSet` | 在指定 ImGui 上下文当前帧内递归解释渲染一棵 `UiFrame` 界面节点树 |
| [`UiRenderStatus`](./UiRender_Base/UiRenderStatus.md) | `NullElementSet` | `ElementOrderSet` | 读取渲染器累计渲染帧数、挂起交互命令数、UMS 桥就绪态与最近一次错误码 |
| [`UiRenderCommands`](./UiRender_Base/UiRenderCommands.md) | `NullElementSet` | `ElementOrderSet` | 读取渲染期间用户（或注入点击）触发的交互命令键队列 |
| [`UiRenderClearCmds`](./UiRender_Base/UiRenderClearCmds.md) | `NullElementSet` | `BoolSet` | 清空渲染器当前累积的交互命令队列 |
| [`UiRenderItemRect`](./UiRender_Base/UiRenderItemRect.md) | `ElementOrderSet` | `ElementOrderSet` | 按控件 `Id` 查询最近一次渲染采集到的屏幕包围盒矩形坐标 |
