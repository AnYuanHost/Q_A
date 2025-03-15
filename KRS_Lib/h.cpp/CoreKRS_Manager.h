#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	namespace CoreKRSObject_Struct {
		constexpr unsigned int CoreKRSObject_SuperIndex			= 0;
		constexpr unsigned int CoreKRSObject_Dll				= 1;
		constexpr unsigned int CoreKRSObject_Dictionaries		= 2;
		constexpr unsigned int CoreKRSObject_SubEES				= 3;
	}

	bool CoreKRSObjectTest(Element& Ele, Set& S);

	extern Set CoreKRSObject;

	bool NewCoreKRSObjectFunction(Element& Domain, Element& Range);
	
	extern Map NewCoreKRSObject;

	bool SetCoreKRSObjectSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetCoreKRSObjectSuperIndex;

	bool SetCoreKRSObjectSubEESFunction(Element& Domain, Element& Range);

	extern Map SetCoreKRSObjectSubEES;

	bool ReleaseCoreKRSObjectFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSObject;

	namespace CoreKRSManager_Struct {
		constexpr unsigned int CoreKRS_Order			= 0;
		constexpr unsigned int CoreKRS_Parameter		= 1;
			constexpr unsigned int CoreKRS_PageSize			= 0;
			constexpr unsigned int CoreKRS_ExpandSize		= 1;
			constexpr unsigned int CoreKRS_RetainSize		= 2;
			constexpr unsigned int CoreKRS_End				= 3;
	}

	bool CoreKRSManagerTest(Element& Ele, Set& S);

	extern Set CoreKRSManager;

	bool NewCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map NewCoreKRSManager;

	bool ReleaseCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSManager;
}