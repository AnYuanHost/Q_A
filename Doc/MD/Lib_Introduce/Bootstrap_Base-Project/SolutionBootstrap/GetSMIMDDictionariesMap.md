# GetSMIMDDictionariesMap

***

映射 `GetSMIMDDictionariesMap` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map GetSMIMDDictionariesMap(&NullElementSet, &NullElementSet, GetSMIMDDictionariesMapFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 `GetSMIMDDictionariesMap` 目标数据元素 执行「移出提取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：Filter_KRS（筛选知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`NullElementSet`）产出输出元素**：
  6 槽 ElementOrder 元素序列（写入 `GetSMIMDDictionariesMap` 目标数据元素 执行「移出提取」后的状态码与结果分量）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetSMIMDDictionariesMap
EmptyElement
OutTarget
Tractable
```
