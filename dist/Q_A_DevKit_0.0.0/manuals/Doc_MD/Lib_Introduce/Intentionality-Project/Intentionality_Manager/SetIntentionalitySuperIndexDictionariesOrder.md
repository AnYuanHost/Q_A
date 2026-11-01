# SetIntentionalitySuperIndexDictionariesOrder

***

映射SetIntentionalitySuperIndexDictionariesOrder接受元素序列集合（ElementOrderSet）为定义域，意向性超索引字典集合（IntentionalitySuperIndexDictionaries）为值域，定义为：

```C++
Map SetIntentionalitySuperIndexDictionariesOrder(&ElementOrderSet, &IntentionalitySuperIndexDictionaries, SetIntentionalitySuperIndexDictionariesOrderFunction);
```

意向性超索引字典序设置映射（SetIntentionalitySuperIndexDictionariesOrder）分析定义域元素序元素，将其写入值域字典的序位置，即IntentionalitySuperIndexDictionaries_Struct::ISID_Order（序号 1）。若该位置已有非空元素则抛出异常。写入只改变该位置的内容，不改变字典结构与超索引位置的内容。

***

## 案例：

```C++
Element DictionariesElement;
NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

Element OrderElement;
// Initialize Order information

SetIntentionalitySuperIndexDictionariesOrderFunction(OrderElement, DictionariesElement);
```

案例解释：定义域为待写入的元素序，值域为目标字典。调用映射后序信息写入字典的ISID_Order位置，与已写入的超索引构成完整对应条目；位置内容由字典持有，字典释放前不要单独释放。关于字典的完整写入流程，跳转至[意向性超索引字典案例](IntentionalitySuperIndexDictionaries_Case.md)。
