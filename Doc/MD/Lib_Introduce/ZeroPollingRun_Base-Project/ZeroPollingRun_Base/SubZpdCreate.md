# SubZpdCreate

***

映射 `SubZpdCreate` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdCreate(&ElementOrderSet, &UIntSet, SubZpdCreateFunction);
```

- **功能概述**：装配一台全新的子零轮询机实例并返回单调递增句柄。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] EES（宿主环境检索器引用）；[1] Name（Stream：子机标识名）；[2] Capacity（UInt：初始问答流图节点容量）
- **值域（`UIntSet`）输出结构**：
  UIntSet（大于 0 的子机句柄 UInt；若未执行 ZeroPollingAttachHost 或参数非法则返回 0）

## 映射特点与边界/所有权语义

句柄表受互斥锁保护且单调递增永不复用（防 ABA 问题）；子机共享宿主 UniversalMapSearcherElement 以继承全部公开原语，初始处于静止态（未起驱动线程）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdCreate
( EES ZpdNameS CapU )
ZpdHandle
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EES SuperIndex 1 Unlimited Common
ZpdNameS String WorkerZpd0 Unlimited Common
CapU UInt 256 Unlimited Common
ZpdHandle UInt 101 Unlimited Login
```
