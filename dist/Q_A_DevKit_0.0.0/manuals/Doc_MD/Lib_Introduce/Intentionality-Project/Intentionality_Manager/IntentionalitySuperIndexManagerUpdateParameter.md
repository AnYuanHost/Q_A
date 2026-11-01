# IntentionalitySuperIndexManagerUpdateParameter

***

映射IntentionalitySuperIndexManagerUpdateParameter接受空元素集合（NullElementSet）为定义域，意向性超索引管理器集合（IntentionalitySuperIndexManager）为值域，定义为：

```C++
Map IntentionalitySuperIndexManagerUpdateParameter(&NullElementSet, &IntentionalitySuperIndexManager, IntentionalitySuperIndexManagerUpdateParameterFunction);
```

意向性超索引管理器参数更新映射（IntentionalitySuperIndexManagerUpdateParameter）定义域空元素不承载信息。遍历值域意向性超索引管理器的各页，根据页内超索引区间重新统计每页的空位数（EmptyNumber，即IntentionalitySuperIndexManager_Struct::ISIMPage_EmptyNumber）与分配数（AllotNumber，即IntentionalitySuperIndexManager_Struct::ISIMPage_AllotNumber），并将统计结果写回值域管理器。

***

## 案例：

```C++
Element ManagerElement;

NewIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);

// Initialize ManagerElement

IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, ManagerElement);

// The EmptyNumber and AllotNumber of each Page in ManagerElement are updated

ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
```

案例解释：定义域为空元素（不承载参数信息），值域为目标管理器。映射遍历各页重新统计空位数与分配数并就地写回管理器，不产生新的释放责任；管理器最终由[ReleaseIntentionalitySuperIndexManager](ReleaseIntentionalitySuperIndexManager.md)释放。参数更新与页登录、页登出的完整配合，跳转至[意向性超索引管理器案例](IntentionalitySuperIndexManager_Case.md)。
