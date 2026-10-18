#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	namespace CoreKRSDictionaries_Struct {
		constexpr unsigned int CoreKRSD_Order			= 0;
		constexpr unsigned int CoreKRSD_Parameter		= 1;
			constexpr unsigned int CoreKRSD_PageSize		= 0;
			constexpr unsigned int CoreKRSD_End				= 1;
			constexpr unsigned int CoreKRSD_ExpandSize		= 2;
			constexpr unsigned int CoreKRSD_RetainSize		= 3;

		constexpr unsigned int CoreKRSD_OrderSize		= 1;
			constexpr unsigned int CoreKRSD_SuperIndex		= 0;
	}

	bool CoreKRSDictionariesTest(Element& Ele, Set& S);

	extern Set CoreKRSDictionaries;

	bool NewCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewCoreKRSDictionaries;

	bool LoginCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginCoreKRSDictionaries;

	bool LogoutCoreKRSDictionariesFunction(Element& Doamin, Element& Range);

	extern Map LogoutCoreKRSDictionaries;

	bool DefragmentCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map DefragmentCoreKRSDictionaries;

	bool SortCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map SortCoreKRSDictionaries;

	bool CoreKRSDictionariesToDataFunction(Element& Domain, Element& Range);

	extern Map CoreKRSDictionariesToData;

	bool DataToCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map DataToCoreKRSDictionaries;

	bool ReleaseCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSDictionaries;

	namespace CoreKRSManager_Struct {
		constexpr unsigned int CoreKRSM_Order			= 0;
		constexpr unsigned int CoreKRSM_Parameter		= 1;
			constexpr unsigned int CoreKRSM_End				= 0;
			constexpr unsigned int CoreKRSM_PageSize		= 1;
			constexpr unsigned int CoreKRSM_ExpandSize		= 2;
			constexpr unsigned int CoreKRSM_RetainSize		= 3;
			constexpr unsigned int CoreKRSM_EmptyNumber		= 4;
		
		constexpr unsigned int CoreKRSM_OrderSize		= 3;
			constexpr unsigned int CoreKRSM_SuperIndex		= 0;
			constexpr unsigned int CoreKRSM_Dll				= 1;
			constexpr unsigned int CoreKRSM_KRSDictionaries	= 2;	
	}

	bool CoreKRSManagerTest(Element& Ele, Set& S);

	extern Set CoreKRSManager;

	bool NewCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map NewCoreKRSManager;

	bool DictionariesConstructCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map DictionariesConstructCoreKRSManager;

	bool LoginCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map LoginCoreKRSManager;

	bool LogoutCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutCoreKRSManager;

	bool SelectCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map SelectCoreKRSManager;

	bool SortCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map SortCoreKRSManager;

	bool DefragmentCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map DefragmentCoreKRSManager;

	bool ReadCoreKRSManagerDllFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSManagerDll;

	bool GetCoreKRSManagerDllFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSManagerDll;

	bool PutCoreKRSManagerDllFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSManagerDll;

	bool ReadCoreKRSManagerUMapFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSManagerUMap;

	bool GetCoreKRSManagerUMapFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSManagerUMap;

	bool PutCoreKRSManagerUMapFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSManagerUMap;

	bool ReleaseCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSManager;

}