#include"Solution_CMD.h"

namespace Q_A {
	bool SolutionCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list about Solution CMD.\n";

		std::cout << "1. Solution Language Manage.\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map SolutionCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionCMDMainPrintfFunction);

	bool SolutionCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;

		while (WhileState) {

			SolutionCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionLanguageCMDMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map SolutionManageMain(&ElementOrderSet, &NullElementSet, SolutionCMDMainFunction);

	bool SolutionLanguageCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is list about Solution Language CMD.\n";

		std::cout << "1. Solution Language Test.\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map SolutionLanguageCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDMainPrintfFunction);

	bool SolutionLanguageCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;

		while (WhileState) {

			SolutionLanguageCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionLanguageCMDTestMainFunction(EmptyElement, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return false;
	}

	Map SolutionLanguageCMDMain(&ElementOrderSet, &NullElementSet, SolutionLanguageCMDMainFunction);

	bool SolutionLanguageCMDTestTruePrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "Format compliant with standards.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionLanguageCMDTestTruePrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDTestTruePrintfFunction);

	bool SolutionLanguageCMDTestFalsePrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "The format is not up to standard.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionLanguageCMDTestFalsePrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDTestFalsePrintfFunction);

	bool SolutionLanguageCMDTestMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry the Solution Language txt address.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDTestMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDTestMainPrintfFunction);

	bool SolutionLanguageCMDTestMainFunction(Element& Domain, Element& Range)
	{
		Element Address;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		SolutionLanguageCMDTestMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		FstreamSolutionLanguageTestFunction(FstreamElement, BoolElement);

		if (GetBoolElement(BoolElement)) {
			SolutionLanguageCMDTestTruePrintfFunction(EmptyElement, EmptyElement);
		}
		else {
			SolutionLanguageCMDTestFalsePrintfFunction(EmptyElement, EmptyElement);
		}

		CloseFstreamFunction(EmptyElement, FstreamElement);

		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDTestMain(&ElementOrderSet, &NullElementSet, SolutionLanguageCMDTestMainFunction);
}