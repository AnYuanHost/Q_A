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

		std::cout << "2. Load Solution Language Manager.\n";

		std::cout << "3. Load Solution Language Information.\n";

		std::cout << "4. Return.\n";

		return true;
	}

	Map SolutionLanguageCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDMainPrintfFunction);

	bool SolutionLanguageCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;

		Element SolutionLanguageManager;

		while (WhileState) {

			SolutionLanguageCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionLanguageCMDTestMainFunction(EmptyElement, EmptyElement);
				break;
			case 2:
				SolutionLanguageCMDLoadMainFunction(Domain, SolutionLanguageManager);
				break;
			case 3:
				SolutionLanguageCMDLoadParameterMainFunction(Domain, SolutionLanguageManager);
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

	bool SolutionLanguageCMDLoadPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Type the Address of the Solution language you want to import.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDLoadPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadPrintfFunction);

	bool SolutionLanguageCMDReLoadPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Repeatedly Load the Solution Language.\n";

		return true;
	}

	Map SolutionLanguageCMDReLoadPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDReLoadPrintfFunction);

	bool SolutionLanguageCMDLoadMainFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(Range, NullElementSet)) {
			SolutionLanguageCMDReLoadPrintfFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		SolutionLanguageCMDLoadPrintfFunction(EmptyElement, EmptyElement);
		
		std::cin >> GetStringElement(StringElement);
		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		NewSolutionLanguageExplanManagerFunction(EmptyElement, Range);

		FstreamStructSolutionMapLanguageManagerFunction(FstreamElement, Range);

		ReleaseStringFunction(EmptyElement, StringElement);

		CloseFstreamFunction(EmptyElement, FstreamElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDLoadMain(&ElementOrderSet, &UniversalSet, SolutionLanguageCMDLoadMainFunction);

	bool SolutionLanguageCMDLoadParameterPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Type the Address of Solution Language Parameter to import.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDLoadParameterPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadParameterPrintfFunction);

	bool SolutionLanguageCMDLoadParameterMainFunction(Element& Domain, Element& Range)
	{
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		SolutionLanguageCMDLoadParameterPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		FstreamConstructSolutionInformationFunction(FstreamElement, Range);

		TransformSolutionParameterInformationFunction(EmptyElement, Range);

		ReleaseStringFunction(EmptyElement, StringElement);

		CloseFstreamFunction(EmptyElement, FstreamElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDLoadParameterMain(&ElementOrderSet, &SolutionLanguageExplanManagerSet, SolutionLanguageCMDLoadParameterMainFunction);
}