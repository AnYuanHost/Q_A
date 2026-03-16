#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"

namespace Q_A {

	namespace SolutionMapInformationOrder_Struct {
		constexpr unsigned int SMIO_Order			= 0;
		constexpr unsigned int SMIO_End				= 1;
	}

	bool SolutionMapInformationOrderTest(Element& Ele, Set& S);

	extern Set SolutionMapInformationOrder;

	bool NewSolutionMapInformationOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMapInformationOrder;

	bool SolutionMapInformationOrderToInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionMapInformationOrderToInformation;

	bool InformationToSolutionMapInformationOrderFunction(Element& Domain, Element& Range);

	extern Map InformationToSolutionInformationOrder;

	bool ReleaseSolutionMapInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMapInformationOrder;

	namespace SolutionMapInformationManager_Struct {
		constexpr unsigned int SMIM_PageOrder	= 0;
		constexpr unsigned int SMIM_Parameter	= 1;
			constexpr unsigned int SMIM_PageSize		= 0;
			constexpr unsigned int SMIM_HashOffset		= 1;
			constexpr unsigned int SMIM_HashTestNumber	= 2;
			constexpr unsigned int SMIM_PageNumber		= 3;

		constexpr unsigned int SMIM_OrderSize	= 2;
			constexpr unsigned int SMIM_MapInformation		= 0;
			constexpr unsigned int SMIM_MINumber			= 1;
			
	}

	bool SolutionMapInformationManagerTest(Element& Ele, Set& S);

	extern Set SolutionMapInformationManager;

	bool NewSolutionMapInformationManagerHashPageFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMapInformationManagerHashPage;

	bool NewSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMapInformationManager;

	bool SelectSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionMapInformationManager;

	bool LoginSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map LoginSolutionMapInformationManager;

	bool LogoutSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutSolutionMapInformationManager;

	bool OrderLoginSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map OrderLoginSolutionMapInformationManager;

	bool OrderLogoutSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map OrderLogoutSolutionMapInformationManager;

	bool ReleaseSolutionMapInformationManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMapInformationManager;

	namespace SolutionMatchAntecedentAddressOrder_Struct {
		constexpr unsigned int SMAAO_Order			= 0;
		constexpr unsigned int SMAAO_End			= 1;
	}

	bool SolutionMatchAntecedentAddressOrderTest(Element& Ele, Set& S);

	extern Set SolutionMatchAntecedentAddressOrder;

	bool NewSolutionMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchAntecedentAddressOrder;

	bool SolutionCalculateMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range);

	extern Map SolutionCalculateMatchAntecedentAddressOrder;

	bool SolutionMatchAntecedentAddressOrderToInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchAntecedentAddressOrderToInformation;

	bool InformationToSolutionMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range);

	extern Map InformationToSolutionMatchAntecedentAddressOrder;

	bool ReleaseSolutionMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchAntecedentAddressOrder;

	namespace SolutionMatchInformationOrder_Struct {
		constexpr unsigned int Solution						= 0;
		constexpr unsigned int SolutionAntecedentAddress	= 1;
	}

	bool SolutionMatchInformationOrderTest(Element& Ele, Set& S);

	extern Set SolutionMatchInformationOrder;

	bool NewSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchInformationOrder;

	bool ReleaseSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchInformationOrder;

	/*
	namespace SolutionMatch_Pattern {
		constexpr unsigned int SMP_Exist		= 0;
		constexpr unsigned int SMP_Preorder		= 1;
	}

	namespace SolutionMatch_Struct {
		constexpr unsigned int SM_SuperIndex	= 0;
		constexpr unsigned int SM_Order			= 1;
			//Index
				constexpr unsigned int SM_Pattern			= 0;
				constexpr unsigned int SM_PatternParameter	= 1;
				constexpr unsigned int SM_Information		= 2;
		constexpr unsigned int SM_Parameter		= 2;
			constexpr unsigned int SM_ExistNumber		= 0;
			constexpr unsigned int SM_PreorderNumber	= 1;
	}

	bool SolutionMatchTest(Element& Ele, Set& S);

	extern Set SolutionMatch;

	bool SolutionMatchEntryExistFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchEntryExist;

	bool SolutionMatchEntryExistTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchEntryExistTest;

	bool SolutionMatchExistFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchExist;

	bool SolutionMatchPreorderFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchPreorder;

	bool SolutionMatchSatisfyTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchSatisfyTest;

	bool SolutionMatchSatisfyReificationFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchSatisfyReification;

	*/
}