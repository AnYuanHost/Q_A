# DemoStageBegin

***

映射 `DemoStageBegin` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map DemoStageBegin(&UniversalSet, &UIntSet, DemoStageBeginFunction);
```

- **功能概述**：在各 <Domain>_Demo_KRS 演示解决方案的后置流图首节点执行，清空并初始化内核演示阶段轨迹表（demoTrace），登记当前演示案例标识与总抛问题步数。
- **归属知识库**：DemoCase_KRS（演示案例知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  3 槽 ElementOrder：[0] DemoCaseId:Stream（演示案例唯一标识）；[1] DemoTitle:Stream（演示案例标题）；[2] TotalSteps:UInt（计划顺序抛出的问题总步数）
- **值域（`UIntSet`）产出输出元素**：
  StageSeq:UInt（演示会话递增序号，>=1）

## 映射执行机制与所有权语义

持锁复位 gDemoSteps 队列并推进 gDemoSessionSeq，使每次 sandbox.step 与 sandbox.dbg.case 逐轮快照均可同步携带实时 demoTrace。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DemoStageBegin
( Arg0 Arg1 Arg2 Arg3 )
OutElem
Tractable
```
