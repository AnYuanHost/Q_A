# ImGuiWidget_Base-Project

## 归属与桥接架构

- **对应知识库**：ImGuiWidget_KRS（ImGui 控件指令知识库，私域偏移 0x360000，入口 66181）
- **动态库与转发机制**：ImGuiWidget_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

## 映射集完备性评估

提供与具体渲染后端解耦的中立二进制控件指令块编解码（`[u32 指令数]{[u32 控键码][u32 参数数][{类型,长度,载荷}×P]}×N`），由 `WidgetEncodeCmd`、`WidgetDecodeCmd` 与 `ImGuiWidgetVersion` 3 个原语构成自包含编解码代数。

## 导出原语清单（共 3 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ImGuiWidgetVersion`](./ImGuiWidget_Base/ImGuiWidgetVersion.md) | `NullElementSet` | `NullElementSet` | 返回控件指令层版本标识流 `"imgui-widget/0.3"` |
| [`WidgetEncodeCmd`](./ImGuiWidget_Base/WidgetEncodeCmd.md) | `ElementOrderSet` | `NullElementSet` | 将控键码与类型化参数序列编码为中立二进制控件指令块字节流 |
| [`WidgetDecodeCmd`](./ImGuiWidget_Base/WidgetDecodeCmd.md) | `ElementOrderSet` | `NullElementSet` | 解析并校验控件指令块字节流的完整性，返回指令总数与首条控键码 |
