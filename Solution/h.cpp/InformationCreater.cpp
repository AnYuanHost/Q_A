#include"InformationCreater.h"

#include"E_S_M\h.cpp\All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"

namespace Q_A {
	bool ContextDictionariesTest(Element& Ele, Set& S)
	{
		using namespace ContextDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, CD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, CD_Parameter)) == 4) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, CD_Parameter), CD_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, CD_Parameter), CD_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, CD_Parameter), CD_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, CD_Parameter), CD_RetainSize), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}
	
	Set ContextDictionaries(EmptyElement, ContextDictionariesTest);

	bool NewContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace ContextDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_RetainSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_RetainSize)) = 3;

		return false;
	}

	Map NewContextDictionaries(&NullElementSet, &NullElementSet, NewContextDictionariesFunction);

	bool ReleaseContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace ContextDictionaries_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CD_Order)); midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, CD_Order), midI)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, CD_Order), midI), midJ));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CD_Parameter), CD_RetainSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseContextDictionaries(&NullElementSet, &ContextDictionaries, ReleaseContextDictionariesFunction);

	bool ContextActiveDictionariesTest(Element& Ele, Set& S)
	{
		using namespace ContextActiveDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, CAD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, CAD_Parameter)) == 1) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, CAD_Parameter), CAD_End), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set ContextActiveDictionaries(EmptyElement, ContextActiveDictionariesTest);

	bool NewContextActiveDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace ContextActiveDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CAD_Parameter));

		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, CAD_Parameter), CAD_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CAD_Parameter), CAD_End)) = 0;

		return true;
	}

	Map NewContextActiveDictionaries(&NullElementSet, &NullElementSet, NewContextActiveDictionariesFunction);

	bool ReleaseContextActiveDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace ContextActiveDictionaries_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CAD_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CAD_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CAD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CAD_Parameter), CAD_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CAD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseContextActiveDictionaries(&NullElementSet, &ContextActiveDictionaries, ReleaseContextActiveDictionariesFunction);
}