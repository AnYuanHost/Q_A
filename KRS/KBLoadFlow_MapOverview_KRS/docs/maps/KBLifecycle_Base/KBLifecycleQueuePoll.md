# KBLifecycleQueuePoll

***

映射 `KBLifecycleQueuePoll` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBLifecycleQueuePoll(&UniversalSet, &ElementOrderSet, KBLifecycleQueuePollFunction);
```

- **功能概述**：从生命周期服务请求队列头部非阻塞弹出一条待处理的加载/卸载/同步请求，驱动服务模式下的问答流图闭环。
- **归属知识库**：KBLoadFlow_KRS（加载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  空元素或任意轮询标记元素
- **值域（`ElementOrderSet`）产出输出元素**：
  4 槽 ElementOrder：[0] hasItem:UInt(0/1)；[1] ticketId:UInt；[2] action:Stream；[3] target:Stream

## 映射执行机制与所有权语义

队列为空时返回 hasItem=0 且不阻塞工作线程。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBLifecycleQueuePoll
InElem
OutElem
Tractable
```
