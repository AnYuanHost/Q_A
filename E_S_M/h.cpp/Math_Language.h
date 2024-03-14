#pragma once
#include"ESM_Base.h"
#include"../../Math/h.cpp/All_Math.h"

namespace Q_A {

	bool DecimalCharANSISetTest(Element& Ele, Set& S);

	extern Set DecimalCharANSISet;

	bool DecimalCharToIntFun(Element& Domain, Element& Range);

	extern Map DecimalCharToInt;

	bool FourOperationANSISetTest(Element& Ele, Set& S);

	extern Set FourOperationANSISet;
}