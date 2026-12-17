# KBEntryQueryRecord

***

映射 `KBEntryQueryRecord` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryQueryRecord(&UniversalSet, &ElementOrderSet, KBEntryQueryRecordFunction);
```

- **功能概述**：在扩展知识库名录中按 KBId 或 AnchorUid 检索目标知识库的锚点偏移、本地化存在性、运行期挂载状态、加载形态（PureData/SolutionLib/PluginDll）与版本号。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBIdOrUid（UTF-8 字符串流知识库 ID 如 'Calc_KRS' 或锚点 UID 字符串）
- **值域（`ElementOrderSet`）产出输出元素**：
  8 槽 ElementOrder：[0] found:UInt；[1] anchorUid:UInt；[2] isiOffset:UInt；[3] isLocalized:UInt；[4] isMounted:UInt；[5] loadProfile:Stream；[6] rev:UInt；[7] activeRefCount:UInt

## 映射执行机制与所有权语义

通过 LcIsTrueElementOrder 安全兼容裸流与多槽入参，实时合并 CoreKRSDictionaries 语境探测结果。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryQueryRecord
( Arg0 Arg1 Arg2 Arg3 )
OutElem
Tractable
```
