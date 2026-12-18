# ServiceKBaseList

***

映射 `ServiceKBaseList` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceKBaseList(&ElementOrderSet, &ElementOrderSet, ServiceKBaseListFunction);
```

- **功能概述**：枚举内核当前已登记的全部知识库及其挂载语境状态（TagOrder 类型包）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CoreKRSManager；[1] CoreKRSDictionaries；[2] CoreCtxSI；[3] EES
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（TagOrder 类型包：每项含 `id, name, kind, mounted, context`）

## 映射特点与边界/所有权语义

直接读取内核登记表实时语境槽而非扫盘，真实反映各库装载与挂载态。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceKBaseList
( Mgr Dicts CoreCtx EES )
KbListPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
KbListPkg UInt 101 Unlimited Login
```
