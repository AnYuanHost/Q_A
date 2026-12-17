# KBEntryUnloadPluginDll

***

映射 `KBEntryUnloadPluginDll` 接受 `UniversalSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryUnloadPluginDll(&UniversalSet, &UIntSet, KBEntryUnloadPluginDllFunction);
```

- **功能概述**：从全局 UniversalMapSearcherElement 与 CoreKRSManager 中注销目标知识库注册的插件 UMS 映射检索表并卸载其关联模块引用。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：待卸载的目标知识库 ID）
- **值域（`UIntSet`）产出输出元素**：
  4B UInt 元素（1=注销并释放完成）

## 映射执行机制与所有权语义

确保卸载后 KRSPDZ_UMapSet 不再路由到已卸载插件的导出函数指针。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryUnloadPluginDll
InElem
OutElem
Tractable
```
