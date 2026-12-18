# GetSuperIndexDictionaries

***

映射 `GetSuperIndexDictionaries` 接受 `OrderedPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map GetSuperIndexDictionaries(&OrderedPairSet, &NullElementSet, GetSuperIndexDictionariesFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 Bijective-256 超索引 执行「移出提取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 Bijective-256 超索引）
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 Bijective-256 超索引 实例或视图）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetSuperIndexDictionaries
( ArgFirst ArgSecond )
OutTarget
Tractable
```
