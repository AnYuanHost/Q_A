#include"Expression_WinFile.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/Expression_Base.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Language_IO/h.cpp/All_Language_IO.h"

namespace Q_A {
	bool WinFileGetExpressionSuperIndexFunction(Element& Domain, Element& Range)
	{
		Element SubExpressionNumber(sizeof(unsigned int), new char[sizeof(unsigned int)]);

		GetElementFromFstreamFunction(Domain, SubExpressionNumber);

		NewExpressionFunction(SubExpressionNumber, Range);

		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 1));
		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 2));

		for (unsigned int midI = 0; midI < GetUIntElement(SubExpressionNumber); midI++) {
			WinFileGetExpressionSuperIndexFunction(Domain, GetEleOrder(GetEleOrder(Range, 0), midI));
		}

		return true;
	}

	Map WinFileGetExpressionSuperIndex(&FstreamSet, &NullElementSet, WinFileGetExpressionSuperIndexFunction);

	bool WinFilePutExpressionSuperIndexFunction(Element& Domain, Element& Range)
	{
		Element SubExpressionNumber(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		GetUIntElement(SubExpressionNumber) = GetEleOrder(Domain, 0).Size / sizeof(Element);
		PutElementToFstreamFunction(SubExpressionNumber, Range);
		PutElementToFstreamFunction(GetEleOrder(Domain, 1), Range);
		PutElementToFstreamFunction(GetEleOrder(Domain, 2), Range);
		for (unsigned int midI = 0; midI < GetUIntElement(SubExpressionNumber); midI++) {
			WinFilePutExpressionSuperIndexFunction(GetEleOrder(GetEleOrder(Domain, 0), midI), Range);
		}

		return true;
	}

	Map WinFilePutExpressionSuperIndex(&ExpressionIndexPair, &FstreamSet, WinFilePutExpressionSuperIndexFunction);

	bool WinFileGetExpressionStreamFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}

		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		WinFileGetUIntFunction(Domain, midUInt);
		UIntNewElementOrderFunction(midUInt, GetEleOrder(Range,0));

		WinFileGetStringFunction(Domain, GetEleOrder(Range, 1));
		WinFileGetStringFunction(Domain, GetEleOrder(Range, 2));

		for (unsigned int midI = 0; midI < GetUIntElement(midUInt); midI++) {
			if (!WinFileGetExpressionStreamFunction(Domain, GetEleOrder(GetEleOrder(Range, 0), midI))) {
				return false;
			}
		}

		return true;
	}

	Map WinFileGetExpressionStream(&FstreamSet, &NullElementSet, WinFileGetExpressionStreamFunction);

	bool WinFilePutExpressionStreamFunction(Element& Domain, Element& Range)
	{
		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		GetUIntElement(midUInt) = GetEleOrder(Domain, 0).Size / sizeof(Element);
		WinFilePutUIntFunction(midUInt, Range);

		WinFilePutSpaceFunction(EmptyElement, Range);
		WinFilePutStringFunction(GetEleOrder(Domain, 1), Range);
		WinFilePutSpaceFunction(EmptyElement, Range);
		WinFilePutStringFunction(GetEleOrder(Domain, 2), Range);
		WinFilePutSpaceFunction(EmptyElement, Range);

		for (unsigned int midI = 0; midI < GetUIntElement(midUInt); midI++) {
			WinFilePutExpressionStreamFunction(GetEleOrder(GetEleOrder(Domain, 0), midI), GetEleOrder(GetEleOrder(Range, 0), midI));
		}

		return true;
	}

	Map WinFilePutExpressionStream(&ExpressionStreamNode, &FstreamSet, WinFilePutExpressionStreamFunction);
}