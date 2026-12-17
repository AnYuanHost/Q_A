# PutBITypeSolutionLanguageParameterDictionaries

***

映射 `PutBITypeSolutionLanguageParameterDictionaries` 接受 `OrderedPairSet` 为定义域，`SolutionLanguageParameterDictionaries` 为值域，C++ 原型定义如下：

```C++
Map PutBITypeSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutBITypeSolutionLanguageParameterDictionariesFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 脚本语言参数字典（SLPD） 执行「写入存放」核心原语任务，并将产出写回 `SolutionLanguageParameterDictionaries` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 脚本语言参数字典（SLPD））
- **值域（`SolutionLanguageParameterDictionaries`）产出输出元素**：
  脚本参数字典元素（SLPD：记录各参数名、类型、基础值、所属语境与 Login/Common 模式） —— 产出经「写入存放」处理后的 脚本语言参数字典（SLPD） 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutBITypeSolutionLanguageParameterDictionaries
( ArgFirst ArgSecond )
OutElem
Tractable
```
