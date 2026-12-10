# WorkshopObjectPut

***

映射 `WorkshopObjectPut` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopObjectPut(&ElementOrderSet, &BoolSet, WorkshopObjectPutFunction);
```

- **功能概述**：向目标语境中的意向性对象批量写入或更新 `<质性SI, 质料>` 序偶槽。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] CtxSI（SuperIndex：语境 SI）；[1] ObjSI（SuperIndex：目标对象 SI）；[2] Pairs（Order：形如 `{QualitySI, Material}` 的序偶序列）；[3] EES（总环境检索器）
- **值域（`BoolSet`）输出结构**：
  BoolSet（全部序偶成功写入对象并回写语境返回 true，否则返回 false）

## 映射特点与边界/所有权语义

遵守单质性覆盖语义：若对象已有同质性槽则原地 Put 更新质料，若无则 AddIntentionalityObject 扩槽后写入，深拷贝质料缓冲避免悬空。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopObjectPut
( CtxSI ObjSI PairList EES )
PutOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
CtxSI SuperIndex 655360 Unlimited Common
ObjSI SuperIndex 655400 Unlimited Common
PairList String PairListSlot Unlimited Common
EES SuperIndex 1 Unlimited Common
PutOk Bool 0 Unlimited Login
```
