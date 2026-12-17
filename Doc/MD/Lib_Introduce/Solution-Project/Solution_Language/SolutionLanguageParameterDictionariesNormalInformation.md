# SolutionLanguageParameterDictionariesNormalInformation

***

映射 `SolutionLanguageParameterDictionariesNormalInformation` 接受 `NullElementSet` 为定义域，`SolutionLanguageParameterDictionaries` 为值域，C++ 原型定义如下：

```C++
Map SolutionLanguageParameterDictionariesNormalInformation(&NullElementSet, &SolutionLanguageParameterDictionaries, SolutionLanguageParameterDictionariesNormalInformationFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 脚本语言参数字典（SLPD） 执行「执行映射变换」核心原语任务，并将产出写回 `SolutionLanguageParameterDictionaries` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`SolutionLanguageParameterDictionaries`）产出输出元素**：
  脚本参数字典元素（SLPD：记录各参数名、类型、基础值、所属语境与 Login/Common 模式） —— 产出经「执行映射变换」处理后的 脚本语言参数字典（SLPD） 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Solution/h.cpp/Solution_Language.cpp`（函数 `SolutionLanguageParameterDictionariesNormalInformationFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionLanguageParameterDictionariesNormalInformation
EmptyElement
OutElem
Tractable
```
