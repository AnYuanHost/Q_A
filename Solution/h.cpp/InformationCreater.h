#pragma once
#include"E_S_M\h.cpp\All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"

namespace Q_A {
	namespace ContextDictionaries_Struct {
		constexpr unsigned int CD_Order				= 0;
		constexpr unsigned int CD_Parameter			= 1;
			constexpr unsigned int CD_PageSize			= 0;
			constexpr unsigned int CD_End				= 1;
			constexpr unsigned int CD_ExpandSize		= 2;
			constexpr unsigned int CD_RetainSize		= 3;

		constexpr unsigned int CD_OrderSize			= 1;
			constexpr unsigned int CD_Information		= 0;
	}

	bool ContextDictionariesTest(Element& Ele, Set& S);

	extern Set ContextDictionaries;

	bool NewContextDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewContextDictionaries;

	bool ReleaseContextDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseContextDictionaries;

	namespace ContextActiveDictionaries_Struct {
		constexpr unsigned int CAD_Order			= 0;
		constexpr unsigned int CAD_Parameter		= 1;
			constexpr unsigned int CAD_End				= 0;

		constexpr unsigned int CAD_OrderSize		= 2;
			constexpr unsigned int CAD_Information		= 0;
			constexpr unsigned int CAD_SuperIndex		= 1;
	}

	bool ContextActiveDictionariesTest(Element& Ele, Set& S);

	extern Set ContextActiveDictionaries;

	bool NewContextActiveDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewContextActiveDictionaries;

	bool ReleaseContextActiveDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseContextActiveDictionaries;
}