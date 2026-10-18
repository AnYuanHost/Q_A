# ElementEnvironmentExpand

***

映射ElementEnvironmentExpand接受元素环境集合（ElementEnvironmentSet）为定义域，无符号整型集合（UIntSet）为值域，定义如下：

```C++
Map ElementEnvironmentExpand(&ElementEnvironmentSet, &UIntSet, ElementEnvironmentExpandFunction);
```

元素环境扩容映射（ElementEnvironmentExpand）在定义域元素环境元素上完成扩容操作：当内部序已满且页尾为 0 时按页扩容参数扩展内部序，随后将分配到的地址信息（页尾乘页大小加尾偏移）赋值到值域无符号整型元素上。

关于元素环境如何完成扩容，跳转至[元素环境案例](../EES_Manage_Case/Element_Environemnt_Case.md)。
