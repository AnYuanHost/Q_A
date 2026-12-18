# SelectCoreKRSQualityContext

***

映射SelectCoreKRSQualityContext接受元素序集合（ElementOrderSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map SelectCoreKRSQualityContext(&ElementOrderSet, &NullElementSet, SelectCoreKRSQualityContextFunction);
```

核心KRS质性语境定位映射（SelectCoreKRSQualityContext）按三级顺序定位目标超索引所在的语境：**自身语境 → 系统内核知识库语境 → 自身登记项依赖链 DFS**。定义域为六元元素序：

| 序号 | 含义 |
| --- | --- |
| 0 | 超索引字典（Dictionaries） |
| 1 | 自身登记项入口超索引（可空元素——无登记项语境时仅查内核路径） |
| 2 | 自身语境超索引（可空元素） |
| 3 | 系统内核语境超索引（可空元素） |
| 4 | 目标超索引（待定位的质性/对象） |
| 5 | 元素环境检索器（EES） |

每一级用 `SelectSuperIndexSubEES` 做非异常探测（目标在该语境的子检索器中已注册才算命中）；第二级内核语境与自身语境相同时跳过；第三级沿自身登记项的依赖序 DFS（访问集防环）。命中时值域输出二元元素序 `{命中语境超索引, 命中登记项入口超索引}`——自身语境或内核语境命中时第二位置为空元素，依赖库命中时为该依赖登记项入口超索引；未命中值域保持空元素（不抛异常）。

该映射是交互式「新增意向性序偶」时质性三级查询的原语：命中外部依赖库语境时上层据此登记运行时依赖。值域为独立构造（调用方以释放类映射归还）。

***

## 案例：

```C++
Element UIntElement;
NewUIntElementFunction(EmptyElement, UIntElement);

Element Domain;
GetUIntElement(UIntElement) = 6;
UIntNewElementOrderFunction(UIntElement, Domain);
GetEleOrder(Domain, 0) |= Dictionaries;          // 超索引字典
GetEleOrder(Domain, 1) |= SelfEntrySuperIndex;    // 自身登记项入口（可空）
GetEleOrder(Domain, 2) |= SelfContextSuperIndex;  // 自身语境（可空）
GetEleOrder(Domain, 3) |= CoreContextSuperIndex;  // 内核语境（可空）
GetEleOrder(Domain, 4) |= TargetSuperIndex;       // 目标超索引
GetEleOrder(Domain, 5) |= EES;                    // 元素环境检索器

Element Result;
SelectCoreKRSQualityContextFunction(Domain, Result);
if (!NullElementSetTest(Result, NullElementSet)) {
	Element& HitContext = GetEleOrder(Result, 0);
	Element& HitEntry = GetEleOrder(Result, 1);    // 自身/内核命中为空
	// 使用命中语境与登记项
}
ReleaseElementFunction(EmptyElement, Domain);
ReleaseElementFunction(EmptyElement, Result);
```

案例解释：定义域装入字典、自身入口、自身语境、内核语境、目标超索引与 EES，调用后 Result 为 `{命中语境, 命中登记项}` 二元序（未命中为空）。命中的登记项非空即代表目标由依赖库提供，可据此登记依赖。

***