# GetCharFromFstream

***

映射 `GetCharFromFstream` 接受 `FstreamSet` 为定义域，`CharSet` 为值域，C++ 原型定义如下：

```C++
Map GetCharFromFstream(&FstreamSet, &CharSet, GetCharFromFstreamFunction);
```

- **功能概述**：接收 `FstreamSet` 定义域元素，围绕 文件流（Fstream） 执行「移出提取」核心原语任务，并将产出写回 `CharSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`FstreamSet`）作用输入元素**：
  文件流句柄元素（std::fstream 对象驻留 KeySpace，用于磁盘持久化读写） —— 承载待执行「移出提取」操作的 文件流（Fstream） 输入载荷
- **值域（`CharSet`）产出输出元素**：
  1 字节单字符元素（char，Size=1） —— 产出经「移出提取」处理后的 文件流（Fstream） 结果元素

## 映射执行机制与所有权语义

采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。

***

## 案例（`.lan` 问答流图节点模板）

```lan
GetCharFromFstream
InElem
OutElem
Tractable
```
