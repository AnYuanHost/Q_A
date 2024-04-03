#pragma once
#include"../../E_S_M/h.cpp/ESM_Base.h"
#include"../../I_O/h.cpp/All_I_O.h"
#include"../../Language/h.cpp/All_Language.h"
#include"../../Math/h.cpp/All_Math.h"
#include"../../DL_KRS/h.cpp/All_DL_KRS.h"
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include"../../Interpreter/h.cpp/All_Interpreter.h"
#include"../../Question_Answer/h.cpp/All_Q_A.h"

namespace Q_A {
	bool SetPairTest(Element& Ele, Set& S);

	extern Set SetPair;

	bool PairInSetPairParameterTest(Element& Ele, Set& S);

	extern Set PairInSetPairParameter;

	bool PairInSetPairTestFunction(Element& Domain, Element& Range);

	extern Map PairInSetPairTest;

	bool ESMManageOrderTest(Element& Ele, Set& S);
	
	extern Set ESMManageOrder;

	bool NewLibESMOrderFunction(Element& Domain, Element& Range);

	extern Map NewLibESMOrder;
}