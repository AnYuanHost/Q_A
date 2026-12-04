#include <cstdarg>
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
#include<thread>
#include<atomic>
#include<unordered_map>
#include<cstdio>
#include<excpt.h>
#include<Windows.h>

namespace Q_A {
	Element KRSPollingDrivenZero_MapSearcher;

	// ── 问答流图维护闸门（2026-11-24）────────────────────────────────────
	// 维护知识库（QuestionFlowMaintain）在**同一条语句**里完成
	// "悬停后推 → 压实/缩容 → 恢复后推"：
	//   gPDZPushBackSuspend：后推相位短路。压实时地址会变，后推按地址追写
	//     链指针会踩空；同时也保证压实期间没有新问题被推入。
	//   gBootstrapBuildBlock 定义在 Bootstrap_Base（阻断新解决方案投入）。
	std::atomic<bool> gPDZPushBackSuspend{ false };

	// 例行诊断开关：QA_DIAG=1 时输出 [BK]/[CT]/[PIQ]/[WD]/[RPL]/[CHN] 等
	// 周期探针；崩溃/AV 指纹（fprintf 直写）不受控。
	static void SvcDiagF(const char* Fmt, ...)
	{
		static int Dbg = -1;
		if (Dbg < 0) {
			char* E = nullptr; size_t EL = 0;
			Dbg = (_dupenv_s(&E, &EL, "QA_DIAG") == 0 && E != nullptr) ? 1 : 0;
			if (E) free(E);
		}
		if (!Dbg) return;
		va_list A; va_start(A, Fmt); vfprintf(stderr, Fmt, A); va_end(A); fflush(stderr);
	}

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

