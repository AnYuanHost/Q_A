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

	bool MainCMDMainFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map MainCMDMain(&NullElementSet, &NullElementSet, MainCMDMainFunction);
}