# SetIntentionalityPathAscenderNextOrder

***

映射SetIntentionalityPathAscenderNextOrder接受元素序列集合（ElementOrderSet）为定义域，意向性路径攀升器集合（IntentionalityPathAscender）为值域，定义为：

```C++
Map SetIntentionalityPathAscenderNextOrder(&ElementOrderSet, &IntentionalityPathAscender, SetIntentionalityPathAscenderNextOrderFunction);
```

意向性路径攀升器下一个序设置映射（SetIntentionalityPathAscenderNextOrder）分析定义域元素序元素，将其写入值域攀升器的下一个序位置，即IntentionalityPathAscender_Struct::IPA_NextOrder（序号 1）。若该位置已有非空元素则抛出异常。写入只改变该位置的内容，不改变攀升器结构与其他位置的内容。

***

## 案例：

```C++
Element PathAscenderElement;
NewIntentionalityPathAscenderFunction(EmptyElement, PathAscenderElement);

Element OrderElement;
// Initialize ElementOrder information

SetIntentionalityPathAscenderNextOrderFunction(OrderElement, PathAscenderElement);
```

案例解释：定义域为元素序元素，值域为目标攀升器。调用映射后序信息写入攀升器的IPA_NextOrder位置，[UpdateIntentionalityPathAscender](UpdateIntentionalityPathAscender.md)据此决定下一次推进的目标；位置内容由攀升器持有。关于下一个序的写入与推进，跳转至[意向性路径攀升器案例](IntentionalityPathAscender_Case.md)。
