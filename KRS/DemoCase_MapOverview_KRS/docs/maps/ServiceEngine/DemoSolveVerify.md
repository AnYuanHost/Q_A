# DemoSolveVerify

***

映射 `DemoSolveVerify` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map DemoSolveVerify(&UniversalSet, &UIntSet, DemoSolveVerifyFunction);
```

- **功能概述**：作为演示流图中被抛出 Untractable 问题的直接 TraUntractable 后继节点执行，在父方案拆解及 *_DbgReplace 子图替换全部落定后校验实测输出与桩命中增量，并将 demoTrace 推进为『已解决（solved）』。
- **归属知识库**：DemoCase_KRS（演示案例知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  4 槽 ElementOrder：[0] DemoCaseId:Stream；[1] StepKey:Stream；[2] ObservedOut:Element（被抛出问题节点的直接输出槽）；[3] VerifySpec:Stream（期望输出槽与替换桩增量命中契约串，如 out:27;slots:OperandResult=27;stubs:CalcResultForm=1）
- **值域（`UIntSet`）产出输出元素**：
  StepPass:UInt（1=本步问题求解与断言全部通过，0=未通过）

## 映射执行机制与所有权语义

依托零轮询机 BackPushQuestionFlowMap 前驱门控，确保仅当被抛出的问题子图彻底收敛后才触发校验并解锁下一步 DemoThrowPrepare。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DemoSolveVerify
( Arg0 Arg1 Arg2 Arg3 )
OutElem
Tractable
```
