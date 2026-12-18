# IntentionalitySuperIndexToTxtAddress

***

映射IntentionalitySuperIndexToTxtAddress接受超索引集合（SuperIndexSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map IntentionalitySuperIndexToTxtAddress(&SuperIndexSet, &NullElementSet, IntentionalitySuperIndexToTxtAddressFunction);
```

意向性超索引转文本地址映射（IntentionalitySuperIndexToTxtAddress）将定义域超索引解析为对应知识库对象文件的完整文本地址，结果以引用传递到值域空元素上。解析分三段拼装：文件夹段 + 超索引无符号值文本 + `.txt` 后缀，末尾补 `\0` 终止符（StreamOrderToStream 不补 NUL，fstream::open 需要 C 字符串结尾）。

文件夹段的解析顺序：先经 [ReadKRSFolderDictionaries](ReadKRSFolderDictionaries.md) 查询模块级目录登记表——超索引落入某个已登记的「区间 → 文件夹」项则取该项的文件夹绝对地址（规范化：去尾 `\0`、末位非 `\`/`/` 时补 `\`）；未命中任何登记区间则回落默认目录 `..\..\KRS\KRS_Base\`。插件知识库须先经 [LoginKRSFolderDictionaries](LoginKRSFolderDictionaries.md) 登记其偏移段，其对象文件才能解析到正确的库目录。

解析结果是新建独立文本流（段拼装复制生成），非登记表内部存储的视图。

***

## 案例：

```C++
Element SuperIndexElement;
// Initialize SuperIndexElement as SuperIndexSet Element

Element TxtAddressElement;

IntentionalitySuperIndexToTxtAddressFunction(SuperIndexElement, TxtAddressElement);

// Use TxtAddressElement (owned stream, e.g. fstream::open 的路径)

ReleaseElementFunction(EmptyElement, TxtAddressElement);
```

案例解释：定义域准备一个超索引元素，调用映射后值域得到该超索引对应对象文件的完整路径流（独立所有，末尾带 `\0`）。内核段对象解析到 `..\..\KRS\KRS_Base\<SI>.txt`，已登记插件库段对象解析到其登记文件夹下 `<SI>.txt`。值域结果为调用方持有，使用完毕以释放类映射归还。

***
