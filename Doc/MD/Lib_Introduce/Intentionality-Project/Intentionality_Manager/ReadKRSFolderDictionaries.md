# ReadKRSFolderDictionaries

***

映射ReadKRSFolderDictionaries接受超索引集合（SuperIndexSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map ReadKRSFolderDictionaries(&SuperIndexSet, &NullElementSet, ReadKRSFolderDictionariesFunction);
```

知识库目录字典读取映射（ReadKRSFolderDictionaries）按定义域超索引在模块级目录登记表中检索覆盖它的「超索引区间 → 文件夹」项：逐项以 SuperIndexLessFunction 判定 `Begin <= 目标 <= End`（目标不小于 Begin 且 End 不小于目标即命中）。命中时把该项文件夹地址流的**引用**传到 Folder 并返回 true；未命中返回 false，Folder 保持空元素。

返回值域是登记表项内文件夹流的共享视图——使用完毕必须以 ZeroElementFunction 解除，不得对其执行释放类操作，也不得在视图存活期间改写登记表。

***

## 案例：

```C++
Element SuperIndexElement;
// Initialize SuperIndexElement as SuperIndexSet Element

Element FolderElement;
if (ReadKRSFolderDictionariesFunction(SuperIndexElement, FolderElement)) {
	// FolderElement 为登记文件夹地址流的视图
	ZeroElementFunction(EmptyElement, FolderElement);
}
else {
	// 未登记该区间 —— 调用方应回落默认目录 ..\..\KRS\KRS_Base\
}
```

案例解释：定义域给出待解析的超索引，命中时 FolderElement 挂到登记项的文件夹流上。该映射是 [IntentionalitySuperIndexToTxtAddress](IntentionalitySuperIndexToTxtAddress.md) 的内部查询原语——对象文件地址的文件夹段即由此取得；一般不需要直接调用，直接走文本地址映射即可。

***
