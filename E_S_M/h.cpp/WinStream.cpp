#include"WinStream.h"

namespace Q_A {

	bool StreamConsoleGetFunction(Element& Domain, Element& Range)
	{
		std::string midString;
		std::cin >> midString;
		if (Range.Size) {
			delete[] Range.KeySpace;
		}
		Range.Size = (unsigned int)midString.size();;
		Range.KeySpace = new char[Range.Size];
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Range.KeySpace[midI] = midString[midI];
		}
		return false;
	}

	Map StreamConsoleGet(&NullElementSet, &StreamSet, StreamConsoleGetFunction);
}