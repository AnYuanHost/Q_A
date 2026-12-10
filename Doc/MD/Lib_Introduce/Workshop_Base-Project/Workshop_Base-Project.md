# Workshop_Base-Project

## 归属与桥接架构

- **对应知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **动态库与转发机制**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

## 映射集完备性评估

提供面向工具生态的受控写路径与编译归档闭环：写门控（Guard）、意向性对象增删改与持久化（ObjectLogin / ObjectPut / ObjectLogout / Persist / ISMDrop）、新库骨架生成（KRSCreate）、脚本编译归档与路由登记（SolutionCompile / SolutionArchive / RouteRegister）以及调试输出流（DebugOutput / DebugTail）。全部原语显式接收语境/偏移/EES 参数，不依赖跨 DLL 全局 8Bit 引用副本。

## 导出原语清单（共 13 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`WorkshopVersion`](./Workshop_Base/WorkshopVersion.md) | `NullElementSet` | `NullElementSet` | 返回工作坊插件库版本标识字节流（桥接连通性探针） |
| [`WorkshopGuard`](./Workshop_Base/WorkshopGuard.md) | `ElementOrderSet` | `BoolSet` | 校验目标语境是否允许工作坊写入（拦截对内核根语境的误写） |
| [`WorkshopObjectLogin`](./Workshop_Base/WorkshopObjectLogin.md) | `ElementOrderSet` | `NullElementSet` | 在目标知识库语境的 ISM 分配器中申请新超索引并挂载空意向性对象 |
| [`WorkshopObjectPut`](./Workshop_Base/WorkshopObjectPut.md) | `ElementOrderSet` | `BoolSet` | 向目标语境中的意向性对象批量写入或更新 `<质性SI, 质料>` 序偶槽 |
| [`WorkshopObjectLogout`](./Workshop_Base/WorkshopObjectLogout.md) | `ElementOrderSet` | `BoolSet` | 从目标语境注销单个意向性对象并向 ISM 归还其超索引 |
| [`WorkshopPersist`](./Workshop_Base/WorkshopPersist.md) | `ElementOrderSet` | `BoolSet` | 将目标知识库的 ISM 分配器、存储页空序与 ISID 全区间对象同步序列化落盘 |
| [`WorkshopISMDrop`](./Workshop_Base/WorkshopISMDrop.md) | `ElementOrderSet` | `BoolSet` | 作废工作坊 DLL 内部缓存的指定语境 ISM 分配器实例 |
| [`WorkshopSolutionCompile`](./Workshop_Base/WorkshopSolutionCompile.md) | `ElementOrderSet` | `ElementOrderSet` | 在内存沙盒中编译 `.lan` 问答流图源码与 `.pi` 参数表源码并产出 SLM |
| [`WorkshopSolutionArchive`](./Workshop_Base/WorkshopSolutionArchive.md) | `ElementOrderSet` | `ElementOrderSet` | 将已编译的 SLM 解决方案序列化归档为目标知识库的意向性对象簇 |
| [`WorkshopRouteRegister`](./Workshop_Base/WorkshopRouteRegister.md) | `ElementOrderSet` | `BoolSet` | 向服务路由表（524335.txt）幂等追加或更新 `op → 方案档案SI` 映射条目 |
| [`WorkshopKRSCreate`](./Workshop_Base/WorkshopKRSCreate.md) | `ElementOrderSet` | `BoolSet` | 在指定目录初始化一个全新业务知识库的 6 个标准基础意向性对象骨架 |
| [`WorkshopDebugOutput`](./Workshop_Base/WorkshopDebugOutput.md) | `ElementOrderSet` | `ElementOrderSet` | 向工作坊内存环形调试日志缓冲区追加一条结构化输出行 |
| [`WorkshopDebugTail`](./Workshop_Base/WorkshopDebugTail.md) | `ElementOrderSet` | `ElementOrderSet` | 按序号游标增量拉取工作坊调试日志缓冲区中的新输出行 |
