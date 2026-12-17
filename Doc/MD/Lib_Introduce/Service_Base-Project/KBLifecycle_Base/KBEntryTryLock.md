# KBEntryTryLock

***

映射 `KBEntryTryLock` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryTryLock(&UniversalSet, &UIntSet, KBEntryTryLockFunction);
```

- **功能概述**：对指定知识库 ID 施加进程内幂等在飞门控锁，防止并发请求对同一知识库重复挂载语境、重复加载 DLL 或并发覆盖目录。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：待执行加载/卸载/热更新的目标知识库 ID）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=成功获取该知识库在飞操作锁，0=该库已有并发加卸载任务在飞）

## 映射执行机制与所有权语义

基于受互斥锁保护的活动集合实现非阻塞 CAS 认领，须与 KBEntryUnlock 成对调用。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryTryLock
InElem
OutElem
Tractable
```
