# CategoryProbe

***

映射 `CategoryProbe` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map CategoryProbe(&ElementOrderSet, &ElementOrderSet, CategoryProbeFunction);
```

- **功能概述**：实时内省目标知识库的挂载语境、意向性对象规模、已归档方案数与自身范畴（CategoryInfo）存在状态。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] TargetEntryOrName（UInt 登记项 entry 如 65623 / 2，或 UTF-8 Stream 知识库中文名/目录名）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（7 槽：`[0] ok:UInt`、`[1] entry:UInt`、`[2] context:UInt`、`[3] objCount:UInt`、`[4] solCount:UInt`、`[5] hasCategory:UInt`、`[6] profileJson:Stream`）

## 映射特点与边界/所有权语义

范畴服务知识库（`CategoryService_KRS`）核心内省原语：持 `KRSWriteMutex` 只读扫描目标语境 `SubEES`，微秒级提取对象规模、`0x27` 归档方案与既有 `CategoryInfo` 摘要，不产生跨库伪依赖边。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CategoryProbe
( TargetEntry )
ProbeOrder
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ProbeOrder UInt 101 Unlimited Login
```
