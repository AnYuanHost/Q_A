#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include<math.h>
#include<random>

namespace Q_A {

#define TypeDescriptionSet UniversalSet

#define GetDoubleElement(Ele) (*(double*)Ele.KeySpace)

	bool DoubleSetTest(Element& Ele, Set& S);

	extern Set DoubleSet;

	bool RandomByProbabilityDistributionDescriptionPairTest(Element& Ele, Set& S);

	extern Set RandomByProbabilityDistributionDescrriptionPair;

}