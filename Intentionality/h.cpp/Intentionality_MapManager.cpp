#include"Intentionality_MapManager.h"

namespace Q_A {
	bool IntentionalityMapManagerTest(Element& Ele, Set& S)
	{
		using namespace IntentionalityMapManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, IMM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, IMM_Parameter)) == 1) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, IMM_Parameter), IMM_End), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set IntentionalityMapManager(EmptyElement, IntentionalityMapManagerTest);

	bool NewIntentionalityMapManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityMapManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, IMM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End)) = 0;

		return true;
	}

	Map NewIntentionalityMapManager(&NullElementSet, &NullElmeentSet, NewIntentionalityMapManagerFunction);

	bool ReleaseIntentionalityMapManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityMapManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IMM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalityMapManagerFunction(&NullElementSet, &IntentionalityMapManager, ReleaseIntentionalityMapManagerFunction);
}