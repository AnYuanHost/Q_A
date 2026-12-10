# WorkshopObjectLogout

***

映射 `WorkshopObjectLogout` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopObjectLogout(&ElementOrderSet, &BoolSet, WorkshopObjectLogoutFunction);
```

- **功能概述**：从目标语境注销单个意向性对象并向 ISM 归还其超索引。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：语境 SI）；[1] ObjSI（SuperIndex：待注销对象 SI）；[2] Offset（UInt：库私域基址）；[3] EES（总环境检索器）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功摘除并回收超索引返回 true；基础骨架对象 Offset+0..3 拒绝注销返回 false）

## 映射特点与边界/所有权语义

内置基础设施保护：拒绝注销偏移段前 4 个管理对象（ISIMI / 首页 / CannedData / SIIDI）。注意：对 merged.txt 合并存储库不建议在线删对象，以免快照收缩截断。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopObjectLogout
( CtxSI ObjSI KbOffsetU EES )
LogoutOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 655360 Unlimited Common
ObjSI SuperIndex 655400 Unlimited Common
KbOffsetU UInt 655360 Unlimited Common
EES SuperIndex 1 Unlimited Common
LogoutOk Bool 0 Unlimited Login
```
