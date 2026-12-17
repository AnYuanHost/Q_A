# KBVersionSyncLocalStamp

***

映射 `KBVersionSyncLocalStamp` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBVersionSyncLocalStamp(&UniversalSet, &UIntSet, KBVersionSyncLocalStampFunction);
```

- **功能概述**：在远端新版知识库包原子替换落盘后，将该库在本地 kb_catalog.json 中的 rev、semver、releaseTag 与重算后的真实 manifestSha256 同步刷新至最新值。
- **归属知识库**：KBVersion_KRS（版本控制知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：刚完成远端包替换的知识库 ID）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（同步后的最新线性版本戳 rev）

## 映射执行机制与所有权语义

原子写盘持久化，随后在线热更新流水线即可调用 KBLoadRequest 重新挂载新版知识库。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBVersionSyncLocalStamp
( Arg0 Arg1 )
OutElem
Tractable
```
