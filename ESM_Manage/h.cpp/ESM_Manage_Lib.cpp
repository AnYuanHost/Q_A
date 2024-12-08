#include"ESM_Manage_Lib.h"

namespace Q_A {
	Element ESM_Lib_Manage(0, nullptr);

	bool NewESMLibOrderFunction(Element& Domain, Element& Range)
	{
		if (ESM_Lib_Manage.Size != 0) {
			return true;
		}

		ESM_Lib_Manage.Size = sizeof(Element) * LibElementNumber;
		ESM_Lib_Manage.KeySpace = new char[ESM_Lib_Manage.Size];
		if (ESM_Lib_Manage.KeySpace == nullptr) {
			return false;
		}

		constexpr auto ElementSize = sizeof(Element);
		constexpr auto SetSize = sizeof(Set);
		constexpr auto MapSize = sizeof(Map);


		return true;
	}

	Map NewESMLibOrder(&NullElementSet, &NullElementSet, NewESMLibOrderFunction);

	bool ReleaseESMLibOrderFunction(Element& Domain, Element& Range)
	{
		return ReleaseElementFunction(EmptyElement,ESM_Lib_Manage);
	}

	Map ReleaseESMLibOrder(&NullElementSet, &NullElementSet, ReleaseESMLibOrderFunction);

	Element ESM_Lib_NameOrder(0, nullptr);

	bool NewESMLibNameOrderFunction(Element& Domain, Element& Range)
	{
		if (ESM_Lib_NameOrder.Size != 0) {
			return true;
		}
		ESM_Lib_NameOrder.Size = sizeof(Element) * LibElementNumber;
		ESM_Lib_NameOrder.KeySpace = new char[ESM_Lib_NameOrder.Size];
		if (ESM_Lib_NameOrder.KeySpace == nullptr) {
			return false;
		}

		return true;
	}

	Map NewESMLibNameOrder(&NullElementSet, &NullElementSet, NewESMLibNameOrderFunction);

	bool ReleaseLibNameOrderFunction(Element& Domain, Element& Range)
	{
		for (unsigned int midI = 0; midI < LibElementNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ESM_Lib_NameOrder, midI));
		}
		return ReleaseElementFunction(EmptyElement, ESM_Lib_NameOrder);
	}

	Map ReleaseLibNameOrder(&NullElementSet, &NullElementSet, ReleaseLibNameOrderFunction);

	bool GetElementFromESMLibFunction(Element& Domain, Element& Range)
	{
#ifdef _DEBUG
		unsigned int UInt = GetUIntElement(Domain);
#endif

		if (GetUIntElement(Domain) < LibElementNumber) {
			Range |= GetEleOrder(ESM_Lib_Manage, GetUIntElement(Domain));
			return true;
		}
		return false;
	}

	Map GetElementFromESMLib(&UIntSet, &NullElementSet, GetElementFromESMLibFunction);

	bool GetUIntFromESMLibFunction(Element& Domain, Element& Range)
	{
		Element StringPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);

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
		return CopyElementFunction(GetEleOrder(ESM_Lib_NameOrder, GetUIntElement(Domain)), Range);
	}

	Map GetStreamNameFromESMLib(&UIntSet, &NullElementSet, &GetStreamNameFromESMLibFunction);
}