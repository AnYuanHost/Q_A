#pragma once
#include"../../Question_Answer/h.cpp/All_Q_A.h"
#include"ElementEnvironment.h"


namespace Q_A {
	bool StringPairOrderSetTest(Element& Ele, Set& S);

	extern Set StringPairOrderSet;

	bool StringPairOrderSelectSubEESFunction(Element& Domain, Element& Range);

	extern Map StringPairOrderSelectSubEES;

	bool StringPairOrderSelectElementFunction(Element& Domain, Element& Range);

	extern Map StringPairOrderSelectElement;
}