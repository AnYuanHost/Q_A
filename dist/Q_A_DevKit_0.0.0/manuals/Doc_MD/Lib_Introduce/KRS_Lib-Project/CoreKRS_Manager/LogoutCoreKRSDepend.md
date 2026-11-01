# LogoutCoreKRSDepend

***

映射LogoutCoreKRSDepend接受序偶集合（OrderedPairSet）为定义域，超索引字典集合（CoreKRSDictionaries）为值域，定义为：

```C++
Map LogoutCoreKRSDepend(&OrderedPairSet, &CoreKRSDictionaries, LogoutCoreKRSDependFunction);
```

核心KRS依赖注销映射（LogoutCoreKRSDepend）从登记项的依赖序中移除一条依赖：定义域序偶第一位置为登记超索引、第二位置为待移除的依赖目标入口超索引元素，值域为超索引字典。先在字典中检索该超索引（未登记则抛异常），再在 [CoreKRSD_DependOrder](CoreKRSDictionaries_Struct.md) 依赖序中线性查找该入口：命中则释放该槽、把末尾项前移补位（若非末位）再弹出末尾保持序紧凑；未命中抛异常。

依赖序仅驻留内存。登记用 [LoginCoreKRSDepend](LoginCoreKRSDepend.md)，读取用 [ReadCoreKRSDictionariesDepend](ReadCoreKRSDictionariesDepend.md)。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= DependEntrySuperIndex; // 待移除的依赖入口超索引

LogoutCoreKRSDependFunction(ParaPair, Dictionaries);
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与待移除依赖入口，调用后该入口从依赖序中消失（序保持紧凑）。依赖序中不含该入口时抛异常，应先用 [ReadCoreKRSDictionariesDepend](ReadCoreKRSDictionariesDepend.md) 确认存在。

***