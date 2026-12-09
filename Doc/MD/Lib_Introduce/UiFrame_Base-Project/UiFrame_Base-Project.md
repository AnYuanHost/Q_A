# UiFrame_Base-Project

## 归属与桥接架构

- **对应知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **动态库与转发机制**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

## 映射集完备性评估

负责纯声明式、零渲染依赖的界面结构树构造与校验：内置标准 IDE 骨架（Ide）、紧凑缩进 DSL 解析（FromSpec）、任意二维 DSV 数据表自动转交互表格树（FromTable）、结构自洽性校验（Validate）、DFS 展平与按 Id 检索（Flatten / Find），以及向问答流图按节点投递 `ui/<Kind>/<Id>` 启发性子问题（Inspire），与下游 `UiRender_Base` 形成清晰的「结构模型 ↔ 绘制后端」解耦。

## 导出原语清单（共 8 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`UiFrameVersion`](./UiFrame_Base/UiFrameVersion.md) | `NullElementSet` | `NullElementSet` | 返回界面框架知识库版本标识流 |
| [`UiFrameIde`](./UiFrame_Base/UiFrameIde.md) | `NullElementSet` | `ElementOrderSet` | 构造与前端工作台同构的标准四区 IDE 界面根节点树（活动栏/侧栏/编辑区/底部面板） |
| [`UiFrameFromSpec`](./UiFrame_Base/UiFrameFromSpec.md) | `ElementOrderSet` | `ElementOrderSet` | 将紧凑缩进文本 DSL 解析构造为层次化界面节点树 |
| [`UiFrameFromTable`](./UiFrame_Base/UiFrameFromTable.md) | `ElementOrderSet` | `ElementOrderSet` | 将制表符分隔（DSV）二维文本直接绑定构造为可点击交互的 Table 界面节点树 |
| [`UiFrameValidate`](./UiFrame_Base/UiFrameValidate.md) | `ElementOrderSet` | `ElementOrderSet` | 对界面节点树执行结构合法性、Id 唯一性与父子嵌套约束校验 |
| [`UiFrameFlatten`](./UiFrame_Base/UiFrameFlatten.md) | `ElementOrderSet` | `ElementOrderSet` | 按深度优先（DFS）前序遍历将界面节点树展平为线性摘要列表 |
| [`UiFrameFind`](./UiFrame_Base/UiFrameFind.md) | `ElementOrderSet` | `ElementOrderSet` | 在界面节点树中按控件 `Id` 递归检索目标子树节点 |
| [`UiFrameInspire`](./UiFrame_Base/UiFrameInspire.md) | `ElementOrderSet` | `UIntSet` | 遍历界面节点树并将尚未派发的业务区域作为 `ui/<Kind>/<Id>` 启发性问题投递入引擎 |
