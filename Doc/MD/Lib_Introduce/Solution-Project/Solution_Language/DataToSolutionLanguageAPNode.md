# DataToSolutionLanguageAPNode

***

映射 `DataToSolutionLanguageAPNode` 接受 `StreamSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map DataToSolutionLanguageAPNode(&StreamSet, &ElementOrderSet, DataToSolutionLanguageAPNodeFunction);
```

- **功能概述**：接收 `StreamSet` 定义域元素，围绕 解决方案实例 执行「执行映射变换」核心原语任务，并将产出写回 `ElementOrderSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`StreamSet`）作用输入元素**：
  连续字节流/UTF-8字符串元素（char[Size]，脚本与服务层通常含末尾 '\0'） —— 承载待执行「执行映射变换」操作的 解决方案实例 输入载荷
- **值域（`ElementOrderSet`）产出输出元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 产出经「执行映射变换」处理后的 解决方案实例 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Solution/h.cpp/Solution_Language.cpp`（函数 `DataToSolutionLanguageAPNodeFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DataToSolutionLanguageAPNode
InElem
OutElem
Tractable
```
