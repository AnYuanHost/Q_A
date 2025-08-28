#pragma once
#include"Solution.h"
#include"SolutionFactory.h"
#include"Solution_Language.h"

namespace Q_A {

	namespace SolutionInformationManager_Struct {
		constexpr unsigned int SIM_OrderSize = 3;

		constexpr unsigned int SIM_SuperIndex				= 0;
		constexpr unsigned int SIM_SLMSuperIndex			= 1;
		constexpr unsigned int SIM_SolutionLanguageManager	= 2;
	}

	bool SolutionInformationManagerTest(Element& Ele, Set& S);

	extern Set SolutionInformationManager;

	bool NewSolutionInformationManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionInformationManager;

	bool SetSolutionInformationManagerSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetSolutionInformationManagerSuperIndex;

	bool GetSolutionInformationManagerSuperIndexFunction(Element& Domain, Element& Range);

	extern Map GetSolutionInformationManagerSuperIndex;

	bool UpdateSolutionInformationManagerLanguageManagerFunction(Element& Domain, Element& Range);

	extern Map UpdateSolutionInformationManagerLanguageManager;

	bool ReleaseSolutionInformationManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionInformationManager;
}