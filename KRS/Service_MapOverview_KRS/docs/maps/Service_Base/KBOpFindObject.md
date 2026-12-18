# KBOpFindObject

***

映射 `KBOpFindObject` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map KBOpFindObject(&ElementOrderSet, &NullElementSet, KBOpFindObjectFunction);
```

- **功能概述**：在指定知识库语境内按对象名称（ShowStream 或 stable-id）定位意向性对象超索引。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine；[1] CtxSI（UInt：`KBOpFindLibrary` 返回的语境号）；[2] ObjectName（Stream：目标对象名流）
- **值域（`NullElementSet`）输出结构**：
  UInt（命中对象的超索引数值，未命中返回 0）

## 映射特点与边界/所有权语义

支持 UTF-8/GBK 显示名与 `786463` 稳定标识符匹配，让脚本按语义名而非硬编码数字引用样本对象。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
KBOpFindObject
( Engine LibCtxU ObjNameS )
FoundObjU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
FoundObjU UInt 101 Unlimited Login
```
