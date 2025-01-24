#include"AddressCreater.h"

namespace Q_A {
	using namespace AddressCreater_Struct;

	bool AddressCreaterTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 1) {
				if (UIntSetTest(GetEleOrder(Ele, BaseAddress), UIntSet)) {
					return true;
				}
			}
		}
		return true;
	}

	Set AddressCreater(EmptyElement, AddressCreaterTest);

	bool NewAddressCreaterFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 1;

		UIntNewElementOrderFunction(UIntElement, Range);
		GetUIntElement(UIntElement) = UINT_MAX;

		GetEleOrder(Range, BaseAddress) &= UIntElement;

		return true;
	}

	Map NewAddressCreater(&NullElementSet, &NullElementSet, NewAddressCreaterFunction);

	bool SetAddressCreaterBaseAddressFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, BaseAddress)) = GetUIntElement(UIntElement);

		return true;
	}

	Map SetAddressCreaterBaseAddress(&UIntElement, &AddressCreater, SetAddressCreaterBaseAddressFunction);

	bool AddressCreaterCreateFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) + GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), BaseAddress));

		return true;
	}

	Map AddressCreaterCreate(&OrderedPairSet, &UIntSet, AddressCreaterCreateFunction);

	bool ReleaseAddressCreaterFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BaseAddress));
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseAddressCreater(&NullElementSet, &AddressCreater, ReleaseAddressCreaterFunction);
}