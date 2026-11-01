# CoreKRSLoadElementTable

***

映射CoreKRSLoadElementTable接受元素序集合（ElementOrderSet）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map CoreKRSLoadElementTable(&ElementOrderSet, &NullElementSet, CoreKRSLoadElementTableFunction);
```

动态链接库符号表装载映射（CoreKRSLoadElementTable）把符号表实例对象还原为**DllElementManager**。定义域为 6 位元素序：

| 位置 | 内容 |
| --- | --- |
| 0 | KRSOffset（本库意向性超索引基址，无符号元素） |
| 1 | 超索引字典 |
| 2 | 登记超索引 |
| 3 | 总元素环境检索器（EES） |
| 4 | WinDll（已加载的动态库句柄元素） |
| 5 | 符号表实例超索引 |

执行流程：在该库语境读符号表实例对象 → 取其 `质性=KRSOffset+CannedData` 槽质料（DllElementManagerToData 流）→ 新建 DllElementManager 并以 [DataToDllElementManager](../CoreKRSLib_MapManager/DataToDllElementManager.md) 重建符号清单 `{符号名, 类型码}` → 挂接 WinDll 句柄（SetDllElementManagerDll）→ 逐符号经 [GetElementFromWinDll](../CoreKRSLib_MapManager/GetElementFromWinDll.md)（GetProcAddress）重解析地址。

值域为**拥有**的 DllElementManager，使用完毕以 ReleaseDllElementManager 释放。解析地址为运行期 GetProcAddress 产物，不落盘——重启后由本映射按 WinDll 重新解析。

***

## 案例：

```C++
Element Domain;
GetUIntElement(UIntElement) = 6;
UIntNewElementOrderFunction(UIntElement, Domain);
GetEleOrder(Domain, 0) &= OffsetElement;            // KRSOffset
GetEleOrder(Domain, 1) |= Dictionaries;             // 超索引字典
GetEleOrder(Domain, 2) |= EntrySuperIndex;          // 登记超索引
GetEleOrder(Domain, 3) |= EES;                      // 总元素环境检索器
GetEleOrder(Domain, 4) |= WinDllElement;            // 已加载动态库句柄
GetEleOrder(Domain, 5) |= TableSI;                  // 符号表实例超索引

Element DEM;
CoreKRSLoadElementTableFunction(Domain, DEM);
// DEM 为拥有：{符号名, 类型码, 解析地址} 清单
ReleaseDllElementManagerFunction(EmptyElement, DEM);
ReleaseElementFunction(EmptyElement, Domain);
```

案例解释：定义域装入基址、字典、登记超索引、EES、WinDll 与符号表实例超索引，值域重建含解析地址的 DllElementManager。写回路径见 [CoreKRSSaveElementTable](CoreKRSSaveElementTable.md)。

***