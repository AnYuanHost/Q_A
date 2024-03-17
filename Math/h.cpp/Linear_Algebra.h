#pragma once
#include"Math_Base.h"

namespace Q_A {
	bool DoubleVectorSetTest(Element& Ele, Set& S);

	extern Set DoubleVectorSet;

	bool DoubleMatrixSetTest(Element& Ele, Set& S);

	extern Set DoubleMatrixSet;

	bool NewDoubleMatrixFunction(Element& Domain, Element& Range);

	extern Map NewDoubleMatrix;
}