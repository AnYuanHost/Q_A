#include"Main_CMD.h"

namespace Q_A {

	bool MainCMDFunction(Element& Domain, Element& Range)
	{
		Element Environment;

		MainInitializeFunction(EmptyElement, Environment);

		MainCMDMainFunction(Environment, EmptyElement);

		return true;
	}

	Map MainCMD(&NullElementSet, &NullElementSet, MainCMDFunction);

	bool MainCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "";

		return true;
	}

	Map MainCMDMainPrintf(&NullElementSet, &NullElementSet, MainCMDMainPrintfFunction);

	bool MainCMDMainFunction(Element& Domain, Element& Range)
	{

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