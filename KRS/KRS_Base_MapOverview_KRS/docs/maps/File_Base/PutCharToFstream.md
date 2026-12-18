# PutCharToFstream

***

映射 `PutCharToFstream` 接受 `CharSet` 为定义域，`FstreamSet` 为值域，C++ 原型定义如下：

```C++
Map PutCharToFstream(&CharSet, &FstreamSet, PutCharToFstreamFunction);
```

- **功能概述**：接收 `CharSet` 定义域元素，围绕 文件流（Fstream） 执行「写入存放」核心原语任务，并将产出写回 `FstreamSet` 值域元素。
- **归属知识库**：KRS_Base（系统内核知识库）
- **登记映射检索器**：`ESM_Lib_Manage`

***

## 定义域与值域元素契约

- **定义域（`CharSet`）作用输入元素**：
  1 字节单字符元素（char，Size=1） —— 承载待执行「写入存放」操作的 文件流（Fstream） 输入载荷
- **值域（`FstreamSet`）产出输出元素**：
  文件流句柄元素（std::fstream 对象驻留 KeySpace，用于磁盘持久化读写） —— 产出经「写入存放」处理后的 文件流（Fstream） 结果元素

## 映射执行机制与所有权语义

向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。

***

## 案例（`.lan` 问答流图节点模板）

```lan
PutCharToFstream
InElem
OutElem
Tractable
```
