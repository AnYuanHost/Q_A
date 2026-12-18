# CopySetElement

***

映射 `CopySetElement` 接受 `SetSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map CopySetElement(&SetSet, &NullElementSet, CopySetElementFunction);
```

- **功能概述**：接收 `SetSet` 定义域元素，围绕 基础元素（Element） 执行「深拷贝复制」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`SetSet`）作用输入元素**：
  集合谓词结构体元素（Q_A::Set：{SetParameter, TestFunction 集合隶属判定函数}） —— 承载待执行「深拷贝复制」操作的 基础元素（Element） 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 基础元素（Element） 实例或视图）

## 映射执行机制与所有权语义

执行独立内存深拷贝（Deep Copy）：源元素与目标元素缓冲区完全隔离，互不共享生命周期。

***

## 案例（`.lan` 问答流图节点模板）

```lan
CopySetElement
InElem
OutTarget
Tractable
```
