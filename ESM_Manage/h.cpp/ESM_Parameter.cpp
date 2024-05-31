#include"ESM_Parameter.h"

namespace Q_A {
	bool StringPairOrderSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if ((Ele.Size / sizeof(Element)) % 2 == 0) {
				return true;
			}
		}
		return false;
	}

	Set StringPairOrderSet(EmptyElement, StringPairOrderSetTest);

	bool StringPairOrderSelectSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int OrderLength = Domain.Size / sizeof(Element) / 2;
		Range.Size = sizeof(Element) * 2;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midI = 0; midI < OrderLength; midI++) {
			ElementNameToSuperIndexRQFunction(GetEleOrder(Domain, midI << 1), GetEleOrder(Range, midI << 1));
			CopyElementFunction(GetEleOrder(Domain, (midI << 1) + 1), GetEleOrder(Range, (midI << 1) + 1));
		}
		return true;
	}

	Map StringPairOrderSelectSubEES(&ElementOrderSet, &NullElementSet, StringPairOrderSelectSubEESFunction);

	bool StringPairOrderSelectElementFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map StringPairOrderSelectElement(&ElementOrderSet, &NullElementSet, StringPairOrderSelectElementFunction);
}