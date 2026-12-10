# CalcPostKeyedTask

***

映射 `CalcPostKeyedTask` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map CalcPostKeyedTask(&ElementOrderSet, &BoolSet, CalcPostKeyedTaskFunction);
```

- **功能概述**：按任务键名向指定引擎投递挂起启发任务节点（过渡期辅助算子，新方案应优先采用启发占位节点）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine；[1] TaskKey（Stream）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功投递返回 true）

## 映射特点与边界/所有权语义

供历史过渡方案兼容使用；按 AGENTS.md 规范，非自举库无条件推进应改用图 2 启发占位节点。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CalcPostKeyedTask
( Engine TaskKeyS )
PostedB
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
PostedB UInt 101 Unlimited Login
```