		// 期二环判：链长不可能超过 QFM_End——超限即成环，跳出并留指纹。
		unsigned int PDZChainCap = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End)) + 64;
		if (PDZChainCap > 0x400000u) { PDZChainCap = 0x400000u; }
		unsigned int PDZChainIter = 0;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}
			if (++PDZChainIter > PDZChainCap) {
				SvcDiagF("[CYC] recursion-replace addr=%u cap=%u\n",
					GetUIntElement(CycleAddress), PDZChainCap);
				fflush(stderr);
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, PendingNode);

			// 空节点防线：Pending 链地址被摘除后 Read 返回空——
			// 裸取 MapActiveState 即 AV（持锁崩→锁泄漏→全图超时）。
			if (NullElementSetTest(PendingNode, NullElementSet)) {
				ZeroElementFunction(EmptyElement, PendingNode);
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}
			// heuristic parent (inspire placeholder) keeps QN_Pending|0x100 until
			// SolutionReplace consumes it via RemoveNode -- skip expand.
			if ((GetUIntElement(GetEleOrder(PendingNode, QuestionNode_Struct::MapActiveState)) & 0x100) == 0x100) {
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}

			// 机件图自重建退避：机件图根节点（MI 含 "RecursionMap"）在每轮
			// 机件跑完后被 BackPush 提升为 Tractable，再次展开成 5 个机件
			// 节点。无真实业务工作时这个循环纯空转——[WB] 实证 24 步内 5 个
			// 机件节点各回写 2560 次，QFM 锁占用 >90%，AllotPD 异步派单
			// 线程在入口饿死，业务链永不推进（CalcWaitItem 30s 等待空转）。
			// 同一地址连续展开间隔 <3ms 即跳过本轮到下一轮。
			{
				Element& MIE = GetEleOrder(PendingNode, MapInformation);
				if (MIE.KeySpace != nullptr && MIE.Size > 8) {
					unsigned int TN = MIE.Size < 32 ? MIE.Size : 32;
					char T[40];
					memcpy(T, MIE.KeySpace, TN);
					T[TN] = 0;
					if (strstr(T, "RecursionMap") != nullptr) {
						static thread_local unsigned int LastExpAddr = UINT_MAX;
						static thread_local unsigned long long LastExpMs = 0;
						unsigned int CurA = GetUIntElement(CycleAddress);
						unsigned long long NowMs = GetTickCount64();
						if (CurA == LastExpAddr && (NowMs - LastExpMs) < 3) {
							GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
							continue;
						}
						LastExpAddr = CurA;
						LastExpMs = NowMs;
					}
				}
			}

			bool ExpandFailed = false;
			for (midI = 0; midI < KRSPDZ_MS_MapNumber; midI++) {
				PDZExpandCallerId = 1;
				ExpandQuestionFlowMapFunction(*PDZQFMMap, UIntElement);

				ExpandNodeAddress[midI] = GetUIntElement(UIntElement);
				// 展开落点指纹：机件图（End<8）5 次展开在 LazyNumber>0 时
				// 复用空槽，地址可能不连续——ante 表若按槽序回填就与真实
				// 落点脱节，节点会去等一个恒空的地址（AllotPD ante=2 实证）。
				{
					using namespace QuestionFlowMap_Struct;
					unsigned int QE = 0;
					try {
						QE = GetUIntElement(GetEleOrder(
							GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End));
					}
					catch (...) {}
					if (QE < 8) {
						static unsigned int s_ExpN = 0;
						if (++s_ExpN <= 40) {
							SvcDiagF("[EXP] i=%u addr=%u qend=%u\n",
								midI, ExpandNodeAddress[midI], QE);
						}
					}
				}
				// Expand 失败哨兵：链构不出即跳过本轮——
				// 滞留挂起节点下轮重试，优于半成品链。
				if (ExpandNodeAddress[midI] == UINT_MAX) {
					ExpandFailed = true;
					break;
				}

				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ExpandNodeOrder[midI]);
			}
			if (ExpandFailed) {
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(PendingNode, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(PendingNode, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet)) {
					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
				}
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
				if (!NullElementSetTest(ZeroElement, NullElementSet)) {
					GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
			}

			if (NullElementSetTest(ExpandNodeOrder[0], NullElementSet)) {
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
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

	static volatile unsigned int PDZLastActiveNode = UINT_MAX;
	static volatile unsigned int PDZLastExecNode = UINT_MAX;
	static volatile unsigned int PDZLastActiveStage = 0;
	static volatile unsigned long long PDZLastActiveMIKeySpace = 0;
	static volatile unsigned int PDZLastActiveMISize = 0;
	static volatile unsigned long long PDZLastActiveMIPtr = 0;
	static volatile unsigned long long PDZLastActiveMapPtr = 0;
	static volatile unsigned long long PDZLastActiveMapFn = 0;
	static char PDZLastActiveMIText[80] = { 0 };

	// 问题图派单心跳：AllotPD 每成功派单一个 QN_Tractable 节点即刷新。
	// 轮主循环据此做空转退避；宿主侧据其诊断死循环并触发自愈重投。
	static inline unsigned long long PDZNowMs()
	{
		// 与宿主侧 GetTickCount64 同一时间基准（心跳跨 TU 比较）。
		return (unsigned long long)GetTickCount64();
	}
	volatile unsigned long long PDZLastQuestionWorkTick = 0;

	// diag accessors for cross-TU probes (unbound-leaf attribution).
	unsigned int PDZDiagLastAllotNode() { return PDZLastActiveNode; }
	// 派单相位内部阶段（无锁可读）：AllotPD 持 QFM 锁期间进程可能整体
	// 停摆，外部只能靠这个 volatile 判断"卡在哪一步"。201/204 只有
	// "进入/返回"两档，区分不了"等链头/读节点/建参/派单/补链扫描"。
	unsigned int PDZDiagAllotStage() { return PDZLastActiveStage; }
	// 当前派单节点的 MI（无锁可读的静态副本）：卡死时唯一能回答
	// "卡在哪个节点的执行里"的信息。KeySpace 可能已回收，用副本。
	const char* PDZDiagAllotMI() { return PDZLastActiveMIText; }
	unsigned int PDZDiagLastStage() { return PDZLastActiveStage; }
	const char* PDZDiagLastAllotMI() { return PDZLastActiveMIText; }
	// 单调派单序号：AllotPD 每派单一个问答流图节点 +1——沙盒
	// 步进据此判定"节点开始被轮询机分配"（比毫秒心跳可靠：
	// 同毫秒内多次派单不会撞车）。
	volatile unsigned long long PDZAllotSeq = 0;
	// 派单进度读取（看门狗用）：busy 长期为 1 但序号不推进 = 派单线程卡死。
	unsigned long long PDZDiagAllotSeq() { return PDZAllotSeq; }
	// 沙盒步进泵线程标记（TLS）：置位时 RecursionActive 跳过机件图
	// KRSPollingDrivenZeroAllotPD 节点的内联执行——业务派单由 SandboxAllotAsync
	// 工作线程承担，机件节点重复内联会把等待型 PD（ServiceFormReceipt≤60s/
	// CalcWaitItem≤30s）跑在 step 请求线程上阻塞整个 daemon。非沙盒线程恒 false。
	thread_local bool PDZInSandboxStepPump = false;
	// 派单日志环：每派发一个问答流图节点记录 {seq,addr(QFM槽),label} —
	// 沙盒语义步进据此上报"本波派单了哪些节点"，前端按波次成组点亮
	// 并行节点。读取方以 seq 区间切片，环满覆最旧——64 条远超单波。
	struct PDZAllotLogEntry {
		unsigned long long Seq;
		unsigned int Addr;
		char Label[64];
	};
	static PDZAllotLogEntry PDZAllotLog[64];
	static volatile unsigned int PDZAllotLogHead = 0;
	static void PDZAllotLogPush(unsigned int Addr, Element& MI)
	{
		PDZAllotLogEntry& E = PDZAllotLog[PDZAllotLogHead % 64];
		PDZAllotLogHead++;
		E.Seq = PDZAllotSeq;
		E.Addr = Addr;
		E.Label[0] = 0;
		__try {
			unsigned int N = MI.Size < sizeof(E.Label) - 1 ? MI.Size : (unsigned int)sizeof(E.Label) - 1;
			if (MI.KeySpace != nullptr && N != 0) {
				memcpy(E.Label, MI.KeySpace, N);
				E.Label[N] = 0;
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { E.Label[0] = 0; }
	}
	// 跨 TU 读取：seq > AfterSeq 的条目按序拷贝到 Addrs/Labels（label 以
	// ' ' 结尾，越界截断），返回条数。volatile 读竞态只可能丢最新一
	// 条——调用方（沙盒 step）读取时派单已停于本轮，无实际竞态。
	unsigned int PDZAllotLogRead(unsigned long long AfterSeq,
		unsigned int* Addrs, unsigned long long* Seqs,
		char* Labels, unsigned int Max, unsigned int LabelCap)
	{
		unsigned int N = 0;
		for (unsigned int I = 0; I < 64 && N < Max; I++) {
			PDZAllotLogEntry& E = PDZAllotLog[I];
			if (E.Seq <= AfterSeq) continue;
			Addrs[N] = E.Addr;
			Seqs[N] = E.Seq;
			if (Labels != nullptr && LabelCap != 0) {
				unsigned int C = 0;
				for (; C + 1 < LabelCap && E.Label[C] != 0; C++)
					Labels[N * LabelCap + C] = E.Label[C];
				Labels[N * LabelCap + C] = 0;
			}
			N++;
		}
		// 环迭代序≠派单序：按 Seq 排序返回（条数少，插排即可）。
		for (unsigned int I = 1; I < N; I++) {
			unsigned int A = Addrs[I]; unsigned long long S = Seqs[I];
			char L[64]; memcpy(L, Labels + I * LabelCap, LabelCap);
			int J = (int)I - 1;
			while (J >= 0 && Seqs[J] > S) {
				Addrs[J + 1] = Addrs[J]; Seqs[J + 1] = Seqs[J];
				memcpy(Labels + (J + 1) * LabelCap, Labels + J * LabelCap, LabelCap);
				J--;
			}
			Addrs[J + 1] = A; Seqs[J + 1] = S;
			memcpy(Labels + (J + 1) * LabelCap, L, LabelCap);
		}
		return N;
	}
	static volatile unsigned int PDZIdleStreak = 0;
	// AllotPD 执行中标记：派单函数运行期间置 1——宿主侧重投/探针
	// 据此区分"长时间派单中"与"循环死链无派单"两种心跳静止。
	volatile unsigned int PDZAllotActive = 0;

	__declspec(noinline) static void PDZCaptureActiveMI(Element& MI)
	{
		PDZLastActiveMISize = MI.Size;
		PDZLastActiveMIPtr = (unsigned long long)(uintptr_t)MI.KeySpace;
		PDZLastActiveMIText[0] = 0;
		__try {
			unsigned int N = MI.Size < sizeof(PDZLastActiveMIText) - 1 ? MI.Size : sizeof(PDZLastActiveMIText) - 1;
			if (MI.KeySpace != nullptr && N != 0) {
				memcpy(PDZLastActiveMIText, MI.KeySpace, N);
				PDZLastActiveMIText[N] = 0;
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			memcpy(PDZLastActiveMIText, "<bad-mi>", 9);
		}
	}

	__declspec(noinline) static MapFunction PDZActiveMapFnSafe(Element& MapEle)
	{
		__try { return GetMapElement(MapEle).MapActive; }
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		return nullptr;
	}
	}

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

		unsigned int PDZIterGuard = 0;
		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}
			if (++PDZIterGuard > 4096u) {
			SvcDiagF("[ACT] iter-overflow addr=%u mitxt=%s\n",
					GetUIntElement(CycleAddress), PDZLastActiveMIText);
				fflush(stderr);
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			PDZLastActiveNode = GetUIntElement(CycleAddress);
			PDZLastActiveStage = 1;
			ReadQuestionFlowMapFunction(ParaPair, TractableNode);
			PDZLastActiveStage = 2;

			unsigned int TNState = 0;
			if (SafeReadQuestionNodeState(TractableNode, TNState) && TNState == QN_Tractable) {

				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);
				PDZLastActiveMIKeySpace = 0;


				if (!NullElementSetTest(GetEleOrder(TractableNode, MapInformation), NullElementSet)) {
					PDZCaptureActiveMI(GetEleOrder(TractableNode, MapInformation));
					PDZLastActiveMIKeySpace = (unsigned long long)(uintptr_t)GetEleOrder(TractableNode, MapInformation).KeySpace;
					Element& AM = GetEleOrder(Range, KRSPDZ_ActiveMap);
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 2));

						PDZLastActiveStage = 3;
					try {
					if (!NullElementSetTest(GetEleOrder(TractableNode, DomainTree), NullElementSet) &&
						GetEleOrder(TractableNode, DomainTree).Size != 0) {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, DomainTree);
						GetEleOrder(ParaPair, 1) |= Range;
						KRSPollingDrivenZeroConstructMapDomainFunction(ParaPair, GetEleOrder(AM, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
					}
					}
					catch (...) {
						SvcDiagF("[ALOT] dom-exc node=%u\n", GetUIntElement(CycleAddress));
						fflush(stderr);
					}

					GetEleOrder(AM, 1) |= Range;

						PDZLastActiveStage = 4;
					try {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(TractableNode, MapInformation);
					GetEleOrder(ParaPair, 1) |= Range;
					KRSPollingDrivenZeroConstructMapFunction(ParaPair, GetEleOrder(AM, 2));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
					}
					catch (...) {
						SvcDiagF("[ALOT] map-exc node=%u\n", GetUIntElement(CycleAddress));
						fflush(stderr);
					}

					if (!NullElementSetTest(GetEleOrder(AM, 2), NullElementSet)) {
						try {
							PDZLastActiveNode = GetUIntElement(CycleAddress);
							PDZLastActiveMapPtr = (unsigned long long)(uintptr_t)GetEleOrder(AM, 2).KeySpace;
							MapFunction ActiveFn = PDZActiveMapFnSafe(GetEleOrder(AM, 2));
							PDZLastActiveMapFn = (unsigned long long)(uintptr_t)ActiveFn;
							PDZLastActiveStage = 5;
							// 沙盒步进泵线程：业务派单已由 SandboxAllotAsync 工作线程
							// 承担，跳过机件图 AllotPD 节点的重复内联执行——否则等待型
							// PD 在 step 线程同步烧满超时（60s），期间所有 op 超时。
							// 节点仍按 Wait→Success 走完机件生命周期；非沙盒线程不受影响。
							// The step pump already runs each heavy machinery phase as a
							// dedicated call (RecReplace/Replace/RecActive/RecPushBack/
							// RecRecycle/RecyclePD). Inline-executing the same node here
							// repeated the O(n) chain walk every iteration WHILE HOLDING
							// the QFM lock -> the async allot worker starved at the
							// AllotPD entry ([WD] qfm=<pump tid>/1 + allot=1 parked,
							// step crawling at ~48/2min). Safe to skip now: the write-back
							// gate below accepts QN_Tractable too, so a skipped node still
							// settles to Success instead of looping on the chain.
							// 只跳过 AllotPD：业务派单已由 SandboxAllotAsync 工作
							// 线程 + step 泵序列承担，内联再跑会同步执行等待型 PD
							// （60s）把 step 拖死。其余机件节点（Replace/RecyclePD/
							// PushBack/Recycle）必须内联执行——step 泵序列里没有
							// KRSPollingDrivenZeroRecycle 相位，跳过它等于业务节点
							// 永不回收，机件图空转（stage=22 无限循环实证）。
							bool PumpOwnedPhase = PDZInSandboxStepPump &&
								ActiveFn == (MapFunction)KRSPollingDrivenZeroAllotPDFunction;
							if (ActiveFn != nullptr && MapSetTest(GetEleOrder(AM, 2), MapSet) &&
								!PumpOwnedPhase) {
								PDZLastExecNode = GetUIntElement(CycleAddress);
								ActiveMapExecuteFunction(EmptyElement, AM);
								PDZLastExecNode = UINT_MAX;
							}
							else {
								SvcDiagF("[AMN] node=%u misz=%u map=%p fn=%p mitxt=%s\n",
									GetUIntElement(CycleAddress), PDZLastActiveMISize,
									(void*)(uintptr_t)PDZLastActiveMapPtr,
									(void*)(uintptr_t)PDZLastActiveMapFn, PDZLastActiveMIText);
								fflush(stderr);
							}
							PDZLastActiveStage = 6;
						}
						catch (Element&) {
						}
						catch (...) {
						}
					}
					else {
						SvcDiagF("[ALOT] amnull node=%u misz=%u\n",
							GetUIntElement(CycleAddress), PDZLastActiveMISize);
						fflush(stderr);
					}

					PDZLastActiveStage = 17;
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(AM, 2));
					PDZLastActiveStage = 18;
				}

				// 执行中节点可能被 Replace/Remove/Defragment 移除或搬迁，
				// 改为按 CycleAddress 重读 + QN_Wait/MI 指针身份校验后回写。
				PDZLastActiveStage = 19;
				ZeroElementFunction(EmptyElement, TractableNode);
				GetEleOrder(ParaPair, 0) |= CycleAddress;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, TractableNode);
				PDZLastActiveStage = 20;
				unsigned int WBState; Element* WBMI = nullptr;
				// Write-back gate widened: a node executed inline here may
				// still read back as Tractable when the machinery function
				// itself never moved it to Wait (Recycle/Replace/PushBack
				// work on the chain, not on this node). Leaving it Tractable
				// re-dispatched the same node every pump round while HOLDING
				// the QFM lock -> async allot worker starved at AllotPD entry
				// ([WD] qfm=<pump tid>/1 + allot=1 parked, stage=6
				// mi=KRSPollingDrivenZeroRecycle).
				bool MiSame = (PDZLastActiveMIKeySpace == 0) ||
					!SafeQuestionNodeField(TractableNode, MapInformation, WBMI) ||
					WBMI->KeySpace == (void*)(uintptr_t)PDZLastActiveMIKeySpace;
				// Pointer identity is not stable across replace/defrag (MI buffers
				// get reallocated), which left the executed machinery node
				// Tractable forever -> re-executed every pump round while holding
				// the QFM lock. Fall back to content identity.
				if (!MiSame && WBMI != nullptr && WBMI->KeySpace != nullptr &&
					WBMI->Size != 0 && PDZLastActiveMISize != 0 &&
					WBMI->Size == PDZLastActiveMISize) {
					unsigned int TxtN = (unsigned int)strlen(PDZLastActiveMIText);
					if (TxtN != 0 && TxtN == WBMI->Size - 1 &&
						memcmp(WBMI->KeySpace, PDZLastActiveMIText, TxtN) == 0)
						MiSame = true;
				}
				bool WbOk = !NullElementSetTest(TractableNode, NullElementSet) &&
					SafeReadQuestionNodeState(TractableNode, WBState) &&
					(WBState == QN_Wait || WBState == QN_Tractable) && MiSame;
				if (WbOk) {
					GetUIntElement(UIntElement) = QN_Success;
					SetQuestionNodeStateFunction(UIntElement, TractableNode);
				}
				PDZLastActiveStage = 21;
				// [WB] write-back attribution: distinguishes "gate unmet" from
				// "write overwritten" for the repeat-execution livelock.
				if (PDZLastActiveMapFn != 0) {
					unsigned int WbSt = 0;
					SafeReadQuestionNodeState(TractableNode, WbSt);
					SvcDiagF("[WB] node=%u st=%u ok=%d misame=%d misz=%u amisz=%u post=%u\n",
						GetUIntElement(CycleAddress), WBState, (int)WbOk, (int)MiSame,
						(WBMI != nullptr) ? WBMI->Size : 0u, PDZLastActiveMISize, WbSt);
					fflush(stderr);
				}
			}

			ZeroElementFunction(EmptyElement, TractableNode);

			PDZLastActiveStage = 22;
			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecursionActive(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionActiveFunction);

	bool KRSPollingDrivenZeroRecursionPushBackFunction(Element& Domain, Element& Range)
	{
		// RecursionMap(QFM) 槽结构校验：引擎槽损坏时按空链返回。
		if (Range.KeySpace == nullptr || GetEleOrderSize(Range) <= KRSPDZ_RecursionOrder) { return true; }
		Element& RORef = GetEleOrder(Range, KRSPDZ_RecursionOrder);
		if (RORef.KeySpace == nullptr || GetEleOrderSize(RORef) <= KRSPDZ_RecursionMap) { return true; }
		Element& RMRef = GetEleOrder(RORef, KRSPDZ_RecursionMap);
		if (RMRef.KeySpace == nullptr || RMRef.Size != 3 * sizeof(Element)) { return true; }
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap));

		return true;
	}

	Map KRSPollingDrivenZeroRecursionPushBack(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecursionPushBackFunction);

	// defrag 调用 SEH 边界：坏槽（描述符完好但 KeySpace 野）在搬迁
	// 中触发 AV 时按阶段指纹收敛，不终结整轮 recycle。
	__declspec(noinline) static int DefragQFMSafe(Element& M)
	{
		__try {
			DefragmentQuestionFlowMapFunction(EmptyElement, M);
			return 1;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			fprintf(stderr, "[DFG] av stage=%u mid=%u\n",
				PDZDefragStage, PDZDefragMid);
			fflush(stderr);
			return 0;
		}
	}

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

		// 期二环判：链长不可能超过 QFM_End——超限即成环，跳出并留指纹。
		unsigned int PDZChainCap = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End)) + 64;
		if (PDZChainCap > 0x400000u) { PDZChainCap = 0x400000u; }
		unsigned int PDZChainIter = 0;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}
			if (++PDZChainIter > PDZChainCap) {
				SvcDiagF("[CYC] recursion-recycle addr=%u cap=%u\n",
					GetUIntElement(CycleAddress), PDZChainCap);
				fflush(stderr);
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
		// 缩容回收改经 Expand 空槽复用实现（QuestionNode_Base.cpp）：
		// 搬迁式 defrag 会使图外持有的节点地址（Solution_AddNode/
		// RemoveNode 序、PD 元素视图等）整体失效——保持禁用。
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
			fprintf(F, "[%llu] [PDZ] phase=%s code=0x%08X node=%u stage=%u misz=%u mi=%p map=%p fn=%p mitxt=%s\n",
				(unsigned long long)std::chrono::duration_cast<std::chrono::milliseconds>(
					std::chrono::steady_clock::now().time_since_epoch()).count(),
				Phase, Code, PDZLastActiveNode, PDZLastActiveStage, PDZLastActiveMISize,
				(void*)(uintptr_t)PDZLastActiveMIPtr, (void*)(uintptr_t)PDZLastActiveMapPtr,
				(void*)(uintptr_t)PDZLastActiveMapFn, PDZLastActiveMIText);
			fclose(F);
		}
		fprintf(stderr, "[PDZ] phase=%s SEH code=0x%08X node=%u stage=%u misz=%u mi=%p map=%p fn=%p mitxt=%s\n",
			Phase, Code, PDZLastActiveNode, PDZLastActiveStage, PDZLastActiveMISize,
			(void*)(uintptr_t)PDZLastActiveMIPtr, (void*)(uintptr_t)PDZLastActiveMapPtr,
			(void*)(uintptr_t)PDZLastActiveMapFn, PDZLastActiveMIText);
		fflush(stderr);
	}

	// [UMJ] 崩溃节点解堵：phase 崩溃时把执行中节点直写 QN_Success——
	// 滞留 QN_Wait 会冻结 TraUntractable 后继及整轮派单。
	// C2712：__try 函数内不得有需展开对象——Element 由外层建好引用传入。
	__declspec(noinline) static bool PDZMarkNodeDoneInner(Element& Eng, unsigned int NodeAddr,
		Element& Addr, Element& Pair, Element& Node, Element& State)
	{
		__try {
			Element& QFM = GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);
			if (QFM.KeySpace == nullptr) { return false; }
			GetUIntElement(Addr) = NodeAddr;
			GetUIntElement(State) = QuestionNode_StateCode::QN_Success;
			GetEleOrder(Pair, 0) |= Addr;
			GetEleOrder(Pair, 1) |= QFM;
			ReadQuestionFlowMapFunction(Pair, Node);
			if (NullElementSetTest(Node, NullElementSet)) { return false; }
			SetQuestionNodeStateFunction(State, Node);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		return false;
	}
	}

	static bool PDZMarkCrashedNodeDone(Element& Eng, unsigned int NodeAddr)
	{
		Element Addr, Pair, Node, State;
		NewUIntElementFunction(EmptyElement, Addr);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, State);
		if (!PDZMarkNodeDoneInner(Eng, NodeAddr, Addr, Pair, Node, State)) {
			return false;
		}
		SvcDiagF("[UMJ] node=%u marked success\n", NodeAddr);
		fflush(stderr);
		return true;
	}

	// 单相 SEH 边界：Replace/Active/PushBack/Recycle 任一相访问冲突
	// 收敛为本轮跳过——引擎主循环存活、指纹落盘。SEH 不触发 C++
	// 栈回卷，相内 recursive_mutex 可能滞留——持锁线程即本线程，
	// 递归互斥下轮可重入；跨线程等锁风险按期一方案接受。
	__declspec(noinline) static bool PDZPhaseSafe(
		bool (*Fn)(Element&, Element&), Element& Eng, const char* Phase)
	{
		// 同 SandboxPhaseSafe：SEH 跳过 C++ 展开，相位内的 lock_guard
		// 不会析构，必须补解——但只解到"进入时深度"。全解会把调用者
		// 自己的层一起解掉，其 lock_guard 随后析构再 unlock 一次，
		// _Count 变负、SRW 永占（[WD] qfm=<tid>/-1 实证）。
		unsigned int EntryDepth = QuestionFlowMapHoldDepth();
		__try { return Fn(EmptyElement, Eng); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			PDZCrashLog(Phase, GetExceptionCode());
			unsigned int Now = QuestionFlowMapHoldDepth();
			while (Now > EntryDepth) {
				QuestionFlowMapMutex.unlock();
				Now--;
			}
			if (PDZLastExecNode != UINT_MAX) {
				PDZMarkCrashedNodeDone(Eng, PDZLastExecNode);
				PDZLastExecNode = UINT_MAX;
			}
			return false;
		}
	}

	// 主循环前置判定 SEH 边界：RecursionState/Exit/QFM.End/SLM.End
	// 裸读收敛为 guard 指纹——返回 1 退出、0 继续、-1 本轮访问冲突。
	// 语义与原内联判定一致（含 Exit 置 PDZ_End 的副作用）。
	static unsigned int PDZGuardStage = 0;

	// 引擎主循环在飞计数：RecursionMain 进入加一、退出减一——看门狗
	// 据此只在引擎存活期间打点，退出后不再刷陈旧指纹。
	static std::atomic<unsigned int> PDZEngineLoopActive(0);

	// 看门狗：每 3s 打引擎阶段全局量——定位静默空转/卡死相位。
	static void PDZWatchdogBody()
	{
		unsigned int LastN = 0, LastS = 0, Same = 0;
		for (;;) {
			std::this_thread::sleep_for(std::chrono::milliseconds(3000));
			if (PDZEngineLoopActive.load() == 0) { continue; }
			if (PDZLastActiveNode == LastN && PDZLastActiveStage == LastS) { Same++; }
			else { Same = 0; }
			LastN = PDZLastActiveNode; LastS = PDZLastActiveStage;
			SvcDiagF( "[WD] node=%u stage=%u gstage=%u same=%u mitxt=%s\n",
				PDZLastActiveNode, PDZLastActiveStage, PDZGuardStage, Same, PDZLastActiveMIText);
			fflush(stderr);
		}
	}
	static void PDZWatchdogKick()
	{
		static bool Started = false;
		if (!Started) {
			Started = true;
			try { std::thread(PDZWatchdogBody).detach(); } catch (...) {}
		}
	}
	__declspec(noinline) static int PDZGuardSafe(Element& Eng)
	{
		using namespace PDZRecursionStateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSSolutionManager_Struct;
		PDZWatchdogKick();
		__try {
			PDZGuardStage = 1;
			if (GetUIntElement(GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) == PDZ_End) {
				return 1;
			}
			PDZGuardStage = 2;
			if (!NullElementSetTest(GetEleOrder(Eng, KRSPDZ_Exit), NullElementSet) &&
				GetBoolElement(GetEleOrder(Eng, KRSPDZ_Exit))) {
				GetUIntElement(GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZ_End;
				return 1;
			}
			PDZGuardStage = 3;
			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Eng, KRSPDZ_QuestionMap), QFM_Parameter), QFM_End)) == 0 &&
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Eng, KRSPDZ_SolutionManager), KRSSolutionParameter), KRSSolutionOrderEnd)) == 0) {
				//break;
			}
			PDZGuardStage = 0;
			return 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			fprintf(stderr, "[EGD] gstage=%u eng ks=%p sz=%u\n",
				PDZGuardStage, (void*)Eng.KeySpace, (unsigned)Eng.Size);
			fflush(stderr);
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
		PDZEngineLoopActive++;
		while (1) {
			unsigned long long PDZRoundTick = PDZLastQuestionWorkTick;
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

			// 空转节流：本轮无问题图派单（心跳未动）按阶梯退避——释放
			// QFM 互斥锁窗口给宿主 inspect/摄取，并压低无效轮询 CPU。
			if (PDZLastQuestionWorkTick == PDZRoundTick) {
				if (++PDZIdleStreak > 20) {
					std::this_thread::sleep_for(std::chrono::milliseconds(200));
				}
				else if (PDZIdleStreak > 5) {
					std::this_thread::sleep_for(std::chrono::milliseconds(50));
				}
			}
			else { PDZIdleStreak = 0; }
		}

		PDZEngineLoopActive--;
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
	// 期二 A 段观测计数：born(重部署)/done(非Pending态)/null(空槽)/released(GC 释放)
	// /seh(槽读崩)——每 64 轮打 [SLMREF] 守恒线，先观测不改释放行为。
	static unsigned long long SLMStatBorn = 0, SLMStatDone = 0, SLMStatNull = 0,
		SLMStatReleased = 0, SLMStatSeh = 0;

	__declspec(noinline) static int ProcessSlotSafe(Element& Para, Element& Sol, Element& Eng)

