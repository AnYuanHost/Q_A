# ImGuiTheme_Base-Project

## 归属与桥接架构

- **对应知识库**：ImGuiTheme_KRS（ImGui 主题知识库，私域偏移 0x370000，入口 66182）
- **动态库与转发机制**：ImGuiTheme_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

## 映射集完备性评估

专注管理界面配色表（`[u32 N]{[u32 槽码][u32 ARGB]}×N`）与样式变量表（`[u32 N]{[u32 变量码][f64 值]}×N`），内置 Dark（0，与前端 `#10141a` 同调）/ Light（1）/ HighContrast（2，高对比无圆角）三套预设及按槽检索，3 个原语零渲染耦合。

## 导出原语清单（共 3 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ImGuiThemeVersion`](./ImGuiTheme_Base/ImGuiThemeVersion.md) | `NullElementSet` | `NullElementSet` | 返回主题知识库版本标识流 `"imgui-theme/0.4"` |
| [`ThemeBuildPreset`](./ImGuiTheme_Base/ThemeBuildPreset.md) | `ElementOrderSet` | `NullElementSet` | 按预设编号构建完整主题数据包（配色字节流 + 样式变量字节流） |
| [`ThemeLookupColor`](./ImGuiTheme_Base/ThemeLookupColor.md) | `ElementOrderSet` | `NullElementSet` | 在主题配色字节流中按颜色槽码检索对应的 32 位 ARGB 颜色值 |
