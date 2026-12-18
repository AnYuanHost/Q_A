# ImGuiDebugSim

***

映射 `ImGuiDebugSim` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ImGuiDebugSim(&ElementOrderSet, &NullElementSet, ImGuiDebugSimFunction);
```

- **功能概述**：`ImGui_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 ImGuiCore_KRS / ImGuiWidget_KRS / ImGuiTheme_KRS 的父子任务拆分验证）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SimTaskTag（Stream：被替换的启发性子任务键名，如 `"CalcResultForm"`）；[1] SimOutVal（UInt/Bool/Stream：默认确定性模拟输出值）；[2..N] ParentArgs（可选：承接父方案传入的全部实参叶，用于核验父→子参数树绑定完整性）
- **值域（`NullElementSet`）输出结构**：
  与目标子任务输出槽同构的值元素（支持 UInt / Bool / Stream 自动类型保持，亦可由 `sandbox.dbg.case` 的 `stubs[key].out` 在线覆写）

## 映射特点与边界/所有权语义

专为 `ImGui_Debug_KRS` → `SandboxDebug_KRS` 子图替换模拟机制打造，覆盖 ImGui 仪表盘与多窗口组合子任务（ImGuiShellFrame / ImGuiDemoTrio / ImGuiStageInit..Teardown / CounterWindow / FormInput / ListPanel）：执行时一方面向父方案输出槽写入确定性模拟值（并可按 `stubs[key].set` 同步写入 `0xFF00` 共享 Common 伴随槽），另一方面向内核 `gDbgSimTrace` 记录 `ImGui_Debug_KRS` 命中次数、实参元数与输出快照，供 `expectStubs` 严格断言「父方案拆出的 Untractable 子任务确实已被捕获并经 SolutionReplace 子图替换执行」。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ImGuiDebugSim
( SimTaskTagS SimDefaultOutU ArgInU )
SimOutSlot
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
SimOutSlot UInt 101 Unlimited Login
```
