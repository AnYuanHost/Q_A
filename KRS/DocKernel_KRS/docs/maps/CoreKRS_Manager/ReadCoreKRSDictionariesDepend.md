# ReadCoreKRSDictionariesDepend

***

映射ReadCoreKRSDictionariesDepend接受序偶集合（OrderedPairSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map ReadCoreKRSDictionariesDepend(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesDependFunction);
```

超索引字典依赖序读取映射（ReadCoreKRSDictionariesDepend）读取登记项的依赖序槽：定义域序偶第一位置为登记超索引、第二位置为超索引字典。先在字典中检索该超索引（未登记则值域保持空元素、返回不抛异常），命中则把该项 [CoreKRSD_DependOrder](CoreKRSDictionaries_Struct.md) 槽以**共享视图**（`|=`）挂到值域。

依赖序是该知识库声明依赖的其他知识库入口超索引序（元素序，每槽一个入口超索引拷贝），仅驻留内存、不随字典序列化。值域为字典内部槽位的视图——使用完毕须以 ZeroElementFunction 解除，不得释放。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= Dictionaries;          // 超索引字典

Element DependOrder;
ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);
if (!NullElementSetTest(DependOrder, NullElementSet)) {
	unsigned int DepCount = GetEleOrderSize(DependOrder);
	// 遍历 GetEleOrder(DependOrder, i) 得到各依赖入口超索引视图
	ZeroElementFunction(EmptyElement, DependOrder);
}
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与字典，命中时 DependOrder 挂到该登记项的依赖序槽视图上。依赖的登记与注销见 [LoginCoreKRSDepend](LoginCoreKRSDepend.md) 与 [LogoutCoreKRSDepend](LogoutCoreKRSDepend.md)。

***