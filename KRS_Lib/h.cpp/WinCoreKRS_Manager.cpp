#include"WinCoreKRS_Manager.h"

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
		return true;
	}

	Map ReadDictionariesCoreKKRSObject(&ElementOrderSet, &CoreKRSObject, ReadDictionariesCoreKRSObjectFunction);
}