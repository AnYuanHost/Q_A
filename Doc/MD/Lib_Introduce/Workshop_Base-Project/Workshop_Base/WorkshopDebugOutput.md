# WorkshopDebugOutput

***

映射 `WorkshopDebugOutput` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopDebugOutput(&ElementOrderSet, &ElementOrderSet, WorkshopDebugOutputFunction);
```

- **功能概述**：向工作坊内存环形调试日志缓冲区追加一条结构化输出行。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  变长序偶序列 `{TypeStream, ValueElement}...`（每项描述一段输出片段的类型标签与值）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽序：`[0] ok:Bool, [1] seq:UInt（递增行序号）, [2] line:Stream（格式化后的单行文本）`）

## 映射特点与边界/所有权语义

线程安全（内部互斥锁保护递增序号与环形队列），专门供 `.lan` 解决方案在不打开文件句柄的前提下向前端工作坊控制台实时吐出观测点数据。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopDebugOutput
( TagPair )
DbgOutRes
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
TagPair String TagPairSlot Unlimited Common
DbgOutRes String DbgOutSlot Unlimited Login
```
