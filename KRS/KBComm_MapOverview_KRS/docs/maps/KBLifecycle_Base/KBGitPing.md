# KBGitPing

***

映射 `KBGitPing` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBGitPing(&UniversalSet, &UIntSet, KBGitPingFunction);
```

- **功能概述**：检测配置的 Git 远端仓库（如 https://github.com/AnYuanHost/Q_A_KRS.git 或本地裸仓）是否启用且网络可达，供同步路由筛选器决策。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] RepoUrlOverride（可选 Git 仓库 URL 字符串流，空串默认读取 kb_sync_route.json 的 gitRepoUrl）
- **值域（`UIntSet`）产出输出元素**：
  2 槽 ElementOrder：[0] reachable:UInt(1=可达,0=不可达或已禁用)；[1] latencyMs:UInt（探测耗时毫秒）

## 映射执行机制与所有权语义

远端 URL 执行带超时控制的 git ls-remote 探活，本地路径直接核验 .git 仓库结构。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBGitPing
InElem
OutElem
Tractable
```
