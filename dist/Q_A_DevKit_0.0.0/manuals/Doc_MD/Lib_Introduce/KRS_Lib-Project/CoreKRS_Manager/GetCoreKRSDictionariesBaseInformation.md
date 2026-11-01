# GetCoreKRSDictionariesBaseInformation

***

映射GetCoreKRSDictionariesBaseInformation接受序偶集合（OrderedPairSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map GetCoreKRSDictionariesBaseInformation(&OrderedPairSet, &NullElementSet, GetCoreKRSDictionariesBaseInformationFunction);
```

超索引字典基础信息移出映射（GetCoreKRSDictionariesBaseInformation）把登记项的基础信息超索引槽**移出**到值域：定义域序偶第一位置为登记超索引、第二位置为超索引字典。命中时值域 `&=` 接管槽内元素，槽位随之复位空位（移出所有权，与 [GetCoreKRSDictionariesContext](GetCoreKRSDictionariesContext.md) 同语义）。

基础信息槽属运行时状态、不随字典序列化；移出后调用方持有独立元素，使用完毕须以 ReleaseElementFunction 释放。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= Dictionaries;          // 超索引字典

Element BaseInfoSI;
GetCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI);
if (!NullElementSetTest(BaseInfoSI, NullElementSet)) {
	// BaseInfoSI 已移出（拥有）：使用后释放
	ReleaseElementFunction(EmptyElement, BaseInfoSI);
}
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与字典，命中时 BaseInfoSI 接管槽内元素，槽位复位空位。基础信息槽的装入与读取见 [PutCoreKRSDictionariesBaseInformation](PutCoreKRSDictionariesBaseInformation.md) 与 [ReadCoreKRSDictionariesBaseInformation](ReadCoreKRSDictionariesBaseInformation.md)。

***