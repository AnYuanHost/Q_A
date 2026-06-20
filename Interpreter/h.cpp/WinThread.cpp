#include"WinThread.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Code_Base.h"

namespace Q_A {
	DWORD __stdcall ActiveMapCreateThreadFunction(LPVOID lpParam)
	{
		return ActiveMapExecuteFunction(EmptyElement, *(Element*)lpParam);
	}

	bool CreateMapThreadFunction(Element& Domain, Element& Range)
	{
		return *((HANDLE*)Range.KeySpace) = CreateThread(NULL, 0, ActiveMapCreateThreadFunction, Domain.KeySpace, 0, NULL);
	}

	Map CreateMapThread(&ActiveMapSet, &PointerSet,CreateMapThreadFunction);

	bool ResumeMapThreadFunction(Element& Domain, Element& Range)
	{
		return ResumeThread(*(HANDLE*)Range.KeySpace);
	}

	Map ResumeMapThread(&NullElementSet, &PointerSet, ResumeMapThreadFunction);

	bool SuspendMapThreadFunction(Element& Doamin, Element& Range)
	{
		return SuspendThread(*(HANDLE*)Range.KeySpace);
	}

	Map SuspendMapThread(&NullElementSet, &PointerSet, SuspendMapThreadFunction);

	bool DeleteMapThreadFunction(Element& Domain, Element& Range)
	{
		delete *(HANDLE*)Range.KeySpace;
		return true;
	}

	Map DeleteMapThread(&NullElementSet, &PointerSet, DeleteMapThreadFunction);

	bool FILETIMESetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(FILETIME);
	}

	Set FILETIMESet(EmptyElement, FILETIMESetTest);

	bool FILETIMEFourOrderSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(FILETIME) * 4;
	}

	Set FILETIMEFourOrderSet;

	bool GetMapThreadTimeFunction(Element& Domain, Element& Range)
	{
		FILETIME* midTimes = (FILETIME*)Range.KeySpace;
		return GetThreadTimes(*(HANDLE*)Domain.KeySpace, midTimes, midTimes + 1, midTimes + 2, midTimes + 3);
	}

	Map GetMapThreadTime(&PointerSet, &FILETIMEFourOrderSet, GetMapThreadTimeFunction);
}