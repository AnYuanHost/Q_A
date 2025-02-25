#include"Intentional_Manager.h"

namespace Q_A {
	bool IntentionalSuperIndexToTxtAddressFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element StreamOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, StreamOrder);
		
		Element FirstStream;
		GetUIntElement(UIntElement) = 16;
		ResizeElementFunction(UIntElement, FirstStream);
		strcpy_s(FirstStream.KeySpace, 16, (char*)"..\\KRS\\KRS_Base\\");

		Element EndStream;
		GetUIntElement(UIntElement) = 5;
		ResizeElementFunction(UIntElement, EndStream);
		strcpy_s(EndStream.KeySpace, 5, (char*)".txt");

		Element MidStream;
		SuperIndexToUIntFunction(Domain, UIntElement);
		UIntToStreamFunction(UIntElement, MidStream);

		GetEleOrder(StreamOrder, 0) |= FirstStream;
		GetEleOrder(StreamOrder, 1) |= MidStream;
		GetEleOrder(StreamOrder, 2) |= EndStream;

		StreamOrderToStreamFunction(StreamOrder, Range);

		return true;
	}

	Map IntentionalSuperIndexToTxtAddress(&SuperIndexSet, &NullElementSet, IntentionalSuperIndexToTxtAddressFunction);

	bool FstreamReadIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element OrderSize;
		GetElementFromFstreamFunction(Domain, OrderSize);

		if (!UIntSetTest(OrderSize, UIntSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		UIntNewElementOrderFunction(OrderSize, Range);

		for (midI = 0; midI < GetUIntElement(OrderSize); midI++) {
			NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, midI));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(Range, midI), 0));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(Range, midI), 1));
		}

		return true;
	}

	Map FstreamReadIntentionalObject(&FstreamSet, &NullElementSet, FstreamReadIntentionalObjectFunction);

	bool FstreamWriteIntentionalObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element OrderSize;
		NewUIntElementFunction(EmptyElement, OrderSize);
		GetUIntElement(OrderSize) = GetEleOrderSize(Domain);

		PutElementToFstreamFunction(OrderSize, Range);

		for (midI = 0; midI < GetUIntElement(OrderSize); midI++) {
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(Domain, midI), 0), Range);
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(Domain, midI), 1), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalObject(&IntentionalObjectSet, &FstreamSet, FstreamWriteIntentionalObjectFunction);

	using namespace IntentionalAsender_Struct;

	bool IntentionalAsenderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 5) {
				if (UIntSetTest(GetEleOrder(Ele, IA_Order_Size), UIntSet) &&
					UIntSetTest(GetEleOrder(Ele, IA_Order_Index), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, IA_Order), ElementOrderSet)) {
					unsigned int midI;
					for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, IA_Order)); midI++) {
						if (!SuperIndexSetTest(GetEleOrder(GetEleOrder(Ele, IA_Order), midI), SuperIndexSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}

		return false;
	}

	Set IntentionalAsender(EmptyElement, IntentionalAsenderTest);

	bool NewIntentionalAsenderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Size));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Index));

		GetUIntElement(GetEleOrder(Range, IA_Order_Size)) = 0;
		GetUIntElement(GetEleOrder(Range, IA_Order_Index)) = 0;

		return true;
	}

	Map NewIntentionalAsender(&NullElementSet, &NullElementSet, NewIntentionalAsenderFunction);

	bool SetIntentionalAsenderOrderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_Order), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_Order) |= Domain;

		GetUIntElement(GetEleOrder(Range, IA_Order_Size)) = GetEleOrderSize(Domain) >> 1;
		GetUIntElement(GetEleOrder(Range, IA_Order_Index)) = 0;

		return true;
	}

	Map SetIntentionalAsenderOrder(&ElementOrderSet, &IntentionalAsender, SetIntentionalAsenderOrderFunction);

	bool SetIntentionalAsenderOrderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_EES) |= Domain;

		return true;
	}

	Map SetIntentionalAsenderEES(&ElementEnvironmentSet, &IntentionalAsender, SetIntentionalAsenderOrderFunction);

	bool SetIntentionalAsenderSubEESSuperIndexFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_SubEES_SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_SubEES_SuperIndex) &= Domain;

		return true;
	}

	Map SetIntentionalAsenderSubEESSuperIndex(&SuperIndexSet, &IntentionalAsender, SetIntentionalAsenderSubEESSuperIndexFunction);

	bool NextIntentionalAsenderFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, IA_Order_Index)) > GetUIntElement(GetEleOrder(Range, IA_Order_Size))) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ZeroElement;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, IA_SubEES_SuperIndex);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Domain, IA_Order), GetUIntElement(GetEleOrder(Domain, IA_Order_Index)) << 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, IA_EES);

		ReadElementEnvironmentSearcherFunction(ParaOrder, ZeroElement);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, IA_Order), (GetUIntElement(GetEleOrder(Domain, IA_Order_Index)) << 1) | 0x1);
		GetEleOrder(ParaOrder, 1) |= ZeroElement;
		SelectIntentionalObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= ZeroElement;

		ReadIntentionalObjectFunction(ParaOrder, Range);

		ZeroElementFunction(EmptyElement, ZeroElement);

		return true;
	}

	Map NextIntentionalAsender(&IntentionalAsender, &NullElementSet, NextIntentionalAsenderFunction);

	bool ReleaseIntentionalAsenderFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Size));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Index));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_SubEES_SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalAsender(&NullElementSet, &IntentionalAsender, ReleaseIntentionalAsenderFunction);
}