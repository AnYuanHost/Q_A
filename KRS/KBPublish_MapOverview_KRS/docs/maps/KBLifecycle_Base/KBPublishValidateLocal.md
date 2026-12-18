# KBPublishValidateLocal

***

映射 `KBPublishValidateLocal` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBPublishValidateLocal(&UniversalSet, &ElementOrderSet, KBPublishValidateLocalFunction);
```

- **功能概述**：核验 KRS/<KBId>/ 目录下 merged.txt（或散落字典）、《意向性对象手册.md》及声明的插件 DLL 是否齐备，拦截对静态种子库的误发布并计算规范清单 SHA-256。
- **归属知识库**：KBPublish_KRS（发布知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：待发布的新研或修订知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] validOk:UInt(1=合规可发布,0=缺失核心产物或属静态种子库)；[1] manifestSha256:Stream；[2] detectedLoadProfile:Stream

## 映射执行机制与所有权语义

自动识别 PureData / SolutionLib / PluginDll / FullFeatured 四类加载形态。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBPublishValidateLocal
( Arg0 Arg1 )
OutElem
Tractable
```
