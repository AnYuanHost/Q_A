# Bootstrap_Base 项目开发手册

`Bootstrap_Base` 是 Q_A 系统的**自举匹配引擎**——为问答流图（QuestionFlowMap）捕获由多个节点组成的复杂父任务提供匹配算法。项目编译为动态链接库，向下游（脚本语言解释器、零轮询机）提供"在问题流图中识别出与某个解结构同构的节点子图"的核心能力。

## 目录

| 文件 | 内容 |
|---|---|
| [00-项目概述](00-项目概述.md) | 定位、架构分层、与内核的关系 |
| [01-数据结构参考](01-数据结构参考.md) | 全部 `*_Struct` 槽位常量与 `Set` 测试约定 |
| [02-SolutionMatch-复杂父任务匹配](02-SolutionMatch-复杂父任务匹配.md) | 分层子图匹配引擎：SMIO/SMMO/SMMAO/SLMIO/SMFRM* 全链 |
| [03-SingleMatch-单节点匹配](03-SingleMatch-单节点匹配.md) | 轻量单节点匹配器：SM/SMR + RPTF 复用 |
| [04-SolutionBootstrap-字典与捕获](04-SolutionBootstrap-字典与捕获.md) | BSDM/BCD/BSDMLD 字典管理器 + CatchInspire/ConstructSolution 捕获 |
| [05-IntentionalityCreater-自举知识库](05-IntentionalityCreater-自举知识库.md) | 32 个 `CreateIntentionality_*` + `CreateSolutionBootstrapKnowledge` |
| [06-InformationCreater-上下文词典](06-InformationCreater-上下文词典.md) | ContextDictionaries / ContextActiveDictionaries |
| [07-测试指南](07-测试指南.md) | `Code_Test` 测试 Map、`BootstrapTestMain` 入口、用例清单 |
| [08-已知问题与风险](08-已知问题与风险.md) | 旧超索引体系、定长数组、异常处理约定、修复遗留 |

## 快速入口

- **匹配单个父任务节点** → [SingleMatch](03-SingleMatch-单节点匹配.md)（`SingleMatchMain`）
- **匹配多节点复杂父任务** → [SolutionMatch](02-SolutionMatch-复杂父任务匹配.md)（`SolutionMatchFactoryMain`）
- **从挂起节点捕获候选解** → [SolutionBootstrap](04-SolutionBootstrap-字典与捕获.md)（`BootstrapCatchInspire`）
- **运行单元测试** → 编译 `Bootstrap_Base` Application 配置 → 运行 `BootstrapTestMain`
