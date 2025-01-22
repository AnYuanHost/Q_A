#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base\h.cpp\All_Polling_Base.h"

namespace Q_A {
#define GetThreadElement(Ele) (*(std::thread*)Ele.KeySpace)

	bool ThreadSetTest(Element& Ele, Set& S);

	extern Set ThreadSet;

	bool ThreadFunctionFunction(Element& Domain, Element& Range);

	extern Map ThreadFunction;

	bool NewAndActiveThreadFunction(Element& Domain, Element& Range);

	extern Map NewAndActiveThread;

	bool ThreadComplateTestFunction(Element& Domain, Element& Range);

	extern Map ThreadComplateTest;

	bool ThreadComplateFunction(Element& Domain, Element& Range);

	extern Map ThreadComplate;

	bool LoginThreadMapFunction(Element& Domain, Element& Range);

	extern Map LoginThreadMap;
}