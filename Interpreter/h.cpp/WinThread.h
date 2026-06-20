#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include<Windows.h>

namespace Q_A {
	DWORD WINAPI ActiveMapCreateThreadFunction(LPVOID lpParam);

	bool CreateMapThreadFunction(Element& Domain, Element& Range);

	extern Map CreateMapThread;

	bool ResumeMapThreadFunction(Element& Domain, Element& Range);

	extern Map ResumeMapThread;

	bool SuspendMapThreadFunction(Element& Doamin, Element& Range);

	extern Map SuspendMapThread;

	bool DeleteMapThreadFunction(Element& Domain, Element& Range);

	extern Map DeleteMapThread;

	bool FILETIMESetTest(Element& Ele, Set& S);

	extern Set FILETIMESet;

	bool FILETIMEFourOrderSetTest(Element& Ele, Set& S);

	extern Set FILETIMEFourOrderSet;

	bool GetMapThreadTimeFunction(Element& Domain, Element& Range);

	extern Map GetMapThreadTime;
}