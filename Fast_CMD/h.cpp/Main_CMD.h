#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A{

	bool InitiatorProcedureMainFunction(Element& Domain, Element& Range);

	extern Map InitiatorProcedureMain;

	bool ConstructEnvironmentMainFunction(Element& Domain, Element& Range);

	extern Map ConstructEnvironmentMain;

	bool MainCMDFunction(Element& Domain, Element& Range);

	extern Map MainCMD;

	bool MainCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map MainCMDMainPrintf;

	bool MainCMDMainFunction(Element& Domain, Element& Range);

	extern Map MainCMDMain;

	namespace Code_Test {
		bool MainCMDTestFunction(Element& Domain, Element& Range);

		extern Map MainCMDTest;
	}
}