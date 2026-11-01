# ReadCoreKRSDependObject

***

映射ReadCoreKRSDependObject接受元素序集合（ElementOrderSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map ReadCoreKRSDependObject(&ElementOrderSet, &NullElementSet, ReadCoreKRSDependObjectFunction);
```

依赖级联对象读取映射（ReadCoreKRSDependObject）沿依赖图定向读取目标意向性对象：定义域为四元元素序 `{超索引字典, 自身入口超索引, 目标超索引, 元素环境检索器}`。内部以自身入口为根做 DFS——先在其语境槽对应子检索器中探测目标超索引是否注册（`SelectSuperIndexSubEES` 非异常探测，避免在无关语境触发异常），命中才经 `ReadElementEnvironmentSearcher` 读对象；未命中则沿该入口的依赖序递归到各依赖知识库。访问集（元素序，槽=已访问入口超索引拷贝）防止依赖环。

命中时目标对象以**共享视图**（`|=`）挂到值域；遍历完整个依赖图仍未命中则抛异常（值域保持空元素）。值域为语境内对象视图——使用完毕须以 ZeroElementFunction 解除，不得释放。

***

## 案例：

```C++
Element UIntElement;
NewUIntElementFunction(EmptyElement, UIntElement);

Element ParaOrder;
GetUIntElement(UIntElement) = 4;
UIntNewElementOrderFunction(UIntElement, ParaOrder);
GetEleOrder(ParaOrder, 0) |= Dictionaries;        // 超索引字典
GetEleOrder(ParaOrder, 1) |= EntrySuperIndex;      // 自身入口超索引
GetEleOrder(ParaOrder, 2) |= TargetSuperIndex;     // 目标超索引
GetEleOrder(ParaOrder, 3) |= EES;                  // 元素环境检索器

Element Object;
ReadCoreKRSDependObjectFunction(ParaOrder, Object);
// Object 为目标对象视图
ZeroElementFunction(EmptyElement, Object);
ReleaseElementFunction(EmptyElement, ParaOrder);
```

案例解释：定义域四元序描述「从哪个知识库出发、读哪个目标」。定位顺序为自身语境 → 依赖链深度优先；命中后 Object 是目标对象视图，用完清零。语境选择规则决定跨库引用定向到提供方语境，跨库查询与依赖持久化均建立在此之上。

***