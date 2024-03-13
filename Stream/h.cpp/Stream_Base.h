#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"

namespace Q_A {

	bool CutStreamByRangeOrderTest(Element& Ele, Set& S);

	extern Set CutStreamByRangeOrder;

	bool CutStreamByRangeFunction(Element& Domain, Element& Range);

	extern Map CutStreamByRange;

	bool CutStreamByRangesOrderTest(Element& Ele, Set& S);

	extern Set CutStreamByRangsOrder;

	bool CutStreamByRangesFunction(Element& Domain, Element& Range);

	extern Map CutStreamByRanges;
}