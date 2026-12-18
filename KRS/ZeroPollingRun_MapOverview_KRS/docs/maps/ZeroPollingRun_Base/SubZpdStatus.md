# SubZpdStatus

***

映射 `SubZpdStatus` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdStatus(&ElementOrderSet, &ElementOrderSet, SubZpdStatusFunction);
```

- **功能概述**：读取子零轮询机当前 8 槽运行状态快照。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（8 槽 `SubZpdStatus_Order`：有效性、运行标志、累计轮次、挂起数、可执行数、在途数、最近错误码、名称流）

## 映射特点与边界/所有权语义

只读无锁/短锁快照拷贝，可在子机后台运行期间安全轮询，供主智能体或 Monitor 守护线程观测子机健康度。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdStatus
( ZpdHandle )
StatusOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
StatusOrd String StatusSlot Unlimited Login
```
