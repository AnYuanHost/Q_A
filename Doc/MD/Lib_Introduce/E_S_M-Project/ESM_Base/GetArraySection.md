# GetArraySection

***

映射 `GetArraySection` 接受 `ArrayIndexPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map GetArraySection(&ArrayIndexPairSet, &NullElementSet, GetArraySectionFunction);
```

- **功能概述**：接收 `ArrayIndexPairSet` 定义域元素，围绕 `GetArraySection` 目标数据元素 执行「移出提取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ArrayIndexPairSet`）作用输入元素**：
  二元有序对元素（OrderedPair，承载 `ArrayIndex` 相关双分量输入） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `GetArraySection` 目标数据元素）
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 `GetArraySection` 目标数据元素 实例或视图）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetArraySection
( ArgFirst ArgSecond )
OutTarget
Tractable
```
