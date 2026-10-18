#include"CoreKRS_Manager.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Language/h.cpp/All_Language.h"

#include"CoreKRSLib_MapManager.h"
#include"CoreKRSLib_WinMapManager.h"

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

		// 释放该登记项的超索引数据，留下空位；空位由 Defragment 归拢。
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRSD_Order), GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));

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
			}

			midJ++;
		}

		for (midI = midJ; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CoreKRSD_Order), midI / PageSize),
				(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));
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

		// 流结构：[登记数, 页容量, 扩容量, 保留容量]，随后逐项[长度, 超索引数据]。
		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex), NullElementSet)) {
				continue;
			}

			StreamLength += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex).Size;
			EntryNumber++;
		}

		GetUIntElement(UIntElement) = StreamLength;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 0) = EntryNumber;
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

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex).Size;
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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRSD_Parameter), CoreKRSD_End))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 0);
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
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= Offset;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, CoreKRSD_Order), midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex));

			GetUIntElement(Offset) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(
					Range, CoreKRSD_Order), midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex).Size;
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
}