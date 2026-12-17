# KBServerTransferSingleKB

***

映射 `KBServerTransferSingleKB` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBServerTransferSingleKB(&UniversalSet, &ElementOrderSet, KBServerTransferSingleKBFunction);
```

- **功能概述**：从知识库服务器拉取指定知识库的 .krs.zip 标准包或 packages/<KBId> 目录至本地暂存区，完成双重 SHA-256 完整性核验。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：待从服务器拉取的知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] stagedKBDir:Stream；[2] manifestSha256:Stream

## 映射执行机制与所有权语义

与 GitHub Release 包共用完全一致的 .krs.zip 容器规范与解包器，保证双端同步零格式转换。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBServerTransferSingleKB
InElem
OutElem
Tractable
```
