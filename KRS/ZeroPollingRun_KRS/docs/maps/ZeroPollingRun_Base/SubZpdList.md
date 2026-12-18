# SubZpdList

***

映射 `SubZpdList` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdList(&NullElementSet, &ElementOrderSet, SubZpdListFunction);
```

- **功能概述**：枚举当前进程内全部存活的子零轮询机摘要列表。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（空定义域）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（每项为 `{handle:UInt, running:Bool, rounds:UInt, lastError:UInt}` 的 4 槽子序）

## 映射特点与边界/所有权语义

为 Daemon 监控智能体（`MonProviderEnumTargets`）提供动态子机发现能力，返回深拷贝快照。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdList
EmptyElement
ZpdListOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
ZpdListOrd String ListSlot Unlimited Login
```
