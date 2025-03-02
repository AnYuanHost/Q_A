#include"SolutionMatch.h"

namespace Q_A{
	using namespace SolutionMatch_Pattern;

	using namespace SolutionMatch_Struct;

	bool SolutionMatchTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, SM_SuperIndex), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SM_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SM_Parameter)) == 2) {
						if (!(UIntSetTest(GetEleOrder(GetEleOrder(Ele, SM_Parameter), SM_ExistNumber), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SM_Parameter), SM_PreorderNumber), UIntSet))) {
							return false;
						}
					}
					unsigned int midI;
					for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, SM_Order)); midI++) {
						if (!ElementOrderSetTest(GetEleOrder(GetEleOrder(Ele, SM_Order), midI), ElementOrderSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}

		return true;
	}

	Set SolutionMatch(EmptyElement, SolutionMatchTest);

	bool SolutionMatchEntryExistFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 0), SM_Parameter);
		ElementEqualFunction(ParaPair, Range);

		return true;
	}

	Map SolutionMatchEntryExist(&OrderedPairSet, &BoolSet, SolutionMatchEntryExistFunction);

	bool SolutionMatchExistFunction(Element& Domain, Element& Range)
	{
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);


		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_ExistNumber)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Order), midI);
			SolutionMatchEntryExistFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {

			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SolutionMatchExist(&OrderedPairSet, &SolutionMatch, SolutionMatchExistFunction);

	bool SolutionMatchEntryPreorderFunction(Element& Domain, Element& Range)
	{
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		return true;
	}

	Map SolutionMatchEntryPreorder(&ElementOrderSet, &UIntSet, SolutionMatchEntryPreorderFunction);

	bool SolutionMatchPreorderFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* PDZQFMMap = &GetEleOrder(Domain, 2);
		Element ZeroElement;

		Element TestNode;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
		ReadQuestionFlowMapFunction(ParaPair, TestNode);

		unsigned int midI, midJ;
		for (midI = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_ExistNumber));
			midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_PreorderNumber));
			midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(TestNode, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_Parameter), 0);
		}

		return true;
	}

	Map SolutionMatchPreorder(&ElementOrderSet, &UIntSet, SolutionMatchPreorderFunction);
}