# KBUnloadFlowEvalCandidate

***

映射 `KBUnloadFlowEvalCandidate` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map KBUnloadFlowEvalCandidate(&UniversalSet, &UniversalSet, KBUnloadFlowEvalCandidateFunction);
```

- **功能概述**：供卸载流程分支筛选器（KBUnloadPolicyFilter）调用：综合静态种子保护、当前挂载态、活动上游依赖计数与调用方策略码，输出精确五路分支裁决标签。
- **归属知识库**：KBUnloadFlow_KRS（卸载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  2 槽 ElementOrder：[0] TargetKBId:Stream；[1] PolicyCode:UInt（0=存在上游依赖时拒绝卸载, 1=允许逆拓扑级联卸载）
- **值域（`UniversalSet`）产出输出元素**：
  UTF-8 字符串流卸载分支标签（'ProtectedOrMissing' | 'AlreadyUnmounted' | 'BlockedByDependents' | 'CascadeDependents' | 'CanUnload'）

## 映射执行机制与所有权语义

严格保护 18 个静态种子库与 KRS_Base（返回 ProtectedOrMissing → 403）。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBUnloadFlowEvalCandidate
( Arg0 Arg1 )
OutElem
Tractable
```
