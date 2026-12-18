# KBSyncCommitRoster

***

映射 `KBSyncCommitRoster` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBSyncCommitRoster(&UniversalSet, &UIntSet, KBSyncCommitRosterFunction);
```

- **功能概述**：将暂存区的 kb_catalog.remote.json 与本地 kb_catalog.json 智能合并：自动登记本地未知的远端新知识库，并为本地已有库保留当前 rev/isMounted 以供后续版本比对。
- **归属知识库**：KBSync_KRS（本地化与同步知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] GuardFlag（4B UInt 或数字流：1=允许合并提交，0=放弃提交）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=成功合并远端新库与远端下载元数据至本地 kb_catalog.json，500=失败）

## 映射执行机制与所有权语义

同步补写远端最新的 releaseTag / releaseAssetUrl / packageSha256，不覆盖本地尚未升级的旧 rev 版本戳。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBSyncCommitRoster
InElem
OutElem
Tractable
```
