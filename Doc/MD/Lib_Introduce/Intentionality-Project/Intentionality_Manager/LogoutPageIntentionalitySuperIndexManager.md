# LogoutPageIntentionalitySuperIndexManager

***

映射LogoutPageIntentionalitySuperIndexManager接受无符号整型集合（UIntSet）为定义域，意向性超索引管理器集合（IntentionalitySuperIndexManager）为值域，定义为：

```C++
Map LogoutPageIntentionalitySuperIndexManager(&UIntSet, &IntentionalitySuperIndexManager, LogoutPageIntentionalitySuperIndexManagerFunction);
```

意向性超索引管理器页登出映射（LogoutPageIntentionalitySuperIndexManager）分析定义域无符号整型元素，其信息为页序号。将值域意向性超索引管理器页序中该序号所指的页移除，并释放其内部元素（页超索引、页空序、分配数与空位数），页序前移整理；页数为 0 时抛出异常。配对映射为[LoginPageIntentionalitySuperIndexManager](LoginPageIntentionalitySuperIndexManager.md)。

***

## 案例：

```C++
Element ManagerElement;

NewIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
// Initialize ManagerElement

Element PageIndexElement;
NewUIntElementFunction(EmptyElement, PageIndexElement);
// Initialize the Page index to logout

LogoutPageIntentionalitySuperIndexManagerFunction(PageIndexElement, ManagerElement);

// The Page at the given index is removed from the Manager

ZeroElementFunction(EmptyElement, PageIndexElement);
ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, ManagerElement);
```

案例解释：定义域为待登出的页序号，值域为目标管理器。移除发生在值域管理器的页序内部，不产生新的元素；序号元素用ZeroElement解除，管理器最终由[ReleaseIntentionalitySuperIndexManager](ReleaseIntentionalitySuperIndexManager.md)释放。完整的页登录与页登出流程，跳转至[意向性超索引管理器案例](IntentionalitySuperIndexManager_Case.md)。
