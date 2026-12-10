# WorkshopPersist

***

映射 `WorkshopPersist` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopPersist(&ElementOrderSet, &BoolSet, WorkshopPersistFunction);
```

- **功能概述**：将目标知识库的 ISM 分配器、存储页空序与 ISID 全区间对象同步序列化落盘。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：语境 SI）；[1] Offset（UInt：库私域基址）；[2] Folder（Stream：库磁盘文件夹路径）；[3] EES（总环境检索器）
- **值域（`BoolSet`）输出结构**：
  BoolSet（元数据与全部对象成功写盘返回 true，I/O 异常返回 false）

## 映射特点与边界/所有权语义

严格落实 `plugin-development` §3.7 同步写回纪律：先 UpdateParameter 重算页参数，再将 ISM/EmptyOrder/ISID 序列化回 Offset+0/1/3 的 CannedData 槽，最后逐对象落盘。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopPersist
( CtxSI KbOffsetU FolderS EES )
PersistOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 655360 Unlimited Common
KbOffsetU UInt 655360 Unlimited Common
FolderS String ../../KRS/Workshop_KRS Unlimited Common
EES SuperIndex 1 Unlimited Common
PersistOk Bool 0 Unlimited Login
```
