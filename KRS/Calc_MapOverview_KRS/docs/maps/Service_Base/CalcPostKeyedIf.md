# CalcPostKeyedIf

***

映射 `CalcPostKeyedIf` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map CalcPostKeyedIf(&ElementOrderSet, &BoolSet, CalcPostKeyedIfFunction);
```

- **功能概述**：带布尔条件门控的键控启发性子任务投递原语（条件为真才抛出子任务，为假跳过）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine；[1] Cond（Bool：触发条件）；[2] TaskKey（Stream：目标任务键名流）
- **值域（`BoolSet`）输出结构**：
  BoolSet（实际发生投递返回 true，条件为假不投递返回 false）

## 映射特点与边界/所有权语义

AGENTS.md 明确许可保留的条件分支投递原语（如除零检测 `CalcIntDiv`/`CalcIntMod` 分流与循环门控 `UiFrameA/B`），须在 `.pi` 中以 `InspireNext*KeyS` 声明推进目标。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CalcPostKeyedIf
( Engine IsNonZeroB BodyKeyS )
PostedIfB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
PostedIfB UInt 101 Unlimited Login
```
