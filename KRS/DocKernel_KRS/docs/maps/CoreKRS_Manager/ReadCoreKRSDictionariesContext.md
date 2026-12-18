# ReadCoreKRSDictionariesContext

***

映射ReadCoreKRSDictionariesContext接受序偶集合（OrderedPairSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map ReadCoreKRSDictionariesContext(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesContextFunction);
```

超索引字典语境读取映射（ReadCoreKRSDictionariesContext）读取登记项的语境超索引槽：定义域序偶第一位置为登记超索引、第二位置为超索引字典。先在字典中检索该超索引（未登记则值域保持空元素、返回不抛异常），命中则把该项 [CoreKRSD_Context](CoreKRSDictionaries_Struct.md) 槽以**共享视图**（`|=`）挂到值域。

语境超索引记录该知识库装载时被总元素环境检索器分配的子检索器超索引，仅驻留内存、不随字典序列化。值域为字典内部槽位的视图——使用完毕须以 ZeroElementFunction 解除，不得释放。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= Dictionaries;          // 超索引字典

Element Context;
ReadCoreKRSDictionariesContextFunction(ParaPair, Context);
if (!NullElementSetTest(Context, NullElementSet)) {
	// Context 为该知识库语境超索引的视图
	ZeroElementFunction(EmptyElement, Context);
}
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与字典，命中时 Context 挂到该登记项的语境槽视图上。语境槽的装入与取出见 [PutCoreKRSDictionariesContext](PutCoreKRSDictionariesContext.md) 与 [GetCoreKRSDictionariesContext](GetCoreKRSDictionariesContext.md)。

***