# KBServerPing

***

映射 `KBServerPing` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBServerPing(&UniversalSet, &UIntSet, KBServerPingFunction);
```

- **功能概述**：检测知识库服务器端（HTTP 服务或共享交换目录）是否在线可达，为双源主备选路与优先级反转提供实时探针。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] EndpointOverride（可选服务器端点路径/URL 流，空串读取 kb_sync_route.json 的 serverEndpoint）
- **值域（`UIntSet`）产出输出元素**：
  2 槽 ElementOrder：[0] reachable:UInt(1=可达,0=不可达或已禁用)；[1] latencyMs:UInt

## 映射执行机制与所有权语义

当 serverEnabled=false 时立即返回 reachable=0，确保纯 GitHub 实网测试零旁路回退。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBServerPing
InElem
OutElem
Tractable
```
