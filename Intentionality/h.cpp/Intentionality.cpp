#include"Intentionality.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

#ifdef _DEBUG
#include"DebugTool\h.cpp\Debug_BaseTool.h"
#endif

namespace Q_A {
	bool IntentionalityObjectSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(Ele); midI++) {
				if (!OrderedPairTest(GetEleOrder(Ele, midI), OrderedPairSet)) {
					return false;
				}
				if (!SuperIndexSetTest(GetEleOrder(GetEleOrder(Ele, midI), 0), SuperIndexSet)) {
					return false;
				}
				return true;
			}
		}

		return false;
	}

	Set IntentionalityObjectSet(EmptyElement, IntentionalityObjectSetTest);

	bool NewIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewIntentionalityObject(&NullElementSet, &NullElementSet, NewIntentionalityObjectFunction);

	bool ReleaseIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, 0)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));

		return true;
	}

	Map ReleaseIntentionalityObject(&NullElementSet, &IntentionalityObjectSet, ReleaseIntentionalityObjectFunction);

	bool SelectIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewUIntElementFunction(EmptyElement, BoolElement);

		unsigned int Start, End, Address;

		Start = 0;
		End = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), 0));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);

		while (1) {
			if (Start >= End) {
				break;
			}

			Address = (Start + End) >> 1;

			Element* EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), Address);

			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), Address), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = Address;
				return true;
			}
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = Address;
			}
			else {
				Start = Address + 1;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectIntentionalityObject(&OrderedPairSet, &UIntSet, SelectIntentionalityObjectFunction);

	bool AddIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, AddIndex = 0;

		Element NewOrder;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, 0)) + 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		GetEleOrder(ParaPair, 0) |= Domain;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 0);
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				AddIndex = midI;
				break;
			}
		}
		if (midI == GetEleOrderSize(GetEleOrder(Range, 0))) {
			AddIndex = midI;
		}

		for (midI = 0; midI < AddIndex; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, 0), midI);
		}
		NewOrderedPairFunction(EmptyElement, GetEleOrder(NewOrder, AddIndex));
		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(NewOrder, AddIndex), 0));
		for (; midI < GetEleOrderSize(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(NewOrder, midI + 1) &= GetEleOrder(GetEleOrder(Range, 0), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));

		GetEleOrder(Range, 0) &= NewOrder;

		return true;
	}

	Map AddIntentionalityObject(&SuperIndexSet, &IntentionalityObjectSet, AddIntentionalityObjectFunction);

	bool RemoveIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		Element NewOrder;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, 0)) - 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		for (midI = 0; midI < GetUIntElement(Domain); midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, 0), midI);
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 0));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 1));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), midI));
		for (midI++; midI < GetEleOrderSize(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(NewOrder, midI - 1) &= GetEleOrder(GetEleOrder(Range, 0), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));
		GetEleOrder(Range, 0) &= NewOrder;

		return false;
	}

	Map RemoveIntentionalityObject(&UIntSet, &IntentionalityObjectSet, RemoveIntentionalityObjectFunction);

	bool ReadIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), 0))) {
			unsigned int UIntTest = GetUIntElement(GetEleOrder(Domain, 0));
			Element ExcElement;
			throw ExcElement;
		}

		{
			if (GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), 0)) > 4) {
				Element* EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), 4), 1);
				if (EleTest->Size == 0) {
					EleTest = EleTest;
				}
			}
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), GetUIntElement(GetEleOrder(Domain, 0))), 1);

		return true;
	}

	Map ReadIntentionalityObject(&OrderedPairSet, &NullElementSet, ReadIntentionalityObjectFunction);

	bool GetIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), 0))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), GetUIntElement(GetEleOrder(Domain, 0))), 1);

		return true;
	}

	Map GetIntentionalityObject(&OrderedPairSet, &NullElementSet, GetIntentionalityObjectFunction);

	bool PutIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(Range, 0))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Domain, 0))), 1) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutIntentionalityObject(&OrderedPairSet, &IntentionalityObjectSet, PutIntentionalityObjectFunction);

	bool SortIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		bool SwapState;

		unsigned int midI, midJ;
		for (midI = GetEleOrderSize(GetEleOrder(Range, 0)); midI > 0; midI--) {
			SwapState = true;
			for (midJ = 1; midJ < midI; midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midJ - 1), 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midJ), 0);
				SuperIndexLessFunction(ParaPair, BoolElement);
				if (!GetBoolElement(BoolElement)) {
					SwapElementFunction(GetEleOrder(GetEleOrder(Range, 0), midJ - 1), GetEleOrder(GetEleOrder(Range, 0), midJ));
					SwapState = false;
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortIntentionalityObject(&NullElementSet, &IntentionalityObjectSet, SortIntentionalityObjectFunction);
}