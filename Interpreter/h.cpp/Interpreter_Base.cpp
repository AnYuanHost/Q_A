#include"Interpreter_Base.h"

#include"E_S_M/h.cpp/ESM_Base.h"

namespace Q_A {
	bool MapActiveOrderSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % (sizeof(Element) * 3) == 0;
	}

	Set MapActiveOrderSet(EmptyElement, MapActiveOrderSetTest);

	bool MapActiveOrderActiveFunction(Element& Domain, Element& Range)
	{
		Element* midPointer;
		unsigned int Length = GetEleOrder(Domain, 0).Size / sizeof(Element) / 3;
		GetUIntElement(GetEleOrder(Domain, 1)) = 0;
		while (GetUIntElement(GetEleOrder(Domain, 1)) < Length) {
			midPointer = ((Element*)GetEleOrder(Domain, 0).KeySpace) + (long long)GetUIntElement(GetEleOrder(Domain,1)) * 3;
			if (!GetMapElement(midPointer[0]).MapActive(midPointer[1], midPointer[2])) {
				return false;
			}
			GetUIntElement(GetEleOrder(Domain, 1))++;
		}
		return true;
	}

	Map MapActiveOrderActive(&MapActiveOrderIndexPairSet, &NullElementSet, MapActiveOrderActiveFunction);

	bool MapActiveOrderActiveTestParameterFunction(Element& Domain, Element& Range)
	{
		Element* midPointer;
		unsigned int Length = GetEleOrder(Domain, 0).Size / sizeof(Element);
		GetUIntElement(GetEleOrder(Domain, 1)) = 0;
		while (GetUIntElement(GetEleOrder(Domain, 1)) < Length) {
			midPointer = ((Element*)GetEleOrder(Domain, 0).KeySpace) + GetUIntElement(GetEleOrder(Domain, 1)) * 3;
			if (GetMapElement(midPointer[0]).Domain->TestFunction(midPointer[1], *GetMapElement(midPointer[0]).Domain) &&
				GetMapElement(midPointer[0]).Range->TestFunction(midPointer[2], *GetMapElement(midPointer[0]).Range)) {
				if (!GetMapElement(midPointer[0]).MapActive(midPointer[1], midPointer[2])) {
					return false;
				}
				GetUIntElement(GetEleOrder(Domain, 1))++;
				continue;
			}
			GetBoolElement(Range) = false;
			return true;
		}
		return true;
	}

	Map MapActiveOrderActiveTestParameter(&MapActiveOrderIndexPairSet, &BoolSet, MapActiveOrderActiveTestParameterFunction);

	bool MapActiveOrderIndexPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (MapActiveOrderSetTest(GetEleOrder(Ele, 0), MapActiveOrderSet) && GetEleOrder(Ele, 1).Size == sizeof(unsigned int)) {
				return true;
			}
		}
		return false;
	}

	Set MapActiveOrderIndexPairSet(EmptyElement, MapActiveOrderIndexPairSetTest);

	bool PutADomainEleMapActiveOrderFunction(Element& Domain, Element& Range)
	{
		((Element*)(GetEleOrder(Range, 0).KeySpace))[GetUIntElement(GetEleOrder(Range, 1)) * 3 + 1] &=
			GetEleOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map PutADomainEleMapActiveOrder(&ElementOrderIndexPairSet, &MapActiveOrderIndexPairSet, PutADomainEleMapActiveOrderFunction);

	bool PutARangeEleMapActiveOrderFunction(Element& Domain, Element& Range)
	{
		((Element*)(GetEleOrder(Range, 0).KeySpace))[GetUIntElement(GetEleOrder(Range, 1)) * 3 + 2] &=
			GetEleOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map PutARangeEleMapActiveOrder(&ElementOrderIndexPairSet, &MapActiveOrderIndexPairSet, PutARangeEleMapActiveOrderFunction);

	bool GetADomainEleMapActiveOrderFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Range, 1))) &=
			((Element*)(GetEleOrder(Domain, 0).KeySpace))[GetUIntElement(GetEleOrder(Domain, 1)) * 3 + 1];
		return true;
	}

	Map GetADomainEleMapActiveOrder(&MapActiveOrderIndexPairSet, &ElementOrderIndexPairSet, GetADomainEleMapActiveOrderFunction);

	bool GetARangeEleMapActiveOrderFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Range, 1))) &=
			((Element*)(GetEleOrder(Domain, 0).KeySpace))[GetUIntElement(GetEleOrder(Domain, 1)) * 3 + 2];
		return true;
	}


	Map GetARangeEleMapActiveOrder(&MapActiveOrderIndexPairSet, &ElementOrderIndexPairSet, GetARangeEleMapActiveOrderFunction);

	bool BoolUIntPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			return GetEleOrder(Ele, 0).Size == sizeof(bool) && GetEleOrder(Ele, 1).Size == sizeof(unsigned int);
		}
		return false;
	}

	Set BoolUIntPairSet(EmptyElement, BoolUIntPairSetTest);

	bool MapActiveOrderIfJumpFunction(Element& Domain, Element& Range)
	{
		if (GetBoolElement(GetEleOrder(Domain, 0))) {
			GetUIntElement(GetEleOrder(Range, 1)) = GetUIntElement(GetEleOrder(Domain, 1)) - 1;
		}
		return true;
	}

	Map MapActiveOrderIfJump(&BoolUIntPairSet, &MapActiveOrderIndexPairSet, MapActiveOrderIfJumpFunction);

	bool MapActiveOrderJumpFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, 1)) = GetUIntElement(Domain) - 1;
		return true;
	}

	Map MapActiveOrderJump(&UIntSet, &MapActiveOrderIndexPairSet, MapActiveOrderJumpFunction);
}