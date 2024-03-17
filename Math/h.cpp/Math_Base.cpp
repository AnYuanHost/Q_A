#include"Math_Base.h"

namespace Q_A {

	bool IntSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(int);
	}

	Set IntSet(EmptyElement, IntSetTest);

	bool TwoIntPairSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size != sizeof(Element) * 2) {
			return false;
		}
		return GetEleOrder(Ele, 0).Size == sizeof(int) && GetEleOrder(Ele, 1).Size == sizeof(int);
	}

	Set TwoIntPairSet(EmptyElement, TwoIntPairSetTest);

	bool TwoIntAddFunction(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) + GetIntElement(GetEleOrder(Domain, 1));
	}

	Map TwoIntAdd(&TwoIntPairSet, &IntSet, TwoIntAddFunction);

	bool TwoIntSubFunction(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) - GetIntElement(GetEleOrder(Domain, 1));
	}

	Map TwoIntSub(&TwoIntPairSet, &IntSet, TwoIntAddFunction);

	bool TwoIntMulFunction(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) * GetIntElement(GetEleOrder(Domain, 1));
	}

	Map TwoIntMul(&TwoIntPairSet, &IntSet, TwoIntAddFunction);

	bool TwoIntDivFunction(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) / GetIntElement(GetEleOrder(Domain, 1));
	}

	Map TwoIntDiv(&TwoIntPairSet, &IntSet, TwoIntAddFunction);

	bool IntSuccessorFunction(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetIntElement(Domain) + 1;
	}

	Map IntSuccessor(&IntSet, &IntSet, IntSuccessorFunction);

	bool IntZeroFunction(Element& Domain, Element& Range)
	{
		GetIntElement(Range) = 0;
		return false;
	}

	Map IntZero(&NullElementSet, &IntSet, IntZeroFunction);

	void* BaseMathFunctionMapPointer[6] = { &IntZero,&IntSuccessor,&TwoIntAdd,&TwoIntSub,&TwoIntMul,&TwoIntDiv };

	Element BaseMathFunctionMapSet(sizeof(void*) * 6, (char*)BaseMathFunctionMapPointer);

	bool DoubleSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(double);
	}

	Set DoubleSet(EmptyElement, DoubleSetTest);

	bool DoublePairSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(double) * 2;
	}

	Set DoublePairSet(EmptyElement, DoublePairSetTest);

	bool RandomByProbabilityDistributionDescriptionPairTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 2) {
			if (MapSetTest(GetEleOrder(Ele, 0), MapSet)) {
				if (GetMapElement(GetEleOrder(Ele, 1)).Domain->TestFunction(GetEleOrder(Ele, 0), *GetMapElement(GetEleOrder(Ele, 1)).Domain)) {
					return true;
				}
			}
		}
		return false;
	}

	Set RandomByProbabilityDistributionDescriptionPair(EmptyElement, RandomByProbabilityDistributionDescriptionPairTest);

	std::default_random_engine RandomEngine;

	std::uniform_real_distribution<double> UniformIn_0_1(0, 1);

	bool RandomUniformRealInRangeFunction(Element& Domain, Element& Range)
	{
		double* Section = (double*)Domain.KeySpace;
		return GetDoubleElement(Range) = UniformIn_0_1(RandomEngine) * (Section[1] - Section[0]) + Section[0];
	}

	Map RandomUniformRealInRange(&DoublePairSet, &DoubleSet, RandomUniformRealInRangeFunction);
}