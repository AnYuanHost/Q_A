#include"UniversalMapSearcher.h"
#include<cstdio>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	using namespace UniversalMapSearcher_Struct;

	using namespace UniversalMapSearcherOrder_Struct;

	Element UniversalMapSearcherElement;

	bool UniversalMapSearcherTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, UMS_SuperIndex), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, UMS_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, UMS_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, UMS_Parameter), UMS_Number), UIntSet)) {
						unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Ele, UMS_Parameter), UMS_Number));
						if (OrderSize != GetEleOrderSize(GetEleOrder(Ele, UMS_Order)) >> 1) {
							return false;
						}
						unsigned int midI;
						Element* EleOrder = &GetEleOrder(Ele, UMS_Order);
						for (midI = 0; midI < OrderSize; midI++) {
							if (!(SuperIndexSetTest(GetEleOrder(*EleOrder, midI << 1), SuperIndexSet) &&
								MapSetTest(GetEleOrder(*EleOrder, (midI << 1) | 0x1), MapSet))) {
								return false;
							}
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set UniversalMapSearcher(EmptyElement, UniversalMapSearcherTest);

	bool SelectUniversalMapSearcherFunction(Element& Domain, Element& Range)
	{
		using namespace SUMSF_Domain;
		unsigned int midI;
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SUMSF_UMS), UMS_Parameter), UMS_Number));

		// 目标符号写入序偶第一元素，与每个条目的符号（序偶第二元素）比较。
		GetEleOrder(GetEleOrder(Domain, SUMSF_Pair), 0) |= GetEleOrder(Domain, SUMSF_SuperIndex);

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(GetEleOrder(Domain, SUMSF_Pair), 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SUMSF_UMS), UMS_Order), midI << 1);
			ElementEqualFunction(GetEleOrder(Domain, SUMSF_Pair), GetEleOrder(Domain, SUMSF_Bool));
			if (GetBoolElement(GetEleOrder(Domain, SUMSF_Bool))) {
				Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SUMSF_UMS), UMS_Order), (midI << 1) | 0x1);
				return true;
			}
		}

		return true;
	}

	Map SelectUniversalMapSearcher(&ElementOrderSet, &NullElementSet, SelectUniversalMapSearcherFunction);

	bool ReleaseUniversalMapSearcherFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, UMS_SuperIndex));

		unsigned int OrderNumber = GetUIntElement(GetEleOrder(GetEleOrder(Range, UMS_Parameter), UMS_Number));
		unsigned int midI;

		for (midI = 0; midI < OrderNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, UMS_Order), midI << 1));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, UMS_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, UMS_Parameter), UMS_Number));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, UMS_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return false;
	}

	Map ReleaseUniversalMapSearcher(&NullElementSet, &UniversalMapSearcher, ReleaseUniversalMapSearcherFunction);

	bool UniversalMapSearcherOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, UMSO_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, UMSO_Parameter), ElementOrderSet)) {
					unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Ele, UMSO_Order));
					unsigned int midI;
					for (midI = 0; midI < OrderSize; midI++) {
						if (!UniversalMapSearcherTest(GetEleOrder(GetEleOrder(Ele, UMSO_Order), midI), UniversalMapSearcher)) {
							return false;
						}
					}
					return true;
				}
			}
		}
		return false;
	}

	Set UniversalMapSearcherOrder(EmptyElement, UniversalMapSearcherOrderTest);

	bool NewUniversalMapSearcherOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewUniversalMapSearcherOrder(&NullElementSet, &NullElementSet, NewUniversalMapSearcherOrderFunction);

	bool LoginUniversalMapSearcherOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, UMSO_Order));

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, UMS_SuperIndex);

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, UMSO_Order), midI), UMS_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = OrderSize + 1;

		Element EleOrder;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, UMSO_Order), midI);
		}
		GetEleOrder(EleOrder, midI) &= Domain;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, UMSO_Order));

		GetEleOrder(Range, UMSO_Order) &= EleOrder;

		return true;
	}

	Map LoginUniversalMapSearcherOrder(&UniversalMapSearcher, &UniversalMapSearcherOrder, LoginUniversalMapSearcherOrderFunction);

	bool LogoutUniversalMapSearcherOrderFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI;
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, 0), UMS_SuperIndex);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order), midI), UMS_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				break;
			}
		}

		if (midI == OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;

		GetUIntElement(UIntElement) = OrderSize - 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order), midI);

		unsigned int midJ;

		for (midJ = 0; midJ < midI; midJ++) {
			GetEleOrder(EleOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order), midJ);
		}
		for (midJ++; midJ < OrderSize; midJ++) {
			GetEleOrder(EleOrder, midJ - 1) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order), midJ);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order));

		GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order) &= EleOrder;

		return true;
	}

	Map LogoutUniversalMapSearcherOrder(&OrderedPairSet, &NullElementSet, LogoutUniversalMapSearcherOrderFunction);

	bool SelectUniversalMapSearcherOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SUMSF_Domain;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		NewOrderedPairFunction(EmptyElement, GetEleOrder(ParaOrder, SUMSF_Pair));
		NewBoolElementFunction(EmptyElement, GetEleOrder(ParaOrder, SUMSF_Bool));

		unsigned int midI;
		unsigned int OrderNumber = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order));

		GetEleOrder(ParaOrder, SUMSF_SuperIndex) |= GetEleOrder(Domain, 0);
		
		for (midI = 0; midI < OrderNumber; midI++) {
			GetEleOrder(ParaOrder, SUMSF_UMS) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), UMSO_Order), midI);
			SelectUniversalMapSearcherFunction(ParaOrder, Range);

			if (!NullElementSetTest(Range, NullElementSet)) {
				break;
			}
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, SUMSF_Pair));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, SUMSF_Bool));

		return true;
	}

	Map SelectUniversalMapSearcherOrder(&OrderedPairSet, &NullElementSet, SelectUniversalMapSearcherOrderFunction);

	bool ReleaseUniversalMapSearcherOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, UMSO_Order));

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			ReleaseUniversalMapSearcherFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, UMSO_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, UMSO_Order));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, UMSO_Parameter));
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseUniversalMapSearcherOrder(&NullElementSet, &UniversalMapSearcherOrder, ReleaseUniversalMapSearcherOrderFunction);
}