> [!WARNING]
> **已过时(Outdated)** - 经 2026-10-18 源码审查, 本文档主题标识符 `SetAddressCreaterManagerBaseAddress` 未在当前源代码中找到实现, 文档内容很可能已不再适用。

# SetAddressManagerBaseAddress

***

映射SetAddressManagerBaseAddress接受无符号整型集合（UIntSet）为定义域，地址生成器管理集合（AddressCreaterManager）为值域，定义为：

    Map SetAddressManagerBaseAddress(&UIntSet, &AddressCreaterManager, SetAddressManagerBaseAddressFunction);

地址生成器管理设置基址映射（SetAddressManagerBaseAddress）将定义域无符号整型地址信息设置到值域地址生成器管理元素的基址信息上。

