#include"Intentional.h"

namespace Q_A {
	bool IntentionalObjectSetTest(Element& Ele, Set& S)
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

	Set IntentionalObjectSet(EmptyElement, IntentionalObjectSetTest);

	bool ReleaseIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}
		return false;
	}

	Map ReleaseIntentionalObject(&NullElementSet, &IntentionalObjectSet, ReleaseIntentionalObjectFunction);

	bool SelectIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewUIntElementFunction(EmptyElement, BoolElement);

		unsigned int Start, End, Address;

		Start = 0;
		End = GetEleOrderSize(GetEleOrder(Domain, 1));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);

		while (1) {
			if (Start >= End) {
				break;
			}

			Address = (Start + End) >> 1;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), Address), 0);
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

	Map SelectIntentionalObject(&OrderedPairSet, &UIntSet, SelectIntentionalObjectFunction);

	bool AddIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, AddIndex = 0;

		Element NewOrder;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		SelectIntentionalObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		GetUIntElement(UIntElement) = GetEleOrderSize(Range) + 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, midI), 0);
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				AddIndex = midI;
				break;
			}
		}
		if (midI == GetEleOrderSize(Range)) {
			AddIndex = midI;
		}

		for (midI = 0; midI < AddIndex; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(Range, midI);
		}
		GetEleOrder(NewOrder, AddIndex) &= Domain;
		for (midI++; midI < GetEleOrderSize(Range); midI++) {
			GetEleOrder(NewOrder, midI + 1) &= GetEleOrder(Range, midI);
		}

		ReleaseElementFunction(EmptyElement, Range);

		Range &= NewOrder;

		return true;
	}

	Map AddIntentionalObject(&OrderedPairSet, &IntentionalObjectSet, AddIntentionalObjectFunction);

	bool RemoveIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, RemoveIndex;

		Element NewOrder;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		
		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		SelectIntentionalObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		RemoveIndex = GetUIntElement(UIntElement);

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, 1)) - 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		for (midI = 0; midI < RemoveIndex; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Domain, 1), midI);
		}
		Range &= GetEleOrder(GetEleOrder(Domain, 1), midI);
		for (midI++; midI < GetEleOrderSize(GetEleOrder(Domain, 1)); midI++) {
			GetEleOrder(NewOrder, midI - 1) &= GetEleOrder(GetEleOrder(Domain, 1), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		GetEleOrder(Domain, 1) &= NewOrder;

		return false;
	}

	Map RemoveIntentionalObject(&OrderedPairSet, &NullElementSet, RemoveIntentionalObjectFunction);

	bool ReadIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(Domain, 1))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 0))), 1);

		return true;
	}

	Map ReadIntentionalObject(&OrderedPairSet, &NullElementSet, ReadIntentionalObjectFunction);

	bool GetIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(GetEleOrder(Domain, 1))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 0))), 1);

		return true;
	}

	Map GetIntentionalObject(&OrderedPairSet, &NullElementSet, GetIntentionalObjectFunction);

	bool PutIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetEleOrderSize(Range)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, GetUIntElement(GetEleOrder(Domain, 0))), 1) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutIntentionalObject(&OrderedPairSet, &IntentionalObjectSet, PutIntentionalObjectFunction);

	bool FstreamReadIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element OrderSize;
		GetElementFromFstreamFunction(Domain, OrderSize);

		if (!UIntSetTest(OrderSize, UIntSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		UIntNewElementOrderFunction(OrderSize, Range);

		for (midI = 0; midI < GetUIntElement(OrderSize); midI++) {
			NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, midI));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(Range, midI), 0));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(Range, midI), 1));
		}

		return true;
	}

	Map FstreamReadIntentionalObject(&FstreamSet, &NullElementSet, FstreamReadIntentionalObjectFunction);

	bool FstreamWriteIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element OrderSize;
		NewUIntElementFunction(EmptyElement, OrderSize);
		GetUIntElement(OrderSize) = GetEleOrderSize(Domain);

		PutElementToFstreamFunction(OrderSize, Range);

		for (midI = 0; midI < GetUIntElement(OrderSize); midI++) {
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(Domain, midI), 0), Range);
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(Domain, midI), 1), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalObject(&IntentionalObjectSet, &FstreamSet, FstreamWriteIntentionalObjectFunction);
}