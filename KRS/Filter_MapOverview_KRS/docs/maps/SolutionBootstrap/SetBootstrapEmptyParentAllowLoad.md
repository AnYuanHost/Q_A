# SetBootstrapEmptyParentAllowLoad

***

映射 `SetBootstrapEmptyParentAllowLoad` 接受 `OrderedPairSet` 为定义域，`BootstrapEmptyParentDictionaries` 为值域，C++ 原型定义如下：

```C++
Map SetBootstrapEmptyParentAllowLoad(&OrderedPairSet, &BootstrapEmptyParentDictionaries, SetBootstrapEmptyParentAllowLoadFunction);
```

- **功能概述**：接收 `OrderedPairSet` 定义域元素，围绕 `SetBootstrapEmptyParentAllowLoad` 目标数据元素 执行「设置属性槽」核心原语任务，并将产出写回 `BootstrapEmptyParentDictionaries` 值域元素。
- **归属知识库**：Filter_KRS（筛选知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`OrderedPairSet`）作用输入元素**：
  二元有序对元素（2 槽 ElementOrder：<[0] 第一分量元素, [1] 第二分量元素>） —— 共读取 2 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素（作用于 `SetBootstrapEmptyParentAllowLoad` 目标数据元素）
- **值域（`BootstrapEmptyParentDictionaries`）产出输出元素**：
  `BootstrapEmptyParentDictionaries` 键值映射字典结构元素 —— 产出经「设置属性槽」处理后的 `SetBootstrapEmptyParentAllowLoad` 目标数据元素 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `SetBootstrapEmptyParentAllowLoadFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
SetBootstrapEmptyParentAllowLoad
( ArgFirst ArgSecond )
OutElem
Tractable
```
