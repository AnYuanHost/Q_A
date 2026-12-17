# CMDGetLine

***

映射 `CMDGetLine` 接受 `NullElementSet` 为定义域，`StringSet` 为值域，C++ 原型定义如下：

```C++
Map CMDGetLine(&NullElementSet, &StringSet, CMDGetLineFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 内核命令行交互管理流程 `CMDGetLine` 执行「移出提取」核心原语任务，并将产出写回 `StringSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`StringSet`）产出输出元素**：
  C++ 字符串包装元素（std::string 对象驻留 KeySpace） —— 产出经「移出提取」处理后的 内核命令行交互管理流程 `CMDGetLine` 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `I_O/h.cpp/CMD_Base.cpp`（函数 `CMDGetLineFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
CMDGetLine
EmptyElement
OutElem
Tractable
```
