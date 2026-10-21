# CoreKRSDictionaries_Struct

***

命名空间CoreKRSDictionaries_Struct定义了超索引字典结构位置常量，定义为：

```C++
namespace CoreKRSDictionaries_Struct {
	constexpr unsigned int CoreKRSD_Order		= 0;
	constexpr unsigned int CoreKRSD_Parameter	= 1;
		constexpr unsigned int CoreKRSD_PageSize	= 0;
		constexpr unsigned int CoreKRSD_End		= 1;
		constexpr unsigned int CoreKRSD_ExpandSize	= 2;
		constexpr unsigned int CoreKRSD_RetainSize	= 3;

	constexpr unsigned int CoreKRSD_OrderSize	= 4;
		constexpr unsigned int CoreKRSD_SuperIndex	= 0;
		constexpr unsigned int CoreKRSD_Context		= 1;
		constexpr unsigned int CoreKRSD_DependOrder	= 2;
		constexpr unsigned int CoreKRSD_BaseInformation	= 3;
}
```

其成员如下：

| 常量 | 值 | 含义 |
| --- | --- | --- |
| CoreKRSD_Order | 0 | 登记表位置 |
| CoreKRSD_Parameter | 1 | 参数位置 |
| CoreKRSD_PageSize | 0 | 参数位置：页容量 |
| CoreKRSD_End | 1 | 参数位置：末尾标志 |
| CoreKRSD_ExpandSize | 2 | 参数位置：扩容量 |
| CoreKRSD_RetainSize | 3 | 参数位置：保留容量 |
| CoreKRSD_OrderSize | 4 | 每项位置数量 |
| CoreKRSD_SuperIndex | 0 | 登记项位置：超索引 |
| CoreKRSD_Context | 1 | 登记项位置：语境超索引（该知识库装载时被总元素环境检索器分配的子检索器超索引，仅驻留内存，不随字典序列化） |
| CoreKRSD_DependOrder | 2 | 登记项位置：依赖序（该知识库声明依赖的其他知识库入口超索引序，仅驻留内存） |
| CoreKRSD_BaseInformation | 3 | 登记项位置：基础信息超索引（该知识库内"知识库基础信息"意向性实例对象的超索引，运行时由挂载流程扫描装填，仅驻留内存） |

超索引字典元素共 2 个位置（登记表、参数）。参数位置是一个 4 位结构，含页容量、末尾标志、扩容量与保留容量；登记表是一个分页阵列，每项 CoreKRSD_OrderSize=4 位，存放超索引、语境超索引、依赖序与基础信息超索引。序列化（[CoreKRSDictionariesToData](CoreKRSDictionariesToData.md)/[DataToCoreKRSDictionaries](DataToCoreKRSDictionaries.md)）只写超索引槽，语境、依赖序与基础信息属运行时状态、不落盘。通过宏 GetEleOrder(元素, 序号) 读取各位置，嵌套结构逐层访问，如 `GetEleOrder(GetEleOrder(元素, CoreKRSD_Parameter), CoreKRSD_PageSize)` 取出页容量。

***

## 案例：

```C++
Element Dictionaries;
// Dictionaries 为已构造的超索引字典

unsigned int PageSize = GetUIntElement(
	GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));

unsigned int End;
End = GetUIntElement(
	GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
```

案例中从超索引字典 Dictionaries 出发先进入参数位置（CoreKRSD_Parameter），再取页容量（CoreKRSD_PageSize）与末尾标志（CoreKRSD_End）。登记表位置（CoreKRSD_Order）内第 i 项的超索引按 `midI / PageSize` 与 `midI % PageSize` 两级下标定位后以 CoreKRSD_SuperIndex 访问，语境、依赖序与基础信息分别以 CoreKRSD_Context、CoreKRSD_DependOrder、CoreKRSD_BaseInformation 访问。关于超索引字典的完整流程，跳转至[超索引字典集合](CoreKRSDictionaries.md)。

***