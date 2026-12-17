# KBOpFindLibrary

***

映射 `KBOpFindLibrary` 接受 `ElementOrderSet` 为定义域，`NullElementSet` 为值域，C++ 原型定义如下：

```C++
Map KBOpFindLibrary(&ElementOrderSet, &NullElementSet, KBOpFindLibraryFunction);
```

- **功能概述**：面向脚本的知识库定位原语：按方案所属库（scope=0）或入口超索引解析已挂载语境号。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Engine（零轮询机引擎）；[1] Scope（UInt：`0` 表示当前方案归属库，非 0 为目标库入口 SI）
- **值域（`NullElementSet`）输出结构**：
  UInt（目标知识库在当前内核中的挂载语境编号 `CtxSI`，未找到返回 0）

## 映射特点与边界/所有权语义

彻底取代按文件夹字符串查库的脆弱做法，与 `KBOpFindObject`、`KBOpFetch` 组成三步脚本读库闭环。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
KBOpFindLibrary
( Engine ScopeU )
LibCtxU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
LibCtxU UInt 101 Unlimited Login
```
