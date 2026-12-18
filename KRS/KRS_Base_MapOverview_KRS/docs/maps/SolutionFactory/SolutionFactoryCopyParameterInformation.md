# SolutionFactoryCopyParameterInformation

***

映射 `SolutionFactoryCopyParameterInformation` 接受 `NullElementSet` 为定义域，`SolutionFactory` 为值域，C++ 原型定义如下：

```C++
Map SolutionFactoryCopyParameterInformation(&NullElementSet, &SolutionFactory, SolutionFactoryCopyParameterInformationFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 解决方案装配工厂 执行「深拷贝复制」核心原语任务，并将产出写回 `SolutionFactory` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`SolutionFactory`）产出输出元素**：
  解决方案装配工厂元素（将编译态解释管理器 SLM 与参数/语境指派字典实例化为可挂入 QFM 的 Solution） —— 产出经「深拷贝复制」处理后的 解决方案装配工厂 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Solution/h.cpp/SolutionFactory.cpp`（函数 `SolutionFactoryCopyParameterInformationFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionFactoryCopyParameterInformation
EmptyElement
OutElem
Tractable
```
