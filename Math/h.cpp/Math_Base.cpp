#include"Math_Base.h"

namespace Q_A {
	bool DoubleSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(double);
	}

	Set DoubleSet(EmptyElement, DoubleSetTest);

	bool RandomByProbabilityDistributionDescriptionPairTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 2) {
			if (MapSetTest(GetEleOrder(Ele, 0), MapSet)) {
				if (GetMapElement(GetEleOrder(Ele, 1)).Domain->TestFunction(GetEleOrder(Ele, 0), *GetMapElement(GetEleOrder(Ele, 1)).Domain)) {
					return true;
				}
			}
		}
		return false;
	}

	Set RandomByProbabilityDistributionDescriptionPair(EmptyElement, RandomByProbabilityDistributionDescriptionPairTest);
}