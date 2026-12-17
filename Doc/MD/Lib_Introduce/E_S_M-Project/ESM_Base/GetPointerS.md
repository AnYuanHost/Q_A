# GetPointerS

***

映射 `GetPointerS` 接受 `PointerSUIntPairSet` 为定义域，`PointerSet` 为值域，C++ 原型定义如下：

```C++
Map GetPointerS(&PointerSUIntPairSet, &PointerSet, GetPointerSFunction);
```

- **功能概述**：接收 `PointerSUIntPairSet` 定义域元素，围绕 `GetPointerS` 目标数据元素 执行「移出提取」核心原语任务，并将产出写回 `PointerSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`PointerSUIntPairSet`）作用输入元素**：
  二元有序对元素（OrderedPair，承载 `PointerSUInt` 相关双分量输入） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `GetPointerS` 目标数据元素）
- **值域（`PointerSet`）产出输出元素**：
  `Pointer` 类型约束元素（隶属 `PointerSet` 集合） —— 产出经「移出提取」处理后的 `GetPointerS` 目标数据元素 结果元素

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetPointerS
( ArgFirst ArgSecond )
OutElem
Tractable
```
