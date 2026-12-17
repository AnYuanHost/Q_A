# KBEntryUnlock

***

映射 `KBEntryUnlock` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryUnlock(&UniversalSet, &UIntSet, KBEntryUnlockFunction);
```

- **功能概述**：释放指定知识库在生命周期操作期间持有的在飞互斥锁，允许后续加载、卸载或版本热更新请求进入。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：已完成生命周期操作的目标知识库 ID）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（恒为 1，表示门控锁已释放）

## 映射执行机制与所有权语义

幂等移除在飞集合标记，即使目标未加锁亦安全返回 1。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryUnlock
InElem
OutElem
Tractable
```
