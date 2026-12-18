# UiFrameFromSpec

***

映射 `UiFrameFromSpec` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameFromSpec(&ElementOrderSet, &ElementOrderSet, UiFrameFromSpecFunction);
```

- **功能概述**：将紧凑缩进文本 DSL 解析构造为层次化界面节点树。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] SpecText（Stream：按行缩进表示父子层级的 `<Kind> <Id> [Title] [k=v ...]` 描述流）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（解析生成的根节点树）

## 映射特点与边界/所有权语义

纯函数无全局副作用，让 `.lan` 脚本仅凭一段多行字符串常量即可声明复杂窗口层级。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameFromSpec
( SpecDslS )
SpecTree
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
SpecDslS String Window_main_Demo Unlimited Common
SpecTree String SpecTreeSlot Unlimited Login
```
