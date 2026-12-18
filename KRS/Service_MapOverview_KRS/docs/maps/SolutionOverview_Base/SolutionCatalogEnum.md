# SolutionCatalogEnum

***

映射 `SolutionCatalogEnum` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map SolutionCatalogEnum(&UniversalSet, &ElementOrderSet, SolutionCatalogEnumFunction);
```

- **功能概述**：扫描全平台解决方案脚本目录与分支筛选注册表（branch_filters.txt / 0x28102），枚举全部解决方案的角色分类（源头生产/子图替换/分支筛选/调试替换/检验案例）及所登记的四大字典通道。
- **归属知识库**：Service_KRS（服务知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] FilterRole（可选角色或通道过滤字符串流，如 'all' / 'Source' / 'Replace' / 'BranchFilter' / 'DbgReplace' / 'Case'）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] totalCount:UInt；[2] catalogJson:Stream（含每个方案 stem、role、lanPath、piPath 与登记通道列表）

## 映射执行机制与所有权语义

对 KRS_Solution、cases、examples 及各知识库 solutions 子目录执行大小写不敏感去重与前置图非空检测。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SolutionCatalogEnum
InElem
OutElem
Tractable
```
