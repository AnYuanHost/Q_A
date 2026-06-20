#include"WinFile.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"
#include<shlwapi.h>
#include<fstream>

#pragma comment(lib,"shlwapi.lib")

namespace Q_A {

	bool WindowsAddressTest(Element& Ele, Set& S)
	{
		return PathFileExistsA(Ele.KeySpace);
	}

	Set WindowsAddress(EmptyElement, WindowsAddressTest);

	bool NewBaseFileAddressElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = 27;
		Range.KeySpace = new char[27];
		char midString[] = "../../Txt/WinFileBase.txt";
		for (unsigned int midI = 0; midI < 27; midI++) {
			Range.KeySpace[midI] = midString[midI];
		}
		return true;
	}

	Map NewBaseFileAddressElement(&NullElementSet, &NullElementSet, NewBaseFileAddressElementFunction);

}