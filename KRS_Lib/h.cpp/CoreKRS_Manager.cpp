#include"CoreKRS_Manager.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Language/h.cpp/All_Language.h"

#include"CoreKRSLib_MapManager.h"
#include"CoreKRSLib_WinMapManager.h"

#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"

#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"

namespace Q_A {

	using namespace CoreKRSDictionaries_Struct;
	using namespace CoreKRSManager_Struct;

	// 登记检索（文件内使用，不在头文件导出）：定义域为序偶<超索引, 字典>，
	// 值域为无符号整型元素，接收命中的登记地址；未命中写入 UINT_MAX。
	static bool CoreKRSDSelectFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			Element& Entry = GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);

			if (NullElementSetTest(Entry, NullElementSet)) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= Entry;
			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				return true;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	bool CoreKRSDictionariesTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, CoreKRSD_Order), ElementOrderSet)) {
					if (ElementOrderSetTest(GetEleOrder(Ele, CoreKRSD_Parameter), ElementOrderSet)) {
						if (GetEleOrderSize(GetEleOrder(Ele, CoreKRSD_Parameter)) == 4) {
							if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSD_Parameter), CoreKRSD_PageSize), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSD_Parameter), CoreKRSD_End), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSD_Parameter), CoreKRSD_ExpandSize), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSD_Parameter), CoreKRSD_RetainSize), UIntSet)) {
								return true;
							}
						}
					}
				}
			}
		}

		return false;
	}

	Set CoreKRSDictionaries(EmptyElement, CoreKRSDictionariesTest);

	bool NewCoreKRSDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		// 字典 = [登记表 CoreKRSD_Order, 参数 CoreKRSD_Parameter]
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		// 参数 = [页容量, 末尾, 扩容量, 保留容量]；登记表暂为空，首次登录按扩容量建页。
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CoreKRSD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_RetainSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_RetainSize)) = 3;

		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map NewCoreKRSDictionaries(&NullElementSet, &NullElementSet, NewCoreKRSDictionariesFunction);

	bool LoginCoreKRSDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 重复登记：同一超索引已在字典中。
		if (GetUIntElement(UIntElement) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));

		unsigned int midI;

		// 登记表容量不足时按扩容量增页。
		if (GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)) == End / PageSize &&
			End % PageSize == 0) {
			Element ExpandUIntElement;
			NewUIntElementFunction(EmptyElement, ExpandUIntElement);

			Element NewOrder;

			GetUIntElement(ExpandUIntElement) = GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)) +
				GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_ExpandSize));
			UIntNewElementOrderFunction(ExpandUIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI);
			}

			GetUIntElement(ExpandUIntElement) = PageSize * CoreKRSD_OrderSize;
			for (; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(ExpandUIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSD_Order));
			GetEleOrder(Range, CoreKRSD_Order) &= NewOrder;
		}

		// 深拷贝登记：超索引复制进末尾登记项，登记额由末尾标志计数。
		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRSD_Order), End / PageSize), (End % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End))++;

		SortCoreKRSDictionariesFunction(EmptyElement, Range);

		return true;
	}

	Map LoginCoreKRSDictionaries(&SuperIndexSet, &CoreKRSDictionaries, LoginCoreKRSDictionariesFunction);

	bool LogoutCoreKRSDictionariesFunction(Element& Doamin, Element& Range)
	{
		// 形参名 Doamin 为头文件中的历史拼写，按原文保留。
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Doamin;
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 未在登记：字典中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));

		// 释放该登记项的超索引、语境与依赖序数据，留下空位；空位由 Defragment 归拢。
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context));
		{
			// DependOrder 为元素序：浅释放仅放序壳，须先逐槽释放内部超索引。
			Element& DependOrder = GetEleOrder(GetEleOrder(GetEleOrder(
				Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder);
			for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midI));
			}
			ReleaseElementFunction(EmptyElement, DependOrder);
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo));

		return true;
	}

	Map LogoutCoreKRSDictionaries(&SuperIndexSet, &CoreKRSDictionaries, LogoutCoreKRSDictionariesFunction);

	bool DefragmentCoreKRSDictionariesFunction(Element& Domain, Element& Range)
	{
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));

		if (End == 0 || GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)) == 0) {
			return true;
		}

		unsigned int midI, midJ = 0;

		// 空位压缩：非空登记项前移到书写位，腾空的尾部位置逐一释放。
		for (midI = 0; midI < End; midI++) {
			Element& ReadEntry = GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);

			if (NullElementSetTest(ReadEntry, NullElementSet)) {
				continue;
			}

			if (midJ != midI) {
				SwapElementFunction(ReadEntry, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midJ / PageSize),
					(midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));
				SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
					(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context),
					GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midJ / PageSize),
						(midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context));
				SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
					(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder),
					GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midJ / PageSize),
						(midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder));
				SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
					(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation),
					GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midJ / PageSize),
						(midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation));
				SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
					(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo),
					GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midJ / PageSize),
						(midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo));
			}

			midJ++;
		}

		for (midI = midJ; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context));
			Element& DependOrder = GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder);
			for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midK));
			}
			ReleaseElementFunction(EmptyElement, DependOrder);
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End)) = midJ;

		// 按保留页数回收多余页表。
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_RetainSize));
		unsigned int AimPageNumber = midJ / PageSize + RetainSize;

		if (GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)) > AimPageNumber) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			GetUIntElement(UIntElement) = AimPageNumber;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midK;
			for (midK = 0; midK < AimPageNumber; midK++) {
				GetEleOrder(NewOrder, midK) &= GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midK);
			}
			for (; midK < GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)); midK++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midK));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSD_Order));
			GetEleOrder(Range, CoreKRSD_Order) &= NewOrder;
		}

		return true;
	}

	Map DefragmentCoreKRSDictionaries(&NullElementSet, &CoreKRSDictionaries, DefragmentCoreKRSDictionariesFunction);

	bool SortCoreKRSDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End));

		unsigned int midI, midJ;

		bool SwapState;
		bool BreakState;

		if (End == 0 || GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)) == 0) {
			return true;
		}

		// 冒泡排序：空位视为最小沉向前端，实有项按超索引升序排在后段。
		for (midI = 0; midI < End - 1; midI++) {
			BreakState = true;
			for (midJ = End - 1; midJ > midI; midJ--) {
				SwapState = false;
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
					(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex), NullElementSet)) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
						midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex), NullElementSet)) {
						SwapState = true;
					}
					else {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
						SuperIndexLessFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							SwapState = true;
						}
					}
				}
				if (SwapState) {
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
						midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
						midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
						midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
						midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
						midJ / PageSize), (midJ % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
							(midJ - 1) / PageSize), ((midJ - 1) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo));
					BreakState = false;
				}
			}

			if (BreakState) {
				break;
			}
		}

		return true;
	}

	Map SortCoreKRSDictionaries(&NullElementSet, &CoreKRSDictionaries, SortCoreKRSDictionariesFunction);

	// 语境存取三件套：语境记录该知识库装载时被总元素环境检索器分配的子检索器超索引，
	// 仅驻留内存（序列化只写 SuperIndex 槽，不随字典落盘）。
	// Read：Domain={登记超索引, 字典}，Range |= 语境槽共享视图（未登记/未分配得空元素）。
	bool ReadCoreKRSDictionariesContextFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context);
		}

		return true;
	}

	Map ReadCoreKRSDictionariesContext(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesContextFunction);

	// Get：Domain={登记超索引, 字典}，Range &= 移出语境（槽复位空位）。
	bool GetCoreKRSDictionariesContextFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context);
		}

		return true;
	}

	Map GetCoreKRSDictionariesContext(&OrderedPairSet, &NullElementSet, GetCoreKRSDictionariesContextFunction);

	// Put：Domain={登记超索引, 语境超索引}，Range=字典；语境 &= 转交进该登记项的语境槽。
	bool PutCoreKRSDictionariesContextFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 未在登记：字典中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutCoreKRSDictionariesContext(&OrderedPairSet, &CoreKRSDictionaries, PutCoreKRSDictionariesContextFunction);

	// 依赖序存取：DependOrder 槽为该知识库声明依赖的其他知识库入口超索引序（仅驻留内存）。
	bool ReadCoreKRSDictionariesDependFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder);
		}

		return true;
	}

	Map ReadCoreKRSDictionariesDepend(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesDependFunction);

	bool LoginCoreKRSDependFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 未在登记：字典中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		Element& DependOrder = GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
			GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder);

		if (NullElementSetTest(DependOrder, NullElementSet)) {
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, DependOrder);
		}

		// 重复依赖：依赖序中已有该入口超索引。
		for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(DependOrder, midI);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}
		}

		Element DependSuperIndex;
		CopyElementFunction(GetEleOrder(Domain, 1), DependSuperIndex);
		PushElementOrderFunction(DependSuperIndex, DependOrder);

		return true;
	}

	Map LoginCoreKRSDepend(&OrderedPairSet, &CoreKRSDictionaries, LoginCoreKRSDependFunction);

	bool LogoutCoreKRSDependFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 未在登记：字典中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		Element& DependOrder = GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
			GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder);

		for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(DependOrder, midI);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midI));
				// 末尾项前移补位，保持序紧凑。
				if (midI + 1 < GetEleOrderSize(DependOrder)) {
					GetEleOrder(DependOrder, midI) &=
						GetEleOrder(DependOrder, GetEleOrderSize(DependOrder) - 1);
				}
				Element TailElement;
				TailPopElementOrderFunction(DependOrder, TailElement);
				ReleaseElementFunction(EmptyElement, TailElement);
				return true;
			}
		}

		// 无此依赖。
		Element ExcElement;
		throw ExcElement;
	}

	Map LogoutCoreKRSDepend(&OrderedPairSet, &CoreKRSDictionaries, LogoutCoreKRSDependFunction);

	// ===== 依赖级联对象读取 =====
	// 语境选择规则：目标对象在哪个知识库语境下读取，取决于引用它的对象属于哪个
	// 知识库——本地引用走自身语境，跨库引用沿声明的依赖图定向到提供方语境。
	// Visited 为已访问入口超索引序（元素序，槽=超索引拷贝），防依赖环递归。

	// 检查 EntrySuperIndex 是否已在访问集；未访问则压入拷贝。
	static bool CoreKRSDependVisitedTest(Element& EntrySuperIndex, Element& Visited)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Visited); midI++) {
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Visited, midI);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				return true;
			}
		}

		Element VisitedSuperIndex;
		CopyElementFunction(EntrySuperIndex, VisitedSuperIndex);
		PushElementOrderFunction(VisitedSuperIndex, Visited);
		return false;
	}

	// 在指定语境中探测目标超索引是否注册（SelectSuperIndexSubEES 非异常路径）。
	// 语境 SI 找不到对应 SubEES 或对象未注册均返回 false。
	static bool CoreKRSSelectInContext(Element& ContextSuperIndex, Element& TargetSuperIndex,
		Element& EES)
	{
		using namespace EES_Base_Struct;

		Element SearcherEle;
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element PairSelect;
		NewOrderedPairFunction(EmptyElement, PairSelect);

		unsigned int SubEESNumber = GetEleOrder(EES, EESSubEES).Size / sizeof(Element);
		for (unsigned int midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(PairSelect, 0) |= ContextSuperIndex;
			GetEleOrder(PairSelect, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(EES, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(PairSelect, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SearcherEle |= GetEleOrder(GetEleOrder(GetEleOrder(EES, EESSubEES), midI), SubEESEle);
				break;
			}
		}
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, PairSelect);

		if (NullElementSetTest(SearcherEle, NullElementSet)) {
			return false;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element SelectResult;
		NewUIntElementFunction(EmptyElement, SelectResult);

		GetEleOrder(ParaPair, 0) |= TargetSuperIndex;
		GetEleOrder(ParaPair, 1) |= SearcherEle;
		SelectSuperIndexSubEESFunction(ParaPair, SelectResult);
		ZeroElementFunction(EmptyElement, SearcherEle);

		bool Found = GetUIntElement(SelectResult) != UINT_MAX;
		ReleaseElementFunction(EmptyElement, SelectResult);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		return Found;
	}

	static bool CoreKRSReadDependObjectDFS(Element& Dictionaries, Element& EntrySuperIndex,
		Element& TargetSuperIndex, Element& EES, Element& Visited, Element& Object,
		Element* HitEntrySI = nullptr)
	{
		if (CoreKRSDependVisitedTest(EntrySuperIndex, Visited)) {
			return false;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		// 自身语境读取。
		Element Context;
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		ReadCoreKRSDictionariesContextFunction(ParaPair, Context);

		if (!NullElementSetTest(Context, NullElementSet)) {
			using namespace EES_Base_Struct;

			// 先按语境 SI 找到对应 SubEES 的 searcher 元素，用
			// SelectSuperIndexSubEES 探测目标是否注册（UINT_MAX=未注册，
			// 非异常路径）；命中才执行 Read——避免 DFS 沿依赖链在每个
			// 不含目标的语境上触发 first-chance 异常中断。
			Element SearcherEle;
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element PairSelect;
			NewOrderedPairFunction(EmptyElement, PairSelect);

			unsigned int SubEESNumber = GetEleOrder(EES, EESSubEES).Size / sizeof(Element);
			for (unsigned int midI = 0; midI < SubEESNumber; midI++) {
				GetEleOrder(PairSelect, 0) |= Context;
				GetEleOrder(PairSelect, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(EES, EESSubEES), midI), SubEESSuperIndex);
				ElementEqualFunction(PairSelect, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SearcherEle |= GetEleOrder(GetEleOrder(GetEleOrder(EES, EESSubEES), midI), SubEESEle);
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, PairSelect);

			if (!NullElementSetTest(SearcherEle, NullElementSet)) {
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				Element ParaPair2;
				NewOrderedPairFunction(EmptyElement, ParaPair2);

				Element SelectResult;
				NewUIntElementFunction(EmptyElement, SelectResult);
				GetEleOrder(ParaPair2, 0) |= TargetSuperIndex;
				GetEleOrder(ParaPair2, 1) |= SearcherEle;
				SelectSuperIndexSubEESFunction(ParaPair2, SelectResult);

				if (GetUIntElement(SelectResult) != UINT_MAX) {
					Element ParaOrder;
					GetUIntElement(UIntElement) = 3;
					UIntNewElementOrderFunction(UIntElement, ParaOrder);
					GetEleOrder(ParaOrder, 0) |= Context;
					GetEleOrder(ParaOrder, 1) |= TargetSuperIndex;
					GetEleOrder(ParaOrder, 2) |= EES;
					ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
					ReleaseElementFunction(EmptyElement, ParaOrder);
				}
				ReleaseElementFunction(EmptyElement, SelectResult);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ParaPair2);
				ZeroElementFunction(EmptyElement, SearcherEle);
			}
			ZeroElementFunction(EmptyElement, Context);

			if (!NullElementSetTest(Object, NullElementSet)) {
				if (HitEntrySI != nullptr) {
					CopyElementFunction(EntrySuperIndex, *HitEntrySI);
				}
				return true;
			}
		}
		else {
			ZeroElementFunction(EmptyElement, Context);
		}

		// 沿依赖知识库递归查找。
		Element DependOrder;
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);

		for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
			if (CoreKRSReadDependObjectDFS(Dictionaries, GetEleOrder(DependOrder, midI),
				TargetSuperIndex, EES, Visited, Object, HitEntrySI)) {
				ZeroElementFunction(EmptyElement, DependOrder);
				return true;
			}
		}

		ZeroElementFunction(EmptyElement, DependOrder);
		return false;
	}

	// 基础信息存取：BaseInformation 槽为该知识库内"知识库基础信息"意向性对象的
	// 超索引（仅驻留内存，不随序列化；由语境挂载流程装填）。
	bool ReadCoreKRSDictionariesBaseInformationFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation);
		}

		return true;
	}

	Map ReadCoreKRSDictionariesBaseInformation(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesBaseInformationFunction);

	bool GetCoreKRSDictionariesBaseInformationFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation);
		}

		return true;
	}

	Map GetCoreKRSDictionariesBaseInformation(&OrderedPairSet, &NullElementSet, GetCoreKRSDictionariesBaseInformationFunction);

	bool PutCoreKRSDictionariesBaseInformationFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 未在登记：字典中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutCoreKRSDictionariesBaseInformation(&OrderedPairSet, &CoreKRSDictionaries, PutCoreKRSDictionariesBaseInformationFunction);

	// 启动信息记录存取：StartupInfo 槽为该知识库登记启动信息的 KRIR 数据元素
	// （随字典序列化持久化；DataTo 装载时从流还原）。空槽 = 遗留启动信息链。
	bool ReadCoreKRSDictionariesStartupInfoFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo);
		}

		return true;
	}

	Map ReadCoreKRSDictionariesStartupInfo(&OrderedPairSet, &NullElementSet, ReadCoreKRSDictionariesStartupInfoFunction);

	bool GetCoreKRSDictionariesStartupInfoFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Parameter), CoreKRSD_PageSize));
			Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRSD_Order),
				GetUIntElement(UIntElement) / PageSize),
				(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo);
		}

		return true;
	}

	Map GetCoreKRSDictionariesStartupInfo(&OrderedPairSet, &NullElementSet, GetCoreKRSDictionariesStartupInfoFunction);

	bool PutCoreKRSDictionariesStartupInfoFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		CoreKRSDSelectFunction(ParaPair, UIntElement);

		// 未在登记：字典中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutCoreKRSDictionariesStartupInfo(&OrderedPairSet, &CoreKRSDictionaries, PutCoreKRSDictionariesStartupInfoFunction);

	bool ReadCoreKRSDependObjectFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Visited;
		GetUIntElement(UIntElement) = 0;
		UIntNewElementOrderFunction(UIntElement, Visited);

		bool Found = CoreKRSReadDependObjectDFS(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1),
			GetEleOrder(Domain, 2), GetEleOrder(Domain, 3), Visited, Range);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Visited); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Visited, midI));
		}
		ReleaseElementFunction(EmptyElement, Visited);

		if (!Found) {
			Element ExcElement;
			throw ExcElement;
		}

		return true;
	}

	Map ReadCoreKRSDependObject(&ElementOrderSet, &NullElementSet, ReadCoreKRSDependObjectFunction);

	// 沿依赖链 DFS 定位目标超索引所在语境（只探测不读对象）。
	// 命中时 HitContextSI/HitEntrySI 写入命中语境与命中登记项（拷贝，调用方释放）。
	static bool CoreKRSSelectQualityContextDFS(Element& Dictionaries, Element& EntrySuperIndex,
		Element& TargetSuperIndex, Element& EES, Element& Visited,
		Element& HitContextSI, Element& HitEntrySI)
	{
		if (CoreKRSDependVisitedTest(EntrySuperIndex, Visited)) {
			return false;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Context;
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		ReadCoreKRSDictionariesContextFunction(ParaPair, Context);

		if (!NullElementSetTest(Context, NullElementSet)) {
			if (CoreKRSSelectInContext(Context, TargetSuperIndex, EES)) {
				CopyElementFunction(Context, HitContextSI);
				CopyElementFunction(EntrySuperIndex, HitEntrySI);
				ZeroElementFunction(EmptyElement, Context);
				return true;
			}
		}
		ZeroElementFunction(EmptyElement, Context);

		Element DependOrder;
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);

		for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
			if (CoreKRSSelectQualityContextDFS(Dictionaries, GetEleOrder(DependOrder, midI),
				TargetSuperIndex, EES, Visited, HitContextSI, HitEntrySI)) {
				ZeroElementFunction(EmptyElement, DependOrder);
				return true;
			}
		}

		ZeroElementFunction(EmptyElement, DependOrder);
		return false;
	}

	// 三级语境质性定位：自身语境 → 系统内核知识库语境 → 自身登记项依赖链 DFS。
	// Domain={Dictionaries, SelfEntrySI, SelfContextSI, CoreContextSI, TargetSI, EES}
	//   SelfEntrySI/SelfContextSI 可传空元素（无登记项语境时仅查内核路径）。
	// Range=命中时输出 2 项序 {命中语境SI, 命中登记项SI(自身/内核命中→空元素)}；
	//   未命中 Range 保持空元素。
	bool SelectCoreKRSQualityContextFunction(Element& Domain, Element& Range)
	{
		Element& Dictionaries = GetEleOrder(Domain, 0);
		Element& SelfEntrySI = GetEleOrder(Domain, 1);
		Element& SelfContextSI = GetEleOrder(Domain, 2);
		Element& CoreContextSI = GetEleOrder(Domain, 3);
		Element& TargetSI = GetEleOrder(Domain, 4);
		Element& EES = GetEleOrder(Domain, 5);

		Element HitContextSI;
		Element HitEntrySI;

		bool Found = false;

		// 1. 自身语境。
		if (!NullElementSetTest(SelfContextSI, NullElementSet) &&
			CoreKRSSelectInContext(SelfContextSI, TargetSI, EES)) {
			CopyElementFunction(SelfContextSI, HitContextSI);
			Found = true;
		}

		// 2. 系统内核知识库语境（与自身不同才查）。
		if (!Found && !NullElementSetTest(CoreContextSI, NullElementSet)) {
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			bool SameAsSelf = false;
			if (!NullElementSetTest(SelfContextSI, NullElementSet)) {
				Element PairSelect;
				NewOrderedPairFunction(EmptyElement, PairSelect);
				GetEleOrder(PairSelect, 0) |= SelfContextSI;
				GetEleOrder(PairSelect, 1) |= CoreContextSI;
				ElementEqualFunction(PairSelect, BoolElement);
				SameAsSelf = GetBoolElement(BoolElement);
				ReleaseElementFunction(EmptyElement, PairSelect);
			}
			if (!SameAsSelf && CoreKRSSelectInContext(CoreContextSI, TargetSI, EES)) {
				CopyElementFunction(CoreContextSI, HitContextSI);
				Found = true;
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
		}

		// 3. 自身登记项依赖链 DFS。
		if (!Found && !NullElementSetTest(SelfEntrySI, NullElementSet)) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element Visited;
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, Visited);
			Found = CoreKRSSelectQualityContextDFS(Dictionaries, SelfEntrySI,
				TargetSI, EES, Visited, HitContextSI, HitEntrySI);
			for (unsigned int midI = 0; midI < GetEleOrderSize(Visited); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(Visited, midI));
			}
			ReleaseElementFunction(EmptyElement, Visited);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		if (Found) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element Result;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, Result);
			GetEleOrder(Result, 0) &= HitContextSI;
			GetEleOrder(Result, 1) &= HitEntrySI;
			Range &= Result;
		}
		else {
			ReleaseElementFunction(EmptyElement, HitContextSI);
			ReleaseElementFunction(EmptyElement, HitEntrySI);
		}

		return true;
	}

	Map SelectCoreKRSQualityContext(&ElementOrderSet, &NullElementSet, SelectCoreKRSQualityContextFunction);

	// 登记表序列化流格式：
	//   v0（遗留）：[u32 登记数][u32 页容量][u32 扩容量][u32 保留容量]
	//               逐项 [u32 长, 登记超索引数据]。
	//   v2（现行）：登记数最高位置 1（0x80000000 标记），逐项在超索引后追加
	//               [u32 长, 启动信息记录数据]——各知识库启动信息（KRIR）并入
	//               管理字典序列化，不再以意向性对象链存储；空槽项记录长度为 0。
	bool CoreKRSDictionariesToDataFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_PageSize));

		unsigned int StreamLength = sizeof(unsigned int) * 4;
		unsigned int EntryNumber = 0;

		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex), NullElementSet)) {
				continue;
			}

			StreamLength += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex).Size
				+ sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo).Size;
			EntryNumber++;
		}

		GetUIntElement(UIntElement) = StreamLength;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 0) = EntryNumber | 0x80000000u;
		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 1) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_PageSize));
		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 2) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_ExpandSize));
		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 3) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_RetainSize));

		GetUIntElement(UIntElement) = sizeof(unsigned int) * 4;

		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex), NullElementSet)) {
				continue;
			}

			Element& SISlot = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
			Element& InfoSlot = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo);

			GetEleOrder(ParaPair, 0) |= SISlot;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);
			GetUIntElement(UIntElement) += sizeof(unsigned int) + SISlot.Size;

			if (InfoSlot.KeySpace != nullptr && InfoSlot.Size != 0) {
				GetEleOrder(ParaPair, 0) |= InfoSlot;
				GetEleOrder(ParaPair, 1) |= UIntElement;
				StreamPutElementFunction(ParaPair, Range);
				GetUIntElement(UIntElement) += sizeof(unsigned int) + InfoSlot.Size;
			}
			else {
				*(unsigned int*)(Range.KeySpace + GetUIntElement(UIntElement)) = 0;
				GetUIntElement(UIntElement) += sizeof(unsigned int);
			}
		}

		return true;
	}

	Map CoreKRSDictionariesToData(&CoreKRSDictionaries, &NullElementSet, CoreKRSDictionariesToDataFunction);

	bool DataToCoreKRSDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;

		unsigned int RawNumber = *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 0);
		// v2 流：登记数最高位为版本标记，逐项在超索引后追加启动信息记录。
		bool WithInfo = (RawNumber & 0x80000000u) != 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End))
			= RawNumber & 0x7FFFFFFFu;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 1);
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_ExpandSize))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 2);
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_RetainSize))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 3);

		unsigned int PageNumber = End / PageSize + ExpandSize;

		GetUIntElement(UIntElement) = PageNumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CoreKRSD_Order));

		GetUIntElement(UIntElement) = PageSize * CoreKRSD_OrderSize;
		for (midI = 0; midI < PageNumber; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI));
		}

		GetUIntElement(Offset) = sizeof(unsigned int) * 4;

		for (midI = 0; midI < End; midI++) {
			Element& SISlot = GetEleOrder(GetEleOrder(GetEleOrder(
				Range, CoreKRSD_Order), midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= Offset;
			StreamGetElementFunction(ParaPair, SISlot);

			GetUIntElement(Offset) += sizeof(unsigned int) + SISlot.Size;

			if (WithInfo) {
				unsigned int InfoSize = *(unsigned int*)(Domain.KeySpace + GetUIntElement(Offset));
				if (InfoSize != 0) {
					Element& InfoSlot = GetEleOrder(GetEleOrder(GetEleOrder(
						Range, CoreKRSD_Order), midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo);
					GetEleOrder(ParaPair, 0) |= Domain;
					GetEleOrder(ParaPair, 1) |= Offset;
					StreamGetElementFunction(ParaPair, InfoSlot);
					GetUIntElement(Offset) += sizeof(unsigned int) + InfoSize;
				}
				else {
					GetUIntElement(Offset) += sizeof(unsigned int);
				}
			}
		}

		return true;
	}

	Map DataToCoreKRSDictionaries(&StreamSet, &CoreKRSDictionaries, DataToCoreKRSDictionariesFunction);

	bool ReleaseCoreKRSDictionariesFunction(Element& Domain, Element& Range)
	{
		if (!CoreKRSDictionariesTest(Range, CoreKRSDictionaries)) {
			return false;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End));

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context));
			Element& DependOrder = GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_DependOrder);
			for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midK));
			}
			ReleaseElementFunction(EmptyElement, DependOrder);
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_BaseInformation));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CoreKRSD_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_RetainSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseCoreKRSDictionaries(&NullElementSet, &CoreKRSDictionaries, ReleaseCoreKRSDictionariesFunction);

	// ========== 核心KRS信息管理器（CoreKRSManager） ==========
	// 分页登记若干 {超索引, 动态库, 通用映射序} 项：超索引为登记键，
	// 动态库记录该项所依的动态链接库元素，通用映射序记录该项所用的通用映射序。
	// 结构与操作对齐 Solution_Manager 的 SolutionDictionariesManager。

	// 分页登记表寻址辅助（文件内使用，不在头文件导出）：
	// 取管理器第 Index 项、第 Slot 个子位置（CoreKRSM_SuperIndex/Dll/UMapOrder）。
	static Element& CoreKRSManagerSlot(Element& Manager, unsigned int Index, unsigned int Slot)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));

		return GetEleOrder(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Order), Index / PageSize),
			(Index % PageSize) * CoreKRSM_OrderSize + Slot);
	}

	// 取管理器参数位置的末尾标志（已登记项数）。
	static unsigned int CoreKRSManagerEnd(Element& Manager)
	{
		return GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_End));
	}

	bool CoreKRSManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, CoreKRSM_Order), ElementOrderSet)) {
					if (ElementOrderSetTest(GetEleOrder(Ele, CoreKRSM_Parameter), ElementOrderSet)) {
						if (GetEleOrderSize(GetEleOrder(Ele, CoreKRSM_Parameter)) == 5) {
							if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSM_Parameter), CoreKRSM_End), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSM_Parameter), CoreKRSM_PageSize), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSM_Parameter), CoreKRSM_ExpandSize), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSM_Parameter), CoreKRSM_RetainSize), UIntSet) &&
								UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRSM_Parameter), CoreKRSM_EmptyNumber), UIntSet)) {
								return true;
							}
						}
					}
				}
			}
		}

		return false;
	}

	Set CoreKRSManager(EmptyElement, CoreKRSManagerTest);

	bool NewCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		// 管理器 = [分页登记表 CoreKRSM_Order, 参数 CoreKRSM_Parameter]
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		// 参数 = [末尾, 页容量, 扩容量, 保留容量, 空位计数]；登记表暂为空，首次登录按扩容量建页。
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CoreKRSM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_EmptyNumber)) = 0;

		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map NewCoreKRSManager(&NullElementSet, &NullElementSet, NewCoreKRSManagerFunction);

	bool DictionariesConstructCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_PageSize));
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_ExpandSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_RetainSize));

		// 参数沿用超索引字典；登记表按字典末尾重新建页。
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End)) = End;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_PageSize)) = PageSize;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_ExpandSize)) = ExpandSize;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_RetainSize)) = RetainSize;

		unsigned int PageNumber = End / PageSize + ExpandSize;

		GetUIntElement(UIntElement) = PageNumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CoreKRSM_Order));

		GetUIntElement(UIntElement) = PageSize * CoreKRSM_OrderSize;

		unsigned int midI;
		for (midI = 0; midI < PageNumber; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Order), midI));
		}

		// 逐项拷贝登记键（超索引）；字典空位保留为空并计入空位计数，
		// 动态库与通用映射序留待后续装配（PutDll/PutUMap）。
		unsigned int EmptyNumber = 0;
		for (midI = 0; midI < End; midI++) {
			Element& SuperIndex = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);

			if (NullElementSetTest(SuperIndex, NullElementSet)) {
				EmptyNumber++;
				continue;
			}

			CopyElementFunction(SuperIndex, CoreKRSManagerSlot(Range, midI, CoreKRSM_SuperIndex));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_EmptyNumber)) = EmptyNumber;
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map DictionariesConstructCoreKRSManager(&CoreKRSDictionaries, &CoreKRSManager, DictionariesConstructCoreKRSManagerFunction);

	bool SelectCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = CoreKRSManagerEnd(GetEleOrder(Domain, 1));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			Element& SuperIndex = CoreKRSManagerSlot(GetEleOrder(Domain, 1), midI, CoreKRSM_SuperIndex);

			if (NullElementSetTest(SuperIndex, NullElementSet)) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= SuperIndex;
			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				return true;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectCoreKRSManager(&OrderedPairSet, &UIntSet, SelectCoreKRSManagerFunction);

	bool LoginCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectCoreKRSManagerFunction(ParaPair, UIntElement);

		// 重复登记：同一超索引已在管理器中。
		if (GetUIntElement(UIntElement) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_PageSize));

		unsigned int midI;

		// 登记表容量不足时按扩容量增页。
		if (GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)) == End / PageSize &&
			End % PageSize == 0) {
			Element ExpandUIntElement;
			NewUIntElementFunction(EmptyElement, ExpandUIntElement);

			Element NewOrder;

			GetUIntElement(ExpandUIntElement) = GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)) +
				GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_ExpandSize));
			UIntNewElementOrderFunction(ExpandUIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, CoreKRSM_Order), midI);
			}

			GetUIntElement(ExpandUIntElement) = PageSize * CoreKRSM_OrderSize;
			for (; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(ExpandUIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSM_Order));
			GetEleOrder(Range, CoreKRSM_Order) &= NewOrder;
		}

		// 登记新项：超索引深拷贝进末尾登记项的 SuperIndex 位置，动态库与通用映射序留空。
		CopyElementFunction(Domain, CoreKRSManagerSlot(Range, End, CoreKRSM_SuperIndex));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End))++;

		SortCoreKRSManagerFunction(EmptyElement, Range);

		return true;
	}

	Map LoginCoreKRSManager(&SuperIndexSet, &CoreKRSManager, LoginCoreKRSManagerFunction);

	bool LogoutCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectCoreKRSManagerFunction(ParaPair, UIntElement);

		// 未在登记：管理器中无该超索引。
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Index = GetUIntElement(UIntElement);

		// 释放该项的全部子位置（超索引、动态库、通用映射序），留下空位；空位由 Defragment 归拢。
		ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, Index, CoreKRSM_SuperIndex));
		ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, Index, CoreKRSM_Dll));
		ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, Index, CoreKRSM_KRSDictionaries));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_EmptyNumber))++;

		return true;
	}

	Map LogoutCoreKRSManager(&SuperIndexSet, &CoreKRSManager, LogoutCoreKRSManagerFunction);

	bool SortCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End));

		if (End == 0 || GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)) == 0) {
			return true;
		}

		unsigned int midI, midJ;
		bool SwapState, BreakState;

		// 冒泡排序：空位视为最小沉向前端，实有项按超索引升序排在后段；每项三个子位置一同交换。
		for (midI = 0; midI < End - 1; midI++) {
			BreakState = true;
			for (midJ = End - 1; midJ > midI; midJ--) {
				SwapState = false;

				if (!NullElementSetTest(CoreKRSManagerSlot(Range, midJ - 1, CoreKRSM_SuperIndex), NullElementSet)) {
					if (NullElementSetTest(CoreKRSManagerSlot(Range, midJ, CoreKRSM_SuperIndex), NullElementSet)) {
						SwapState = true;
					}
					else {
						GetEleOrder(ParaPair, 0) |= CoreKRSManagerSlot(Range, midJ, CoreKRSM_SuperIndex);
						GetEleOrder(ParaPair, 1) |= CoreKRSManagerSlot(Range, midJ - 1, CoreKRSM_SuperIndex);
						SuperIndexLessFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							SwapState = true;
						}
					}
				}

				if (SwapState) {
					SwapElementFunction(CoreKRSManagerSlot(Range, midJ, CoreKRSM_SuperIndex),
						CoreKRSManagerSlot(Range, midJ - 1, CoreKRSM_SuperIndex));
					SwapElementFunction(CoreKRSManagerSlot(Range, midJ, CoreKRSM_Dll),
						CoreKRSManagerSlot(Range, midJ - 1, CoreKRSM_Dll));
					SwapElementFunction(CoreKRSManagerSlot(Range, midJ, CoreKRSM_KRSDictionaries),
						CoreKRSManagerSlot(Range, midJ - 1, CoreKRSM_KRSDictionaries));
					BreakState = false;
				}
			}

			if (BreakState) {
				break;
			}
		}

		return true;
	}

	Map SortCoreKRSManager(&NullElementSet, &CoreKRSManager, SortCoreKRSManagerFunction);

	bool DefragmentCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_PageSize));

		if (End == 0 || GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)) == 0) {
			return true;
		}

		unsigned int midI, midJ = 0;

		// 空位压缩：非空登记项三子位置一并前移到书写位，腾空的尾部位置逐一释放。
		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(CoreKRSManagerSlot(Range, midI, CoreKRSM_SuperIndex), NullElementSet)) {
				continue;
			}

			if (midJ != midI) {
				SwapElementFunction(CoreKRSManagerSlot(Range, midI, CoreKRSM_SuperIndex),
					CoreKRSManagerSlot(Range, midJ, CoreKRSM_SuperIndex));
				SwapElementFunction(CoreKRSManagerSlot(Range, midI, CoreKRSM_Dll),
					CoreKRSManagerSlot(Range, midJ, CoreKRSM_Dll));
				SwapElementFunction(CoreKRSManagerSlot(Range, midI, CoreKRSM_KRSDictionaries),
					CoreKRSManagerSlot(Range, midJ, CoreKRSM_KRSDictionaries));
			}

			midJ++;
		}

		for (midI = midJ; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, midI, CoreKRSM_SuperIndex));
			ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, midI, CoreKRSM_Dll));
			ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, midI, CoreKRSM_KRSDictionaries));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End)) = midJ;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_EmptyNumber)) = 0;

		// 按保留页数回收多余页表。
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_RetainSize));
		unsigned int AimPageNumber = midJ / PageSize + RetainSize;

		if (GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)) > AimPageNumber) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			GetUIntElement(UIntElement) = AimPageNumber;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midK;
			for (midK = 0; midK < AimPageNumber; midK++) {
				GetEleOrder(NewOrder, midK) &= GetEleOrder(GetEleOrder(Range, CoreKRSM_Order), midK);
			}
			for (; midK < GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)); midK++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Order), midK));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSM_Order));
			GetEleOrder(Range, CoreKRSM_Order) &= NewOrder;
		}

		return true;
	}

	Map DefragmentCoreKRSManager(&NullElementSet, &CoreKRSManager, DefragmentCoreKRSManagerFunction);

	bool ReadCoreKRSManagerDllFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 0));

		if (Index >= CoreKRSManagerEnd(GetEleOrder(Domain, 1))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= CoreKRSManagerSlot(GetEleOrder(Domain, 1), Index, CoreKRSM_Dll);

		return true;
	}

	Map ReadCoreKRSManagerDll(&OrderedPairSet, &NullElementSet, ReadCoreKRSManagerDllFunction);

	bool GetCoreKRSManagerDllFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 0));

		if (Index >= CoreKRSManagerEnd(GetEleOrder(Domain, 1))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range &= CoreKRSManagerSlot(GetEleOrder(Domain, 1), Index, CoreKRSM_Dll);

		return true;
	}

	Map GetCoreKRSManagerDll(&OrderedPairSet, &NullElementSet, GetCoreKRSManagerDllFunction);

	bool PutCoreKRSManagerDllFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 0));

		if (Index >= CoreKRSManagerEnd(Range)) {
			Element ExcElement;
			throw ExcElement;
		}

		CoreKRSManagerSlot(Range, Index, CoreKRSM_Dll) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutCoreKRSManagerDll(&OrderedPairSet, &CoreKRSManager, PutCoreKRSManagerDllFunction);

	bool ReadCoreKRSManagerUMapFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 0));

		if (Index >= CoreKRSManagerEnd(GetEleOrder(Domain, 1))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= CoreKRSManagerSlot(GetEleOrder(Domain, 1), Index, CoreKRSM_KRSDictionaries);

		return true;
	}

	Map ReadCoreKRSManagerUMap(&OrderedPairSet, &NullElementSet, ReadCoreKRSManagerUMapFunction);

	bool GetCoreKRSManagerUMapFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 0));

		if (Index >= CoreKRSManagerEnd(GetEleOrder(Domain, 1))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range &= CoreKRSManagerSlot(GetEleOrder(Domain, 1), Index, CoreKRSM_KRSDictionaries);

		return true;
	}

	Map GetCoreKRSManagerUMap(&OrderedPairSet, &NullElementSet, GetCoreKRSManagerUMapFunction);

	bool PutCoreKRSManagerUMapFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 0));

		if (Index >= CoreKRSManagerEnd(Range)) {
			Element ExcElement;
			throw ExcElement;
		}

		CoreKRSManagerSlot(Range, Index, CoreKRSM_KRSDictionaries) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutCoreKRSManagerUMap(&OrderedPairSet, &CoreKRSManager, PutCoreKRSManagerUMapFunction);

	bool ReleaseCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		if (!CoreKRSManagerTest(Range, CoreKRSManager)) {
			return false;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End));

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, midI, CoreKRSM_SuperIndex));
			ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, midI, CoreKRSM_Dll));
			ReleaseElementFunction(EmptyElement, CoreKRSManagerSlot(Range, midI, CoreKRSM_KRSDictionaries));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CoreKRSM_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSM_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSM_Parameter), CoreKRSM_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseCoreKRSManager(&NullElementSet, &CoreKRSManager, ReleaseCoreKRSManagerFunction);

	// ===== 知识库基础信息 / 符号表实例桥接 =====

	// 辅助：在指定语境中读取意向性对象（返回读视图，调用方用完 ZeroElementFunction 解绑）。
	// 先按语境 SI 找 SubEES searcher 并 Select 探测目标是否注册（UINT_MAX=未注册），
	// 命中才 Read——避免对不含目标的语境触发 first-chance 异常中断。
	static bool CoreKRSReadContextObject(Element& ContextSI, Element& TargetSuperIndex,
		Element& EES, Element& Object)
	{
		using namespace EES_Base_Struct;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element PairSelect;
		NewOrderedPairFunction(EmptyElement, PairSelect);

		Element SearcherEle;
		unsigned int SubEESNumber = GetEleOrder(EES, EESSubEES).Size / sizeof(Element);
		for (unsigned int midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(PairSelect, 0) |= ContextSI;
			GetEleOrder(PairSelect, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(EES, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(PairSelect, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SearcherEle |= GetEleOrder(GetEleOrder(GetEleOrder(EES, EESSubEES), midI), SubEESEle);
				break;
			}
		}
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, PairSelect);

		if (NullElementSetTest(SearcherEle, NullElementSet)) {
			return false;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element SelectResult;
		NewUIntElementFunction(EmptyElement, SelectResult);

		GetEleOrder(ParaPair, 0) |= TargetSuperIndex;
		GetEleOrder(ParaPair, 1) |= SearcherEle;
		SelectSuperIndexSubEESFunction(ParaPair, SelectResult);

		bool Found = GetUIntElement(SelectResult) != UINT_MAX;
		if (Found) {
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= TargetSuperIndex;
			GetEleOrder(ParaOrder, 2) |= EES;
			ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}
		ReleaseElementFunction(EmptyElement, SelectResult);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ZeroElementFunction(EmptyElement, SearcherEle);
		return Found;
	}

	// 辅助：登记项自身语境（视图，用完 Zero）。
	static bool CoreKRSReadSelfContext(Element& Dictionaries, Element& EntrySI, Element& Context)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetEleOrder(ParaPair, 0) |= EntrySI;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		ReadCoreKRSDictionariesContextFunction(ParaPair, Context);
		ReleaseElementFunction(EmptyElement, ParaPair);
		return !NullElementSetTest(Context, NullElementSet);
	}

	// 读基础信息实例的 CoreKRSElementTable 槽，输出符号表实例超索引（拷贝）。
	// Domain={KRSOffset UInt, 字典, 登记超索引, EES}。
	bool CoreKRSReadBaseInformationElementTableFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BaseInfoSI;
		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 2);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		ReadCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI);
		if (NullElementSetTest(BaseInfoSI, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element Context;
		if (!CoreKRSReadSelfContext(GetEleOrder(Domain, 1), GetEleOrder(Domain, 2), Context)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element Object;
		if (!CoreKRSReadContextObject(Context, BaseInfoSI, GetEleOrder(Domain, 3), Object)) {
			ZeroElementFunction(EmptyElement, Context);
			Element ExcElement;
			throw ExcElement;
		}
		ZeroElementFunction(EmptyElement, Context);
		ZeroElementFunction(EmptyElement, BaseInfoSI);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Domain, 0)) + IntentionalitySuperIndex::CoreKRSElementTable;
		Element Quality;
		UIntToSuperIndexFunction(UIntElement, Quality);

		GetEleOrder(ParaPair, 0) |= Quality;
		GetEleOrder(ParaPair, 1) |= Object;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, Quality);
			ZeroElementFunction(EmptyElement, Object);
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(ParaPair, 0) |= UIntElement;
		GetEleOrder(ParaPair, 1) |= Object;
		Element TableSI;
		ReadIntentionalityObjectFunction(ParaPair, TableSI);
		CopyElementFunction(TableSI, Range);
		ZeroElementFunction(EmptyElement, TableSI);

		ReleaseElementFunction(EmptyElement, Quality);
		ZeroElementFunction(EmptyElement, Object);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map CoreKRSReadBaseInformationElementTable(&ElementOrderSet, &NullElementSet,
		CoreKRSReadBaseInformationElementTableFunction);

	// 读基础信息实例的 CoreKRSMapTable 槽，输出映射符号表实例超索引（拷贝）。
	// Domain={KRSOffset UInt, 字典, 登记超索引, EES}。
	bool CoreKRSReadBaseInformationMapTableFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BaseInfoSI;
		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 2);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		ReadCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI);
		if (NullElementSetTest(BaseInfoSI, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element Context;
		if (!CoreKRSReadSelfContext(GetEleOrder(Domain, 1), GetEleOrder(Domain, 2), Context)) {
			ZeroElementFunction(EmptyElement, BaseInfoSI);
			Element ExcElement;
			throw ExcElement;
		}

		Element Object;
		if (!CoreKRSReadContextObject(Context, BaseInfoSI, GetEleOrder(Domain, 3), Object)) {
			ZeroElementFunction(EmptyElement, Context);
			ZeroElementFunction(EmptyElement, BaseInfoSI);
			Element ExcElement;
			throw ExcElement;
		}
		ZeroElementFunction(EmptyElement, Context);
		ZeroElementFunction(EmptyElement, BaseInfoSI);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Domain, 0)) + IntentionalitySuperIndex::CoreKRSMapTable;
		Element Quality;
		UIntToSuperIndexFunction(UIntElement, Quality);

		GetEleOrder(ParaPair, 0) |= Quality;
		GetEleOrder(ParaPair, 1) |= Object;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, Quality);
			ZeroElementFunction(EmptyElement, Object);
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(ParaPair, 0) |= UIntElement;
		GetEleOrder(ParaPair, 1) |= Object;
		Element TableSI;
		ReadIntentionalityObjectFunction(ParaPair, TableSI);
		CopyElementFunction(TableSI, Range);
		ZeroElementFunction(EmptyElement, TableSI);

		ReleaseElementFunction(EmptyElement, Quality);
		ZeroElementFunction(EmptyElement, Object);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map CoreKRSReadBaseInformationMapTable(&ElementOrderSet, &NullElementSet,
		CoreKRSReadBaseInformationMapTableFunction);

	// 读符号表实例 CannedData 流重建 DllElementManager 并按 WinDll 重解析全部符号。
	// Domain={KRSOffset UInt, 字典, 登记超索引, EES, WinDll, 符号表实例SI}。
	bool CoreKRSLoadElementTableFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Context;
		if (!CoreKRSReadSelfContext(GetEleOrder(Domain, 1), GetEleOrder(Domain, 2), Context)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element Object;
		if (!CoreKRSReadContextObject(Context, GetEleOrder(Domain, 5), GetEleOrder(Domain, 3), Object)) {
			ZeroElementFunction(EmptyElement, Context);
			Element ExcElement;
			throw ExcElement;
		}
		ZeroElementFunction(EmptyElement, Context);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Domain, 0)) + IntentionalitySuperIndex::CannedData;
		Element Quality;
		UIntToSuperIndexFunction(UIntElement, Quality);

		GetEleOrder(ParaPair, 0) |= Quality;
		GetEleOrder(ParaPair, 1) |= Object;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, Quality);
			ZeroElementFunction(EmptyElement, Object);
			Element ExcElement;
			throw ExcElement;
		}

		// CannedData 质料（流视图）→ DataTo 重建 DEM。
		Element DataStream;
		GetEleOrder(ParaPair, 0) |= UIntElement;
		GetEleOrder(ParaPair, 1) |= Object;
		ReadIntentionalityObjectFunction(ParaPair, DataStream);

		NewDllElementManagerFunction(EmptyElement, Range);
		DataToDllElementManagerFunction(DataStream, Range);
		ZeroElementFunction(EmptyElement, DataStream);
		ZeroElementFunction(EmptyElement, Object);

		// 挂接 DLL 并逐符号重解析（GetProcAddress）。
		SetDllElementManagerDllFunction(GetEleOrder(Domain, 4), Range);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, DEM_Parameter), DEM_End));
		for (unsigned int midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_Information);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_ElementCategory);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, DEM_Dll);
			GetElementFromWinDllFunction(ParaOrder, GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_Element));
		}

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, Quality);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map CoreKRSLoadElementTable(&ElementOrderSet, &NullElementSet, CoreKRSLoadElementTableFunction);

	// 将 DllElementManager 清单写回符号表实例对象 CannedData 槽并落回语境。
	// Domain={KRSOffset UInt, 字典, 登记超索引, EES, 符号表实例SI, DEM}。
	bool CoreKRSSaveElementTableFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element DataStream;
		DllElementManagerToDataFunction(GetEleOrder(Domain, 5), DataStream);

		Element Context;
		if (!CoreKRSReadSelfContext(GetEleOrder(Domain, 1), GetEleOrder(Domain, 2), Context)) {
			ReleaseElementFunction(EmptyElement, DataStream);
			Element ExcElement;
			throw ExcElement;
		}

		Element Object;
		if (!CoreKRSReadContextObject(Context, GetEleOrder(Domain, 4), GetEleOrder(Domain, 3), Object)) {
			ZeroElementFunction(EmptyElement, Context);
			ReleaseElementFunction(EmptyElement, DataStream);
			Element ExcElement;
			throw ExcElement;
		}

		// 对象变异需拥有副本（视图变异会破坏 SubEES 共享存储）。
		Element ObjectCopy;
		CopyElementFunction(Object, ObjectCopy);
		ZeroElementFunction(EmptyElement, Object);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Domain, 0)) + IntentionalitySuperIndex::CannedData;
		Element Quality;
		UIntToSuperIndexFunction(UIntElement, Quality);

		GetEleOrder(ParaPair, 0) |= Quality;
		GetEleOrder(ParaPair, 1) |= ObjectCopy;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			// 无 CannedData 槽：追加新序偶再填质料。
			AddIntentionalityObjectFunction(Quality, ObjectCopy);
			GetEleOrder(ParaPair, 0) |= Quality;
			GetEleOrder(ParaPair, 1) |= ObjectCopy;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);
		}

		// 替换质料：释放旧流后转移新流所有权。
		Element& Material = GetEleOrder(GetEleOrder(GetEleOrder(ObjectCopy, 0), GetUIntElement(UIntElement)), 1);
		ReleaseElementFunction(EmptyElement, Material);
		Material &= DataStream;

		// 写回语境。
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		GetEleOrder(ParaOrder, 0) |= Context;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 4);
		GetEleOrder(ParaOrder, 2) |= ObjectCopy;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, 3));

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, Quality);
		ReleaseElementFunction(EmptyElement, ObjectCopy);
		ZeroElementFunction(EmptyElement, Context);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map CoreKRSSaveElementTable(&ElementOrderSet, &NullElementSet, CoreKRSSaveElementTableFunction);
}