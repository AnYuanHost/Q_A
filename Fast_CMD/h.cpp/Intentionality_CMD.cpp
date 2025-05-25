#include"Intentionality_CMD.h"

namespace Q_A {

	bool InitializeIntentionalityManageFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityCreater;

		CreateSuperIndexManagerIntentionalityFunction(EmptyElement, EmptyElement);

		CreateFirstEmptyOrderIntentionalityFunction(EmptyElement, EmptyElement);

		return true;
	}

	Map InitializeIntentionalityManage(&NullElementSet, &NullElementSet, InitializeIntentionalityManageFunction);

	bool IntentionalityCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of related operations related to intentionality.";

		std::cout << "1. Initialize Intentionality Manager\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map IntentionalityCMDMainPrintf(&ElementOrderSet, &NullElementSet, IntentionalityCMDMainPrintfFunction);

	bool IntentionalityCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchIndex;

		bool WhileState = true;

		while (WhileState) {

			IntentionalityCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchIndex;

			switch (SwitchIndex) {
			case 1:
				InitializeIntentionalityManageFunction(EmptyElement, EmptyElement);
				break;
			case 2:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map IntentionalityCMDMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDMainFunction);
}