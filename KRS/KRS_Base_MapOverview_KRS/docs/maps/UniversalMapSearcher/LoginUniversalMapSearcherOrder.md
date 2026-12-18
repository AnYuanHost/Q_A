# LoginUniversalMapSearcherOrder

***

映射 `LoginUniversalMapSearcherOrder` 接受 `UniversalMapSearcher` 为定义域，`UniversalMapSearcherOrder` 为值域，C++ 原型定义如下：

```C++
Map LoginUniversalMapSearcherOrder(&UniversalMapSearcher, &UniversalMapSearcherOrder, LoginUniversalMapSearcherOrderFunction);
```

- **功能概述**：接收 `UniversalMapSearcher` 定义域元素，围绕 全局插件通用映射检索器总表（UMSO） 执行「登录注册」核心原语任务，并将产出写回 `UniversalMapSearcherOrder` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`UniversalMapSearcher`）作用输入元素**：
  单插件知识库通用映射检索表元素（3 槽：{TableSI, {名称流, Map视图}×N, {条目数}}） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 全局插件通用映射检索器总表（UMSO））
- **值域（`UniversalMapSearcherOrder`）产出输出元素**：
  全局插件通用映射检索器总表元素（汇总全部已挂载插件 DLL 导出的 UMS 表） —— 产出经「登录注册」处理后的 全局插件通用映射检索器总表（UMSO） 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `MapSearcher/h.cpp/UniversalMapSearcher.cpp`（函数 `LoginUniversalMapSearcherOrderFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
LoginUniversalMapSearcherOrder
( Arg0 Arg1 )
OutElem
Tractable
```
