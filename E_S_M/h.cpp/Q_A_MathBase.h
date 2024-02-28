#pragma once
#include"ESM_Base.h"

namespace Q_A {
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
}