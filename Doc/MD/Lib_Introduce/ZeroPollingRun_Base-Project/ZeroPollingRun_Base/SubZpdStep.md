# SubZpdStep

***

映射 `SubZpdStep` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdStep(&ElementOrderSet, &UIntSet, SubZpdStepFunction);
```

- **功能概述**：在静止态（无后台线程）下同步驱动子零轮询机执行一轮四相位泵进。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：处于停止态的子机句柄）
- **值域（`UIntSet`）输出结构**：
  UIntSet（`SubZpdStepCode` 状态码：正常推进/空闲收敛/句柄无效/后台线程冲突拒绝）

## 映射特点与边界/所有权语义

确定性单步调试核心原语：若该子机后台线程正在运行（`running=true`），本映射立即拒绝并返回冲突码，绝不并发踩图。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdStep
( ZpdHandle )
StepCode
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
StepCode UInt 101 Unlimited Login
```
