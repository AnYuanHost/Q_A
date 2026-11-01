# SetIntentionalityAscenderSubEESSuperIndex

***

映射SetIntentionalityAscenderSubEESSuperIndex接受超索引集合（SuperIndexSet）为定义域，意向性攀升器集合（IntentionalityAscender）为值域，定义为：

```C++
Map SetIntentionalityAscenderSubEESSuperIndex(&SuperIndexSet, &IntentionalityAscender, SetIntentionalityAscenderSubEESSuperIndexFunction);
```

设置意向性攀升器子元素环境检索器超索引映射（SetIntentionalityAscenderSubEESSuperIndex）分析定义域超索引元素，将其作为子元素环境检索器超索引写入值域攀升器的子检索器超索引位置，即IntentionalityAscender_Struct::IA_SubEES_SuperIndex（序号 4）。若该位置已有非空元素则抛出异常。

***

## 案例：

```C++
Element AscenderElement;
NewIntentionalityAscenderFunction(EmptyElement, AscenderElement);

Element SuperIndexElement;
// Initialize SubEES SuperIndex information

SetIntentionalityAscenderSubEESSuperIndexFunction(SuperIndexElement, AscenderElement);
```

案例解释：定义域为子元素环境检索器超索引，值域为目标攀升器。调用映射后超索引写入攀升器的IA_SubEES_SuperIndex位置，攀升器释放时该位置内容一并释放。关于子检索器超索引的完整写入流程，跳转至[意向性攀升器案例](IntentionalityAscender_Case.md)。
