# DebugSuiteDebugSim

***

映射 `DebugSuiteDebugSim` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map DebugSuiteDebugSim(&UniversalSet, &UniversalSet, DebugSuiteDebugSimFunction);
```

- **功能概述**：接收 `UniversalSet` 定义域元素，围绕 `DebugSuiteDebugSim` 目标数据元素 执行「执行映射变换」核心原语任务，并将产出写回 `UniversalSet` 值域元素。
- **归属知识库**：SandboxDebug_KRS（沙盒调试知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  通用任意元素（Element，可接受字节流 Stream、4B UInt、变长 SuperIndex 或多槽序列 ElementOrder） —— 承载待执行「执行映射变换」操作的 `DebugSuiteDebugSim` 目标数据元素 输入载荷
- **值域（`UniversalSet`）产出输出元素**：
  7 槽 ElementOrder 元素序列（写入 `DebugSuiteDebugSim` 目标数据元素 执行「执行映射变换」后的状态码与结果分量）

## 映射执行机制与所有权语义

C++ 实现位于 `Service_Base/h.cpp/ServiceEngine.cpp`（函数 `DebugSuiteDebugSimFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DebugSuiteDebugSim
InElem
OutElem
Tractable
```
