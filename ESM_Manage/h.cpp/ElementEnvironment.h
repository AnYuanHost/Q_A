#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include "../../Math/h.cpp/All_Math.h"

#include<fstream>
#include<iostream>

namespace Q_A {

	extern Element ElementEnvironment_Root;

	namespace ElementEnvironment {
constexpr unsigned int EleEnvSuperIndex		=		0;
constexpr unsigned int EleEnvOrder			=		1;
constexpr unsigned int EleEnvParameter		=		2;
	constexpr unsigned int EleEnvPageSize		=		0;
	constexpr unsigned int EleEnvPageEnd		=		1;
	constexpr unsigned int EleEnvEnd			=		2;
	constexpr unsigned int EleEnvPageExpand		=		3;
	constexpr unsigned int EleEnvPageRetain		=		4;
	}

	bool ElementEnvironmentSetTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentSet;

	bool NewElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironment;

	bool ElementEnvironmentSetSuperIndexFunction(Element& Domain, Element& Range);

	extern Map ElementEnvironmentSetSuperIndex;

	bool ElementEnvironmentGetSuperIndexFunction(Element& Domain, Element& Range);

	extern Map ElemntEnvironmentGetSuperIndex;

	bool ElementEnvironmentExpandFunction(Element& Domain, Element& Range);

	extern Map ElementEnvironmentExpand;

	bool ElementEnvironmentGetElementFunction(Element& Domain, Element& Range);
	
	extern Map ElementEnvironmentGetElement;

	bool ElementEnvironmentPutElementFunction(Element& Domain, Element& Range);

	extern Map ElementEnvironmentPutElement;

	bool ElementEnvironmentRetainFunction(Element& Domain, Element& Range);
	
	extern Map ElementEnvironmentRetain;

	bool ElementEnvironmentNextAddressFunction(Element& Domain, Element& Range);

	extern Map ElementEnvrionmentNextAddress;

	bool ReleaseElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map ReleaseElementEnvironment;

	namespace Code_Test {
		bool NewElementEnvironmentTestFunction(Element& Domain, Element& Range);

		extern Map NewElementEnvironmentTest;

		bool ElementEnvironmentExpandTestFunction(Element& Domain, Element& Range);

		extern Map ElementEnvironmentExpandTest;

		bool ReleaseElementEnvironmentTestFunction(Element& Domain, Element& Range);

		extern Map ReleaseElementEnvironmentTest;

		bool EleEnvTotalTestFunction(Element& Domain, Element& Range);

		extern Map EleEnvTotalTest;
	}
}