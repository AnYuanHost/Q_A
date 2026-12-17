# KBSyncEvalPrimaryRoute

***

映射 `KBSyncEvalPrimaryRoute` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map KBSyncEvalPrimaryRoute(&UniversalSet, &UniversalSet, KBSyncEvalPrimaryRouteFunction);
```

- **功能概述**：供同步阶段一分支筛选器（KBSyncPrimaryFilter）调用：结合 kb_sync_route.json 首选优先级、两端连通性及远端是否持有目标包选出主拉取通道。
- **归属知识库**：KBSync_KRS（本地化与同步知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKeyStream（'default_roster' 或目标知识库 ID 字符串流）
- **值域（`UniversalSet`）产出输出元素**：
  UTF-8 字符串流路由标签（'git' | 'server' | 'fail'）

## 映射执行机制与所有权语义

首选通道不可达而备选通道在线且持有目标库时可直接择优路由；两端均不可用时返回 'fail'。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBSyncEvalPrimaryRoute
( Arg0 Arg1 )
OutElem
Tractable
```
