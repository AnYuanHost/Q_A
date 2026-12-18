# GetRandomZeroUIntInBoolMatrix

***

映射 `GetRandomZeroUIntInBoolMatrix` 接受 `BoolMatrixSet` 为定义域，`TwoUIntPairSet` 为值域，C++ 原型定义如下：

```C++
Map GetRandomZeroUIntInBoolMatrix(&BoolMatrixSet, &TwoUIntPairSet, GetRandomZeroUIntInBoolMatrixFunction);
```

- **功能概述**：接收 `BoolMatrixSet` 定义域元素，围绕 矩阵 执行「清零解绑视图」核心原语任务，并将产出写回 `TwoUIntPairSet` 值域元素。
- **归属知识库**：Math_KRS（数学知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`BoolMatrixSet`）作用输入元素**：
  `BoolMatrix` 类型约束元素（隶属 `BoolMatrixSet` 集合） —— 承载待执行「清零解绑视图」操作的 矩阵 输入载荷
- **值域（`TwoUIntPairSet`）产出输出元素**：
  二元有序对元素（OrderedPair，承载 `TwoUInt` 相关双分量输入） —— 产出经「清零解绑视图」处理后的 矩阵 结果元素

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetRandomZeroUIntInBoolMatrix
InElem
OutElem
Tractable
```
