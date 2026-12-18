# MapOverviewDebugSim

***

映射 `MapOverviewDebugSim` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map MapOverviewDebugSim(&UniversalSet, &UniversalSet, MapOverviewDebugSimFunction);
```

- **功能概述**：在沙盒调试引擎中替代 MapOverviewResolveStep / MapOverviewAuditStep 等启发性子任务执行确定性模拟，用于检验父方案拆分子任务的拓扑与参数传递正确性。
- **归属知识库**：SandboxDebug_KRS（沙盒调试知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  任意子任务输入元素或 ElementOrder（由 MapOverview_Debug_KRS 中的 *_DbgReplace 替换方案传入）
- **值域（`UniversalSet`）产出输出元素**：
  确定性模拟输出元素（按 sandbox.dbg.case 注入的 stubs 配置写回返回值并追加 simTrace 轨迹）

## 映射执行机制与所有权语义

委托宿主同模块 SvcDebugSimExecute('MapOverview_Debug_KRS', D, R) 执行，严禁在正式生产流图中激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
MapOverviewDebugSim
InElem
OutElem
Tractable
```
