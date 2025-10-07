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

	namespace SolutionElementManager_Struct {
		constexpr unsigned int SEM_Order			= 0;
		constexpr unsigned int SEM_Parameter		= 1;

		constexpr unsigned int SEM_OrderSize		= 2;
			constexpr unsigned int SEM_SuperIndex		= 0;
			constexpr unsigned int SEM_Manager		= 1;
	}

	bool SolutionElementManagerTest(Element& Ele, Set& S);

	extern Set SolutionElementManager;

	bool NewSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionElementManager;

	bool ConstructSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionElementManager;

	bool SelectSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionElementManager;

	bool ReadSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map ReadSolutionElementManager;

	bool GetSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map GetSolutionElementManager;

	bool PutSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map PutSolutionElementManager;

	bool DestructSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map DestructSolutionElementManager;

	bool ReleaseSolutionElementManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionElementManager;

	namespace SolutionDictionariesManager_Struct {
		constexpr unsigned int SDM_Order			= 0;
		constexpr unsigned int SDM_Parameter		= 1;
			constexpr unsigned int SDM_End			= 0;
			constexpr unsigned int SDM_PageSize		= 1;
			constexpr unsigned int SDM_ExpandSize		= 2;
			constexpr unsigned int SDM_RetainSize		= 3;
			constexpr unsigned int SDM_EmptyNumber		= 4;

		constexpr unsigned int SDM_OrderSize = 3;
			constexpr unsigned int SDM_SuperIndex		= 0;
			constexpr unsigned int SDM_Dictionaries	= 1;
			constexpr unsigned int SDM_Manager		= 2;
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

	bool ReadSolutionDictionariesManagerSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map ReadSolutionDictionariesManagerSolutionManager;

	bool GetSolutionDictionariesManagerSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map GetSolutionDictionariesManagerSolutionManager;

	bool PutSolutionDictionariesManagerSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map PutSolutionDictionariesManagerSolutionManager;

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