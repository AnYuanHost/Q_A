# UiRenderStatus

***

映射 `UiRenderStatus` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiRenderStatus(&NullElementSet, &ElementOrderSet, UiRenderStatusFunction);
```

- **功能概述**：读取渲染器累计渲染帧数、挂起交互命令数、UMS 桥就绪态与最近一次错误码。
- **归属知识库**：UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）
- **导出与引擎转发通道**：UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（状态诊断序）

## 映射特点与边界/所有权语义

排障首选原语：可立即区分「UMS 桥未注入」「句柄不在帧内」与「正常渲染零告警」。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiRenderStatus
EmptyElement
RenderStat
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
RenderStat String StatSlot Unlimited Login
```
