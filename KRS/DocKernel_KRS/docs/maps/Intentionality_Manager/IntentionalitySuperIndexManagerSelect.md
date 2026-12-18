# IntentionalitySuperIndexManagerSelect

***

映射IntentionalitySuperIndexManagerSelect接受元素序偶集合（OrderedPairSet）为定义域，元素序偶集合（OrderedPairSet）为值域，定义为：

```C++
Map IntentionalitySuperIndexManagerSelect(&OrderedPairSet, &OrderedPairSet, IntentionalitySuperIndexManagerSelectFunction);
```

意向性超索引管理器检索映射（IntentionalitySuperIndexManagerSelect）分析定义域元素序偶元素，其结构为：<SuperIndexSet, IntentionalitySuperIndexManagerSet>，其信息为：<目标超索引，意向性超索引管理器>。在管理器各页中检索目标超索引所在的区间，将页号与页内位置构成的序偶写入值域。

如果没有检索到对应超索引，则值域序偶的第一元素被赋值为UINT_MAX。

***

## 案例：

```C++
Element ParameterPair;
NewOrderedPairFunction(EmptyElement, ParameterPair);

// GetPairFirstElement(ParameterPair) holds the target SuperIndex
// GetPairSecoundElement(ParameterPair) holds the IntentionalitySuperIndexManager

Element ResultPair;
NewOrderedPairFunction(EmptyElement, ResultPair);
NewUIntElementFunction(EmptyElement, GetPairFirstElement(ResultPair));
NewUIntElementFunction(EmptyElement, GetPairSecoundElement(ResultPair));

IntentionalitySuperIndexManagerSelectFunction(ParameterPair, ResultPair);

if (GetUIntElement(GetPairFirstElement(ResultPair)) != UINT_MAX)
{
	// Page index and inner Position Available
}

ZeroElementFunction(EmptyElement, ResultPair);
ZeroElementFunction(EmptyElement, ParameterPair);
```

案例解释：定义域序偶的第一元素是目标超索引，第二元素是目标管理器；值域序偶接收检索结果，第一元素为页号、第二元素为页内位置。第一元素为UINT_MAX时表示管理器中没有该超索引的登记记录，必须先判定再使用地址。地址只在本次检索结果有效，用ZeroElement解除；管理器本身的页结构不因检索而改变。完整的检索与遍历流程，跳转至[意向性超索引管理器案例](IntentionalitySuperIndexManager_Case.md)。
