# KBEntryLoadPluginDll

***

映射 `KBEntryLoadPluginDll` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBEntryLoadPluginDll(&UniversalSet, &ElementOrderSet, KBEntryLoadPluginDllFunction);
```

- **功能概述**：加载目标知识库绑定的 Windows 插件 DLL（如 ZeroPollingRun_Base.dll），按基础信息 CoreKRSMapTable 解析导出 Map 符号并注册入全局 UniversalMapSearcherElement。
- **归属知识库**：KBEntry_KRS（条目维护知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] KBId（UTF-8 字符串流：带 C++ 插件 DLL 的目标知识库 ID，无 DLL 库幂等返回成功）
- **值域（`ElementOrderSet`）产出输出元素**：
  2 槽 ElementOrder：[0] ok:UInt(0/1)；[1] bridgedSymbolCount:UInt（成功桥接入 UMS 的导出映射数）

## 映射执行机制与所有权语义

委托 CoreKRSBridgeKRSMaps 完成 LoadLibrary + GetProcAddress + LoginUniversalMapSearcherOrder；对纯数据/纯脚本库无副作用直通。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBEntryLoadPluginDll
( Arg0 Arg1 )
OutElem
Tractable
```
