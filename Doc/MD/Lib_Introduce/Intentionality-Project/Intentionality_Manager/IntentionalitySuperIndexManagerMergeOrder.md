# IntentionalitySuperIndexManagerMergeOrder

***

映射IntentionalitySuperIndexManagerMergeOrder接受无符号整型集合（UIntSet）为定义域，意向性超索引管理器集合（IntentionalitySuperIndexManager）为值域，定义为：

```C++
Map IntentionalitySuperIndexManagerMergeOrder(&UIntSet, &IntentionalitySuperIndexManager, IntentionalitySuperIndexManagerMergeOrderFunction);
```

意向性超索引管理器合并序映射（IntentionalitySuperIndexManagerMergeOrder）分析定义域无符号整型元素，其信息为页序号。将值域意向性超索引管理器中该序号所指页与下一页相邻的边界条目进行归并整理：释放冗余端点条目，并按页内空隙大小跨页移动条目，使两页之间的空隙得以合并。

***

## 案例：

```C++
Element ManagerElement;

NewIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
// Initialize ManagerElement

Element IndexElement;
NewUIntElementFunction(EmptyElement, IndexElement);
// Initialize the Page index to be merged with the next Page

IntentionalitySuperIndexManagerMergeOrderFunction(IndexElement, ManagerElement);

// Boundary entries of Page[index] and Page[index+1] are merged in place

ZeroElementFunction(EmptyElement, IndexElement);
ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
```

案例解释：定义域为页序号，值域为被整理的原管理器。归并在原管理器的页序上就地进行，不产生新的管理器元素；序号元素用ZeroElement解除，管理器最终由[ReleaseIntentionalitySuperIndexManager](ReleaseIntentionalitySuperIndexManager.md)释放。完整的合并流程，跳转至[意向性超索引管理器案例](IntentionalitySuperIndexManager_Case.md)。
