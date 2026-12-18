# WidgetEncodeCmd

***

映射 `WidgetEncodeCmd` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map WidgetEncodeCmd(&ElementOrderSet, &NullElementSet, WidgetEncodeCmdFunction);
```

- **功能概述**：将控键码与类型化参数序列编码为中立二进制控件指令块字节流。
- **归属知识库**：ImGuiWidget_KRS（ImGui 控件指令知识库，私域偏移 0x360000，入口 66181）
- **导出与引擎转发通道**：ImGuiWidget_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CmdCode（UInt：控件指令操作码）；[1..N] Params（各类型参数元素：UInt/Int/Double/Bool/Stream）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（含前导 u32 指令计数与完整参数 TLV 载荷的紧凑字节块）

## 映射特点与边界/所有权语义

自动回填参数个数并按字节对齐序列化，产出的字节块可跨语境存储或交由解码器校验回放。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WidgetEncodeCmd
( CmdCodeU LabelS )
CmdBlob
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CmdCodeU UInt 1 Unlimited Common
LabelS String ClickMe Unlimited Common
CmdBlob String BlobSlot Unlimited Login
```
