# LoadWinDll

***

映射 `LoadWinDll` 接受 `WindowsAddress` 为定义域，`WinDllSet` 为值域，C++ 原型定义如下：

```C++
Map LoadWinDll(&WindowsAddress, &WinDllSet, LoadWinDllFunction);
```

- **功能概述**：接收 `WindowsAddress` 定义域元素，围绕 Windows 动态库句柄 执行「执行映射变换」核心原语任务，并将产出写回 `WinDllSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`WindowsAddress`）作用输入元素**：
  `WindowsAddress` 结构元素 —— 共读取 3 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素（作用于 Windows 动态库句柄）
- **值域（`WinDllSet`）产出输出元素**：
  `WinDll` 类型约束元素（隶属 `WinDllSet` 集合） —— 产出经「执行映射变换」处理后的 Windows 动态库句柄 结果元素

## 映射执行机制与所有权语义

C++ 实现位于 `KRS_Lib/h.cpp/CoreKRSLib_WinMapManager.cpp`（函数 `LoadWinDllFunction`），经内核映射检索器 `ESM_Lib_Manage` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
LoadWinDll
( Arg0 Arg1 Arg2 )
OutElem
Tractable
```
