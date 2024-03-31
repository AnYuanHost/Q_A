#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include"Math_Base.h"
#include"Linear_Algebra.h"

namespace Q_A {
	bool ElementSetPairTest(Element& Ele, Set& S);

	extern Set ElementSetPair;

	bool SetBelongElementFunction(Element& Domain, Element& Range);

	extern Map SetBelongElement;

}