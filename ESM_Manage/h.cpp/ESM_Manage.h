#pragma once
#include"../../E_S_M/h.cpp/ESM_Base.h"
#include"../../I_O/h.cpp/All_I_O.h"
#include"../../Language/h.cpp/All_Language.h"

namespace Q_A {
	bool SetPairTest(Element& Ele, Set& S);

	extern Set SetPair;

	bool PairInSetPairParameterTest(Element& Ele, Set& S);

	extern Set PairInSetPairParameter;

	bool PairInSetPairTestFunction(Element& Domain, Element& Range);

	extern Map PairInSetPairTest;

	bool ESMManageOrderTest(Element& Ele, Set& S);
	
	extern Set ESMManageOrder;

	bool NewESMManageOrderByHeadFunction(Element& Domain, Element& Range);

	extern Map NewESMManageOrderByHead;

}