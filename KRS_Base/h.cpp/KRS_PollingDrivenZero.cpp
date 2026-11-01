#include "KRS_PollingDrivenZero.h"

#include"E_S_M\h.cpp\All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Polling_Base\h.cpp\All_Polling_Base.h"
#include"Solution\h.cpp\All_Solution.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"
#include"Thread_Base/h.cpp/All_Thread_Base.h"

#include<string>
#include<chrono>
#include<cstdio>
#include<excpt.h>

namespace Q_A {
	Element KRSPollingDrivenZero_MapSearcher;

	using namespace KRSPDZ_MS_Parameter;

	bool InitializeKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		GetUIntElement(UIntElement) = KRSPDZ_MS_MapNumber;

		UIntNewElementOrderFunction(UIntElement, KRSPollingDrivenZero_MapSearcher);

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Replace));
		memcpy_s(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Replace).KeySpace, 28,
			(char*)"KRSPollingDrivenZeroReplace", 28);

		GetUIntElement(UIntElement) = 30;
		ResizeElementFunction(UIntElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_RecyclePD));
		memcpy_s(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_RecyclePD).KeySpace, 30,
			(char*)"KRSPollingDrivenZeroRecyclePD", 30);

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_AllotPD));
		memcpy_s(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_AllotPD).KeySpace, 28,
			(char*)"KRSPollingDrivenZeroAllotPD", 28);

		GetUIntElement(UIntElement) = 29;
		ResizeElementFunction(UIntElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_PushBack));
		memcpy_s(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_PushBack).KeySpace, 29,
			(char*)"KRSPollingDrivenZeroPushBack", 29);

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Recycle));
		memcpy_s(GetEleOrder(KRSPollingDrivenZero_MapSearcher, KRSPDZ_MS_Recycle).KeySpace, 28,
			(char*)"KRSPollingDrivenZeroRecycle", 28);

		return true;
	}

	Map InitializeKRSPollingDrivenZero_MapSearcher(&NullElementSet, &NullElementSet, InitializeKRSPollingDrivenZero_MapSearcherFunction);

	bool SelectKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPDZ_MS_Parameter;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= Domain;

		for (unsigned int midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				return true;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectKRSPollingDrivenZero_MapSearcher(&SuperIndexSet, &UIntSet, SelectKRSPollingDrivenZero_MapSearcherFunction);

	bool InTestKRSPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPDZ_MS_Parameter;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;

		for (unsigned int midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPDZ_MS_Parameter;
		unsigned int midI;
		for (midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(KRSPollingDrivenZero_MapSearcher, midI));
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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

		NewPollingDrivenManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDManager));

		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Exit));

		return true;
	}

	Map NewKRSPollingDrivenZero(&NullElementSet, &NullElementSet, NewKRSPollingDrivenZeroFunction);

	bool SetKRSPollingDrivenZeroEESFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroRecursionMap(&QuestionFlowMap, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroRecursionMapFunction);

	bool ConstructKRSPollingDrivenZeroEESMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 7;

		UIntNewElementOrderFunction(UIntElement, Range);

		for (midI = 0; midI < 7; midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}

		GetEleOrder(Range, KRSPDZ_EES_Get).KeySpace = (char*) & GetElementEnvironmentSearcher;
		GetEleOrder(Range, KRSPDZ_EES_Read).KeySpace = (char*)&ReadElementEnvironmentSearcher;
		GetEleOrder(Range, KRSPDZ_EES_Put).KeySpace = (char*)&PutElementEnvironmentSearcher;
		GetEleOrder(Range, KRSPDZ_EES_Occupy).KeySpace = (char*)&OccupyElementEnvironmentSearcher;
		GetEleOrder(Range, KRSPDZ_EES_RelieveOccupy).KeySpace = (char*)&RelieveOccupyElementEnvironmentSearcher;
		GetEleOrder(Range, KRSPDZ_EES_Login).KeySpace = (char*)&LoginElementEnvironmentSearcher;
		GetEleOrder(Range, KRSPDZ_EES_Logout).KeySpace = (char*)&LogoutElementEnvironmentSearcher;

		return true;
	}

	Map ConstructKRSPollingDrivenZeroEESMap(&NullElementSet, &NullElementSet, ConstructKRSPollingDrivenZeroEESMapFunction);

	bool SetKRSPollingDrivenZeroEESMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;

		GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroEESMap(&ElementOrderSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroEESMapFunction);

	bool ConstructKRSPollingDrivenZeroThreadMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;

		for (midI = 0; midI < 3; midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}

		GetEleOrder(Range, KRSPDZ_Thread_Active).KeySpace = (char*)&NewAndActiveThread;
		GetEleOrder(Range, KRSPDZ_Thread_Test).KeySpace = (char*)&ThreadComplateTest;
		GetEleOrder(Range, KRSPDZ_Thread_Release).KeySpace = (char*)&ReleaseElement;

		return true;
	}

	Map ConstructKRSPollingDrivenZeroThreadMap(&NullElementSet, &NullElementSet, ConstructKRSPollingDrivenZeroThreadMapFunction);

	bool SetKRSPollingDrivenZeroThreadMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;

		GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_Thread_Map) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroThreadMap(&ElementOrderSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroThreadMapFunction);

	bool ReleaseKRSPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_QuestionMap), NullElementSet)) {
			ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));
		}

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap), NullElementSet)){
			ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Map));

		ReleaseKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManager));

		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_Exit), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Exit));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseKRSPollingDrivenZero(&NullElementSet, &KRSPollingDrivenZero, ReleaseKRSPollingDrivenZeroFunction);

	bool KRSPollingDrivenZeroConstructMapDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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

		GetEleOrder(ParaOrder, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Read);
		GetEleOrder(ParaOrder, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParaOrder, Range);

		return true;
	}

	Map KRSPollingDrivenZeroConstructMapDomain(&OrderedPairSet, &NullElementSet, KRSPollingDrivenZeroConstructMapDomainFunction);

	bool KRSPollingDrivenZeroDestructMapDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ZeroElement;

		ZeroElementFunction(EmptyElement, Range);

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

		ElementNameToSuperIndexRQFunction(GetEleOrder(Domain, 0), ZeroElement);

		if (NullElementSetTest(ZeroElement, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		SuperIndexToElementRQFunction(ZeroElement, Range);

		if (NullElementSetTest(Range, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		return true;
	}

	Map KRSPollingDrivenZeroConstructMap(&OrderedPairSet, &NullElementSet, KRSPollingDrivenZeroConstructMapFunction);

	bool KRSPollingDrivenZeroRecursionReplaceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);

		Element ExpandNodeOrder[KRSPDZ_MS_MapNumber];
		unsigned int ExpandNodeAddress[KRSPDZ_MS_MapNumber];

		unsigned int APIndex;
		unsigned int NodeNextAddress, NodeLastAddress;

		unsigned int ExpandMapInformation[KRSPDZ_MS_MapNumber] = {
			KRSPDZ_MS_Replace,
			KRSPDZ_MS_RecyclePD,
			KRSPDZ_MS_AllotPD,
			KRSPDZ_MS_PushBack,
			KRSPDZ_MS_Recycle,
		};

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

			// heuristic parent (inspire placeholder) keeps QN_Pending|0x100 until
			// SolutionReplace consumes it via RemoveNode -- skip expand.
			if ((GetUIntElement(GetEleOrder(PendingNode, QuestionNode_Struct::MapActiveState)) & 0x100) == 0x100) {
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}

			for (midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
				ExpandQuestionFlowMapFunction(*PDZQFMMap, UIntElement);

				ExpandNodeAddress[midI] = GetUIntElement(UIntElement);

				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ExpandNodeOrder[midI]);
			}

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

			ExpandNode |= ExpandNodeOrder[0];

			GetUIntElement(ExpandAddress) = ExpandNodeAddress[0];

			GetUIntElement(UIntElement) = QN_Tractable;
			SetQuestionNodeStateFunction(UIntElement, ExpandNode);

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

			CopyElementFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, ExpandMapInformation[0]),
				GetEleOrder(ExpandNode, MapInformation));

			ZeroElementFunction(EmptyElement, ExpandNode);

			for (midI = 1; midI < KRSPDZ_MS_MapNumber; midI++) {

				GetUIntElement(ExpandAddress) = ExpandNodeAddress[midI];

				ExpandNode |= ExpandNodeOrder[midI];

				GetUIntElement(LastExpandAddress) = ExpandNodeAddress[midI - 1];

				ZeroElement |= ExpandNodeOrder[midI - 1];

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

				CopyElementFunction(GetEleOrder(KRSPollingDrivenZero_MapSearcher, ExpandMapInformation[midI]),
					GetEleOrder(ExpandNode, MapInformation));

				Element* EleTest = &GetEleOrder(ExpandNode, MapInformation);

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

				GetUIntElement(LastExpandAddress) = GetUIntElement(ExpandAddress);

				ZeroElementFunction(EmptyElement, ExpandNode);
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

			// 挂起节点的 AntecedentQuestionOrder 可能为空（NewQuestionNode/
			// ConstructRecursionFlowMap/PostInspireQuestion 均不分配）——原版
			// PollingDrivenZero 在写槽前先 UIntNewElementOrderFunction 分配，
			// 移植时漏掉该行导致首次 expand 向空序写 0x0 崩溃（写 0x0 AV）。
			if (NullElementSetTest(GetEleOrder(PendingNode, AntecedentQuestionOrder), NullElementSet)) {
				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(PendingNode, AntecedentQuestionOrder));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 1));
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

			for (midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
				ZeroElementFunction(EmptyElement, ExpandNodeOrder[midI]);
			}
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionReplace(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionReplaceFunction);

	bool KRSPollingDrivenZeroRecursionActiveFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);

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
					Element& AM = GetEleOrder(Range, KRSPDZ_ActiveMap);
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 2));

					if (!NullElementSetTest(GetEleOrder(TractableNode, DomainTree), NullElementSet) &&
						GetEleOrder(TractableNode, DomainTree).Size != 0) {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, DomainTree);
						GetEleOrder(ParaPair, 1) |= Range;
						KRSPollingDrivenZeroConstructMapDomainFunction(ParaPair, GetEleOrder(AM, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
					}

					GetEleOrder(AM, 1) |= Range;

					GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, MapInformation);
					GetEleOrder(ParaPair, 1) |= Range;
					KRSPollingDrivenZeroConstructMapFunction(ParaPair, GetEleOrder(AM, 2));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

					if (!NullElementSetTest(GetEleOrder(AM, 2), NullElementSet)) {
						try {
							ActiveMapExecuteFunction(EmptyElement, AM);
						}
						catch (Element&) {
						}
						catch (...) {
						}
					}

					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 2));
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap));

		return true;
	}

	Map KRSPollingDrivenZeroRecursionPushBack(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionPushBackFunction);

	bool KRSPollingDrivenZeroRecursionRecycleFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);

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

			// 处理中节点可能已被并发移除——空节点取下标会崩溃，
			// 跳过本轮并推进游标。
			if (NullElementSetTest(ProcessedNode, NullElementSet)) {
				ZeroElementFunction(EmptyElement, ProcessedNode);
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ProcessedNode, PostQuestionOrder)); midI+=2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI), NullElementSet)) {
					continue;
				}
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI));
				PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI | 0x1)) << 1;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				// 前驱节点可能已被移除（读加固后返回空元素）——空元素
				// 取下标会解引用空指针，跳过。
				if (NullElementSetTest(ZeroElement, NullElementSet) ||
					(PostIndex | 0x1) >= GetEleOrderSize(GetEleOrder(ZeroElement, AntecedentQuestionOrder))) {
					ZeroElementFunction(EmptyElement, ZeroElement);
					continue;
				}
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
		// defrag 判定：End/(End-Lazy)>10 时整理碎片。碎片整理会重排节点
		// 地址，可能破坏内建 Post 链/PD 引用（启动验证阶段先禁用）。
		if (false && End / (End - LazyNumber) > 10) {
			DefragmentQuestionFlowMapFunction(EmptyElement, *PDZQFMMap);
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionRecycle(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionRecycleFunction);

#ifndef EXCEPTION_EXECUTE_HANDLER
#define EXCEPTION_EXECUTE_HANDLER 1
#endif
	// 崩溃指纹：追加到进程工作目录 svc_engine_crash.log
	// （与 ServiceDaemon/Thread_Base 的指纹同一文件）。
	static void PDZCrashLog(const char* Phase, unsigned int Code)
	{
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] [PDZ] phase=%s code=0x%08X\n",
				(unsigned long long)std::chrono::duration_cast<std::chrono::milliseconds>(
					std::chrono::steady_clock::now().time_since_epoch()).count(),
				Phase, Code);
			fclose(F);
		}
		fprintf(stderr, "[PDZ] phase=%s SEH code=0x%08X\n", Phase, Code);
		fflush(stderr);
	}

	// 单相 SEH 边界：Replace/Active/PushBack/Recycle 任一相访问冲突
	// 收敛为本轮跳过——引擎主循环存活、指纹落盘。SEH 不触发 C++
	// 栈回卷，相内 recursive_mutex 可能滞留——持锁线程即本线程，
	// 递归互斥下轮可重入；跨线程等锁风险按期一方案接受。
	__declspec(noinline) static bool PDZPhaseSafe(
		bool (*Fn)(Element&, Element&), Element& Eng, const char* Phase)
	{
		__try { return Fn(EmptyElement, Eng); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			PDZCrashLog(Phase, GetExceptionCode());
			return false;
		}
	}

	// 主循环前置判定 SEH 边界：RecursionState/Exit/QFM.End/SLM.End
	// 裸读收敛为 guard 指纹——返回 1 退出、0 继续、-1 本轮访问冲突。
	// 语义与原内联判定一致（含 Exit 置 PDZ_End 的副作用）。
	__declspec(noinline) static int PDZGuardSafe(Element& Eng)
	{
		using namespace PDZRecursionStateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSSolutionManager_Struct;
		__try {
			if (GetUIntElement(GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) == PDZ_End) {
				return 1;
			}
			if (!NullElementSetTest(GetEleOrder(Eng, KRSPDZ_Exit), NullElementSet) &&
				GetBoolElement(GetEleOrder(Eng, KRSPDZ_Exit))) {
				GetUIntElement(GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZ_End;
				return 1;
			}
			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Eng, KRSPDZ_QuestionMap), QFM_Parameter), QFM_End)) == 0 &&
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Eng, KRSPDZ_SolutionManager), KRSSolutionParameter), KRSSolutionOrderEnd)) == 0) {
				//break;
			}
			return 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			PDZCrashLog("guard", GetExceptionCode());
			return -1;
		}
	}

	bool KRSPollingDrivenZeroRecursionMainFunction(Element& Domain, Element& Range)
	{
		using namespace PDZRecursionStateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSSolutionManager_Struct;

		unsigned int GuardFaults = 0;
		while (1) {
			// 前置判定经 PDZGuardSafe：连续 8 次访问冲突视为引擎元素
			// 失效（同 PDZ_End 语义退出主循环，交外层层级处置）。
			int Guard = PDZGuardSafe(Range);
			if (Guard == 1) {
				break;
			}
			if (Guard < 0) {
				if (++GuardFaults >= 8) { break; }
				continue;
			}
			GuardFaults = 0;

			// 分相有界隔离：SEH 经 PDZPhaseSafe 收敛、C++ 异常经
			// catch 收敛——单相故障不终结主循环，指纹落盘可定位。
			try { PDZPhaseSafe(KRSPollingDrivenZeroRecursionReplaceFunction, Range, "replace"); }
			catch (...) {}
			try { PDZPhaseSafe(KRSPollingDrivenZeroRecursionActiveFunction, Range, "active"); }
			catch (...) {}
			try { PDZPhaseSafe(KRSPollingDrivenZeroRecursionPushBackFunction, Range, "pushback"); }
			catch (...) {}
			try { PDZPhaseSafe(KRSPollingDrivenZeroRecursionRecycleFunction, Range, "recycle"); }
			catch (...) {}
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionMain(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionMainFunction);

#ifndef EXCEPTION_EXECUTE_HANDLER
#define EXCEPTION_EXECUTE_HANDLER 1
#endif
	// SEH guard: stale solution slots (torn build-vs-replace race) are
	// skipped instead of crashing the whole replace round. W6 remains:
	// solution-slot ownership/generation redesign.
	static unsigned int SLMReplaceRound = 0;
static unsigned int SLMSlotBorn[8192];

	__declspec(noinline) static int ProcessSlotSafe(Element& Para, Element& Sol, Element& Eng)

{
		using namespace Solution_Struct;
		using namespace SolutionStateCode;
		__try {
			ReadKRSSolutionManagerFunction(Para, Sol);
			if (NullElementSetTest(Sol, NullElementSet)) return 2;
			if (GetUIntElement(GetEleOrder(Sol, SolutionState)) != Solution_Pending) return 3;
			SolutionReplaceKRSPollingDrivenFunction(Sol, Eng);
			return 1;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

	__declspec(noinline) static void LogoutSlotSafe(Element& Idx, Element& Mgr)
	{
		__try { LogoutKRSSolutionManagerFunction(Idx, Mgr); }
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	extern std::recursive_mutex SolutionManagerMutex;

	bool KRSPollingDrivenZeroReplaceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		std::lock_guard<std::recursive_mutex> SLMLock(SolutionManagerMutex);
		SLMReplaceRound++;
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
			// read+check+replace in one SEH guard; stale slot -> logout
			// so later rounds can login a fresh clean slot.
			int SlotResult = ProcessSlotSafe(ParaPair, Solution, Range);
			if (SlotResult == 0 || SlotResult == 1) {
				fprintf(stderr, "[RPL] slot=%u res=%d round=%u\n",
					midI, SlotResult, SLMReplaceRound);
				fflush(stderr);
			}
			if (SlotResult == 1) {
				SLMSlotBorn[midI & 8191] = SLMReplaceRound;
			}
			else if (SlotResult == 3) {
				// 完成槽宽限 GC：Logout 会 ReleaseSolution 释放整棵解法树，
				// 而部署节点仍以 |= 视图共享其中元素——仅在槽龄够老且
				// 全局无在飞执行时释放，其余留待下轮再判。
				// 真正的 Solution_Done 回写引用计数是期二项。
				if (SLMReplaceRound - SLMSlotBorn[midI & 8191] >= 64 &&
					QuestionFlowExecInFlight(EmptyElement) == 0) {
					GetUIntElement(UIntElement) = midI;
					LogoutSlotSafe(UIntElement, GetEleOrder(Range, KRSPDZ_SolutionManager));
					SLMSlotBorn[midI & 8191] = SLMReplaceRound;
				}
			}
			// SlotResult==1: keep the slot (state=Replacing). Nodes share
			// solution elements; releasing them here left dangling refs.
			// SlotResult==2: null slot — nothing to release, skip.
			ZeroElementFunction(EmptyElement, Solution);
		}

		return true;
	}

	Map KRSPollingDrivenZeroReplace(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroReplaceFunction);

	// 期一：PD 管理器槽探针 SEH 化——槽内 PD 元素在 Replace/Recycle
	// 竞态窗口内可能悬空（ThreadComplateTest+0x8 指纹）。探针/完成/
	// 移除各自独立防护：读坏槽→跳过；完成失败→节点滞留 Wait；
	// 移除失败→槽位滞留由轮空槽判定吸收。
	__declspec(noinline) static int PDProbeSafe(Element& Para, Element& PD, Element& BoolOut)
	{
		__try {
			ReadPollingDrivenManagerFunction(Para, PD);
			if (NullElementSetTest(PD, NullElementSet)) return 2;
			PollingDrivenComplateTestFunction(PD, BoolOut);
			return GetBoolElement(BoolOut) ? 1 : 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
	}

	__declspec(noinline) static bool PDFinishSafe(Element& PD)
	{
		__try { PollingDrivenComplateFunction(EmptyElement, PD); return true; }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	__declspec(noinline) static void PDMarkNodeSafe(Element& State, Element& PD)
	{
		using namespace PollingDriven_Struct;
		__try { SetQuestionNodeStateFunction(State, GetEleOrder(PD, PD_QuestionNode)); }
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	__declspec(noinline) static bool PDRemoveSafe(Element& Idx, Element& Mgr)
	{
		__try { RemovePollingDrivenManagerFunction(Idx, Mgr); return true; }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	bool KRSPollingDrivenZeroRecyclePDFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;
		using namespace PollingDriven_Struct;
		using namespace PollingDrivenManager_Struct;
		
		using namespace QuestionFlowMap_Struct;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element PDElement;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDManager), PDOrderParameter), PDOrderEnd));

		Element* EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDManager), PDOrder), 0);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, KRSPDZ_PDManager);
			int PDResult;
			try { PDResult = PDProbeSafe(ParaPair, PDElement, BoolElement); }
			catch (...) { PDResult = -1; }

			if (PDResult == 1) {
				try { PDFinishSafe(PDElement); } catch (...) {}

				GetUIntElement(UIntElement) = QN_Success;
				PDMarkNodeSafe(UIntElement, PDElement);

				GetUIntElement(UIntElement) = midI;
				try { PDRemoveSafe(UIntElement, GetEleOrder(Range, KRSPDZ_PDManager)); }
				catch (...) {}
			}
			// PDResult==-1：槽探针访问冲突——坏槽跳过不收割，
			// 指纹已由 PDZPhaseSafe(recycle) 之上的探针路径记录。

			ZeroElementFunction(EmptyElement, PDElement);
		}

		unsigned int EmptySize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_PDManager), PDOrderParameter), PDOrderEmptySize));

		// 期二：PD 管理器碎片整理在飞门控——defrag 搬移槽内
		// PD 元素，detached 线程的 PD_Thread/PD_MapElement 视图即刻
		// 悬垂；仅在全局无在飞执行时整理，其余留待下轮。
		if (End - EmptySize != 0 && QuestionFlowExecInFlight(EmptyElement) == 0) {
			if (End / (End - EmptySize) >= 10) {
				DefragmentPollingDrivenManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDManager));
			}
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecyclePD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecyclePDFunction);

	bool KRSPollingDrivenZeroAllotPDFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace PollingDriven_Struct;

		using namespace PollingDrivenManager_Struct;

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

		unsigned int UIntTest = GetUIntElement(CycleAddress);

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
				// 静默栅：收尾阶段阻断业务节点派发——白名单内
				// 基础设施/收尾图节点仍放行。节点保持 QN_Tractable
				// 滞留，由收尾判定忽略、引擎退出时随进程回收。
				if (QuestionFlowQuiesced(Range) &&
					!QuestionFlowQuiesceBypass(GetEleOrder(TractableNode, MapInformation))) {
					ZeroElementFunction(EmptyElement, TractableNode);
					GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
					continue;
				}
				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);

				NewPollingDrivenFunction(EmptyElement, PDElement);

				Element* EleTest = &GetEleOrder(Range, KRSPDZ_EES);

				SetQuestionNodePollingDrivenFunction(TractableNode, PDElement);

				GetEleOrder(PDElement, PD_EES) |= GetEleOrder(Range, KRSPDZ_EES);
				GetEleOrder(PDElement, PD_UMapSet) |= GetEleOrder(Range, KRSPDZ_UMapSet);
				GetEleOrder(PDElement, PD_PMapSet) |= GetEleOrder(Range, KRSPDZ_PMapSet);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_EES_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_Thread_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_Thread_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_PMapSet_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_PMapSet_Map);

				PollingDrivenMainFunction(EmptyElement, PDElement);

				AddPollingDrivenManagerFunction(PDElement, GetEleOrder(Range, KRSPDZ_PDManager));
			}

			ZeroElementFunction(EmptyElement, TractableNode);
			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map KRSPollingDrivenZeroAllotPD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroAllotPDFunction);

	bool KRSPollingDrivenZeroPushBackFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));

		return true;
	}

	Map KRSPollingDrivenZeroPushBack(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroPushBackFunction);

	bool KRSPollingDrivenZeroRecycleFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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

			// 处理中节点可能已被并发移除——空节点取下标会崩溃，
			// 跳过本轮并推进游标。
			if (NullElementSetTest(ProcessedNode, NullElementSet)) {
				ZeroElementFunction(EmptyElement, ProcessedNode);
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ProcessedNode, PostQuestionOrder)); midI += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI), NullElementSet)) {
					continue;
				}

				if (midI + 1 >= GetEleOrderSize(GetEleOrder(ProcessedNode, PostQuestionOrder))) {
					break;
				}
				PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI + 1)) * 2;

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(ProcessedNode, PostQuestionOrder), midI);
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

				// 引用的前驱节点可能已被并行结算/回收移除（读加固后返回
				// 空元素而非抛异常）——空节点无 AntecedentQuestionOrder，
				// 直接跳过，避免对空元素取下标。
				if (NullElementSetTest(ZeroElement, NullElementSet) ||
					PostIndex + 1 >= GetEleOrderSize(GetEleOrder(ZeroElement, AntecedentQuestionOrder))) {
					ZeroElementFunction(EmptyElement, ZeroElement);
					continue;
				}
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex + 1));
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


		// 退出判定：图中无"任务"——四链全空才终止。
		// 挂起节点是待替换任务；不可处理链承载被 Settle 认领、等待
		// 解法替换的节点以及 TraUntractable 业务节点——同属在途工作，
		// 漏数会在构建窗口内误判排空（Settle 后/Replace 前的空档）。
		if (LazyNumber == End ||
			(GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF)) == UINT_MAX &&
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingF)) == UINT_MAX &&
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

		unsigned int EmptyNumber, NodeNumber;

		Element SwapElement;

		if (End == LazyNumber) {
			return true;
		}
		if (End / (End - LazyNumber) > 10) {

			return 0;

			EmptyNumber = NodeNumber = 0;

			for (midI = 0; midI < End; midI++) {
				GetUIntElement(UIntElement) = midI;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, SwapElement);

				if (NullElementSetTest(SwapElement, NullElementSet)) {
					EmptyNumber++;
				}
				else {
					NodeNumber++;
				}
			}

			for (midI = End - 1; midI >= LeastAddress; midI--) {
				GetUIntElement(UIntElement) = midI;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				GetQuestionFlowMapFunction(ParaPair, SwapElement);

				switch (GetUIntElement(GetEleOrder(SwapElement, MapActiveState)) & 0x7) {
				case QN_TraUntractable:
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;

		Element QFMElement;
		NewQuestionFlowMapFunction(EmptyElement, QFMElement);
		SetKRSPollingDrivenZeroQuestionMapFunction(QFMElement, Range);

		return true;
	}

	Map KRSPollingDrivenZeroConstructQuestionFlowMap(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroConstructQuestionFlowMapFunction);

	bool KRSPollingDrivenZeroConstructRecursionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_AskReplace;

		return true;
	}

	Map KRSPollingDrivenZeroZeroRecursionFlowMap(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroZeroRecursionFlowMapFunction);
}