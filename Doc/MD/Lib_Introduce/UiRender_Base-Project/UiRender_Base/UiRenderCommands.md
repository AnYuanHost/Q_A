# UiRenderCommands

***

映射 `UiRenderCommands` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiRenderCommands(&NullElementSet, &ElementOrderSet, UiRenderCommandsFunction);
```

- **功能概述**：读取渲染期间用户（或注入点击）触发的交互命令键队列。
- **归属知识库**：UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）
- **导出与引擎转发通道**：UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（`Order<Stream>`：每项为一条由 Button `cmd` 属性触发的命令字符串流，如 `"kb.open:Math_KRS"`）

## 映射特点与边界/所有权语义

将即时模式 GUI 的瞬态布尔点击转化为脚本可在帧后从容路由的命令队列；配合 `UiRenderClearCmds` 完成单帧事件消费。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiRenderCommands
EmptyElement
CmdList
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
CmdList String CmdListSlot Unlimited Login
```
