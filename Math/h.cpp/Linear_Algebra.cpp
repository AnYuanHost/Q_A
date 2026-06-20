#include"Linear_Algebra.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math_Base.h"

namespace Q_A {
	bool DoubleVectorSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % sizeof(double) == 0;
	}

	Set DoubleVectorSet(EmptyElement, DoubleVectorSetTest);

	bool DoubleMatrixSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size >= sizeof(unsigned int) * 2) {
			unsigned int* midUIntP = (unsigned int*)Ele.KeySpace;
			unsigned int EleNumber = midUIntP[0] * midUIntP[1];
			return Ele.Size - sizeof(unsigned int) * 2 == sizeof(double) * EleNumber;
		}
		return false;
	}

	Set DoubleMatrixSet(EmptyElement, DoubleMatrixSetTest);

	bool NewDoubleMatrixFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = GetUIntOrder(Domain, 0) * GetUIntOrder(Domain, 1);
		Range.Size = sizeof(unsigned int) * 2 + sizeof(double) * Number;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetUIntOrder(Range, 0) = GetUIntOrder(Domain, 0);
		GetUIntOrder(Range, 1) = GetUIntOrder(Domain, 1);
		return true;
	}

	Map NewDoubleMatrix(&TwoIntPairSet, &NullElementSet, NewDoubleMatrixFunction);

	bool BoolMatrixSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size >= sizeof(unsigned int) * 2) {
			unsigned int* midUIntP = (unsigned int*)Ele.KeySpace;
			unsigned int EleNumber = midUIntP[0] * midUIntP[1];
			return Ele.Size - sizeof(unsigned int) * 2 == sizeof(bool) * EleNumber;
		}
		return false;
	}

	Set BoolMatrixSet(EmptyElement, BoolMatrixSetTest);

	bool NewBoolMatrixFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = GetUIntElement(GetEleOrder(Domain, 0)) * GetUIntElement(GetEleOrder(Domain, 1));
		Range.Size = sizeof(unsigned int) * 2 + sizeof(bool) * Number;
		Range.KeySpace = new char[Range.Size];
		memset(Range.KeySpace, 0, Range.Size);
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetUIntOrder(Range, 0) = GetUIntElement(GetEleOrder(Domain, 0));
		GetUIntOrder(Range, 1) = GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map NewBoolMatrix(&TwoUIntPairSet, &NullElementSet, NewBoolMatrixFunction);

	bool GetRandomZeroUIntInBoolMatrixFunction(Element& Domain, Element& Range)
	{
		unsigned int ZeroNumber = 0;
		bool* BoolData = (bool*)(Domain.KeySpace + sizeof(unsigned int) * 2);

		unsigned int UIntDebug = 0;
		UIntDebug = GetUIntOrder(Domain, 0);
		UIntDebug = GetUIntOrder(Domain, 1);

		unsigned int* RowZeroNumber = new unsigned int[GetUIntOrder(Domain, 0)];
		unsigned int Index;
		for (unsigned int midI = 0; midI < GetUIntOrder(Domain, 0); midI++) {
			RowZeroNumber[midI] = 0;
			for (unsigned int midJ = 0; midJ < GetUIntOrder(Domain, 1); midJ++) {
				ZeroNumber += !BoolData[midI * GetUIntOrder(Domain, 1) + midJ];
				RowZeroNumber[midI] += !BoolData[midI * GetUIntOrder(Domain, 1) + midJ];
			}
		}
		Index = UniformIn_0_1(RandomEngine) * ZeroNumber;
		for (unsigned int midI = 0; midI < GetUIntOrder(Domain, 0); midI++) {
			if (Index < RowZeroNumber[midI]) {
				for (unsigned int midJ = 0, midK = 0; midJ < GetUIntOrder(Domain, 1); midJ++) {
					if (midK == Index) {
						GetUIntElement(GetEleOrder(Range, 0)) = midI;
						GetUIntElement(GetEleOrder(Range, 1)) = midJ;
						return true;
					}
					if (!BoolData[midI * GetUIntOrder(Domain, 1) + midJ]) {
						midK++;
					}
				}
			}
			Index -= RowZeroNumber[midI];
		}
		return false;
	}

	Map GetRandomZeroUIntInBoolMatrix(&BoolMatrixSet, &TwoUIntPairSet, GetRandomZeroUIntInBoolMatrixFunction);

	bool SetOneInBoolMatrixFunction(Element& Domain, Element& Range)
	{
		bool* BoolData = (bool*)(Range.KeySpace + sizeof(unsigned int) * 2);
		BoolData[GetUIntOrder(Domain, 0) * GetUIntOrder(Range, 1) + GetUIntOrder(Domain, 1)] = 1;
		return true;
	}

	Map SetOneInBoolMatrix(&TwoUIntPairSet, &BoolMatrixSet, SetOneInBoolMatrixFunction);

	bool SetZeroInBoolMatrixFunction(Element& Domain, Element& Range)
	{
		bool* BoolData = (bool*)(Range.KeySpace + sizeof(unsigned int) * 2);
		BoolData[GetUIntOrder(Domain, 0) * GetUIntOrder(Range, 1) + GetUIntOrder(Domain, 1)] = 0;
		return true;
	}

	Map SetZeroInBoolMatrix(&TwoUIntPairSet, &BoolMatrixSet, SetZeroInBoolMatrixFunction);

	bool SetInBoolMatrixParameterTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (TwoUIntPairSetTest(GetEleOrder(Ele, 0), TwoUIntPairSet) &&
				BoolSetTest(GetEleOrder(Ele, 1), BoolSet)) {
				return true;
			}
		}
		return false;
	}

	Set SetInBoolMatrixParameter(EmptyElement, SetInBoolMatrixParameterTest);

	bool SetInBoolMatrixFunction(Element& Domain, Element& Range)
	{
		bool* BoolData = (bool*)(Range.KeySpace + sizeof(unsigned) * 2);
		BoolData[GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), 0)) * GetUIntOrder(Range, 1) + GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), 1))] = GetBoolElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map SetInBoolMatrix(&SetInBoolMatrixParameter, &BoolMatrixSet, SetInBoolMatrixFunction);
}