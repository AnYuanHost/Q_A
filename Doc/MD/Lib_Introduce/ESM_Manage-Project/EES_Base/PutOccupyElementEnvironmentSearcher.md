# PutOccupyElementEnvironmentSearcher

***

映射 `PutOccupyElementEnvironmentSearcher` 接受 `ElementOrderSet` 为定义域，`ElementEnvironmentSearcher` 为值域，C++ 原型定义如下：

```C++
Map PutOccupyElementEnvironmentSearcher(&ElementOrderSet, &ElementEnvironmentSearcher, PutOccupyElementEnvironmentSearcherFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 总环境检索器（EES） 执行「写入存放」核心原语任务，并将产出写回 `ElementEnvironmentSearcher` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 总环境检索器（EES））
- **值域（`ElementEnvironmentSearcher`）产出输出元素**：
  总环境检索器元素（EES：统管系统 8Bit 子检索器、字典序子检索器及全部知识库/运行期 SuperIndexSubEES 语境） —— 产出经「写入存放」处理后的 总环境检索器（EES） 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutOccupyElementEnvironmentSearcher
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
