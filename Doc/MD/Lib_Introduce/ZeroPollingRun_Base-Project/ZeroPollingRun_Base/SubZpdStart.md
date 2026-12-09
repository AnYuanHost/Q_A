# SubZpdStart

***

映射 `SubZpdStart` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdStart(&ElementOrderSet, &BoolSet, SubZpdStartFunction);
```

- **功能概述**：为指定句柄的子零轮询机启动后台四相位驱动线程。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：SubZpdCreate 返回的子机句柄）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功启动或已在运行返回 true，句柄无效返回 false）

## 映射特点与边界/所有权语义

驱动线程运行期间严禁对该句柄并发调用同步 `SubZpdStep`（本库内部做互斥拦截以防问答流图并发撕裂）。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdStart
( ZpdHandle )
StartOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
StartOk Bool 0 Unlimited Login
```
