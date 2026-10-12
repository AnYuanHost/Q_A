#include"WinCoreKRS_Manager.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"
#include"CoreKRS_Manager.h"
#include<Windows.h>

namespace Q_A {
	using namespace CoreKRSObject_Struct;

	bool OpenCoreKRSObjectDllFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(Range, CoreKRSObject_Dll).KeySpace = (char*)LoadLibrary((LPCWSTR)Domain.KeySpace);

		return true;
	}

	Map OpenCoreKRSObjectDll(&StreamSet, &CoreKRSObject, OpenCoreKRSObjectDllFunction);

	bool CloseCoreKRSObjectDllFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Range, CoreKRSObject_Dll).KeySpace == nullptr) {
			return true;
		}
		else {
			FreeLibrary((HMODULE)GetEleOrder(Range, CoreKRSObject_Dll).KeySpace);
		}

		return true;
	}

	Map CloseCoreKRSObjectDll(&NullElementSet, &CoreKRSObject, CloseCoreKRSObjectDllFunction);

	bool ReadDictionariesCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = GetEleOrderSize(Domain);

		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CoreKRSObject_Dictionaries));

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI += 2) {
			CopyElementFunction(GetEleOrder(Domain, midI), GetEleOrder(GetEleOrder(Range, CoreKRSObject_Dictionaries), midI));

			GetEleOrder(GetEleOrder(Range, CoreKRSObject_Dictionaries), midI | 0x1).KeySpace = (char*)GetProcAddress((HMODULE)GetEleOrder(Range, CoreKRSObject_Dll).KeySpace, GetEleOrder(Domain, midI | 0x1).KeySpace);
		}

		return true;
	}

	Map ReadDictionariesCoreKRSObject(&ElementOrderSet, &CoreKRSObject, ReadDictionariesCoreKRSObjectFunction);
}