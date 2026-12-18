# DecimalCharToInt

***

映射 `DecimalCharToInt` 接受 `DecimalCharANSISet` 为定义域，`IntSet` 为值域，C++ 原型定义如下：

```C++
Map DecimalCharToInt(&DecimalCharANSISet, &IntSet, DecimalCharToIntFun);
```

- **功能概述**：接收 `DecimalCharANSISet` 定义域元素，围绕 `DecimalCharToInt` 目标数据元素 执行「执行映射变换」核心原语任务，并将产出写回 `IntSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`DecimalCharANSISet`）作用输入元素**：
  `DecimalCharANSI` 类型约束元素（隶属 `DecimalCharANSISet` 集合） —— 承载待执行「执行映射变换」操作的 `DecimalCharToInt` 目标数据元素 输入载荷
- **值域（`IntSet`）产出输出元素**：
  4 字节有符号整型元素（int32_t，小端序 Size=4） —— 产出经「执行映射变换」处理后的 `DecimalCharToInt` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Language/h.cpp/C_ANSI_Char.cpp`（函数 `DecimalCharToIntFun`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DecimalCharToInt
InElem
OutElem
Tractable
```
