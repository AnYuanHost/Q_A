# KBPublishAllocOrBumpAnchor

***

映射 `KBPublishAllocOrBumpAnchor` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBPublishAllocOrBumpAnchor(&UniversalSet, &ElementOrderSet, KBPublishAllocOrBumpAnchorFunction);
```

- **功能概述**：若为首次发布的新知识库，从 merged.txt 自动探测私域段偏移与 0x27 归档方案、读取 kb_meta.json 并分配全局唯一 AnchorUid（rev=1）；若为既有库内容变更则将线性版本戳 rev 递增 +1。
- **归属知识库**：KBPublish_KRS（发布知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  2 槽 ElementOrder：[0] TargetKBId:Stream；[1] SemverHint:Stream（语义版本号如 '1.0.0' 或 '1.1.0'）
- **值域（`ElementOrderSet`）产出输出元素**：
  4 槽 ElementOrder：[0] ok:UInt(0/1)；[1] anchorUid:UInt；[2] isiOffset:UInt；[3] newRev:UInt

## 映射执行机制与所有权语义

支持 Bijective-256 TLV 二进制扫描自动识别私域基址与方案归档质性，无需手工填写底层偏移。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBPublishAllocOrBumpAnchor
( Arg0 Arg1 )
OutElem
Tractable
```
