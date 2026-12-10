# MonitorAttachProvider

***

映射 `MonitorAttachProvider` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map MonitorAttachProvider(&ElementOrderSet, &BoolSet, MonitorAttachProviderFunction);
```

- **功能概述**：向监控库挂接宿主 `MonitorProvider` 跨模块指标查询回调表指针。
- **归属知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **导出与引擎转发通道**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ProviderPtrView（指向宿主静态生存期 `MonitorProvider` 结构体的视图元素）
- **值域（`BoolSet`）输出结构**：
  BoolSet（校验 `ProviderVersion` 兼容并完成挂接返回 true，否则返回 false）

## 映射特点与边界/所有权语义

注意：传入的 `MonitorProvider` 结构体在宿主侧必须具有静态/进程级生命周期（不能放在栈帧上）；宿主也只应对桥接已装入的那一份 `Monitor_Base.dll`（`GetModuleHandleA`）挂接，切勿二次 `LoadLibrary`。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
MonitorAttachProvider
( ProviderView )
AttachOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
ProviderView String ProvSlot Unlimited Common
AttachOk Bool 0 Unlimited Login
```
