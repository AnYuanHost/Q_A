#include"Linear_Algebra.h"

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
		GetUIntOrder(Range, 0) = GetUIntOrder(Domain, 0);
		GetUIntOrder(Range, 1) = GetUIntOrder(Domain, 1);
		return true;
	}

	Map NewDoubleMatrix(&UnsignedIntOrderSet, &NullElementSet, NewDoubleMatrixFunction);
}