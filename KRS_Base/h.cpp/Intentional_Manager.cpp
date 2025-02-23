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
}