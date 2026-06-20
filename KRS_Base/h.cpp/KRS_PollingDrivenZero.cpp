#include "KRS_PollingDrivenZero.h"

#include"E_S_M\h.cpp\All_E_S_M.h"
#include"Polling_Base\h.cpp\All_Polling_Base.h"
#include"Solution\h.cpp\All_Solution.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"

#include<string>

namespace Q_A {
	Element KRSPollingDrivenZero_MapSearcher;

	using namespace KRSPDZ_MS_Parameter;

	bool InitializeKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		GetUIntElement(UIntElement) = KRSPDZ_MS_MapNumber << 1;

		UIntNewElementOrderFunction(UIntElement, KRSPollingDrivenZero_MapSearcher);

		Element NameTemplate;

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 28,
			(char*)"KRSPollingDrivenZeroReplace", 28);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Replace << 1));
		SuperIndexToElementRQFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Replace << 1),
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, (KRSPDZ_MS_Replace << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);

		GetUIntElement(UIntElement) = 30;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 30,
			(char*)"KRSPollingDrivenZeroRecyclePD", 30);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_RecyclePD << 1));
		SuperIndexToElementRQFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_RecyclePD << 1),
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, (KRSPDZ_MS_RecyclePD << 1) | 0x1));

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 28,
			(char*)"KRSPollingDrivenZeroAllotPD", 28);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_AllotPD << 1));
		SuperIndexToElementRQFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_AllotPD << 1),
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, (KRSPDZ_MS_AllotPD << 1) | 0x1));

		GetUIntElement(UIntElement) = 29;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 29,
			(char*)"KRSPollingDrivenZeroPushBack", 29);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_PushBack << 1));
		SuperIndexToElementRQFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_PushBack << 1),
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, (KRSPDZ_MS_PushBack << 1) | 0x1));

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 28,
			(char*)"KRSPollingDrivenZeroRecycle", 28);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Recycle << 1));
		SuperIndexToElementRQFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Recycle << 1),
			GetEleOrder(KRSPollingDrivenZero_MapSearcher, (KRSPDZ_MS_Recycle << 1) | 0x1));

		return true;
	}

	Map InitializeKRSPollingDrivenZero_MapSearcher(&NullElementSet, &NullElementSet, InitializeKRSPollingDrivenZero_MapSearcherFunction);

	bool SelectKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPDZ_MS_Parameter;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= Domain;

		for (unsigned int midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI << 1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Range |= GetEleOrder(KRSPollingDrivenZero_MapSearcher, (midI << 1) | 0x1);
				return true;
			}
		}
		return true;
	}

	Map SelectKRSPollingDrivenZero_MapSearcher(&SuperIndexSet, &NullElementSet, SelectKRSPollingDrivenZero_MapSearcherFunction);

	bool InTestKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPDZ_MS_Parameter;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;

		for (unsigned int midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI << 1);
			ElementEqualFunction(ParaPair, Range);
			if (GetBoolElement(Range)) {
				return true;
			}
		}
		GetBoolElement(Range) = false;
		return true;
	}

	Map InTestKRSPollingDrivenZero_MapSearcher(&SuperIndexSet, &BoolSet, InTestKRSPollingDrivenZero_MapSearcherFunction);

	bool ReleaseKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPDZ_MS_Parameter;
		unsigned int midI;
		for (midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI << 1));
		}
		ReleaseElementFunction(EmptyElement, KRSPollingDrivenZero_MapSearcher);
		return true;
	}

	Map ReleaseKRSPollingDrivenZero_MapSearcher(&NullElementSet, &NullElementSet, ReleaseKRSPollingDrivenZero_MapSearcherFunction);

	using namespace KRSPollingDrivenZero_Struct;

	bool KRSPollingDrivenZeroTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			return true;
		}
		return false;
	}

	Set KRSPollingDrivenZero(EmptyElement, KRSPollingDrivenZeroTest);

	bool NewKRSPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = KRSPDZ_OrderNumber;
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

		GetEleOrder(Range, KRSPDZ_PMapSet) |= GetEleOrder(Domain, 0);
		GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_PMapSet_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetKRSPollingDrivenZeroPrivateMapSearcher(&OrderedPairSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroPrivateMapSearcherFunction);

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

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_PMapSet_Map), NullElementSet)) {

			if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_PMapSet_Map), KRSPDZ_PMapSet_Select), NullElementSet)) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_PMapSet);
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_PMapSet_Map), KRSPDZ_PMapSet_Select)).MapActive(
					ParaPair,
					Range
				);
			}

		}

		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_UMapSet), NullElementSet)) {

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_UMapSet);
			SelectUniversalMapSearcherOrderFunction(ParaPair, Range);

		}
		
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
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace PDZRecursionStateCode;
		using namespace KRSPDZ_MS_Parameter;

		if (GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) == PDZ_End) {
			return true;
		}

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph);

		unsigned int APIndex;
		unsigned int NodeNextAddress, NodeLastAddress;

		FirstPendingQuestionFlowMapFunction(*PDZQFMMap, CycleAddress);

		Element PendingNode;
		Element ExpandNode;
		Element ZeroElement;

		Element ExpandAddress;
		NewUIntElementFunction(EmptyElement, ExpandAddress);
		Element LastExpandAddress;
		NewUIntElementFunction(EmptyElement, LastExpandAddress);

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, PendingNode);

			NodeLastAddress = GetUIntElement(GetEleOrder(PendingNode, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(PendingNode, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingF)) = NodeNextAddress;
			}
			if (NodeNextAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeNextAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
			}

			NewQuestionNodeFunction(EmptyElement, ExpandNode);
			ExpandQuestionFlowMapFunction(*PDZQFMMap, ExpandAddress);

			GetEleOrder(ExpandNode, AntecedentQuestionOrder) &= GetEleOrder(PendingNode, AntecedentQuestionOrder);
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ExpandNode, AntecedentQuestionOrder)); midI += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), midI), NullElementSet)) {
					continue;
				}
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), midI));
				APIndex = GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), midI | 0x1));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), APIndex << 1)) = GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
			}

			GetUIntElement(UIntElement) = QN_Tractable;
			SetQuestionNodeStateFunction(UIntElement, GetEleOrder(ExpandNode, MapActiveState));

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(ExpandNode, LastAddress)) = NodeLastAddress;
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE))
					= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableF))
					= GetUIntElement(ExpandAddress);
			}

			CopyElementFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Replace << 1),
				GetEleOrder(ExpandNode, MapInformation));

			GetEleOrder(ParaPair, 0) |= ExpandAddress;
			GetEleOrder(ParaPair, 1) &= ExpandNode;
			PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

			GetUIntElement(LastExpandAddress) = GetUIntElement(ExpandAddress);

			for (midI = 1; midI < KRSPDZ_MS_MapNumber; midI++) {
				NewQuestionNodeFunction(EmptyElement, ExpandNode);
				ExpandQuestionFlowMapFunction(*PDZQFMMap, ExpandAddress);

				GetEleOrder(ParaPair, 0) |= LastExpandAddress;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(ZeroElement, PostQuestionOrder));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1));
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1)) = 0;
				ZeroElementFunction(EmptyElement, ZeroElement);

				UIntNewElementOrderFunction(UIntElement, GetEleOrder(ExpandNode, AntecedentQuestionOrder));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 0));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 1));
				GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 0)) = GetUIntElement(LastExpandAddress);
				GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 1)) = 0;

				CopyElementFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI << 1),
					GetEleOrder(ExpandNode, MapInformation));

				GetUIntElement(UIntElement) = QN_TraUntractable;
				SetQuestionNodeStateFunction(UIntElement, ExpandNode);

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE));
				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);
					ZeroElementFunction(EmptyElement, ZeroElement);
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(ExpandAddress);
					GetUIntElement(GetEleOrder(ExpandNode, LastAddress)) = NodeLastAddress;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE))
						= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF))
						= GetUIntElement(ExpandAddress);
				}

				GetEleOrder(ParaPair, 0) |= ExpandAddress;
				GetEleOrder(ParaPair, 1) &= ExpandNode;
				PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

				GetUIntElement(LastExpandAddress) = GetUIntElement(ExpandAddress);
			}

			GetEleOrder(ParaPair, 0) |= LastExpandAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(ZeroElement, PostQuestionOrder));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1));
			GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0)) = GetUIntElement(CycleAddress);
			GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1)) = 0;
			ZeroElementFunction(EmptyElement, ZeroElement);

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(PendingNode, AntecedentQuestionOrder));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 0));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 1));
			GetUIntElement(GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 0)) = GetUIntElement(LastExpandAddress);
			GetUIntElement(GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 1)) = 0;

			GetUIntElement(UIntElement) = QN_Untractable;
			SetQuestionNodeStateFunction(UIntElement, PendingNode);

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(CycleAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(CycleAddress);
				GetUIntElement(GetEleOrder(PendingNode, LastAddress)) = NodeLastAddress;
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE))
					= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF))
					= GetUIntElement(CycleAddress);
			}

			ZeroElementFunction(EmptyElement, PendingNode);

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);

		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionReplace(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionReplaceFunction);

	bool KRSPollingDrivenZeroRecursionActiveFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element TractableNode;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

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

			if ((GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & 0x7) == QN_Tractable) {

				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);

				if (!NullElementSetTest(GetEleOrder(TractableNode, MapInformation), NullElementSet)) {

					GetEleOrder(GetEleOrder(Range, KRSPDZ_ActiveMap), 0) |= EmptyElement;

					GetEleOrder(GetEleOrder(Range, KRSPDZ_ActiveMap), 1) |= Range;

					GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, MapInformation);
					GetEleOrder(ParaPair, 1) |= Range;
					KRSPollingDrivenZeroConstructMapFunction(ParaPair, GetEleOrder(GetEleOrder(Range, KRSPDZ_ActiveMap), 2));

					ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));
				}

				GetUIntElement(UIntElement) = QN_Success;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);
			}

			ZeroElementFunction(EmptyElement, TractableNode);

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

	Map KRSPollingDrivenZeroRecursionPushBack(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionPushBackFunction);

	bool KRSPollingDrivenZeroRecursionRecycleFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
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

			RemoveQuestionFlowMapNodeFunction(CycleAddress, *PDZQFMMap);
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
		using namespace QuestionFlowMap_Struct;
		using namespace KRSSolutionManager_Struct;

		while (1) {
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) == PDZ_End) {
				break;
			}
			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_QuestionMap), QFM_Parameter), QFM_End)) == 0 &&
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_SolutionManager), KRSSolutionParameter), KRSSolutionOrderEnd)) == 0) {
				//break;
			}

			KRSPollingDrivenZeroRecursionReplaceFunction(EmptyElement, Range);
			KRSPollingDrivenZeroRecursionActiveFunction(EmptyElement, Range);
			KRSPollingDrivenZeroRecursionPushBackFunction(EmptyElement, Range);
			KRSPollingDrivenZeroRecursionRecycleFunction(EmptyElement, Range);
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

			SolutionReplaceKRSPollingDrivenFunction(Solution, Range);

			LogoutKRSSolutionManagerFunction(UIntElement, GetEleOrder(Range, KRSPDZ_SolutionManager));
		}

		return true;
	}

	Map KRSPollingDrivenZeroReplace(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroReplaceFunction);

	bool KRSPollingDrivenZeroRecyclePDFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;
		using namespace PollingDriven_Struct;
		using namespace PollingDrivenManager_Struct;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ZeroElement;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), PDOrderParameter), PDOrderEnd));

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, KRSPDZ_PDOrder);
			ReadPollingDrivenManagerFunction(ParaPair, ZeroElement);
			if (NullElementSetTest(ZeroElement, NullElementSet)) {
				continue;
			}
			PollingDrivenComplateTestFunction(ZeroElement, BoolElement);

			if (GetBoolElement(BoolElement)) {
				PollingDrivenComplateFunction(EmptyElement, ZeroElement);

				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(ZeroElement, PD_NodeAddress));

				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, KRSPDZ_QuestionMap);
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

				GetUIntElement(UIntElement) = QN_Success;
				SetQuestionNodeStateFunction(UIntElement, ZeroElement);

				ZeroElementFunction(EmptyElement, ZeroElement);

				RemovePollingDrivenManagerFunction(UIntElement, GetEleOrder(Range, KRSPDZ_QuestionMap));
			}
		}

		unsigned int EmptySize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDOrder), PDOrderParameter), PDOrderEmptySize));

		if (End != 0) {
			if (End / (End - EmptySize) >= 10) {
				DefragmentKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDOrder));
			}
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecyclePD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecyclePDFunction);

	bool KRSPollingDrivenZeroAllotPDFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace PollingDriven_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element* PDZQFMMap = &GetEleOrder(Range, KRSPDZ_QuestionMap);

		Element PDElement;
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

			if ((GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & 0x7) == QN_Tractable) {
				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);

				NewPollingDrivenFunction(EmptyElement, PDElement);

				SetPollingDrivenNodeAddressFunction(CycleAddress, PDElement);
				SetQuestionNodePollingDrivenFunction(TractableNode, PDElement);

				GetEleOrder(PDElement, PD_EES) |= GetEleOrder(Range, KRSPDZ_EES);
				GetEleOrder(PDElement, PD_UMapSet) |= GetEleOrder(Range, KRSPDZ_UMapSet);
				GetEleOrder(PDElement, PD_PMapSet) |= GetEleOrder(Range, KRSPDZ_PMapSet);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_EES_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_Thread_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_Thread_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_PMapSet_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_PMapSet_Map);

				PollingDrivenMainFunction(EmptyElement, PDElement);

				AddPollingDrivenManagerFunction(PDElement, GetEleOrder(Range, KRSPDZ_PDOrder));
			}

			ZeroElementFunction(EmptyElement, TractableNode);
			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map KRSPollingDrivenZeroAllotPD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroAllotPDFunction);

	bool KRSPollingDrivenZeroPushBackFunction(Element& Domain, Element& Range)
	{
		BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));

		return true;
	}

	Map KRSPollingDrivenZeroPushBack(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroPushBackFunction);

	bool KRSPollingDrivenZeroRecycleFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;
		using namespace PollingDriven_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element ProcessedNode;
		Element ZeroElement;

		Element* PDZQFMMap = &GetEleOrder(Range, KRSPDZ_QuestionMap);

		unsigned int midI, midJ;
		unsigned int PostIndex;

		FirstProcessedQuestionFlowMapFunction(*PDZQFMMap, CycleNextAddress);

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

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ProcessedNode, PostQuestionOrder)); midI += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI), NullElementSet)) {
					continue;
				}

				PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), (midI | 0x1) << 1));
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI);
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex | 0x1));
				ZeroElementFunction(EmptyElement, ZeroElement);

				RemoveQuestionFlowMapNodeFunction(CycleAddress, *PDZQFMMap);
				ZeroElementFunction(EmptyElement, ProcessedNode);
			}

			ZeroElementFunction(EmptyElement, ProcessedNode);
			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);


			GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF))
				= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedE))
				= UINT_MAX;

			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End));
			unsigned int LazyNumber = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_LazyNumber));

			if (LazyNumber == End ||
				(GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF)) == UINT_MAX &&
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF)) == UINT_MAX &&
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableF)) == UINT_MAX)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState))
					= PDZRecursionStateCode::PDZ_End;
				return true;
			}

			unsigned int LeastAddress = End - LazyNumber;

			unsigned int EmptyAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_FirstEmpty));
			unsigned int FirstNodeAddress = 0, EndNodeAddress = 0;
			unsigned int NodeLastAddress, NodeNextAddress;

			Element SwapElement;

			if (End == LazyNumber) {
				return true;
			}
			if (End / (End - LazyNumber) > 10) {
				for (midI = End - 1; midI >= LeastAddress; midI--) {
					GetUIntElement(UIntElement) = midI;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					GetQuestionFlowMapFunction(ParaPair, SwapElement);

					if ((GetUIntElement(GetEleOrder(SwapElement, MapActiveState)) &0x7) == QN_Wait) {
						for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Range, KRSPDZ_PDOrder)); midJ++) {
							GetUIntElement(UIntElement) = midJ;
							GetEleOrder(ParaPair, 0) |= UIntElement;
							GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, KRSPDZ_PDOrder);
							ReadKRSSolutionManagerFunction(ParaPair, ZeroElement);
							if (GetUIntElement(GetEleOrder(ZeroElement, PD_NodeAddress)) == midI) {
								GetUIntElement(GetEleOrder(ZeroElement, PD_NodeAddress)) = EmptyAddress;
								ZeroElementFunction(EmptyElement, ZeroElement);
								break;
							}
							ZeroElementFunction(EmptyElement, ZeroElement);
						}
					}

					switch (GetUIntElement(GetEleOrder(SwapElement, MapActiveState)) & 0x7) {
					case QN_Untractable:
						FirstNodeAddress = QFM_UntractableF;
						EndNodeAddress = QFM_UntractableE;
						break;
					case QN_Pending:
						FirstNodeAddress = QFM_PendingF;
						EndNodeAddress = QFM_PendingE;
						break;
					case QN_Processed:
						FirstNodeAddress = QFM_ProcessedF;
						EndNodeAddress = QFM_ProcessedE;
						break;
					default:
						FirstNodeAddress = QFM_TractableF;
						EndNodeAddress = QFM_TractableE;
						break;
					}

					NodeLastAddress = GetUIntElement(GetEleOrder(SwapElement, LastAddress));
					NodeNextAddress = GetUIntElement(GetEleOrder(SwapElement, NextAddress));
					if (NodeNextAddress != UINT_MAX) {
						GetUIntElement(UIntElement) = NodeNextAddress;
						GetEleOrder(ParaPair, 0) |= UIntElement;
						GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
						ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
						GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = EmptyAddress;
						ZeroElementFunction(ParaPair, ZeroElement);
					}
					else {
						GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), FirstNodeAddress)) = EmptyAddress;
					}
					if (NodeLastAddress != UINT_MAX) {
						GetUIntElement(UIntElement) = NodeLastAddress;
						GetEleOrder(ParaPair, 0) |= UIntElement;
						GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
						ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
						GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = EmptyAddress;
						ZeroElementFunction(ParaPair, ZeroElement);
					}
					else {
						GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), EndNodeAddress)) = EmptyAddress;
					}

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, AntecedentQuestionOrder)); midJ += 2) {
						if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ), NullElementSet)) {
							continue;
						}

						PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ | 0x1)) << 1;
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ);
						GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
						ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
						GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), PostIndex)) = EmptyAddress;
						ZeroElementFunction(EmptyElement, ZeroElement);
					}
					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, PostQuestionOrder)); midJ += 2) {
						if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ), NullElementSet)) {
							continue;
						}

						PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ | 0x1)) << 1;
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ);
						GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
						ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
						GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex)) = EmptyAddress;
						ZeroElementFunction(EmptyElement, ZeroElement);
					}

					GetUIntElement(UIntElement) = EmptyAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) &= SwapElement;
					PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

					for (midJ = EmptyAddress + 1; midJ < LeastAddress; midJ++) {
						GetUIntElement(UIntElement) = midJ;
						GetEleOrder(ParaPair, 0) |= UIntElement;
						GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
						ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
						if (NullElementSetTest(ZeroElement, NullElementSet)) {
							EmptyAddress = midJ;
							break;
						}
						ZeroElementFunction(EmptyElement, ZeroElement);
					}
					if (midJ == LeastAddress) {
						break;
					}
				}
			}

			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_PageSize));
			unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_RetainSize));
			unsigned int AimOrderSize = (LeastAddress + RetainSize * PageSize - 1) + 1;

			if (AimOrderSize < GetEleOrderSize(GetEleOrder(*PDZQFMMap, QFM_Order))) {
				GetUIntElement(UIntElement) = AimOrderSize;
				Element EleOrder;
				UIntNewElementOrderFunction(UIntElement, EleOrder);
				for (midI = 0; midI < AimOrderSize; midI++) {
					GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Order), midI);
				}
				for (midI; midI < GetEleOrderSize(GetEleOrder(*PDZQFMMap, QFM_Order)); midI++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Order), midI));
				}
				ReleaseElementFunction(EmptyElement, GetEleOrder(*PDZQFMMap, QFM_Order));
				GetEleOrder(*PDZQFMMap, QFM_Order) &= EleOrder;
			}

			GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_LazyNumber)) = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_FirstEmpty)) = UINT_MAX;
			GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End)) = LeastAddress;
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecycle(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecycleFunction);

	bool KRSPollingDrivenZeroConstructQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		Element QFMElement;
		NewQuestionFlowMapFunction(EmptyElement, QFMElement);
		SetKRSPollingDrivenZeroQuestionMapFunction(QFMElement, Range);

		return true;
	}

	Map KRSPollingDrivenZeroConstructQuestionFlowMap(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroConstructQuestionFlowMapFunction);

	bool KRSPollingDrivenZeroConstructRecursionFlowMapFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RQFMElement;
		NewQuestionFlowMapFunction(EmptyElement, RQFMElement);

		Element RecursionNode;

		NewQuestionNodeFunction(EmptyElement, RecursionNode);
		CopyElementFunction(RecursionMapSuperIndex, GetEleOrder(RecursionNode, MapInformation));
		GetUIntElement(GetEleOrder(RecursionNode, MapActiveState)) = QN_Pending;

		ExpandQuestionFlowMapFunction(RQFMElement, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= RecursionNode;
		PutQuestionFlowMapFunction(ParaOrder, RQFMElement);

		GetUIntElement(GetEleOrder(GetEleOrder(RQFMElement, QFM_FEAddress), QFM_PendingE))
			= GetUIntElement(GetEleOrder(GetEleOrder(RQFMElement, QFM_FEAddress), QFM_PendingF))
			= GetUIntElement(UIntElement);

		SetKRSPollingDrivenZeroRecursionMapFunction(RQFMElement, Range);

		GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_AskReplace;

		return true;
	}

	Map KRSPollingDrivenZeroConstructRecursionFlowMap(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroConstructRecursionFlowMapFunction);

	bool KRSPollingDrivenZeroZeroRecursionFlowMapFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_AskReplace;

		return true;
	}

	Map KRSPollingDrivenZeroZeroRecursionFlowMap(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroZeroRecursionFlowMapFunction);
}