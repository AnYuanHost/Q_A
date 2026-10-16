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

	extern Map ReleaseCoreDictionaries;

}