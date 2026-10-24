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

#include<Windows.h>
#include<string>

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
		{ "BootstrapPostIf", &BootstrapPostIf },
		{ "BootstrapCatchInspire", &BootstrapCatchInspire },
		{ "BootstrapBuildKeyedSolution", &BootstrapBuildKeyedSolution },
		{ "BootstrapSetEngineExit", &BootstrapSetEngineExit },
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
		fflush(stderr);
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

		{
			Element& EM = GetEleOrder(Engine, KRSPDZ_Map);
			fprintf(stderr,
				"[ENGDUMP] ees=%d map=%d eesmap=%d thrmap=%d qmap=%d slnmgr=%d pdmgr=%d exit=%d pmapset=%d pmapsmap=%d\n",
				(int)NullElementSetTest(GetEleOrder(Engine, KRSPDZ_EES), NullElementSet),
				(int)NullElementSetTest(EM, NullElementSet),
				(int)NullElementSetTest(GetEleOrder(EM, KRSPDZ_EES_Map), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(EM, KRSPDZ_Thread_Map), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(Engine, KRSPDZ_QuestionMap), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(Engine, KRSPDZ_SolutionManager), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(Engine, KRSPDZ_PDManager), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(Engine, KRSPDZ_Exit), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(Engine, KRSPDZ_PMapSet), NullElementSet),
				(int)NullElementSetTest(GetEleOrder(EM, KRSPDZ_PMapSet_Map), NullElementSet));
			fflush(stderr);
		}
		bool Ready = KRSPollingDrivenZeroTest(Engine, KRSPollingDrivenZero);
		if (!Ready) {
			ZeroElementFunction(EmptyElement, Engine);
			ZeroElementFunction(EmptyElement, BSDM);
			ZeroElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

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
				LoginElementEnvironmentSearcherFunction(ParaPair, EES);
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
			ReleaseElementFunction(EmptyElement, KeyEl);
			ReleaseElementFunction(EmptyElement, KeyStream);
		};

		const char* SvcSlotKeys[] = {
			"SvcNext", "SvcFound", "SvcPackage",
			"IsPing", "IsEcho", "IsShutdown", "OrA", "OrB", "OrC", "Known", "Unknown",
			"NeedDefault", "P1S", "P2S", "P3S", "P4S", "P5S",
			"IsQFlow", "PQ1S", "IsMach", "PQ2S",
			"BCR", "Produced", "SvcOp", "SvcParams", "EESEle",
			"PayPkg", "RespOrder", "Done", "Exited" };
		for (unsigned int midK = 0; midK < sizeof(SvcSlotKeys) / sizeof(const char*); midK++) {
			LoginSvcStringKey(SvcSlotKeys[midK]);
		}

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
					fprintf(stderr, "[PLAN] %s loaded from KRS archive nodes=%u\n",
						Name, PlanNodeCount(Tmp));
					fflush(stderr);
					SLM &= Tmp;	// 所有权转移（Tmp 不释放）
					return true;
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
			}

			// 2) 回落 .lan/.pi 文件编译。
			fprintf(stderr, "[PLAN] %s archive miss; compile from files\n", Name);
			fflush(stderr);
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
			fprintf(stderr, "[PLAN] %s file-compiled nodes=%u ok=%d\n",
				Name, PlanNodeCount(SLM), (int)Ok);
			fflush(stderr);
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


		// 3) Compile the service loop solution and deploy it onto the engine.
		Element LoopSLM;
		bool Compiled = LoadPlanSLM("ServiceInspireLoop", 0, LoopSLM);

		fflush(stderr);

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
		fflush(stderr);
		InstallSvcPMapSet(Engine);
		fprintf(stderr, "[PDM-ref] Catch=%p Build=%p PostIf=%p Req=%p\n",
			(void*)&BootstrapCatchInspire, (void*)&BootstrapBuildKeyedSolution,
			(void*)&BootstrapPostIf, (void*)&ServiceRequestNext);
		fflush(stderr);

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

}
