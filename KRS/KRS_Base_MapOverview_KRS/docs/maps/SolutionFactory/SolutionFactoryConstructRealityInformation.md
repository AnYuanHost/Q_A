# SolutionFactoryConstructRealityInformation

***

映射 `SolutionFactoryConstructRealityInformation` 接受 `ElementOrderSet` 为定义域，`QuestionNodeSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionFactoryConstructRealityInformation(&ElementOrderSet, &QuestionNodeSet, SolutionFactoryConstructRealityInformationFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 解决方案装配工厂 执行「构造装配」核心原语任务，并将产出写回 `QuestionNodeSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 解决方案装配工厂）
- **值域（`QuestionNodeSet`）产出输出元素**：
  `QuestionNode` 类型约束元素（隶属 `QuestionNodeSet` 集合） —— 产出经「构造装配」处理后的 解决方案装配工厂 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Solution/h.cpp/SolutionFactory.cpp`（函数 `SolutionFactoryConstructRealityInformationFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionFactoryConstructRealityInformation
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
