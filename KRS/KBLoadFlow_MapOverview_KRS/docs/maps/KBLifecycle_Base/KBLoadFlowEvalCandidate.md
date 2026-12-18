# KBLoadFlowEvalCandidate

***

映射 `KBLoadFlowEvalCandidate` 接受 `UniversalSet` 为定义域，`UniversalSet` 为值域，C++ 原型定义如下：

```C++
Map KBLoadFlowEvalCandidate(&UniversalSet, &UniversalSet, KBLoadFlowEvalCandidateFunction);
```

- **功能概述**：供加载流程专属分支筛选方案（KBLoadSingleFilter）调用：检测目标知识库是否已挂载、是否尚未本地化需远端拉取，或应走哪一条具体形态装载流水线。
- **归属知识库**：KBLoadFlow_KRS（加载流程知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：待加载的目标知识库 ID）
- **值域（`UniversalSet`）产出输出元素**：
  UTF-8 字符串流分支标签（'AlreadyMounted' | 'NeedRemoteSync' | 'LocalPureData' | 'LocalPluginDll' | 'LocalSolutionLib' | 'LocalFullFeatured' | 'NotFound'）

## 映射执行机制与所有权语义

实时同步磁盘 merged.txt 存在性与运行期语境探测，输出与 branch_filters.txt 候选判据严格对齐的分支标签流。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBLoadFlowEvalCandidate
( Arg0 Arg1 )
OutElem
Tractable
```
