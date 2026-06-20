#include"ESM_Manage.h"

#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Language/h.cpp/All_Language.h"
#include"Math/h.cpp/All_Math.h"
#include"E_S_M/h.cpp/All_E_S_M.h"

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
			if(ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 2), ElementOrderSet)) {
				unsigned int Number = GetEleOrder(Ele, 1).Size / sizeof(Element);
				for (unsigned int midI = 0; midI < Number; midI++) {
					if (!SetSetTest(GetEleOrder(GetEleOrder(Ele, 1), midI), SetSet)) {
						return false;
					}
				}
				Number = GetEleOrder(Ele, 2).Size / sizeof(Element);
				for (unsigned int midI = 0; midI < Number; midI++) {
					if (!MapSetTest(GetEleOrder(GetEleOrder(Ele, 2), midI), MapSet)) {
						return false;
					}
				}
				return true;
			}
		}
		return false;
	}

	Set ESMManageOrder(EmptyElement, ESMManageOrderTest);

	bool FreeNewLibESMOrderFunction(Element& Domain, Element& Range)
	{
		return GetMapElement(Domain).MapActive(EmptyElement,Range);
	}

	Map FreeNewLibESMOrder(&MapSet, &NullElementSet, FreeNewLibESMOrderFunction);
}
