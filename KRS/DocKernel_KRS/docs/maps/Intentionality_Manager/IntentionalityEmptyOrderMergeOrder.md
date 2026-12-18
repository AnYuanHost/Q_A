# IntentionalityEmptyOrderMergeOrder

***

映射IntentionalityEmptyOrderMergeOrder接受无符号整型集合（UIntSet）为定义域，意向性空序集合（IntentionalityEmptyOrder）为值域，定义为：

```C++
Map IntentionalityEmptyOrderMergeOrder(&UIntSet, &IntentionalityEmptyOrder, IntentionalityEmptyOrderMergeOrderFunction);
```

意向性空序合并序映射（IntentionalityEmptyOrderMergeOrder）分析定义域无符号整型元素，其信息为待移除的位置序号。将值域意向性空序中该序号所在的序偶项（奇偶相邻对）释放，后续项前移合并整理，空序计数减一。

***

## 案例：

```C++
Element EmptyOrderElement;
NewIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);
// Initialize EmptyOrderElement

Element IndexElement;
NewUIntElementFunction(EmptyElement, IndexElement);
// Initialize the position index to be removed

IntentionalityEmptyOrderMergeOrderFunction(IndexElement, EmptyOrderElement);

// The Pair at the given index is removed and the Order is merged in place

ZeroElementFunction(EmptyElement, IndexElement);
ReleaseIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);
```

案例解释：定义域为待移除的位置序号，值域为被整理的原空序。合并在原空序上就地进行，不产生新的空序元素；序号元素用ZeroElement解除，空序最终由[ReleaseIntentionalityEmptyOrder](ReleaseIntentionalityEmptyOrder.md)释放。完整的筛选与合并流程，跳转至[意向性空序案例](IntentionalityEmptyOrder_Case.md)。
