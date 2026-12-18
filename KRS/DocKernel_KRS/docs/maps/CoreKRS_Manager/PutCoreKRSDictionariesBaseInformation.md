# PutCoreKRSDictionariesBaseInformation

***

映射PutCoreKRSDictionariesBaseInformation接受序偶集合（OrderedPairSet）为定义域，超索引字典集合（CoreKRSDictionaries）为值域，定义为：

```C++
Map PutCoreKRSDictionariesBaseInformation(&OrderedPairSet, &CoreKRSDictionaries, PutCoreKRSDictionariesBaseInformationFunction);
```

超索引字典基础信息置入映射（PutCoreKRSDictionariesBaseInformation）把基础信息超索引**转交**进登记项的基础信息槽：定义域序偶第一位置为登记超索引、第二位置为基础信息超索引，值域为字典。命中时 `GetEleOrder(槽位, CoreKRSD_BaseInformation) &= Domain[1]`（转交所有权，与 [PutCoreKRSDictionariesContext](PutCoreKRSDictionariesContext.md) 同语义）；未登记则抛异常。

该槽由知识库语境挂载流程在装载时扫描装填——遍历库 ISID 区间查找含序偶 `E_Belong_S → CoreKRSBaseInformation` 的实例对象，将其超索引置入本槽；运行期再经 [CoreKRSReadBaseInformationElementTable](CoreKRSReadBaseInformationElementTable.md) 读取基础信息实例挂接的符号表实例。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= BaseInfoSI;            // 基础信息实例超索引（转交）
PutCoreKRSDictionariesBaseInformationFunction(ParaPair, Dictionaries);
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与基础信息实例超索引，Put 把超索引转交进该登记项的基础信息槽（转入后原元素复位空位）。基础信息槽的读取与移出见 [ReadCoreKRSDictionariesBaseInformation](ReadCoreKRSDictionariesBaseInformation.md) 与 [GetCoreKRSDictionariesBaseInformation](GetCoreKRSDictionariesBaseInformation.md)。

***