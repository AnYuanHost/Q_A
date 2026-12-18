# IntentionalityEmptyOrderLogoutMerge

***

映射IntentionalityEmptyOrderLogoutMerge接受无符号整型集合（UIntSet）为定义域，意向性空序集合（IntentionalityEmptyOrder）为值域，定义为：

```C++
Map IntentionalityEmptyOrderLogoutMerge(&UIntSet, &IntentionalityEmptyOrder, IntentionalityEmptyOrderLogoutMergeFunction);
```

意向性空序登出合并映射（IntentionalityEmptyOrderLogoutMerge）分析定义域无符号整型元素，其信息为登出位置地址信息。将值域意向性空序中该地址对应位置的序偶项释放，并对空序执行前移合并整理，空序计数减一。

***

## 案例：

```C++
Element EmptyOrderElement;
NewIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);
// Initialize EmptyOrderElement

Element AddressElement;
NewUIntElementFunction(EmptyElement, AddressElement);
// Initialize Logout Address information

IntentionalityEmptyOrderLogoutMergeFunction(AddressElement, EmptyOrderElement);

// The Entry at the given address is removed and the EmptyOrder is merged in place

ZeroElementFunction(EmptyElement, AddressElement);
ReleaseIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);
```

案例解释：定义域为待登出的地址信息，必须来自该空序上一次成功的登录；值域为被整理的原空序。本映射把[LogoutIntentionalityEmptyOrder](LogoutIntentionalityEmptyOrder.md)的归还与[IntentionalityEmptyOrderMergeOrder](IntentionalityEmptyOrderMergeOrder.md)的整理合为一步，在原空序上就地完成。地址元素用ZeroElement解除，空序最终由[ReleaseIntentionalityEmptyOrder](ReleaseIntentionalityEmptyOrder.md)释放。完整的登录与登出流程，跳转至[意向性空序案例](IntentionalityEmptyOrder_Case.md)。
