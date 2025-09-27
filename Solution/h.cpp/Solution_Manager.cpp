#include"Solution_Manager.h"
#include"Language/h.cpp/Stream_Base.h"
#include"ESM_Manage/h.cpp/SubEES_8Bit.h"

namespace Q_A {
	bool SolutionInformationManagerTest(Element& Ele, Set& S)
	{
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

		NewSolutionLanguageExplanManagerFunction(EmptyElement, GetEleOrder(Range, SIM_SolutionLanguageManager));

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

	bool UpdateSolutionInformationManagerLanguageManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= Domain;
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element ActiveSuperIndex;

		

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map UpdateSolutionInformationManagerLanguageManager(&ElementEnvironmentSearcher, &SolutionInformationManager, UpdateSolutionInformationManagerLanguageManagerFunction);

	bool ReleaseSolutionInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SIM_SuperIndex));

		ReleaseSolutionLanguageExplanManagerFunction(EmptyElement, GetEleOrder(Range, SIM_SolutionLanguageManager));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionInformationManager(&NullElement, &SolutionInformationManager, ReleaseSolutionInformationManagerFunction);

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
							GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Domain, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information);
							ElementEqualFunction(ParaPair, BoolElement);
							if (GetBoolElement(BoolElement)) {
								GetUIntElement(Range) = midI;
								return;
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
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Domain, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information);
						ElementEqualFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return;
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
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SID_Order), midAddress / PageSize), (midAddress % PageSize) * SID_OrderSize + SID_Information);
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
			for (midI = 0; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SID_Order), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_Order));
			GetEleOrder(Range, SID_Order) &= NewOrder;

		}

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SID_Order), End / PageSize), (End % PageSize) * SID_OrderSize + SID_Information));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Order), SID_End))++;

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

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SID_Order), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SID_OrderSize + SID_Information));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_EmptyNumber))++;

		return true;
	}

	Map LogoutSolutionInformationDictionaries(&SuperIndexSet, &SolutionInformationDictionaries, LogoutSolutionInformationDictionariesFunction);

	bool SortSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_End));

		unsigned int midI, midJ;

		bool SwapState;
		bool BreakState;

		for (midI = 0; midI < End - 1; midI++) {
			BreakState = true;
			for (midJ = End - 1; midJ > midI; midJ--) {
				SwapState = false;
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), midJ / PageSize), (midJ % PageSize) * SID_OrderSize + SID_Information), NullElementSet)) {
						SwapState = true;
					}
					else{
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), midJ / PageSize), (midJ % PageSize) * SID_OrderSize + SID_Information);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SID_OrderSize + SID_Information);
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
		}

		return true;
	}

	Map SortSolutionInformationDictionaries(&NullElementSet, &SolutionInformationDictionaries, SortSolutionInformationDictionariesFunction);

	bool ReleaseSolutionInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SID_SuperIndex));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SID_Parameter), SID_PageSize));

		unsigned int midI, midJ;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SID_Order)); midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SID_Order), midI), midJ));
			}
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
}