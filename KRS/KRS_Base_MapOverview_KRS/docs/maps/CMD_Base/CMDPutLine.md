# CMDPutLine

***

映射 `CMDPutLine` 接受 `StringSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map CMDPutLine(&StringSet, &NullElementSet, CMDPutLineFunction);
```

- **功能概述**：接收 `StringSet` 定义域元素，围绕 内核命令行交互管理流程 `CMDPutLine` 执行「写入存放」核心原语任务，并将产出写回 `NullElementSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`StringSet`）作用输入元素**：
  C++ 字符串包装元素（std::string 对象驻留 KeySpace） —— 承载待执行「写入存放」操作的 内核命令行交互管理流程 `CMDPutLine` 输入载荷
- **值域（`NullElementSet`）产出输出元素**：
  EmptyElement 或目标接收元素（完成 内核命令行交互管理流程 `CMDPutLine` 的就地状态更新）

## 映射执行机制与所有权语义

C++ 实现位于 `I_O/h.cpp/CMD_Base.cpp`（函数 `CMDPutLineFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
CMDPutLine
InElem
OutTarget
Tractable
```
