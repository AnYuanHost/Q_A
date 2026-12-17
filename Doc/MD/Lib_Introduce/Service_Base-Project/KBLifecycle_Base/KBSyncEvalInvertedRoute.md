# KBSyncEvalInvertedRoute

***

映射 `KBSyncEvalInvertedRoute` 接受 `ElementOrderSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map KBSyncEvalInvertedRoute(&ElementOrderSet, &UniversalSet, KBSyncEvalInvertedRouteFunction);
```

- **功能概述**：供同步阶段二筛选器（KBSyncFallbackFilter）调用：若主通道已成功则直通收尾；若主通道拉取失败则自动执行 Git ↔ Server 优先级反转重试，双端皆败则显式导向报错终止。
- **归属知识库**：KBSync_KRS（本地化与同步知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  2 槽 ElementOrder：[0] TargetKeyStream（名单标识或 KBId）；[1] PrimaryResultFlag:UInt（阶段一执行结果 0/1）
- **值域（`UniversalSet`）产出输出元素**：
  UTF-8 字符串流反转路由标签（'already_ok' | 'server' | 'git' | 'abort_error'）

## 映射执行机制与所有权语义

实现手稿设计的两级筛选容错与优先级反转（Priority Inversion）状态机。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBSyncEvalInvertedRoute
( Arg0 Arg1 )
OutElem
Tractable
```
