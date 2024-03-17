#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include<math.h>
#include<random>
#include<float.h>

namespace Q_A {

#define TypeDescriptionSet UniversalSet

#define GetIntElement(Ele) (*(int*)Ele.KeySpace) 

	bool IntSetTest(Element& Ele, Set& S);

	extern Set IntSet;

	bool TwoIntPairSetTest(Element& Ele, Set& S);

	extern Set TwoIntPairSet;

	bool TwoIntAddFunction(Element& Domain, Element& Range);

	extern Map TwoIntAdd;

	bool TwoIntSubFunction(Element& Domain, Element& Range);

	extern Map TwoIntSub;

	bool TwoIntMulFunction(Element& Domain, Element& Range);

	extern Map TwoIntMul;

	bool TwoIntDivFunction(Element& Domain, Element& Range);

	extern Map TwoIntDiv;

	bool IntSuccessorFunction(Element& Domain, Element& Range);

	extern Map IntSuccessor;

	bool IntZeroFunction(Element& Domain, Element& Range);

	extern Map IntZero;

	extern void* BaseMathFunctionMapPointer[6];

	extern Element BaseMathFunctionMapSet;

#define GetDoubleElement(Ele) (*(double*)Ele.KeySpace)

	bool DoubleSetTest(Element& Ele, Set& S);

	extern Set DoubleSet;

	bool DoublePairSetTest(Element& Ele, Set& S);

	extern Set DoublePairSet;

#define GetUIntOrder(Ele,Index) (((unsigned int*)Ele.KeySpace)[Index])

	bool UnsignedIntOrderSetTest(Element& Ele, Set& S);

	extern Set UnsignedIntOrderSet;

	bool UIntOrderOrderSetTest(Element& Ele, Set& S);

	extern Set UIntOrderOrderSet;

	bool RandomByProbabilityDistributionDescriptionPairTest(Element& Ele, Set& S);

	extern Set RandomByProbabilityDistributionDescrriptionPair;

	bool RandomUniformRealInRangeFunction(Element& Domain, Element& Range);

	extern Map RandomUniformRealInRange;
}