# KBEntryUpsertState

***

映射 `KBEntryUpsertState` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryUpsertState(&ElementOrderSet, &ElementOrderSet, KBEntryUpsertStateFunction);
```

- **功能概述**：在动态同步、加载或卸载完成后，更新指定知识库在内存名录与 kb_catalog.json 中的本地化标志、挂载状态及运行期语境超索引。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  4 槽 ElementOrder：[0] KBId:Stream；[1] IsLocalized:UInt(0/1)；[2] IsMounted:UInt(0/1)；[3] ContextSI:UInt
- **值域（`ElementOrderSet`）产出输出元素**：
  2 槽 ElementOrder：[0] ok:UInt(0/1)；[1] newRev:UInt（当前线性版本戳）

## 映射执行机制与所有权语义

本地化状态变化时原子落盘 kb_catalog.json（.tmp + MoveFileExA），运行期 ContextSI 仅驻留内存。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryUpsertState
( Arg0 Arg1 Arg2 Arg3 )
OutElem
Tractable
```
