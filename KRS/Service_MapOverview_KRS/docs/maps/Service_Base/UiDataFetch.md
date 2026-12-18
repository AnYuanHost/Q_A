# UiDataFetch

***

映射 `UiDataFetch` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map UiDataFetch(&ElementOrderSet, &ElementOrderSet, UiDataFetchFunction);
```

- **功能概述**：面向界面脚本的零反射取数原语：调用内核列表/对象查询并将结果摊平为制表符分隔（DSV）文本流。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] EnvOrEngineRef；[1] OpSel（UInt 或 `"kbase.list"`/`"kbase.objects"` 字符串流）；[2] CtxSel（UInt）；[3] Limit（UInt：最大行数）
- **值域（`ElementOrderSet`）输出结构**：
  Stream（首行表头、`\t` 分列、`\n` 分行的 UTF-8 DSV 文本流，可直接喂给 `UiFrameFromTable` 或 `ImGuiText`）

## 映射特点与边界/所有权语义

现已以 `extern "C"` 未修饰名正式导出：支持字符串字面量传 `OpSel`，避免 `.pi` 同值 `UInt 0` 槽位共享冲撞。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
UiDataFetch
( Engine OpNameS CtxU LimitU )
DsvOutS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
DsvOutS UInt 101 Unlimited Login
```
