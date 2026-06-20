#include"CMD_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"
#include<iostream>

namespace Q_A {
	bool CMDGetLineFunction(Element& Domain, Element& Range)
	{
		getline(std::cin,GetStringElement(Range));
		return true;
	}

	Map CMDGetLine(&NullElementSet, &StringSet, CMDGetLineFunction);

	bool CMDPutLineFunction(Element& Domain, Element& Range)
	{
		std::cout << GetStringElement(Domain);
		return true;
	}


	Map CMDPutLine(&StringSet, &NullElementSet, CMDPutLineFunction);

	bool CMDPutHelloWorldFunction(Element& Domain, Element& Range)
	{
		std::cout << "Hello World\n";
		return true;
	}

	Map CMDPutHelloWorld(&NullElementSet, &NullElementSet, CMDPutHelloWorldFunction);
}