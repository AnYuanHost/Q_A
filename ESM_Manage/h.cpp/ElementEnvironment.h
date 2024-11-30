#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include "../../Math/h.cpp/All_Math.h"

namespace Q_A {

	extern Element ElementEnvironment_Root;

	namespace ElementEnvironment {
#define		EleEnvSuperIndex		0
#define		EleEnvOrder				1
#define		EleEnvParameter			2
	#define		EleEnvPageSize			0
	#define		EleEnvPageEnd			1
	#define		EleEnvEnd				2
	#define		EleEnvPageExpand		3
	#define		EleEnvPageRetain		4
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