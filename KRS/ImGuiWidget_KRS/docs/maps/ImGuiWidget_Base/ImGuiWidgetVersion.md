# ImGuiWidgetVersion

***

映射 `ImGuiWidgetVersion` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ImGuiWidgetVersion(&NullElementSet, &NullElementSet, ImGuiWidgetVersionFunction);
```

- **功能概述**：返回控件指令层版本标识流 `"imgui-widget/0.3"`。
- **归属知识库**：ImGuiWidget_KRS（ImGui 控件指令知识库，私域偏移 0x360000，入口 66181）
- **导出与引擎转发通道**：ImGuiWidget_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（忽略输入）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（`"imgui-widget/0.3\0"`）

## 映射特点与边界/所有权语义

零 ImGui 上下文依赖的桥接探针。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ImGuiWidgetVersion
EmptyElement
VerS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
VerS String VerSlot Unlimited Login
```
