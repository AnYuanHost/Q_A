#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {

	bool AddressCreaterTest(Element& Ele, Set& S);

	extern Set AddressCreater;

	bool AddressCreaterTransformFunction(Element& Domain, Element& Range);

	extern Map AddressCreaterTransform;

	bool ReleaseAddressCreaterFunction(Element& Domain, Element& Range);

	extern Map ReleaseAddressCreater;

	namespace AddressCreaterManager_Struct {
		constexpr unsigned int ACM_BaseAddress	= 0;
	}

	bool AddressCreaterManagerTest(Element& Ele, Set& S);

	extern Set AddressCreaterManager;

	bool NewAddressCreaterManagerFunction(Element& Domain, Element& Range);

	extern Map NewAddressCreaterManager;

	bool SetAddressCreaterManagerBaseAddressFunction(Element& Domain, Element& Range);

	extern Map SetAddressCreaterManagerBaseAddress;

	bool ReleaseAddressCreaterManagerFunction(Element& Domain, Element& Range);
	
	extern Map ReleaseAddressCreaterManager;

	bool NextAddressCreaterManagerFunction(Element& Domain, Element& Range);

	extern Map NextAddressCreaterManager;
}