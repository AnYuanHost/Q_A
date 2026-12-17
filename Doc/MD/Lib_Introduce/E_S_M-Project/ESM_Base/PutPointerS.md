# PutPointerS

***

映射 `PutPointerS` 接受 `PointerSet` 为定义域，`PointerSUIntPairSet` 为值域，C++ 原型定义如下：

```C++
Map PutPointerS(&PointerSet, &PointerSUIntPairSet, PutPointerSFunction);
```

- **功能概述**：接收 `PointerSet` 定义域元素，围绕 `PutPointerS` 目标数据元素 执行「写入存放」核心原语任务，并将产出写回 `PointerSUIntPairSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`PointerSet`）作用输入元素**：
  `Pointer` 类型约束元素（隶属 `PointerSet` 集合） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `PutPointerS` 目标数据元素）
- **值域（`PointerSUIntPairSet`）产出输出元素**：
  二元有序对元素（OrderedPair，承载 `PointerSUInt` 相关双分量输入） —— 产出经「写入存放」处理后的 `PutPointerS` 目标数据元素 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutPointerS
( Arg0 Arg1 )
OutElem
Tractable
```
