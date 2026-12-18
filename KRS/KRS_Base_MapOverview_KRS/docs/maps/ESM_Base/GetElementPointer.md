# GetElementPointer

***

映射 `GetElementPointer` 接受 `PointerSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map GetElementPointer(&PointerSet, &NullElementSet, GetElementPointerFunction);
```

- **功能概述**：接收 `PointerSet` 定义域元素，围绕 基础元素（Element） 执行「移出提取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`PointerSet`）作用输入元素**：
  `Pointer` 类型约束元素（隶属 `PointerSet` 集合） —— 承载待执行「移出提取」操作的 基础元素（Element） 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 基础元素（Element） 实例或视图）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetElementPointer
InElem
OutTarget
Tractable
```
