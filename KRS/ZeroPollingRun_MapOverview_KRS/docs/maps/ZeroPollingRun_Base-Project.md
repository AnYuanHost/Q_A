# ZeroPollingRun_Base-Project

## 归属与桥接架构

- **对应知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **动态库与转发机制**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

## 映射集完备性评估

围绕「受主智能体完全管控的子零轮询机（SubZpd）」提供完整生命周期（Create / Start / Stop / Step / Destroy / IsValid）、双通道语境隔离与共享（ShareContext 通道 A 只读共享、MountKRS 通道 B 独立挂载、ListContexts）、私有映射注入（PrivateMap）与可观测性（Status / Metric / List）共 15 个原语，严格维护主/子机 UMS 真表挂接与线程退出同步不变式。

## 导出原语清单（共 15 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ZeroPollingVersion`](./ZeroPollingRun_Base/ZeroPollingVersion.md) | `NullElementSet` | `NullElementSet` | 返回零轮询机运行库版本标识流 `"zpd-run/1.0"` |
| [`ZeroPollingAttachHost`](./ZeroPollingRun_Base/ZeroPollingAttachHost.md) | `ElementOrderSet` | `BoolSet` | 将宿主进程的全局通用映射检索器（UniversalMapSearcherElement）视图挂接至本 DLL |
| [`SubZpdCreate`](./ZeroPollingRun_Base/SubZpdCreate.md) | `ElementOrderSet` | `UIntSet` | 装配一台全新的子零轮询机实例并返回单调递增句柄 |
| [`SubZpdStart`](./ZeroPollingRun_Base/SubZpdStart.md) | `ElementOrderSet` | `BoolSet` | 为指定句柄的子零轮询机启动后台四相位驱动线程 |
| [`SubZpdStop`](./ZeroPollingRun_Base/SubZpdStop.md) | `ElementOrderSet` | `BoolSet` | 置子零轮询机退出门闩并阻塞等待其后台驱动线程安全退出 |
| [`SubZpdDestroy`](./ZeroPollingRun_Base/SubZpdDestroy.md) | `ElementOrderSet` | `BoolSet` | 停止子零轮询机（若在运行）、释放整机问答流图与语境资源并从句柄表摘除 |
| [`SubZpdStep`](./ZeroPollingRun_Base/SubZpdStep.md) | `ElementOrderSet` | `UIntSet` | 在静止态（无后台线程）下同步驱动子零轮询机执行一轮四相位泵进 |
| [`SubZpdStatus`](./ZeroPollingRun_Base/SubZpdStatus.md) | `ElementOrderSet` | `ElementOrderSet` | 读取子零轮询机当前 8 槽运行状态快照 |
| [`SubZpdIsValid`](./ZeroPollingRun_Base/SubZpdIsValid.md) | `ElementOrderSet` | `BoolSet` | 判定子零轮询机句柄在句柄表中是否存活有效 |
| [`SubZpdList`](./ZeroPollingRun_Base/SubZpdList.md) | `NullElementSet` | `ElementOrderSet` | 枚举当前进程内全部存活的子零轮询机摘要列表 |
| [`SubZpdMetric`](./ZeroPollingRun_Base/SubZpdMetric.md) | `ElementOrderSet` | `ElementOrderSet` | 按指标键名读取指定子零轮询机的单项量化运行指标 |
| [`SubZpdMountKRS`](./ZeroPollingRun_Base/SubZpdMountKRS.md) | `ElementOrderSet` | `UIntSet` | 在子零轮询机自己的 EES 上独立挂载一个知识库副本（通道 B：状态隔离） |
| [`SubZpdShareContext`](./ZeroPollingRun_Base/SubZpdShareContext.md) | `ElementOrderSet` | `UIntSet` | 将宿主的只读知识库语境直接共享映射给子零轮询机（通道 A：零拷贝共享） |
| [`SubZpdListContexts`](./ZeroPollingRun_Base/SubZpdListContexts.md) | `ElementOrderSet` | `ElementOrderSet` | 列出指定子零轮询机已挂载或共享的全部语境清单 |
| [`SubZpdPrivateMap`](./ZeroPollingRun_Base/SubZpdPrivateMap.md) | `ElementOrderSet` | `BoolSet` | 向指定子零轮询机的私有映射检索表（PMapSet）注入专属原语映射 |
