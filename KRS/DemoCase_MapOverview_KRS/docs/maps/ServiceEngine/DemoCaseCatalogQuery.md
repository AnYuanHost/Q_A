# DemoCaseCatalogQuery

***

映射 `DemoCaseCatalogQuery` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map DemoCaseCatalogQuery(&UniversalSet, &ElementOrderSet, DemoCaseCatalogQueryFunction);
```

- **功能概述**：扫描 KRS 目录下全部绑定的 <Domain>_Demo_KRS 及其 solutions 子目录，返回已挂载演示案例知识库数量与可执行演示解决方案总数。
- **归属知识库**：DemoCase_KRS（演示案例知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] DomainFilter:Stream（可选演示案例库过滤前缀，'ALL' 或空串表示扫描全平台 *_Demo_KRS）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] demoKBCount:UInt；[2] demoSolutionCount:UInt

## 映射执行机制与所有权语义

供 DemoCase_KRS 自举检视解决方案（DemoCaseCatalogInspect / DemoCaseVerifyRun）在内核流图内执行自省核查。

***

## 案例（`.lan` 问答流图节点模板）

```lan
DemoCaseCatalogQuery
InElem
OutElem
Tractable
```
