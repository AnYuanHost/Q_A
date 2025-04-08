#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"
#include<iostream>
#include<stdlib.h>

namespace Q_A{
	
	bool CMDGetLineFunction(Element& Domain, Element& Range);
	
	extern Map CMDGetLine;

	bool CMDPutLineFunction(Element& Domain, Element& Range);

	extern Map CMDPutLine;

	bool CMDPutHelloWorldFunction(Element& Domain, Element& Range);

	extern Map CMDPutHelloWorld;

}