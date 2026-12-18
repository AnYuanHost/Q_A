# KBEntryAllocContext

***

映射 `KBEntryAllocContext` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryAllocContext(&UniversalSet, &ElementOrderSet, KBEntryAllocContextFunction);
```

- **功能概述**：在内存 CoreKRSDictionaries 中为动态知识库注册内存态 KRIR 启动记录（文件夹、merged.txt 入口、DLL 路径与依赖序），准备独立 SubEES 挂载槽位。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：已本地化的目标知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  2 槽 ElementOrder：[0] ok:UInt(0/1)；[1] anchorUid:UInt（知识库在 CoreKRSDictionaries 中的登记入口 SI）

## 映射执行机制与所有权语义

调用 CoreKRSRegisterMemoryOnlyEntry 仅向内存字典注入登记项，对 KRS_Base/65558.txt 磁盘文件零字节修改。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryAllocContext
InElem
OutElem
Tractable
```
