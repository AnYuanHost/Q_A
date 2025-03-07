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
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 0), SM_PatternParameter);
		ElementEqualFunction(ParaPair, Range);

		return true;
	}

	Map SolutionMatchEntryExist(&OrderedPairSet, &BoolSet, SolutionMatchEntryExistFunction);

	bool SolutionMatchEntryExistTestFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ;
		Element InformationOrder;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_ExistNumber)); midI++) {
			InformationOrder |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_Information);
			for (midJ = 0; midJ < GetUIntElement(InformationOrder); midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(InformationOrder, midJ);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					GetBoolElement(Range) = true;
					return true;
				}
			}
			ZeroElementFunction(EmptyElement, InformationOrder);
		}

		GetBoolElement(Range) = false;

		return true;
	}

	Map SolutionMatchEntryExistTest(&OrderedPairSet, &BoolSet, SolutionMatchEntryExistTestFunction);

	bool SolutionMatchExistFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element AimElement;
		ReadQuestionFlowMapFunction(Domain, AimElement);

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ExistNumber)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(AimElement, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, SM_Order), midI);
			SolutionMatchEntryExistFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element ElementOrder;
				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SM_Order), midI)) + 1;
				UIntNewElementOrderFunction(UIntElement, ElementOrder);
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SM_Order), midI)); midJ++) {
					GetEleOrder(ElementOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), midJ);
				}
				CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(ElementOrder, midJ));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_Order));
				GetEleOrder(Range, SM_Order) &= ElementOrder;
			}
		}

		ZeroElementFunction(EmptyElement, AimElement);

		return true;
	}

	Map SolutionMatchExist(&OrderedPairSet, &SolutionMatch, SolutionMatchExistFunction);

	bool SolutionMatchPreorderFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		SolutionMatchEntryExistTestFunction(ParaPair, BoolElement);
		if (!GetBoolElement(BoolElement)) {
			return true;
		}

		Element ZeroElement;

		Element TestNode;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
		ReadQuestionFlowMapFunction(ParaPair, TestNode);

		unsigned int midI, midJ, midK, OrderSize;
		for (midI = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_ExistNumber));
			midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_PreorderNumber));
			midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(TestNode, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_PatternParameter), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(TestNode, PostQuestionOrder)); midJ += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ), NullElementSet)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(ZeroElement, MapInformation);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SM_Order), midI), SM_PatternParameter), 1);
					ElementEqualFunction(ParaPair, BoolElement);

					ZeroElementFunction(EmptyElement, ZeroElement);

					if (!GetBoolElement(BoolElement)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ);
					GetEleOrder(ParaPair, 0) |= Range;
					SolutionMatchEntryExistTestFunction(ParaPair, BoolElement);
					if (GetBoolElement(BoolElement)) {
						Element ElementOrder;
						OrderSize = GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SM_Order), midI), SM_Information));
						GetUIntElement(UIntElement) = OrderSize + 1;
						UIntNewElementOrderFunction(UIntElement, ElementOrder);

						for (midK = 0; midK < OrderSize; midK++) {
							GetEleOrder(ElementOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, SM_Order), midI), SM_Information), midJ);
						}

						NewOrderedPairFunction(EmptyElement, GetEleOrder(ElementOrder, midJ));
						CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(ElementOrder, midJ), 0));
						CopyElementFunction(GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ),
							GetEleOrder(GetEleOrder(ElementOrder, midJ), 1));

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information));
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information) &= ElementOrder;
					}
				}
				continue;
			}
			
			GetEleOrder(ParaPair, 0) |= GetEleOrder(TestNode, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_PatternParameter), 1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(TestNode, AntecedentQuestionOrder)); midJ += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ), NullElementSet)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(ZeroElement, MapInformation);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SM_Order), midI), SM_PatternParameter), 1);
					ElementEqualFunction(ParaPair, BoolElement);

					ZeroElementFunction(EmptyElement, ZeroElement);

					if (!GetBoolElement(BoolElement)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ);
					GetEleOrder(ParaPair, 0) |= Range;
					SolutionMatchEntryExistTestFunction(ParaPair, BoolElement);
					if (GetBoolElement(BoolElement)) {
						Element ElementOrder;
						OrderSize = GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SM_Order), midI), SM_Information));
						GetUIntElement(UIntElement) = OrderSize + 1;
						UIntNewElementOrderFunction(UIntElement, ElementOrder);

						for (midK = 0; midK < OrderSize; midK++) {
							GetEleOrder(ElementOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, SM_Order), midI), SM_Information), midJ);
						}

						NewOrderedPairFunction(EmptyElement, GetEleOrder(ElementOrder, midJ));
						CopyElementFunction(GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ),
							GetEleOrder(GetEleOrder(ElementOrder, midJ), 0));
						CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(ElementOrder, midJ), 1));

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information));
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information) &= ElementOrder;
					}
				}
				continue;
			}
		}

		ZeroElementFunction(EmptyElement, TestNode);

		return true;
	}

	Map SolutionMatchPreorder(&ElementOrderSet, &SolutionMatch, SolutionMatchPreorderFunction);

	bool SolutionMatchSatisfyTestFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SM_Parameter), SM_PreorderNumber)); midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SM_Order), midI), SM_Information), NullElementSet)) {
				GetBoolElement(Range) = false;
				return true;
			}
		}

		GetBoolElement(Range) = true;

		return true;
	}

	Map SolutionMatchSatisfyTest(&SolutionMatch, &BoolSet, SolutionMatchSatisfyTestFunction);

	bool SolutionMatchSatisfyReificationFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		Element ZeroElement;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_PreorderNumber)); midI++) {
			ZeroElement &= GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), 0);
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SM_Order), midI));
			GetEleOrder(GetEleOrder(Range, SM_Order), midI) &= ZeroElement;
		}

		return true;
	}

	Map SolutionMatchSatisfyReification(&NullElementSet, &SolutionMatch, SolutionMatchSatisfyReificationFunction);
}