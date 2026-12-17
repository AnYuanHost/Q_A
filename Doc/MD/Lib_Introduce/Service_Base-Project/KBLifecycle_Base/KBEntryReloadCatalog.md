# KBEntryReloadCatalog

***

映射 `KBEntryReloadCatalog` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryReloadCatalog(&UniversalSet, &ElementOrderSet, KBEntryReloadCatalogFunction);
```

- **功能概述**：加载或刷新 KRS/Data/KB_Registry/kb_catalog.json 扩展知识库名录，同步探测各条目在 EES 中的实时挂载语境与逆向依赖引用计数。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] ForceReloadFlag（4B UInt 或数字字符串流：1=强制从磁盘 kb_catalog.json 重读，0=仅刷新运行期挂载态与逆向引用计数）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] totalEntries:UInt（名录总条目数）；[2] mountedCount:UInt（当前已挂载库数）

## 映射执行机制与所有权语义

持 gLcCatalogMtx 递归互斥锁更新内存名录表，绝不改写 KRS_Base/65558.txt 静态种子字典。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryReloadCatalog
( Arg0 Arg1 Arg2 Arg3 )
OutElem
Tractable
```
