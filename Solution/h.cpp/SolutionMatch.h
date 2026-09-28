#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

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
		constexpr unsigned int SMIM_Order	= 0;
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

	namespace SolutionMatchInformationOrder_Struct {
		constexpr unsigned int SMIO_Order			= 0;
		constexpr unsigned int SMIO_End				= 1;

		constexpr unsigned int SMIO_OrderSize = 3;
			constexpr unsigned int SMIO_MapInformation		= 0;
			constexpr unsigned int SMIO_Number				= 1;
			constexpr unsigned int SMIO_AddressOrder		= 2;
	}

	bool SolutionMatchInformationOrderTest(Element& Ele, Set& S);

	extern Set SolutionMatchInformationOrder;

	bool NewSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchInformationOrder;

	bool SolutionNodeOrderCalculateMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map SolutionNodeOrderCalculateMatchInformationOrder;

	bool SolutionMatchInformationOrderToInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchInformationOrderToInformation;

	bool InformationToSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map InformationToSolutionMatchInformationOrder;

	bool SelectSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionMatchInformationOrder;

	bool ReleaseSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchInformationOrder;

	namespace SolutionMapMatchOrder_Struct {
		constexpr unsigned int SMMO_Order			= 0;
		constexpr unsigned int SMMO_Parameter		= 1;
			constexpr unsigned int SMMO_PageSize		= 0;
			constexpr unsigned int SMMO_HashOffset		= 1;
			constexpr unsigned int SMMO_HashTestNumber	= 2;
			constexpr unsigned int SMMO_PageNumber			= 3;

		constexpr unsigned int SMMO_OrderSize			= 3;
			constexpr unsigned int SMMO_MapInformation		= 0;
			constexpr unsigned int SMMO_Number				= 1;
			constexpr unsigned int SMMO_AddressOrder		= 2;
	}

	bool SolutionMapMatchOrderTest(Element& Ele, Set& S);

	extern Set SolutionMapMatchOrder;

	bool NewSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMapMatchOrder;

	bool DestructSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map DestrcutSolutionMapMatchOrder;

	bool ConstructSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionMapMatchOrder;

	bool SelectSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionMapMatchOrder;

	bool SolutionMapMatchOrderOutTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMapMatchOrderOutTest;

	bool ZeroSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map ZeroSolutionMapMatchOrder;

	bool CalculateSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map CalculateSolutionMapMatchOrder;

	bool ReleaseSolutionMapMatchOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMapMatchOrder;

	namespace SolutionMapMatchAddressOrder_Struct {
		constexpr unsigned int SMMAO_Order		= 0;
		constexpr unsigned int SMMAO_End		= 1;

		constexpr unsigned int SMMAO_OrderSize		= 2;
			constexpr unsigned int SMMAO_Number				= 0;
			constexpr unsigned int SMMAO_AddressOrder		= 1;

		constexpr unsigned int SMMAO_OffsetOrderSize	= 3;
			constexpr unsigned int SMMAO_Offset				= 0;
			constexpr unsigned int SMMAO_SOffset			= 1;
			constexpr unsigned int SMMAO_Address			= 2;
	}

	bool SolutionMapMatchAddressOrderTest(Element& Ele, Set& S);

	extern Set SolutionMapMatchAddressOrder;

	bool NewSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMapMatchAddressOrder;

	bool ConstructSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionMapmatchAddressOrder;

	bool ConstructFirstSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range);

	extern Map ConstructFirstSolutionMapMatchAddressOrder;

	bool NextSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range);

	extern Map NextSolutionMapPatchAddressOrder;

	bool SolutionMapMatchAddressOrderStartTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMapMdddatchAddressOrderStartTest;
	
	bool CalculateSolutionMapMatchAddressOrderAddressFunction(Element& Domain, Element& Range);

	extern Map CalculateSolutionMapMatchAddressOrderAddress;

	bool SolutionMapMatchAddressOrderMatchFirstTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMapMatchAddressOrderMatchFirstTest;

	bool ZeroSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range);

	extern Map ZeroSolutionMapMatchAddressOrder;
	
	bool ReleaseSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMapMatchAddressOrder;

	namespace SolutionLevelMatchInformationOrder_Struct {
		constexpr unsigned int SLMIO_Order		= 0;
		constexpr unsigned int SLMIO_End		= 1;
	}

	bool SolutionLevelMatchInformationOrderTest(Element& Ele, Set& S);

	extern Set SolutionLevelMatchInformationOrder;

	bool NewSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionLevelMatchInformationOrder;

	bool ConstructSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionLevelMatchInformationOrder;

	bool PutSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map PutSolutionLevelMatchInformationOrder;

	bool GetSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map GetSolutionLevelMatchInformationOrder;

	bool ReadSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ReadSolutionLevelMatchInformationOrder;

	namespace RCSLMIOF_Parameter {
		constexpr unsigned int RCSLMIOF_Solution		= 0;
		constexpr unsigned int RCSLMIOF_LastOrder		= 1;
	}

	bool RecursionCalculateSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map RecursionCalculateSolutionLevelMatchInformationOrder;
	
	bool CalculateSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map CalculateSolutionLevelMatchInformationOrder;

	bool ReleaseSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionLevelMatchInformationOrder;

	namespace SolutionMatchParameterDictionaries_Struct {
		constexpr unsigned int SMPD_Order			= 0;
		constexpr unsigned int SMPD_End				= 1;

		constexpr unsigned int SMPD_OrderSize			= 3;
			constexpr unsigned int SMPD_ParameterName			= 0;
			constexpr unsigned int SMPD_ParameterInformation	= 1;
			constexpr unsigned int SMPD_Number					= 2;
	}

	bool SolutionMatchParameterDictionariesTest(Element& Ele, Set& S);

	extern Set SolutionMatchParameterDiactionaries;

	bool NewSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchParameterDictionaries;

	bool SolutionManagerConstructSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range);
	
	extern Map SolutionManagerConstructSolutionMatchParameterDictionaries;

	bool SelectSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionMatchParameterDictionaries;

	bool ReleaseSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchParameterDictionaries;

	namespace SolutionMatchInformationManager_Struct {
		constexpr unsigned int SMIM_SolutionManager			= 0;
		constexpr unsigned int SMIM_FirstLevelInformation	= 1;
		constexpr unsigned int SMIM_LevelInformation		= 2;
	}

	bool SolutionMatchInformationManagerTest(Element& Ele, Set& S);

	extern Set SolutionMatchInformationManager;

	bool NewSolutionMatchInformationManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchInformationManager;

	bool SetSMIMSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map SetSMIMSolutionManager;

	bool SetSMIMFirstLevelInformationFunction(Element& Domain, Element& Range);

	extern Map SetSMIMFirstLevelInformation;

	bool GetSMIMFirstLevelInformationFunction(Element& Domain, Element& Range);

	extern Map GetSMIMFirstLevelInformation;

	bool SetSMIMLevelInformationFunction(Element& Domain, Element& Range);

	extern Map SetSMIMLevelInformation;

	bool GetSMIMLevelInformationFunction(Element& Domain, Element& Range);

	extern Map GetSMIMLevelInformation;

	bool ReleaseSolutionMatchInformationManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchInformationManager;

	namespace SolutionMatchInformationManagerDictionaries_Struct {
		constexpr unsigned int SMIMD_FirstSueprIndex		= 0;
		constexpr unsigned int SMIMD_SecoundSuperIndex		= 1;
		constexpr unsigned int SMIMD_Order					= 2;
		constexpr unsigned int SMIMD_Parameter				= 3;
			constexpr unsigned int SMIMD_PageSize				= 0;
			constexpr unsigned int SMIMD_End					= 1;
			constexpr unsigned int SMIMD_ExpandSize				= 2;
			constexpr unsigned int SMIMD_RetainSize				= 3;
			constexpr unsigned int SMIMD_EmptyNumber			= 4;

		constexpr unsigned int SMIMD_OrderSize				= 2;
			constexpr unsigned int SMIMD_SuperIndex				= 0;
			constexpr unsigned int SMIMD_Manager				= 1;
	}

	bool SolutionMatchInformationManagerDictionariesTest(Element& Ele, Set& S);

	extern Set SolutionMatchInformationManagerDictionaries;

	bool NewSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchInformationManagerDictionaries;

	bool LoginSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginSolutionMatchInformationManagerDictionaries;

	bool LogoutSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map LogoutSolutionMatchInformationManagerDictionaries;

	bool SortSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map SortSolutionMatchInformationManagerDictionaries;

	bool SelectSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectSolutionMatchInformationManagerDictionaries;

	bool DefragmentSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map DefragemntSolutionMatchInformationManagerDictionaries;

	bool ReadSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReadSolutionmatchInformatoionManagerDictionaries;

	bool GetSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map GetSolutionMatchInformationManagerDictionaries;

	bool PutSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map PutSolutionMatchInformationManagerDictionaries;

	bool SolutionMatchInformationManagerDictionariesToInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchInformationManagerDictionariesToInformation;

	bool InformationToSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map InformationToSolutionMatchInformationManagerDictionaries;

	bool ReleaseSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchInformationManagerDictionaries;

	namespace SolutionMatchParameterPackage_Struct {
		constexpr unsigned int SMPP_Dictionaries		= 0;
		constexpr unsigned int SMPP_Context				= 1;
		constexpr unsigned int SMPP_ParameterNumber		= 2;
	}

	bool SolutionMatchParameterPackageTest(Element& Ele, Set& S);

	extern Set SolutionMatchParameterPackage;

	bool NewSolutionMatchParameterPackageFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchParameterPackage;

	bool ConstructSolutionMatchParameterPackageDictionariesFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionMatchParameterPackageDictionaries;

	bool ReleaseSolutionMatchParameterPackageFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchParameterPackage;

	namespace  SolutionMatchResultPackage_Struct{
		constexpr unsigned int SMRP_AddressOrder			= 0;
		constexpr unsigned int SMRP_ParameterPackage		= 1;
	}

	bool SolutionMatchResultPackageTest(Element& Ele, Set& S);

	extern Set SolutionMatchResultPackage;

	bool NewSolutionMatchResultPackageFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchResultPackage;

	bool ConstructSMRPAddressOrderFunction(Element& Domain, Element& Range);

	extern Map ConstructSMRPAddressOrder;

	bool ConstructSMRPParameterDictionariesFunction(Element& Domain, Element& Range);

	extern Map ConstructSMRPParameterDictionaries;

	bool ReleaseSolutionMatchResultPackageFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchResultPackage;

	namespace SolutionMatchFactory_Struct {
		constexpr unsigned int SMF_QuestionFlowMap		= 0;
		constexpr unsigned int SMF_MatchInformation		= 1;
		constexpr unsigned int SMF_FirstLevel			= 2;
		constexpr unsigned int SMF_Result				= 3;
	}

	bool SolutionMatchFactoryTest(Element& Ele, Set& S);

	extern Set SolutionMatchFactory;

	bool NewSolutionMatchFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchFactory;

	bool SetSolutionMatchFactoryQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionMatchFactoryQuestionFlowMap;

	bool SetSolutionMatchFactoryMatchInformationFunction(Element& Domain, Element& Range);

	extern Map SetSolutionMatchFactoryMatchInformation;

	bool SetSolutionMatchFactoryFirstLevelFunction(Element& Domain, Element& Range);

	extern Map SetSolutionMatchFactoryFirstLevel;

	bool ConstructSolutionMatchFactoryResultFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionMatchFactoryResult;

	bool GetSolutionMatchFactoryResultFunction(Element& Domain, Element& Range);

	extern Map GetSolutionMatchFactoryResult;

	namespace SMFRM_FLTF_Domain {

	constexpr unsigned int FLTF_OrderSize		= 6;

		constexpr unsigned int FLTF_FirstLevel				= 0;
		constexpr unsigned int FLTF_MapQuote				= 1;
		constexpr unsigned int FLTF_SolutionManager			= 2;
		constexpr unsigned int FLTF_FirstLevelInformation	= 3;
		constexpr unsigned int FLTF_ParameterPackage		= 4;
		constexpr unsigned int FLTF_TestNumber				= 5;
	}

	bool SMFRMFirstLevelTestFunction(Element& Domain, Element& Range);

	extern Map SMFRMFirstLevelTest;

	bool SMFRMFirstLevelAddressFunction(Element& Domain, Element& Range);

	extern Map SMFRMFirstLevelAddress;

	bool SMFRMNextLevelAddressFunction(Element& Domain, Element& Range);
	
	extern Map SMFRMNextLevelAddress;

	bool SMFRMFLevelAddressFirstTestFunction(Element& Domain, Element& Range);

	extern Map SMFRMFLevelAddressFirstTest;

	namespace SMFRMF_LACF_Domain {
	
	constexpr unsigned int LACF_OrderSize		= 4;

		constexpr unsigned int LACF_LastLevel			= 0;
		constexpr unsigned int LACF_QuoteMap			= 1;
		constexpr unsigned int LACF_LastInformation		= 2;
		constexpr unsigned int LACF_AimInformation		= 3;

	}

	bool SMFRMFLevelAddressCalculateFunction(Element& Domain, Element& Range);

	extern Map SMFRMFLevelAddressCalculateTest;

	namespace SMFRMF_LT_Domain {
		constexpr unsigned int LT_OrderSize = 6;

		constexpr unsigned int LT_TestAddress			= 0;
		constexpr unsigned int LT_LastAddress			= 1;
		constexpr unsigned int LT_QuoteMap				= 2;
		constexpr unsigned int LT_TestInformation		= 3;
		constexpr unsigned int LT_LastInformation		= 4;
		constexpr unsigned int LT_SolutionManager		= 5;
	}

	bool SMFRMFLinkTestFunction(Element& Domain, Element& Range);

	extern Map SMFRMFLinkTest;

	namespace SMFRMF_RPTF_Domain {

	constexpr unsigned int RPTF_OrderSize		= 5;

		constexpr unsigned int RPTF_TestOrder			= 0;
		constexpr unsigned int RPTF_AimOrder			= 1;
		constexpr unsigned int RPTF_ParameterPackage	= 2;
		constexpr unsigned int RPTF_AimParameter		= 3;
		constexpr unsigned int RPTF_TestNumber			= 4;
	}

	bool SMFRMFRecursionParameterTestFunction(Element& Domain, Element& Range);

	extern Map SMFRMFRecursionParameterTest;

	namespace SMFRMF_RR_Domain{

	constexpr unsigned int RR_OrderSize		= 5;

		constexpr unsigned int RR_TestOrder			= 0;
		constexpr unsigned int RR_AimOrder			= 1;
		constexpr unsigned int RR_AimParameter		= 2;
		constexpr unsigned int RR_ParameterEnd		= 3;
		constexpr unsigned int RR_ParameterNumber	= 4;
	}

	bool SMFRMRecursionReturnFunction(Element& Domain, Element& Range);

	extern Map SMFRMRecursionReturn;

	namespace SMFRMF_PTF_Domain {
		
	constexpr unsigned int PTF_OrderSize = 5;

		constexpr unsigned int PTF_MatchAddress			= 0;
		constexpr unsigned int PTF_MapQuote				= 1;
		constexpr unsigned int PTF_MatchInformation		= 2;
		constexpr unsigned int PTF_ParameterPackage		= 3;
		constexpr unsigned int PTF_SolutionManager		= 4;
	}

	bool SMFRMFParameterTestFunction(Element& Domain, Element& Range);

	extern Map SMFRMFParameterTest;

	namespace SMFRMF_Domain {

	constexpr unsigned int SMFRMF_OrderSize		= 6;

		constexpr unsigned int SMFRMF_Floor					= 0;
		constexpr unsigned int SMFRMF_LastLevel				= 1;
		constexpr unsigned int SMFRMF_QuestionFlowMap		= 2;
		constexpr unsigned int SMFRMF_MatchInformation		= 3;
		constexpr unsigned int SMFRMF_ParameterPackage		= 4;
		constexpr unsigned int SMFRMF_Result				= 5;
	}

	bool SolutionMatchFactoryRecursionMatchFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchFactoryRecursionMatch;

	bool SolutionMatchFactoryMainFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchFactoryMain;

	bool ReleaseSolutionMatchFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchFactory;

	/*

	namespace SolutionMatchInformationOrder_Struct {
		constexpr unsigned int Solution							= 0;
		constexpr unsigned int SolutionAntecedentAddress		= 1;
		constexpr unsigned int SolutionAntecedentOrder			= 2;
	}

	bool SolutionMatchInformationOrderTest(Element& Ele, Set& S);

	extern Set SolutionMatchInformationOrder;

	bool NewSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map NewSolutionMatchInformationOrder;

	bool ReleaseSolutionMatchInformationOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionMatchInformationOrder;
	
	*/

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