#include"Main_CMD.h"
#include"Solution_CMD.h"
#include"Intentionality_CMD.h"
#include"Dictionaries_CMD.h"
#include"Test_CMD.h"
#include"Initialize_CMD.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<iostream>

namespace Q_A {
	bool InitiatorProcedureMainFunction(Element& Domain, Element& Range)
	{
		OpenIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);

		IntentionalityManageLoadFunction(Domain, EmptyElement);

		return true;
	}

	Map InitiatorProcedureMain(&ElementOrderSet, &NullElementSet, InitiatorProcedureMainFunction);

	bool MainCMDFunction(Element& Domain, Element& Range)
	{
		Element Environment;

		//InitializeIntentionalityManageFunction(EmptyElement, EmptyElement);

		MainInitializeFunction(EmptyElement, Environment);

		InitiatorProcedureMainFunction(Environment, EmptyElement);

		MainCMDMainFunction(Environment, EmptyElement);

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

			std::cin >> SwitchUInt;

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

		std::cout << "Update Intentionality Dictionaries?\n" << "1. Yes.\n" << "2. No.\n";

		std::cin >> SwitchUInt;

		if (SwitchUInt == 1) {
			IntentionalityCMDUpdateMainFunction(Domain, EmptyElement);
			UpdateIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);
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