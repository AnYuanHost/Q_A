# KBPublishExportToRegistry

***

映射 `KBPublishExportToRegistry` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBPublishExportToRegistry(&UniversalSet, &UIntSet, KBPublishExportToRegistryFunction);
```

- **功能概述**：将目标知识库导出至远端同步源：在 GitHub 路由下自动调用 kb_github_publisher.py 稀疏推送 src/<KBId>/ 源码与远端名录至 main 分支，同时构建 <KBId>-v<semver>-r<rev>.krs.zip 上传为 GitHub Release 资产。
- **归属知识库**：KBPublish_KRS（发布知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：已完成锚点/版本戳登记的知识库 ID）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=远端源码推送与 Release 资产包发布成功，0=导出失败）

## 映射执行机制与所有权语义

无头子进程直调 + 稀疏 Git 检出 + 发布后自动重载本地 kb_catalog.json 回填下载链接与双重 SHA-256。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBPublishExportToRegistry
InElem
OutElem
Tractable
```
