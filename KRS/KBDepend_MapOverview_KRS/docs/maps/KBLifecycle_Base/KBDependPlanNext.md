# KBDependPlanNext

***

映射 `KBDependPlanNext` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBDependPlanNext(&ElementOrderSet, &ElementOrderSet, KBDependPlanNextFunction);
```

- **功能概述**：从指定依赖拓扑计划句柄中按『底层前置依赖 → 顶层目标库』顺序弹出下一个待『只加载（KBLoadOnlySingle）』的知识库 ID。
- **归属知识库**：KBDepend_KRS（知识库依赖分析知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  [0] PlanId（4B UInt 或数字字符串流：由 KBDependBuildTopoPlan 返回的计划句柄）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] hasMore:UInt(1=取出下一依赖库,0=队列已排空)；[1] currentKBId:Stream；[2] remainingCount:UInt

## 映射执行机制与所有权语义

游标原子递增，天然保证钻石型共享依赖（D 被 B、C 共同依赖）在单次计划中只被弹出一次。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBDependPlanNext
( Arg0 Arg1 )
OutElem
Tractable
```
