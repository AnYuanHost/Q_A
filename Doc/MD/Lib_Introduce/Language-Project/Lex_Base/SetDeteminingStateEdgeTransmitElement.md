# SetDeteminingStateEdgeTransmitElement

***

映射 `SetDeteminingStateEdgeTransmitElement` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SetDeteminingStateEdgeTransmitElement(&UniversalSet, &ElementOrderSet, SetDeteminingStateEdgeTransmitElementFunction);
```

- **功能概述**：接收 `UniversalSet` 定义域元素，围绕 基础元素（Element） 执行「设置属性槽」核心原语任务，并将产出写回 `ElementOrderSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  通用任意元素（Element，可接受字节流 Stream、4B UInt、变长 SuperIndex 或多槽序列 ElementOrder） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 基础元素（Element））
- **值域（`ElementOrderSet`）产出输出元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 产出经「设置属性槽」处理后的 基础元素（Element） 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Language/h.cpp/Lex_Base.cpp`（函数 `SetDeteminingStateEdgeTransmitElementFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetDeteminingStateEdgeTransmitElement
( Arg0 Arg1 )
OutElem
Tractable
```
