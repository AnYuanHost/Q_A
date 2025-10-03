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

	bool SolutionInformationDictionariesToInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionInformationDictionariesToInformation;

	bool InformationConstructSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map InformationConstructSolutionInformationDictionaries;

	bool ReleaseSolutionInformationDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionInformationDictionaries;

	namespace SolutionDictionariesManager_Struct {
		constexpr unsigned int SDM_Order			= 0;
		constexpr unsigned int SDM_Parameter		= 1;
			constexpr unsigned int SDM_End			= 0;
			constexpr unsigned int SDM_PageSize		= 1;
			constexpr unsigned int SDM_ExpandSize		= 2;
			constexpr unsigned int SDM_RetainSize		= 3;
			constexpr unsigned int SDM_EmptyNumber		= 4;

		constexpr unsigned int SDM_OrderSize = 2;
			constexpr unsigned int SDM_SuperIndex		= 0;
			constexpr unsigned int SDM_Dictionaries	= 1;
	}

	bool SolutionDictionariesManagerTest(Element& Ele, Set& S);

	extern Set SolutionDictionariesManager;

	bool NewSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionDictionariesManager;

	bool SelectSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionDictionariesManager;

	bool ReadSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReadSolutionDictionariesManagerDictionaries;

	bool GetSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map GetSolutionDictionariesManagerDictionaries;

	bool PutSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map PutSolutionDictionariesManagerDictionaries;

	bool LoginSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map LoginSolutionDictionariesManager;

	bool LogoutSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutSolutionDictionariesManager;

	bool SortSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map SortSolutionDictionariesManager;

	bool DefragmentSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map DefragmentSolutionDictionariesManager;

	bool RetainSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map RetainSolutionDictionariesManager;

	bool ReleaseSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionDictionariesManager;
}