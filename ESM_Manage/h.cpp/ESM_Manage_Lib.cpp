#include"ESM_Manage_Lib.h"

namespace Q_A {
	Element ESM_Lib_Manage(0, nullptr);

	bool InitializeESMLibOrderFunction(Element& Domain, Element& Range)
	{
		if (ESM_Lib_Manage.Size != 0) {
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = LibElementNumber << 1;

		UIntNewElementOrderFunction(UIntElement, ESM_Lib_Manage);

		constexpr auto ElementSize = sizeof(Element);
		constexpr auto SetSize = sizeof(Set);
		constexpr auto MapSize = sizeof(Map);

		{

		}

		return true;
	}

	Map InitializeESMLibOrder(&NullElementSet, &NullElementSet, InitializeESMLibOrderFunction);

	bool ReleaseESMLibOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < LibElementNumber; midI+=2) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ESM_Lib_Manage, midI));
		}

		return ReleaseElementFunction(EmptyElement,ESM_Lib_Manage);
	}

	Map ReleaseESMLibOrder(&NullElementSet, &NullElementSet, ReleaseESMLibOrderFunction);

	Element ESM_Lib_NameOrder(0, nullptr);

	bool InitializeESMLibNameOrderFunction(Element& Domain, Element& Range)
	{
		if (ESM_Lib_NameOrder.Size != 0) {
			return true;
		}
		
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		GetUIntElement(UIntElement) = LibElementNumber << 1;
		UIntNewElementOrderFunction(UIntElement, ESM_Lib_NameOrder);

		{

		}

		return true;
	}

	Map InitializeESMLibNameOrder(&NullElementSet, &NullElementSet, InitializeESMLibNameOrderFunction);

	bool ReleaseESMLibNameOrderFunction(Element& Domain, Element& Range)
	{
		for (unsigned int midI = 0; midI < LibElementNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ESM_Lib_NameOrder, midI));
		}
		return ReleaseElementFunction(EmptyElement, ESM_Lib_NameOrder);
	}

	Map ReleaseESMLibNameOrder(&NullElementSet, &NullElementSet, ReleaseESMLibNameOrderFunction);

	bool GetElementFromESMLibFunction(Element& Domain, Element& Range)
	{
#ifdef _DEBUG
		unsigned int UInt = GetUIntElement(Domain);
#endif

		if (GetUIntElement(Domain) < LibElementNumber) {
			Range |= GetEleOrder(ESM_Lib_Manage, (GetUIntElement(Domain) << 1) | 0x1);
			return true;
		}
		else {
			Element ExcElement;
			throw ExcElement;
		}
		return true;
	}

	Map GetElementFromESMLib(&UIntSet, &NullElementSet, GetElementFromESMLibFunction);

	bool GetUIntFromESMLibFunction(Element& Domain, Element& Range)
	{
		Element StringPair;
		NewOrderedPairFunction(EmptyElement, StringPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		GetEleOrder(StringPair, 0) |= Domain;

		unsigned int Index;
		unsigned int Start = 0;
		unsigned int End = LibElementNumber;

		while (1) {
			if (Start >= End) {
				GetUIntElement(Range) = UINT_MAX;
				return false;
			}
			Index = Start + (End - Start) / 2;
			GetEleOrder(StringPair, 1) |= GetEleOrder(ESM_Lib_NameOrder, Index);

#ifdef _DEBUG
			Element* EleTest1 = &GetEleOrder(StringPair, 0);
			Element* EleTest2 = &GetEleOrder(StringPair, 1);
#endif

			StreamLexicographicalOrderBeforeFunction(StringPair, BoolState);
			if (GetBoolElement(BoolState)) {
				End = Index;
				continue;
			}
			ElementEqualFunction(StringPair, BoolState);
			if (GetBoolElement(BoolState)) {
				GetUIntElement(Range) = Index;
				return true;
			}
			else {
				Start = Index + 1;
			}
		}
	}

	Map GetUIntFromESMLib(&StreamSet, &UIntSet, GetUIntFromESMLibFunction);

	bool GetStreamNameFromESMLibFunction(Element& Domain, Element& Range)
	{
		return CopyElementFunction(GetEleOrder(ESM_Lib_NameOrder, GetUIntElement(Domain) << 1), Range);
	}

	Map GetStreamNameFromESMLib(&UIntSet, &NullElementSet, &GetStreamNameFromESMLibFunction);
}