# CategoryBoundaryCheck

***

映射 `CategoryBoundaryCheck` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map CategoryBoundaryCheck(&ElementOrderSet, &ElementOrderSet, CategoryBoundaryCheckFunction);
```

- **功能概述**：依据目标知识库及其受依赖库的 CategoryInfo 与 ConnInfo，裁决请求符号属于范畴内受理、越界委派或越界拒绝。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TargetEntryOrName（UInt 或 Stream）；[1] QuerySymbol（Stream：待判定映射名、方案任务键或概念主题前缀）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（4 槽：`[0] verdict:UInt(1=InScope, 2=Delegated, 0=OutOfScope)`、`[1] ownerEntry:UInt`、`[2] delegateEntry:UInt`、`[3] reason:Stream`）

## 映射特点与边界/所有权语义

范畴服务界限裁决原语：先检索目标库自身 `CategoryProvidedServices`（导出映射/归档方案/受理任务键/概念主题），未命中则沿 `CategoryBoundaryPolicy.delegatedTo` 与 `ConnInfo` 依赖边检索下游协同库，实现跨知识库精确职责边界裁决。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CategoryBoundaryCheck
( TargetEntry QuerySymbol )
CheckOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
CheckOrder UInt 101 Unlimited Login
```
