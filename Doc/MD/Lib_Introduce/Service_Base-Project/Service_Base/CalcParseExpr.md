# CalcParseExpr

***

映射 `CalcParseExpr` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map CalcParseExpr(&ElementOrderSet, &ElementOrderSet, CalcParseExprFunction);
```

- **功能概述**：解析四则运算表达式文本流（如 `"12 + 5"`），拆出左操作数、运算符与右操作数。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] ExprStream（Stream：用户输入的算术表达式字符串流）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（解析出的操作数与算符分量序，并同步种入计算语境槽）

## 映射特点与边界/所有权语义

自动处理首尾空白、负号与五种整数算符（`+ - * / %`），非法输入导向 `CalcIntEmpty` 报错分支。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
CalcParseExpr
( ExprS )
ParsedOrd
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
ParsedOrd UInt 101 Unlimited Login
```
