# UiFrameVersion

***

映射 `UiFrameVersion` 接受 `NullElementSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map UiFrameVersion(&NullElementSet, &NullElementSet, UiFrameVersionFunction);
```

- **功能概述**：返回界面框架知识库版本标识流。
- **归属知识库**：UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）
- **导出与引擎转发通道**：UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  EmptyElement（忽略输入）
- **值域（`NullElementSet`）输出结构**：
  字节流元素（版本字符串流）

## 映射特点与边界/所有权语义

零依赖桥接探针。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiFrameVersion
EmptyElement
VerS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
EmptyElement EmptyElement Null Unlimited Common
VerS String VerSlot Unlimited Login
```