{
		using namespace Solution_Struct;
		using namespace SolutionStateCode;
		static volatile unsigned int RPLStage = 0;
		static EXCEPTION_POINTERS* _RPL_EP = nullptr;
		__try {
			RPLStage = 1;
			ReadKRSSolutionManagerFunction(Para, Sol);
			if (NullElementSetTest(Sol, NullElementSet)) { RPLStage = 0; return 2; }
			RPLStage = 2;
			{
				// 状态与形状同时打印：只看到 return 3 无法区分
				// "被别的流程改成 Replacing" 与 "读到的根本不是解法"。
				// __try 内不允许 C++ 异常处理，这里只做形状读取。
				unsigned int St9 = GetUIntElement(GetEleOrder(Sol, SolutionState));
				unsigned int RN9 = NullElementSetTest(GetEleOrder(Sol, Solution_RemoveNode), NullElementSet)
					? 0xDEADu : GetEleOrderSize(GetEleOrder(Sol, Solution_RemoveNode));
				unsigned int AN9 = NullElementSetTest(GetEleOrder(Sol, Solution_AddNode), NullElementSet)
					? 0xDEADu : GetEleOrderSize(GetEleOrder(Sol, Solution_AddNode));
				fprintf(stderr, "[RPS] slot st=%u rmv=%u add=%u slotsz=%u%c",
					St9, RN9, AN9, (unsigned int)Sol.Size, 10);
				fflush(stderr);
			}
			if (GetUIntElement(GetEleOrder(Sol, SolutionState)) != Solution_Pending) { RPLStage = 0; return 3; }
			// â æ å¾ç§»é¤èç¹ä¸æ æ°å¢èç¹çè§£æ³ä¸è½è¿å¥æ¿æ¢ã
			// èªä¸¾æµæ°´çº¿èªèº«çå æ¯è§£æ³æ¯ RemoveNode ä¸ºç©ºççº¯æ³¨å¥åï¼
			// å®ä»¬æ°¸è¿åå¨ Pendingï¼æ¯è½®é½è¢«æ«ä¸éå´ä»ä¹ä¹ä¸å
			// ï¼å®è¯ [RPS] slot st=1 rmv=57005 add=4 æ éå·å±ï¼æ³µè¢«å æ»¡å
			// ä¸å¡èç¹æ¨ä¸å¨ï¼ãè¿ç§ãä»ä¹é½ä¸åãçæ¿æ¢ç´æ¥æ è®°å®æã
			{
				bool RmNull = NullElementSetTest(GetEleOrder(Sol, Solution_RemoveNode), NullElementSet);
				unsigned int AnN = NullElementSetTest(GetEleOrder(Sol, Solution_AddNode), NullElementSet)
					? 0u : GetEleOrderSize(GetEleOrder(Sol, Solution_AddNode));
				// åªè¦ RemoveNode ä¸ºç©ºå°±æ²¡æ"è¦æ¶è´¹çç¶é®é¢"ï¼æ¿æ¢
				// å¯¹å®æ²¡ææä¹ãè¿ç±»è§£æ³ï¼å«å¼å¯¼æµæ°´çº¿èªèº«ï¼å¿é¡»
				// ç´æ¥æ è®°å®æââå¦åæ¯è½®é½è¢«æ«ä¸éï¼
				// ä»ä¹ä¹ä¸åï¼ææ³µå æ»¡ã
				if (RmNull) {
					GetUIntElement(GetEleOrder(Sol, SolutionState)) = Solution_Complate;
					RPLStage = 0;
					return 4;
				}
			}
			RPLStage = 3;
			SvcDiagF( "[RPLX] st=%u rmv=%u add=%u\n",
				GetUIntElement(GetEleOrder(Sol, SolutionState)),
				NullElementSetTest(GetEleOrder(Sol, Solution_RemoveNode), NullElementSet) ? 9999u : GetEleOrderSize(GetEleOrder(Sol, Solution_RemoveNode)),
				NullElementSetTest(GetEleOrder(Sol, Solution_AddNode), NullElementSet) ? 9999u : GetEleOrderSize(GetEleOrder(Sol, Solution_AddNode)));
			fflush(stderr);
			RPLStage = 4;
			SolutionReplaceKRSPollingDrivenFunction(Sol, Eng);
			RPLStage = 0;
			return 1;
		}
		__except (_RPL_EP = GetExceptionInformation(), fprintf(stderr, "[RPLX] seh-stage=%u code=0x%08X addr=%p rel=%p\n", RPLStage, (unsigned int)GetExceptionCode(), _RPL_EP ? _RPL_EP->ExceptionRecord->ExceptionAddress : 0, _RPL_EP ? (void*)((char*)_RPL_EP->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(NULL)) : 0), fflush(stderr), EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		RPLStage = 0;
		return 0;
	}
}

	__declspec(noinline) static void LogoutSlotSafe(Element& Idx, Element& Mgr)
	{
		__try { LogoutKRSSolutionManagerFunction(Idx, Mgr); }
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	// SEH 槽墓碑：槽内 SLM 子树腐化导致替换 SEH 时，直写槽状态为
	// Replacing（!=Pending）——视图写不落槽（同 SlotResult==1 注释），
	// 必须经管理器页寻址直写。之后该槽走完成路径，宽限 GC 安全注销；
	// 否则 Pending 态腐化槽每轮替换必 AV、永不收敛（0xEE954 同址
	// 4 连发实证）。槽页本身损坏时写也 AV——__try 内失败无副作用。
	__declspec(noinline) static void MarkSlotStateSafe(Element& Mgr,
		unsigned int Idx, unsigned int PageSize, unsigned int State)
	{
		using namespace Solution_Struct;
		using namespace KRSSolutionManager_Struct;
		__try {
			if (PageSize == 0) return;
			Element& PgW = GetEleOrder(GetEleOrder(Mgr, KRSSolutionOrder), Idx / PageSize);
			Element& SlotW = GetEleOrder(PgW, Idx % PageSize);
			if (!NullElementSetTest(SlotW, NullElementSet) &&
				GetEleOrderSize(SlotW) > SolutionState) {
				GetUIntElement(GetEleOrder(SlotW, SolutionState)) = State;
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	extern std::recursive_mutex SolutionManagerMutex;

	bool KRSPollingDrivenZeroReplaceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		std::lock_guard<std::recursive_mutex> SLMLock(SolutionManagerMutex);
		SLMReplaceRound++;
		if ((SLMReplaceRound & 63u) == 0u) {
			SvcDiagF( "[SLMREF] round=%u born=%llu done=%llu null=%llu released=%llu seh=%llu\n" ,
				SLMReplaceRound, SLMStatBorn, SLMStatDone, SLMStatNull,
				SLMStatReleased, SLMStatSeh);
			fflush(stderr);
		}
		using namespace KRSSolutionManager_Struct;
		using namespace Solution_Struct;
		using namespace SolutionStateCode;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		
		Element Solution;

		unsigned int midI;

		// 入口结构守卫：持双锁裸读，管理器/参数树坏即 AV→锁泄漏→全图死锁。
		{
			bool Ok = GetEleOrderSize(Range) > KRSPDZ_SolutionManager;
			if (Ok) {
				Element& Mgr = GetEleOrder(Range, KRSPDZ_SolutionManager);
				Ok = ElementOrderSetTest(Mgr, ElementOrderSet) &&
					GetEleOrderSize(Mgr) > KRSSolutionParameter;
				if (Ok) {
					Element& Prm = GetEleOrder(Mgr, KRSSolutionParameter);
					Ok = ElementOrderSetTest(Prm, ElementOrderSet) &&
						GetEleOrderSize(Prm) > KRSSolutionOrderEnd;
				}
			}
			if (!Ok) {
				return true;
			}
		}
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
				SvcDiagF( "[RPL] slot=%u res=%d round=%u\n",
					midI, SlotResult, SLMReplaceRound);
				fflush(stderr);
			}
			if (SlotResult == 1) {
				SLMStatBorn++;
				SLMSlotBorn[midI & 8191] = SLMReplaceRound;
				// Slot-state write-back: ReadKRSSolutionManager returns a VIEW of
				// the slot; SolutionReplaceKRSPollingDrivenFunction writes
				// Solution_Replacing on that view and it does not always land in
				// the manager slot. Next round then still reads Pending(0) and
				// re-runs the whole replace every pump round while holding the
				// QFM lock ([RPLX] st=0 rmv=9999 add=3 looping; the async allot
				// worker starves at the AllotPD entry). Write the slot directly.
				try {
					Element& MgrW = GetEleOrder(Range, KRSPDZ_SolutionManager);
					if (SolutionPageSize != 0) {
						Element& PgW = GetEleOrder(GetEleOrder(MgrW, KRSSolutionOrder),
							midI / SolutionPageSize);
						Element& SlotW = GetEleOrder(PgW, midI % SolutionPageSize);
						if (!NullElementSetTest(SlotW, NullElementSet) &&
							GetEleOrderSize(SlotW) > SolutionState) {
							GetUIntElement(GetEleOrder(SlotW, SolutionState)) = Solution_Replacing;
						}
					}
				}
				catch (...) {}
			}
			else if (SlotResult == 2) { SLMStatNull++; }
			else if (SlotResult == 0) {
				SLMStatSeh++;
				// SEH 槽墓碑：标记为非 Pending 阻断下轮重试，
				// 转入完成路径由宽限 GC 注销；刷新生成轮次
				// 保证足额宽限期。
				MarkSlotStateSafe(GetEleOrder(Range, KRSPDZ_SolutionManager),
					midI, SolutionPageSize, SolutionStateCode::Solution_Replacing);
				SLMSlotBorn[midI & 8191] = SLMReplaceRound;
				fprintf(stderr, "[RPLX] seh-tomb slot=%u round=%u\n",
					midI, SLMReplaceRound); fflush(stderr);
			}
			else if (SlotResult == 3) {
				SLMStatDone++;
				// 完成槽宽限 GC：Logout 会 ReleaseSolution 释放整棵解法树，
				// 而部署节点仍以 |= 视图共享其中元素——仅在槽龄够老且
				// 全局无在飞执行时释放，其余留待下轮再判。
				// 真正的 Solution_Done 回写引用计数是期二项。
				if (SLMReplaceRound - SLMSlotBorn[midI & 8191] >= 64 &&
					QuestionFlowExecInFlight(EmptyElement) == 0) {
					GetUIntElement(UIntElement) = midI;
					LogoutSlotSafe(UIntElement, GetEleOrder(Range, KRSPDZ_SolutionManager));
					SLMStatReleased++;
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
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		return -1;
	}
	}

	__declspec(noinline) static bool PDFinishSafe(Element& PD)
	{
		__try { PollingDrivenComplateFunction(EmptyElement, PD); return true; }
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		return false;
	}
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
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		return false;
	}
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
		// 全空池（End==EmptySize）原本被 End-EmptySize!=0 前置挡在
		// 缩容外、poolEnd 只增不减——单独放行复位路径。
		if (QuestionFlowExecInFlight(EmptyElement) == 0 &&
			End != 0 && EmptySize != 0) {
			if (End == EmptySize || End / (End - EmptySize) >= 10) {
				DefragmentPollingDrivenManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDManager));
			}
		}

		return true;
	}

	Map KRSPollingDrivenZeroRecyclePD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroRecyclePDFunction);

	// retry bookkeeping for param-not-ready reverts, keyed by
	// (map,node-address) pair; >8 failed attempts is treated as
	// permanent mismatch - node stays Wait (same terminal state as
	// the old crash path) so the engine can still drain instead of
	// retrying forever. Keyed by map buffer because node addresses
	// collide across the engine's two QFMs: the RecursionMap machinery
	// recycles addresses 0..N every round, and a bare-address erase
	// there used to wipe the QuestionMap retry counters, letting
	// permanently-failing nodes retry infinitely instead of parking.
	static unsigned long long PDRetryKey(const void* M, unsigned int A)
	{
		return (((unsigned long long)(uintptr_t)M) >> 4) ^ A;
	}
	struct PDRetryEnt { unsigned int Count; unsigned long long FirstMs; };
	static std::unordered_map<unsigned long long, PDRetryEnt> PDRetryMap;
	// erase retry count when a node address is recycled/removed.
	void PDZRetryForget(unsigned int Addr, const void* MapKey)
	{
		PDRetryMap.erase(PDRetryKey(MapKey, Addr));
	}

	__declspec(noinline) static void PDDestructGuarded(Element& PDElement)
	{
		__try {
			QuestionNodeDestructMapPollingDrivenFunction(EmptyElement, PDElement);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	// PDMain 的 SEH 外壳。
	// **不得在此清空 QFM 锁**：调用方（AllotPD）在进入前已把锁排干到 0 层，
	// PDMain 体内即使有 try_lock/临时 lock_guard 被 SEH 跳过，其残留深度
	// 也属于"调用方即将按 DrainN 配平"的范畴；这里再 DrainSelf 一次会额外
	// 解掉不属于本相位的层，使调用方重锁与 _Count 脱钩（实证 [WD] qfm=<tid>/-1）。
	// 残留深度由调用方统一的「重锁 + 精确配平」收口。
	__declspec(noinline) static int PDMainGuarded(Element& PDElement)
	{
		__try {
			PollingDrivenMainFunction(EmptyElement, PDElement);
			return 1;
		}
		__except ((fprintf(stderr, "[PDMX] seh code=0x%08X addr=%p%c",
			(unsigned int)GetExceptionCode(),
			GetExceptionInformation() ?
				GetExceptionInformation()->ExceptionRecord->ExceptionAddress : nullptr,
			10), fflush(stderr)), EXCEPTION_EXECUTE_HANDLER) {
			return 0;
		}
	}

	bool KRSPollingDrivenZeroAllotPDFunction(Element& Domain, Element& Range)
	{
		// 同线程重入闸：等待型节点（CalcWaitItem / ServiceFormReceipt）
		// 内部会再跑一轮沙盒相位，其中包含本 AllotPD。于是形成
		//   AllotPD → PDMain → CalcWaitItem → AllotPD → PDMain → …
		// 的无界递归：等待项迟迟不出现时派单线程永不返回
		// （allot=1 恒定、QFM 锁空闲、[CRB] allot=allot-enter 实证）。
		// 外层派单在 PDMain 返回后会继续走链，跳过嵌套派单不丢工作。
		static thread_local unsigned int PDZAllotReentry = 0;
		if (PDZAllotReentry != 0) return true;
		struct PDZAllotReentryGuard {
			PDZAllotReentryGuard() { ++PDZAllotReentry; }
			~PDZAllotReentryGuard() { --PDZAllotReentry; }
		} AllotReentryGuard;
		PDZLastActiveStage = 20;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		PDZLastActiveStage = 21;
		PDZAllotActive = 1;
		// 栈余量：递归派单把 1MB 线程栈吃完会 fastfail（进程静默消失、
		// 无 [FATAL]、无退出码），本趟必须放弃嵌套派单而不是继续下探。
		const unsigned long long AllotStackRem = RecursiveStackRemain();
		if (AllotStackRem < 1572864ull) {
			SvcDiagF("[STK] allot rem=%llu\n", AllotStackRem);
			fflush(stderr);
		}
		using namespace QuestionFlowMap_Struct;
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
		// 当前派单节点的 MI 缓存（**清零前**记录）：节点被
		// `ZeroElementFunction(TractableNode)` 之后再也读不到 MI，
		// 而后面所有诊断/豁免都靠它判断"这是不是捕获器"。
		char PDZCurMI[24] = { 0 };
		// 派单期一次算好 arena 上界，门控里不再重复解引用 PDZQFMMap。
		unsigned int CachedQEnd = UINT_MAX;
		// 本图**实际分配过的地址**位图：前驱表里的地址可能指向另一张图
		// 的节点，仅用 `addr < QFM_End` 判断会放行不存在的槽，
		// 随后 `ReadQuestionFlowMapFunction` 直接 AV
		// （实测 `[PP1] a=0 p=8 hit=0` → `[PDMX] seh code=0xC0000005`，
		// `MathUIntAdd` 因此永远派不出去）。
		static unsigned char PDZValidAddr[4096];
		unsigned int PDZValidAddrN = 0;
		{
			try {
				Element& CP = GetEleOrder(*PDZQFMMap, QuestionFlowMap_Struct::QFM_Parameter);
				if (CP.KeySpace != nullptr && GetEleOrderSize(CP) > QuestionFlowMap_Struct::QFM_End) {
					CachedQEnd = GetUIntElement(GetEleOrder(CP, QuestionFlowMap_Struct::QFM_End));
					unsigned int PS6 = GetUIntElement(GetEleOrder(CP, QuestionFlowMap_Struct::QFM_PageSize));
					Element& ORD = GetEleOrder(*PDZQFMMap, QuestionFlowMap_Struct::QFM_Order);
					if (PS6 != 0 && CachedQEnd <= 4096 && ORD.KeySpace != nullptr) {
						memset(PDZValidAddr, 0, sizeof(PDZValidAddr));
						for (unsigned int A6 = 0; A6 < CachedQEnd; A6++) {
							unsigned int Pg6 = A6 / PS6;
							if (Pg6 >= GetEleOrderSize(ORD)) break;
							Element& PG6 = GetEleOrder(ORD, Pg6);
							if (PG6.KeySpace == nullptr || A6 % PS6 >= GetEleOrderSize(PG6)) continue;
							Element& SL6 = GetEleOrder(PG6, A6 % PS6);
							if (!NullElementSetTest(SL6, NullElementSet)) {
								PDZValidAddr[A6] = 1;
								PDZValidAddrN++;
							}
						}
					}
				}
			}
			catch (...) {}
		}
		{
			static unsigned int s_VaLog = 0;
			if (s_VaLog < 12) {
				s_VaLog++;
				fprintf(stderr, "[VALA] end=%u n=%u bit0=%d bit8=%d%c",
					CachedQEnd, PDZValidAddrN,
					(int)PDZValidAddr[0], (int)PDZValidAddr[8], 10);
				fflush(stderr);
			}
		}
		Element PDElement;
		Element TractableNode;

		PDZLastActiveStage = 7;
		FirstTractableQuestionFlowMapFunction(*PDZQFMMap, CycleAddress);
		// 派单用的是哪张图：两张图（业务 / 递归）end 不同且地址空间重叠，
		// "节点在链头却零派单"最常见的原因就是派单选错了图。
		{
			static void* s_LastKs = nullptr;
			void* CurKs = PDZQFMMap->KeySpace;
			static unsigned int s_AqLog = 0;
			if (CurKs != s_LastKs || s_AqLog < 40) {
				s_LastKs = CurKs;
				s_AqLog++;
				unsigned int QE = 0, QPS = 0;
				try {
					Element& QP = GetEleOrder(*PDZQFMMap, QuestionFlowMap_Struct::QFM_Parameter);
					if (QP.KeySpace != nullptr) {
						QE = GetUIntElement(GetEleOrder(QP, QuestionFlowMap_Struct::QFM_End));
						QPS = GetUIntElement(GetEleOrder(QP, QuestionFlowMap_Struct::QFM_PageSize));
					}
				}
				catch (...) {}
				fprintf(stderr, "[ALLOTQ] ks=%p end=%u ps=%u head=%u%c",
					CurKs, QE, QPS, GetUIntElement(CycleAddress), 10);
				fflush(stderr);
			}
		}
		SvcDiagF("[ALOT] eng=%p qfm=%p head=%u\n",
			(void*)Range.KeySpace, (void*)PDZQFMMap->KeySpace,
			GetUIntElement(CycleAddress));
		fflush(stdout);
		// 链头指纹：head 恒定且零派单时，唯一能区分"链头空槽/状态不符/
		// 派发后回退"的信息就是链头节点的原始状态字与 MI。
		static int ALotHeadDiag = -1;
		// 沙盒插件 spawn daemon 时会删掉 QA_DIAG，链头指纹改用独立开关，
		// 否则"业务图有可执行节点却零派单"这件事在沙盒里永远看不见。
		if (ALotHeadDiag < 0) {
			char* DE = nullptr; size_t DL = 0;
			ALotHeadDiag = ((_dupenv_s(&DE, &DL, "QA_DIAG") == 0 && DE != nullptr) ||
				(_dupenv_s(&DE, &DL, "QA_QFMDIAG") == 0 && DE != nullptr)) ? 1 : 0;
			free(DE);
		}
		if (ALotHeadDiag && GetUIntElement(CycleAddress) != UINT_MAX) {
			Element HNode;
			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			try { ReadQuestionFlowMapFunction(ParaPair, HNode); }
			catch (...) { ZeroElementFunction(EmptyElement, HNode); }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			unsigned int HRaw = 0;
			char HMI[64] = {0};
			bool HNull = NullElementSetTest(HNode, NullElementSet);
			if (!HNull) {
				try { HRaw = GetUIntElement(GetEleOrder(HNode, MapActiveState)); }
				catch (...) { HRaw = 0xEEEE; }
				try {
					Element& M = GetEleOrder(HNode, MapInformation);
					if (M.KeySpace != nullptr && M.Size > 0) {
						unsigned int ML = M.Size - 1 < 63 ? M.Size - 1 : 63;
						memcpy(HMI, M.KeySpace, ML);
					}
				}
				catch (...) {}
			}
			fprintf(stderr, "[ALOTH] a=%u null=%d raw=0x%X mi=%s\n",
				GetUIntElement(CycleAddress), (int)HNull, HRaw, HMI);
			fflush(stderr);
			ZeroElementFunction(EmptyElement, HNode);
		}

		unsigned int UIntTest = GetUIntElement(CycleAddress);

		// 期二环判：链长不可能超过 QFM_End——超限即成环，跳出并留指纹。
		unsigned int PDZChainCap = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End)) + 64;
		if (PDZChainCap > 0x400000u) { PDZChainCap = 0x400000u; }
		unsigned int PDZChainIter = 0;

		unsigned int PDZAllotted = 0;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;

			}
			if (++PDZChainIter > PDZChainCap) {
				SvcDiagF("[CYC] allot chain addr=%u cap=%u\n",
					GetUIntElement(CycleAddress), PDZChainCap);
				fflush(stderr);
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			PDZLastActiveNode = GetUIntElement(CycleAddress);
			PDZLastActiveStage = 8;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			PDZLastActiveStage = 9;
			ReadQuestionFlowMapFunction(ParaPair, TractableNode);

			unsigned int ANState = 0;
			bool ANStateOk = SafeReadQuestionNodeState(TractableNode, ANState);
			// 派单前的原始基础态（改写为 Wait 之前抓下来，供失败回退用）。
			unsigned int DispatchOrigBase = ANStateOk ? (ANState & 0x7u) : 0xFFu;
			// 派单地址存成**普通值**：派单收尾后 `TractableNode`/`CycleAddress`
			// 句柄都可能失效，但把地址这个数值留下来是安全的，
			// 事后要动节点就用它重新 GetEleOrder 定位。
			const unsigned int DispatchAddr = GetUIntElement(CycleAddress);
			memset(PDZCurMI, 0, sizeof(PDZCurMI));
			if (TractableNode.KeySpace != nullptr &&
				TractableNode.Size >= (MapInformation + 1) * sizeof(Element)) {
				try {
					Element& M0 = GetEleOrder(TractableNode, MapInformation);
					if (M0.KeySpace != nullptr && M0.Size > 0) {
						unsigned int ML0 = M0.Size - 1 < 23 ? M0.Size - 1 : 23;
						memcpy(PDZCurMI, M0.KeySpace, ML0);
					}
				}
				catch (...) {}
			}
			// 链头节点若"存在但状态读不出来"，外观与"节点不存在"完全一样，
			// 而两者要修的位置完全不同。这一行是唯一的区分点。
			{
				static unsigned int s_StLog = 0;
				if (s_StLog < 20) {
					s_StLog++;
					fprintf(stderr, "[ANST] a=%u ok=%d st=0x%X nks=%d nsz=%u nn=%u%c",
						GetUIntElement(CycleAddress), (int)ANStateOk, ANState,
						(int)(TractableNode.KeySpace != nullptr),
						(unsigned)TractableNode.Size,
						ElementOrderSetTest(TractableNode, ElementOrderSet) ?
							(unsigned)GetEleOrderSize(TractableNode) : 0u, 10);
					fflush(stderr);
				}
			}
			// [ALOV] chain-walk fingerprint: nodes actually visited this allot pass.
			// A Tractable business node that "exists but never dispatches" can only
			// be told apart (not-in-chain / broken link / unreadable state) by this.
			if (ALotHeadDiag) {
				char VMI[48] = { 0 };
				try {
					Element& VM = GetEleOrder(TractableNode, MapInformation);
					if (VM.KeySpace != nullptr && VM.Size > 0) {
						unsigned int VL = VM.Size - 1 < 47 ? VM.Size - 1 : 47;
						memcpy(VMI, VM.KeySpace, VL);
					}
				}
				catch (...) {}
				fprintf(stderr, "[ALOV] a=%u ok=%d st=0x%X nx=%u mi=%s\n",
					GetUIntElement(CycleAddress), (int)ANStateOk, ANState,
					GetUIntElement(CycleNextAddress), VMI);
				fflush(stderr);
			}
			{
				static unsigned int s_Pre = 0;
				if (ANStateOk && ANState == QN_Tractable && s_Pre < 40) {
					s_Pre++;
					char PMZ[40] = { 0 };
					try {
						Element& PMM = GetEleOrder(TractableNode, MapInformation);
						if (PMM.KeySpace != nullptr && PMM.Size > 0) {
							unsigned int PLL = PMM.Size - 1 < 39 ? PMM.Size - 1 : 39;
							memcpy(PMZ, PMM.KeySpace, PLL);
						}
					}
					catch (...) {}
					bool HasAnte = false;
					if (TractableNode.KeySpace != nullptr &&
						TractableNode.Size >= (AntecedentQuestionOrder + 1) * sizeof(Element)) {
						try {
							HasAnte = ElementOrderSetTest(
								GetEleOrder(TractableNode, AntecedentQuestionOrder), ElementOrderSet);
						}
						catch (...) { HasAnte = false; }
					}
					fprintf(stderr, "[DISP] a=%u st=0x%X ante=%d mi=%s%c",
						GetUIntElement(CycleAddress), ANState, (int)HasAnte, PMZ, 10);
					fflush(stderr);
				}
			}
			{
				static unsigned int s_D1 = 0;
				if (s_D1 < 30) {
					s_D1++;
					fprintf(stderr, "[DISP1] a=%u ok=%d st=0x%X insp=%d%c",
						GetUIntElement(CycleAddress), (int)ANStateOk, ANState,
						(int)((ANState & QN_Inspire) != 0), 10);
					fflush(stderr);
					{
						char CB[24] = { 0 };
						try {
							Element& C0 = GetEleOrder(TractableNode, MapInformation);
							if (C0.KeySpace != nullptr && C0.Size > 8) {
								unsigned int CL = C0.Size - 1 < 23 ? C0.Size - 1 : 23;
								memcpy(CB, C0.KeySpace, CL);
							}
						}
						catch (...) {}
						fprintf(stderr, "[DISP1M] a=%u mi=%s%c",
							GetUIntElement(CycleAddress), CB, 10);
						fflush(stderr);
					}
				}
			}
			if (ANStateOk && ANState == QN_Tractable) {
				{
					static unsigned int s_E0 = 0;
					if (s_E0 < 24) {
						s_E0++;
						fprintf(stderr, "[ENTER] a=%u%c", GetUIntElement(CycleAddress), 10);
						fflush(stderr);
					}
				}
				// ★ 带 Inspire 位的节点**不是业务工作节点**：它是"等人来替换"
				// 的占位，该由捕获链认领，不该被派单执行。旧口径只比基础态，
				// 于是 0x102(Tractable|Inspire) 的占位被 AllotPD 当成普通节点
				// 派单、改成 Wait(0x105)、再写 Success —— 捕获器按
				// "Pending|Inspire" 等号比较再也认不出它，整条替换链静止，
				// 而表现是"节点执行了、成功了、却什么都不发生"。
				// 跳过派单即可：它留在 Tractable 链上等捕获/替换。
				if (ANState & QN_Inspire) {
					static unsigned int s_SkipInsp = 0;
					bool IsC2 = false;
					try {
						Element& I0 = GetEleOrder(TractableNode, MapInformation);
						if (I0.KeySpace != nullptr && I0.Size > 8 &&
							memcmp(I0.KeySpace, "DbgCatch", 8) == 0) IsC2 = true;
					}
					catch (...) {}
					if (s_SkipInsp < 8 || IsC2) {
						s_SkipInsp++;
						char IMI[48] = { 0 };
						try {
							Element& IM = GetEleOrder(TractableNode, MapInformation);
							if (IM.KeySpace != nullptr && IM.Size > 0) {
								unsigned int IL = IM.Size - 1 < 47 ? IM.Size - 1 : 47;
								memcpy(IMI, IM.KeySpace, IL);
							}
						}
						catch (...) {}
						fprintf(stderr, "[ALOI] skip-inspire a=%u st=0x%X mi=%s%c",
							GetUIntElement(CycleAddress), ANState, IMI, 10);
						fflush(stderr);
					}
					ZeroElementFunction(EmptyElement, TractableNode);
					GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
					continue;
				}
				// ── 轮次闸门（一次 step = 一层）──────────────────────────
				// 本轮已完成的节点若出现在本候选的图内前驱里，说明它是串行
				// 后继：本轮不派发，留在 Tractable 链等下一次 step。
				// 并行节点（前驱都不在本轮完成集合里）照常同轮完成。
				{
					extern bool PdZRoundHit(unsigned int Addr);
					extern bool PdZRoundKeyReady(unsigned int PreAddr);
					extern std::atomic<unsigned int> gPDZRoundDoneN;
					extern std::atomic<unsigned int> gPDZRoundHeld;
					// 前驱门控无条件生效：旧口径只在
					// `gPDZRoundDoneN != 0`（本步已有节点落定）时才拦。
					// 于是本步第**一个**被派发的节点永远不受约束：
					// 一轮里先派了消费者（读到上一代的空值），
					// 生产者在同一轮后面才跑，两边都不报错。
					// 现在只要有前驱且前驱本步已落定，就拦下来留给下一步。
					// 前驱序的形状预检：`ElementOrderSetTest` 只看"是不是序"，
					// 不保证子槽可寻址。残留描述符（KeySpace 已释放、Size 却
					// 仍是旧值）会让下面的 `GetEleOrder(RAnte, AA)` 直接踩空指针
					// （实测 `[GV] av=addr=0x28` 紧跟 `[ANTE]` 打印之后）。
					// 只在"确实有前驱序"时才做形状预检。**无前驱的节点
					// （`n=0`，KeySpace 本就为 nullptr）必须放行**——否则
					// 捕获器 `DbgCatchKeyedPending` 这类无前驱的源头节点会被
					// 当成"描述符可疑"跳过，`[CATCH]` 一次都不打印，
					// 整条 BCR 链死锁。
					// ★ 这里**不再**用"形状可疑"来跳过节点。
					// 空前驱序（0/1 项，`Size` 只有 16/32 字节）是**合法**的
					// "本节点没有图内前驱"，而捕获器正是这种源头节点：
					// 旧写法把它判成"描述符可疑"并 `continue`，
					// `[ENTER] a=0` 之后直接跳到下一个节点，`[ANTE]` 永不打印，
					// 整条 BCR 链死锁（实证 `[ENTER] a=0` → 直接 `[ANST] a=8`）。
					// 越界风险已由下面遍历处的 `min(项数, Size/16)` 上界控制。
					// 门控入口必须用**项数**判断"是否真有前驱"：
					// `ElementOrderSetTest` 对空序（0 项 / 1 项）同样成立，
					// 于是捕获器这类无前驱的源头节点被判成"有前驱要等"，
					// 永远不派单（实测 `[DISP] a=0 mi=DbgCatchKeyedPending
					// ante=1`，此后 `[CATCHE]` 一次都不打印）。
					bool HasRealAnte = false;
					{
						Element& AQ0 = GetEleOrder(TractableNode, AntecedentQuestionOrder);
						if (TractableNode.KeySpace != nullptr &&
							ElementOrderSetTest(AQ0, ElementOrderSet) &&
							AQ0.KeySpace != nullptr) {
							unsigned int A0N = GetEleOrderSize(AQ0);
							unsigned int A0C = (unsigned int)(AQ0.Size / sizeof(Element));
							if (A0C < A0N) A0N = A0C;
							HasRealAnte = A0N >= 2;
						}
					}
					if (HasRealAnte) {
						Element& RAnte = GetEleOrder(TractableNode, AntecedentQuestionOrder);
						// 无条件前驱明细：`[GATE] hold` 只在"被拦"时打印，
						// 于是"没人拦它"和"它根本没有图内前驱"看起来一样。
						// 这里对每个进入门控的节点打一次前驱表（限 10 条）。
						static unsigned int s_AnteLog = 0;
						if (s_AnteLog < 24) {
							s_AnteLog++;
							char AMI[40] = { 0 };
							try {
								Element& AM2 = GetEleOrder(TractableNode, MapInformation);
								if (AM2.KeySpace != nullptr && AM2.Size > 0) {
									unsigned int AL2 = AM2.Size - 1 < 39 ? AM2.Size - 1 : 39;
									memcpy(AMI, AM2.KeySpace, AL2);
								}
							}
							catch (...) {}
							unsigned int AN0 = GetEleOrderSize(RAnte);
							unsigned int AC0 = (unsigned int)(RAnte.Size / sizeof(Element));
							if (AC0 < AN0 && AC0 >= 2) AN0 = AC0;
							fprintf(stderr, "[ANTE] a=%u mi=%s n=%u cap=%u sz=%u",
								GetUIntElement(CycleAddress), AMI, AN0, AC0,
								(unsigned)RAnte.Size);
							// 逐槽读取必须整体护住：前驱序里可能残留指向
							// 已释放页的描述符（实测紧跟本行之后就是
							// `[GV] av=addr=0x28`，即 KeySpace=nullptr 加
							// `sizeof(Element)*2+8` 的偏移）。
							// 只打描述符，不解引用 KeySpace：前驱槽里的 KeySpace
							// 可能指向已释放的页（`Size` 仍是旧值、`KeySpace`
							// 非空），`GetUIntElement` 就是 `[GV] av=addr=0x28`
							// 的来源，而 try/catch 接不住 SEH。
							for (unsigned int AA = 0; AA + 1 < AN0 && AA < 20; AA += 2) {
								try {
									Element& AAE = GetEleOrder(RAnte, AA);
									if (NullElementSetTest(AAE, NullElementSet)) continue;
									if (AAE.KeySpace == nullptr) continue;
									fprintf(stderr, " [%u sz=%u]", AA, (unsigned)AAE.Size);
								}
								catch (...) {}
							}
							fprintf(stderr, "%c", 10);
							fflush(stderr);
						}
						bool RBlocked = false;
						// 上界同时受 `Size` 与项数约束：残留描述符的项数可能
						// 大于实际缓冲，只按其一项会越界读页表
						// （实测 `[GV] av=addr=0x28` 就在下面那次 GetEleOrder）。
						unsigned int RAnteN = GetEleOrderSize(RAnte);
						unsigned int RAnteCap = (unsigned int)(RAnte.Size / sizeof(Element));
						if (RAnteCap < RAnteN && RAnteCap >= 2) RAnteN = RAnteCap;
						// 空序（`n=0` 或 `n=1`）不是真前驱：`ElementOrderSetTest`
						// 对空序也成立，于是捕获器这类**无前驱的源头节点**会
						// 进入门控并被判为"有前驱要等"，永远不派单
						// （实测 `[DISP] a=0 mi=DbgCatchKeyedPending ante=1`
						// 之后没有任何派单，`[CATCHE]` 一次都不打印）。
						// 用循环条件 `RAnteN >= 2` 表达，而不是 `continue`
						// ——后者在这是外层 while 的 continue，会跳过派单本身。
						for (unsigned int RA = 0; RAnteN >= 2 && RA + 1 < RAnteN; RA += 2) {
							Element& RAE = GetEleOrder(RAnte, RA);
							if (NullElementSetTest(RAE, NullElementSet)) continue;
							if (RAE.KeySpace == nullptr || RAE.Size < sizeof(unsigned int)) continue;
							// 描述符可能指向已释放的页（`Size` 仍是旧值）：
							// 解引用就是 `[GV] av=addr=0x28`，而 try/catch 接不住
							// SEH。前驱只是"是否延后一轮"的提示，读不到就按
							// 不存在处理——宁可让节点早跑一轮，也不要整链崩。
							//
							// 判据收紧到"必须是一个裸 UInt 叶子"：前驱槽的合法
							// 形态只有 `Size == sizeof(unsigned int)`。实测残留槽
							// 是 `sz=4` 但 KeySpace 已失效，先拷到本地再读，
							// `CopyElementFunction` 会踩从而抛错，而不是让
							// `GetUIntElement` 直接 AV。
							if (RAE.Size != sizeof(unsigned int)) continue;
							// 再把值拷出来读：`CopyElementFunction` 会踩到坏
							// KeySpace 从而抛错，`GetUIntElement(RAE)` 则直接 AV。
							unsigned int PreAddrProbe = UINT_MAX;
							{
								Element UProbe;
								NewUIntElementFunction(EmptyElement, UProbe);
								bool Copied = false;
								try { CopyElementFunction(RAE, UProbe); Copied = true; }
								catch (...) { Copied = false; }
								if (Copied && UProbe.KeySpace != nullptr &&
									UProbe.Size == sizeof(unsigned int)) {
									PreAddrProbe = GetUIntElement(UProbe);
								}
								ReleaseElementFunction(EmptyElement, UProbe);
							}
							// 无效前驱哨兵不参与门控。
							// 图工厂在"有前驱槽但对不上任何生产者"时会把
							// 槽填成 `UINT_MAX`（`[ANTE] a=3 n=2 p4294967295`
							// 实证：`BKDom` 是 `Common` 共享槽，图上没有生产者
							// 边）。拿它当"永不落定的前驱"会让节点被永久拦截。
							//
							// **不能**再用 `PdZRoundKeyReady`（"输出已写回
							// EES"）当判据：实测所有节点的写回都发生在
							// `[FIN] done` 之后的收尾段，而本门控在派单段
							// （`FIN` 之前）执行——那个标志在派单段恒为假，
							// 于是任何有前驱的节点被永久拦住：
							// `[GATE] hold a=3 mi=BootstrapBuildKeyedSolution
							//  p2=hit1/rdy0` 每轮重复，R 一路空转到几百，
							// 构建段一次都没跑起来。
							//
							// 正确语义：前驱**尚未落定**就必须拦。
							//
							// 判据三层，任一成立即等：
							//   1) `PdZRoundHit`  —— 前驱本轮刚落定，值还没写回；
							//   2) 前驱状态不是 Processed/Success/Tractable/Zero
							//      —— 还在 Pending/Untractable/TraUntractable/Wait；
							//   3) 前驱从未把输出写回过（`!PdZRoundKeyReady`）
							//      —— 它虽被晋升成 Tractable，但本轮还没跑，
							//      共享槽里仍是初值。
							//
							// 第 3 条是这次的关键：`[PRED] a=6 p=5 st=0x2 base=2`
							// 显示 a=5（Construct）被判成"已落定"而放行 a=6，
							// 可 a=5 本轮一次都没跑，BCR 还是空的 ——
							// `[RTD] bcr-in sz=0` 就是它造成的。
							{
								unsigned int PreAddr2 = PreAddrProbe;
								{
									static unsigned int s_Pp = 0;
									if (s_Pp < 30) {
										s_Pp++;
										fprintf(stderr, "[PP0] a=%u p=%u%c",
											GetUIntElement(CycleAddress), PreAddr2, 10);
										fflush(stderr);
									}
								}
								// 前驱地址必须落在**当前 QFM 的 arena 内**：
								// 两套 QFM（原图 / 替换后的图）地址空间重叠，
								// 拿 a=8 去当前 QFM 解析会读到另一个图的节点，
								// 于是"前驱"变成了一个毫不相关的 Tractable 节点。
								// 实测 `[BL] trhead a=0` 所在 QFM 的 `end=9`，
								// 而 a=8 属于 `end=10` 的那张图。
								// arena 上界改成**在派单开始时算好一次**并缓存：
								// 每次进这里重新 `GetEleOrder(*PDZQFMMap, ...)` 会在
								// 两张图交替时踩到结构不一致的槽——实测
								// `[PP1] a=3 p=2 hit=0` 之后立刻
								// `[GV] av=addr=0x28`，崩的就是这一行。
								if (CachedQEnd != UINT_MAX && PreAddr2 >= CachedQEnd) continue;
								// 地址必须在本图**真实分配过**：仅靠范围判断会
								// 放行另一张图残留的地址，随后读槽即 AV。
								if (PDZValidAddrN > 0 && PreAddr2 < 4096 &&
									PDZValidAddr[PreAddr2] == 0) continue;
								// 自我引用不算前驱：残留/装配错误的前驱序里可能
							// 存着自己的地址，那会让节点永远等自己落定。
							// 实测捕获器 `[DISP] a=4 mi=DbgCatchKeyedPending`
							// 之后没有 `[DISP2]`，而同轮 a=1/3/5/7 都到了。
							if (PreAddr2 == GetUIntElement(CycleAddress)) continue;
							// 前驱本轮被门控挡下（一次都没跑）：消费者必须一起
							// 延后，否则它读到的还是前驱的旧状态 0x2 而当"已落定"。
							// 已被替换/消费的占位地址不再是节点：跳过，
							// 不要拿它去 QFM 里解析（会抛 C++ 异常）。
							{
								extern bool PdZIsConsumed(unsigned int Addr);
								if (PdZIsConsumed(PreAddr2)) continue;
							}
							{
								extern bool PdZRoundWasHeld(unsigned int Addr);
								if (PdZRoundWasHeld(PreAddr2)) { RBlocked = true; break; }
							}
							if (PdZRoundHit(PreAddr2)) { RBlocked = true; break; }
								{
									static unsigned int s_Pp2 = 0;
									if (s_Pp2 < 30) {
										s_Pp2++;
										fprintf(stderr, "[PP1] a=%u p=%u hit=0%c",
											GetUIntElement(CycleAddress), PreAddr2, 10);
										fflush(stderr);
									}
								}
								// 无效/跨图前驱：跳过它，但**不跳过整个门控**。
								// 早先这里直接 `continue`，把后面的 arena 与
								// "地址是否真实分配过"检查一并跳过，
								// 于是节点带着指向别图的地址去派单，
								// `PDMain` 读它时 AV（`[PP1] a=0 p=8` →
								// `[PDMX] seh code=0xC0000005`）。
								continue;
							}
						}
						if (RBlocked) {
							{
								extern void PdZRoundMarkHeld(unsigned int Addr);
								PdZRoundMarkHeld(GetUIntElement(CycleAddress));
							}
							gPDZRoundHeld.fetch_add(1);
							{	// 拦截指纹：前驱门控是否真的生效同样需要读数。
								// 只打前 8 条，避免热路径刷屏。
								static unsigned int s_GateLog = 0;
								bool IsC3 = (memcmp(PDZCurMI, "DbgCatch", 8) == 0);
								(void)IsC3;
								if (s_GateLog < 40) {
									s_GateLog++;
									char GMI[40] = { 0 };
									try {
										Element& GM = GetEleOrder(TractableNode, MapInformation);
										if (GM.KeySpace != nullptr && GM.Size > 0) {
											unsigned int GL = GM.Size - 1 < 39 ? GM.Size - 1 : 39;
											memcpy(GMI, GM.KeySpace, GL);
										}
									}
									catch (...) {}
									fprintf(stderr, "[GATE] hold a=%u mi=%s c=%d doneN=%u:",
										GetUIntElement(CycleAddress), GMI, (int)IsC3,
										gPDZRoundDoneN.load());
									// 逐前驱明细：光有"被拦"读数不足以判断
									// 到底在等谁——前驱可能是输入叶（永远不会
									// 被标记就绪），也可能是真正的生产者。
									for (unsigned int RD = 0; RD + 1 < GetEleOrderSize(RAnte) && RD < 12; RD += 2) {
										Element& RDE = GetEleOrder(RAnte, RD);
										if (NullElementSetTest(RDE, NullElementSet)) continue;
										if (RDE.KeySpace == nullptr || RDE.Size < sizeof(unsigned int)) continue;
										unsigned int PDA = GetUIntElement(RDE);
										fprintf(stderr, " p%u=hit%d/rdy%d",
											PDA, (int)PdZRoundHit(PDA),
											(int)PdZRoundKeyReady(PDA));
									}
									fprintf(stderr, "%c", 10);
									fflush(stderr);
								}
							}
							ZeroElementFunction(EmptyElement, TractableNode);
							GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
							continue;
						}
					}
				}
				if (AllotStackRem < 262144ull) {
					fprintf(stderr, "[STK] skip-dispatch rem=%llu a=%u%c", AllotStackRem,
						GetUIntElement(CycleAddress), 10);
					fflush(stderr);
					ZeroElementFunction(EmptyElement, TractableNode);
					break;
				}
				// 派单前清理前驱表：把指向"本图未分配地址"的项摘掉。
				// 否则 `PDMain` 自己遍历前驱时会读不存在的槽并 AV
				// （实测 `[PP1] a=0 p=8` 之后 `[PDMX] seh code=0xC0000005`，
				// 而 `a=0` 已通过门控即将派单）。
				if (PDZValidAddrN > 0 && TractableNode.KeySpace != nullptr &&
					TractableNode.Size >= (AntecedentQuestionOrder + 1) * sizeof(Element)) {
					try {
						Element& AN7 = GetEleOrder(TractableNode, AntecedentQuestionOrder);
						if (ElementOrderSetTest(AN7, ElementOrderSet) && AN7.KeySpace != nullptr) {
							unsigned int AN7N = GetEleOrderSize(AN7);
							unsigned int AN7C = (unsigned int)(AN7.Size / sizeof(Element));
							if (AN7C < AN7N) AN7N = AN7C;
							for (unsigned int A7 = 0; A7 + 1 < AN7N; A7 += 2) {
								Element& E7 = GetEleOrder(AN7, A7);
								if (E7.KeySpace == nullptr || E7.Size != sizeof(unsigned int)) continue;
								unsigned int P7 = GetUIntElement(E7);
								bool Drop = (P7 < 4096 && PDZValidAddr[P7] == 0);
								// 已被替换掉的占位地址同样要摘掉：它不再是节点，
								// `PDMain` 读它必崩（实测 `[PP1] a=0 p=8` 之后
								// `[PDMX] seh code=0xC0000005`，而 a=8 正是
								// `ParadigmArithStep` 占位被替换前的地址）。
								if (!Drop) {
									extern bool PdZIsConsumed(unsigned int Addr);
									if (PdZIsConsumed(P7)) Drop = true;
								}
								if (Drop) {
									ZeroElementFunction(EmptyElement, E7);
									ZeroElementFunction(EmptyElement, GetEleOrder(AN7, A7 + 1));
								}
							}
						}
					}
					catch (...) {}
				}
				{
					bool IsC4 = false;
					try {
						Element& D0m = GetEleOrder(TractableNode, MapInformation);
						if (D0m.KeySpace != nullptr && D0m.Size > 8 &&
							memcmp(D0m.KeySpace, "DbgCatch", 8) == 0) IsC4 = true;
					}
					catch (...) {}
					static unsigned int s_D2 = 0;
					bool IsC5 = (memcmp(PDZCurMI, "DbgCatch", 8) == 0);
					{
						static unsigned int s_Z = 0;
						if (s_Z < 24) {
							s_Z++;
							fprintf(stderr, "[DISP3] a=%u curmi=%s%c",
								GetUIntElement(CycleAddress), PDZCurMI, 10);
							fflush(stderr);
						}
					}
					if (s_D2 < 24 || IsC5) {
						if (s_D2 < 24) s_D2++;
						fprintf(stderr, "[DISP2] a=%u reached-dispatch c=%d%c",
							GetUIntElement(CycleAddress), (int)IsC5, 10);
						fflush(stderr);
					}
				}
				PDZLastActiveStage = 10;
				PDZLastActiveNode = GetUIntElement(CycleAddress);
				// 派单入口指纹：`[GV] av` 若紧跟在 `[ALOE]` 之后，说明崩在
				// 本次派单体内（算子/构造），而不是派单前的链遍历。
				{
					static unsigned int s_AloE = 0;
					bool IsCatch = false;
					try {
						Element& EM0 = GetEleOrder(TractableNode, MapInformation);
						if (EM0.KeySpace != nullptr && EM0.Size > 8 &&
							memcmp(EM0.KeySpace, "DbgCatch", 8) == 0) IsCatch = true;
					}
					catch (...) {}
					if (s_AloE < 24 || IsCatch) {
						s_AloE++;
						char EMI[40] = { 0 };
						try {
							Element& EM = GetEleOrder(TractableNode, MapInformation);
							if (EM.KeySpace != nullptr && EM.Size > 0) {
								unsigned int EL = EM.Size - 1 < 39 ? EM.Size - 1 : 39;
								memcpy(EMI, EM.KeySpace, EL);
							}
						}
						catch (...) {}
						fprintf(stderr, "[ALOE] a=%u mi=%s st=0x%X%c",
							PDZLastActiveNode, EMI, ANState, 10);
						fflush(stderr);
					}
				}
				PDZCaptureActiveMI(GetEleOrder(TractableNode, MapInformation));
				// 静默栅：收尾阶段阻断业务节点派发——白名单内
				// 基础设施/收尾图节点仍放行。节点保持 QN_Tractable
				// 滞留，由收尾判定忽略、引擎退出时随进程回收。
				if (QuestionFlowQuiesced(Range) &&
					!QuestionFlowQuiesceBypass(GetEleOrder(TractableNode, MapInformation))) {
					QuestionFlowQuiesceClear(Range);
				}
				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);
				PDZLastQuestionWorkTick = PDZNowMs();
				PDZAllotSeq++;
				PDZAllotLogPush(GetUIntElement(CycleAddress), GetEleOrder(TractableNode, MapInformation));
				PDZAllotted++;
				PDZLastActiveStage = 11;
				NewPollingDrivenFunction(EmptyElement, PDElement);

				Element* EleTest = &GetEleOrder(Range, KRSPDZ_EES);

				PDZLastActiveStage = 12;
				SetQuestionNodePollingDrivenFunction(TractableNode, PDElement);

				GetEleOrder(PDElement, PD_EES) |= GetEleOrder(Range, KRSPDZ_EES);
				GetEleOrder(PDElement, PD_UMapSet) |= GetEleOrder(Range, KRSPDZ_UMapSet);
				GetEleOrder(PDElement, PD_PMapSet) |= GetEleOrder(Range, KRSPDZ_PMapSet);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_EES_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_Thread_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_Thread_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_PMapSet_Map) |= GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_PMapSet_Map);

				PDZLastActiveStage = 13;
				int PDMOk = 0;
				// Yield: PDMain may block for a long time (wait-type nodes:
				// ServiceFormReceipt 60s / CalcWaitItem 30s / math waiters).
				// Running it under QFM lock starves the pump thread (RecyclePD)
				// and the request thread -> [WD] qfm=<tid>/1 stuck + allot=1
				// parked inside TwoIntAdd. Drain this thread recursion, run,
				// then re-lock to the original depth (outer lock_guard stays
				// balanced; same semantics as SvcSandboxWaitYield).
				PDZLastActiveStage = 16;
				// DrainN = 实际解掉的层数。随后无论 PDMain 走正常返回、
				// C++ 异常还是 SEH 跳过局部 lock_guard，都统一按
				//   while (实际深度 > DrainN) unlock;  then  重锁 DrainN 层
				// 收口：残留层归零再逐层重锁回去。
				// 旧写法只补 lock DrainN 次、不清理残留，一旦 PDMain 体内
				// 有 lock_guard 被 SEH 跳过，_Count 就逐轮漂高
				// （[WD] qfm=<tid>/528046628 实证）；而若某次 DrainSelfCount
				// 读到的深度偏小，重锁层数又会少于外层 lock_guard 的层数，
				// 后续 unlock 把 _Count 打成负数、SRW 永占、全体线程饿死
				// （[STALL-RAW] qfm=<allotTid>/1 + allotBusy=1 实证：
				// 派单线程自己持锁却停在 allot-enter 再也出不来）。
				unsigned int DrainN = 0;
				{
					unsigned int HoldDepth = QuestionFlowMapHoldDepth();
					if (HoldDepth > 0) DrainN = QuestionFlowMapDrainSelfCount();
				}
				PDZLastActiveStage = 17;
				try {
					PDMOk = PDMainGuarded(PDElement);
					{
						static unsigned int s_Pd = 0;
						bool IsC6 = (memcmp(PDZCurMI, "DbgCatch", 8) == 0);
						if (s_Pd < 24 || IsC6) {
							if (s_Pd < 24) s_Pd++;
							fprintf(stderr, "[PDMR] a=%u ok=%d mi=%s%c",
								PDZLastActiveNode, PDMOk, PDZCurMI, 10);
							fflush(stderr);
						}
					}
				}
				catch (...) { PDMOk = 0; }
				PDZLastActiveStage = 18;
				// 收口：先把 PDMain 遗留的层全部清掉（最多 64 层保险），
				// 再精确重锁 DrainN 层回去，使本帧外层 lock_guard 的
				// 簿记与进入时一致。
				for (unsigned int Cl = 0; Cl < 64; Cl++) {
					unsigned int Now = QuestionFlowMapHoldDepth();
					if (Now <= DrainN) break;
					QuestionFlowMapMutex.unlock();
				}
				for (unsigned int Lk = 0; Lk < DrainN; Lk++)
					QuestionFlowMapMutex.lock();
				PDZLastActiveStage = 19;

				if (PDMOk) {
					PDRetryMap.erase(PDRetryKey(PDZQFMMap->KeySpace, GetUIntElement(CycleAddress)));
					PDZLastActiveStage = 14;
					AddPollingDrivenManagerFunction(PDElement, GetEleOrder(Range, KRSPDZ_PDManager));
					PDZLastActiveStage = 15;
					// PDMain 内联执行完（PDMOk=1）即本节点在本轮完成：
					// 登记后，同一次遍历里的串行后继会被上面的闸门挡住。
					{
						extern bool PdZRoundAddDone(unsigned int Addr);
						PdZRoundAddDone(GetUIntElement(CycleAddress));
					}
					// 捕获器：本轮捕获到东西就重新武装，下一轮再扫一次。
					// 只用数值地址重新定位节点，不碰已失效的句柄。
					if (memcmp(PDZCurMI, "DbgCatch", 8) == 0) {
						static unsigned int s_RAn = 0;
						if (s_RAn < 12) {
							try {
								Element& CPx = GetEleOrder(*PDZQFMMap, QuestionFlowMap_Struct::QFM_Parameter);
								unsigned int PSx = CPx.KeySpace != nullptr ?
									GetUIntElement(GetEleOrder(CPx, QuestionFlowMap_Struct::QFM_PageSize)) : 0u;
								Element& ORx = GetEleOrder(*PDZQFMMap, QuestionFlowMap_Struct::QFM_Order);
								if (PSx != 0 && ORx.KeySpace != nullptr &&
									DispatchAddr / PSx < GetEleOrderSize(ORx)) {
									Element& PGx = GetEleOrder(ORx, DispatchAddr / PSx);
									if (PGx.KeySpace != nullptr &&
										DispatchAddr % PSx < GetEleOrderSize(PGx)) {
										Element& Nx = GetEleOrder(PGx, DispatchAddr % PSx);
										if (!NullElementSetTest(Nx, NullElementSet) &&
											Nx.Size >= (MapActiveState + 1) * sizeof(Element)) {
											unsigned int Sx = GetUIntElement(GetEleOrder(Nx, MapActiveState));
											GetUIntElement(GetEleOrder(Nx, MapActiveState)) =
												(Sx & ~0x7u) | QN_Tractable;
											s_RAn++;
											fprintf(stderr, "[REARM] a=%u from=0x%X n=%u%c",
												DispatchAddr, Sx, s_RAn, 10);
											fflush(stderr);
										}
									}
								}
							}
							catch (...) {}
						}
					}
				}
				else {
					// param not ready / construct failed (context item
					// checked out by concurrent PD): put back partial holds,
					// revert node to Tractable for next-round retry; PD not
					// added to manager, drop local views to avoid dangling.
					PDDestructGuarded(PDElement);
					unsigned int RetryAddr = GetUIntElement(CycleAddress);
					// 占用竞争窗口可长达一个等待型 PD 的整段超时
					// （ServiceFormReceipt 60s / CalcWaitItem 30s）：8 次计数
					// 上限在竞争期内必耗尽，节点僵死成永久 Wait、链断。
					// 改为时间窗内重试（90s 覆盖最长持项），512 次保险丝
					// 防止确定性失败空转；超时仍驻 Wait 由收尾/看门狗回收。
					// 占位语义的节点（原态是 Pending/TraUntractable）失败是**确定性**的：
					// 它的 MI 是方案名，PD 永远构造不出那个算子，重试多少次都一样。
					// 这类节点必须立刻回到等待语义（由捕获链认领），
					// 绝不能消耗重试额度后在 Wait 里僵死——否则
					// `BootstrapInspireRearm` / `MathUIntAdd` 会永久停在 `st=0x5`。
					if (DispatchOrigBase == QN_Pending ||
						DispatchOrigBase == QN_TraUntractable ||
						DispatchOrigBase == QN_Untractable) {
						unsigned int Hold = QN_TraUntractable;
						if (DispatchOrigBase == QN_Pending) Hold = QN_Pending;
						else if (DispatchOrigBase == QN_Untractable) Hold = QN_Untractable;
						try { Hold |= GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & ~0x7u; }
						catch (...) {}
						GetUIntElement(UIntElement) = Hold;
						PDMarkNodeSafe(UIntElement, PDElement);
						ZeroElementFunction(EmptyElement, PDElement);
						ZeroElementFunction(EmptyElement, TractableNode);
						GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
						continue;
					}
					{
						PDRetryEnt& REnt = PDRetryMap[PDRetryKey(PDZQFMMap->KeySpace, RetryAddr)];
						unsigned long long RNow = PDZNowMs();
						if (REnt.Count == 0) REnt.FirstMs = RNow;
						REnt.Count++;
						if ((RNow - REnt.FirstMs) < 90000ull && REnt.Count <= 512) {
							// 回退只改 3 位状态码，保留启发位 0x100：
							// 整字覆写会把启发节点洗成普通可执行节点，
							// 捕获链永远无法认领它。
							// ★ 回退目标必须按**原状态**决定，不能一律写 Tractable：
							// TraUntractable(0x7)/Untractable(0x4) 的语义是"等图内
							// 前驱落定"，它们本来就不该被派单。一律改写成
							// QN_Tractable 会让节点脱离等待语义、直接挂到可执行链
							// 上（实证 ContextMaintainPut 声明 0x7、部署后恒 0x2，
							// 下游 ContextMaintainGet 永远等不到前驱结算）。
							// 只有原本就可执行（Tractable/Wait）的才回 Tractable。
							// 必须用**派单前**缓存的原状态：派单时已经把节点
							// 改写成 `QN_Wait`（0x5），到这里再读只会得到 0x5，
							// 于是 TraUntractable 永远回退成 Tractable，
							// 节点丢掉"等图内前驱落定"的语义、又不在等待链上，
							// 结果是"既不被捕获、构造也失败"——`mi=BootstrapInspireRearm`
							// 与 `mi=MathUIntAdd` 都停在 `st=0x5`、MI 仍是方案名。
							unsigned int RetryOrig = DispatchOrigBase;
							if (RetryOrig == 0xFFu) {
								try { RetryOrig = GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & 0x7u; }
								catch (...) { RetryOrig = QN_Tractable; }
							}
							unsigned int RetryState =
								(RetryOrig == QN_TraUntractable) ? QN_TraUntractable :
								(RetryOrig == QN_Untractable) ? QN_Untractable :
								(RetryOrig == QN_Pending) ? QN_Pending : QN_Tractable;
							try { RetryState |= GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & ~0x7u; }
							catch (...) {}
							GetUIntElement(UIntElement) = RetryState;
							PDMarkNodeSafe(UIntElement, PDElement);
						}
					}
					ZeroElementFunction(EmptyElement, PDElement);
				}
			}

			ZeroElementFunction(EmptyElement, TractableNode);
			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		// Chain repair, triggered by DAMAGE only.
		//
		// The previous trigger was "nothing dispatched this round AND a
		// full-arena state scan finds a Tractable node". That is not damage:
		// a busy queue looks exactly the same - the head is waiting on its
		// predecessor, so nothing dispatches. Every such round reseated the
		// tractable head in address order, which was measured as trF jumping
		// 1 -> 0 -> 8 -> 2 -> 11 with no node ever having run, and as the
		// head being pulled back onto a node that was still parked.
		//
		// A rebuild is only justified when the head or tail names something
		// that cannot be walked: out of range, an empty slot, or a slot whose
		// next/last words are gone. Those are the conditions that actually
		// make the chain unreadable; a waiting node is readable and correct.
		if (PDZAllotted == 0) {
			PDZLastActiveStage = 24;
			Element& FEOrd = GetEleOrder(*PDZQFMMap, QFM_FEAddress);
			Element& QOrd = GetEleOrder(*PDZQFMMap, QFM_Order);
			Element& QP = GetEleOrder(*PDZQFMMap, QFM_Parameter);
			unsigned int QEnd = GetUIntElement(GetEleOrder(QP, QFM_End));
			unsigned int QPSize = GetUIntElement(GetEleOrder(QP, QFM_PageSize));
			if (QPSize == 0) QPSize = 1;
			if (QEnd > 0x1000000u) QEnd = 0x1000000u;

			// Is this address a node we could actually walk?
			auto ChainNodeUsable = [&](unsigned int Addr) -> bool {
				if (Addr == UINT_MAX) return false;			// no such pointer
				if (Addr >= QEnd) return false;				// out of range
				unsigned int Pg = Addr / QPSize;
				if (Pg >= GetEleOrderSize(QOrd)) return false;
				Element& Page = GetEleOrder(QOrd, Pg);
				if (!ElementOrderSetTest(Page, ElementOrderSet)) return false;
				if (Addr % QPSize >= GetEleOrderSize(Page)) return false;
				Element& Node = GetEleOrder(Page, Addr % QPSize);
				if (NullElementSetTest(Node, NullElementSet)) return false;
				if (!ElementOrderSetTest(Node, ElementOrderSet)) return false;
				return GetEleOrderSize(Node) > NextAddress;
			};

			unsigned int HeadF = GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF));
			unsigned int TailE = GetUIntElement(GetEleOrder(FEOrd, QFM_TractableE));
			// A head of UINT_MAX means "the chain holds nothing" - that is a
			// real state, not damage, so it is not a trigger either. Damage is
			// a pointer that is not UINT_MAX and still cannot be walked.
			bool Damaged = false;
			if (HeadF != UINT_MAX && !ChainNodeUsable(HeadF)) Damaged = true;
			if (TailE != UINT_MAX && !ChainNodeUsable(TailE)) Damaged = true;
			// Head and tail disagreeing about emptiness is also damage: one end
			// says "chain is empty", the other names a node.
			if (!Damaged &&
				((HeadF == UINT_MAX) != (TailE == UINT_MAX))) Damaged = true;

			if (Damaged) {
				unsigned int PrevAddr = UINT_MAX;
				unsigned int FirstAddr = UINT_MAX;
				unsigned int FoundCnt = 0;
				for (unsigned int ScanI = 0; ScanI < QEnd; ScanI++) {
					unsigned int SPg = ScanI / QPSize;
					if (SPg >= GetEleOrderSize(QOrd)) break;
					Element& SPage = GetEleOrder(QOrd, SPg);
					if (!ElementOrderSetTest(SPage, ElementOrderSet) ||
						ScanI % QPSize >= GetEleOrderSize(SPage)) break;
					Element& SNode = GetEleOrder(SPage, ScanI % QPSize);
					unsigned int SState = 0;
					// 链成员全态保留：Tractable 链合法承载
					// Tractable/Wait/Success（RemoveNode default 分支即按
					// 此判定脱链）。只回挂 QN_Tractable 会把在飞 Wait 与
					// 待晋升 Success 节点逐出链。
					if (!SafeReadQuestionNodeState(SNode, SState) ||
						(SState != QN_Tractable && SState != QN_Wait &&
							SState != QN_Success)) {
						continue;
					}
					Element& SLast = GetEleOrder(SNode, LastAddress);
					Element& SNext = GetEleOrder(SNode, NextAddress);
					if (SLast.KeySpace == nullptr || SNext.KeySpace == nullptr ||
						SLast.Size != sizeof(unsigned int) ||
						SNext.Size != sizeof(unsigned int)) {
						continue;
					}
					GetUIntElement(SLast) = PrevAddr;
					GetUIntElement(SNext) = UINT_MAX;
					if (PrevAddr != UINT_MAX) {
						unsigned int PPg = PrevAddr / QPSize;
						Element& PNode = GetEleOrder(GetEleOrder(QOrd, PPg),
							PrevAddr % QPSize);
						GetUIntElement(GetEleOrder(PNode, NextAddress)) = ScanI;
					}
					if (FirstAddr == UINT_MAX) FirstAddr = ScanI;
					PrevAddr = ScanI;
					FoundCnt++;
				}
				fprintf(stderr, "[CHNREB] qfm=%p n=%u first=%u last=%u headF=%u tailE=%u\n",
					(void*)PDZQFMMap->KeySpace, FoundCnt, FirstAddr, PrevAddr,
					HeadF, TailE);
				fflush(stderr);
				if (FoundCnt != 0) {
					GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF)) = FirstAddr;
					GetUIntElement(GetEleOrder(FEOrd, QFM_TractableE)) = PrevAddr;
				}
			}
		}


		PDZAllotActive = 0;
		PDZLastActiveStage = 25;
		return true;
	}

	Map KRSPollingDrivenZeroAllotPD(&NullElementSet, &KRSPollingDrivenZero, KRSPollingDrivenZeroAllotPDFunction);

	bool KRSPollingDrivenZeroPushBackFunction(Element& Domain, Element& Range)
	{
		// 维护动作进行中：禁止后推（地址正在被压实改写）。
		if (gPDZPushBackSuspend.load()) return true;
		// QFM 槽结构校验：引擎/QuestionMap 槽损坏时按空链返回。
		if (Range.KeySpace == nullptr || GetEleOrderSize(Range) <= KRSPDZ_QuestionMap) { return true; }
		Element& QFMRefBP = GetEleOrder(Range, KRSPDZ_QuestionMap);
		if (QFMRefBP.KeySpace == nullptr || QFMRefBP.Size != 3 * sizeof(Element)) { return true; }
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

		// 期二环判：链长不可能超过 QFM_End——超限即成环，跳出并留指纹。
		unsigned int PDZChainCap = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End)) + 64;
		if (PDZChainCap > 0x400000u) { PDZChainCap = 0x400000u; }
		unsigned int PDZChainIter = 0;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}
			if (++PDZChainIter > PDZChainCap) {
				SvcDiagF("[CYC] recycle addr=%u cap=%u\n",
					GetUIntElement(CycleAddress), PDZChainCap);
				fflush(stderr);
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

		if (End == LazyNumber) {
			return true;
		}
		// 缩容回收由 KRSPollingDrivenZeroRecursionRecycle 代办：本函数
		// 作为图节点在 PD 在飞上下文执行（自身计入 in-flight），
		// in-flight==0 门控在此永不可达——就地 defrag 不安全。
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

		PDZExpandCallerId = 6;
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
