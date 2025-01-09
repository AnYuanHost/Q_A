#include"QuestionNode_Base.h"

namespace Q_A {
	bool QuestionParameterNodeTest(Element& Ele, Set& S)
	{
		if (PointerSetTest(Ele, PointerSet)) {
			return true;
		}
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI, OrderSize;
			OrderSize = GetEleOrderSize(Ele);
			for (midI = 0; midI < OrderSize; midI++) {
				if (!QuestionParameterNodeTest(GetEleOrder(Ele, midI), S)) {
					return false;
				}
			}
		}
		return false;
	}

	Set QuestionParameterNode(EmptyElement, QuestionParameterNodeTest);

	bool QuestionNodeSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 6) {
				if (ElementOrderSetTest(GetEleOrder(Ele, AntecedentQuestionOrder), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, PostQuestionOrder), ElementOrderSet) &&
					SuperIndexSetTest (GetEleOrder(Ele, MapInformation), SuperIndexSet) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, DomainTree), QuestionParameterNode) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, RangeTree), QuestionParameterNode) &&
					UIntSetTest(GetEleOrder(Ele, MapActiveState), UIntSet)){
					unsigned int midI, PageSize;
					PageSize = GetEleOrderSize(GetEleOrder(Ele, AntecedentQuestionOrder));
					for (midI = 0; midI < PageSize; midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, AntecedentQuestionOrder), midI), UIntSet)) {
							return false;
						}
					}
					PageSize = GetEleOrderSize(GetEleOrder(Ele, PostQuestionOrder));
					for (midI = 0; midI < PageSize; midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, PostQuestionOrder), midI), UIntSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}
		return false;
	}

	Set QuestionNodeSet(EmptyElement, QuestionNodeSetTest);

	bool NewQuestionNodeFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, MapActiveState));

		return true;
	}

	Map NewQuestionNode(&NullElementSet, &NullElementSet, NewQuestionNodeFunction);

	bool SetQuestionNodeAntecedentFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, AntecedentQuestionOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, AntecedentQuestionOrder) &= Domain;
		return true;
	}

	Map SetQuestionNodeAntecedent(&ElementOrderSet, &QuestionNodeSet, SetQuestionNodeAntecedentFunction);

	bool GetQuestionNodeAntecedentFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain, AntecedentQuestionOrder);
		return true;
	}

	Map GetQuestionNodeAntecedent(&QuestionNodeSet, &NullElementSet, GetQuestionNodeAntecedentFunction);

	bool SetQuestionNodePostFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PostQuestionOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, PostQuestionOrder) &= Domain;
		return true;
	}

	Map SetQuestionNodePost(&ElementOrderSet, &QuestionNodeSet, SetQuestionNodePostFunction);

	bool GetQuestionNodePostFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Range, PostQuestionOrder);
		return true;
	}

	Map GetQuestionNodePost(&QuestionNodeSet, &NullElementSet, GetQuestionNodePostFunction);

	bool SetQuestionNodeMapInformationFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, MapInformation), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, MapInformation) &= Domain;
		return true;
	}

	Map SetQuestionNodeMapInformation(&SuperIndexSet, &QuestionNodeSet, SetQuestionNodeMapInformationFunction);

	bool GetQuestionNodeDomainFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain, DomainTree);
		return true;
	}

	Map GetQuestionNodeDomain(&QuestionNodeSet, &NullElementSet, GetQuestionnodeDomainFunction);

	bool SetQuestionNodeDomainFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, DomainTree), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, DomainTree) &= Domain;
		return true;
	}

	Map SetQuesuionNodeDomain(&QuestionParameterNode, &QuestionNodeSet, SetQuestionNodeDomainFunction);

	bool GetQuestionNodeRangeFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain, RangeTree);
		return true;
	}

	Map GetQuestionNodeRange(&QuestionNodeSet, &NullElementSet, GetQuestionNodeRangeFunction);

	bool SetQuestionNodeRangeFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, RangeTree), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, RangeTree) &= Domain;
		return true;
	}

	Map SetQuestionNodeRange(&QuestionParameterNode, &QuestionNodeSet, SetQuestionNodeRangeFunction);

	bool ReleaseQuestionNodeFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, MapInformation));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, MapActiveState));

		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map ReleaseQuestionNode(&NullElementSet, &QuestionNodeSet, ReleaseQuestionNodeFunction);

	using namespace QuestionFlowMap_Struct;

	bool QuestionFlowMapTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (ElementOrderSetTest(GetEleOrder(Ele, QFM_FEAddress), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, QFM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, QFM_FEAddress)) == 8 &&
						GetEleOrderSize(GetEleOrder(Ele, QFM_Parameter)) == 5) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_ProcessedF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_TractableF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_PendingF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_UntractableF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_ProcessedE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_TractableE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_PendingE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_UntractableE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_RetainSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_LazyNumber), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set QuestionFlowMap(EmptyElement, QuestionFlowMapTest);

	bool NewQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 8;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QFM_FEAddress));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = UINT_MAX;

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QFM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber)) = 0;

		return true;
	}

	Map NewQuestionFlowMap(&NullElementSet, &NullElementSet, NewQuestionFlowMapFunction);

	bool ReleaseQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_FEAddress));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Parameter));

		return true;
	}

	Map ReleaseQuestionFlowMap(&NullElementSet, &QuestionFlowMap, ReleaseQuestionFlowMapFunction);

	/*
	bool QuestionNodeOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, QNO_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, QNO_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_First), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_ExpandSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_RetainSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_OrderSize), UIntSet)) {
						unsigned int midI, midJ;
						unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_PageSize));
						unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Ele, QNO_Order));
						for (midI = 0; midI < OrderSize; midI++) {
							for (midJ = 0; midJ < PageSize; midJ++) {
								if (!(NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, QNO_Order), midI), midJ), NullElementSet) ||
									QuestionNodeSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, QNO_Order), midI), midJ), QuestionNodeSet))) {
									return false;
								}
							}
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set QuestionNodeOrder(EmptyElement, QuestionNodeOrderTest);

	bool NewQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 2;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QNO_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize)) = 32;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize)) = 4;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize)) = 0;

		return true;
	}

	Map NewQuestionNodeOrder(&NullElementSet, &NullElementSet, NewQuestionNodeOrderFunction);

	bool ExpandQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		unsigned int QNOSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, QNO_Order));

		if (QNOSize / PageSize == OrderSize) {
			unsigned int midI;
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
			Element UIntElement;
			Element EleOrder;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = OrderSize + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, QNO_Order), midI);
			}
			GetUIntElement(UIntElement) = PageSize;
			for (midI; midI < OrderSize + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Order));
			GetEleOrder(Range, QNO_Order) &= EleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize))++;

		return true;
	}

	Map ExpandQuestionNodeOrder(&NullElementSet, &QuestionNodeOrder, ExpandQuestionNodeOrderFunction);

	bool ReadQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_OrderSize));
		if (Address >= OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_PageSize));

		if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadQuestionNodeOrder(&OrderedPairSet, &NullElementSet, ReadQuestionNodeOrderFunction);

	bool GetQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End));
		unsigned int Start = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First));

		if (Address >= End || Address < Start) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_PageSize));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize);

		unsigned int midI;

		if (Address == Start) {
			for (midI = Start + 1; midI < End; midI++) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), midI / PageSize), midI % PageSize), NullElementSet)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First)) = midI;
					break;
				}
			}
			if (midI >= End) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First)) = UINT_MAX;
			}
		}

		if (Address == End) {
			for (midI = End - 1; midI != UINT_MAX; midI--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), midI / PageSize), midI % PageSize), NullElementSet)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End)) = midI;
					break;
				}
			}
			if (midI == UINT_MAX) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End)) = UINT_MAX;
			}
		}

		return true;
	}

	Map GetQuestionNodeOrder(&OrderedPairSet, &NullElementSet, GetQuestionNodeOrderFunction);

	bool PutQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));

		if (Address >= OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), Address / PageSize), Address % PageSize), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), Address / PageSize), Address % PageSize) &= Range;

		unsigned int Start = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));

		if (Address < Start) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First)) = Address;
		}
		if (End == UINT_MAX) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = Address;
		}
		else {
			if (Address > End) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = Address;
			}
		}

		return true;
	}

	Map PutQuestionNodeOrder(&OrderedPairSet, &QuestionNodeOrder, PutQuestionNodeOrderFunction);

	bool QuestionNodeOrderEmptyTestFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, QNO_Parameter), QNO_First)) == UINT_MAX) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map QuestionNodeOrderEmptyTest(&QuestionNodeOrder, &BoolSet, QuestionNodeOrderEmptyTestFunction);

	bool ReleaseQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, QNO_Order));
		unsigned int midI, midJ;
		for (midI = 0; midI < OrderSize; midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), midI), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Order), midI));
		}
		
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionNodeOrder(&NullElementSet, &QuestionNodeOrder, ReleaseQuestionNodeOrderFunction);

	bool QuestionMapSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				if (QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Processed), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Tractable), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Pending), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Untractable), QuestionNodeOrder)) {
					return true;
				}
			}
		}
		return false;
	}

	Set QuestionMapSet(EmptyElement, QuestionMapSetTest);

	bool ResloveQuestionMapAddressFunction(Element& Domain, Element& Range)
	{
		unsigned int UInt = GetUIntElement(Domain);

		GetUIntElement(GetEleOrder(Range, 1)) = UInt & 0x3ffffff;

		GetUIntElement(GetEleOrder(Range, 0)) = UInt >> (7 * 8 + 6);

		return true;
	}


	Map ResloveQuestionMapAddress(&UIntSet, &OrderedPairSet, ResloveQuestionMapAddressFunction);

	bool CompoundQuestionMapAddressFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) << (7 * 8 + 6) | GetUIntElement(GetEleOrder(Domain, 1));

		return true;
	}

	Map CompoudQuestionMapAddress(&OrderedPairSet, &UIntSet, CompoundQuestionMapAddressFunction);

	bool NewQuestionMapFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Processed));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Tractable));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Pending));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Untractable));

		return true;
	}

	Map NewQuestionMap(&NullElementSet, &NullElementSet, NewQuestionMapFunction);

	bool ReleaseQuestionMapFunction(Element& Domain, Element& Range)
	{
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Processed));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Tractable));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Pending));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Untractable));

		ReleaseElementFunction(EmptyElement, Range);

		return false;
	}

	Map ReleaseQuestionMap(&NullElementSet, &QuestionMapSet, ReleaseQuestionMapFunction);
	*/
}