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
	#define		EleEnvPageRatain		4
	}

	bool ElementEnvironmentSetTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentSet;

	bool NewElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironment;

	bool ElementEnvironmentSetSuperIndexFunction(Element& Domain, Element& Range);

	extern Map ElementEnvironmentSetSuperIndex;

	bool ElementEnvironmentGetSuperIndexFunction(Element& Domain, Element& Range);

	extern Map ElemntEnvironmentGetSuperIndex;

	bool ElementEnvironmentAddSpaceFunction(Element& Domain, Element& Range);

	extern Map ElementEnvironmentAddSpace;

	bool ElementEnvironmentGetElementFunction(Element& Domain, Element& Range);
	
	extern Map ElementEnvironmentGetElement;

	bool ElementEnvironmentPutElementFunction(Element& Domain, Element& Range);

	extern Map ElementEnvironmentPutElement;

	bool ElementEnvironmentRatainFunction(Element& Domain, Element& Range);
	
	extern Map ElementEnvironmentRatain;

	namespace Code_Test {
		bool NewElementEnvironmentTestFunction(Element& Domain, Element& Range);

		extern Map NewElementEnvironmentTest;
	}
}