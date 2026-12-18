# GetOccupyElementEnvironmentSearcher

***

映射 `GetOccupyElementEnvironmentSearcher` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map GetOccupyElementEnvironmentSearcher(&ElementOrderSet, &UIntSet, GetOccupyElementEnvironmentSearcherFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 总环境检索器（EES） 执行「移出提取」核心原语任务，并将产出写回 `UIntSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 总环境检索器（EES））
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 总环境检索器（EES） 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetOccupyElementEnvironmentSearcher
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
