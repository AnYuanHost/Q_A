# SetIntentionalityPathAscenderSubEES

***

映射SetIntentionalityPathAscenderSubEES接受超索引集合（SuperIndexSet）为定义域，意向性路径攀升器集合（IntentionalityPathAscender）为值域，定义为：

```C++
Map SetIntentionalityPathAscenderSubEES(&SuperIndexSet, &IntentionalityPathAscender, SetIntentionalityPathAscenderSubEESFunction);
```

意向性路径攀升器子元素环境检索器设置映射（SetIntentionalityPathAscenderSubEES）分析定义域超索引元素，将其拷贝写入值域攀升器的子检索器位置，即IntentionalityPathAscender_Struct::IPA_SubEES（序号 4）。若原位置已有元素则先释放再写入。写入只改变该位置的内容，不改变攀升器结构与其他位置的内容。

***

## 案例：

```C++
Element PathAscenderElement;
NewIntentionalityPathAscenderFunction(EmptyElement, PathAscenderElement);

Element SubEESElement;
// Initialize Sub Element Environment Searcher (SubEES) SuperIndex

SetIntentionalityPathAscenderSubEESFunction(SubEESElement, PathAscenderElement);
```

案例解释：定义域为超索引元素（子检索器超索引），值域为目标攀升器。调用映射后该超索引拷贝写入攀升器的IPA_SubEES位置，与IPA_EES位置的检索器各司其职；位置内容由攀升器持有。关于检索器的完整写入流程，跳转至[意向性路径攀升器案例](IntentionalityPathAscender_Case.md)。
