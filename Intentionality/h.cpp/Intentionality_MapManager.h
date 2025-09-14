#pragma once
#include"E_S_M\h.cpp\All_E_S_M.h"

namespace Q_A {
	namespace IntentionalityMapManager_Struct {
		constexpr unsigned int IMM_DllElement		= 0;
		constexpr unsigned int IMM_Order			= 1;
		constexpr unsigned int IMM_Parameter		= 2;
			constexpr unsigned int IMM_End				= 0;

		constexpr unsigned int IMM_OrderSize		= 2;
			constexpr unsigned int IMM_Information		= 0;
	}

	bool IntentionalityMapManagerTest(Element& Ele, Set& S);

	extern Set IntentionalityMapManager;

	bool NewIntentionalityMapManagerFunction(Element& Domain, Element& Range);

	extern Map NewIntentionalityMapManager;

	bool ReleaseIntentionalityMapManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalityMapManager;
}