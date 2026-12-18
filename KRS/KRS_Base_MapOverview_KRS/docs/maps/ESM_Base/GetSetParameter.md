# GetSetParameter

***

映射 `GetSetParameter` 接受 `SetSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map GetSetParameter(&SetSet, &NullElementSet, GetSetParameterFunction);
```

- **功能概述**：接收 `SetSet` 定义域元素，围绕 `GetSetParameter` 目标数据元素 执行「移出提取」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`SetSet`）作用输入元素**：
  集合谓词结构体元素（Q_A::Set：{SetParameter, TestFunction 集合隶属判定函数}） —— 承载待执行「移出提取」操作的 `GetSetParameter` 目标数据元素 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  接收构造或写出结果的空目标元素（执行后装载 `GetSetParameter` 目标数据元素 实例或视图）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetSetParameter
InElem
OutTarget
Tractable
```
