#include"C_ANSI_Char.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	bool DecimalCharANSISetTest(Element& Ele, Set& S)
	{
		if (CharSetTest(Ele, CharSet)) {
			if (GetCharElement(Ele) >= '0' && GetCharElement(Ele) <= '9') {
				return true;
			}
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
		if (CharSetTest(Ele, CharSet)) {
			switch (GetCharElement(Ele)) {
			case '+':
			case '-':
			case '*':
			case '/':
				return true;
			}
		}
		return false;
	}

	Set FourOperationANSISet(EmptyElement, FourOperationANSISetTest);

	bool COperationANSISetTest(Element& Ele, Set& S)
	{
		if (CharSetTest(Ele,CharSet)) {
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

	Set COperationANSISet(EmptyElement, COperationANSISetTest);

	bool LowercaseAlphabetANSISetTest(Element& Ele, Set& S)
	{
		if (CharSetTest(Ele,CharSet)) {
			return GetCharElement(Ele) >= 'a' && GetCharElement(Ele) <= 'z';
		}
		return false;
	}

	Set LowercaseAlphabetANSISet(EmptyElement, LowercaseAlphabetANSISetTest);

	bool CapitalAlphabetANSISetTest(Element& Ele, Set& S)
	{
		if (CharSetTest(Ele,CharSet)) {
			return GetCharElement(Ele) >= 'A' && GetCharElement(Ele) <= 'Z';
		}
		return false;
	}

	Set CapitalAlphabetANSISet(EmptyElement, CapitalAlphabetANSISetTest);

	bool CBoundaryCharacterANSISetTest(Element& Ele, Set& S)
	{
		if (CharSetTest(Ele,CharSet)) {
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
		if (CharSetTest(Ele,CharSet)) {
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
		if (CharSetTest(Ele,CharSet)) {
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
		if (SetSetTest(Ele,SetSet)) {
			return GetSetElement(Ele).TestFunction == BelongToCharOrderSetTestFunction;
		}
		return false;
	}

	Set BelongToCharOrderSet(EmptyElement, BelongToCharOrderSetTest);
}