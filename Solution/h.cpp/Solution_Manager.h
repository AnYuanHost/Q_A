#pragma once
#include"Solution.h"
#include"SolutionFactory.h"

namespace Q_A {

	namespace SolutionManager_Struct {
		constexpr unsigned int SM_MergeMap				= 0;
		constexpr unsigned int SM_ReplaceMap			= 1;
		constexpr unsigned int SM_MergeSuperIndex		= 2;
		constexpr unsigned int SM_ReplaceSuperIndex		= 3;
		constexpr unsigned int SM_EES					= 4;
		constexpr unsigned int SM_SubEES				= 5;
		constexpr unsigned int SM_Parameter				= 6;
			constexpr unsigned int SM_MergeMapParameter		= 0;
			constexpr unsigned int SM_ReplaceMapParameter	= 1;
				constexpr unsigned int SM_MapFirstNodeOrder		= 0;
				constexpr unsigned int SM_MapEndNodeOrder		= 1;
	}

	bool SolutionManagerTest(Element& Ele, Set& S);

	extern Set SolutionManager;

	bool NewSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMnager;

	bool SetSolutionManagerMergeSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetSolutionManagerMergeSuperIndex;

	bool SetSolutionManagerReplaceSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetSolutionManagerReplaceSuperIndex;

	bool SetSolutionManagerEESFunction(Element& Domain, Element& Range);

	extern Map SetSolutionManagerEES;

	bool SetSolutionManagerSubEESFunction(Element& Domain, Element& Range);

	extern Map SetSolutionManagerSubEES;

	bool ReleaseSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionManager;

	bool SolutionToQuestionFlowMapStructFunction(Element& Domain, Element& Range);

	extern Map SolutionToQuestionFlowMapStruct;

	bool QuestionFlowMapStructToSolutionFunction(Element& Domain, Element& Range);

	extern Map QuestionFlowMapStructToSolution;

	bool ImportStructSolutionFunction(Element& Domain, Element& Range);

	extern Map ImportStructSolution;

	bool ExportStructSolutionFunction(Element& Domain, Element& Range);

	extern Map ExportStructSolution;

	namespace CMD_Main {

		namespace Environment {
		constexpr unsigned int EnvironmentOrderLength = 10;
			constexpr unsigned int EES			= 0;
			constexpr unsigned int SubEES		= 1;
		}

		bool SolutionManageMainInitializeFunction(Element& Domain, Element& Range);

		extern Map SolutionManageMainInitialize;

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