#include"Service.h"

#include"Solution/h.cpp/All_Solution.h"
#include"Bootstrap_Base/h.cpp/All_Bootstrap_Base.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Bootstrap_Base/h.cpp/BootstrapIntentionalitySuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"Language/h.cpp/All_Language.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"

#include<Windows.h>
#include<string>
#include<thread>
#include<atomic>
#include<vector>

namespace Q_A {
	namespace ServiceEngine {
		using namespace SolutionLanguageExplainManager_Struct;

		// Compile .lan/.pi into an SLM (same sequence as the Q_A_Start loader).
		inline bool CompileSolutionSLM(const char* LanPath, const char* PiPath, Element& SLM)
		{
			Element Address, FstreamElement;
			NewFstreamFunction(EmptyElement, FstreamElement);

			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);
			GetStringElement(StringElement) = LanPath;
			StringToStreamFunction(StringElement, Address);
			OpenFstreamFunction(Address, FstreamElement);
				NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
			CloseFstreamFunction(EmptyElement, FstreamElement);
			ReleaseElementFunction(EmptyElement, Address);

			GetStringElement(StringElement) = PiPath;
			StringToStreamFunction(StringElement, Address);
			OpenFstreamFunction(Address, FstreamElement);
			FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
			CloseFstreamFunction(EmptyElement, FstreamElement);
			ReleaseElementFunction(EmptyElement, Address);

			ReleaseStringFunction(EmptyElement, StringElement);
			ReleaseFstreamFunction(EmptyElement, FstreamElement);

			SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, SLM);
			return true;
		}
	}

	// Redirect every context referenced by the SLM parameter dictionaries to the
	// bootstrap inspire context (SI=0xFF00). This is what makes .pi bindings like
	// "Engine SuperIndex 2" resolve inside the dedicated inspire context instead of
	// the kernel context. Mirrors BootstrapFillInspireContextDictionaries.
	static void FillInspireContextDictionaries(Element& ParameterDictionaries,
		Element& Dictionaries)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element InspireContextSI;
		GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntElement, InspireContextSI);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
			ParameterDictionaries, SLPD_Parameter), SLPD_PageSize));
		unsigned int PDEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			ParameterDictionaries, SLPD_Parameter), SLPD_End));
		if (PageSize == 0) {
			ReleaseElementFunction(EmptyElement, InspireContextSI);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return;
		}

		for (unsigned int midI = 0; midI < PDEnd; midI++) {
			Element& ContextInformation = GetEleOrder(GetEleOrder(GetEleOrder(
				ParameterDictionaries, SLPD_Order), midI / PageSize),
				(midI % PageSize) * SLPD_OrderSize + SLPD_ContextInformation);
			if (NullElementSetTest(ContextInformation, NullElementSet)) {
				continue;
			}
			GetEleOrder(ParaPair, 0) |= ContextInformation;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				continue;
			}
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			Element Copy;
			CopyElementFunction(InspireContextSI, Copy);
			GetEleOrder(ParaOrder, 1) &= Copy;
			PutSolutionLanguageContextDictionariesFunction(ParaOrder, Dictionaries);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
		}

		ReleaseElementFunction(EmptyElement, InspireContextSI);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);
	}

	// Deploy an SLM solution onto the given engine using the same chain as the
	// standard startup (KRSStartExecuteSolution): SolutionFactory -> solution
	// element -> LoginKRSSolutionManager. Returns true when the solution landed
	// in the engine solution manager.
	// Service map table for the dedicated engine private map searcher.
	// Includes every map the ServiceInspireLoop.lan nodes reference, plus the
	// bootstrap maps used by the loop (post/catch/build).
	static struct { const char* Name; Map* Ptr; } SvcPMapTable[] = {
		{ "ServicePack", &ServicePack },
		{ "ServiceEncode", &ServiceEncode },
		{ "ServiceDecode", &ServiceDecode },
		{ "ServiceRequestNext", &ServiceRequestNext },
		{ "ServiceRespond", &ServiceRespond },
		{ "ServiceField", &ServiceField },
		{ "ServiceOrderItem", &ServiceOrderItem },
		{ "ServiceOrderItemKeep", &ServiceOrderItemKeep },
		{ "ServiceFieldEq", &ServiceFieldEq },
		{ "ServiceResponseMake", &ServiceResponseMake },
		{ "ServiceOr", &ServiceOr },
		{ "ServiceNot", &ServiceNot },
		{ "ServiceAnd", &ServiceAnd },
		{ "ServiceKBaseList", &ServiceKBaseList },
		{ "ServiceKBaseObjects", &ServiceKBaseObjects },
		{ "ServiceInspectContexts", &ServiceInspectContexts },
		{ "ServiceInspectQFlow", &ServiceInspectQFlow },
		{ "ServiceInspectMachine", &ServiceInspectMachine },
		{ "ServiceRouteLoad", &ServiceRouteLoad },
		{ "ServiceRouteFilter", &ServiceRouteFilter },
		{ "ServiceRouteMatch", &ServiceRouteMatch },
		{ "ServiceRouteDomain", &ServiceRouteDomain },
		{ "ServiceGateBusy", &ServiceGateBusy },
		{ "ServiceGateMark", &ServiceGateMark },
		{ "BootstrapPostInspireQuestion", &BootstrapPostInspireQuestion },
		{ "BootstrapInspireTask", &BootstrapInspireTask },
		{ "BootstrapPostIf", &BootstrapPostIf },
		{ "BootstrapWaitInspireDrain", &BootstrapWaitInspireDrain },
		{ "BootstrapSetBool", &BootstrapSetBool },
		{ "BootstrapClearBool", &BootstrapClearBool },
		{ "BootstrapSemTryAcquire", &BootstrapSemTryAcquire },
		{ "BootstrapSemRelease", &BootstrapSemRelease },
		{ "BootstrapCatchInspire", &BootstrapCatchInspire },
		{ "BootstrapBuildKeyedSolution", &BootstrapBuildKeyedSolution },
		{ "BootstrapSetEngineExit", &BootstrapSetEngineExit },
		{ "BootstrapAttachInspireSolutions", &BootstrapAttachInspireSolutions },
		{ "FilterApplyAllowLoad", &FilterApplyAllowLoad },
	};

	// Flat name->Map lookup over SvcPMapTable (engine-slot independent).
	bool ServicePrivateMapFindFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		unsigned int Count = sizeof(SvcPMapTable) / sizeof(SvcPMapTable[0]);
		for (unsigned int midI = 0; midI < Count; midI++) {
			Element NameEle;
			NameEle.Size = (unsigned int)strlen(SvcPMapTable[midI].Name) + 1;
			NameEle.KeySpace = (char*)SvcPMapTable[midI].Name;
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= NameEle;
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetBoolElement(BoolElement)) {
				Range.KeySpace = (char*)SvcPMapTable[midI].Ptr;
				Range.Size = sizeof(Map);
				break;
			}
		}
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		return true;
	}

	// Install the service private map set onto the engine (single shot).
	static bool InstallSvcPMapSet(Element& Engine)
	{
		using namespace KRSPollingDrivenZero_Struct;
		unsigned int Count = sizeof(SvcPMapTable) / sizeof(SvcPMapTable[0]);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = Count * 2;
		Element PMapSet;
		UIntNewElementOrderFunction(UIntElement, PMapSet);
		ReleaseElementFunction(EmptyElement, UIntElement);

		for (unsigned int midI = 0; midI < Count; midI++) {
			Element StringEle;
			NewStringFunction(EmptyElement, StringEle);
			GetStringElement(StringEle) = SvcPMapTable[midI].Name;
			StringToStreamFunction(StringEle, GetEleOrder(PMapSet, midI * 2));
			ReleaseStringFunction(EmptyElement, StringEle);
			GetEleOrder(PMapSet, midI * 2 + 1).KeySpace = (char*)SvcPMapTable[midI].Ptr;
			GetEleOrder(PMapSet, midI * 2 + 1).Size = sizeof(Map);
		}

		Element PMapSetMap, UIntE2;
		NewUIntElementFunction(EmptyElement, UIntE2);
		GetUIntElement(UIntE2) = 1;
		UIntNewElementOrderFunction(UIntE2, PMapSetMap);
		ReleaseElementFunction(EmptyElement, UIntE2);
		GetEleOrder(PMapSetMap, KRSPDZ_PMapSet_Select).KeySpace = (char*)&BootstrapScriptMapSelect;
		GetEleOrder(PMapSetMap, KRSPDZ_PMapSet_Select).Size = sizeof(Map);

		// Force-write the searcher slots. The dedicated engine builds its own
		// PMapSet during factory deploy, so the Set helper (which requires an
		// empty slot) cannot be used here; detach any stale slot first.
		ZeroElementFunction(EmptyElement, GetEleOrder(Engine, KRSPDZ_PMapSet));
		ZeroElementFunction(EmptyElement,
			GetEleOrder(GetEleOrder(Engine, KRSPDZ_Map), KRSPDZ_PMapSet_Map));
		GetEleOrder(Engine, KRSPDZ_PMapSet) &= PMapSet;
		GetEleOrder(GetEleOrder(Engine, KRSPDZ_Map), KRSPDZ_PMapSet_Map) &= PMapSetMap;
		return true;
	}

	static bool DeployLoopSolution(Element& Env, Element& Engine, Element& ACM,
		Element& SLM)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace SolutionFactory_Struct;
		using namespace Solution_Struct;
		using namespace SolutionLanguageExplainManager_Struct;

		bool Ok = false;
		try {
			Element Factory;
			NewSolutionFactoryFunction(EmptyElement, Factory);
			SetSolutionFactorySolutionInformationFunction(SLM, Factory);
			SetSolutionFactoryQuestionFlowMapFunction(
				GetEleOrder(Engine, KRSPDZ_QuestionMap), Factory);
			SolutionFactoryCopyParameterInformationFunction(EmptyElement, Factory);
			CopySolutionLanguageParameterDictionariesFunction(
				GetEleOrder(SLM, SL_MapParameter),
				GetEleOrder(Factory, SF_ParameterDictionaries));
			SolutionLanguageParameterDictionariesNormalInformationFunction(
				EmptyElement, GetEleOrder(Factory, SF_ParameterDictionaries));
			CopySolutionLanguageContextDictionariesFunction(
				GetEleOrder(SLM, SL_MPContext),
				GetEleOrder(Factory, SF_ContextDictionaries));
			FillInspireContextDictionaries(
				GetEleOrder(Factory, SF_ParameterDictionaries),
				GetEleOrder(Factory, SF_ContextDictionaries));
			SolutionFactoryNewSolutionFunction(EmptyElement, Factory);
			SetSolutionFactoryAddressManagerFunction(ACM, Factory);
			SolutionFactoryAskAddressFunction(EmptyElement, Factory);
			SolutionFactoryConstructSecoundNodeOrderFunction(EmptyElement, Factory);
			SolutionFactorySetSolutionInformationFunction(EmptyElement, Factory);
			SolutionFactoryConstructLoginOutFunction(EmptyElement, Factory);
			Element SolutionElement;
			SolutionFactoryGetSolutionFunction(Factory, SolutionElement);
			LoginKRSSolutionManagerFunction(SolutionElement,
				GetEleOrder(Engine, KRSPDZ_SolutionManager));
			Ok = true;
			ReleaseElementFunction(EmptyElement, SolutionElement);
			ReleaseSolutionFactoryFunction(EmptyElement, Factory);
		}
		catch (Element&) {
			Ok = false;
		}
		catch (...) {
			Ok = false;
		}
		return Ok;
	}

	// Domain = {Environment, out dedicated engine (optional)}; Range = UInt result.
	//   0 = failed; 1 = engine assembled and the service loop solution deployed
	//   (the host should then run RecursionMain on the returned engine).
	// Semantics: ensure the 0xFF00 bootstrap context system (context + BSDM +
	// dedicated engine + ACM), compile ServiceInspireLoop and deploy it onto the
	// dedicated engine question-flow map. Request claiming is controlled by the
	// op filter of ServiceRequestNext in the script, so ops not covered by the
	// script are left to the host dispatcher.
	// 引擎可认领 op 名单（ServiceRouteLoad 实际装入 SvcRoutes 的条目名，
	// 含 Infra 合成键——对外只见请求 op）。宿主 deny 名单同源取用，
	// 单源防双轨漂移；RouteLoad 热更新时同步刷新。
	std::string gSvcRouteOps;

	bool ServiceEnginePrepareFunction(Element& Domain, Element& Range)
	{
		using namespace EES_Base_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace BootstrapInspireContext;

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		Element& Env = GetEleOrder(Domain, 0);
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element& CoreKRSD = GetEleOrder(Env, Environment::CoreKRSDictionaries);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		fprintf(stderr, "[PREP] s1-bootstrap-dict\n"); fflush(stderr);
		// 1) Bootstrap context system (idempotent ensure).
		{
			Element LoadDomain;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, LoadDomain);
			GetEleOrder(LoadDomain, 0) |= CoreKRSD;
			GetEleOrder(LoadDomain, 1) |= EES;
			Element Count;
			NewUIntElementFunction(EmptyElement, Count);
			try {
				BootstrapLoadInspireDictionariesFunction(LoadDomain, Count);
			}
			catch (...) {
			}
			ReleaseElementFunction(EmptyElement, Count);
			ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
			ReleaseElementFunction(EmptyElement, LoadDomain);
		}

		// 2) Fetch dedicated engine / BSDM / ACM from the 0xFF00 context.
		Element Engine, BSDM, ACM;
		{
			Element CtxSI, EngineSI, BSDMSI, ACMSI;
			GetUIntElement(UIntElement) = ContextSI;
			UIntToSuperIndexFunction(UIntElement, CtxSI);
			GetUIntElement(UIntElement) = KRSPDZSI;
			UIntToSuperIndexFunction(UIntElement, EngineSI);
			GetUIntElement(UIntElement) = DictionariesManagerSI;
			UIntToSuperIndexFunction(UIntElement, BSDMSI);
			GetUIntElement(UIntElement) = AddressCreaterSI;
			UIntToSuperIndexFunction(UIntElement, ACMSI);

			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 2) |= EES;

			GetEleOrder(ParaOrder, 1) |= EngineSI;
			ReadElementEnvironmentSearcherFunction(ParaOrder, Engine);
			GetEleOrder(ParaOrder, 1) |= BSDMSI;
			ReadElementEnvironmentSearcherFunction(ParaOrder, BSDM);
			GetEleOrder(ParaOrder, 1) |= ACMSI;
			ReadElementEnvironmentSearcherFunction(ParaOrder, ACM);

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, EngineSI);
			ReleaseElementFunction(EmptyElement, BSDMSI);
			ReleaseElementFunction(EmptyElement, ACMSI);
		}

		bool Ready = KRSPollingDrivenZeroTest(Engine, KRSPollingDrivenZero);
		if (!Ready) {
			ZeroElementFunction(EmptyElement, Engine);
			ZeroElementFunction(EmptyElement, BSDM);
			ZeroElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		fprintf(stderr, "[PREP] s2-svc-items\n"); fflush(stderr);
		// 2.5) Register the service items into the 0xFF00 inspire context:
		//      key elements (pending-node MapInformation) at 164140-164144 and
		//      the per-op solution SLMs at 164150-164154. .pi leaves
		//      "{0xFF00, SI}" resolve these items at node execution time.
		//      Item protocol mirrors Q_A_Start PutInspireItem: probe Read ->
		//      missing items get Login + Sort, then Put the value.
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);
		Element ItemSI, EESPara, ParaPair, StreamValue;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, EESPara);
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntElement, ItemSI);
		GetEleOrder(EESPara, 0) |= ItemSI;   // context SI (fixed slot 0)
		GetEleOrder(EESPara, 2) |= EES;      // EES (fixed slot 2)

		auto PutSvcItem = [&](unsigned int ItemUInt, Element& Value, bool Move) {
			Element SlotSI;
			GetUIntElement(UIntElement) = ItemUInt;
			UIntToSuperIndexFunction(UIntElement, SlotSI);
			Element Probe;
			bool Exists = false;
			GetEleOrder(EESPara, 1) |= SlotSI;
			try {
				ReadElementEnvironmentSearcherFunction(EESPara, Probe);
				Exists = !NullElementSetTest(Probe, NullElementSet);
				ZeroElementFunction(EmptyElement, Probe);
			}
			catch (...) {
			}
			if (!Exists) {
				GetEleOrder(ParaPair, 0) |= ItemSI;
				GetEleOrder(ParaPair, 1) |= SlotSI;
				LoginElementEnvironmentSearcherFunction(ParaPair, EES);
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			}
			GetEleOrder(EESPara, 1) |= SlotSI;
			if (Move) {
				GetEleOrder(EESPara, 2) &= Value;
			}
			else {
				Element Keep;
				CopyElementFunction(Value, Keep);
				GetEleOrder(EESPara, 2) &= Keep;
			}
			GetEleOrder(EESPara, 0) |= ItemSI;
			PutElementEnvironmentSearcherFunction(EESPara, EES);
			GetEleOrder(EESPara, 2) |= EES;
			ReleaseElementFunction(EmptyElement, SlotSI);
		};

		// 字符串键版 Put：Login 缺失键 + 把 Value 放进键控槽（值所有权移交）。
		auto PutSvcKeyedItem = [&](const char* KeyStr, Element& Value) {
			Element KeyEl, KeyStream;
			NewStringFunction(EmptyElement, KeyEl);
			GetStringElement(KeyEl) = KeyStr;
			StringToStreamFunction(KeyEl, KeyStream);
			GetEleOrder(EESPara, 1) |= KeyStream;
			GetEleOrder(EESPara, 2) &= Value;
			GetEleOrder(EESPara, 0) |= ItemSI;
			PutElementEnvironmentSearcherFunction(EESPara, EES);
			GetEleOrder(EESPara, 2) |= EES;
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
			ReleaseElementFunction(EmptyElement, KeyEl);
			ReleaseElementFunction(EmptyElement, KeyStream);
		};

		const char* SvcKeyNames[7] = {
			"ServiceLoop", "ServicePing", "ServiceEcho",
			"ServiceDefault", "ServiceShutdown", "ServiceInspectQFlow",
			"ServiceInspectMachine" };
		for (unsigned int midK = 0; midK < 7; midK++) {
			GetStringElement(StringElement) = SvcKeyNames[midK];
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164140 + midK, StreamValue, true);
		}

		// String-keyed shared slot items ("SvcNext", "BCR", ...). The .pi marks
		// them Common: the item must exist in the inspire context before the
		// first occupy/put, and must NOT be re-logged on re-activation of the
		// self-loop solution (SubEESLogin throws ExcESMLoginDuplicate).
		auto LoginSvcStringKey = [&](const char* KeyStr) {
			Element KeyEl, KeyStream;
			NewStringFunction(EmptyElement, KeyEl);
			GetStringElement(KeyEl) = KeyStr;
			StringToStreamFunction(KeyEl, KeyStream);
			Element Probe;
			bool Exists = false;
			GetEleOrder(EESPara, 1) |= KeyStream;
			try {
				ReadElementEnvironmentSearcherFunction(EESPara, Probe);
				Exists = !NullElementSetTest(Probe, NullElementSet);
				ZeroElementFunction(EmptyElement, Probe);
			}
			catch (...) {
			}
			if (!Exists) {
				GetEleOrder(ParaPair, 0) |= ItemSI;
				GetEleOrder(ParaPair, 1) |= KeyStream;
				try {
					LoginElementEnvironmentSearcherFunction(ParaPair, EES);
					SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				}
				catch (...) {
					// duplicate login is benign: the slot already exists
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
			ReleaseElementFunction(EmptyElement, KeyEl);
			ReleaseElementFunction(EmptyElement, KeyStream);
		};

		const char* SvcSlotKeys[] = {
			"LoopSem", "SemRel", "SemOk",
			"SvcNext", "SvcFound", "SvcPackage",
			"IsPing", "IsEcho", "IsShutdown", "OrA", "OrB", "OrC", "Known", "Unknown",
			"NeedDefault", "P1S", "P2S", "P3S", "P4S", "P5S",
			"IsQFlow", "PQ1S", "IsMach", "PQ2S",
			"BCR", "Produced", "SvcOp", "SvcParams", "EESEle",
			"PayPkg", "RespOrder", "Done", "Exited",
			"SvcRoutes", "RouteKey", "BKDom", "WriteBusy", "SvcOpFilter", "GateMark" };
		for (unsigned int midK = 0; midK < sizeof(SvcSlotKeys) / sizeof(const char*); midK++) {
			LoginSvcStringKey(SvcSlotKeys[midK]);
		}

		// assist.post 二级任务键：responder 的 TaskConst 叶子按名查
		// {语境, "assist.task"}——须有名键项，否则 Occupy miss 抛异常。
		LoginSvcStringKey("assist.task");
		{
			Element TKStr, TKVal;
			NewStringFunction(EmptyElement, TKStr);
			GetStringElement(TKStr) = "assist.task";
			StringToStreamFunction(TKStr, TKVal);
			PutSvcKeyedItem("assist.task", TKVal);
			ReleaseElementFunction(EmptyElement, TKStr);
		}

		// 信号量键 LoopSem：Common 入参惯例=键名即值——空槽会让
		// SemTryAcquire 读不到 KeySpace 而提前返回 false，循环自重投
		// 中断（PostIf SemOk 恒假）。
		{
			Element LKStr, LKVal;
			NewStringFunction(EmptyElement, LKStr);
			GetStringElement(LKStr) = "LoopSem";
			StringToStreamFunction(LKStr, LKVal);
			PutSvcKeyedItem("LoopSem", LKVal);
			ReleaseElementFunction(EmptyElement, LKStr);
		}

		// AssistPost 旧档案以 ServiceField 提取请求字段——字段名常量
		// 键按"值=键名"装填（task/TaskName/TaskKey 一族）。
		{
			const char* FieldKeys[] = { "task", "TaskName", "TaskKey" };
			for (unsigned int midK = 0; midK < 3; midK++) {
				LoginSvcStringKey(FieldKeys[midK]);
				Element FKStr, FKVal;
				NewStringFunction(EmptyElement, FKStr);
				GetStringElement(FKStr) = FieldKeys[midK];
				StringToStreamFunction(FKStr, FKVal);
				PutSvcKeyedItem(FieldKeys[midK], FKVal);
				ReleaseElementFunction(EmptyElement, FKStr);
			}
		}


		fprintf(stderr, "[PREP] s3-assist-keys\n"); fflush(stderr);
		// Assist 系脚本（AssistPost/AssistEcho/AssistRegister/Unregister）
		// 的 String 参数键槽：Unlimited 语境下叶子按名 Occupy——先于部署
		// 物化，未登录即抛。与 SvcSlotKeys 重复者由 Login 容错吸收。
		{
			const char* AssistSlotKeys[] = {
				"PkgCopy", "PostedS", "CtxKey", "SiKey", "DatKey",
				"CtxEl", "SiEl", "DatEl", "CtxSI", "SiSI",
				"context", "si", "data" };
			for (unsigned int midK = 0; midK < sizeof(AssistSlotKeys) / sizeof(const char*); midK++) {
				LoginSvcStringKey(AssistSlotKeys[midK]);
			}
		}


		// 路由表装填：ServiceRouteLoad 生成 {名,SLM,标志} 序写入 SvcRoutes
		// 槽（含合成 ServiceLoop/ServiceDefault 固定键项）；WriteBusy 置初值
		// false。工坊追加路由条目后重跑 RouteLoad 即热更新。
		{
			Element RD, Routes;
			GetUIntElement(UIntElement) = 1;
			UIntNewElementOrderFunction(UIntElement, RD);
			GetEleOrder(RD, 0) |= EES;
			ZeroElementFunction(EmptyElement, Routes);
			try {
				ServiceRouteLoadFunction(RD, Routes);
			}
			catch (...) {
			}
			if (ElementOrderSetTest(Routes, ElementOrderSet) &&
				GetEleOrderSize(Routes) > 0) {
				fprintf(stderr, "service routes loaded: %u entries\n",
					(unsigned int)GetEleOrderSize(Routes));
				gSvcRouteOps.clear();
				for (unsigned int midR = 0; midR < GetEleOrderSize(Routes); midR++) {
					Element& RtE = GetEleOrder(Routes, midR);
					if (!ElementOrderSetTest(RtE, ElementOrderSet) ||
						GetEleOrderSize(RtE) < 1) continue;
					Element& RtN = GetEleOrder(RtE, 0);
					if (RtN.KeySpace == nullptr || RtN.Size == 0) continue;
					std::string RtOp(RtN.KeySpace, RtN.Size);
					while (!RtOp.empty() && RtOp.back() == '\0') RtOp.pop_back();
					if (RtOp.empty()) continue;
					if (!gSvcRouteOps.empty()) gSvcRouteOps += ',';
					gSvcRouteOps += RtOp;
				}
				PutSvcKeyedItem("SvcRoutes", Routes);
			}
			else {
				fprintf(stderr, "service routes: load failed\n");
			}
			ReleaseElementFunction(EmptyElement, RD);
			Element WBusy;
			NewBoolElementFunction(EmptyElement, WBusy);
			GetBoolElement(WBusy) = false;
			PutSvcKeyedItem("WriteBusy", WBusy);
		}

		fprintf(stderr, "[PREP] s4-route-done-plans\n"); fflush(stderr);
		// 方案 SLM 加载：优先从知识库超索引字典的 Solution Archive 读取
		// （ServiceKRSData 生成的 7 个方案对象组，档案 SI = ISIOffset+40+i），
		// 读不到时回落 .lan/.pi 文件编译。
		constexpr unsigned int SvcISIOffset = 524288;
		constexpr unsigned int SvcArchiveBase = SvcISIOffset + 40;
		Element& SvcEES = EES;
		// SLM 节点数（archive 往返完整性校验：节点为 0 视为加载失败）。
		auto PlanNodeCount = [&](Element& SLM) -> unsigned int {
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			try {
				// 引擎实际执行后图（SL_SecoundMap）——SolutionFactory 读该图。
				Element& FM = GetEleOrder(SLM, SL_SecoundMap);
				if (!ElementOrderSetTest(FM, ElementOrderSet) ||
					GetEleOrderSize(FM) <= SLNO_Parameter) {
					return 0;
				}
				Element& Prm = GetEleOrder(FM, SLNO_Parameter);
				if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
					GetEleOrderSize(Prm) <= SLNO_End) {
					return 0;
				}
				return GetUIntElement(GetEleOrder(Prm, SLNO_End));
			}
			catch (...) {
				return 0;
			}
		};

		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			// 1) 知识库档案通道（EES 语境 → 库文件夹直读），双图 16 对象结构。
			//    用独立临时 SLM，成功（后图节点完整）才转移给输出。
			{
				Element Tmp;
				NewSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
				// 直读库文件夹（内核 CoreKRSResolveKRSFile 同构）；EES 语境
				// 通道暂不用——挂载物化不完整且读后索引重排会使视图失效。
				bool Ok = false;
				{
					try {
						Ok = SolutionArchiveReadFromFolder("..\\..\\KRS\\Service_KRS\\",
							SvcISIOffset, SvcArchiveBase + PlanIndex, Tmp) &&
							PlanNodeCount(Tmp) > 0;
					}
					catch (...) {
						Ok = false;
					}
				}
				if (Ok) {
					SLM &= Tmp;	// 所有权转移（Tmp 不释放）
					return true;
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
			}

			// 2) 回落 .lan/.pi 文件编译。
			std::string LanPath = "..\\..\\KRS\\Data\\KRS_Solution\\";
			std::string PiPath = LanPath;
			LanPath += Name; LanPath += ".lan";
			PiPath += Name; PiPath += ".pi";
			bool Ok = false;
			try {
				Ok = ServiceEngine::CompileSolutionSLM(
					LanPath.c_str(), PiPath.c_str(), SLM);
			}
			catch (...) {
				Ok = false;
			}
			return Ok;
		};

		// SI-keyed constant items referenced by .pi "SuperIndex <SI>" leaves.
		{
			Element ValU, ValB;
			NewUIntElementFunction(EmptyElement, ValU);
			NewBoolElementFunction(EmptyElement, ValB);

			GetStringElement(StringElement) = "..\\..\\KRS\\Service_Exchange";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164170, StreamValue, true);
			GetUIntElement(ValU) = 1000;   PutSvcItem(164171, ValU, false);
			GetStringElement(StringElement) =
				"service.ping,service.echo,service.shutdown,"
				"service.inspect.qflow,service.inspect.machine";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164172, StreamValue, true);
			GetUIntElement(ValU) = 0;      PutSvcItem(164173, ValU, false);
			GetUIntElement(ValU) = 1;      PutSvcItem(164174, ValU, false);
			GetStringElement(StringElement) = "op";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164175, StreamValue, true);
			GetStringElement(StringElement) = "service.ping";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164176, StreamValue, true);
			GetStringElement(StringElement) = "service.echo";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164177, StreamValue, true);
			GetStringElement(StringElement) = "service.shutdown";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164178, StreamValue, true);
			GetBoolElement(ValB) = true;   PutSvcItem(164179, ValB, false);
			GetUIntElement(ValU) = 3;      PutSvcItem(164180, ValU, false);
			GetUIntElement(ValU) = 4;      PutSvcItem(164181, ValU, false);
			GetStringElement(StringElement) = "unknown_op";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164182, StreamValue, true);
			GetBoolElement(ValB) = false;  PutSvcItem(164183, ValB, false);
			GetStringElement(StringElement) = "pong";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164184, StreamValue, true);
			GetStringElement(StringElement) = "bye";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164185, StreamValue, true);
			GetStringElement(StringElement) = "params";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164186, StreamValue, true);
			GetStringElement(StringElement) = "service.inspect.qflow";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164187, StreamValue, true);
			GetStringElement(StringElement) = "service.inspect.machine";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164188, StreamValue, true);
			GetStringElement(StringElement) = "str";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164189, StreamValue, true);
			GetStringElement(StringElement) = "uint";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164190, StreamValue, true);
			GetStringElement(StringElement) = "bool";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164191, StreamValue, true);
			GetStringElement(StringElement) = "si";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164192, StreamValue, true);
			GetStringElement(StringElement) = "dbg-demo";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164193, StreamValue, true);
			GetUIntElement(ValU) = 2;      PutSvcItem(164194, ValU, false);

			ReleaseElementFunction(EmptyElement, ValU);
			ReleaseElementFunction(EmptyElement, ValB);
		}

		// Compile the keyed sub-solutions and move each SLM body into the
		// inspire context (Startup convention: direct move; CopyElement is a
		// shallow copy whose child views dangle after the source releases).
		{
			const char* SubNames[6] = {
				"ServicePing", "ServiceEcho", "ServiceDefault", "ServiceShutdown",
				"ServiceInspectQFlow", "ServiceInspectMachine" };
			for (unsigned int midK = 0; midK < 6; midK++) {
				Element SubSLM;
				bool SubOk = LoadPlanSLM(SubNames[midK], midK + 1, SubSLM);
				if (SubOk) {
					PutSvcItem(164151 + midK, SubSLM, true);
				}
				else {
					ReleaseElementFunction(EmptyElement, SubSLM);
				}
			}
		}


		fprintf(stderr, "[PREP] s5-loop-compile\n"); fflush(stderr);
		// 3) Compile the service loop solution and deploy it onto the engine.
		Element LoopSLM;
		bool Compiled = LoadPlanSLM("ServiceInspireLoop", 0, LoopSLM);


		// 3.5) Register the loop SLM and the catch-all BEPD page so the posted
		//      keys land in BCR and BuildKeyedSolution can rebuild the loop.
		bool Registered = false;
		if (Compiled) {
			try {
				Element SLMCopy;
				CopyElementFunction(LoopSLM, SLMCopy);
				PutSvcItem(164150, SLMCopy, true);

				Element LoopDictionaries;
				NewBootstrapEmptyParentDictionariesFunction(
					EmptyElement, LoopDictionaries);
				Element Entry;
				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, Entry);
				Element EntrySI;
				GetUIntElement(UIntElement) = 164160;
				UIntToSuperIndexFunction(UIntElement, EntrySI);
				GetEleOrder(Entry, 0) |= EntrySI;
				CopyElementFunction(LoopSLM, SLMCopy);
				GetEleOrder(Entry, 1) &= SLMCopy;
				LoginBootstrapEmptyParentDictionariesFunction(
					Entry, LoopDictionaries);
				ReleaseElementFunction(EmptyElement, EntrySI);
				ReleaseElementFunction(EmptyElement, Entry);

				Element PageSI, PageAddress;
				NewUIntElementFunction(EmptyElement, PageAddress);
				GetUIntElement(UIntElement) = 164161;
				UIntToSuperIndexFunction(UIntElement, PageSI);
				GetEleOrder(ParaPair, 0) |= PageSI;
				GetEleOrder(ParaPair, 1) |= BSDM;
				SelectBootstrapSolutionDictionariesManagerFunction(
					ParaPair, PageAddress);
				if (GetUIntElement(PageAddress) == UINT_MAX) {
					LoginBootstrapSolutionDictionariesManagerFunction(
						PageSI, BSDM);
					SelectBootstrapSolutionDictionariesManagerFunction(
						ParaPair, PageAddress);
				}
				if (GetUIntElement(PageAddress) != UINT_MAX) {
					GetEleOrder(ParaPair, 0) |= PageAddress;
					GetEleOrder(ParaPair, 1) &= LoopDictionaries;
					SetBootstrapSolutionDictionariesManagerDictionariesFunction(
						ParaPair, BSDM);
					Element DictMap;
					GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
					GetEleOrder(ParaPair, 1) &= DictMap;
					SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(
						ParaPair, BSDM);
					Registered = true;
				}
				else {
					ReleaseElementFunction(EmptyElement, LoopDictionaries);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
				ReleaseElementFunction(EmptyElement, PageAddress);
				ReleaseElementFunction(EmptyElement, PageSI);
			}
			catch (...) {
				Registered = false;
			}
		}

		bool Deployed = false;
		if (Compiled) {
			Deployed = DeployLoopSolution(Env, Engine, ACM, LoopSLM);
		}
		fprintf(stderr, "service engine: loop %s, items %s\n",
			Deployed ? "deployed" : "deploy-failed",
			Registered ? "registered" : "register-failed");
		InstallSvcPMapSet(Engine);

		fprintf(stderr, "[PREP] s6-deployed\n"); fflush(stderr);
		// 4) Hand the dedicated engine back to the host (Domain[1], optional).
		//    Borrow-view only: the engine body lives in the 0xFF00 context;
		//    a deep copy would detach it from the deployed QuestionMap.
		if (GetEleOrderSize(Domain) > 1) {
			GetEleOrder(Domain, 1) |= Engine;
		}

		GetUIntElement(Range) = Deployed ? 1u : 0u;

		ReleaseElementFunction(EmptyElement, StreamValue);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EESPara);
		ReleaseElementFunction(EmptyElement, ItemSI);
		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseElementFunction(EmptyElement, LoopSLM);
		ZeroElementFunction(EmptyElement, Engine);
		ZeroElementFunction(EmptyElement, BSDM);
		ZeroElementFunction(EmptyElement, ACM);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	// ===== 进程级沙盒（--sandbox daemon）：独立临时引擎装配 + 方案试跑 =====

	// 装配独立临时引擎（仿 BootstrapEnsureInspireContext 引擎段：NewKRSPDZ +
	// ThreadMap + QuestionFlowMap + UMS + RecursionFlowMap + EESMap + ACM 绑
	// 流图）。引擎本体不登录语境——由调用方持有并移交驱动线程。
	static bool SandboxAssembleEngine(Element& Env, Element& Engine, Element& ACM)
	{
		using namespace KRSPollingDrivenZero_Struct;
		try {
			NewKRSPollingDrivenZeroFunction(EmptyElement, Engine);

			Element ThreadMap;
			ConstructKRSPollingDrivenZeroThreadMapFunction(EmptyElement, ThreadMap);
			SetKRSPollingDrivenZeroThreadMapFunction(ThreadMap, Engine);

			Element QuestionFlowMap;
			NewQuestionFlowMapFunction(EmptyElement, QuestionFlowMap);
			SetKRSPollingDrivenZeroQuestionMapFunction(QuestionFlowMap, Engine);

			SetKRSPollingDrivenZeroUniversalMapSearcherFunction(
				UniversalMapSearcherElement, Engine);

			KRSPollingDrivenZeroConstructRecursionFlowMapFunction(
				EmptyElement, Engine);

			Element UIntE, ParaOrder;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = 3;
			UIntNewElementOrderFunction(UIntE, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntE);
			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Env, Environment::EES);
			ConstructKRSPollingDrivenZeroEESMapFunction(EmptyElement,
				GetEleOrder(ParaOrder, 1));
			SetKRSPollingDrivenZeroEESFunction(ParaOrder, Engine);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			ReleaseElementFunction(EmptyElement, ParaOrder);

			NewAddressCreaterManagerFunction(EmptyElement, ACM);
			SetAddressCreaterManagerMapFunction(
				GetEleOrder(Engine, KRSPDZ_QuestionMap), ACM);

			InstallSvcPMapSet(Engine);
			return true;
		}
		catch (...) {
			return false;
		}
	}

	// 段基址 → 库文件夹（档案直读通道）。
	static const char* SandboxSegFolder(unsigned int Seg)
	{
		switch (Seg) {
		case 0x10000: return "KRS_Base";
		case 0x20000: return "Bootstrap_KRS";
		case 0x70000: return "Constant_KRS";
		case 0x80000: return "Service_KRS";
		case 0x90000: return "Context_KRS";
		case 0xA0000: return "Workshop_KRS";
		case 0xB0000: return "Assist_KRS";
		case 0x250000: return "Filter_KRS";
		}
		return nullptr;
	}

	bool ServiceSandboxRunFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 4;
		UIntNewElementOrderFunction(UIntE, Range);
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);
		GetBoolElement(BoolE) = false;
		GetEleOrder(Range, 2) &= BoolE;
		ReleaseElementFunction(EmptyElement, BoolE);
		GetUIntElement(UIntE) = 0;
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 3));

		unsigned int ArchiveSI = GetEleOrderSize(Domain) > 1 &&
			GetEleOrder(Domain, 1).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain, 1)) : 0;
		std::string Name;
		if (GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).KeySpace != nullptr &&
			GetEleOrder(Domain, 2).Size > 0) {
			Name.assign(GetEleOrder(Domain, 2).KeySpace,
				GetEleOrder(Domain, 2).Size - 1);
		}
		unsigned int Rounds = GetEleOrderSize(Domain) > 3 &&
			GetEleOrder(Domain, 3).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain, 3)) != 0
			? GetUIntElement(GetEleOrder(Domain, 3)) : 40;
		unsigned int TimeoutMs = GetEleOrderSize(Domain) > 4 &&
			GetEleOrder(Domain, 4).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain, 4)) != 0
			? GetUIntElement(GetEleOrder(Domain, 4)) : 15000;

		// 1) 物化 SLM（档案 SI 或 KRS_Solution 脚本名）
		Element SLM;
		bool Loaded = false;
		if (ArchiveSI != 0) {
			const char* Folder = SandboxSegFolder(ArchiveSI & 0xFFFF0000);
			if (Folder != nullptr) {
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				try {
					Loaded = SolutionArchiveReadFromFolder(
						std::string("..\\..\\KRS\\") + Folder + "\\",
						ArchiveSI & 0xFFFF0000, ArchiveSI, SLM);
				}
				catch (...) { Loaded = false; }
				if (!Loaded) {
					ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				}
			}
		}
		else if (!Name.empty()) {
			std::string Lan = "..\\..\\KRS\\Data\\KRS_Solution\\" + Name + ".lan";
			std::string Pi = "..\\..\\KRS\\Data\\KRS_Solution\\" + Name + ".pi";
			try {
				Loaded = ServiceEngine::CompileSolutionSLM(
					Lan.c_str(), Pi.c_str(), SLM);
			}
			catch (...) { Loaded = false; }
		}
		if (!Loaded) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
			GetUIntElement(GetEleOrder(Range, 0)) = 3;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
			ReleaseElementFunction(EmptyElement, SLM);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}

		// 2) 装配 + 部署
		Element& Env = GetEleOrder(Domain, 0);
		Element Engine, ACM;
		bool Deployed = false;
		try {
			Deployed = SandboxAssembleEngine(Env, Engine, ACM) &&
				DeployLoopSolution(Env, Engine, ACM, SLM);
		}
		catch (...) { Deployed = false; }
		ReleaseElementFunction(EmptyElement, SLM);
		if (!Deployed) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
			GetUIntElement(GetEleOrder(Range, 0)) = 0;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
			ReleaseElementFunction(EmptyElement, Engine);
			ReleaseElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}

		// 3) 堆移交 + 驱动线程。Done 为驱动完成标志：宿主按 Done/超时决定
		//    引擎归宿（线程已退→宿主 ReleaseKRSPDZ；线程未退→引擎留堆移交
		//    线程自然终结后由进程回收——沙盒进程级隔离接受此限制）。
		Element* HeapEngine = new Element();
		*HeapEngine &= Engine;
		Element* HeapACM = new Element();
		*HeapACM &= ACM;
		std::atomic<bool>* Done = new std::atomic<bool>(false);
		std::thread([HeapEngine, Done]() {
			try {
				KRSPollingDrivenZeroRecursionMainFunction(
					EmptyElement, *HeapEngine);
			}
			catch (...) {}
			Done->store(true);
		}).detach();

		// 4) 按轮采集问答流图快照（inspect 自带 QFM 锁）
		std::vector<Element> Snaps;
		unsigned int Ticks = 0;
		bool Finished = false;
		unsigned int IdleRounds = 0;
		unsigned long long T0 = GetTickCount64();
		while (Ticks < Rounds && GetTickCount64() - T0 < TimeoutMs &&
			!Done->load()) {
			Sleep(200);
			Ticks++;
			Element Snap;
			try {
				Element IDom, IU;
				NewUIntElementFunction(EmptyElement, IU);
				GetUIntElement(IU) = 1;
				UIntNewElementOrderFunction(IU, IDom);
				ReleaseElementFunction(EmptyElement, IU);
				GetEleOrder(IDom, 0) |= *HeapEngine;
				ServiceInspectQFlowFunction(IDom, Snap);
				ZeroElementFunction(EmptyElement, GetEleOrder(IDom, 0));
				ReleaseElementFunction(EmptyElement, IDom);
			}
			catch (...) {
				GetUIntElement(UIntE) = 0;
				UIntNewElementOrderFunction(UIntE, Snap);
			}
			Element Pair, TickE;
			GetUIntElement(UIntE) = 2;
			UIntNewElementOrderFunction(UIntE, Pair);
			NewUIntElementFunction(EmptyElement, TickE);
			GetUIntElement(TickE) = Ticks;
			GetEleOrder(Pair, 0) &= TickE;
			GetEleOrder(Pair, 1) &= Snap;
			Snaps.push_back(Pair);

			unsigned int InFlight = 0;
			try { InFlight = QuestionFlowExecInFlight(*HeapEngine); }
			catch (...) { InFlight = 0; }
			bool Ex = false;
			if (GetEleOrderSize(*HeapEngine) > KRSPDZ_Exit) {
				Element& ExE = GetEleOrder(*HeapEngine, KRSPDZ_Exit);
				Ex = ExE.KeySpace != nullptr && ExE.Size > 0 &&
					ExE.KeySpace[0] != 0;
			}
			if (Ex) { Finished = true; break; }
			if (InFlight == 0 && Ticks >= 3) {
				if (++IdleRounds >= 3) { Finished = true; break; }
			}
			else { IdleRounds = 0; }
		}
		if (Done->load()) Finished = true;
		bool TimedOut = !Finished;

		// 5) 引擎归宿：等驱动线程最多 0.5s 退出后释放；未退则留堆。
		for (int W = 0; W < 25 && !Done->load(); W++) Sleep(20);
		if (Done->load()) {
			try {
				ReleaseKRSPollingDrivenZeroFunction(EmptyElement, *HeapEngine);
			}
			catch (...) {}
			delete HeapEngine;
			delete HeapACM;
		}
		delete Done;

		// 6) 组 Range
		Element CodeE, TicksE, ToE;
		NewUIntElementFunction(EmptyElement, CodeE);
		NewUIntElementFunction(EmptyElement, TicksE);
		NewBoolElementFunction(EmptyElement, ToE);
		GetUIntElement(CodeE) = TimedOut ? 2u : 1u;
		GetUIntElement(TicksE) = Ticks;
		GetBoolElement(ToE) = TimedOut;
		GetEleOrder(Range, 0) &= CodeE;
		GetEleOrder(Range, 1) &= TicksE;
		GetEleOrder(Range, 2) &= ToE;
		Element TraceOrder;
		GetUIntElement(UIntE) = (unsigned int)Snaps.size();
		UIntNewElementOrderFunction(UIntE, TraceOrder);
		for (unsigned int I = 0; I < Snaps.size(); I++) {
			GetEleOrder(TraceOrder, I) &= Snaps[I];
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 3));
		GetEleOrder(Range, 3) &= TraceOrder;
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}


}
