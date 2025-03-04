#include"AddressCreater.h"

namespace Q_A {

	bool AddressCreaterTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(Ele); midI++) {
				if (!UIntSetTest(GetEleOrder(Ele, midI), UIntSet)) {
					return false;
				}
				return true;
			}
		}
		return false;
	}

	Set AddressCreater(EmptyElement, AddressCreaterTest);

	bool AddressCreaterTransformFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 0))));

		return true;
	}

	Map AddressCreaterTransform(&OrderedPairSet, &UIntSet, AddressCreaterTransformFunction);

	bool ReleaseAddressCreaterFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseAddressCreater(&NullElementSet, &AddressCreater, ReleaseAddressCreaterFunction);

	using namespace AddressCreaterManager_Struct;

	bool AddressCreaterManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 1) {
				if (UIntSetTest(GetEleOrder(Ele, ACM_BaseAddress), UIntSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set AddressCreaterManager(EmptyElement, AddressCreaterManagerTest);

	bool NewAddressCreaterManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, ACM_BaseAddress));

		return true;
	}

	Map NewAddressCreaterManager(&NullElementSet, &NullElementSet, NewAddressCreaterManagerFunction);

	bool SetAddressCreaterManagerBaseAddressFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, ACM_BaseAddress)) = GetUIntElement(Domain);

		return true;
	}

	Map SetAddressCreaterManagerBaseAddress(&UIntSet, &AddressCreaterManager, SetAddressCreaterManagerBaseAddressFunction);

	bool ReleaseAddressCreaterManagerFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ACM_BaseAddress));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseAddressCreaterManager(&NullElementSet, &AddressCreaterManager, ReleaseAddressCreaterManagerFunction);

	bool NextAddressCreaterManagerFunction(Element& Domain, Element& Range)
	{
		UIntNewElementOrderFunction(GetEleOrder(Domain, 0), Range);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, midI));
			GetUIntElement(GetEleOrder(Range, midI)) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ACM_BaseAddress)) + midI;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ACM_BaseAddress)) += midI;

		return true;
	}

	Map NextAddressCreaterManager(&OrderedPairSet, &NullElementSet, NextAddressCreaterManagerFunction);
}