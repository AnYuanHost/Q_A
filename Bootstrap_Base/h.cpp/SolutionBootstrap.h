#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	/*

	namespace BootstrapCaptureDictionaries_Struct {
		constexpr unsigned int BootstrapCapture_Order			= 0;
			//Index
				constexpr unsigned int BootstrapCapture_SuperIndex		= 0;
				constexpr unsigned int BootstrapCapture_Dictionaries	= 1;
		constexpr unsigned int BootstrapCapture_Parameter		= 1;
			constexpr unsigned int BootstrapCapture_Number			= 0;
	}

	bool BootstrapCaptureDictionariesTest(Element& Ele, Set& S);

	extern Set BootstrapCaptureDictionaries;

	bool NewBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapCaptureDictionaries;

	bool LoginBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginBootstrapCaptureDictionaries;

	bool LogoutBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map LogoutBootstrapCaptureDictionaries;

	bool SelectBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectBootstrapCaptureDictionaries;

	bool SelectAllBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectAllBootstrapCaptureDictionaries;

	bool ReleaseBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapCaptureDictionaries;

	bool BootstrapCaptureOutTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapCaptureOutTest;

	*/

	namespace BootstrapSolutionDictionariesManager_Struct {
		constexpr unsigned int BSDM_Order			= 0;
		constexpr unsigned int BSDM_Parameter		= 1;
			constexpr unsigned int BSDM_End			= 0;
			constexpr unsigned int BSDM_PageSize		= 1;
			constexpr unsigned int BSDM_ExpandSize		= 2;
			constexpr unsigned int BSDM_RetainSize		= 3;
			constexpr unsigned int BSDM_EmptyNumber	= 4;

		constexpr unsigned int BSDM_OrderSize		= 3;
			constexpr unsigned int BSDM_DictionariesSuperIndex		= 0;
			constexpr unsigned int BSDM_Dictionaries				= 1;
			constexpr unsigned int BSDM_DictionariesMap			= 2;
				constexpr unsigned int BSDMDM_Read					= 0;
				constexpr unsigned int BSDMDM_NewAddress			= 1;
				constexpr unsigned int BSDMDM_NextAddress			= 2;
				constexpr unsigned int BSDMDM_ReleaseAddress		= 3;
				constexpr unsigned int BSDMDM_OutTest				= 4;
				constexpr unsigned int BSDMDM_Release				= 5;
	}

	bool BootstrapSolutionDictionariesManagerTest(Element& Ele, Set& S);

	extern Set BootstrapSolutionDictionariesManager;

	bool NewBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapSolutionDictionariesManager;

	bool SelectBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map SelectBootstrapSolutionDictionariesManager;

	bool LoginBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map LoginBootstrapSolutionDictionariesManager;

	bool LogoutBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutBootstrapSolutionDictionariesManager;

	bool ReadBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReadBootstrapSolutionDictionariesManagerDictionaries;

	bool SetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map SetBootstrapSolutionDictionariesManagerDictionaries;

	bool GetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map GetBootstrapSolutionDictionariesManagerDictionaries;

	bool ReadBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map ReadBootstrapSolutionDictionariesManagerDictionariesMap;

	bool SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map SetBootstrapSolutionDictionariesManagerDictionariesMap;

	bool GetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map GetBootstrapSolutionDictionariesManagerDictionariesMap;

	bool SortBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map SortBootstrapSolutionDictionariesManager;

	bool DefragmentBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map DefragmentBootstrapSolutionDictionariesManager;

	bool RetainBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map RetainBootstrapSolutionDictionariesManager;

	bool ReleaseBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapSolutionDictionariesManager;

	namespace BootstrapSDMLoginoutDictionaries_Struct {
		constexpr unsigned int BSDMLD_Order			= 0;
		constexpr unsigned int BSDMLD_Parameter		= 1;
			constexpr unsigned int BSDMLD_PageSize			= 0;
			constexpr unsigned int BSDMLD_ExpandSize		= 1;
			constexpr unsigned int BSDMLD_End				= 2;

		constexpr unsigned int BSDMLD_OrderSize		= 3;
			constexpr unsigned int BSDMLD_SuperIndex		= 0;
			constexpr unsigned int BSDMLD_Dictionaries		= 1;
			constexpr unsigned int BSDMLD_DictionariesMap	= 2;
	}

	bool BootstrapSDMLoginoutDictionariesTest(Element& Ele, Set& S);

	extern Set BootstrapSDMLoginoutDictionaries;

	bool NewBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapSDMLoginoutDictionaries;

	bool LoginBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginBootstrapSDMLoginoutDictionaries;

	bool ZeroBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map ZeroBootstrapSDMLoginoutDictionaries;

	bool ReleaseBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapSDMLoginoutDictionaries;

	bool BootstrapSDMLoginoutDictionariesLoginFunction(Element& Domain, Element& Range);

	extern Map BootstrapSDMLoginoutDictionariesLogin;

	bool BootstrapSDMLoginoutDictionariesLogoutFunction(Element& Domain, Element& Range);

	extern Map BootstrapSDMLoginoutDictionariesLogout;

	namespace BootstrapBranchControl_Code {
		constexpr unsigned int BBC_Normal			= 0;
		constexpr unsigned int BBC_Login			= 1;
		constexpr unsigned int BBC_Logout			= 2;
		constexpr unsigned int BBC_Defragment		= 3;
		constexpr unsigned int BBC_Release		= 4;
	}

	bool BootstrapBranchControlNormalTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlNormalTest;

	bool BootstrapBranchControlLoginTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlLoginTest;

	bool BootstrapBranchControlLogoutTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlLogoutTest;

	bool BootstrapBranchControlDefragmentTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlDefragmentTest;

	bool BootstrapBranchControlReleaseTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlReleaseTest;

	namespace BootstrapContext_SuperIndexCode {

	}

	extern Element BootstrapInspireMapInformation;

	bool InitializeBootstrapInspireMapInformationFunction(Element& Domain, Element& Range);

	extern Map InitializeBootstrapInspireMapInformation;

	bool ReleaseBootstrapInspireMapInformationFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapInspireMapInformation;

	bool BootstrapCatchInspireFunction(Element& Domain, Element& Range);

	extern Map BootstrapCatchInspire;

	bool BootstrapConstructSolutionFunction(Element& Domain, Element& Range);

	extern Map BootstrapConstructSolution;

	namespace IntentionalityCreater {
		bool FstreamReadInformationStructInformationFunction(Element& Domain, Element& Range);

		extern Map FstreamReadInformationStructInformation;

		bool FstreamReadInformationSubEESInformationFunction(Element& Domain, Element& Range);

		extern Map FstreamReadInformationSubEESInformation;

		bool BootstrapFstreamReadInformationInformationFunction(Element& Domain, Element& Range);

		extern Map BootstrapFstreamReadInformationInformation;

		bool CreateIntentionality_SBIIAOIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIIAOI;

		bool CreateIntentionality_SBCNMIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNMI;

		bool CreateIntentionality_SBCNSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNSI;

		bool CreateIntentionality_SBCNIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNII;

		bool CreateIntentionality_SBCNILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNILI;

		bool CreateIntentionality_SBILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILI;

		bool CreateIntentionality_SBIAOIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIAOI;

		bool RecursionFstreamGetInformationStructFunction(Element& Domain, Element& Range);

		extern Map RecursionFstreamGetInformationStruct;

		bool RecursionPutInformationStructStreamFunction(Element& Domain, Element& Range);

		extern Map RecursionPutInformationStructStream;

		bool CreateIntentionality_SBCNISIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNISI;

		bool CreateIntentionality_SBCNISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNISEESI;

		bool CreateIntentionality_SBCNIIIFunction(Element& Doamin, Element& Range);

		extern Map CreateIntentionality_SBCNIII;

		bool CreateIntentionality_SBILSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILSI;

		bool CreateIntentionality_SBILSEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILSEESI;

		bool CreateIntentionality_SBILIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILII;

		bool CreateIntentionality_SBICNMIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNMI;

		bool CreateIntentionality_SBICNSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNSI;

		bool CreateIntentionality_SBICNIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNII;

		bool CreateIntentionality_SBICNILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNILI;

		bool CreateIntentionality_SBICNISIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNISI;

		bool CreateIntentionality_SBICNISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNISEESI;

		bool CreateIntentionality_SBICNIIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNIII;

		bool CreateIntentionality_SBIILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIILI;

		bool CreateIntentionality_SBIILSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIILSI;

		bool CreateIntentionality_SBIILSEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIILSEESI;

		bool CreateIntentionality_SBIILIIFunction(Element& Domain, Element& Range);
		
		extern Map CreateIntentionality_SBIILII;

		bool CreateIntentionality_SBRIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRI;

		bool CreateIntentionality_SBRISIFunction(Element & Domain, Element & Range);

		extern Map CreateIntentionality_SBRISI;

		bool CreateIntentionality_SBRISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRISEESI;

		bool CreateIntentionality_SBRIIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRIII;

		bool CreateIntentionality_SBRLIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRLI;

		bool CreateIntentionality_SBRLISIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRLISI;

		bool CreateIntentionality_SBRLISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRLISEESI;

		bool CreateIntentionality_SBRLIIIFunction(Element& Domain, Element& Range);
		
		extern Map CreateIntentionality_SBRLIII;

		// Plugin-private knowledge-base object dictionary (ISID): records the plugin
		// object super-index range, persisted as the BootstrapSIID intentionality object.
		bool CreateBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

		extern Map CreateBootstrapIntentionalitySuperIndexDictionaries;

		// Load: read the dictionary object -> ISID structure (for CoreKRSManager mount).
		bool OpenBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

		extern Map OpenBootstrapIntentionalitySuperIndexDictionaries;
	}

	namespace IntentionalityKnowledge_Test {
		bool CreateSolutionBootstrapKnowledgeFunction(Element& Domain, Element& Range);

		extern Map CreateSolutionBootstrapKnowledge;
	}

	namespace Code_Test {
		bool SolutionBootstrapBaseTestFunction(Element& Domain, Element& Range);

		extern Map SolutionBootstrapBaseTest;
	}
}