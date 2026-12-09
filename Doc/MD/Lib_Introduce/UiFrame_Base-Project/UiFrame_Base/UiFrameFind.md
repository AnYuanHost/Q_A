# UiFrameFind

***

映射 `UiFrameFind` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameFind(&ElementOrderSet, &ElementOrderSet, UiFrameFindFunction);
```

- **功能概述**：在界面节点树中按控件 `Id` 递归检索目标子树节点。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] NodeTree（界面节点树根元素）；[1] TargetId（Stream：待查找的控件 Id 字符串流）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（2 槽序：`[0] found:Bool, [1] node:Element（命中节点的深拷贝，未命中为空）`）

## 映射特点与边界/所有权语义

返回独立拷贝而非内部裸指针，安全隔离后续局部变换。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameFind
( IdeTree TargetIdS )
FindRes
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
IdeTree String TreeSlot Unlimited Common
TargetIdS String sidebar Unlimited Common
FindRes String FindSlot Unlimited Login
```
