#include"InformationCreater.h"

namespace Q_A {

	bool RecursionUIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize;

		OrderSize = *((unsigned int*)(GetEleOrder(Domain, 0).KeySpace) + GetUIntElement(GetEleOrder(Domain, 3)));
		GetUIntElement(GetEleOrder(Domain, 3))++;

		if (OrderSize == 0) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 4))), NullElementSet)) {
				GetUIntElement(GetEleOrder(Domain, 4))++;
			}
			else {
				Range.KeySpace = (char*) new Element;
				if (Range.KeySpace == nullptr) {
					Element ExcElement;
					throw ExcElement;
				}

				NewOrderedPairFunction(EmptyElement, *(Element*)Range.KeySpace);

				CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 4))),
					GetEleOrder(*(Element*)Range.KeySpace, 0));
				GetUIntElement(GetEleOrder(Domain, 4))++;

				CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 2), GetUIntElement(GetEleOrder(Domain, 5))),
					GetEleOrder(*(Element*)Range.KeySpace, 1));
				GetUIntElement(GetEleOrder(Domain, 5))++;

			}
		}
		else {
			GetUIntElement(GetEleOrder(Domain, 6)) = OrderSize;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 6), Range);

			for (midI = 0; midI < OrderSize; midI++) {
				RecursionUIntSuperIndexInformationConstructNodeDomainFunction(Domain, GetEleOrder(Range, midI));
			}
		}

		return true;
	}

	Map RecursionUIntSuperIndexInformationConstructNodeDomain(&ElementOrderSet, &NullElementSet, RecursionUIntSuperIndexInformationConstructNodeDomainFunction);

}