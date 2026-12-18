# UiRenderClearCmds

***

映射 `UiRenderClearCmds` 接受 `NullElementSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map UiRenderClearCmds(&NullElementSet, &BoolSet, UiRenderClearCmdsFunction);
```

- **功能概述**：清空渲染器当前累积的交互命令队列。
- **归属知识库**：UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）
- **导出与引擎转发通道**：UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`BoolSet`）输出结构**：
  BoolSet（清空完成返回 true）

## 映射特点与边界/所有权语义

通常在每帧消费完 `UiRenderCommands` 后调用，防止上一帧点击命令在下一帧被重复分发。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiRenderClearCmds
EmptyElement
ClearOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
ClearOk Bool 0 Unlimited Login
```
