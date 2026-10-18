# IntentionalityEmptyOrderWeightedScreen

***

映射IntentionalityEmptyOrderWeightedScreen接受意向性空序集合（IntentionalityEmptyOrder）为定义域，无符号整型集合（UIntSet）为值域，定义为：

```C++
Map IntentionalityEmptyOrderWeightedScreen(&IntentionalityEmptyOrder, &UIntSet, IntentionalityEmptyOrderWeightedScreenFunction);
```

意向性空序加权筛选映射（IntentionalityEmptyOrderWeightedScreen）分析定义域意向性空序元素的内部信息（位置 0 的无符号整型计数值，以及位置 1、2 元素的相等性判定结果），进行加权随机筛选，将随机选中的位置序号写入值域无符号整型元素。定义域空序保持原样，不受筛选影响。

***

## 案例：

```C++
Element EmptyOrderElement;
NewIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);
// Initialize EmptyOrderElement

Element ResultUIntElement;
NewUIntElementFunction(EmptyElement, ResultUIntElement);

IntentionalityEmptyOrderWeightedScreenFunction(EmptyOrderElement, ResultUIntElement);

// GetUIntElement(ResultUIntElement) holds the selected Position Index

ZeroElementFunction(EmptyElement, ResultUIntElement);
ReleaseIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);
```

案例解释：定义域为被筛选的意向性空序，值域无符号整型元素接收加权随机选中的位置序号。筛选只读取空序内部信息，原空序保持原样；结果元素用ZeroElement解除，空序本身由[ReleaseIntentionalityEmptyOrder](ReleaseIntentionalityEmptyOrder.md)释放。完整的筛选与合并流程，跳转至[意向性空序案例](IntentionalityEmptyOrder_Case.md)。
