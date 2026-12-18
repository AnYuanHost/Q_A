# GetUIntFromESMLib

***

映射 `GetUIntFromESMLib` 接受 `StreamSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map GetUIntFromESMLib(&StreamSet, &UIntSet, GetUIntFromESMLibFunction);
```

- **功能概述**：接收 `StreamSet` 定义域元素，围绕 无符号整数（UInt） 执行「移出提取」核心原语任务，并将产出写回 `UIntSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`StreamSet`）作用输入元素**：
  连续字节流/UTF-8字符串元素（char[Size]，脚本与服务层通常含末尾 '\0'） —— 承载待执行「移出提取」操作的 无符号整数（UInt） 输入载荷
- **值域（`UIntSet`）产出输出元素**：
  4 字节 UInt 元素（返回 无符号整数（UInt） 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetUIntFromESMLib
InElem
OutElem
Tractable
```
