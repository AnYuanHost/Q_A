# CoreKRSReadBaseInformationElementTable

***

映射CoreKRSReadBaseInformationElementTable接受元素序集合（ElementOrderSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map CoreKRSReadBaseInformationElementTable(&ElementOrderSet, &NullElementSet, CoreKRSReadBaseInformationElementTableFunction);
```

知识库基础信息符号表读取映射（CoreKRSReadBaseInformationElementTable）经登记项基础信息槽读出该库的**动态链接库符号表实例超索引**。定义域为 4 位元素序：

| 位置 | 内容 |
| --- | --- |
| 0 | KRSOffset（本库意向性超索引基址，无符号元素，显式传入、不依赖 CMD 全局切换） |
| 1 | 超索引字典 |
| 2 | 登记超索引 |
| 3 | 总元素环境检索器（EES） |

执行流程：读登记项 [CoreKRSD_BaseInformation](CoreKRSDictionaries_Struct.md) 槽得基础信息实例超索引（空则抛异常）→ 在该库语境（登记项语境槽）中读基础信息实例对象 → 按其序偶 `质性=KRSOffset+CoreKRSElementTable` 定位槽位（未挂接抛异常）→ 读出质料（符号表实例超索引）**深拷贝**到值域。

该映射是"运行期按超索引在该知识库语境查询知识库基础信息"链路的入口：基础信息实例对象 = `{E_Belong_S → CoreKRSBaseInformation, CoreKRSElementTable → 符号表实例, CoreKRSMapTable → 映射符号表实例}`；取得的符号表实例再经 [CoreKRSLoadElementTable](CoreKRSLoadElementTable.md) 还原为 DllElementManager。

***

## 案例：

```C++
Element Domain;
GetUIntElement(UIntElement) = 4;
UIntNewElementOrderFunction(UIntElement, Domain);
GetEleOrder(Domain, 0) &= OffsetElement;            // KRSOffset 无符号元素
GetEleOrder(Domain, 1) |= Dictionaries;             // 超索引字典
GetEleOrder(Domain, 2) |= EntrySuperIndex;          // 登记超索引
GetEleOrder(Domain, 3) |= EES;                      // 总元素环境检索器

Element TableSI;
CoreKRSReadBaseInformationElementTableFunction(Domain, TableSI);
// TableSI 为符号表实例超索引（拥有，使用后释放）
ReleaseElementFunction(EmptyElement, TableSI);
ReleaseElementFunction(EmptyElement, Domain);
```

案例解释：定义域装入基址、字典、登记超索引与 EES，命中时 TableSI 持有符号表实例超索引。基础信息槽的装填见 [PutCoreKRSDictionariesBaseInformation](PutCoreKRSDictionariesBaseInformation.md)。

***