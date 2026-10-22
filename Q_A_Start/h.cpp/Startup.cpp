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

#include"Fast_CMD/h.cpp/Initialize_CMD.h"
#include"Fast_CMD/h.cpp/Main_CMD.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
#include"Fast_CMD/h.cpp/Intentionality_CMD.h"
#include"Fast_CMD/h.cpp/Solution_CMD.h"

#include<iostream>
#include<cstdlib>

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

		std::cout << "Q_A Kernel Standard Startup.\n";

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
