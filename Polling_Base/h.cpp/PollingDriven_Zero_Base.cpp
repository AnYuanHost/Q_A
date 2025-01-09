#include"PollingDriven_Zero_Base.h"

namespace Q_A {
	bool PollingDrivenZeroTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 8) {
				return true;
			}
		}
		return false;
	}

	Set PollingDrivenZero(EmptyElement, PollingDrivenZeroTest);

	bool NewPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		unsigned int  midI;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 8;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDZ_ActiveMap));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDZ_Parameter));

		NewUIntElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionState));

		return true;
	}

	Map NewPollingDrivenZero(&NullElementSet, &NullElementSet, NewPollingDrivenZeroFunction);

	bool SetPollingDrivenZeroQuestionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PDZ_QuestionMap), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PDZ_QuestionMap) &= Domain;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionState)) = 0;

		return true;
	}

	Map SetPollingDrivenZeroQuestionMap(&QuestionMapSet, &PollingDrivenZero, SetPollingDrivenZeroQuestionMapFunction);

	bool SetPollingDrivenZeroEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PDZ_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PDZ_EES) &= Domain;

		return true;
	}

	Map SetPollingDrivenZeroEES(&ElementEnvironmentSearcher, &PollingDrivenZero, SetPollingDrivenZeroEESFunction);

	bool SetPollingDrivenZeroParaQuestionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph) &= Domain;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionState)) = 0;

		return true;
	}

	Map SetPollingDrivenZeroParaQuestionMap(&QuestionMapSet, &PollingDrivenZero, SetPollingDrivenZeroParaQuestionMapFunction);

	bool SetPollingDrivenZeroParaRecursionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionMap), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionMap));
		}

		GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionMap) &= Domain;

		return true;
	}

	Map SetPollingDrivenZeroParaRecursionMap(&ElementOrderSet, &PollingDrivenZero, SetPollingDrivenZeroParaRecursionMapFunction);

	bool InitializePollingDrivenRecursionMapFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map InitializePollingDrivenRecursionMap(&NullElementSet, &PollingDrivenZero, InitializePollingDrivenRecursionMapFunction);

	Map RecursionPollingDrivenMap;

	bool ReleasePollingDrivenDecursionMapFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map ReleasePollingDrivenDecursionMap(&NullElementSet, &PollingDrivenZero, ReleasePollingDrivenDecursionMapFunction);

	bool PDZConstructMapDomainFunction(Element& Domain, Element& Range)
	{
		using namespace RQNCMDPD_Domain;

		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParameterElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParameterElement);

		GetEleOrder(ParameterElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParameterElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PDZ_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(ParameterElement, EESParameter));

		GetEleOrder(ParameterElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_Get);
		GetEleOrder(ParameterElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParameterElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		return true;
	}

	Map PDZConstructMapDomain(&OrderedPairSet, &NullElementSet, PDZConstructMapDomainFunction);

	bool PDZSelectMapFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), PDZ_PMapSet);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_PMapSet_Map), PDZ_PMapSet_Select)).MapActive(
			ParaPair,
			Range
		);

		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), PDZ_UMapSet);
		SelectUniversalMapSearcherOrderFunction(ParaPair, Range);

		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		SuperIndexToElementRQFunction(GetEleOrder(Domain, 0), Range);

		return true;
	}

	Map PDZSelectMap(&OrderedPairSet, &NullElementSet, PDZSelectMapFunction);

	bool PDZDestructMapDomainFunction(Element& Domain, Element& Range)
	{
		using namespace RQNCMDPD_Domain;

		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParameterElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParameterElement);

		GetEleOrder(ParameterElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParameterElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PDZ_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(ParameterElement, EESParameter));

		GetEleOrder(ParameterElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_Put);
		GetEleOrder(ParameterElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_RelieveOccupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParameterElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		return true;
	}

	Map PDZDestructMapDomain(&OrderedPairSet, &ElementOrderSet, PDZDestructMapDomainFunction);

	bool PollingDrivenZeroActiveFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_StateCode;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		
		QuestionNodeOrderEmptyTestFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph), QM_Order_Tractable), BoolElement);
		if (GetBoolElement(BoolElement)) {
			return true;
		}

		unsigned int midI;
		unsigned int OrderSize, Start, End;

		OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, PDZ_Parameter), PDZ_RecursionGraph), QM_Order_Tractable), QNO_Parameter), QNO_OrderSize));
		Start = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, PDZ_Parameter), PDZ_RecursionGraph), QM_Order_Tractable), QNO_Parameter), QNO_First));
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, PDZ_Parameter), PDZ_RecursionGraph), QM_Order_Tractable), QNO_Parameter), QNO_End));

		Element* ActiveOrder = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, PDZ_Parameter), PDZ_RecursionGraph), QM_Order_Tractable), QNO_Order);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		for (midI = Start; midI <= End && midI < OrderSize; midI++) {
			if (NullElementSetTest(GetEleOrder(*ActiveOrder, midI), NullElementSet)) {
				continue;
			}

			if (GetUIntElement(GetEleOrder(GetEleOrder(*ActiveOrder, midI), MapActiveState)) != QN_Zero) {
				continue;
			}

			GetUIntElement(GetEleOrder(GetEleOrder(*ActiveOrder, midI), MapActiveState)) = QN_Wait;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(*ActiveOrder, midI), DomainTree);
			GetEleOrder(ParaPair, 1) |= Range;
			PDZConstructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 0));

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(*ActiveOrder, midI), MapInformation);
			GetEleOrder(ParaPair, 1) |= Range;
			PDZSelectMapFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 2));

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(*ActiveOrder, midI), RangeTree);
			GetEleOrder(ParaPair, 1) |= Range;
			PDZConstructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 1));

			try {
				ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, PDZ_ActiveMap));
			}
			catch (Element& ExcElement) {

			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(*ActiveOrder, midI), DomainTree);
			GetEleOrder(ParaPair, 1) |= Range;
			PDZDestructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 0));

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(*ActiveOrder, midI), RangeTree);
			GetEleOrder(ParaPair, 1) |= Range;
			PDZDestructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 1));

			GetUIntElement(GetEleOrder(GetEleOrder(*ActiveOrder, midI), MapActiveState)) = QN_Success;
		}

		return true;
	}

	Map PollingDrivenZeroActive;

	bool PollingDrivenZeroReplaceFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map PollingDrivenZeroReplace;

	bool PollingDrivenZeroPushFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map PollingDrivenZeroPush;

	bool PollingDrivenZeroMainFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map PollingDrivenZeroMain(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroMainFunction);

	bool ReleasePollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_ActiveMap));

		ReleaseQuestionMapFunction(EmptyElement, GetEleOrder(Range, PDZ_QuestionMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDrivenZero(&NullElementSet, &PollingDrivenZero, ReleasePollingDrivenZeroFunction);
}