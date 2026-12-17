# ServiceFormSubmit

***

映射 `ServiceFormSubmit` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceFormSubmit(&ElementOrderSet, &NullElementSet, ServiceFormSubmitFunction);
```

- **功能概述**：向服务交换目录投递交互式表单定义并等待前端用户提交填写结果（支持多字段字典回执）。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Title/FormId（Stream）；[1..N] 字段规格描述流
- **值域（`NullElementSet`）输出结构**：
  Stream 或结构化回执流（用户提交的字段文本值）

## 映射特点与边界/所有权语义

打通 `.lan` 解决方案（如计算器/三段论视图）与 Web 前端 `form-modal.js` 的人机交互通道。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceFormSubmit
( FormTitleS FieldSpecS )
UserInputS
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
UserInputS UInt 101 Unlimited Login
```
