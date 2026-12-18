# SetPollingDrivenZeroUniversalMapSearcher

***

映射 `SetPollingDrivenZeroUniversalMapSearcher` 接受 `UniversalMapSearcherOrder` 为定义域，`PollingDrivenZero` 为值域，C++ 原型定义如下：

```C++
Map SetPollingDrivenZeroUniversalMapSearcher(&UniversalMapSearcherOrder, &PollingDrivenZero, SetPollingDrivenZeroUniversalMapSearcherFunction);
```

- **功能概述**：接收 `UniversalMapSearcherOrder` 定义域元素，围绕 通用映射检索表（UMS） 执行「清零解绑视图」核心原语任务，并将产出写回 `PollingDrivenZero` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UniversalMapSearcherOrder`）作用输入元素**：
  全局插件通用映射检索器总表元素（汇总全部已挂载插件 DLL 导出的 UMS 表） —— 承载待执行「清零解绑视图」操作的 通用映射检索表（UMS） 输入载荷
- **值域（`PollingDrivenZero`）产出输出元素**：
  `PollingDrivenZero` 结构元素 —— 产出经「清零解绑视图」处理后的 通用映射检索表（UMS） 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp`（函数 `SetPollingDrivenZeroUniversalMapSearcherFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetPollingDrivenZeroUniversalMapSearcher
InElem
OutElem
Tractable
```
