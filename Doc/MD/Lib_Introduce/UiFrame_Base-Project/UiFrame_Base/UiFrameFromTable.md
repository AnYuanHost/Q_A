# UiFrameFromTable

***

映射 `UiFrameFromTable` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameFromTable(&ElementOrderSet, &ElementOrderSet, UiFrameFromTableFunction);
```

- **功能概述**：将制表符分隔（DSV）二维文本直接绑定构造为可点击交互的 Table 界面节点树。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TableId（Stream：表格节点 Id）；[1] DsvText（Stream：`\n` 分行、`\t` 分列、首行表头的文本流，可直接接 `UiDataFetch` 输出）；[2] ActionSpec（Stream，可选：形如 `"name:kb.open:"` 的可点击列命令前缀规则）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（Table 节点树，命中 ActionSpec 的单元格自动生成带 `cmd` 属性的 Button 子节点）

## 映射特点与边界/所有权语义

打通「后端取数 → 界面呈现 → 点击回传命令」的数据驱动闭环，无需为每张业务表手写循环控件脚本。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameFromTable
( TblIdS DsvTextS ClickRuleS )
TableTree
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
TblIdS String KbTable Unlimited Common
DsvTextS String id	name Unlimited Common
ClickRuleS String name:kb.open: Unlimited Common
TableTree String TblTreeSlot Unlimited Login
```
