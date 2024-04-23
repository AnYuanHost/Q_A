#include"Expression&WinFile.h"

namespace Q_A {
	bool WinFileGetExpressionStructFunction(Element& Domain, Element& Range)
	{
		Element midElementNode;
		Element midMapElement;
		Element SubExpressionNumber(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		Element midName;
		Element midSuperIndex;
		std::fstream* In = (std::fstream*)Domain.KeySpace;

		GetElementFromFstreamFunction(Domain, SubExpressionNumber);
		NewExpressionFunction(SubExpressionNumber, Range);
		GetStreamFromFstreamFunction(Domain, midName);


		return true;
	}

	Map WinFileGetExpressionStruct(&FstreamSet, &NullElementSet, WinFileGetExpressionStructFunction);

	bool WinFilePutExpressionStructFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map WinFilePutExpressionStruct(&ExpressionSet, &FstreamSet, WinFilePutExpressionStructFunction);
}