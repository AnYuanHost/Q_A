# KBUnloadDrainRemainingDeps

***

映射 `KBUnloadDrainRemainingDeps` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBUnloadDrainRemainingDeps(&UniversalSet, &UIntSet, KBUnloadDrainRemainingDepsFunction);
```

- **功能概述**：循环查找并依次卸载依赖目标库的所有顶层活动叶子知识库（摘除方案 → 卸载 DLL → 释放 SubEES 语境 → 更新名录），直至目标库 activeRefCount 归零可安全卸载自身。
- **归属知识库**：KBUnloadFlow_KRS（卸载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  2 槽 ElementOrder：[0] Engine（KRSPollingDrivenZero 或空元素）；[1] TargetKBId:Stream
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（本次按逆拓扑序安全卸载的上游依赖知识库总数）

## 映射执行机制与所有权语义

全程经 LcIsTrueElementOrder 安全校验引擎元素与 15 字符库名流，零悬空引用。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBUnloadDrainRemainingDeps
( Arg0 Arg1 )
OutElem
Tractable
```
