# IntentionalitySuperIndexManagerWeightedScreen

***

映射IntentionalitySuperIndexManagerWeightedScreen接受意向性超索引管理器集合（IntentionalitySuperIndexManager）为定义域，无符号整型集合（UIntSet）为值域，定义为：

```C++
Map IntentionalitySuperIndexManagerWeightedScreen(&IntentionalitySuperIndexManager, &UIntSet, IntentionalitySuperIndexManagerWeightedScreenFunction);
```

意向性超索引管理器加权筛选映射（IntentionalitySuperIndexManagerWeightedScreen）分析定义域意向性超索引管理器元素，统计各页空位数（EmptyNumber）并按空位数进行加权随机筛选，将选中的页序号写入值域无符号整型元素；若总空位数为 0 则值域置 0。定义域管理器保持原样，不受筛选影响。

***

## 案例：

```C++
Element ManagerElement;

NewIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
// Initialize ManagerElement

Element ResultUIntElement;
NewUIntElementFunction(EmptyElement, ResultUIntElement);

IntentionalitySuperIndexManagerWeightedScreenFunction(ManagerElement, ResultUIntElement);

// GetUIntElement(ResultUIntElement) holds the selected Page index

ZeroElementFunction(EmptyElement, ResultUIntElement);
ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
```

案例解释：定义域为被筛选的意向性超索引管理器，值域无符号整型元素接收按各页空位数加权随机选中的页序号。筛选只读取管理器的页参数信息，原管理器保持原样；结果元素用ZeroElement解除，管理器本身由[ReleaseIntentionalitySuperIndexManager](ReleaseIntentionalitySuperIndexManager.md)释放。完整的筛选与合并流程，跳转至[意向性超索引管理器案例](IntentionalitySuperIndexManager_Case.md)。
