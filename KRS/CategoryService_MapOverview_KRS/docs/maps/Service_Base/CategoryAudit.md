# CategoryAudit

***

映射 `CategoryAudit` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map CategoryAudit(&ElementOrderSet, &ElementOrderSet, CategoryAuditFunction);
```

- **功能概述**：审计目标知识库的 CategoryInfo 自身范畴对象完备性、服务契约合法性及委派目标一致性。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TargetEntryOrName（UInt 或 Stream）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（4 槽：`[0] ok:UInt`、`[1] categorySI:UInt`、`[2] driftCode:UInt(0=一致,1=缺对象,2=缺槽,3=契约失配,4=委派失配)`、`[3] summary:Stream`）

## 映射特点与边界/所有权语义

用于 `CategoryDefinePipeline` 收尾校验与全仓范畴漂移巡检，确保声明的范畴界限与运行期挂载依赖严格一致。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CategoryAudit
( TargetEntry )
AuditOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
AuditOrder UInt 101 Unlimited Login
```
