# WidgetDecodeCmd

***

映射 `WidgetDecodeCmd` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map WidgetDecodeCmd(&ElementOrderSet, &NullElementSet, WidgetDecodeCmdFunction);
```

- **功能概述**：解析并校验控件指令块字节流的完整性，返回指令总数与首条控键码。
- **归属知识库**：ImGuiWidget_KRS（ImGui 控件指令知识库，私域偏移 0x360000，入口 66181）
- **导出与引擎转发通道**：ImGuiWidget_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CmdBlob（Stream：`WidgetEncodeCmd` 产出的二进制指令块）
- **值域（`NullElementSet`）输出结构**：
  ElementOrderSet（2 槽序：`[0] cmdCount:UInt, [1] firstCmdCode:UInt`；若长度越界或类型码非法则返回 false）

## 映射特点与边界/所有权语义

内置严格边界检查（`Off + 8 + L <= Size_`），任何截断或畸形字节块均在解码期安全拦截，绝不越界读。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WidgetDecodeCmd
( CmdBlob )
DecSummary
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CmdBlob String BlobSlot Unlimited Common
DecSummary String DecSlot Unlimited Login
```
