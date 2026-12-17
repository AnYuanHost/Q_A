# ServiceKBaseObject

***

映射 `ServiceKBaseObject` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceKBaseObject(&ElementOrderSet, &ElementOrderSet, ServiceKBaseObjectFunction);
```

- **功能概述**：读取指定语境内单个意向性对象的完整 `<质性, 质料>` 序偶表并编码为 TLV 对象包。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSIUInt（UInt）；[1] ObjSIUInt（UInt）；[2] EES（总环境检索器）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（TagOrder 对象包：`{si, name, size, pairs:[{q, t, v}]}`）

## 映射特点与边界/所有权语义

结合 `SvcCollectMountedSIs` 真实挂载集合精准区分小尺寸质料是对象超索引引用还是普通字节值。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceKBaseObject
( CtxU ObjU EES )
ObjDetailPkg
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ObjDetailPkg UInt 101 Unlimited Login
```
