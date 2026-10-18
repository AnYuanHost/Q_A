# SetIntentionalityPathAscenderEES

***

映射SetIntentionalityPathAscenderEES接受总元素环境检索器集合（ElementEnvironmentSearcher）为定义域，意向性路径攀升器集合（IntentionalityPathAscender）为值域，定义为：

```C++
Map SetIntentionalityPathAscenderEES(&ElementEnvironmentSearcher, &IntentionalityPathAscender, SetIntentionalityPathAscenderEESFunction);
```

意向性路径攀升器元素环境检索器设置映射（SetIntentionalityPathAscenderEES）分析定义域元素环境检索器元素，将其写入值域攀升器的检索器位置，即IntentionalityPathAscender_Struct::IPA_EES（序号 3）。写入只改变该位置的内容，不改变攀升器结构与其他位置的内容。

***

## 案例：

```C++
Element PathAscenderElement;
NewIntentionalityPathAscenderFunction(EmptyElement, PathAscenderElement);

Element EESElement;
// Initialize Element Environment Searcher (EES)

SetIntentionalityPathAscenderEESFunction(EESElement, PathAscenderElement);
```

案例解释：定义域为元素环境检索器元素，值域为目标攀升器。调用映射后检索器写入攀升器的IPA_EES位置，由攀升器持有，攀升器释放前不要单独释放该检索器。关于检索器的完整写入流程，跳转至[意向性路径攀升器案例](IntentionalityPathAscender_Case.md)。
