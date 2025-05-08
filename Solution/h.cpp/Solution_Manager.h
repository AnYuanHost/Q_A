#pragma once
#include"Solution.h"

namespace Q_A {

	namespace SolutionManager_Struct {
		constexpr unsigned int SM_MergeMap				= 0;
		constexpr unsigned int SM_ReplaceMap			= 1;
		constexpr unsigned int SM_MergeSuperIndex		= 2;
		constexpr unsigned int SM_ReplaceSuperIndex		= 3;
	}

	bool SolutionManagerTest(Element& Ele, Set& S);

	extern Set SolutionManager;

	bool NewSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMnager;

	bool ReleaseSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionManager;


	namespace CMD_Main {

		bool SolutionManageMainFunction(Element& Domain, Element& Range);

		extern Map SolutionManagerMain;

		bool PrintfSolutionManageMenu_1Function(Element& Domain, Element& Range);

		extern Map PrintfSolutionManageMenu_1;

		bool ImportSolutionManageMainFunction(Element& Domain, Element& Range);

		extern Map ImportSolutionManageMain;

		bool PrintfImportSolutionManageMainFunction(Element& Domain, Element& Range);

		extern Map PrintfImportSolutionManageMain;

		bool ImportSolutionManageFunction(Element& Domain, Element& Range);

		extern Map ImportSolutionManage;

		bool NewSolutionManageMainFunction(Element& Domain, Element& Range);

		extern Map NewSolutionManageMain;

	}

}