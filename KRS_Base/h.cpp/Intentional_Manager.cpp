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
}