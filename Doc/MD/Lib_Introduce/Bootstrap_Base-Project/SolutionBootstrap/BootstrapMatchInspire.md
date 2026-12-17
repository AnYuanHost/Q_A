# BootstrapMatchInspire

***

映射 `BootstrapMatchInspire` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map BootstrapMatchInspire(&ElementOrderSet, &ElementOrderSet, BootstrapMatchInspireFunction);
```

- **功能概述**：拿捕获到的启发性问题键与实参结构去自举字典（BSDM 的 BEPD 空父页与 SMIMD 复杂匹配页）中检索可解答该问题的候选解决方案。
- **归属知识库**：Bootstrap_KRS（自举构建知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  ElementOrder：{捕获问题项, BSDM 自举解决方案字典管理元素, EES 语境检索器}
- **值域（`ElementOrderSet`）产出输出元素**：
  SMRP 匹配结果包元素（含命中的解释管理器 SLM、候选分支页及父实参到子形式参数的绑定映射）

## 映射执行机制与所有权语义

对登记了 0x28102 专属分支筛选方案的多候选问题自动激活两阶段筛选门控，待 FilterApplyAllowLoad 放行后再命中唯一候选。

***

## 案例（`.lan` 问答流图节点模板）

```lan
BootstrapMatchInspire
( Arg0 Arg1 )
OutElem
Tractable
```
