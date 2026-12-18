# FilterApplyAllowLoad

***

映射 `FilterApplyAllowLoad` 接受 `ElementOrderSet` 为定义域，`UIntSet` 为值域，C++ 原型定义如下：

```C++
Map FilterApplyAllowLoad(&ElementOrderSet, &UIntSet, FilterApplyAllowLoadFunction);
```

- **功能概述**：三段式多方案捕获后的筛选执行原语：按匹配判据在 BEPD 候选字典中唯一放行匹配方案的 AllowLoad 位。
- **归属知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **导出与引擎转发通道**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] EngineOrBSDM；[1] FilterRule/Key（筛选键或算符判据）
- **值域（`UIntSet`）输出结构**：
  UIntSet（本次被筛选放行置 `AllowLoad=true` 的候选条目数）

## 映射特点与边界/所有权语义

`Filter_KRS` 核心落地算子：落实「多方案休眠捕获 → 筛选服务按同构签名与分支判据唯一放行 → 构建替换」铁律。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
FilterApplyAllowLoad
( Engine FilterRuleS )
AllowedCntU
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
Engine SuperIndex 2 Unlimited Common
AllowedCntU UInt 101 Unlimited Login
```
