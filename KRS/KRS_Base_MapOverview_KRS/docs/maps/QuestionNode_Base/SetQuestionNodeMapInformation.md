# SetQuestionNodeMapInformation

***

映射 `SetQuestionNodeMapInformation` 接受 `SuperIndexSet` 为定义域，`QuestionNodeSet` 为值域，C++ 原型定义如下：

```C++
Map SetQuestionNodeMapInformation(&SuperIndexSet, &QuestionNodeSet, SetQuestionNodeMapInformationFunction);
```

- **功能概述**：接收 `SuperIndexSet` 定义域元素，围绕 问答流图节点 执行「设置属性槽」核心原语任务，并将产出写回 `QuestionNodeSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`SuperIndexSet`）作用输入元素**：
  Bijective-256 变长超索引元素（1~4 字节双射编码，唯一标识意向性对象或语境键） —— 承载待执行「设置属性槽」操作的 问答流图节点 输入载荷
- **值域（`QuestionNodeSet`）产出输出元素**：
  `QuestionNode` 类型约束元素（隶属 `QuestionNodeSet` 集合） —— 产出经「设置属性槽」处理后的 问答流图节点 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/QuestionNode_Base.cpp`（函数 `SetQuestionNodeMapInformationFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetQuestionNodeMapInformation
InElem
OutElem
Tractable
```
