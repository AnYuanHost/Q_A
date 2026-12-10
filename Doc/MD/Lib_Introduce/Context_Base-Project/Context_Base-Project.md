# Context_Base-Project

## 归属与桥接架构

- **对应知识库**：Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）
- **动态库与转发机制**：Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）

## 映射集完备性评估

分为「SubEES 运行期语境生命周期（Apply / Ensure / Logout）」与「SLCD 解法语境指派字典加工（New / Select / Assign / Inherit / AssignUnset）」两组共 8 个正交原语，完整支撑 `plugin-development` §3.17 的两条语境来源（父任务匹配包继承 + 语境构造启发性问题兜底指派），项级读写直接复用内核 EES 原语，满足最小完备准则。

## 导出原语清单（共 8 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ContextApply`](./Context_Base/ContextApply.md) | `ElementOrderSet` | `NullElementSet` | 向总环境检索器动态申请并挂载一个全新 SuperIndexSubEES 语境 |
| [`ContextEnsure`](./Context_Base/ContextEnsure.md) | `ElementOrderSet` | `BoolSet` | 幂等确保指定固定超索引的语境（SubEES）已创建并挂载 |
| [`ContextLogout`](./Context_Base/ContextLogout.md) | `ElementOrderSet` | `BoolSet` | 从总环境检索器摘除指定语境并释放其 SubEES 存储本体 |
| [`ContextNew`](./Context_Base/ContextNew.md) | `NullElementSet` | `ElementOrderSet` | 构造空的解决方案语境指派字典（SLCD）实例 |
| [`ContextSelect`](./Context_Base/ContextSelect.md) | `ElementOrderSet` | `NullElementSet` | 在语境指派字典（SLCD）中按语境信息键查询已指派的语境超索引 |
| [`ContextAssign`](./Context_Base/ContextAssign.md) | `ElementOrderSet` | `BoolSet` | 对语境指派字典（SLCD）中已存在的单个键显式指派语境超索引 |
| [`ContextAssignUnset`](./Context_Base/ContextAssignUnset.md) | `ElementOrderSet` | `UIntSet` | 将语境指派字典（SLCD）中所有尚未指派的空缺条目统一填为默认语境 |
| [`ContextInherit`](./Context_Base/ContextInherit.md) | `ElementOrderSet` | `UIntSet` | 从父任务匹配包（SMRP/SMPP）或源 SLCD 向目标 SLCD 继承同名参数的语境指派 |
