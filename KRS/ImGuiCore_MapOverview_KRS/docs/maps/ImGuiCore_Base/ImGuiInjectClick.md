# ImGuiInjectClick

***

映射 `ImGuiInjectClick` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ImGuiInjectClick(&ElementOrderSet, &NullElementSet, ImGuiInjectClickFunction);
```

- **功能概述**：在帧前向输入队列注入指定坐标的鼠标左键按下事件（配合下一帧 ImGuiInjectRelease 构成完整点击）。
- **归属知识库**：ImGuiCore_KRS（ImGui 核心知识库，私域偏移 0x350000，入口 66176）
- **导出与引擎转发通道**：ImGuiCore_Base.dll（全部 54 个原语均经 SvcUmsFwdTable 同模块转发，零跨模块堆释放风险）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle:UInt；[1] X:Double；[2] Y:Double
- **值域（`NullElementSet`）输出结构**：
  Bool（允许在 NewFrame 之前调用）

## 映射特点与边界/所有权语义

线程亲和与帧状态机保护：除 Init / IsValid /CoreVersion 及帧前输入注入（InjectClick/Release/Mouse/Char/Wheel）外，其余绘制与布局原语均要求同线程且处于 `ImGuiNewFrame` 与 `ImGuiRender` 之间的 FRAME 态；违例返回 false 并记录 `ImGuiCoreLastErrorCode()`（1=句柄无效，2=线程不符，3=帧序错误，4=创建失败），支持纯 headless 无显示器回归。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ImGuiInjectClick
( WinHandle ClickX ClickY )
InjClickOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
WinHandle UInt 1 Unlimited Common
InjClickOk UInt 101 Unlimited Login
```
