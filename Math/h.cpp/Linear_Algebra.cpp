#include"Linear_Algebra.h"

namespace Q_A {
	bool DoubleVectorSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % sizeof(double) == 0;
	}

	Set DoubleVector(EmptyElement, DoubleVectorSetTest);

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

}