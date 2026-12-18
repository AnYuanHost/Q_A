# KBLifecycleQueuePush

***

映射 `KBLifecycleQueuePush` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBLifecycleQueuePush(&ElementOrderSet, &UIntSet, KBLifecycleQueuePushFunction);
```

- **功能概述**：将外部或上层智能体抛出的知识库加载、卸载、同步请求压入内核线程安全生命周期请求队列，供常驻服务捕获循环（KBLifecycleServiceLoop）消费。
- **归属知识库**：KBLoadFlow_KRS（加载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  3 槽 ElementOrder：[0] ActionStream（'load'|'unload'|'sync'|'version'）；[1] TargetStream（KBId 或查询词）；[2] OptionStream（策略参数）
- **值域（`UIntSet`）产出输出元素**：
  2 槽 ElementOrder：[0] ok:UInt(0/1)；[1] ticketId:UInt（单调递增请求票据号）

## 映射执行机制与所有权语义

进程内互斥队列管理，分配唯一票据号避免并发请求丢失。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBLifecycleQueuePush
( Arg0 Arg1 )
OutElem
Tractable
```
