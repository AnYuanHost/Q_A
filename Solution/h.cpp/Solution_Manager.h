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

	namespace SolutionInformationDictionaries_Struct {
		constexpr unsigned int SID_SuperIndex		= 0;
		constexpr unsigned int SID_Order			= 1;
		constexpr unsigned int SID_Parameter		= 2;
			constexpr unsigned int SID_PageSize		= 0;
			constexpr unsigned int SID_End			= 1;
			constexpr unsigned int SID_ExpandSize		= 2;
			constexpr unsigned int SID_RetainSize		= 3;
			constexpr unsigned int SID_EmptyNumber		= 4;

		constexpr unsigned int SID_OrderSize			= 1;
			constexpr unsigned int SID_Information			= 0;
	}

	bool SolutionInformationDictionariesTest(Element& Ele, Set& S);

	extern Set SolutionInformationDictionaries;

	bool NewSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewSolutionInfomrationDictionaries;

	bool SelectSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionInformationDictionaries;

	bool LoginSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginSolutionInformationDictionaries;

	bool LogoutSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map LogoutSolutionInformationDictionaries;

	bool SortSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map SortSolutionInformationDictionaries;

	bool ReleaseSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionInformationDictionaries;


}