#include"ESM_Manage.h"

namespace Q_A {
	bool SetPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			if (GetEleOrder(Ele, 0).Size == sizeof(Set) &&
				GetEleOrder(Ele, 1).Size == sizeof(Set)) {
				return true;
			}
		}
		return false;
	}

	Set SetPair(EmptyElement, SetPairTest);

	bool PairInSetPairParameterTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (OrderedPairTest(GetEleOrder(Ele, 0), OrderedPairSet) &&
				SetPairTest(GetEleOrder(Ele, 1), SetPair)) {
				return true;
			}
		}
		return false;
	}

	Set PairInSetPairParameter(EmptyElement, PairInSetPairParameterTest);

	bool PairInSetPairTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) =
			GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 0)).TestFunction(GetEleOrder(GetEleOrder(Domain, 0), 0), GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 0))) &&
			GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 1)).TestFunction(GetEleOrder(GetEleOrder(Domain, 0), 1), GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 1)));
		return true;
	}

	Map PairInSetPairTest(&PairInSetPairParameter, &BoolSet, PairInSetPairTestFunction);

	bool ESMManageOrderTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 3) {
			return ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 2), ElementOrderSet);
		}
		return false;
	}

	Set ESMManageOrder(EmptyElement, ESMManageOrderTest);

	bool NewLibESMOrderFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map NewLibESMOrder(&NullElementSet, &NullElementSet, NewLibESMOrderFunction);
}
