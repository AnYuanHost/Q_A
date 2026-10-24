#include"Startup.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Solution/h.cpp/All_Solution.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Language/h.cpp/All_Language.h"

#include"Fast_CMD/h.cpp/Initialize_CMD.h"
#include"Fast_CMD/h.cpp/Main_CMD.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
#include"Fast_CMD/h.cpp/Intentionality_CMD.h"
#include"Fast_CMD/h.cpp/Solution_CMD.h"

#include"Bootstrap_Base/h.cpp/SolutionBootstrap.h"
#include"Bootstrap_Base/h.cpp/BootstrapIntentionalitySuperIndex.h"

#include<iostream>
#include<cstdlib>
#include<crtdbg.h>

namespace Q_A_Start {

	using namespace Q_A;

	namespace {

		// EES 语境读取 + 意向性对象校验：对象未注册或非意向性对象返回 false。
		bool StartupReadIntentionalityObject(Element& ParaOrder, Element& ContextSI,
			Element& ObjectSI, Element& EES, Element& Object)
		{
			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= ObjectSI;
			GetEleOrder(ParaOrder, 2) |= EES;
			ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
			return IntentionalityObjectSetTest(Object, IntentionalityObjectSet);
		}

		// 意向性对象槽质料读取：槽不存在（Select=UINT_MAX）返回 false，
		// 避免对缺槽对象越界 Read（原交互实现无此校验，选错对象即崩）。
		bool StartupReadSlotMaterial(Element& ParaOrder, Element& UIntElement,
			Element& Quality, Element& Object, Element& Material)
		{
			GetEleOrder(ParaOrder, 0) |= Quality;
			GetEleOrder(ParaOrder, 1) |= Object;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				return false;
			}
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Object;
			ReadIntentionalityObjectFunction(ParaOrder, Material);
			return true;
		}
	}

	bool KRSStartLoadSolutionFunction(Element& Domain, Element& SolutionSuperIndex, Element& ExplainManager)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		Element SuperIndexElement;
		Element SolutionIntentionality;
		Element SolutionInformationSuperIndex;
		Element SolutionInformationElement;
		Element IntentionalitySuperIndex;
		Element IntentionalityElement;
		Element IntentionalityElement1;
		Element StreamElement;

		// 视图清零 + 拥有元素释放（对空元素幂等，成功/失败/异常路径统一走此处，
		// 防止异常路径下视图元素析构误删共享存储）。
		auto Cleanup = [&]() {
			ZeroElementFunction(EmptyElement, StreamElement);
			ZeroElementFunction(EmptyElement, IntentionalityElement1);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, SolutionInformationElement);
			ZeroElementFunction(EmptyElement, SolutionInformationSuperIndex);
			ZeroElementFunction(EmptyElement, SolutionIntentionality);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			ReleaseElementFunction(EmptyElement, CannedDataSuperIndex);
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
		};

		unsigned int MISuperIndex[4] = {
			IntentionalitySuperIndex::QAFMSMI,
			IntentionalitySuperIndex::QAFMSNSI,
			IntentionalitySuperIndex::QAFMSILI,
			IntentionalitySuperIndex::QAFMSDI
		};

		Map* MIMap[4] = {
			&DataConstructSolutionLanguageNodeOrderMapInformation,
			&DataConstructSolutionLanguageNodeOrderState,
			&DataConstructSolutionLanguageNodeOrderInsideLink,
			&DataConstructSolutionLanguageNodeOrderDomainParameter
		};

		unsigned int MISuperIndex1[4] = {
			IntentionalitySuperIndex::SRPI,
			IntentionalitySuperIndex::SLIPI,
			IntentionalitySuperIndex::SLOPI,
			IntentionalitySuperIndex::SRCI
		};

		unsigned int MIIndex[4] = {
			SL_MapParameter,
			SL_LoginInformation,
			SL_LogoutInformation,
			SL_MPContext
		};

		Map* MIMap1[4] = {
			&DataConstructSolutionLanguageParameterDictionaries,
			&DataConstructLoginOutInformationDictionaries,
			&DataConstructLoginOutInformationDictionaries,
			&DataConstructSolutionLanguageContextDictionaries
		};

		unsigned int MapSuperIndex[2] = {
			IntentionalitySuperIndex::SBRQAFM,
			IntentionalitySuperIndex::SARQAFM
		};

		unsigned int MapIndex[2] = {
			SL_FirstMap,
			SL_SecoundMap
		};

		Element& CoreContext = GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		Element& EES = GetEleOrder(Domain, Environment::EES);

		bool Loaded = false;
		bool Failed = false;

		try {
			// 存在性校验：超索引已在管理器内分配（未分配=true 则失败）。
			GetEleOrder(ParaOrder, 0) |= SolutionSuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement) == true) {
				std::cout << "Startup Solution Intentionality Not Found.\n";
				Cleanup();
				return false;
			}

			do {
				// 解决方案档案对象 → SolutionInformationManager 槽 → 信息对象。
				if (!StartupReadIntentionalityObject(ParaOrder, CoreContext,
					SolutionSuperIndex, EES, SolutionIntentionality)) {
					Failed = true; break;
				}
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
					IntentionalitySuperIndex::SolutionInformationManager;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
				if (!StartupReadSlotMaterial(ParaOrder, UIntElement, SuperIndexElement,
					SolutionIntentionality, SolutionInformationSuperIndex)) {
					Failed = true; break;
				}
				ZeroElementFunction(EmptyElement, SolutionIntentionality);
				if (!StartupReadIntentionalityObject(ParaOrder, CoreContext,
					SolutionInformationSuperIndex, EES, SolutionInformationElement)) {
					Failed = true; break;
				}
				ZeroElementFunction(EmptyElement, SolutionInformationSuperIndex);

				// SBRQAFM/SARQAFM 两张图的 QAFMS* 四件套物化。
				for (unsigned int midM = 0; midM < 2 && !Failed; midM++) {
					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + MapSuperIndex[midM];
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
					if (!StartupReadSlotMaterial(ParaOrder, UIntElement, SuperIndexElement,
						SolutionInformationElement, IntentionalitySuperIndex)) {
						Failed = true; break;
					}
					if (!StartupReadIntentionalityObject(ParaOrder, CoreContext,
						IntentionalitySuperIndex, EES, IntentionalityElement)) {
						Failed = true; break;
					}
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

					for (unsigned int midI = 0; midI < 4; midI++) {
						ReleaseElementFunction(EmptyElement, SuperIndexElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + MISuperIndex[midI];
						UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
						if (!StartupReadSlotMaterial(ParaOrder, UIntElement, SuperIndexElement,
							IntentionalityElement, IntentionalitySuperIndex)) {
							Failed = true; break;
						}
						if (!StartupReadIntentionalityObject(ParaOrder, CoreContext,
							IntentionalitySuperIndex, EES, IntentionalityElement1)) {
							Failed = true; break;
						}
						ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
						if (!StartupReadSlotMaterial(ParaOrder, UIntElement, CannedDataSuperIndex,
							IntentionalityElement1, StreamElement)) {
							Failed = true; break;
						}
						MIMap[midI]->MapActive(StreamElement,
							GetEleOrder(ExplainManager, MapIndex[midM]));
						ZeroElementFunction(EmptyElement, StreamElement);
						ZeroElementFunction(EmptyElement, IntentionalityElement1);
					}
					ZeroElementFunction(EmptyElement, IntentionalityElement);
				}
				if (Failed) {
					break;
				}

				// SRPI/SLIPI/SLOPI/SRCI 参数字典物化。
				for (unsigned int midI = 0; midI < 4; midI++) {
					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + MISuperIndex1[midI];
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
					if (!StartupReadSlotMaterial(ParaOrder, UIntElement, SuperIndexElement,
						SolutionInformationElement, IntentionalitySuperIndex)) {
						Failed = true; break;
					}
					if (!StartupReadIntentionalityObject(ParaOrder, CoreContext,
						IntentionalitySuperIndex, EES, IntentionalityElement1)) {
						Failed = true; break;
					}
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					if (!StartupReadSlotMaterial(ParaOrder, UIntElement, CannedDataSuperIndex,
						IntentionalityElement1, StreamElement)) {
						Failed = true; break;
					}
					MIMap1[midI]->MapActive(StreamElement,
						GetEleOrder(ExplainManager, MIIndex[midI]));
					ZeroElementFunction(EmptyElement, StreamElement);
					ZeroElementFunction(EmptyElement, IntentionalityElement1);
				}

				if (!Failed) {
					Loaded = true;
				}
			} while (0);
		}
		catch (...) {
			Cleanup();
			throw;
		}

		Cleanup();

		if (Failed) {
			std::cout << "Startup Solution Archive Incomplete.\n";
		}
		return Loaded;
	}

	bool KRSStartExecuteSolutionFunction(Element& Domain, Element& ExplainManager)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace SolutionFactory_Struct;

		Element SolutionFactory;
		NewSolutionFactoryFunction(EmptyElement, SolutionFactory);

		Element SolutionElement;

		SetSolutionFactorySolutionInformationFunction(ExplainManager, SolutionFactory);

		SetSolutionFactoryQuestionFlowMapFunction(
			GetEleOrder(GetEleOrder(Domain, Environment::KRSPDZ), KRSPDZ_QuestionMap), SolutionFactory);

		SolutionFactoryCopyParameterInformationFunction(EmptyElement, SolutionFactory);

		FirstContextConstructCMDMainFunction(Domain, GetEleOrder(SolutionFactory, SF_ContextDictionaries));

		SolutionFactoryNewSolutionFunction(EmptyElement, SolutionFactory);

		SetSolutionFactoryAddressManagerFunction(GetEleOrder(Domain, Environment::AddressCreater), SolutionFactory);

		SolutionFactoryAskAddressFunction(EmptyElement, SolutionFactory);

		SolutionLanguageParameterDictionariesNormalInformationFunction(
			EmptyElement, GetEleOrder(SolutionFactory, SF_ParameterDictionaries));

		SolutionFactoryConstructSecoundNodeOrderFunction(EmptyElement, SolutionFactory);

		SolutionFactorySetSolutionInformationFunction(EmptyElement, SolutionFactory);

		SolutionFactoryConstructLoginOutFunction(EmptyElement, SolutionFactory);

		SolutionFactoryGetSolutionFunction(SolutionFactory, SolutionElement);

		LoginKRSSolutionManagerFunction(SolutionElement,
			GetEleOrder(GetEleOrder(Domain, Environment::KRSPDZ), KRSPDZ_SolutionManager));

		KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, GetEleOrder(Domain, Environment::KRSPDZ));

		ReleaseSolutionFactoryFunction(EmptyElement, SolutionFactory);

		return true;
	}

	int StandardStartup(int argc, char** argv)
	{
		Element Environment;

		setvbuf(stderr, NULL, _IONBF, 0);
		std::cout << "Q_A Kernel Standard Startup.\n";
		_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
		_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
		_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF | _CRTDBG_CHECK_CRT_DF);

		try {
			// 1. 静态设施（ESM库序/名称序/递归超索引/检索器）。
			InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);

			// 2. Environment 元素序 + EES + KRSPDZ 装配。
			MainInitializeFunction(EmptyElement, Environment);

			// 3. 内核 KRS 恢复：意向性字典 + 超索引管理器。
			InitiatorProcedureMainFunction(Environment, EmptyElement);

			// 4. 引用码读取资源 → 固化到环境槽位。
			ConstructEnvironmentMainFunction(EmptyElement, Environment);
		}
		catch (...) {
			std::cout << "Kernel Initialization Failed.\n";
			return 1;
		}

		int ExitCode = 0;
		Element ParaOrder;
		Element SolutionSuperIndex;
		Element ExplainManager;

		try {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			// 5. 装载内核字典登记的各知识库：依赖序 DFS 挂载
			//    （LoadCoreKRSDictionariesCMD 内部按 DependOrder 先挂载依赖项）。
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDictionaries;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

			// 字典/管理元素本体在系统语境（Initiator 注册、MainRecycle 释放），
			// 环境槽固化共享视图——装载/落盘直接写系统语境本体。
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Environment, Environment::CoreKRSDictionaries);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Environment, Environment::CoreKRSManager);

			try {
				LoadCoreKRSDictionariesCMDFunction(Environment, ParaOrder);
			}
			catch (Element&) {
				std::cout << "Core KRS Dictionaries Load Failed.\n";
			}

			// 装载报告：登记项总数与已挂载语境数（语境槽非空 = 已挂载，
			// 内核自身语境也计入；链不可解析的登记项语境为空）。
			{
				using namespace CoreKRSDictionaries_Struct;
				Element& Dictionaries = GetEleOrder(ParaOrder, 1);
				if (!NullElementSetTest(Dictionaries, NullElementSet)) {
					unsigned int EntryEnd = GetUIntElement(GetEleOrder(
						GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
					unsigned int PageSize = GetUIntElement(GetEleOrder(
						GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));
					unsigned int Mounted = 0;
					for (unsigned int midI = 0; midI < EntryEnd; midI++) {
						if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
								Dictionaries, CoreKRSD_Order), midI / PageSize),
							(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context),
							NullElementSet)) {
							Mounted++;
						}
					}
					std::cout << "Core KRS Dictionaries: " << EntryEnd
						<< " Entries, " << Mounted << " Contexts Mounted.\n";
				}
			}

			// 5.5 自举构建字典管理装载：确保固定语境（BootstrapInspireContext::
			//     ContextSI）与 Inspire BSDM 注册存在，并装载各 KRS 挂接的
			//     特殊解决方案字典。经名称分派调插件 Map——桥接未就位时跳过。
			{
				Element InspireCount;
				NewUIntElementFunction(EmptyElement, InspireCount);
				try {
					BootstrapInspireDictionariesDispatchFunction(Environment, InspireCount);
				}
				catch (Element&) {
				}
				if (GetUIntElement(InspireCount) != 0) {
					std::cout << "Bootstrap Inspire Dictionaries: "
						<< GetUIntElement(InspireCount) << " Loaded.\n";
				}
				ReleaseElementFunction(EmptyElement, InspireCount);
			}

			// 5.6 自举构建初始化脚本执行：
			//     编译 KRS/Data/KRS_Solution/BootstrapInspire{Loop,Initialize}
			//     {.lan,.pi} → 解释管理器；循环体经 BEPD 页登记进 Inspire
			//     BSDM；初始化脚本部署进主引擎后启动主引擎递归主循环，
			//     脚本内部再驱动 Inspire 语境专用引擎执行主循环至 PDZ_End。
			{
				Element& EES = GetEleOrder(Environment, Environment::EES);

				Element UIntElement2;
				NewUIntElementFunction(EmptyElement, UIntElement2);
				Element ParaPair;
				NewOrderedPairFunction(EmptyElement, ParaPair);
				Element StringElement;
				NewStringFunction(EmptyElement, StringElement);

				Element ContextSI;
				Element ItemSI;
				Element EESPara;
				GetUIntElement(UIntElement2) = 3;
				UIntNewElementOrderFunction(UIntElement2, EESPara);

				Element LoopSLM;
				Element InitSLM;
				Element FstreamElement;
				Element Address;
				Element BSDM;
				Element InspireEngine;
				Element InspireACM;
				Element LoopDictionaries;
				Element LoadDomain;

				// SLM node count of the post graph (archive round-trip check).
				auto PlanNodeCount = [](Element& SLM) -> unsigned int {
					using namespace SolutionLanguageExplainManager_Struct;
					using namespace SolutionLanguageNodeOrder_Struct;
					try {
						// Engine executes the post map (SL_SecoundMap).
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

				// Bootstrap plan SLM loader: prefer Bootstrap_KRS Solution Archive
				// (dual-map 16-object groups, archive SI = 0x20000+40+i), fall back to
				// .lan/.pi file compilation. ArchiveSI=0 means file-only.
				auto LoadBootstrapSLM = [&](const char* Name, unsigned int ArchiveSI,
					Element& SLM) -> bool {
					if (ArchiveSI != 0) {
						// Segment-derived library: 0x20000 -> Bootstrap_KRS,
						// 0x90000 -> Context_KRS (same 16-object archive layout).
						unsigned int Seg = ArchiveSI & 0xFFFF0000;
						const char* LibFolder = (Seg == 0x90000)
							? "..\\..\\KRS\\Context_KRS\\"
							: "..\\..\\KRS\\Bootstrap_KRS\\";
						Element Tmp;
						NewSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
						bool Ok = false;
						try {
							Ok = SolutionArchiveReadFromFolder(
								LibFolder, Seg,
								ArchiveSI, Tmp) && PlanNodeCount(Tmp) > 0;
						}
						catch (...) {
							Ok = false;
						}
						if (Ok) {
							std::cout << "  " << Name << " loaded from KRS archive nodes="
								<< PlanNodeCount(Tmp) << "\n";
							SLM &= Tmp;
							return true;
						}
						ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
					}
					// Fallback: compile from .lan/.pi files.
					try {
						std::string Base = "..\\..\\KRS\\Data\\KRS_Solution\\";
						std::string LanPath = Base + Name + ".lan";
						std::string PiPath = Base + Name + ".pi";
						GetStringElement(StringElement) = LanPath.c_str();
						StringToStreamFunction(StringElement, Address);
						NewFstreamFunction(EmptyElement, FstreamElement);
						OpenFstreamFunction(Address, FstreamElement);
						NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
						FstreamConstructSolutionLanguageExplainManagerMapFunction(
							FstreamElement, SLM);
						CloseFstreamFunction(EmptyElement, FstreamElement);
						ReleaseFstreamFunction(EmptyElement, FstreamElement);
						ReleaseElementFunction(EmptyElement, Address);

						GetStringElement(StringElement) = PiPath.c_str();
						StringToStreamFunction(StringElement, Address);
						NewFstreamFunction(EmptyElement, FstreamElement);
						OpenFstreamFunction(Address, FstreamElement);
						FstreamConstructSolutionParameterInformationFunction(
							FstreamElement, SLM);
						CloseFstreamFunction(EmptyElement, FstreamElement);
						ReleaseFstreamFunction(EmptyElement, FstreamElement);
						ReleaseElementFunction(EmptyElement, Address);

						SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(
							EmptyElement, SLM);
						return true;
					}
					catch (...) {
						return false;
					}
				};

				bool ScriptExecuted = false;
				unsigned int PendingLeft = UINT_MAX;

				// 统一清理：视图 Zero + 拥有元素 Release（全幂等）。
				auto ScriptCleanup = [&]() {
					// 私有检索集槽是全局序的视图（|= 借用指针）——引擎释放前
					// 清零视图槽，否则引擎 delete[] 借用块、全局析构二次释放。
					using namespace KRSPollingDrivenZero_Struct;
					if (!NullElementSetTest(InspireEngine, NullElementSet)) {
						ZeroElementFunction(EmptyElement,
							GetEleOrder(InspireEngine, KRSPDZ_PMapSet));
					}
					ZeroElementFunction(EmptyElement, GetEleOrder(
						GetEleOrder(Environment, Environment::KRSPDZ),
						KRSPDZ_PMapSet));

					ZeroElementFunction(EmptyElement, InspireACM);
					ZeroElementFunction(EmptyElement, InspireEngine);
					ZeroElementFunction(EmptyElement, BSDM);
					ReleaseElementFunction(EmptyElement, LoopDictionaries);
					ReleaseElementFunction(EmptyElement, LoadDomain);
					ReleaseElementFunction(EmptyElement, Address);
					ReleaseElementFunction(EmptyElement, FstreamElement);
					if (!NullElementSetTest(InitSLM, NullElementSet)) {
						ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, InitSLM);
					}
					if (!NullElementSetTest(LoopSLM, NullElementSet)) {
						ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, LoopSLM);
					}
					ReleaseElementFunction(EmptyElement, EESPara);
					ReleaseElementFunction(EmptyElement, ItemSI);
					ReleaseElementFunction(EmptyElement, ContextSI);
					ReleaseElementFunction(EmptyElement, StringElement);
					ReleaseElementFunction(EmptyElement, ParaPair);
					ReleaseElementFunction(EmptyElement, UIntElement2);
				};

				try {
					// a) 循环键信息 + 确保 Inspire 语境三件套（BSDM/引擎/ACM，
					//    幂等）并按各 KRS 挂接装载解法字典。
					InitializeBootstrapInspireMapInformationFunction(
						EmptyElement, EmptyElement);

					GetUIntElement(UIntElement2) = 2;
					UIntNewElementOrderFunction(UIntElement2, LoadDomain);
					GetEleOrder(LoadDomain, 0) |= GetEleOrder(
						Environment, Environment::CoreKRSDictionaries);
					GetEleOrder(LoadDomain, 1) |= EES;
					{
						Element InspireLoadCount;
						NewUIntElementFunction(EmptyElement, InspireLoadCount);
						BootstrapLoadInspireDictionariesFunction(
							LoadDomain, InspireLoadCount);
						ReleaseElementFunction(EmptyElement, InspireLoadCount);
					}
					ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
					ReleaseElementFunction(EmptyElement, LoadDomain);

					// b) Inspire 语境检索信息 {SI(0xFF00), 项SI, EES}：
					//    读 BSDM/专用引擎/地址生成器（视图）。
					GetUIntElement(UIntElement2) = BootstrapInspireContext::ContextSI;
					UIntToSuperIndexFunction(UIntElement2, ContextSI);
					GetEleOrder(EESPara, 0) |= ContextSI;
					GetEleOrder(EESPara, 2) |= EES;

					GetUIntElement(UIntElement2) = BootstrapInspireContext::DictionariesManagerSI;
					UIntToSuperIndexFunction(UIntElement2, ItemSI);
					GetEleOrder(EESPara, 1) |= ItemSI;
					ReadElementEnvironmentSearcherFunction(EESPara, BSDM);
					ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));

					GetUIntElement(UIntElement2) = BootstrapInspireContext::KRSPDZSI;
					UIntToSuperIndexFunction(UIntElement2, ItemSI);
					GetEleOrder(EESPara, 1) |= ItemSI;
					ReadElementEnvironmentSearcherFunction(EESPara, InspireEngine);
					ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));

					GetUIntElement(UIntElement2) = BootstrapInspireContext::AddressCreaterSI;
					UIntToSuperIndexFunction(UIntElement2, ItemSI);
					GetEleOrder(EESPara, 1) |= ItemSI;
					ReadElementEnvironmentSearcherFunction(EESPara, InspireACM);
					ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));

					if (NullElementSetTest(BSDM, NullElementSet) ||
						NullElementSetTest(InspireEngine, NullElementSet) ||
						NullElementSetTest(InspireACM, NullElementSet)) {
						std::cout << "Bootstrap Inspire Context Incomplete.\n";
						throw Element();
					}

					// c) 脚本名 → Map 私有检索集（绕开 ESMLib 编译期名称序，
					//    两台引擎都装）。
					BootstrapInstallScriptMapSetFunction(EmptyElement, InspireEngine);
					BootstrapInstallScriptMapSetFunction(EmptyElement,
						GetEleOrder(Environment, Environment::KRSPDZ));

					// d) Inspire 语境参数项注册（脚本叶子 {语境,键} 的预置值）。
					//    值以视图注册（内核先例：EES 本体亦以 |= 视图入系统
					//    语境，Initialize_CMD Quote_ElementEnvironmentSearcher）。
					// Move=true 移交拥有值（&= 槽位接管）；false 视图注册
					// （环境对象/共享设施——内核先例：EES 以 |= 视图入系统语境）。
					// 项协议（Ensure 范式）：Read 探测 → 缺项则 Login 占位 +
					// Sort（SIS 表排序使 Select 二分生效）→ Put 写值。
					auto PutInspireItem = [&](unsigned int ItemUInt,
						Element& Value, bool Move) {
						GetUIntElement(UIntElement2) = ItemUInt;
						UIntToSuperIndexFunction(UIntElement2, ItemSI);

						GetEleOrder(EESPara, 0) |= ContextSI;
						GetEleOrder(EESPara, 1) |= ItemSI;
						GetEleOrder(EESPara, 2) |= EES;
						Element Probe;
						bool ItemExists = false;
						try {
							ReadElementEnvironmentSearcherFunction(EESPara, Probe);
							ItemExists = !NullElementSetTest(Probe, NullElementSet);
							ZeroElementFunction(EmptyElement, Probe);
						}
						catch (Element&) {
						}
						if (!ItemExists) {
							GetEleOrder(ParaPair, 0) |= ContextSI;
							GetEleOrder(ParaPair, 1) |= ItemSI;
							LoginElementEnvironmentSearcherFunction(ParaPair, EES);
							SortElementEnvironmentSearcherFunction(EmptyElement, EES);
							ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
							ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
						}

						GetEleOrder(EESPara, 0) |= ContextSI;
						GetEleOrder(EESPara, 1) |= ItemSI;
						if (Move) {
							GetEleOrder(EESPara, 2) &= Value;
						}
						else {
							GetEleOrder(EESPara, 2) |= Value;
						}
						PutElementEnvironmentSearcherFunction(EESPara, EES);
						ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
						ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 2));
					};

					{
						Element StreamValue;
						PutInspireItem(4, EES, false);        // EES → 项4
						PutInspireItem(5, GetEleOrder(Environment,
							Environment::CoreKRSDictionaries), false);
						                                      // CoreKRSD → 项5
						{
							// 主循环键：SI 项须持独立缓冲——该全局
							// 元素在进程退出时析构，若项内只存
							// 视图，收尾释放项会提前 delete 其
							// KeySpace 造成静态析构二次释放。
							Element LoopKeyCopy;
							CopyElementFunction(BootstrapInspireMapInformation,
								LoopKeyCopy);
							PutInspireItem(164099, LoopKeyCopy, true);
						}                                     // 主循环键 → 项0x28103
						GetStringElement(StringElement) = "HeuristicA";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164100, StreamValue, true);
						                                      // 启发键A → 项0x28104
						GetStringElement(StringElement) = "HeuristicB";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164101, StreamValue, true);
						                                      // 启发键B → 项0x28105

						// 流水线任务键（挂起节点 MapInformation）与常量槽项。
						GetStringElement(StringElement) = "BootstrapContextConstruct";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164102, StreamValue, true);
						                                      // ContextConstruct key -> item 0x28106

						GetStringElement(StringElement) = "BootstrapConstructTask";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164103, StreamValue, true);
						                                      // ConstructTask 键 → 项0x28107
						GetStringElement(StringElement) = "BootstrapConstructBuild";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164104, StreamValue, true);
						                                      // ConstructBuild 键 → 项0x28108

						// Default context item for ContextConstructAssign (AssignUnset fallback)
						{
							Element DefSI;
							GetUIntElement(UIntElement2) = BootstrapInspireContext::ContextSI;
							UIntToSuperIndexFunction(UIntElement2, DefSI);
							PutInspireItem(164108, DefSI, true);
						}

						Element ConstUInt;
						NewUIntElementFunction(EmptyElement, ConstUInt);
						Element ConstCopy;
						GetUIntElement(ConstUInt) = 0;
						CopyElementFunction(ConstUInt, ConstCopy);
						PutInspireItem(164114, ConstCopy, true);    // UInt 0
						GetUIntElement(ConstUInt) = 1;
						CopyElementFunction(ConstUInt, ConstCopy);
						PutInspireItem(164115, ConstCopy, true);    // UInt 1（RemoveNode 槽）
						GetUIntElement(ConstUInt) = 7;
						CopyElementFunction(ConstUInt, ConstCopy);
						PutInspireItem(164116, ConstCopy, true);    // UInt 7（SolutionManager 槽）
						ReleaseElementFunction(EmptyElement, ConstUInt);

						// 逐层退出（第一层·工作收尾）键项与收尾状态标志。
						// 键流为挂起节点 MapInformation 的判别键；标志为
						// Bool(false)——WindDown 状态机就地推进（APosted/
						// ADone/BPosted/BDone），崩溃重启不重投。
						GetStringElement(StringElement) = "BootstrapInspireCleanupA";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164125, StreamValue, true);
						GetStringElement(StringElement) = "BootstrapInspireLogoutA";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164126, StreamValue, true);
						GetStringElement(StringElement) = "BootstrapInspireCleanupB";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164127, StreamValue, true);
						GetStringElement(StringElement) = "BootstrapInspireLogoutB";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164128, StreamValue, true);
						GetStringElement(StringElement) = "BootstrapInspireWindDown";
						StringToStreamFunction(StringElement, StreamValue);
						PutInspireItem(164130, StreamValue, true);
						                                      // WindDown 自检键 → 项0x28122

						// 跳过键序（分派选单 + Build 再入共用）——覆盖全部
						// 基础设施键：分派/构建/收尾A/注销A/收尾B/注销B。
						{
							Element SkipOrder;
							GetUIntElement(UIntElement2) = 7;
							UIntNewElementOrderFunction(UIntElement2, SkipOrder);
							const char* SkipNames[7] = {
								"BootstrapConstructTask", "BootstrapConstructBuild",
								"BootstrapContextConstruct",
								"BootstrapInspireCleanupA", "BootstrapInspireLogoutA",
								"BootstrapInspireCleanupB", "BootstrapInspireLogoutB" };
							for (unsigned int midK = 0; midK < 7; midK++) {
								GetStringElement(StringElement) = SkipNames[midK];
								StringToStreamFunction(StringElement, StreamValue);
								GetEleOrder(SkipOrder, midK) &= StreamValue;
							}
							PutInspireItem(164129, SkipOrder, true);
						}

						// 收尾状态标志项（Bool，初值假）。
						Element FlagBool;
						NewBoolElementFunction(EmptyElement, FlagBool);
						for (unsigned int midK = 0; midK < 4; midK++) {
							Element FlagCopy;
							CopyElementFunction(FlagBool, FlagCopy);
							PutInspireItem(164117 + midK, FlagCopy, true);
						}
						// 解法实例串行信号量（Bool，初值假）：
						// 分派(164131)/构建(164132)共享工作槽解法
						// 同时只允许一个在飞。
						for (unsigned int midK = 0; midK < 2; midK++) {
							Element FlagCopy;
							CopyElementFunction(FlagBool, FlagCopy);
							PutInspireItem(164131 + midK, FlagCopy, true);
						}
						ReleaseElementFunction(EmptyElement, FlagBool);
					}

					// e) 加载主循环解法 → LoopSLM（优先 Bootstrap_KRS 档案，回落文件编译）；注册项 0x28102 + BEPD 页登记。
					{
						LoadBootstrapSLM("BootstrapInspireLoop",
							BootstrapIntentionalitySuperIndex::ISIOffset + 40, LoopSLM);
					}

					{
						Element Copy;
						CopyElementFunction(LoopSLM, Copy);
						PutInspireItem(164098, Copy, true); // 循环SLM → 项0x28102

						// 循环体字典 = 循环体自身（单文件自替换）：BEPD 条目
						// {解法SI(0x28111), AllowLoad=true, 解法信息=LoopSLM副本}。
						Element Entry;
						GetUIntElement(UIntElement2) = 2;
						UIntNewElementOrderFunction(UIntElement2, Entry);
						GetUIntElement(UIntElement2) = 164113;
						UIntToSuperIndexFunction(UIntElement2, ItemSI);
						GetEleOrder(Entry, 0) |= ItemSI;
						CopyElementFunction(LoopSLM, Copy);
						GetEleOrder(Entry, 1) &= Copy;

						NewBootstrapEmptyParentDictionariesFunction(
							EmptyElement, LoopDictionaries);
						LoginBootstrapEmptyParentDictionariesFunction(
							Entry, LoopDictionaries);
						ZeroElementFunction(EmptyElement, GetEleOrder(Entry, 0));
						ReleaseElementFunction(EmptyElement, Entry);

						// BSDM 页键 = 0x28110。
						GetUIntElement(UIntElement2) = 164112;
						UIntToSuperIndexFunction(UIntElement2, ItemSI);
						LoginBootstrapSolutionDictionariesManagerFunction(
							ItemSI, BSDM);
						NewUIntElementFunction(EmptyElement, Address);
						GetEleOrder(ParaPair, 0) |= ItemSI;
						GetEleOrder(ParaPair, 1) |= BSDM;
						SelectBootstrapSolutionDictionariesManagerFunction(
							ParaPair, Address);
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

						GetEleOrder(ParaPair, 0) |= Address;
						GetEleOrder(ParaPair, 1) &= LoopDictionaries;
						SetBootstrapSolutionDictionariesManagerDictionariesFunction(
							ParaPair, BSDM);

						Element DictMap;
						GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
						GetEleOrder(ParaPair, 1) &= DictMap;
						SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(
							ParaPair, BSDM);
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
						ReleaseElementFunction(EmptyElement, Address);
					}

					// e2) 编译流水线两解法（分派/构造）→ 语境项 0x2810A/0x2810B。
					// 二者经 BuildKeyedSolution 按"节点键→SI"部署，不经 BSDM 匹配。
					{
						const char* PlanNames[7] = {
							"ContextConstructAssign", "BootstrapInspireDispatch",
							"BootstrapInspireBuild", "BootstrapInspireCleanupA",
							"BootstrapInspireLogoutA", "BootstrapInspireCleanupB",
							"BootstrapInspireLogoutB" };
						// Archive slots: bootstrap plans -> 0x20000+42..47;
						// ContextConstructAssign -> Context_KRS 0x90000+40 = 589864.
						unsigned int ArchiveSIs[7] = {
							589864, 131114, 131115, 131116, 131117, 131118, 131119 };
						unsigned int ItemUInts[7] = {
							164105, 164106, 164107, 164121, 164122, 164123, 164124 };

						for (unsigned int midI = 0; midI < 7; midI++) {
							Element PipeSLM;
							LoadBootstrapSLM(PlanNames[midI], ArchiveSIs[midI], PipeSLM);
							// Move the SLM body (CopyElement is shallow).
							PutInspireItem(ItemUInts[midI], PipeSLM, true);
						}
					}
					// f) 编译初始化脚本 → InitSLM；部署进主引擎并启动主循环。
					{
						LoadBootstrapSLM("BootstrapInspireInitialize",
							BootstrapIntentionalitySuperIndex::ISIOffset + 41, InitSLM);

						{
							using namespace SolutionLanguageExplainManager_Struct;
							using namespace SolutionLanguageContextDictionaries_Struct;
							Element& MP = GetEleOrder(InitSLM, SL_MPContext);
							unsigned int CEnd = GetUIntElement(GetEleOrder(
								GetEleOrder(MP, SLCD_Parameter), SLCD_End));
							using namespace SolutionLanguageParameterDictionaries_Struct;
							unsigned int PEnd = GetUIntElement(GetEleOrder(
								GetEleOrder(GetEleOrder(InitSLM, SL_MapParameter),
									SLPD_Parameter), SLPD_End));
							fprintf(stderr, "[CTX] init mpctx end=%u paramdict end=%u\n",
								CEnd, PEnd);

							{
								unsigned int CPSize = GetUIntElement(GetEleOrder(
									GetEleOrder(MP, SLCD_Parameter), SLCD_PageSize));
								Element& Pages = GetEleOrder(MP, SLCD_Order);
								for (unsigned int pj = 0; pj < GetEleOrderSize(Pages); pj++) {
									Element& Pi = GetEleOrder(Pages, pj);
									fprintf(stderr, "[CTX] page%u elems=%u:",
										pj, GetEleOrderSize(Pi));
									for (unsigned int si = 0; si < GetEleOrderSize(Pi); si++) {
										fprintf(stderr, " %u", GetEleOrder(Pi, si).Size);
									}
									fprintf(stderr, "%c", 10);
								}
							}

							const char* CtxNames[6] = {
								"CoreKRSD", "EES", "Engine", "ACM",
								"LoopSLM", "ConstructKey" };
							Element CtxStream, CtxPair, CtxAddr;
							GetUIntElement(UIntElement) = 2;
							UIntNewElementOrderFunction(UIntElement, CtxPair);
							NewUIntElementFunction(EmptyElement, CtxAddr);
							GetEleOrder(CtxPair, 1) |= MP;
							for (unsigned int ci = 0; ci < 6; ci++) {
								GetStringElement(StringElement) = CtxNames[ci];
								StringToStreamFunction(StringElement, CtxStream);
								GetEleOrder(CtxPair, 0) |= CtxStream;
								SelectSolutionLanguageContextDictionariesFunction(
									CtxPair, CtxAddr);
								fprintf(stderr, "[CTX] %s select=%u\n",
									CtxNames[ci], GetUIntElement(CtxAddr));
								ReleaseElementFunction(EmptyElement, CtxStream);
							}
							ReleaseElementFunction(CtxPair, EmptyElement);
							ReleaseElementFunction(CtxAddr, EmptyElement);
						}
					}

					{
						Element DeployDomain;
						GetUIntElement(UIntElement2) = 3;
						UIntNewElementOrderFunction(UIntElement2, DeployDomain);
						GetEleOrder(DeployDomain, 0) |= InitSLM;
						GetEleOrder(DeployDomain, 1) |= GetEleOrder(
							Environment, Environment::KRSPDZ);
						GetEleOrder(DeployDomain, 2) |= GetEleOrder(
							Environment, Environment::AddressCreater);
						Element Deployed;
						NewUIntElementFunction(EmptyElement, Deployed);
						BootstrapConstructInspireSLMSolutionFunction(
							DeployDomain, Deployed);
						bool DeployOK = GetUIntElement(Deployed) != 0;
						ReleaseElementFunction(EmptyElement, Deployed);
						ReleaseElementFunction(EmptyElement, DeployDomain);

						if (!DeployOK) {
							std::cout << "Bootstrap Init Solution Deploy Failed.\n";
						}
						else {
							// 主引擎递归主循环：初始化节点逐个执行，
							// 末节点驱动专用引擎跑主循环至 PDZ_End。
fprintf(stderr, "[MAIN] engine=%p inspire=%p%c", (void*)GetEleOrder(Environment, Environment::KRSPDZ).KeySpace, (void*)InspireEngine.KeySpace, 10); fflush(stderr);
														KRSPollingDrivenZeroRecursionMainFunction(
								EmptyElement,
								GetEleOrder(Environment, Environment::KRSPDZ));
							ScriptExecuted = true;
						}
					}

					// g) 验证：专用引擎问答流图挂起链应排空。
					if (ScriptExecuted) {
						using namespace QuestionFlowMap_Struct;
						using namespace KRSPollingDrivenZero_Struct;
						PendingLeft = 0;
						Element NodeAddr;
						Element NextAddr;
						NewUIntElementFunction(EmptyElement, NodeAddr);
						NewUIntElementFunction(EmptyElement, NextAddr);
						FirstPendingQuestionFlowMapFunction(
							GetEleOrder(InspireEngine, KRSPDZ_QuestionMap), NodeAddr);
						while (GetUIntElement(NodeAddr) != UINT_MAX) {
							PendingLeft++;
							GetEleOrder(ParaPair, 0) |= NodeAddr;
							GetEleOrder(ParaPair, 1) |= GetEleOrder(
								InspireEngine, KRSPDZ_QuestionMap);
							NextQuestionFlowMapAddressFunction(ParaPair, NextAddr);
							GetUIntElement(NodeAddr) = GetUIntElement(NextAddr);
						}
						ReleaseElementFunction(EmptyElement, NextAddr);
						ReleaseElementFunction(EmptyElement, NodeAddr);
					}
				}
				catch (Element& ScriptException) {
					std::cout << "Bootstrap Inspire Script Failed.\n";
				}
				catch (...) {
					std::cout << "Bootstrap Inspire Script Failed.\n";
				}

				ScriptCleanup();

				if (ScriptExecuted) {
					std::cout << "Bootstrap Inspire Script: PASS (Pending Left: "
						<< PendingLeft << ").\n";
				}
			}

			// 6. 启动解决方案：argv[1] 显式指定解决方案超索引（UInt），
			//    否则经内核基础信息实例的 CoreKRSStartupSolution 槽定位。
			if (argc > 1 && std::atoi(argv[1]) > 0) {
				GetUIntElement(UIntElement) = (unsigned int)std::atoi(argv[1]);
				UIntToSuperIndexFunction(UIntElement, SolutionSuperIndex);
			}
			else {
				try {
					CoreKRSReadStartupSolutionFunction(Environment, SolutionSuperIndex);
				}
				catch (Element&) {
				}
			}

			if (!NullElementSetTest(SolutionSuperIndex, NullElementSet)) {
				SuperIndexToUIntFunction(SolutionSuperIndex, UIntElement);
				std::cout << "Startup Solution Super Index: " << GetUIntElement(UIntElement) << "\n";

				NewSolutionLanguageExplainManagerFunction(EmptyElement, ExplainManager);
				try {
					if (KRSStartLoadSolutionFunction(Environment, SolutionSuperIndex, ExplainManager)) {
						KRSStartExecuteSolutionFunction(Environment, ExplainManager);
					}
					else {
						std::cout << "Startup Solution Load Failed.\n";
					}
				}
				catch (Element&) {
					std::cout << "Startup Solution Execute Failed.\n";
				}
				catch (...) {
					std::cout << "Startup Solution Execute Failed.\n";
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, ExplainManager);
			}
			else {
				std::cout << "No Startup Solution Configured.\n";
			}

			// 7. 退出阶段：卸载各知识库语境（运行时依赖序持久化到启动信息链），
			//    再统一落盘（依赖实例/ISID 推进随全量写回进文件）。
			try {
				CoreKRSUnloadDictionariesFunction(Environment, EmptyElement);
			}
			catch (Element&) {
			}
			try {
				IntentionalityCMDUpdateMainFunction(Environment, EmptyElement);
				UpdateCoreKRSDictionariesCMDFunction(Environment, ParaOrder);
			}
			catch (Element&) {
			}

			// [0] 拥有元素显式释放；[1]/[2] 环境槽视图随序释放自动消失。
			ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);

			if (!NullElementSetTest(SolutionSuperIndex, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, SolutionSuperIndex);
			}
		}
		catch (...) {
			ExitCode = 1;
		}

		try {
			MainRecycleFunction(EmptyElement, Environment);
			RecycleStaticEnvironmentElementFunction(EmptyElement, EmptyElement);
		}
		catch (...) {
			ExitCode = 1;
		}

		std::cout << "Q_A Kernel Standard Startup End.\n";

		return ExitCode;
	}
}
