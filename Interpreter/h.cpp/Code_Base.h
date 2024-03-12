#pragma once
#include"Interpreter_Base.h"

namespace Q_A {
	constexpr unsigned int High_1_UInt = 1 << (sizeof(unsigned int) * 8 - 1);

	bool PermutationDeviceParameterSetTest(Element& Ele, Set& S);

	extern Set PermutationDeviceParameterSet;

#define GetUIntOrder(Ele,Index) (((unsigned int*)Ele.KeySpace)[Index])

	bool UnsignedIntOrderSetTest(Element& Ele, Set& S);

	extern Set UnsignedIntOrderSet;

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

	bool AskAndAnswerExampleTest(Element& Ele, Set& S);

	extern Set AskAndAnswerExample;
}