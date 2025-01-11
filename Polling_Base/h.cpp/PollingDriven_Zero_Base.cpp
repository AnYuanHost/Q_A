#include"PollingDriven_Zero_Base.h"

namespace Q_A {

	using namespace PollingDriven_Zero_Struct;

	using namespace PDZRecursionStateCode;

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
		SelectPollingDrivenZero_MapSearcherFunction(Domain, Range);

		return true;
	}

	Map PDZSelectMap(&SuperIndexSet, &NullElementSet, PDZSelectMapFunction);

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

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);

		Element ActiveNode;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		FirstTractableQuestionFlowMapFunction(Range, NodeAddress);

		while(1){
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph);
			ReadQuestionFlowMapFunction(ParaPair, ActiveNode);

			if (GetUIntElement(GetEleOrder(ActiveNode, MapActiveState)) == QN_Tractable) {
				GetUIntElement(GetEleOrder(ActiveNode, MapActiveState)) = QN_Wait;

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, DomainTree);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZConstructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 0));

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, MapInformation);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZSelectMapFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 2));

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, RangeTree);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZConstructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 1));

				try {
					ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, PDZ_ActiveMap));
				}
				catch (Element& ExcElement) {

				}

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, DomainTree);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZDestructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 0));

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, RangeTree);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZDestructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 1));

				GetUIntElement(GetEleOrder(ActiveNode, MapActiveState)) = QN_Success;
			}

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph);
			NextQuestionFlowMapAddressFunction(ParaPair, NodeAddress);
		}

		ZeroElementFunction(EmptyElement, NodeAddress);

		return true;
	}

	Map PollingDrivenZeroActive(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroActiveFunction);

	bool PollingDrivenZeroReplacePendingFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ZeroElement;

		Element PendingAddress;
		NewUIntElementFunction(EmptyElement, PendingAddress);
		Element TractableAddress;
		NewUIntElementFunction(EmptyElement, TractableAddress);

		unsigned int NodeLastAddress;
		unsigned int NodeNextAddress;

		Element PDZQNElement;
		Element PDZMapSuperIndex;
		Element PDZMap;

		Element TractableElement;

		Element* PDZQFMMap;
		PDZQFMMap = &GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph);

		while (1) {
			if (GetUIntElement(PendingAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= PendingAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, PDZQNElement);

			PDZMapSuperIndex |= GetEleOrder(PDZQNElement, MapInformation);
			SelectPollingDrivenZero_MapSearcherFunction(PDZMapSuperIndex, PDZMap);

			if (!NullElementSetTest(PDZMap, NullElementSet)) {
				ExpandQuestionFlowMapFunction(*PDZQFMMap, TractableAddress);

				NewQuestionNodeFunction(EmptyElement, TractableElement);

				GetEleOrder(TractableElement, AntecedentQuestionOrder) &= GetEleOrder(PDZQNElement, AntecedentQuestionOrder);

				GetUIntElement(UIntElement) = 1;
				UIntNewElementOrderFunction(UIntElement, ZeroElement);

				NewUIntElementFunction(EmptyElement, GetEleOrder(ZeroElement, 0));
				GetUIntElement(GetEleOrder(ZeroElement, 0)) = GetUIntElement(PendingAddress);
				SetQuestionNodePostFunction(ZeroElement, TractableElement);



				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE));
				if (NodeLastAddress == UINT_MAX) {
					
				}
				else {

				}

			}

			GetEleOrder(ParaPair, 0) |= PendingAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph);
			NextQuestionFlowMapAddressFunction(ParaPair, PendingAddress);
		}

		return true;
	}

	Map PollingDrivenZeroReplacePending;

	bool PollingDrivenZeroPushFunction(Element& Domain, Element& Range)
	{
		return BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionGraph));
	}

	Map PollingDrivenZeroPush(&NullElementSet, &PollingDrivenZero, PollingDrivenPushFunction);

	bool PollingDrivenZeroMainFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map PollingDrivenZeroMain(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroMainFunction);

	bool ReleasePollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_ActiveMap));

		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, PDZ_QuestionMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_Parameter), PDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDrivenZero(&NullElementSet, &PollingDrivenZero, ReleasePollingDrivenZeroFunction);
}