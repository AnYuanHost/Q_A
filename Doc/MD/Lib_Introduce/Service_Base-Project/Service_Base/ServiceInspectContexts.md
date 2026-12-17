# ServiceInspectContexts

***

映射 `ServiceInspectContexts` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceInspectContexts(&ElementOrderSet, &ElementOrderSet, ServiceInspectContextsFunction);
```

- **功能概述**：检视总环境检索器（EES）当前挂载的全部 SubEES 语境统计表。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] EES；[1] CoreCtxSI（内核根语境 SI）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（TagOrder 数组：每项含 `si, type, name, objects, totalSize`）

## 映射特点与边界/所有权语义

前端「语境检视」面板的权威数据源。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceInspectContexts
( EES CoreCtx )
CtxSnapPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
CtxSnapPkg UInt 101 Unlimited Login
```
