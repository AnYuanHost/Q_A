# SetIntentionalitySuperIndexDictionariesSuperIndex

***

映射SetIntentionalitySuperIndexDictionariesSuperIndex接受超索引集合（SuperIndexSet）为定义域，意向性超索引字典集合（IntentionalitySuperIndexDictionaries）为值域，定义为：

```C++
Map SetIntentionalitySuperIndexDictionariesSuperIndex(&SuperIndexSet, &IntentionalitySuperIndexDictionaries, SetIntentionalitySuperIndexDictionariesSuperIndexFunction);
```

意向性超索引字典超索引设置映射（SetIntentionalitySuperIndexDictionariesSuperIndex）分析定义域超索引元素，将其写入值域字典的超索引位置，即IntentionalitySuperIndexDictionaries_Struct::ISID_SuperIndex（序号 0）。若该位置已有非空元素则抛出异常。写入只改变该位置的内容，不改变字典结构与序位置的内容。

***

## 案例：

```C++
Element DictionariesElement;
NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

Element SuperIndexElement;
// Initialize SuperIndex information

SetIntentionalitySuperIndexDictionariesSuperIndexFunction(SuperIndexElement, DictionariesElement);
```

案例解释：定义域为待写入的超索引，值域为目标字典。调用映射后超索引写入字典的ISID_SuperIndex位置，由字典持有，字典释放前不要单独释放该位置内容。关于字典的完整写入流程，跳转至[意向性超索引字典案例](IntentionalitySuperIndexDictionaries_Case.md)。
