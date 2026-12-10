# WorkshopSolutionArchive

***

映射 `WorkshopSolutionArchive` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopSolutionArchive(&ElementOrderSet, &ElementOrderSet, WorkshopSolutionArchiveFunction);
```

- **功能概述**：将已编译的 SLM 解决方案序列化归档为目标知识库的意向性对象簇。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Offset（UInt：目标库偏移基址）；[1] ArchiveSI（UInt：主档案对象 SI）；[2] CursorSI（UInt：伴随对象起始游标 SI）；[3] SLM（已编译解决方案管理器）；[4] Name（Stream：方案名，如 `"CalcIntAdd"`）；[5] Folder（Stream：库目录路径）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（2 槽结果序：`[0] ok:Bool, [1] endSI:UInt`，其中 `endSI` 为本次归档实际占用的末尾超索引）

## 映射特点与边界/所有权语义

写入主档案对象与伴随节点/参数对象，是 `solutionOwnerTable()` 中最高优先级 `archive` 归属裁决的权威数据来源。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopSolutionArchive
( KbOffsetU ArchSIU CursorSIU SlmObj SolNameS FolderS )
ArchRes
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
KbOffsetU UInt 655360 Unlimited Common
ArchSIU UInt 655410 Unlimited Common
CursorSIU UInt 655411 Unlimited Common
SlmObj String SlmSlot Unlimited Common
SolNameS String DemoSol Unlimited Common
FolderS String ../../KRS/Workshop_KRS Unlimited Common
ArchRes String ArchResSlot Unlimited Login
```
