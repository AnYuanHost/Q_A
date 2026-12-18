# SetIntentionalityAscenderOrder

***

映射SetIntentionalityAscenderOrder接受元素序列集合（ElementOrderSet）为定义域，意向性攀升器集合（IntentionalityAscender）为值域，定义为：

```C++
Map SetIntentionalityAscenderOrder(&ElementOrderSet, &IntentionalityAscender, SetIntentionalityAscenderOrderFunction);
```

设置意向性攀升器元素序映射（SetIntentionalityAscenderOrder）分析定义域元素序元素，将其写入值域攀升器的元素序位置，即IntentionalityAscender_Struct::IA_Order（序号 2），并同步将序大小（IA_Order_Size）设为元素序长度的一半、序索引（IA_Order_Index）置 0。若该位置已有非空元素则抛出异常。

***

## 案例：

```C++
Element AscenderElement;
NewIntentionalityAscenderFunction(EmptyElement, AscenderElement);

Element OrderElement;
// Initialize ElementOrder to be set

SetIntentionalityAscenderOrderFunction(OrderElement, AscenderElement);
```

案例解释：定义域为待设置的元素序，值域为目标攀升器。调用映射后，元素序已写入攀升器的IA_Order位置；攀升器本身的释放仍由[ReleaseIntentionalityAscender](ReleaseIntentionalityAscender.md)负责。关于元素序的完整写入流程，跳转至[意向性攀升器案例](IntentionalityAscender_Case.md)。
