#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	namespace AddressCreater_Struct {
		constexpr unsigned int BaseAddress		= 0;
	}

	bool AddressCreaterTest(Element& Ele, Set& S);

	extern Set AddressCreater;

	bool NewAddressCreaterFunction(Element& Domain, Element& Range);

	extern Map NewAddressCreater;

	bool SetAddressCreaterBaseAddressFunction(Element& Domain, Element& Range);

	extern Map SetAddressCreaterBaseAddress;

	bool AddressCreaterCreateFunction(Element& Domain, Element& Range);

	extern Map AddressCreaterCreate;

	bool ReleaseAddressCreaterFunction(Element& Domain, Element& Range);

	extern Map ReleaseAddressCreater;
}