# DataToDllElementManager

***

映射DataToDllElementManager接受流集合（StreamSet）为定义域，动态库元素管理器集合（DllElementManager）为值域，定义为：

```C++
Map DataToDllElementManager(&StreamSet, &DllElementManager, DataToDllElementManagerFunction);
```

动态库元素管理器重建映射（DataToDllElementManager）从 [DllElementManagerToData](DllElementManagerToData.md) 流重建符号清单。**值域须为已 NewDllElementManager 的空管理器**：本映射只重建序位置 `{符号名, 类型码}` 清单与参数末端（DEM_End），Element 槽留空（未解析态）；解析由调用方挂接 WinDll 后逐符号经 [GetElementFromWinDll](GetElementFromWinDll.md)（GetProcAddress）完成——完整路径见 [CoreKRSLoadElementTable](../CoreKRS_Manager/CoreKRSLoadElementTable.md)。

***

## 案例：

```C++
Element DEM;
NewDllElementManagerFunction(EmptyElement, DEM);     // 空管理器
DataToDllElementManagerFunction(DataStream, DEM);
// DEM 重建为 {符号名, 类型码} 清单（Element 槽空位，待解析）
```

案例解释：定义域为符号清单流，值域为已构造的空管理器，重建后元素槽为空位。序列化方向见 [DllElementManagerToData](DllElementManagerToData.md)。

***