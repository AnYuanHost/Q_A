# ThemeLookupColor

***

映射 `ThemeLookupColor` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ThemeLookupColor(&ElementOrderSet, &NullElementSet, ThemeLookupColorFunction);
```

- **功能概述**：在主题配色字节流中按颜色槽码检索对应的 32 位 ARGB 颜色值。
- **归属知识库**：ImGuiTheme_KRS（ImGui 主题知识库，私域偏移 0x370000，入口 66182）
- **导出与引擎转发通道**：ImGuiTheme_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ColorBlob（Stream：`ThemeBuildPreset` 产出的第 2 槽配色流）；[1] SlotCode（UInt：颜色槽编号，如 `2=WindowBg`）
- **值域（`NullElementSet`）输出结构**：
  UInt 元素（命中返回 32 位 `0xAARRGGBB` 无符号整数；未命中或流损坏安全返回 `0`）

## 映射特点与边界/所有权语义

内置 `ThemeDecoder` 长度边界校验，O(N) 扫描无动态泄漏。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ThemeLookupColor
( ColorBlob SlotCodeU )
ArgbU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ColorBlob String ColorBlobSlot Unlimited Common
SlotCodeU UInt 2 Unlimited Common
ArgbU UInt 101 Unlimited Login
```
