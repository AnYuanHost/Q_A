# CategorySync

***

映射 `CategorySync` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map CategorySync(&ElementOrderSet, &ElementOrderSet, CategorySyncFunction);
```

- **功能概述**：在目标知识库中幂等创建或更新权威「自身范畴认识（CategoryInfo / 范畴信息）」意向性对象。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TargetEntry（UInt）；[1] DomainTag（Stream）；[2] ScopeJson（Stream）；[3] ServicesJson（Stream）；[4] BoundaryJson（Stream）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（3 槽：`[0] ok:UInt`、`[1] categorySI:UInt`、`[2] verified:UInt`）

## 映射特点与边界/所有权语义

同时兼容系统内核知识库（`entry=2, context=2` 走 `Op=6/Op=7`）与全部插件知识库（走 `Op=1/Op=3`），统一使用 `KRS_Base` 范畴元质性作为槽质性以避免污染知识库间意向性依赖拓扑。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CategorySync
( TargetEntry DomainTag ScopeS ServicesS BoundaryS )
SyncOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
SyncOrder UInt 101 Unlimited Login
```
