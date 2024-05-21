#include"Expression_WinFile.h"

namespace Q_A {
	bool WinFileGetExpressionStructFunction(Element& Domain, Element& Range)
	{
		Element SubExpressionNumber(sizeof(unsigned int), new char[sizeof(unsigned int)]);

		GetElementFromFstreamFunction(Domain, SubExpressionNumber);

		NewExpressionFunction(SubExpressionNumber, Range);

		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 1));
		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 2));

		for (unsigned int midI = 0; midI < GetUIntElement(SubExpressionNumber); midI++) {
			WinFileGetExpressionStructFunction(Domain, GetEleOrder(GetEleOrder(Range, 0), midI));
		}

		return true;
	}

	Map WinFileGetExpressionStruct(&FstreamSet, &NullElementSet, WinFileGetExpressionStructFunction);

	bool WinFilePutExpressionStructFunction(Element& Domain, Element& Range)
	{
		Element SubExpressionNumber(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		GetUIntElement(SubExpressionNumber) = GetEleOrder(Domain, 0).Size / sizeof(Element);
		PutElementToFstreamFunction(SubExpressionNumber, Range);
		PutElementToFstreamFunction(GetEleOrder(Domain, 1), Range);
		PutElementToFstreamFunction(GetEleOrder(Domain, 2), Range);
		for (unsigned int midI = 0; midI < GetUIntElement(SubExpressionNumber); midI++) {
			WinFilePutExpressionStructFunction(GetEleOrder(GetEleOrder(Domain, 0), midI), Range);
		}

		ReleaseElementFunction(EmptyElement, SubExpressionNumber);

		return true;
	}

	Map WinFilePutExpressionStruct(&ExpressionIndexPair, &FstreamSet, WinFilePutExpressionStructFunction);
}