# ApplySubEESSuperIndex

***

映射 `ApplySubEESSuperIndex` 接受 `ElementEnvironmentSearcher` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ApplySubEESSuperIndex(&ElementEnvironmentSearcher, &NullElementSet, ApplySubEESSuperIndexFunction);
```

- **功能概述**：接收 `ElementEnvironmentSearcher` 定义域元素，围绕 Bijective-256 超索引 执行「申请分配」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`ElementEnvironmentSearcher`）作用输入元素**：
  总环境检索器元素（EES：统管系统 8Bit 子检索器、字典序子检索器及全部知识库/运行期 SuperIndexSubEES 语境） —— 承载待执行「申请分配」操作的 Bijective-256 超索引 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 Bijective-256 超索引 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `ESM_Manage/h.cpp/EES_Base.cpp`（函数 `ApplySubEESSuperIndexFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ApplySubEESSuperIndex
InElem
OutTarget
Tractable
```
