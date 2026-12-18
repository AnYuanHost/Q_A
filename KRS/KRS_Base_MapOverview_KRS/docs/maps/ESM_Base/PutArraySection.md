# PutArraySection

***

映射 `PutArraySection` 接受 `UniversalSet` 为定义域，`ArrayIndexPairSet` 为值域，C++ 原型定义如下：

```C++
Map PutArraySection(&UniversalSet, &ArrayIndexPairSet, PutArraySectionFunction);
```

- **功能概述**：接收 `UniversalSet` 定义域元素，围绕 `PutArraySection` 目标数据元素 执行「写入存放」核心原语任务，并将产出写回 `ArrayIndexPairSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  通用任意元素（Element，可接受字节流 Stream、4B UInt、变长 SuperIndex 或多槽序列 ElementOrder） —— 承载待执行「写入存放」操作的 `PutArraySection` 目标数据元素 输入载荷
- **值域（`ArrayIndexPairSet`）产出输出元素**：
  二元有序对元素（OrderedPair，承载 `ArrayIndex` 相关双分量输入） —— 产出经「写入存放」处理后的 `PutArraySection` 目标数据元素 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutArraySection
InElem
OutElem
Tractable
```
