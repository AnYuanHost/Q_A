# SubZpdMountKRS

***

映射 `SubZpdMountKRS` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdMountKRS(&ElementOrderSet, &UIntSet, SubZpdMountKRSFunction);
```

- **功能概述**：在子零轮询机自己的 EES 上独立挂载一个知识库副本（通道 B：状态隔离）。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）；[1] DictEntrySI（UInt：目标知识库字典登记超索引）
- **值域（`UIntSet`）输出结构**：
  UIntSet（子机侧新分配的独立语境超索引号；失败返回 0）

## 映射特点与边界/所有权语义

通道 B 强隔离语义：从磁盘独立装载意向性对象入子机私有 SubEES，主/子机任意一侧修改对象对另一侧均不可见，避免并发写争用。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdMountKRS
( ZpdHandle EntrySIU )
SubCtxU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
EntrySIU UInt 66055 Unlimited Common
SubCtxU UInt 101 Unlimited Login
```
