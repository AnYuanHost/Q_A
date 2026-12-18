# MapOverviewAudit

***

映射 `MapOverviewAudit` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map MapOverviewAudit(&UniversalSet, &ElementOrderSet, MapOverviewAuditFunction);
```

- **功能概述**：对运行期四大内核映射检索器中的全部在册映射逐一核验其专属概述库意向性三元组与 Doc/MD 物理手册文件是否存在，确保零遗漏、零手册断链。
- **归属知识库**：MapOverview_KRS（映射概述知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] ScopeStream（UTF-8 字符串流：审计范围 'all' 或特定检索器名）
- **值域（`ElementOrderSet`）产出输出元素**：
  4 槽 ElementOrder：[0] ok:UInt(1=100%全覆盖且零断链, 0=存在缺失)；[1] totalRegistered:UInt；[2] coveredCount:UInt；[3] reportJson:Stream（分检索器统计与缺失清单 JSON）

## 映射执行机制与所有权语义

强制重扫磁盘与内存最新状态，同时校验 TaskSummary 非空与物理 Markdown 文件可访问性。

***

## 案例（`.lan` 问答流图节点模板）

```lan
MapOverviewAudit
InElem
OutElem
Tractable
```
