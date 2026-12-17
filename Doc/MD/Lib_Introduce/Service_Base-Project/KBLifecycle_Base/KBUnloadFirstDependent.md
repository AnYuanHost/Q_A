# KBUnloadFirstDependent

***

映射 `KBUnloadFirstDependent` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map KBUnloadFirstDependent(&UniversalSet, &UniversalSet, KBUnloadFirstDependentFunction);
```

- **功能概述**：在级联卸载过程中沿『被依赖 → 依赖者』有向边向上搜索最外层叶子依赖知识库，确保始终按逆拓扑序从最上层消费者开始安全剥离。
- **归属知识库**：KBUnloadFlow_KRS（卸载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：拟级联卸载的底层知识库 ID）
- **值域（`UniversalSet`）产出输出元素**：
  UTF-8 字符串流（沿逆向依赖边向上追溯找到的第一个自身无更高层已挂载依赖者的叶子上游知识库 ID，无则空串）

## 映射执行机制与所有权语义

内置 Visited 集合防环保护，绝不误选受保护的静态种子库。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBUnloadFirstDependent
( Arg0 Arg1 )
OutElem
Tractable
```
