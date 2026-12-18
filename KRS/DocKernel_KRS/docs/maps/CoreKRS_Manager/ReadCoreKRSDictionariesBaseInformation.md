# ReadCoreKRSDictionariesBaseInformation

***

映射ReadCoreKRSDictionariesBaseInformation接受序偶集合（OrderedPairSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map ReadCoreKRSDictionariesBaseInformation(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesBaseInformationFunction);
```

超索引字典基础信息读取映射（ReadCoreKRSDictionariesBaseInformation）读取登记项的基础信息超索引槽：定义域序偶第一位置为登记超索引、第二位置为超索引字典。先在字典中检索该超索引（未登记则值域保持空元素、返回不抛异常），命中则把该项 [CoreKRSD_BaseInformation](CoreKRSDictionaries_Struct.md) 槽以**共享视图**（`|=`）挂到值域。

基础信息超索引记录该知识库内"知识库基础信息"意向性实例对象（其序偶 `E_Belong_S → CoreKRSBaseInformation` 声明归属）的超索引，由知识库语境挂载流程（扫描 ISID 区间）装填，仅驻留内存、不随字典序列化。运行期可通过该超索引在该库语境中读取基础信息实例，并经 [CoreKRSReadBaseInformationElementTable](CoreKRSReadBaseInformationElementTable.md) 继续取动态链接库符号表实例。值域为字典内部槽位的视图——使用完毕须以 ZeroElementFunction 解除，不得释放。

***

## 案例：

```C++
Element ParaPair;
NewOrderedPairFunction(EmptyElement, ParaPair);
GetEleOrder(ParaPair, 0) |= EntrySuperIndex;      // 登记超索引
GetEleOrder(ParaPair, 1) |= Dictionaries;          // 超索引字典

Element BaseInfoSI;
ReadCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI);
if (!NullElementSetTest(BaseInfoSI, NullElementSet)) {
	// BaseInfoSI 为该知识库基础信息实例超索引的视图
	ZeroElementFunction(EmptyElement, BaseInfoSI);
}
ReleaseElementFunction(EmptyElement, ParaPair);
```

案例解释：定义域装入登记超索引与字典，命中时 BaseInfoSI 挂到该登记项的基础信息槽视图上。基础信息槽的装入与取出见 [PutCoreKRSDictionariesBaseInformation](PutCoreKRSDictionariesBaseInformation.md) 与 [GetCoreKRSDictionariesBaseInformation](GetCoreKRSDictionariesBaseInformation.md)。

***