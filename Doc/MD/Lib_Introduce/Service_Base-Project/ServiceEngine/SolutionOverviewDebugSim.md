# SolutionOverviewDebugSim

***

映射 `SolutionOverviewDebugSim` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionOverviewDebugSim(&UniversalSet, &UniversalSet, SolutionOverviewDebugSimFunction);
```

- **功能概述**：专供 `SolutionOverview_Debug_KRS` 在隔离沙盒调试引擎中通过 `SolutionReplace` 替换 解决方案概述知识库（SolutionOverview_KRS） 父方案拆出的 `Untractable` 启发性子任务节点，输出确定性模拟结果并记录 `simTrace` 调用计数。
- **归属知识库**：SandboxDebug_KRS（沙盒调试知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  任意被替换子任务的输入参数元素或 ElementOrder（由 `SolutionOverview_Debug_KRS` 的 `*_DbgReplace` 替换方案传入）
- **值域（`UniversalSet`）产出输出元素**：
  4B UInt / 1B Bool 或预设输出元素（按沙盒调试器 stubs 配置向子任务输出槽写入确定性模拟返回值，并可选触发 sideSets 旁路写槽）

## 映射执行机制与所有权语义

委托宿主同模块 `SvcDebugSimExecute("SolutionOverview_Debug_KRS", Domain, Range)` 执行；全局生产启发字典自动过滤 `*_Debug_KRS`，仅在沙盒调试按需挂载激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionOverviewDebugSim
InElem
OutElem
Tractable
```
