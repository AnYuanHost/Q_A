# ServiceKBaseObjects

***

映射 `ServiceKBaseObjects` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceKBaseObjects(&ElementOrderSet, &ElementOrderSet, ServiceKBaseObjectsFunction);
```

- **功能概述**：枚举指定已挂载语境内的全部意向性对象超索引与 ShowStream 名称列表。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSIUInt（UInt：目标语境编号）；[1] EES（总环境检索器）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（TagOrder 类型包：`[{si, name}]`）

## 映射特点与边界/所有权语义

直接遍历 SubEES 页表提取对象与 GBK->UTF-8 显示名，避免逐对象二次检索开销。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceKBaseObjects
( CtxU EES )
ObjListPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ObjListPkg UInt 101 Unlimited Login
```
