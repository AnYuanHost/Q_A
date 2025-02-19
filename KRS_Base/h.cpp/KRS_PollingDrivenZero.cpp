#include "KRS_PollingDrivenZero.h"

namespace Q_A {
	using namespace KRSPollingDrivenZero_Struct;

	bool KRSPollingDrivenZeroTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			return true;
		}
		return false;
	}

	Set KESPollingDrivenZero(EmptyElement, KRSPollingDrivenZeroTest);

	bool NewKRSPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 10;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewActiveMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_Map));

		NewKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManager));

		return true;
	}

	Map NewKRSPollingDrivenZero(&NullElementSet, &NullElementSet, NewKRSPollingDrivenZeroFunction);

	bool SetKRSPollingDrivenZeroEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_EES) &= GetEleOrder(Domain, 0);

		GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetKRSPollingDrivenZeroEES(&OrderedPairSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroEESFunction);

	bool SetKRSPollingDrivenZeroQuestionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_QuestionMap), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_QuestionMap) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroQuestionMap(&QuestionFlowMap, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroQuestionMapFunction);

	bool SetKRSPollingDrivenZeroPipelineFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_Pipeline), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_Pipeline) |= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroPipeline(&PDZ_KRS_Pipe, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroPipelineFunction);

	bool SetKRSPollingDrivenZeroUniversalMapSearcherFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_UMapSet), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_UMapSet) |= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroUniversalMapSearcher(&UniversalSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroUniversalMapSearcherFunction);

	bool SetKRSPollingDrivenZeroPrivateMapSearcherFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_PMapSet), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_PMapSet) |= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroPrivateMapSearcher(&UniversalSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroPrivateMapSearcherFunction);

	bool SetKRSPollingDrivenZeroRecursionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroRecursionMap(&QuestionFlowMap, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroRecursionMapFunction);

	bool ReleaseKRSPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Map));

		ReleaseKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManager));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseKRSPollingDrivenZero(&NullElementSet, &KRSPollingDrivenZero, ReleaseKRSPollingDrivenZeroFunction);

	bool KRSPollingDrivenZeroConstructMapDomainFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace RQNCMDPD_Domain;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, EES) |= GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(ParaOrder, EESParameter));

		GetEleOrder(ParaOrder, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Get);
		GetEleOrder(ParaOrder, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParaOrder, Range);

		return true;
	}

	Map KRSPollingDrivenZeroConstructMapDomain(&OrderedPairSet, &NullElementSet, KRSPollingDrivenZeroConstructMapDomainFunction);

	bool KRSPollingDrivenZeroDestructMapDomainFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace RQNCMDPD_Domain;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, EES) |= GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(ParaOrder, EESParameter));

		GetEleOrder(ParaOrder, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Put);
		GetEleOrder(ParaOrder, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_RelieveOccupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParaOrder, Range);

		return true;
	}

	Map KRSPollingDrivenZeroDestructMapDomain(&OrderedPairSet, &ElementOrderSet, KRSPollingDrivenZeroDestructMapDomainFunction);

	bool KRSPollingDrivenZeroConstructMapFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_PMapSet_Map), KRSPDZ_PMapSet_Select), NullElementSet)) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_PMapSet);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_PMapSet_Map), KRSPDZ_PMapSet_Select)).MapActive(
				ParaPair,
				Range
			);
		}

		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_UMapSet);
		SelectUniversalMapSearcherOrderFunction(ParaPair, Range);
		
		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		SuperIndexToElementRQFunction(GetEleOrder(Domain, 0), Range);

		if (NullElementSetTest(Range, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		return true;
	}

	Map KRSPollingDrivenZeroConstructMap(&OrderedPairSet, &NullElementSet, KRSPollingDrivenZeroConstructMapFunction);

	bool KRSPollingDrivenZeroRecursionReplaceFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map KRSPollingDrivenZeroRecursionReplace(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionReplaceFunction);

	bool KRSPollingDrivenZeroRecursionActiveFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element TractableNode;

		FirstTractableQuestionFlowMapFunction(*PDZQFMMap, CycleAddress);

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, TractableNode);

			if (GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) == QN_Tractable) {
				GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) = QN_Wait;

				GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, DomainTree);
				GetEleOrder(ParaPair, 1) |= Range;
				KRSPollingDrivenZeroConstructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, KRSPDZ_ActiveMap), 0));

				GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, RangeTree);
				GetEleOrder(ParaPair, 1) |= Range;
				KRSPollingDrivenZeroConstructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, KRSPDZ_ActiveMap), 1));

				GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, MapInformation);
				GetEleOrder(ParaPair, 1) |= Range;
				KRSPollingDrivenZeroConstructMapFunction(ParaPair, GetEleOrder(GetEleOrder(Range, KRSPDZ_ActiveMap), 2));

				ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

				GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) = QN_Success;
			}

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionActive(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionActiveFunction);

	bool KRSPollingDrivenZeroRecursionPushBackFunction(Element& Domain, Element& Range)
	{
		BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph));

		return true;
	}

	Map KRSPollingDrivenZeroRecursionPushBack(&NullElementSet, &KESPollingDrivenZero, KRSPollingDrivenZeroRecursionPushBackFunction);

	bool KRSPollingDrivenZeroRecursionRecycleFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionFlowMap_Struct;
		using namespace PDZRecursionStateCode;

		if (GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) == PDZ_End) {
			return true;
		}

		unsigned int midI;
		unsigned int PostIndex;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph);

		Element ProcessedNode;
		Element ZeroElement;

		FirstProcessedQuestionFlowMapFunction(*PDZQFMMap, CycleAddress);

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, ProcessedNode);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ProcessedNode, PostQuestionOrder)); midI+=2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI), NullElementSet)) {
					continue;
				}
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI));
				PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI | 0x1)) << 1;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex | 0x1));
				ZeroElementFunction(EmptyElement, ZeroElement);
			}

			BreakQuestionFlowMapFunction(CycleAddress, *PDZQFMMap);
			ZeroElementFunction(EmptyElement, ProcessedNode);

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF))
			= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedE))
			= UINT_MAX;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End));
		unsigned int LazyNumber = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_LazyNumber));

		if (End == LazyNumber) {
			return true;
		}
		if (End / (End - LazyNumber) > 10) {
			DefragmentQuestionFlowMapFunction(EmptyElement, *PDZQFMMap);
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionRecycle(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionRecycleFunction);

	bool KRSPollingDrivenZeroRecursionMainFunction(Element& Domain, Element& Range)
	{
		using namespace PDZRecursionStateCode;

		while (1) {
			KRSPollingDrivenZeroRecursionReplaceFunction(EmptyElement, Range);
			KRSPollingDrivenZeroRecursionActiveFunction(EmptyElement, Range);
			KRSPollingDrivenZeroRecursionPushBackFunction(EmptyElement, Range);
			KRSPollingDrivenZeroRecursionRecycleFunction(EmptyElement, Range);

			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) == PDZ_End) {
				break;
			}
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionMain(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionMainFunction);

	bool KRSPollingDrivenZeroReplaceFunction(Element& Domain, Element& Range)
	{
		using namespace KRSSolutionManager_Struct;
		using namespace Solution_Struct;
		using namespace SolutionStateCode;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		
		Element Solution;

		unsigned int midI;

		unsigned int SolutionPageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_SolutionManager), KRSSolutionParameter), KRSSolutionOrderPageSize));
		unsigned int SolutionEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_SolutionManager), KRSSolutionParameter), KRSSolutionOrderEnd));

		for (midI = 0; midI < SolutionEnd; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, KRSPDZ_SolutionManager);
			ReadKRSSolutionManagerFunction(ParaPair, Solution);

			if (NullElementSetTest(Solution, NullElementSet)) {
				continue;
			}

			if (GetUIntElement(GetEleOrder(Solution, SolutionState)) != Solution_Pending) {
				continue;
			}

			SolutionReplaceKRSQuestionFlowMapFunction(Solution, Range);

			LogoutKRSSolutionManagerFunction(UIntElement, GetEleOrder(Range, KRSPDZ_SolutionManager));
		}

		return true;
	}

	Map KRSPollingDrivenZeroReplace(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroReplaceFunction);

	bool KRSPollingDrivenZeroRecyclePDFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_StateCode;
		using namespace PollingDriven_Struct;

		unsigned int midI, midJ;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ZeroElement;

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, KRSPDZ_PDOrder)); midI++) {
			PollingDrivenComplateTestFunction(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), midI), BoolElement);

			if (GetBoolElement(BoolElement)) {
				PollingDrivenComplateFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), midI));

				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), midI), PD_NodeAddress));

				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, KRSPDZ_QuestionMap);
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, MapActiveState)) = QN_Success;
				ZeroElementFunction(EmptyElement, ZeroElement);

				ReleasePollingDrivenFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), midI));

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, KRSPDZ_PDOrder)) - 1;
				UIntNewElementOrderFunction(UIntElement, ZeroElement);
				for (midJ = 0; midJ < midI; midJ++) {
					GetEleOrder(ZeroElement, midJ) &= GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), midJ);
				}
				for (midJ++; midJ < GetEleOrderSize(GetEleOrder(Range, KRSPDZ_PDOrder)); midJ++) {
					GetEleOrder(ZeroElement, midJ - 1) &= GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), midJ);
				}

				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDOrder));
				GetEleOrder(Range, KRSPDZ_PDOrder) &= ZeroElement;
				midI--;
			}
		}

		return true;
	}

	Map KRSPollingDrigvenZeroRecyclePDFunction(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecyclePDFunction);

	bool KRSPollingDrivenZeroAllotPDFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map KRSPollingDrivenZeroAllotPD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroAllotPDFunction);

	bool KRSPollingDrivenZeroPushBackFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map KRSPollingDrivenZeroPushBack(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroPushBackFunction);

	bool KRSPollingDrivenZeroRecycleFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map KRSPollingDrivenZeroRecycle(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecycleFunction);

}