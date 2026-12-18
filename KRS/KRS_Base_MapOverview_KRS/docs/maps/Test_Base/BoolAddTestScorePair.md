# BoolAddTestScorePair

***

映射 `BoolAddTestScorePair` 接受 `BoolSet` 为定义域，`TestScorePair` 为值域，C++ 原型定义如下：

```C++
Map BoolAddTestScorePair(&BoolSet, &TestScorePair, BoolAddTestScorePairFunction);
```

- **功能概述**：接收 `BoolSet` 定义域元素，围绕 布尔值（Bool） 执行「追加插入」核心原语任务，并将产出写回 `TestScorePair` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`BoolSet`）作用输入元素**：
  1 字节布尔元素（bool，Size=1：0=false，非0=true） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 布尔值（Bool））
- **值域（`TestScorePair`）产出输出元素**：
  `TestScorePair` 结构元素 —— 产出经「追加插入」处理后的 布尔值（Bool） 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `E_S_M/h.cpp/Test_Base.cpp`（函数 `BoolAddTestScorePairFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BoolAddTestScorePair
( Arg0 Arg1 )
OutElem
Tractable
```
