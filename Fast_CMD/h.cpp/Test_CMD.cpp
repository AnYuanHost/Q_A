#include"Test_CMD.h"
#include"Dictionaries_CMD.h"
#include"Intentionality_CMD.h"
#include"Solution_CMD.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Intentionality/h.cpp/All_Intentionality.h"

#include<iostream>

namespace Q_A {

	bool PressureTestIntentionalityManageFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element LoginSuperIndex;
		Element LogoutSuperIndex;

		unsigned int midI;
		for (midI = 0; midI < 1000; midI++) {
			IntentionalityCMDRecursionLoginFunction(Domain, LoginSuperIndex);

			ReleaseElementFunction(EmptyElement, LoginSuperIndex);
		}

		for (midI = 100; midI < 1000; midI += 10) {
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + midI;
			UIntToSuperIndexFunction(UIntElement, LogoutSuperIndex);

			IntentionalityCMDRecursionLogoutFunction(LogoutSuperIndex, Domain);

			ReleaseElementFunction(EmptyElement, LogoutSuperIndex);
		}

		for (midI = 0; midI < 500; midI++) {
			IntentionalityCMDRecursionLoginFunction(Domain, LoginSuperIndex);

			ReleaseElementFunction(EmptyElement, LoginSuperIndex);
		}

		return true;
	}

	Map PressureTestIntentionalityManage(&ElementOrderSet, &NullElementSet, PressureTestIntentionalityManageFunction);

	bool TestCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list about test.\n";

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
				PressureTestIntentionalityManageFunction(Domain, EmptyElement);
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