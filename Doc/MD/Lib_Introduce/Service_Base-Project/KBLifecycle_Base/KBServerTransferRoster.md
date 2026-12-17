# KBServerTransferRoster

***

映射 `KBServerTransferRoster` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBServerTransferRoster(&UniversalSet, &ElementOrderSet, KBServerTransferRosterFunction);
```

- **功能概述**：从知识库服务器端点拉取远端权威名录 kb_catalog.remote.json 至本地 KB_Staging 暂存区并计算完整性哈希。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] RosterTagStream（名单标识字符串流）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] stagedRosterPath:Stream；[2] rosterSha256:Stream

## 映射执行机制与所有权语义

同时支持 HTTP/HTTPS 端点下载与文件共享交换协议。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBServerTransferRoster
InElem
OutElem
Tractable
```
