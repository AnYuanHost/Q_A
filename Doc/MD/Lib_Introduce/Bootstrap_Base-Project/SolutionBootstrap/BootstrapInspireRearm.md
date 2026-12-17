# BootstrapInspireRearm

***

映射 `BootstrapInspireRearm` 接受 `OrderedPairSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapInspireRearm(&OrderedPairSet, &BoolSet, BootstrapInspireRearmFunction);
```

- **功能概述**：在 `OrderedPairSet` 输入元素上对 自举流水线 `InspireRearm` 结构 执行「执行映射变换」任务，向 `BoolSet` 输出结果。源码说明：Domain[2] 为额外跳过键序（收尾/注销键不计入启发性工作）。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— [0] 第一输入分量元素；[1] 第二输入分量元素（共同指定 自举流水线 `InspireRearm` 结构 的操作目标与参数）
- **值域（`BoolSet`）产出输出元素**：
  1 字节 Bool 元素（true=成功完成/满足 自举流水线 `InspireRearm` 结构 判定条件，false=未命中或不满足）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapInspireRearmFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapInspireRearm
( ArgFirst ArgSecond )
OutElem
Tractable
```
