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

	Set PairInSetPairParameter(EmptyElement, PairInSetPairParametertest);

	bool PairInSetPairTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) =
			GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 0)).TestFunction(GetEleOrder(GetEleOrder(Domain, 0), 0), GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 0))) &&
			GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 1)).TestFunction(GetEleOrder(GetEleOrder(Domain, 0), 1), GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 1)));
		return true;
	}

	Map PairInSetPairTest(&PairInSetPairParameter, &BoolSet, PairInSetPairTestFunction);

}
