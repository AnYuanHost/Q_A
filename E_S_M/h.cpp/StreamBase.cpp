#include"StreamBase.h"

namespace Q_A {
	bool CharStreamGetParameterTest(Element& Ele, Set& S)
	{
		if (Ele.Size != sizeof(Element) * 2) {
			return false;
		}
		if (GetEleOrder(Ele, 1).Size != sizeof(unsigned int)) {
			return false;
		}
		return true;
	}

	Set CharStreamGetParameterSet(EmptyElement, CharStreamGetParameterTest);

	bool CharStreamGetFunction(Element& Domain, Element& Range)
	{
		return GetCharElement(Range) = GetEleOrder(Domain, 0).KeySpace[GetUIntElement(GetEleOrder(Domain, 1))];
	}

	Map CharStreamGet(&CharStreamGetParameterSet, &CharSet, CharStreamGetFunction);
}