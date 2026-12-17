# ReleaseUniversalMapSearcherOrder

***

映射 `ReleaseUniversalMapSearcherOrder` 接受 `NullElementSet` 为定义域，`UniversalMapSearcherOrder` 为值域，C++ 原型定义如下：

```C++
Map ReleaseUniversalMapSearcherOrder(&NullElementSet, &UniversalMapSearcherOrder, ReleaseUniversalMapSearcherOrderFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 全局插件通用映射检索器总表（UMSO） 执行「释放回收」核心原语任务，并将产出写回 `UniversalMapSearcherOrder` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`UniversalMapSearcherOrder`）产出输出元素**：
  全局插件通用映射检索器总表元素（汇总全部已挂载插件 DLL 导出的 UMS 表） —— 产出经「释放回收」处理后的 全局插件通用映射检索器总表（UMSO） 结果元素

## 映射执行机制与所有权语义

递归或按结构释放目标元素持有的堆内存（KeySpace），防止运行期内存泄漏；严禁对借用视图重复调用。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ReleaseUniversalMapSearcherOrder
EmptyElement
OutElem
Tractable
```
