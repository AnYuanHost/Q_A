# SubZpdDestroy

***

映射 `SubZpdDestroy` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdDestroy(&ElementOrderSet, &BoolSet, SubZpdDestroyFunction);
```

- **功能概述**：停止子零轮询机（若在运行）、释放整机问答流图与语境资源并从句柄表摘除。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功销毁返回 true，句柄已销毁或无效返回 false）

## 映射特点与边界/所有权语义

内部自动先执行 `SubZpdStop` 同步停机再销毁整机结构；销毁后原句柄永久失效，后续对其调用任何 `SubZpd*` 均安全返回 false/0。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdDestroy
( ZpdHandle )
DestroyOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
DestroyOk Bool 0 Unlimited Login
```
