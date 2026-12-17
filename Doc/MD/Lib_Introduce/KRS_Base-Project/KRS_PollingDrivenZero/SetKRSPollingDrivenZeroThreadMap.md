# SetKRSPollingDrivenZeroThreadMap

***

映射 `SetKRSPollingDrivenZeroThreadMap` 接受 `ElementOrderSet` 为定义域，`KRSPollingDrivenZero` 为值域，C++ 原型定义如下：

```C++
Map SetKRSPollingDrivenZeroThreadMap(&ElementOrderSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroThreadMapFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 KRS 零轮询机主引擎 执行「清零解绑视图」核心原语任务，并将产出写回 `KRSPollingDrivenZero` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 KRS 零轮询机主引擎）
- **值域（`KRSPollingDrivenZero`）产出输出元素**：
  KRS 零轮询机主引擎元素（6 槽：{PDManager, EES, QuestionMap, RecursionOrder, UMapSet, PMapSet/Map}） —— 产出经「清零解绑视图」处理后的 KRS 零轮询机主引擎 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `KRS_Base/h.cpp/KRS_PollingDrivenZero.cpp`（函数 `SetKRSPollingDrivenZeroThreadMapFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetKRSPollingDrivenZeroThreadMap
( Arg0 Arg1 )
OutElem
Tractable
```
