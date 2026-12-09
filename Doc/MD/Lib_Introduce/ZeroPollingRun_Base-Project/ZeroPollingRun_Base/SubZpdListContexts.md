# SubZpdListContexts

***

映射 `SubZpdListContexts` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdListContexts(&ElementOrderSet, &ElementOrderSet, SubZpdListContextsFunction);
```

- **功能概述**：列出指定子零轮询机已挂载或共享的全部语境清单。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（每项为 `{ctxSI:UInt, isShared:Bool, source:Stream}` 的 3 槽描述序）

## 映射特点与边界/所有权语义

清晰区分每个语境来自通道 A（共享）还是通道 B（独立挂载），便于审计子智能体的知识边界。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdListContexts
( ZpdHandle )
CtxListOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
CtxListOrd String CtxListSlot Unlimited Login
```
