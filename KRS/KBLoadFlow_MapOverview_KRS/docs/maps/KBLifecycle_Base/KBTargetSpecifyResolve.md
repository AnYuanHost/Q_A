# KBTargetSpecifyResolve

***

映射 `KBTargetSpecifyResolve` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBTargetSpecifyResolve(&UniversalSet, &ElementOrderSet, KBTargetSpecifyResolveFunction);
```

- **功能概述**：将用户或大模型输入的自然语言问题/功能特征与扩展名录中各库的中文名、范畴域、摘要及关键词做二元字组加权匹配，指明唯一待加载的目标知识库 ID。
- **归属知识库**：KBLoadFlow_KRS（加载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  2 槽 ElementOrder：[0] QueryStream（精确 KBId、中文库名或自然语言需求描述）；[1] ModeStream（'DirectId' | 'StrictId' | 'AILlmSelect'）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] resolvedKBId:Stream（命中的唯一知识库 ID）；[2] bestScore:UInt（相关性评分）

## 映射执行机制与所有权语义

内置伴生库意图门控：查询不含『调试/Debug』时不误选 *_Debug_KRS，不含『映射/概述/MapOverview』时不误选 *_MapOverview_KRS。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBTargetSpecifyResolve
( Arg0 Arg1 )
OutElem
Tractable
```
