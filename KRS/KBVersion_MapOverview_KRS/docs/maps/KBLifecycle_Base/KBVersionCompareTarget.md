# KBVersionCompareTarget

***

映射 `KBVersionCompareTarget` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBVersionCompareTarget(&UniversalSet, &ElementOrderSet, KBVersionCompareTargetFunction);
```

- **功能概述**：对比目标知识库在本地名录中的线性版本戳（rev）及目录清单 SHA-256 与远端最新名单，裁决无需更新、未挂载冷更新（OutdatedCold）或已挂载在线热更新（OutdatedHot）。
- **归属知识库**：KBVersion_KRS（版本控制知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：待检测版本的知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  5 槽 ElementOrder：[0] verdict:UInt（0=已是最新,1=需拉取更新,2=本地未安装,3=本地超前）；[1] localRev:UInt；[2] remoteRev:UInt；[3] isMounted:UInt；[4] actionTag:Stream（'UpToDate'|'OutdatedCold'|'OutdatedHot'）

## 映射执行机制与所有权语义

即使 rev 相同而 manifestSha256 内容发生变化亦能精准识别为需更新态。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBVersionCompareTarget
InElem
OutElem
Tractable
```
