> [!WARNING]
> **已过时(Outdated)** - 经 2026-10-18 源码审查, 本文档主题标识符 `SetPollingDrivenNodeAddress` 未在当前源代码中找到实现, 文档内容很可能已不再适用。

# SetPollingDrivenNodeAddress

***

映射SetPollingDrivenNodeAddress接受无符号整型集合（UIntSet）为定义域，轮询机集合（PollingDrivenSet）为值域，定义为：

    Map SetPollingDrivenNodeAddress(&UIntSet, &PollingDrivenSet, SetPollingDrivenNodeAddressFunction);

轮询机设置节点地址信息映射（SetPollingDrivenNodeAddress）将定义域地址信息值赋值到值域轮询机元素的指定位置。

