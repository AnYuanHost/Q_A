#include"Main_CMD.h"
#include"Solution_CMD.h"
#include"Intentionality_CMD.h"
#include"Dictionaries_CMD.h"
#include"Test_CMD.h"
#include"Initialize_CMD.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Math/h.cpp/All_Math.h"

#include<iostream>

namespace Q_A {
	bool InitiatorProcedureMainFunction(Element& Domain, Element& Range)
	{
		OpenIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);

		IntentionalityManageLoadFunction(Domain, EmptyElement);

		// 内核知识库管理启动：构造字典与管理元素并注册到系统语境
		// （Quote_CoreKRSDictionaries / Quote_CoreKRSManager）。
		CoreKRSInitializeManagementFunction(Domain, EmptyElement);

		return true;
	}

	Map InitiatorProcedureMain(&ElementOrderSet, &NullElementSet, InitiatorProcedureMainFunction);

	bool ConstructEnvironmentMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);
		Element SubEESSuperIndex;
		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_SystemSubEESSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::SystemSuperIndex));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::CoreKRSSuperIndex));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::IntentionalityManager));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_AddressCreaterManager;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::AddressCreater));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_PollingDrivenZero;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::KRSPDZ));

		// 内核知识库管理引用固化：字典/管理元素本体在系统语境（Initiator 注册），
		// 环境槽仅存共享视图。
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSDictionaries;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::CoreKRSDictionaries));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSManager;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::CoreKRSManager));

		return true;
	}

	Map ConstructEnvironmentMain(&NullElementSet, &ElementOrderSet, ConstructEnvironmentMainFunction);

	bool MainCMDFunction(Element& Domain, Element& Range)
	{
		Element Environment;

		//InitializeIntentionalityManageFunction(EmptyElement, EmptyElement);

		InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);

		MainInitializeFunction(EmptyElement, Environment);

		InitiatorProcedureMainFunction(Environment, EmptyElement);

		ConstructEnvironmentMainFunction(EmptyElement, Environment);

		// 依赖序装载内核知识库字典登记项并挂载各知识库语境（装载由 MainCMD 统一进行）。
		LoadCoreKRSManagementFunction(Environment, EmptyElement);

		// 自举构建字典管理装载：各 KRS 经基础信息实例挂接的特殊解决方案
		// 字典注册进固定语境（BootstrapInspireContext）的 Inspire BSDM——
		// 名称分派插件 Map，插件未桥接就位时静默跳过。
		try {
			Element InspireCount;
			NewUIntElementFunction(EmptyElement, InspireCount);
			BootstrapInspireDictionariesDispatchFunction(Environment, InspireCount);
			ReleaseElementFunction(EmptyElement, InspireCount);
		}
		catch (Element&) {
		}

		MainCMDMainFunction(Environment, EmptyElement);

		MainRecycleFunction(EmptyElement, Environment);

		RecycleStaticEnvironmentElementFunction(EmptyElement, EmptyElement);

		return true;
	}

	Map MainCMD(&NullElementSet, &NullElementSet, MainCMDFunction);

	bool MainCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of relevant operations for CMD.\n";

		std::cout << "1. Intentionality CMD.\n";

		std::cout << "2. Dictionaries CMD.\n";

		std::cout << "3. Solution CMD.\n";

		std::cout << "4. Return.\n";

		return true;
	}

	Map MainCMDMainPrintf(&NullElementSet, &NullElementSet, MainCMDMainPrintfFunction);

	bool MainCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {
			MainCMDMainPrintfFunction(EmptyElement, EmptyElement);

			if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;

			switch (SwitchUInt) {
			case 1:
				IntentionalityCMDMainFunction(Domain, EmptyElement);
				break;
			case 2:
				DictionariesCMDMainFunction(Domain, EmptyElement);
				break;
			case 3:
				SolutionCMDMainFunction(Domain, EmptyElement);
				break;
			case 12315:
				TestCMDMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		system("cls");

		// 内核知识库管理卸载：逐登记项持久化运行时依赖序（写内存对象）
		// 并卸载各知识库挂载语境——由 MainCMD 统一管理，不再随管理界面退出。
		try {
			CoreKRSUnloadDictionariesFunction(Domain, EmptyElement);
		}
		catch (Element&) {
		}

		std::cout << "Update Intentionality Dictionaries?\n" << "1. Yes.\n" << "2. No.\n";

		if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;

		if (SwitchUInt == 1) {
			IntentionalityCMDUpdateMainFunction(Domain, EmptyElement);
			// 字典序列化写回字典对象 CannedData 并全量落盘覆盖范围内对象
			// （内部已含 UpdateIntentionalitySuperIndexDictionaries）。
			UpdateCoreKRSManagementFunction(Domain, EmptyElement);
		}

		return true;
	}

	Map MainCMDMain(&NullElementSet, &NullElementSet, MainCMDMainFunction);

	namespace Code_Test {
		bool MainCMDTestFunction(Element& Domain, Element& Range)
		{
			MainCMDFunction(EmptyElement, EmptyElement);

			return true;
		}

		Map MainCMDTest(&NullElementSet, &NullElementSet, MainCMDTestFunction);
	}
}