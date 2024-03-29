#include"CMD_Base.h"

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
		return false;
	}

	Map CMDPutLine(&StringSet, &NullElementSet, CMDPutLineFunction);
}