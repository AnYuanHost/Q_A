# CarePointer

***

映射 `CarePointer` 接受 `UniversalSet` 为定义域，`PointerSet` 为值域，C++ 原型定义如下：

```C++
Map CarePointer(&UniversalSet, &PointerSet, CarePointerFunction);
```

- **功能概述**：接收 `UniversalSet` 定义域元素，围绕 `CarePointer` 目标数据元素 执行「指针所有权直转」核心原语任务，并将产出写回 `PointerSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  通用任意元素（Element，可接受字节流 Stream、4B UInt、变长 SuperIndex 或多槽序列 ElementOrder） —— 承载待执行「指针所有权直转」操作的 `CarePointer` 目标数据元素 输入载荷
- **值域（`PointerSet`）产出输出元素**：
  `Pointer` 类型约束元素（隶属 `PointerSet` 集合） —— 产出经「指针所有权直转」处理后的 `CarePointer` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `E_S_M/h.cpp/ESM_Base.cpp`（函数 `CarePointerFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
CarePointer
InElem
OutElem
Tractable
```
