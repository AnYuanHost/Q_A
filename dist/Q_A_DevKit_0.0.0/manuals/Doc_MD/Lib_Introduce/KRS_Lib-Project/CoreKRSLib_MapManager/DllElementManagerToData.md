# DllElementManagerToData

***

映射DllElementManagerToData接受动态库元素管理器集合（DllElementManager）为定义域，空元素集合（NullElementSet）为值域，定义为：

```C++
Map DllElementManagerToData(&DllElementManager, &NullElementSet, DllElementManagerToDataFunction);
```

动态库元素管理器序列化映射（DllElementManagerToData）把符号清单落盘为数据流，流结构为：

```
[u32 项数][{u32 符号名长}{符号名}{u32 类型码}×N]
```

逐项取序位置 [DEM_Information](DllElementManager_Struct.md)（符号名流）与 DEM_ElementCategory（符号类型码）序列化。**解析地址（DEM_Element 槽，GetProcAddress 产物）不落盘**——为运行期值，重启后由 [CoreKRSLoadElementTable](../CoreKRS_Manager/CoreKRSLoadElementTable.md) 按 WinDll 重解析。值域为**拥有**的数据流，使用完毕以 ReleaseElementFunction 释放。

***

## 案例：

```C++
Element DataStream;
DllElementManagerToDataFunction(DEM, DataStream);
// DataStream 为拥有：{项数, {符号名, 类型码}×N}
ReleaseElementFunction(EmptyElement, DataStream);
```

案例解释：定义域为动态库元素管理器，值域重建为符号清单流。反向重建见 [DataToDllElementManager](DataToDllElementManager.md)。

***