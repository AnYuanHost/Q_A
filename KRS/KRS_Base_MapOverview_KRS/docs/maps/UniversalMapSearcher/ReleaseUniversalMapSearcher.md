# ReleaseUniversalMapSearcher

***

映射 `ReleaseUniversalMapSearcher` 接受 `NullElementSet` 为定义域，`UniversalMapSearcher` 为值域，C++ 原型定义如下：

```C++
Map ReleaseUniversalMapSearcher(&NullElementSet, &UniversalMapSearcher, ReleaseUniversalMapSearcherFunction);
```

- **功能概述**：接收 `NullElementSet` 定义域元素，围绕 通用映射检索表（UMS） 执行「释放回收」核心原语任务，并将产出写回 `UniversalMapSearcher` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`NullElementSet`）作用输入元素**：
  EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）
- **值域（`UniversalMapSearcher`）产出输出元素**：
  2 槽 ElementOrder 元素序列（写入 通用映射检索表（UMS） 执行「释放回收」后的状态码与结果分量）

## 映射执行机制与所有权语义

递归或按结构释放目标元素持有的堆内存（KeySpace），防止运行期内存泄漏；严禁对借用视图重复调用。

***

## 案例（`.lan` 问答流图节点模板）

```lan
ReleaseUniversalMapSearcher
EmptyElement
OutElem
Tractable
```
