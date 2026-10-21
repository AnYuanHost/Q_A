# GetCoreKRSDictionariesContext

***

映射GetCoreKRSDictionariesContext接受序偶集合（OrderedPairSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map GetCoreKRSDictionariesContext(&OrderedPairSet, &NullElementSet, GetCoreKRSDictionariesContextFunction);
```

超索引字典语境取出映射（GetCoreKRSDictionariesContext）取出登记项的语境超索引槽：定义域序偶第一位置为登记超索引、第二位置为超索引字典。先在字典中检索该超索引（未登记则值域保持空元素、返回不抛异常），命中则以 `&=` 把 [CoreKRSD_Context](CoreKRSDictionaries_Struct.md) 槽**移出**——槽复位为空位，语境元素所有权转交值域（值域须以释放类映射归还）。

与 [ReadCoreKRSDictionariesContext](ReadCoreKRSDictionariesContext.md) 的区别：Read 返回视图不改动槽，Get 移出并清空槽。语境槽仅驻留内存、不随字典序列化。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= Dictionaries;          // 超索引字典

Element Context;
GetCoreKRSDictionariesContextFunction(ParaPair, Context);
if (!NullElementSetTest(Context, NullElementSet)) {
	// Context 为移出的语境元素，由调用方持有
	ReleaseElementFunction(EmptyElement, Context);
}
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与字典，命中时语境元素被移出到 Context（槽复位空）。移出后该登记项失去语境绑定，须经 [PutCoreKRSDictionariesContext](PutCoreKRSDictionariesContext.md) 重新装入。

***