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

	bool SetIntentionalAsenderEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_EES) |= Domain;

		return true;
	}

	Map SetIntentionalAsenderEES(&ElementEnvironmentSet, &IntentionalAsender, SetIntentionalAsenderEESFunction);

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

	bool ZeroIntentionalAsenderFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, IA_Order_Index)) = 0;

		return true;
	}

	Map ZeroIntentionalAsender(&NullElementSet, &IntentionalAsender, ZeroIntentionalAsenderFunction);

	bool ReleaseIntentionalAsenderFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Size));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Index));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_SubEES_SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalAsender(&NullElementSet, &IntentionalAsender, ReleaseIntentionalAsenderFunction);

	bool StreamToIntentionalAsenderOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int Offset = 0;
		GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
		Offset += sizeof(unsigned int);

		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, midI));

			GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
			Offset += sizeof(unsigned int);

			ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, midI), 0));
			strcpy_s(GetEleOrder(GetEleOrder(Range, midI), 0).KeySpace, GetUIntElement(UIntElement), Domain.KeySpace + Offset);
			Offset += GetUIntElement(UIntElement);

			GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
			Offset += sizeof(unsigned int);

			ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, midI), 1));
			strcpy_s(GetEleOrder(GetEleOrder(Range, midI), 1).KeySpace, GetUIntElement(UIntElement), Domain.KeySpace + Offset);
			Offset += GetUIntElement(UIntElement);
		}

		return true;
	}

	Map StreamToIntentionalAsenderOrder(&StreamSet, &NullElementSet, StreamToIntentionalAsenderOrderFunction);

	bool IntentionalAsenderOrderToStreamFunction(Element& Domain, Element& Range)
	{
		unsigned int StreamSize = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			StreamSize += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, midI), 0).Size
				+ sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, midI), 1).Size;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		unsigned int Offset = 0;
		*(unsigned int*)(Range.KeySpace) = GetEleOrderSize(Domain);
		Offset += sizeof(unsigned int);

		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			*(unsigned int*)(Range.KeySpace + Offset) = GetEleOrder(GetEleOrder(Domain, midI), 0).Size;
			Offset += sizeof(unsigned int);

			strcpy_s(Range.KeySpace + Offset, GetEleOrder(GetEleOrder(Domain, midI), 0).Size, GetEleOrder(GetEleOrder(Domain, midI), 0).KeySpace);
			Offset += GetEleOrder(GetEleOrder(Domain, midI), 0).Size;

			*(unsigned int*)(Range.KeySpace + Offset) = GetEleOrder(GetEleOrder(Domain, midI), 1).Size;
			Offset += sizeof(unsigned int);

			strcpy_s(Range.KeySpace + Offset, GetEleOrder(GetEleOrder(Domain, midI), 1).Size, GetEleOrder(GetEleOrder(Domain, midI), 1).KeySpace);
			Offset += GetEleOrder(GetEleOrder(Domain, midI), 1).Size;
		}

		return true;
	}

	Map IntentionalAsenderOrderToStream(&ElementOrderSet, &NullElementSet, IntentionalAsenderOrderToStreamFunction);

	bool ReleaseIntentionalAsenderOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI = 0;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 1));

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalAsenderOrder(&NullElementSet, &ElementOrderSet, ReleaseIntentionalAsenderOrderFunction);

	bool IntentionalEmptyOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == (ISIManager_PageSize << 1) | 0x1) {
				unsigned int midI;
				for (midI = 0; midI < GetEleOrderSize(Ele); midI++) {
					if (!UIntSetTest(GetEleOrder(Ele, midI), UIntSet)) {
						return false;
					}
				}
				return true;
			}
		}

		return false;
	}

	Set IntentionalEmptyOrder(EmptyElement, IntentionalEmptyOrderTest);

	bool NewIntentionalEmptyOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = (ISIManager_PageSize << 1) | 0x1;

		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewIntentionalEmptyOrder(&NullElementSet, &NullElementSet, NewIntentionalEmptyOrderFunction);

	bool FstreamReadIntentionalEmptyOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 0));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			GetElementFromFstreamFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
			GetElementFromFstreamFunction(Domain, GetEleOrder(Range, (midI + 1) << 1));
		}

		return true;
	}

	Map FstreamReadIntentionalEmptyOrder(&FstreamSet, &IntentionalEmptyOrder, FstreamReadIntentionalEmptyOrderFunction);

	bool FstreamWriteIntentionalEmptyOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		PutElementToFstreamFunction(GetEleOrder(Domain, 0), Range);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			PutElementToFstreamFunction(GetEleOrder(Domain, (midI << 1) | 0x1), Range);
			PutElementToFstreamFunction(GetEleOrder(Domain, (midI + 1) << 1), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalEmptyOrder(&IntentionalEmptyOrder, &FstreamSet, FstreamWriteIntentionalEmptyOrderFunction);

	bool LoginIntentionalEmptyOrderFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
		ElementEqualFunction(ParaPair, BoolElement);
		if (GetBoolElement(BoolElement)) {
			Range &= GetEleOrder(Domain, 1);
			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 2));

			unsigned int midI;

			for (midI = 1; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(Domain, (midI << 1) - 1) &= GetEleOrder(Domain, (midI << 1) | 0x1);
				GetEleOrder(Domain, midI << 1) &= GetEleOrder(Domain, (midI + 1) << 1);
			}

			GetUIntElement(GetEleOrder(Domain, 0))--;
		}
		else {
			SuperIndexToUIntFunction(GetEleOrder(Domain, 1), UIntElement);
			
			Range &= GetEleOrder(Domain, 1);

			GetUIntElement(UIntElement)++;

			UIntToSuperIndexFunction(UIntElement, GetEleOrder(Domain, 1));
		}

		return true;
	}

	Map LoginIntentionalEmptyOrder(&IntentionalEmptyOrder, &NullElementSet, LoginIntentionalEmptyOrderFunction);

	bool LogoutIntentionalEmptyOrderFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement1, UIntElement2;
		NewUIntElementFunction(EmptyElement, UIntElement1);
		NewUIntElementFunction(EmptyElement, UIntElement2);

		unsigned int midI, midJ;
		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 1);
		SuperIndexLessFunction(ParaPair, BoolElement);
		if (GetBoolElement(BoolElement)) {
			SuperIndexToUIntFunction(Domain, UIntElement1);
			SuperIndexToUIntFunction(GetEleOrder(Range, 1), UIntElement2);
			if (GetUIntElement(UIntElement1) + 1 == GetUIntElement(UIntElement2)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
				CopyElementFunction(Domain, GetEleOrder(Range, 1));
			}
			else {
				for (midI = GetUIntElement(GetEleOrder(Range, 1)); midI != 0; midI--) {
					GetEleOrder(Range, (midI << 1) | 0x1) &= GetEleOrder(Range, (midI << 1) - 1);
					GetEleOrder(Range, (midI + 1) << 1) &= GetEleOrder(Range, midI << 1);
				}
				CopyElementFunction(Domain, GetEleOrder(Range, 1));
				CopyElementFunction(Domain, GetEleOrder(Range, 2));
				GetUIntElement(GetEleOrder(Range, 0))++;
			}
			return true;
		}

		for (midI = 1; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, (midI << 1) | 0x1);
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SuperIndexToUIntFunction(Domain, UIntElement1);
				SuperIndexToUIntFunction(GetEleOrder(Range, 1), UIntElement2);
				if (GetUIntElement(UIntElement1) + 1 == GetUIntElement(UIntElement2)) {
					SuperIndexToUIntFunction(GetEleOrder(Range, midI << 1), UIntElement2);
					if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2) + 1) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI << 1));
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI << 1) | 0x1));
						GetEleOrder(Range, midI << 1) &= GetEleOrder(Range, (midI + 1) << 1);

						for (midJ = midI + 1; midJ < GetUIntElement(GetEleOrder(Range, 0)); midJ++) {
							GetEleOrder(Range, (midJ << 1) - 1) &= GetEleOrder(Range, (midJ << 1) | 0x1);
							GetEleOrder(Range, midJ << 1) &= GetEleOrder(Range, (midJ + 1) << 1);
						}

						GetUIntElement(GetEleOrder(Range, 0))--;
					}
					else {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI << 1) | 0x1));
						CopyElementFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
					}
				}
				else {
					SuperIndexToUIntFunction(GetEleOrder(Range, midI << 1), UIntElement2);
					if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2) + 1) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI << 1));
						CopyElementFunction(Domain, GetEleOrder(Range, midI << 1));
					}
					else {
						for (midJ = GetUIntElement(GetEleOrder(Range, 0)); midJ != midI; midJ--) {
							GetEleOrder(Range, (midJ << 1) | 0x1) &= GetEleOrder(Range, (midJ << 1) - 1);
							GetEleOrder(Range, (midI + 1) << 1) &= GetEleOrder(Range, midJ << 1);
						}

						CopyElementFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
						CopyElementFunction(Domain, GetEleOrder(Range, (midI + 1) << 1));

						GetUIntElement(GetEleOrder(Domain, 0))++;
					}
				}
				return true;
			}
		}

		SuperIndexToUIntFunction(GetEleOrder(Range, midI << 1), UIntElement2);
		if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2) + 1) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI << 1));
			CopyElementFunction(Domain, GetEleOrder(Range, midI << 1));
		}
		else {
			CopyElementFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
			CopyElementFunction(Domain, GetEleOrder(Range, (midI + 1) << 1));

			GetUIntElement(GetEleOrder(Range, 0))++;
		}

		return true;
	}

	Map LogoutIntentionalEmptyOrder(&SuperIndexSet, &IntentionalEmptyOrder, LogoutIntentionalEmptyOrderFunction);

	bool ReleaseIntentionalEmptyOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI << 1) | 0x1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI + 1) << 1));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalEmptyOrder(&NullElementSet, &IntentionalEmptyOrder, ReleaseIntentionalEmptyOrderFunction);

	using namespace IntentionalSuperIndexManager_Struct;

	bool IntentionalSuperIndexManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (UIntSetTest(GetEleOrder(Ele, ISIManager_PageNumber), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, ISIManager_PageOrder), ElementOrderSet)) {
					unsigned int midI;
					for (midI = 0; midI < GetUIntElement(GetEleOrder(Ele, ISIManager_PageNumber)); midI++) {
						if (!(SuperIndexSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
							Ele, ISIManager_PageOrder), midI), ISIMPage_SuperIndex), SuperIndexSet) &&
							SuperIndexSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
								Ele, ISIManager_PageOrder), midI), ISIMPage_End), SuperIndexSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
								Ele, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber), UIntSet))) {
							return false;
						}
					}
					return true;
				}
			}
		}

		return false;
	}

	Set IntentionalSuperIndexManager(EmptyElement, IntentionalSuperIndexManagerTest);

	bool NewIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewIntentionalSuperIndexManager(&NullElementSet, &NullElementSet, NewIntentionalSuperIndexManagerFunction);

	bool FstreamReadIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI;

		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, ISIManager_PageNumber));
		UIntNewElementOrderFunction(GetEleOrder(Range, ISIManager_PageNumber), GetEleOrder(Range, ISIManager_PageOrder));

		GetUIntElement(UIntElement) = 3;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI));

			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, ISIManager_PageOrder), midI), ISIMPage_End));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
		}

		return true;
	}

	Map FstreamReadIntentionalSuperIndexManager(&FstreamSet, &IntentionalSuperIndexManager, FstreamReadIntentionalSuperIndexManagerFunction);

	bool LoginIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), 0), ISIMPage_EmptyNumber)) == UINT_MAX) {
			Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), 0), ISIMPage_End);
			
			SuperIndexSuccessFunction(Range, GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), 0), ISIMPage_End));
		}
		else {
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element Address;
			IntentionalSuperIndexToTxtAddressFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), 0), ISIMPage_SuperIndex), Address);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			OpenFstreamFunction(Address, Fstream);

			Element EmptyOrder;
			NewIntentionalAsenderFunction(EmptyElement, EmptyOrder);
			FstreamReadIntentionalEmptyOrderFunction(Fstream, EmptyOrder);

			CloseFstreamFunction(EmptyElement, Fstream);

			LoginIntentionalEmptyOrderFunction(EmptyOrder, Range);

			Element Key;
			NewUIntElementFunction(EmptyElement, Key);
			GetUIntElement(Key) = std::ios::trunc | std::ios::out;

			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= Key;
			OpenFstreamByParaFunction(ParaPair, Fstream);

			FstreamWriteIntentionalEmptyOrderFunction(EmptyOrder, Fstream);
			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), 0), ISIMPage_EmptyNumber))
				= GetUIntElement(GetEleOrder(EmptyOrder, ISIMPage_EmptyNumber));

			ReleaseIntentionalEmptyOrderFunction(EmptyElement, EmptyOrder);
		}

		return true;
	}

	Map LoginIntentionalSuperIndexManager(&IntentionalSuperIndexManager, &NullElementSet, LoginIntentionalSuperIndexManagerFunction);

	bool LogoutIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI, midJ, midK;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_End);
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber)) == ISIManager_PageSize) {

					Element PageOrder;

					GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) + 1;
					UIntNewElementOrderFunction(UIntElement, PageOrder);

					for (midJ = 0; midJ < midI; midJ++) {
						GetEleOrder(PageOrder, midJ) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midJ);
					}
					GetUIntElement(UIntElement) = 3;
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(PageOrder, midJ));
					for (midJ; midJ < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midJ++) {
						GetEleOrder(PageOrder, midJ + 1) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midJ);
					}

					ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));
					GetEleOrder(Range, ISIManager_PageOrder) &= PageOrder;

					Element Fstream;
					NewFstreamFunction(EmptyElement, Fstream);

					Element EmptyOrder;
					NewIntentionalEmptyOrderFunction(EmptyElement, EmptyOrder);
					Element AddEmptyOrder;
					NewIntentionalEmptyOrderFunction(EmptyElement, AddEmptyOrder);

					Element Address;

					IntentionalSuperIndexToTxtAddressFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex), Address);

					OpenFstreamFunction(Address, Fstream);

					FstreamReadIntentionalEmptyOrderFunction(Fstream, EmptyOrder);

					CloseFstreamFunction(EmptyElement, Fstream);

					GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI + 1), ISIMPage_End)
						&= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_End);

					SuperIndexSuccessFunction(GetEleOrder(EmptyOrder, ISIManager_PageSize + 2),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_End));

					GetUIntElement(GetEleOrder(AddEmptyOrder, 0)) = ISIManager_PageSize - ISIManager_PageSize >> 1;

					CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageNumber), midI + 1), ISIMPage_SuperIndex));
					NewUIntElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageNumber), midI + 1), ISIMPage_EmptyNumber));
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageNumber), midI + 1), ISIMPage_EmptyNumber))
						= GetUIntElement(GetEleOrder(AddEmptyOrder, 0));

					for (midJ = ISIManager_PageSize >> 1, midK = 0; midJ < ISIManager_PageSize; midJ++, midK++) {
						GetEleOrder(AddEmptyOrder, (midK << 1) | 0x1) &= GetEleOrder(EmptyOrder, (midJ << 1) | 0x1);
						GetEleOrder(AddEmptyOrder, (midK + 1) << 1) &= GetEleOrder(EmptyOrder, (midJ + 1) << 1);
					}

					GetUIntElement(GetEleOrder(EmptyOrder, 0)) = ISIManager_PageSize >> 1;

					GetEleOrder(ParaPair, 0) |= Address;
					GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					OpenFstreamByParaFunction(ParaPair, Fstream);

					FstreamWriteIntentionalEmptyOrderFunction(EmptyOrder, Fstream);

					CloseFstreamFunction(EmptyElement, Fstream);

					ReleaseElementFunction(EmptyElement, Address);

					IntentionalSuperIndexToTxtAddressFunction(Domain, Address);

					GetEleOrder(ParaPair, 0) |= Address;
					GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					OpenFstreamByParaFunction(ParaPair, Fstream);

					FstreamWriteIntentionalEmptyOrderFunction(AddEmptyOrder, Fstream);

					CloseFstreamFunction(EmptyElement, Fstream);

					ReleaseFstreamFunction(EmptyElement, Fstream);

					ReleaseIntentionalEmptyOrderFunction(EmptyElement, EmptyOrder);
					ReleaseIntentionalEmptyOrderFunction(EmptyElement, AddEmptyOrder);
				}
				else {
					Element EmptyOrder;
					NewIntentionalEmptyOrderFunction(EmptyElement, EmptyOrder);

					Element Address;

					Element Fstream;
					NewFstreamFunction(EmptyElement, Fstream);

					IntentionalSuperIndexToTxtAddressFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex), Address);

					OpenFstreamFunction(Address, Fstream);
					FstreamReadIntentionalEmptyOrderFunction(Fstream, EmptyOrder);
					CloseFstreamFunction(EmptyElement, Fstream);

					LogoutIntentionalEmptyOrderFunction(Domain, EmptyOrder);

					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber))
						= GetUIntElement(GetEleOrder(EmptyOrder, 0));

					GetEleOrder(ParaPair, 0) |= Address;
					GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					OpenFstreamByParaFunction(ParaPair, Fstream);

					FstreamWriteIntentionalEmptyOrderFunction(EmptyOrder, Fstream);

					CloseFstreamFunction(EmptyElement, Fstream);

					ReleaseFstreamFunction(EmptyElement, Fstream);

					ReleaseIntentionalEmptyOrderFunction(EmptyElement, EmptyOrder);
				}
			}
			return true;
		}

		Element ExcElement;
		throw ExcElement;

		return true;
	}

	Map LogoutIntentionalSuperIndexManager(&SuperIndexSet, &IntentionalSuperIndexManager, LogoutIntentionalSuperIndexManagerFunction);

	bool FstreamWriteIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		PutElementToFstreamFunction(GetEleOrder(Domain, ISIManager_PageNumber), Range);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_SuperIndex), Range);
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_End), Range);
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalSuperIndexManager(&IntentionalSuperIndexManager, &FstreamSet, FstreamWriteIntentionalSuperIndexManagerFunction);

	bool ReleaseIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		if (!NullElementSetTest(GetEleOrder(Range, ISIManager_PageNumber), NullElementSet)) {
			unsigned int midI;

			for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_End));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
			
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageNumber));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalSuperIndexManager(&NullElementSet, &IntentionalSuperIndexManager, ReleaseIntentionalSuperIndexManagerFunction);
}