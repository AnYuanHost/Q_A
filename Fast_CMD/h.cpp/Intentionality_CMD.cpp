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

		std::cout << "Here is the list of related operations related for intentionality.\n";

		std::cout << "1. Intentionality Manager.\n";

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
				IntentionalityManageMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map IntentionalityCMDMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDMainFunction);

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of related operations related for intentionality management.\n";

		std::cout << "1. Initialize Intentionality Manager.\n";

		std::cout << "2. Login Intentionality Manager.\n";

		std::cout << "3. Return.\n";

		return true;
	}

	Map IntentionalityManageMainPrintf(&NullElementSet, &NullElementSet, IntentionalityManageMainPrintfFunction);

	bool IntentionalityManageMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {

			IntentionalityManageMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				InitializeIntentionalityManageFunction(EmptyElement, EmptyElement);
				break;
			case 2:
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map IntentionalityManageMain(&ElementOrderSet, &NullElementSet, IntentionalityManageMainFunction);
}