# BootstrapInspireWindDown

***

映射 `BootstrapInspireWindDown` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapInspireWindDown(&ElementOrderSet, &BoolSet, BootstrapInspireWindDownFunction);
```

- **功能概述**：接收 `ElementOrderSet` 定义域元素，围绕 自举流水线 `InspireWindDown` 结构 执行「执行映射变换」核心原语任务，并将产出写回 `BoolSet` 值域元素。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  定长/变长元素序列（N 槽 ElementOrder：连续存放 N 个子 Element 结构体，Size = N * 16B） —— 共读取 8 个槽位：[0] 第 0 槽输入子元素；[1] 第 1 槽输入子元素；[2] 第 2 槽输入子元素；[3] 第 3 槽输入子元素；[4] 第 4 槽输入子元素；[5] 第 5 槽输入子元素；[6] 第 6 槽输入子元素；[7] 第 7 槽输入子元素（作用于 自举流水线 `InspireWindDown` 结构）
- **值域（`BoolSet`）产出输出元素**：
  1 字节 Bool 元素（true=成功完成/满足 自举流水线 `InspireWindDown` 结构 判定条件，false=未命中或不满足）

## 映射执行机制与所有权语义

C++ 实现位于 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`（函数 `BootstrapInspireWindDownFunction`），经内核映射检索器 `KRSPDZ_PMapSet` 解析激活。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapInspireWindDown
( Arg0 Arg1 Arg2 Arg3 Arg4 Arg5 Arg6 Arg7 )
OutElem
Tractable
```
