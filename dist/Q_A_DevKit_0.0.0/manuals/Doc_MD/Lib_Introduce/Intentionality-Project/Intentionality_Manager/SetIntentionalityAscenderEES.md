# SetIntentionalityAscenderEES

***

映射SetIntentionalityAscenderEES接受总元素环境检索器集合（ElementEnvironmentSearcher）为定义域，意向性攀升器集合（IntentionalityAscender）为值域，定义为：

```C++
Map SetIntentionalityAscenderEES(&ElementEnvironmentSearcher, &IntentionalityAscender, SetIntentionalityAscenderEESFunction);
```

设置意向性攀升器元素环境检索器映射（SetIntentionalityAscenderEES）分析定义域元素环境检索器元素，将其写入值域攀升器的检索器位置，即IntentionalityAscender_Struct::IA_EES（序号 3）。若该位置已有非空元素则抛出异常。

***

## 案例：

```C++
Element AscenderElement;
NewIntentionalityAscenderFunction(EmptyElement, AscenderElement);

Element EESElement;
// Initialize Element Environment Searcher (EES)

SetIntentionalityAscenderEESFunction(EESElement, AscenderElement);
```

案例解释：定义域为元素环境检索器元素，值域为目标攀升器。调用映射后检索器写入攀升器的IA_EES位置，由攀升器持有，攀升器释放前不要单独释放该检索器。关于检索器的完整写入流程，跳转至[意向性攀升器案例](IntentionalityAscender_Case.md)。
