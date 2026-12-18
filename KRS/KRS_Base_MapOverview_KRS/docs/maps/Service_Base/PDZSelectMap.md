# PDZSelectMap

***

映射 `PDZSelectMap` 接受 `OrderedPairSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map PDZSelectMap(&OrderedPairSet, &NullElementSet, PDZSelectMapFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 `PDZSelectMap` 目标数据元素 执行「按条件检索定位」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— [0] 第一输入分量元素；[1] 第二输入分量元素（共同指定 `PDZSelectMap` 目标数据元素 的操作目标与参数）
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 `PDZSelectMap` 目标数据元素 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `KRS_Base`（函数 `PDZSelectMapFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PDZSelectMap
( ArgFirst ArgSecond )
OutTarget
Tractable
```
