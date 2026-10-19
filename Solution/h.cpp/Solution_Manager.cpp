#include"Solution_Manager.h"

#include"Language/h.cpp/Stream_Base.h"
#include"ESM_Manage/h.cpp/SubEES_8Bit.h"
#include"Solution.h"
#include"SolutionFactory.h"
#include"Solution_Language.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	bool SolutionInformationManagerTest(Element& Ele, Set& S)
	{
		using namespace SolutionInformationManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, SIM_SuperIndex), SuperIndexSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, SIM_SLMSuperIndex), SuperIndexSet)) {
					return true;
				}
			}
		}
		return false;
	}

	Set SolutionInformationManager(EmptyElement, SolutionInformationManagerTest);

	bool NewSolutionInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = SIM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewSolutionInformationManager(&NullElementSet, &NullElementSet, NewSolutionInformationManagerFunction);

	bool SetSolutionInformationManagerSuperIndexFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, SIM_SuperIndex), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SIM_SuperIndex));
		}

		CopyElementFunction(Domain, GetEleOrder(Range, SIM_SuperIndex));

		return true;
	}

	Map SetSolutionInformationManagerSuperIndex(&SuperIndexSet, &SolutionInformationManager, SetSolutionInformationManagerSuperIndexFunction);

	bool GetSolutionInformationManagerSuperIndexFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		CopyElementFunction(GetEleOrder(Domain, SIM_SuperIndex), Range);

		return true;
	}

	Map GetSolutionInformationManagerSuperIndex(&SolutionInformationManager, &NullElementSet, GetSolutionInformationManagerSuperIndexFunction);

	bool ReleaseSolutionInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SIM_SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionInformationManager(&NullElementSet, &SolutionInformationManager, ReleaseSolutionInformationManagerFunction);

	bool SolutionInformationDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionInformationDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SID_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SID_Parameter)) == 4) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SID_Parameter), SID_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SID_Parameter), SID_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SID_Parameter), SID_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SID_Parameter), SID_RetainSize), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set SolutionInformationDictionaries(EmptyElement, SolutionInformationDictionariesTest);

	bool NewSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SID_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber)) = 0;

		return true;
	}

	Map NewSolutionInformationDictionaries(&NullElementSet, &NullElementSet, NewSolutionInformationDictionariesFunction);

	bool SelectSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SID_Parameter), SID_PageSize));

		unsigned int midAddress, Start, End;
		unsigned int midI;

		Start = 0;
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SID_Parameter), SID_End));

		while (1) {
			if (Start >= End) {
				break;
			}

			midAddress = (Start + End) / 2;

			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SID_Order), midAddress / PageSize), (midAddress % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {

				if (midAddress != 0) {
					for (midI = midAddress - 1; midI >= Start; midI--) {
						if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Domain, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
							GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
							GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Domain, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
							ElementEqualFunction(ParaPair, BoolElement);
							if (GetBoolElement(BoolElement)) {
								GetUIntElement(Range) = midI;
								return true;
							}
							SuperIndexLessFunction(ParaPair, BoolElement);
							if (GetBoolElement(BoolElement)) {
								End = midI;
							}
							break;
						}
					}
					if (End == midI) {
						continue;
					}
				}
				for (midI = midAddress + 1; midI < End; midI++) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Domain, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
						ElementEqualFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return true;
						}
						SuperIndexGreaterFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							Start = midAddress + 1;
						}
						break;
					}
				}
				if (Start == midAddress + 1) {
					continue;
				}
				else {
					break;
				}
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SID_Order), midAddress / PageSize), (midAddress % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midAddress;
				return true;
			}
			else {
				SuperIndexLessFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					End = midAddress;
				}
				else {
					Start = midAddress + 1;
				}
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectSolutionInformationDictionaries(&OrderedPairSet, &UIntSet, SelectSolutionInformationDictionariesFunction);

	bool LoginSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element AddressElement;
		NewUIntElementFunction(EmptyElement, AddressElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionInformationDictionariesFunction(ParaPair, AddressElement);

		if (GetUIntElement(AddressElement) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));

		unsigned int midI;

		if (GetEleOrderSize(GetEleOrder(Range, SID_Order)) == End / PageSize &&
			End % PageSize == 0) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;

			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, SID_Order)) +
				GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_ExpandSize));
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SID_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SID_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize * SID_OrderSize;
			for (; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_Order));
			GetEleOrder(Range, SID_Order) &= NewOrder;

		}

		NewSolutionInformationManagerFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SID_Order), End / PageSize), (End % PageSize) * SID_OrderSize + SID_Information));

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SID_Order), End / PageSize), (End % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End))++;

		SortSolutionInformationDictionariesFunction(EmptyElement, Range);

		return true;
	}

	Map LoginSolutionInformationDictionaries(&SuperIndexSet, &SolutionInformationDictionaries, LoginSolutionInformationDictionariesFunction);

	bool LogoutSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionInformationDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));

		ReleaseSolutionInformationManagerFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SID_Order), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SID_OrderSize + SID_Information));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber))++;

		return true;
	}

	Map LogoutSolutionInformationDictionaries(&SuperIndexSet, &SolutionInformationDictionaries, LogoutSolutionInformationDictionariesFunction);

	bool SortSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End));

		unsigned int midI, midJ;

		bool SwapState;
		bool BreakState;

		if (End == 0) {
			return true;
		}

		for (midI = 0; midI < End - 1; midI++) {
			BreakState = true;
			for (midJ = End - 1; midJ > midI; midJ--) {
				SwapState = false;
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), midJ / PageSize), (midJ % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
						SwapState = true;
					}
					else{
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), midJ / PageSize), (midJ % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
						SuperIndexLessFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							SwapState = true;
						}
					}
				}
				if (SwapState) {
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), midJ / PageSize), (midJ % PageSize) * SID_OrderSize + SID_Information),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SID_OrderSize + SID_Information));
					BreakState = false;
				}
			}

			if (BreakState) {
				break;
			}
		}

		return true;
	}

	Map SortSolutionInformationDictionaries(&NullElementSet, &SolutionInformationDictionaries, SortSolutionInformationDictionariesFunction);

	bool RetainSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		unsigned int AimEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End))
			- GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_RetainSize));

		if (AimEnd / PageSize + RetainSize < GetEleOrderSize(GetEleOrder(Range, SID_Order))) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			GetUIntElement(UIntElement) = AimEnd / PageSize + RetainSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;

			for (midI = 0; midI < AimEnd / PageSize + RetainSize; midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SID_Order), midI);
			}

			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, SID_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Order), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_Order));
			GetEleOrder(Range, SID_Order) &= NewOrder;
		}
		
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End)) -=
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber)) = 0;

		return true;
	}

	Map RetainSolutionInformationDictionaries(&NullElementSet, &SolutionInformationDictionaries, RetainSolutionInformationDictionariesFunction);

	bool SolutionInformationDictionariesToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SID_Parameter), SID_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SID_Parameter), SID_PageSize));

		unsigned int StreamLength;
		StreamLength = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex), NullElementSet)) {
				continue;
			}

			StreamLength += GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex).Size;
			StreamLength += sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = StreamLength;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = End - GetUIntElement(GetEleOrder(GetEleOrder(
			Domain, SID_Parameter), SID_EmptyNumber));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex), NullElementSet)) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex).Size;
		}

		return true;
	}

	Map SolutionInformationDictionariesToData(&SolutionInformationDictionaries, &NullElementSet, SolutionInformationDictionariesToDataFunction);

	bool DataConstructSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int End = *(unsigned int*)Domain.KeySpace;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_ExpandSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End)) = End;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber)) = 0;

		unsigned int PageEnd = End / PageSize + ExpandSize;

		GetUIntElement(UIntElement) = PageEnd;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SID_Order));

		unsigned int midI;

		GetUIntElement(UIntElement) = PageSize * SID_OrderSize;
		for (midI = 0; midI < PageEnd; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SID_Order), midI));
		}

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < End; midI++) {
			NewSolutionInformationManagerFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information));

			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex));

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SID_Order), midI / PageSize), (midI & PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex).Size;
		}

		return true;
	}

	Map DataConstructSolutionInformationDictionaries(&StreamSet, &SolutionInformationDictionaries, DataConstructSolutionInformationDictionariesFunction);

	bool ReleaseSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_SuperIndex));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End));

		unsigned int midI;
		
		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
				continue;
			}

			ReleaseSolutionInformationManagerFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SID_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionInformationDictionaries(&NullElementSet, &SolutionInformationDictionaries, ReleaseSolutionInformationDictionariesFunction);

	bool SolutionLanguageExplainManagerDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SLEMD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SLEMD_Parameter)) == 1) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLEMD_Parameter), SLEMD_End), UIntSet)) {
							return true;
						}
					}
				}
			}
			return true;
		}

		return false;
	}

	Set SolutionLanguageExplainManagerDictionaries(EmptyElement, SolutionLanguageExplainManagerDictionariesTest);

	bool NewSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLEMD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLEMD_Parameter), SLEMD_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLEMD_Parameter), SLEMD_End)) = 0;

		return false;
	}

	Map NewSolutionLanguageExplainManagerDictionaries(&NullElementSet, &NullElementSet, NewSolutionLanguageExplainManagerDictionariesFunction);

	bool ConstructSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SID_Parameter), SID_End));
		unsigned int SIDPageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SID_Parameter), SID_PageSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLEMD_Parameter), SLEMD_End)) = End;

		GetUIntElement(UIntElement) = End * SLEMD_OrderSize;
		
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLEMD_Order));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			// The SLEMD key is the solution super-index (SIM_SuperIndex), not the
			// whole SIM element.
			CopyElementFunction(
				GetEleOrder(
					GetEleOrder(
						GetEleOrder(
							GetEleOrder(Domain, SID_Order),
							midI / SIDPageSize),
						(midI % SIDPageSize) * SID_OrderSize + SID_Information),
					SIM_SuperIndex),
				GetEleOrder(GetEleOrder(Range, SLEMD_Order), midI * SLEMD_OrderSize + SLEMD_SuperIndex));
		}

		return true;
	}

	Map ConstructSolutionLanguageExplainManagerDictionaries(&SolutionInformationDictionaries, &SolutionLanguageExplainManagerDictionaries, ConstructSolutionLanguageExplainManagerDictionariesFunction);

	bool SelectSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), SLEMD_Order)) / SLEMD_OrderSize;

		unsigned int Start = 0;
		unsigned int MidAddress;

		while (1) {
			if (Start >= End) {
				break;
			}

			MidAddress = (Start + End) / 2;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLEMD_Order), MidAddress * SLEMD_OrderSize + SLEMD_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = MidAddress;
				return true;
			}
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = MidAddress;
			}
			else {
				Start = MidAddress + 1;
			}
		}

		return true;
	}

	Map SelectSolutionLanguageExplainManagerDictionaries(&OrderedPairSet, &UIntSet, SelectSolutionLanguageExplainManagerDictionariesFunction);

	bool ReadSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), SLEMD_Order)) / SLEMD_OrderSize){
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLEMD_Order), GetUIntElement(GetEleOrder(Domain, 0)) * SLEMD_OrderSize + SLEMD_Manager);

		return true;
	}

	Map ReadSolutionLanguageExplainManagerDictionaries(&OrderedPairSet, &NullElementSet, ReadSolutionLanguageExplainManagerDictionariesFunction);

	bool GetSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), SLEMD_Order)) / SLEMD_OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLEMD_Order), GetUIntElement(GetEleOrder(Domain, 0)) * SLEMD_OrderSize + SLEMD_Manager);

		return true;
	}

	Map GetSolutionLanguageExplainManagerDictionaries(&OrderedPairSet, &NullElementSet, GetSolutionLanguageExplainManagerDictionariesFunction);

	bool PutSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(Range, SLEMD_Order)) / SLEMD_OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, SLEMD_Order), GetUIntElement(GetEleOrder(Domain, 0)) * SLEMD_OrderSize + SLEMD_Manager) &=
			GetEleOrder(Domain, 1);

		return true;
	}

	Map PutSolutionLanguageExplainManagerDictionaries(&OrderedPairSet, &SolutionLanguageExplainManagerDictionaries, PutSolutionLanguageExplainManagerDictionariesFunction);

	bool DestructSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		unsigned int End = GetEleOrderSize(GetEleOrder(Range, SLEMD_Order));
		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLEMD_Order), midI * SLEMD_OrderSize + SLEMD_SuperIndex));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLEMD_Order));

		return true;
	}

	Map DestructSolutionLanguageExplainManagerDictionaries(&NullElementSet, &SolutionLanguageExplainManagerDictionaries, DestructSolutionLanguageExplainManagerDictionariesFunction);

	bool ReleaseSolutionLanguageExplainManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManagerDictionaries_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLEMD_Parameter), SLEMD_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLEMD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageExplainManagerDictionaries(&NullElementSet, &SolutionLanguageExplainManagerDictionaries, ReleaseSolutionLanguageExplainManagerDictionariesFunction);

	bool SolutionDictionariesManagerTest(Element& Ele, Set& S)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SDM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SDM_Parameter)) == 5) {
						return true;
					}
				}
			}
		}

		return false;
	}

	Set SolutionDictionariesManager(EmptyElement, SolutionDictionariesManagerTest);

	bool NewSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SDM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber)) = 0;

		return true;
	}

	Map NewSolutionDictionariesManager(&NullElementSet, &NullElementSet, NewSolutionDictionariesManagerFunction);

	bool SelectSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Parameter), SDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Parameter), SDM_End));

		unsigned int Start = 0;

		unsigned int MidAddress;

		unsigned int midI;

		bool LessState, GreaterState;

		while (1) {
			if (Start >= End) {
				break;
			}

			MidAddress = (Start + End) / 2;

			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SDM_Order), MidAddress / PageSize), (MidAddress % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
				if (MidAddress != 0) {
					LessState = false;
					for (midI = MidAddress - 1; midI >= Start; midI--) {
						if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Domain, 1), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
							GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
							GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Domain, 1), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex);
							ElementEqualFunction(ParaPair, BoolElement);
							if (GetBoolElement(BoolElement)) {
								GetUIntElement(Range) = midI;
								return true;
							}
							SuperIndexLessFunction(ParaPair, BoolElement);
							if (GetBoolElement(BoolElement)) {
								LessState = true;
							}
							break;
						}
					}
					if (LessState) {
						End = MidAddress;
						continue;
					}
				}
				GreaterState = false;
				for (midI = MidAddress + 1; midI < End; midI++) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Domain, 1), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex);
						ElementEqualFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return true;
						}
						SuperIndexLessFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GreaterState = false;
						}
						break;
					}
				}
				if (GreaterState) {
					Start = MidAddress + 1;
					continue;
				}
				break;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SDM_Order), MidAddress / PageSize), (MidAddress % PageSize) * SDM_OrderSize + SDM_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = MidAddress;
				return true;
			}
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = MidAddress;
			}
			else {
				Start = MidAddress + 1;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectSolutionDictionariesManager(&OrderedPairSet, &UIntSet, SelectSolutionDictionariesManagerFunction);

	bool ReadSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Parameter), SDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Parameter), SDM_PageSize));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Order), Address / PageSize), (Address % PageSize) * SDM_OrderSize + SDM_Dictionaries);

		return true;
	}

	Map ReadSolutionDictionariesManagerDictionaries(&OrderedPairSet, &NullElementSet, ReadSolutionDictionariesManagerDictionariesFunction);

	bool GetSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 1)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SDM_Parameter), SDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SDM_Parameter), SDM_PageSize));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SDM_Order), Address / PageSize), (Address % PageSize) * SDM_OrderSize + SDM_Dictionaries);

		return true;
	}

	Map GetSolutionDictionariesManagerDictionaries(&OrderedPairSet, &NullElementSet, GetSolutionDictionariesManagerDictionariesFunction);

	bool PutSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 1)) >= GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));

		GetEleOrder(GetEleOrder(GetEleOrder(Range, SDM_Order), Address / PageSize), (Address % PageSize)* SDM_OrderSize + SDM_Dictionaries);

		return true;
	}

	Map PutSolutionDictionariesManagerDictionaries(&OrderedPairSet, &SolutionDictionariesManager, PutSolutionDictionariesManagerDictionariesFunction);

	bool ReadSolutionDictionariesManagerSolutionManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Parameter), SDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Parameter), SDM_PageSize));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SDM_Order), Address / PageSize), (Address % PageSize) * SDM_OrderSize + SDM_Manager);

		return true;
	}

	Map ReadSolutionDictionariesManagerSolutionManager(&OrderedPairSet, &NullElementSet, ReadSolutionDictionariesManagerSolutionManagerFunction);

	bool GetSolutionDictionariesManagerSolutionManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 1)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SDM_Parameter), SDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SDM_Parameter), SDM_PageSize));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SDM_Order), Address / PageSize), (Address % PageSize) * SDM_OrderSize + SDM_Manager);

		return true;
	}

	Map GetSolutionDictionariesManagerSolutionManager(&OrderedPairSet, &NullElementSet, GetSolutionDictionariesManagerSolutionManagerFunction);

	bool PutSolutionDictionariesManagerSolutionManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 1)) >= GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));

		GetEleOrder(GetEleOrder(GetEleOrder(Range, SDM_Order), Address / PageSize), (Address % PageSize) * SDM_OrderSize + SDM_Dictionaries);

		return true;
	}

	Map PutSolutionDictionariesManagerSolutionManager(&OrderedPairSet, &SolutionDictionariesManager, PutSolutionDictionariesManagerSolutionManagerFunction);

	bool LoginSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionDictionariesManagerFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));

		if (End % PageSize == 0 && GetEleOrderSize(GetEleOrder(Range, SDM_Order)) == End / PageSize) {
			Element NewOrder;

			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(
				Range, SDM_Parameter), SDM_ExpandSize)) + GetEleOrderSize(GetEleOrder(Range, SDM_Order));
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SDM_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SDM_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize * SDM_OrderSize;

			for (midI; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SDM_Order));
			GetEleOrder(Range, SDM_Order) &= NewOrder;
		}

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, SDM_Order), End / PageSize), (End % PageSize) * SDM_OrderSize + SDM_SuperIndex));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End))++;

		SortSolutionDictionariesManagerFunction(EmptyElement, Range);

		return true;
	}

	Map LoginSolutionDictionariesManager(&SuperIndexSet, &SolutionDictionariesManager, LoginSolutionDictionariesManagerFunction);

	bool LogoutSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionDictionariesManagerFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SDM_Order),
			GetUIntElement(UIntElement) / PageSize),
			(GetUIntElement(UIntElement) % PageSize * SDM_OrderSize + SDM_SuperIndex)));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber))++;

		return true;
	}

	Map LogoutSolutionDictionariesManager(&SuperIndexSet, &SolutionDictionariesManager, LogoutSolutionDictionariesManagerFunction);

	bool SortSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ;
		bool SwapState;
		bool BreakState;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End));

		for (midI = 1; midI < End; midI++) {
			BreakState = true;
			for (midJ = End - 1; midJ >= midI; midJ--) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SDM_Order), midJ / PageSize), (midJ % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SDM_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
						SwapState = true;
					}
					else {
						SwapState = false;
					}
				}
				else {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SDM_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SDM_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SDM_OrderSize + SDM_SuperIndex);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SDM_Order), midJ / PageSize), (midJ % PageSize) * SDM_OrderSize + SDM_SuperIndex);
						SuperIndexLessFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							SwapState = true;
						}
						else {
							SwapState = false;
						}
					}
					else {
						SwapState = false;
					}
				}
				if (SwapState) {
					BreakState = true;

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SDM_Order), midJ / PageSize), (midJ % PageSize) * SDM_OrderSize + SDM_SuperIndex),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SDM_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SDM_OrderSize + SDM_SuperIndex));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SDM_Order), midJ / PageSize), (midJ % PageSize) * SDM_OrderSize + SDM_Dictionaries),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SDM_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SDM_OrderSize + SDM_Dictionaries));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SDM_Order), midJ / PageSize), (midJ % PageSize) * SDM_OrderSize + SDM_Manager),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SDM_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SDM_OrderSize + SDM_Manager));
					
				}
			}
			if (BreakState) {
				break;
			}
		}

		return true;
	}

	Map SortSolutionDictionariesManager(&NullElementSet, &SolutionDictionariesManager, SortSolutionDictionariesManagerFunction);

	bool DefragmentSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		return true;
	}

	Map DefragmentSolutionDictionariesManager(&NullElementSet, &SolutionDictionariesManager, DefragmentSolutionDictionariesManagerFunction);

	bool RetainSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End));

		unsigned int Offset = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber));
		unsigned int AimSize = End - Offset;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End)) = AimSize;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber)) = 0;

		unsigned int AimPageNumber = AimSize / PageSize +
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_RetainSize));

		if (GetEleOrderSize(GetEleOrder(Range, SDM_Order)) > AimPageNumber) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;

			GetUIntElement(UIntElement) = AimPageNumber;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(NewOrder); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SDM_Order), midI);
			}
			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, SDM_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Order), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SDM_Order));

			GetEleOrder(Range, SDM_Order) &= NewOrder;
		}

		return true;
	}

	Map RetainSolutionDictionariesManager(&NullElementSet, &SolutionDictionariesManager, RetainSolutionDictionariesManagerFunction);

	bool SolutionDictionariesManagerToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_PageSize));

		unsigned int StreamLength = 0;
		StreamLength += sizeof(unsigned int) * 4;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_End)); midI++) {
			StreamLength += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex).Size;
		}

		GetUIntElement(UIntElement) = StreamLength;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 0) = 
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_End));
		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 1) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_PageSize));
		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 2) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_ExpandSize));
		*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 3) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_RetainSize));

		GetUIntElement(Offset) = sizeof(unsigned int) * 4;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SDM_Parameter), SDM_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex);
			GetEleOrder(ParaPair, 1) |= Offset;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(Offset) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex).Size;
		}

		return true;
	}

	Map SolutionDictionariesManagerToData(&SolutionDictionariesManager, &NullElementSet, SolutionDictionariesManagerToDataFunction);

	bool DataToSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI, midJ;
		unsigned int OrderSize;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 0);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 1);
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_ExpandSize))
			= *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 2);
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_RetainSize)) = *(unsigned int*)(Domain.KeySpace + sizeof(unsigned int) * 3);

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber)) = 0;

		OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End)) / PageSize + ExpandSize;

		GetUIntElement(UIntElement) = OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SDM_Order));

		GetUIntElement(UIntElement) = PageSize * SDM_OrderSize;
		for (midI = 0; midI < OrderSize; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SDM_Order), midI));
		}

		GetUIntElement(Offset) = sizeof(unsigned int) * 4;

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= Offset;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex));

			GetUIntElement(Offset) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex).Size;
		}

		return true;
	}

	Map DataToSolutionDictionariesManager(&StreamSet, &SolutionDictionariesManager, DataToSolutionDictionariesManagerFunction);

	bool ReleaseSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
				continue;
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SDM_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SDM_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SDM_Parameter), SDM_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SDM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionDictionariesManager(&NullElementSet, &SolutionDictionariesManager, ReleaseSolutionDictionariesManagerFunction);
}