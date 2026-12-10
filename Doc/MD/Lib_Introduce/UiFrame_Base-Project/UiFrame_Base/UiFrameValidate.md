# UiFrameValidate

***

映射 `UiFrameValidate` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameValidate(&ElementOrderSet, &ElementOrderSet, UiFrameValidateFunction);
```

- **功能概述**：对界面节点树执行结构合法性、Id 唯一性与父子嵌套约束校验。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] NodeTree（待校验的界面节点树根元素）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽序：`[0] ok:Bool, [1] nodes:UInt（节点总数）, [2] errors:Order<Stream>（错误明细列表）`）

## 映射特点与边界/所有权语义

在送入渲染器前静态拦截重复 Id、非法容器嵌套或损坏槽位，错误列表逐条可读。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameValidate
( IdeTree )
ValReport
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
IdeTree String TreeSlot Unlimited Common
ValReport String ValRepSlot Unlimited Login
```
