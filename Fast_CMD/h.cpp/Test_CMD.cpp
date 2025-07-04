#include"Test_CMD.h"

namespace Q_A {
	bool PressureTestIntentionalityManageFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map PressureTestIntentionalityManage(&ElementOrderSet, &NullElementSet, PressureTestIntentionalityManageFunction);

	bool TestCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "1. Presssure Test Intentionality Manager.\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map TestCMDMainPrintf(&NullElementSet, &NullElementSet, TestCMDMainPrintfFunction);

	bool TestCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchIndex;
		bool WhileState;

		WhileState = true;
		while (WhileState) {

			TestCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchIndex;

			switch (SwitchIndex) {
			case 1:
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map TestCMDMain(&ElementOrderSet, &NullElementSet, TestCMDMainFunction);
}