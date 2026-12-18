# ThemeBuildPreset

***

映射 `ThemeBuildPreset` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ThemeBuildPreset(&ElementOrderSet, &NullElementSet, ThemeBuildPresetFunction);
```

- **功能概述**：按预设编号构建完整主题数据包（配色字节流 + 样式变量字节流）。
- **归属知识库**：ImGuiTheme_KRS（ImGui 主题知识库，私域偏移 0x370000，入口 66182）
- **导出与引擎转发通道**：ImGuiTheme_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] PresetId（UInt：`0=Dark` 默认深色，`1=Light` 浅色，`2=HighContrast` 高对比；未知值自动回退 Dark）
- **值域（`NullElementSet`）输出结构**：
  ElementOrderSet（4 槽序：`[0] colorCount:UInt, [1] varCount:UInt, [2] colorBlob:Stream, [3] styleVarBlob:Stream`）

## 映射特点与边界/所有权语义

纯数据生成，不触碰 `GImGui` 全局上下文，生成的配色流可交由 `ThemeLookupColor` 查询或逐项应用到 `ImGuiSetStyleColor`。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ThemeBuildPreset
( PresetIdU )
ThemePkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
PresetIdU UInt 0 Unlimited Common
ThemePkg String ThemePkgSlot Unlimited Login
```
