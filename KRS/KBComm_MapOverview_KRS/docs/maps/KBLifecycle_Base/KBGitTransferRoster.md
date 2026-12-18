# KBGitTransferRoster

***

映射 `KBGitTransferRoster` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBGitTransferRoster(&UniversalSet, &ElementOrderSet, KBGitTransferRosterFunction);
```

- **功能概述**：通过浅层无检出稀疏克隆（--depth 1 --filter=blob:none --no-checkout）从 GitHub 远端仓库仅拉取 kb_catalog.remote.json 至本地 KB_Staging 暂存区。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] RosterTagStream（名单标识字符串流，通常为 'default_roster'）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] stagedRosterPath:Stream；[2] rosterSha256:Stream

## 映射执行机制与所有权语义

在系统临时目录独立工作区执行并强制 core.autocrlf=false，避免拉取全仓代码带来的带宽开销与嵌套 .git 干扰。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBGitTransferRoster
InElem
OutElem
Tractable
```
