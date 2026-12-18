# DemoThrowPrepare

***

映射 `DemoThrowPrepare` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map DemoThrowPrepare(&UniversalSet, &UIntSet, DemoThrowPrepareFunction);
```

- **功能概述**：紧邻演示流图中下一个 Untractable 启发性问题节点之前执行，按步骤契约装填共享语境输入槽与本步专属子图替换桩模拟值，并在内核 demoTrace 中打点记录『问题已抛出（thrown）』。
- **归属知识库**：DemoCase_KRS（演示案例知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  4 槽 ElementOrder：[0] DemoCaseId:Stream；[1] StepKey:Stream（步骤标识）；[2] ProblemKey:Stream（即将抛出的启发性问题键）；[3] StepSpec:Stream（紧凑参数与子图替换桩配置串，如 args:K=V;stubs:Child=Stub@Out）
- **值域（`UIntSet`）产出输出元素**：
  StepIndex:UInt（当前抛问题步骤序号 1..K）

## 映射执行机制与所有权语义

调用 SvcSandboxWriteVarUInt 预置语境槽、SvcDbgSimConfigSet 更新替换桩模拟输出并快照当前桩调用基线计数，供后续 DemoSolveVerify 精确计算本步增量命中。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DemoThrowPrepare
( Arg0 Arg1 Arg2 Arg3 )
OutElem
Tractable
```
