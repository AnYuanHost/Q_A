# TestContex

***

映射 `TestContex` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map TestContex(&ElementOrderSet, &BoolSet, TestContexFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 `TestContex` 目标数据元素 执行「执行映射变换」核心原语任务，并将产出写回 `BoolSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 承载待执行「执行映射变换」操作的 `TestContex` 目标数据元素 输入载荷
- **值域（`BoolSet`）产出输出元素**：
  1 字节 Bool 元素（true=成功完成/满足 `TestContex` 目标数据元素 判定条件，false=未命中或不满足）

## 映射执行机制与所有权语义

C++ 实现位于 `KRS_Base`（函数 `TestContexFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
TestContex
( Arg0 Arg1 )
OutElem
Tractable
```
