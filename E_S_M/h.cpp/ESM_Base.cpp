#include"ESM_Base.h"

namespace Q_A {
	Element EmptyElement(0, 0);

	bool SetSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(Set);
	}

	Set SetSet(EmptyElement, SetSetTest);

	bool MapSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(Map);
	}

	Set MapSet(EmptyElement, MapSetTest);

	bool UniversalSetTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set UniversalSet(EmptyElement, UniversalSetTest);

	bool NullSetTest(Element& Ele, Set& S)
	{
		return false;
	}

	Set NullSet(EmptyElement, NullSetTest);

	bool NullElementSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == 0;
	}

	Set NullElementSet(EmptyElement, NullElementSetTest);

	bool OrderedPairTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(Element) * 2;
	}

	Set OrderedPairSet(EmptyElement, OrderedPairTest);

	bool NewOrderedPairFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 2;
		Range.KeySpace = (char*)new Element[2];
		return true;
	}

	Map NewOrderedPair(&NullElementSet, &NullElementSet, NewOrderedPairFunction);

	bool CopyOrderedPairFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 2;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, 0));
		CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(Range, 1));
		return true;
	}

	Map CopyOrderedPair(&OrderedPairSet, &NullElementSet, CopyOrderedPairFunction);

	bool GetPairFirstElementFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = GetEleOrder(Domain, 0).Size / sizeof(Element);
		GetEleOrder(Range, 0) &= Domain;
		return true;
	}

	Map GetPairFirstElement(&UniversalSet, &OrderedPairSet, GetPairFirstElementFunction);

	bool GetPairSecoundElementFunction(Element& Domain, Element& Range) {
		GetEleOrder(Range, 1) &= Domain;
		return true;
	}

	Map GetPairSecoundElement(&UniversalSet, &OrderedPairSet, GetPairSecoundElementFunction);

	bool PutPairFirstElementFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain,0);
		unsigned int Number = GetEleOrder(Range, 0).Size / sizeof(Element);
		return true;
	}

	Map PutPairFirstElement(&OrderedPairSet, &UniversalSet, PutPairFirstElementFunction);

	bool PutPairSecoundElementFunction(Element& Domain, Element& Range) 
	{ 
		Range &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutPairSecoundElement(&OrderedPairSet, &UniversalSet, PutPairSecoundElementFunction);

	bool UIntSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(unsigned int);
	}

	Set UIntSet(EmptyElement, UIntSetTest);

	bool ResizeElementFun(Element& Domain, Element& Range)
	{
		Range.Size = GetUIntElement(Domain);
		Range.KeySpace = new char[Range.Size];
		return true;
	}

	Map ResizeElement(&UIntSet, &NullElementSet, ResizeElementFun);

	bool ReleaseElementFunction(Element& Doamin, Element& Range)
	{
		if (Range.Size != 0 && Range.KeySpace != 0) {
			delete[] Range.KeySpace;
			Range.Size = 0;
			Range.KeySpace = nullptr;
		}
		return true;
	}

	Map ReleaseElement(&NullElementSet, &UniversalSet, ReleaseElementFunction);

	bool ZeroElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = 0;
		Range.KeySpace = nullptr;
		return true;
	}

	Map ZeroElement(&NullElementSet, &UniversalSet, ZeroElementFunction);

	bool CopyElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = Domain.Size;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Range.KeySpace[midI] = Domain.KeySpace[midI];
		}
		return true;
	}

	Map CopyElement(&UniversalSet, &NullElementSet, CopyElementFunction);

	bool SwapElementFunction(Element& Domain, Element& Range)
	{
		Element midEle;
		midEle |= Range;
		Range |= Domain;
		Domain |= midEle;
		ZeroElementFunction(EmptyElement, midEle);
		return true;
	}

	Map SwapElement(&UniversalSet, &UniversalSet, SwapElementFunction);

	bool CareElementFunction(Element& Domain, Element& Range)
	{
		Range &= Domain;
		return true;
	}

	Map CareElement(&UniversalSet, &NullElementSet, CareElementFunction);

	bool ActiveMapSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size != sizeof(Element) * 3) {
			return false;
		}
		return GetEleOrder(Ele, 2).Size == sizeof(Map);
	}

	Set ActiveMapSet(EmptyElement, ActiveMapSetTest);

	bool ActiveMapExecuteFunction(Element& Domain, Element& Range)
	{
		return GetMapElement(GetEleOrder(Range,2)).MapActive(GetEleOrder(Range,0),GetEleOrder(Range,1));
	}

	Map ActiveMapExecute(&ActiveMapSet, &ActiveMapSet, ActiveMapExecuteFunction);

	bool NewActiveMapFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(Range, 2).Size = sizeof(Map);
		return true;
	}

	Map NewActiveMap(&NullElementSet, &NullElementSet, NewActiveMapFunction);

	bool CharSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(char);
	}

	Set CharSet(EmptyElement, CharSetTest);

	bool CharZeroFunction(Element& Domain, Element& Range)
	{
		GetCharElement(Range) = '\0';
		return true;
	}

	Map CharZero(&NullElementSet, &CharSet, CharZeroFunction);

	bool CharNextFunction(Element& Domain, Element& Range)
	{
		return GetCharElement(Range)++;
	}

	Map CharNext(&NullElementSet, &CharSet, CharNextFunction);

	bool ElementOrderSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % sizeof(Element) == 0;
	}

	Set ElementOrderSet(EmptyElement, ElementOrderSetTest);

	bool ElementOrderIndexPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (GetEleOrder(Ele, 1).Size == sizeof(unsigned int)) {
				return true;
			}
		}
		return false;
	}

	Set ElementOrderIndexPairSet(EmptyElement, ElementOrderIndexPairSetTest);

	bool NewUIntElementOrderFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * GetUIntElement(Domain);
		Range.KeySpace = new char[Range.Size];
		return true;
	}

	Map NewUIntElementOrder(&UIntSet, &NullElementSet, NewUIntElementOrderFunction);
	
	bool UIntGetElementOrderFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map UIntGetElementOrder(&ElementOrderIndexPairSet, &NullElementSet, UIntGetElementOrderFunction);

	bool UIntGetQuoteElementOrderFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));;
		return true;
	}

	Map UIntGetQuoteElementOrder(&ElementOrderIndexPairSet, &NullElementSet, UIntGetQuoteElementOrderFunction);

	bool UIntPutElementOrderFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Range, 1))) &= Domain;
		return true;
	}

	Map UIntPutElementOrder(&NullElementSet, &ElementOrderIndexPairSet, UIntPutElementOrderFunction);

	bool PushElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = Range.Size / sizeof(Element);
		char* midEleOrder = new char[sizeof(Element) * (Number + 1)];
		if (midEleOrder == nullptr) {
			return false;
		}
		Element* RangeEleOrder = (Element*)Range.KeySpace;
		for (unsigned int midI = 0; midI < Number ; midI++) {
			((Element*)midEleOrder)[midI] |= RangeEleOrder[midI];
		}
		((Element*)midEleOrder)[Number] &= Domain;
		Range.Size = long long(Number + 1) * sizeof(Element);
		delete[] Range.KeySpace;
		Range.KeySpace = (char*)midEleOrder;
		return true;
	}

	Map PushElementOrder(&UniversalSet, &ElementOrderSet, PushElementOrderFunction);

	bool HeadPopElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = Domain.Size / sizeof(Element) - 1;
		Element* midEleOrder = new Element[Number];
		Element* DomainEleOrder = (Element*)Domain.KeySpace;
		for (unsigned int midI = 0; midI < Number; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI + 1];
		}
		Range &= DomainEleOrder[0];
		Domain.Size = Number * sizeof(Element);
		delete[] Domain.KeySpace;
		Domain.KeySpace = (char*)midEleOrder;
		return true;
	}

	Map HeadPopElementOrder(&ElementOrderSet, &NullElementSet, HeadPopElementOrderFunction);

	bool TailPopElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = Domain.Size / sizeof(Element) - 1;
		Element* midEleOrder = new Element[Number];
		Element* DomainEleOrder = (Element*)Domain.KeySpace;
		for (unsigned int midI = 0; midI < Number; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI + 1];
		}
		Range &= DomainEleOrder[Number];
		Domain.Size = Number * sizeof(Element);
		delete[] Domain.KeySpace;
		Domain.KeySpace = (char*)midEleOrder;
		return true;
	}

	Map TailPopElementOrder(&ElementOrderSet, &NullElementSet, TailPopElementOrderFunction);

	bool RandomPopElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = GetEleOrder(Domain, 0).Size / sizeof(Element) - 1;
		unsigned int Place = GetUIntElement(GetEleOrder(Domain, 1));
		if (Place >= Number) {
			return false;
		}
		Element* midEleOrder = new Element[Number];
		Element* DomainEleOrder = (Element*)GetEleOrder(Domain, 0).KeySpace;
		unsigned int midI;
		for (midI = 0; midI < Place; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI];
		}
		Range &= DomainEleOrder[midI];
		for (; midI < Number; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI + 1];
		}
		delete[] GetEleOrder(Domain, 0).KeySpace;
		GetEleOrder(Domain, 0).Size = Number * sizeof(Element);
		GetEleOrder(Domain, 0).KeySpace = (char*)midEleOrder;
		return false;
	}

	Map RandomPopElementOrder(&ElementOrderIndexPairSet, &NullElementSet, TailPopElementOrderFunction);

	bool BoolSetTest(Element& Domain, Set& S)
	{
		return Domain.Size == sizeof(bool);
	}

	Set BoolSet(EmptyElement, BoolSetTest);

	bool PointerSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(void*);
	}

	Set PointerSet(EmptyElement, PointerSetTest);

	bool PointerSSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % sizeof(void*) == 0;
	}

	Set PointerSSet(EmptyElement, PointerSSetTest);

	bool PointerSUIntPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			return GetEleOrder(Ele, 0).Size == sizeof(void*) && GetEleOrder(Ele, 1).Size == sizeof(unsigned int);
		}
		return false;
	}

	Set PointerSUIntPairSet(EmptyElement, PointerSUIntPairSetTest);

	bool GetPointerSFunction(Element& Domain, Element& Range)
	{
		return GetPointerElement(Range) = GetPointerSElement(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
	}

	Map GetPointerS(&PointerSUIntPairSet, &PointerSet, GetPointerSFunction);

	bool PutPointerSFunction(Element& Domain, Element& Range)
	{
		return GetPointerSElement(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Range, 1))) = GetPointerElement(Domain);
	}

	Map PutPointerS(&PointerSet, &PointerSUIntPairSet, PutPointerSFunction);

	bool TwoCharPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			return GetEleOrder(Ele, 0).Size == sizeof(char) && GetEleOrder(Ele, 1).Size == sizeof(char);
		}
		return false;
	}

	Set TwoCharPairSet(EmptyElement, TwoCharPairSetTest);

	bool TwoCharEqualFunction(Element& Domain, Element& Range)
	{
		return GetBoolElement(Range) = (GetCharElement(GetEleOrder(Domain, 0)) == GetCharElement(GetEleOrder(Domain, 1)));
	}

	Map TwoCharEqual(&TwoCharPairSet, &BoolSet, TwoCharEqualFunction);

	bool ElementEqualFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size != GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = false;
			return true;
		}
		for (unsigned int midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
			if (GetEleOrder(Domain, 0).KeySpace[midI] != GetEleOrder(Domain, 1).KeySpace[midI]) {
				GetBoolElement(Range) = false;
				return true;
			}
		}
		GetBoolElement(Range) = true;
		return true;
	}

	Map ElementEqual(&OrderedPairSet, &BoolSet, ElementEqualFunction);

	bool ArraySetTest(Element& Ele, Set& S)
	{
		if (Ele.Size >= sizeof(unsigned int)) {
			return (Ele.Size - sizeof(unsigned int)) % GetUIntElement(Ele) == 0;
		}
		return false;
	}

	Set ArraySet(EmptyElement, ArraySetTest);

	bool ArrayIndexPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			if (ArraySetTest(GetEleOrder(Ele, 0), ArraySet) &&
				UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
				return true;
			}
		}
		return false;
	}

	Set ArrayIndexPairSet(EmptyElement, ArrayIndexPairSetTest);

	bool GetArraySectionFunction(Element& Domain, Element& Range)
	{
		Range.Size = GetUIntElement(GetEleOrder(Domain,0));
		Range.KeySpace = GetEleOrder(Domain,0).KeySpace + (unsigned long long)sizeof(unsigned int) + (unsigned long long)Range.Size * GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map GetArraySection(&ArrayIndexPairSet, &NullElementSet, GetArraySectionFunction);

	bool PutArraySectionFunction(Element& Domain, Element& Range)
	{
		if (Domain.Size == GetUIntElement(GetEleOrder(Range, 0))) {
			if(Domain.KeySpace == GetEleOrder(Range, 0).KeySpace + (unsigned long long)sizeof(unsigned int) + (unsigned long long)Domain.Size * GetUIntElement(GetEleOrder(Range, 1))){
				return true;
			}
			else {
				char* KeySpace = GetEleOrder(Range, 0).KeySpace + sizeof(unsigned int) + Domain.Size * GetUIntElement(GetEleOrder(Range, 1));
				for (unsigned int midI = 0; midI < Domain.Size; midI++) {
					KeySpace[midI] = Domain.KeySpace[midI];
				}
			}
		}
		return false;
	}

	Map PutArraySection(&UniversalSet, &ArrayIndexPairSet, PutArraySectionFunction);

	bool GetElementPointerFunction(Element& Domain, Element& Range)
	{
		Range |= *(Element*)(GetPointerElement(Domain));
		return true;
	}

	Map GetElementPointer(&PointerSet, &NullElementSet, GetElementPointerFunction);

	bool CopySetElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Set);
		Range.KeySpace = (char*)new Set[1];
		GetSetElement(Range).TestFunction = GetSetElement(Domain).TestFunction;
		return true;
	}

	Map CopySetElement(&SetSet, &NullElementSet, CopySetElementFunction);

	bool SetSetParameterFunction(Element& Domain, Element& Range)
	{
		GetSetElement(Range).SetParameter &= Domain;
		return true;
	}

	Map SetSetParameter(&UniversalSet, &SetSet, SetSetParameterFunction);

	bool GetSetParameterFunction(Element& Domain, Element& Range)
	{
		Range &= GetSetElement(Domain).SetParameter;
		return true;
	}

	Map GetSetParameter(&SetSet, &NullElementSet, GetSetParameterFunction);

	bool UniversalIndexPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
				return true;
			}
		}
		return false;
	}

	Set UniversalIndexPair(EmptyElement, UniversalIndexPairTest);

	bool CarePointerFunction(Element& Domain, Element& Range)
	{
		*(Element*)Range.KeySpace &= Domain;
		return true;
	}

	Map CarePointer(&UniversalSet, &PointerSet, CarePointerFunction);
}