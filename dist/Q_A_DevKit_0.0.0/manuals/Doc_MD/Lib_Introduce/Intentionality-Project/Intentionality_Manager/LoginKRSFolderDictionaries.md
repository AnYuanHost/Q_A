# LoginKRSFolderDictionaries

***

映射LoginKRSFolderDictionaries接受元素序集合（ElementOrderSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map LoginKRSFolderDictionaries(&ElementOrderSet, &NullElementSet, LoginKRSFolderDictionariesFunction);
```

知识库目录字典登记映射（LoginKRSFolderDictionaries）向模块级目录登记表登记一条「超索引区间 → 知识库文件夹绝对地址流」映射。定义域为三元元素序：`{BeginSuperIndex, EndSuperIndex, Folder}`——起止超索引（含端点）界定的区间落入哪个文件夹，Folder 为含尾部 `\` 的绝对路径流（如 `D:\AGI\Q_A\AI0001\Q_A\KRS\Bootstrap_KRS\`）。登记表项按 BeginSuperIndex 唯一：登记相同 BeginSuperIndex 的项时原位覆盖三个子位置；否则把三元序整体移入登记表末尾（`&=` 移交，定义域三个子位置被清空接管）。

该表是 [IntentionalitySuperIndexToTxtAddress](IntentionalitySuperIndexToTxtAddress.md) 的路径解析依据：插件知识库挂载时应登记**整个私有偏移段** `[Offset, Offset + 0xFFFF]`（而非 ISID 现区间）——管理器后续新分配的对象超索引位于 ISID 末端之后，只登记现区间会使新对象文件回落到默认目录 `..\..\KRS\KRS_Base\` 而写错位置。

***

## 案例：

```C++
Element UIntElement;
NewUIntElementFunction(EmptyElement, UIntElement);

Element MapDomain;
GetUIntElement(UIntElement) = 3;
UIntNewElementOrderFunction(UIntElement, MapDomain);

GetUIntElement(UIntElement) = 196608;                    // 库段基址
UIntToSuperIndexFunction(UIntElement, GetEleOrder(MapDomain, 0));
GetUIntElement(UIntElement) = 196608 + 0xFFFF;           // 段末
UIntToSuperIndexFunction(UIntElement, GetEleOrder(MapDomain, 1));
// GetEleOrder(MapDomain, 2) &= FolderStream;            // "…\KRS\Test_KRS\" 路径流

LoginKRSFolderDictionariesFunction(MapDomain, EmptyElement);
ReleaseElementFunction(EmptyElement, MapDomain);
```

案例解释：定义域装入「超索引区间 + 文件夹路径流」三元序，调用后该项被整体接管进模块级登记表（MapDomain 的三个子位置被 `&=` 清空）。此后区间内任一超索引经 [IntentionalitySuperIndexToTxtAddress](IntentionalitySuperIndexToTxtAddress.md) 解析时都会落到登记的文件夹；同区间重复登记执行覆盖。登记表为进程级共享状态，注销未提供映射——生命周期与进程一致。

***
