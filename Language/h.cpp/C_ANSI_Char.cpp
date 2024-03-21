#include"C_ANSI_Char.h"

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

	bool COperationANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(char)) {
			switch (GetCharElement(Ele)) {
			case '+':
			case '-':
			case '*':
			case '/':
			case '&':
			case '%':
			case '^':
			case '>':
			case '<':
			case '!':
			case '~':
			case '|':
				return true;
			}
		}
		return false;
	}

	Set CPoerationANSISet(EmptyElement, COperationANSISetTest);

	bool LowercaseAlphabetANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(char)) {
			return GetCharElement(Ele) >= 'a' && GetCharElement(Ele) <= 'z';
		}
		return false;
	}

	Set LowercaseAlpgabetANSISet(EmptyElement, LowercaseAlphabetANSISetTest);

	bool CapitalAlphabetANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(char)) {
			return GetCharElement(Ele) >= 'A' && GetCharElement(Ele) <= 'Z';
		}
		return false;
	}

	Set CapitalAlphabetANSISet(EmptyElement, CapitalAlphabetANSISetTest);

	bool CBoundaryCharacterANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(char)) {
			switch (GetCharElement(Ele)) {
			case '(':
			case ')':
			case '[':
			case ']':
			case '{':
			case '}':
			case ';':
			case '.':
			case '-':
			case '\\':
				return true;
			}
		}
		return false;
	}

	Set CBoundaryCharacterANSISet(EmptyElement, CBoundaryCharacterANSISetTest);

	bool CBlankCharacterANSISetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(char)) {
			switch (GetCharElement(Ele)) {
			case ' ':
			case '\t':
				return true;
			}
		}
		return false;
	}

	Set CBlankCharacterANSISet(EmptyElement, CBlankCharacterANSISetTest);

	bool BelongToCharOrderSetTestFunction(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(char)) {
			if (S.SetParameter.Size == 0) {
				return false;
			}
			unsigned int Number = S.SetParameter.Size;
			for (unsigned int midI = 0; midI < Number; midI++) {
				if (Ele.KeySpace[midI] == S.SetParameter.KeySpace[midI]) {
					return true;
				}
			}
		}
		return false;
	}

	bool BelongToCharOrderSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Set)) {
			return GetSetElement(Ele).TestFunction == BelongToCharOrderSetTestFunction;
		}
		return false;
	}

	Set BelongToCharOrderSet(EmptyElement, BelongToCharOrderSetTest);
}