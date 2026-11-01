# FstreamStructCoreKRSLibMapManager

***

映射FstreamStructCoreKRSLibMapManager接受文件集合（FstreamSet）为定义域，核心KRS库映射管理器集合（CoreKRSLibMapManager）为值域，定义为：

```C++
Map FstreamStructCoreKRSLibMapManager(&FstreamSet, &CoreKRSLibMapManager, FstreamStructCoreKRSLibMapManagerFunction);
```

核心KRS库映射管理器结构读取映射（FstreamStructCoreKRSLibMapManager）从定义域文件元素中读取序列化的管理器结构信息：先读入条目数并写入值域管理器的参数位置（IMM_End），再逐条读取各条目的信息与元素类别标注，构造值域核心KRS库映射管理器的序（IMM_Order）。元素类别按类型名称字符串（[CoreKRSLibMapManager_TypeName](CoreKRSLibMapManager_TypeName.md)）还原为类型编号写入元素类别子位置（[IMM_ElementCategory](CoreKRSLibMapManager_Struct.md)），无法识别的类型名称将抛出异常。构造完成后自动执行[排序](SortCoreKRSLibMapManager.md)整理表单顺序。

***

## 案例：

```C++
Element FileStream;
// FileStream 为已打开的文件元素（文件集合 FstreamSet 成员），文件内容为序列化的管理器结构

Element ManagerElement;
ZeroElementFunction(EmptyElement, ManagerElement);

FstreamStructCoreKRSLibMapManagerFunction(FileStream, ManagerElement);
// 从 FileStream 读入结构信息并构造 ManagerElement，构造后自动排序

ReleaseCoreKRSLibMapManagerFunction(EmptyElement, ManagerElement);
```

在案例代码中，FstreamStructCoreKRSLibMapManager从文件元素FileStream读取序列化的结构信息并构造管理器ManagerElement，元素类别按类型名称字符串还原为类型编号。构造完成的管理器由ReleaseCoreKRSLibMapManager成对释放。关于完整案例，跳转至[核心KRS库映射管理器案例](CoreKRSLib_MapManager_Case.md)。
