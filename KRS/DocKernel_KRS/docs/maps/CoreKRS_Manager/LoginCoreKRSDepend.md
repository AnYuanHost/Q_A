# LoginCoreKRSDepend

***

映射LoginCoreKRSDepend接受序偶集合（OrderedPairSet）为定义域，超索引字典集合（CoreKRSDictionaries）为值域，定义为：

```C++
Map LoginCoreKRSDepend(&OrderedPairSet, &CoreKRSDictionaries, LoginCoreKRSDependFunction);
```

核心KRS依赖登记映射（LoginCoreKRSDepend）为登记项登记一条依赖：定义域序偶第一位置为登记超索引、第二位置为依赖目标知识库的入口超索引元素，值域为超索引字典。先在字典中检索该超索引（未登记则抛异常），命中则把依赖入口超索引的拷贝压入该项 [CoreKRSD_DependOrder](CoreKRSDictionaries_Struct.md) 依赖序末尾。依赖序为空时先构造空元素序；重复登记同一依赖入口时抛异常（不写入）。

依赖序仅驻留内存、不随字典序列化——持久化由上层在退出时把依赖序固化进依赖信息实例。注销用 [LogoutCoreKRSDepend](LogoutCoreKRSDepend.md)，读取用 [ReadCoreKRSDictionariesDepend](ReadCoreKRSDictionariesDepend.md)。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= DependEntrySuperIndex; // 依赖目标入口超索引

LoginCoreKRSDependFunction(ParaPair, Dictionaries);
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与依赖目标入口超索引，调用后依赖入口被拷贝压入该登记项的依赖序（Dictionaries 仍由调用方持有）。重复登记同一入口会抛异常，应先用 [ReadCoreKRSDictionariesDepend](ReadCoreKRSDictionariesDepend.md) 判断是否已存在。

***