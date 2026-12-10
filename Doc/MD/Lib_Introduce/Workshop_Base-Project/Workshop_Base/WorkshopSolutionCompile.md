# WorkshopSolutionCompile

***

映射 `WorkshopSolutionCompile` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopSolutionCompile(&ElementOrderSet, &ElementOrderSet, WorkshopSolutionCompileFunction);
```

- **功能概述**：在内存沙盒中编译 `.lan` 问答流图源码与 `.pi` 参数表源码并产出 SLM。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] LanStream（Stream：无 UTF-8 BOM 的 `.lan` 文本字节流）；[1] PiStream（Stream：无 UTF-8 BOM 的 `.pi` 文本字节流）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（5 槽结果序：`[0] ok:Bool, [1] firstNodes:UInt, [2] secondNodes:UInt, [3] errText:Stream, [4] slm:SLM`）

## 映射特点与边界/所有权语义

纯计算/临时文件编译通路，不触碰宿主正在运行的问答流图与语境；内置 SEH 异常保护，语法错误或缺失文件时安全返回 `ok=false` 与可读错误流。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopSolutionCompile
( LanSrcS PiSrcS )
CompileRes
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
LanSrcS String LanCodeSlot Unlimited Common
PiSrcS String PiCodeSlot Unlimited Common
CompileRes String CompileOutSlot Unlimited Login
```
