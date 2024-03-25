#pragma once
#include"../../E_S_M/h.cpp/ESM_Base.h"

namespace Q_A {
	bool SetPairTest(Element& Ele, Set& S);

	extern Set SetPair;

	bool PairInSetPairParameterTest(Element& Ele, Set& S);

	extern Set PairInSetPairParameter;

	bool PairInSetPairTestFunction(Element& Domain, Element& Range);

	extern Map PairInSetPairTest;


}