# KBSyncAtomicCommitKB

***

映射 `KBSyncAtomicCommitKB` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBSyncAtomicCommitKB(&ElementOrderSet, &UIntSet, KBSyncAtomicCommitKBFunction);
```

- **功能概述**：将 KB_Staging 中经校验通过的知识库文件原子部署至 KRS/<KBId>/，同时恢复关联的 KRS/Data/KRS_Solution/*.{lan,pi} 与 x64/Debug/*.dll，失败时自动从 .bak 回滚。
- **归属知识库**：KBSync_KRS（本地化与同步知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  2 槽 ElementOrder：[0] TargetKBId:Stream；[1] ExpectedSha256:Stream（可选期望哈希）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=原子替换安装成功并更新名录 isLocalized=true，500=校验或落位失败并回滚备份）

## 映射执行机制与所有权语义

对 Windows 进程已映射锁定的旧 DLL 支持先重命名为 .old_locked 再拷入新版 DLL，支持在线热替换。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBSyncAtomicCommitKB
( Arg0 Arg1 )
OutElem
Tractable
```
