# SubZpdStop

***

映射 `SubZpdStop` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdStop(&ElementOrderSet, &BoolSet, SubZpdStopFunction);
```

- **功能概述**：置子零轮询机退出门闩并阻塞等待其后台驱动线程安全退出。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）
- **值域（`BoolSet`）输出结构**：
  BoolSet（线程已完全退出且 `PDZEngineLoopActive` 归零返回 true，句柄无效返回 false）

## 映射特点与边界/所有权语义

强同步语义：必须等到工作线程真正离开四相位循环才返回，确保随后的 `SubZpdDestroy` 不会释放线程仍在读取的问答流图。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdStop
( ZpdHandle )
StopOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
StopOk Bool 0 Unlimited Login
```
