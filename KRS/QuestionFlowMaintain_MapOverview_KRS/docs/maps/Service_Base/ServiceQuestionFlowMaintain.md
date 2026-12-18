# ServiceQuestionFlowMaintain

***

映射 `ServiceQuestionFlowMaintain` 接受 `NullElementSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map ServiceQuestionFlowMaintain(&NullElementSet, &ElementOrderSet, ServiceQuestionFlowMaintainFunction);
```

- **功能概述**：在单语句原子窗口内悬停后推与自举构建、压实（Defragment）问答流图以回收已完成惰性节点并恢复闸门。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`NullElementSet`）槽位结构**：
  空定义域 `{}` 或 `[0] Engine`（缺省自动定位当前驻留引擎）
- **值域（`ElementOrderSet`）输出结构**：
  ElementOrderSet（5 槽 UInt 序：`[0] did, [1] endBefore, [2] endAfter, [3] reclaimed, [4] lazy`）

## 映射特点与边界/所有权语义

`QuestionFlowMaintain_KRS` 的落地核心算子：压实期间节点物理地址会迁移，因此必须由同一原语成对启闭 `gPDZPushBackSuspend` 与 `gBootstrapBuildBlock` 两道原子闸门，杜绝跨节点门闩死锁。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
ServiceQuestionFlowMaintain
( )
MaintainRep
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
MaintainRep UInt 101 Unlimited Login
```
