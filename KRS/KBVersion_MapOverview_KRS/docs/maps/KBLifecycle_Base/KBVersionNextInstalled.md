# KBVersionNextInstalled

***

映射 `KBVersionNextInstalled` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBVersionNextInstalled(&UniversalSet, &ElementOrderSet, KBVersionNextInstalledFunction);
```

- **功能概述**：按序遍历本地全部已本地化的非种子动态知识库，供批量版本巡检方案逐库发起版本检测与自动更新。
- **归属知识库**：KBVersion_KRS（版本控制知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] CursorIndex（4B UInt：当前扫描起始下标，从 0 开始）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] hasMore:UInt(0/1)；[1] nextCursor:UInt；[2] kbId:Stream

## 映射执行机制与所有权语义

自动跳过 18 个静态内核种子库。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBVersionNextInstalled
InElem
OutElem
Tractable
```
