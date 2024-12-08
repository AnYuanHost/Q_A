#pragma once
#include"Interpreter_Base.h"
#include"../../Math/h.cpp/All_Math.h"

namespace Q_A {
	extern unsigned int High_1_UInt;

	bool PermutationDeviceParameterSetTest(Element& Ele, Set& S);

	extern Set PermutationDeviceParameterSet;

	bool InitializeCodeBaseFunction(Element& Domain, Element& Range);

	extern Map InitializeCodeBase;

	bool NextCodeBaseFunction(Element& Domain, Element& Range);

	extern Map NextCodeBase;

	bool CodeBaseInterpreterParameterTest(Element& Ele, Set& S);

	extern Set CodeBaseInterpreterParameter;

	bool CodeBaseInterpreterFunction(Element& Domain, Element& Range);
	
	extern Map CodeBaseInterpreter;

	bool ElementOrderInterpreterFunction(Element& Domain, Element& Range);

	extern Map ElementOrderInterpreter;

	bool ReleaseCodeBaseMapOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseCodeBaseMapOrder;
}