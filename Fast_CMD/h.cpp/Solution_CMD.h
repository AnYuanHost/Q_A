#pragma once
#include"Solution/h.cpp/All_Solution.h"
#include"Initialize_CMD.h"

namespace Q_A {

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