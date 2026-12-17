# KBOpFetch

***

映射 `KBOpFetch` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBOpFetch(&ElementOrderSet, &ElementOrderSet, KBOpFetchFunction);
```

- **功能概述**：直接从已挂载语境读取指定意向性对象在给定质性超索引槽上的原始质料并摊平为五元组。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine；[1] CtxSI（UInt）；[2] ObjSI（UInt）；[3] QualitySI（UInt：质性超索引）；[4] OutOrder（可选预分配 5 槽序）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（5 槽序：`[0] Kind(1..6), [1] Size, [2] UIntVal, [3] TextStream, [4] IsSuperIndexRef`）

## 映射特点与边界/所有权语义

绕过 TLV 二次重编码直接解读真实存储元素，精准保留 `Intent/UInt/Text/Order/SI/Empty` 六种类型区分。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
KBOpFetch
( Engine LibCtxU FoundObjU QualSIU )
FetchOutOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
FetchOutOrd UInt 101 Unlimited Login
```
