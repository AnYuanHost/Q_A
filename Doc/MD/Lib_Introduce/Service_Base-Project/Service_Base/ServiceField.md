# ServiceField

***

映射 `ServiceField` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceField(&ElementOrderSet, &NullElementSet, ServiceFieldFunction);
```

- **功能概述**：从请求类型包中按保留名（`seq`/`op`/`params`）或参数名提取对应内容元素。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ReqPkg（请求类型包）；[1] FieldName（Stream：字段名流）
- **值域（`NullElementSet`）输出结构**：
  命中字段的解包内容元素（未命中返回空元素）

## 映射特点与边界/所有权语义

统一屏蔽顶层帧头与 `params` 序偶表差异，脚本单节点即可提取任意请求实参。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceField
( SvcPackage FieldNameS )
FieldVal
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
FieldVal UInt 101 Unlimited Login
```
