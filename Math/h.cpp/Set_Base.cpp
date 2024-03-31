#include"Set_Base.h"

namespace Q_A {

	bool ElementSetPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			return UniversalSetTest(GetEleOrder(Ele, 0), UniversalSet) &&
				SetSetTest(GetEleOrder(Ele, 1), SetSet);
		}
		return false;
	}

	Set ElementSetPair(EmptyElement, ElementSetPairTest);

	bool SetBelongElementFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetSetElement(GetEleOrder(Domain, 1)).TestFunction(
			GetEleOrder(Domain, 0),
			GetSetElement(GetEleOrder(Domain, 1))
		);
		return true;
	}

	Map SetBelongElement(&ElementSetPair, &BoolSet, SetBelongElementFunction);
}