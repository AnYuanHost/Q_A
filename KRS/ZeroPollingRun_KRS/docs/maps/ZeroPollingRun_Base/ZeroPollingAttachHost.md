# ZeroPollingAttachHost

***

映射 `ZeroPollingAttachHost` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map ZeroPollingAttachHost(&ElementOrderSet, &BoolSet, ZeroPollingAttachHostFunction);
```

- **功能概述**：将宿主进程的全局通用映射检索器（UniversalMapSearcherElement）视图挂接至本 DLL。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] HostUMSView（宿主 UniversalMapSearcherElement 三槽视图元素）
- **值域（`BoolSet`）输出结构**：
  BoolSet（视图结构合法并完成静态绑定返回 true，否则返回 false）

## 映射特点与边界/所有权语义

跨 DLL 必需前置：因每个 DLL 拥有独立的全局变量副本，未调用本原语挂接宿主真表时 `SubZpdCreate` 会显式拒绝创建，避免子机在 Replace/Active 相位解空指针崩溃；内部仅持浅视图不释放宿主内存。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ZeroPollingAttachHost
( HostUms )
AttachOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
HostUms String HostUmsSlot Unlimited Common
AttachOk Bool 0 Unlimited Login
```
