#include"Math_Language.h"

namespace Q_A {
	bool DecimalCharANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size != sizeof(char)) {
			return false;
		}
		if (GetCharElement(Ele) >= '0' && GetCharElement(Ele) <= '9') {
			return true;
		}
		return false;
	}

	Set DecimalCharANSISet(EmptyElement, DecimalCharANSISetTest);

	bool DecimalCharToIntFun(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetCharElement(Domain) - '0';
	}

	Map DecimalCharToInt(&DecimalCharANSISet, &IntSet, DecimalCharToIntFun);

	bool FourOperationANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size != sizeof(char)) {
			return false;
		}
		switch (GetCharElement(Ele)) {
		case '+':
		case '-':
		case '*':
		case '/':
			return true;
		}
		return false;
	}

	Set FourOperationANSISet(EmptyElement, FourOperationANSISetTest);
}