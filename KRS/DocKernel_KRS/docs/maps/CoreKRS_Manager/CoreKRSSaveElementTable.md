# CoreKRSSaveElementTable

***

映射CoreKRSSaveElementTable接受元素序集合（ElementOrderSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map CoreKRSSaveElementTable(&ElementOrderSet, &NullElementSet, CoreKRSSaveElementTableFunction);
```

动态链接库符号表写回映射（CoreKRSSaveElementTable）把 DllElementManager 符号清单写回符号表实例对象的 CannedData 槽并落回语境。定义域为 6 位元素序：

| 位置 | 内容 |
| --- | --- |
| 0 | KRSOffset（本库意向性超索引基址，无符号元素） |
| 1 | 超索引字典 |
| 2 | 登记超索引 |
| 3 | 总元素环境检索器（EES） |
| 4 | 符号表实例超索引 |
| 5 | DllElementManager |

执行流程：DllElementManager 经 [DllElementManagerToData](../CoreKRSLib_MapManager/DllElementManagerToData.md) 序列化为符号清单流（`{符号名, 类型码}`，解析地址不落盘）→ 在该库语境读符号表实例对象并**深拷贝**为独立副本（视图变异会破坏 SubEES 共享存储）→ 定位/追加 `质性=KRSOffset+CannedData` 序偶 → 释放旧质料后以 `&=` 转交新流 → 经 PutElementEnvironmentSearcher 写回语境。

***

## 案例：

```C++
Element Domain;
GetUIntElement(UIntElement) = 6;
UIntNewElementOrderFunction(UIntElement, Domain);
GetEleOrder(Domain, 0) &= OffsetElement;            // KRSOffset
GetEleOrder(Domain, 1) |= Dictionaries;             // 超索引字典
GetEleOrder(Domain, 2) |= EntrySuperIndex;          // 登记超索引
GetEleOrder(Domain, 3) |= EES;                      // 总元素环境检索器
GetEleOrder(Domain, 4) |= TableSI;                  // 符号表实例超索引
GetEleOrder(Domain, 5) |= DEM;                      // DllElementManager（只读）

CoreKRSSaveElementTableFunction(Domain, EmptyElement);
ReleaseElementFunction(EmptyElement, Domain);
```

案例解释：定义域装入基址、字典、登记超索引、EES、符号表实例超索引与 DllElementManager，清单写回符号表实例对象。装载路径见 [CoreKRSLoadElementTable](CoreKRSLoadElementTable.md)。

***