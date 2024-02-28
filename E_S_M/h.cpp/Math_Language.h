#pragma once
#include"ESM_Base.h"
#include"Q_A_MathBase.h"

namespace Q_A {

	bool DecimalCharANSISetTest(Element& Ele, Set& S);

	extern Set DecimalCharANSISet;

	bool DecimalCharToIntFun(Element& Domain, Element& Range);

	extern Map DecimalCharToInt;

	bool FourOperationANSISetTest(Element& Ele, Set& S);

	extern Set FourOperationANSISet;
}