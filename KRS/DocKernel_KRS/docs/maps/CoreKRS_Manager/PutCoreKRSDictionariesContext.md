# PutCoreKRSDictionariesContext

***

映射PutCoreKRSDictionariesContext接受序偶集合（OrderedPairSet）为定义域，超索引字典集合（CoreKRSDictionaries）为值域，定义为：

```C++
Map PutCoreKRSDictionariesContext(&OrderedPairSet, &CoreKRSDictionaries, PutCoreKRSDictionariesContextFunction);
```

超索引字典语境装入映射（PutCoreKRSDictionariesContext）把语境超索引装入登记项：定义域序偶第一位置为登记超索引、第二位置为待装入的语境超索引元素，值域为超索引字典。先在字典中检索该超索引（未登记则抛异常），命中则以 `&=` 把定义域语境元素**转交**进 [CoreKRSD_Context](CoreKRSDictionaries_Struct.md) 槽（语境元素被清空接管）。

语境槽仅驻留内存、不随字典序列化。读回用 [ReadCoreKRSDictionariesContext](ReadCoreKRSDictionariesContext.md)，移出用 [GetCoreKRSDictionariesContext](GetCoreKRSDictionariesContext.md)。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) &= ContextElement;        // 待装入的语境超索引（& 移交）

PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
// ContextElement 已清空，语境槽持有原语境元素
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域第二位置用 `&=` 装入语境元素（而非 `|=`），调用后语境元素所有权转交字典语境槽。此后该知识库的语境即可被依赖查询沿字典读取。

***