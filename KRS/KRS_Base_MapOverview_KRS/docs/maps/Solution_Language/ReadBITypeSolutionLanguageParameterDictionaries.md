# ReadBITypeSolutionLanguageParameterDictionaries

***

映射 `ReadBITypeSolutionLanguageParameterDictionaries` 接受 `OrderedPairSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map ReadBITypeSolutionLanguageParameterDictionaries(&OrderedPairSet, &UIntSet, ReadBITypeSolutionLanguageParameterDictionariesFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 脚本语言参数字典（SLPD） 执行「只读借用读取」核心原语任务，并将产出写回 `UIntSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 脚本语言参数字典（SLPD））
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 脚本语言参数字典（SLPD） 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

采用 `|=` 只读共享视图语义：不复制底层缓冲区，调用方使用完毕须调 `ZeroElement` 解绑而非 `ReleaseElement`。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ReadBITypeSolutionLanguageParameterDictionaries
( ArgFirst ArgSecond )
OutElem
Tractable
```
