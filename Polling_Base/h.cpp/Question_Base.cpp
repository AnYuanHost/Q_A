#include"Question_Base.h"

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
			if (GetEleOrderSize(Ele) == 5) {
				if (ElementOrderSetTest(GetEleOrder(Ele, AntecedentQuestionOrder), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, PostQuestionOrder), ElementOrderSet) &&
					SuperIndexSetTest (GetEleOrder(Ele, MapInformation), SuperIndexSet) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, DomainTree), QuestionParameterNode) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, RangeTree), QuestionParameterNode)){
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
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, Range);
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

		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map ReleaseQuestionNode(&NullElementSet, &QuestionNodeSet, ReleaseQuestionNodeFunction);
}