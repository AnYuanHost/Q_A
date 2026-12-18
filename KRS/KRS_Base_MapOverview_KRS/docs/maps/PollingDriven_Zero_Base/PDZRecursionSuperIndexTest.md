# PDZRecursionSuperIndexTest

***

映射 `PDZRecursionSuperIndexTest` 接受 `SuperIndexSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map PDZRecursionSuperIndexTest(&SuperIndexSet, &BoolSet, PDZRecursionSuperIndexTestFunction);
```

- **功能概述**：接收 `SuperIndexSet` 定义域元素，围绕 Bijective-256 超索引 执行「执行映射变换」核心原语任务，并将产出写回 `BoolSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`SuperIndexSet`）作用输入元素**：
  Bijective-256 变长超索引元素（1~4 字节双射编码，唯一标识意向性对象或语境键） —— 承载待执行「执行映射变换」操作的 Bijective-256 超索引 输入载荷
- **值域（`BoolSet`）产出输出元素**：
  1 字节 Bool 元素（true=成功完成/满足 Bijective-256 超索引 判定条件，false=未命中或不满足）

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `PDZRecursionSuperIndexTestFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PDZRecursionSuperIndexTest
InElem
OutElem
Tractable
```
