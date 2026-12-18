# SubZpdShareContext

***

映射 `SubZpdShareContext` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map SubZpdShareContext(&ElementOrderSet, &UIntSet, SubZpdShareContextFunction);
```

- **功能概述**：将宿主的只读知识库语境直接共享映射给子零轮询机（通道 A：零拷贝共享）。
- **归属知识库**：ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）
- **导出与引擎转发通道**：ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Handle（UInt：子机句柄）；[1] HostCtxSI（UInt/SuperIndex：宿主已挂载语境超索引）
- **值域（`UIntSet`）输出结构**：
  UIntSet（子机侧绑定的共享语境编号；失败返回 0）

## 映射特点与边界/所有权语义

通道 A 真共享视图：底层指向同一份 SubEES 存储，零内存复制开销，仅适用于静态概念库或只读规则库，禁止在共享语境上做并发写签出。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
SubZpdShareContext
( ZpdHandle HostCtxU )
SharedCtxU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ZpdHandle UInt 1 Unlimited Common
HostCtxU UInt 65536 Unlimited Common
SharedCtxU UInt 101 Unlimited Login
```
