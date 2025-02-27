#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"
#include<shlwapi.h>
#include<fstream>

#pragma comment(lib,"shlwapi.lib")

namespace Q_A{

	bool WindowsAddressTest(Element& Ele, Set& S);
	
	extern Set WindowsAddress;

	bool NewBaseFileAddressElementFunction(Element& Domain, Element& Range);

	extern Map NewBaseFileAddressElement;
}