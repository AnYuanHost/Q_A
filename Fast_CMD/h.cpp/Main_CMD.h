#pragma once
#include"Solution_CMD.h"
#include"Intentionality_CMD.h"
#include"Dictionaries_CMD.h"
#include"Test_CMD.h"

namespace Q_A{

	bool InitiatorProcedureMainFunction(Element& Domain, Element& Range);

	extern Map InitiatorProcedureMain;

	bool MainCMDFunction(Element& Domain, Element& Range);

	extern Map MainCMD;

	bool MainCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map MainCMDMainPrint;

	bool MainCMDMainFunction(Element& Domain, Element& Range);

	extern Map MainCMDMain;

	namespace Code_Test {
		bool MainCMDTestFunction(Element& Domain, Element& Range);

		extern Map MainCMDTest;
	}
}