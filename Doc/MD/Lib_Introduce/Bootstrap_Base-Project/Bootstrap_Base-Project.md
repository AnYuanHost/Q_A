# Bootstrap_Base-Project

## 归属与桥接架构

- **对应知识库**：Bootstrap_KRS（自举构建知识库，私域偏移 0x020000，入口 65595）
- **动态库与转发机制**：Bootstrap_Lib 静态链接进宿主 SvcPMapTable（无跨 DLL 堆边界）

## 映射集完备性评估

提供自举捕获—语境构造—子图构建替换（Catch → Construct / BuildKeyed → SolutionReplace）与并发信号量门控的底层流水线算子；按 AGENTS.md 强制规范，非自举业务知识库一律通过「图 2 启发占位节点 + 三段式捕获筛选构建」推进，不直接调用自举投递算子。

## 导出原语清单（共 15 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`BootstrapPostInspireQuestion`](./Bootstrap_Base/BootstrapPostInspireQuestion.md) | `ElementOrderSet` | `UIntSet` | 向零轮询机问答流图投递一个 `Pending|QN_Inspire(0x100)` 启发性父问题节点（仅限自举基础设施与海报方案使用） |
| [`BootstrapInspireTask`](./Bootstrap_Base/BootstrapInspireTask.md) | `ElementOrderSet` | `NullElementSet` | 海报方案（Poster）专用的按名启发任务声明算子 |
| [`BootstrapPostIf`](./Bootstrap_Base/BootstrapPostIf.md) | `ElementOrderSet` | `UIntSet` | 当布尔条件为真时向引擎投递指定键名的启发性问题节点（条件投递原语） |
| [`BootstrapWaitInspireDrain`](./Bootstrap_Base/BootstrapWaitInspireDrain.md) | `ElementOrderSet` | `BoolSet` | 等待问答流图中在途的启发性挂起任务排空收敛 |
| [`BootstrapSetBool`](./Bootstrap_Base/BootstrapSetBool.md) | `ElementOrderSet` | `BoolSet` | 将指定布尔共享槽置为 true |
| [`BootstrapClearBool`](./Bootstrap_Base/BootstrapClearBool.md) | `ElementOrderSet` | `BoolSet` | 将指定布尔共享槽复位为 false（常用于并发解法尾节点释放 Busy 标志） |
| [`BootstrapSemTryAcquire`](./Bootstrap_Base/BootstrapSemTryAcquire.md) | `ElementOrderSet` | `BoolSet` | 非阻塞尝试获取命名启发信号量（防单实例循环方案并发重入叠图） |
| [`BootstrapSemRelease`](./Bootstrap_Base/BootstrapSemRelease.md) | `ElementOrderSet` | `BoolSet` | 释放命名启发信号量（循环方案必须在与下一轮占位并行的收尾分支末尾调用） |
| [`BootstrapCatchInspire`](./Bootstrap_Base/BootstrapCatchInspire.md) | `ElementOrderSet` | `ElementOrderSet` | 扫描问答流图挂起链并对照 BSDM 解法字典捕获匹配的启发性父问题，生成 BCR 捕获结果项 |
| [`BootstrapConstructSolution`](./Bootstrap_Base/BootstrapConstructSolution.md) | `ElementOrderSet` | `ElementOrderSet` | 按 BCR 捕获项与已指派语境字典构造待拼入全局流图的局部子图实例 |
| [`BootstrapBuildKeyedSolution`](./Bootstrap_Base/BootstrapBuildKeyedSolution.md) | `ElementOrderSet` | `UIntSet` | 消费紧凑构建域（BKDom）中的捕获项并按匹配键的 SLM 执行子图构建与 `SolutionReplace` 物理替换 |
| [`BootstrapSetEngineExit`](./Bootstrap_Base/BootstrapSetEngineExit.md) | `ElementOrderSet` | `BoolSet` | 置位零轮询机退出标志（`KRSPDZ_Exit`），引导引擎在当前轮收尾后优雅停机 |
| [`BootstrapAttachInspireSolutions`](./Bootstrap_Base/BootstrapAttachInspireSolutions.md) | `ElementOrderSet` | `UIntSet` | 将知识库归档的候选解法批量装载提交至 Inspire BSDM 字典管理器 |
| [`BootstrapSFLoadParameters`](./Bootstrap_Base/BootstrapSFLoadParameters.md) | `ElementOrderSet` | `BoolSet` | 在解决方案工厂构建期将 SLM 参数表（SLPD）装载进工厂实例 |
| [`BootstrapFillInspireContext`](./Bootstrap_Base/BootstrapFillInspireContext.md) | `ElementOrderSet` | `BoolSet` | 在解决方案工厂构建期为未显式指派语境的参数填充启发式默认语境（0xFF00） |
