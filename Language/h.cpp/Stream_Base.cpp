#include"Stream_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	bool CutStreamByRangeOrderTest(Element& Ele, Set& S) {
		if (Ele.Size == sizeof(Element) * 3) {
			if (UIntSetTest(GetEleOrder(Ele, 0), UIntSet) &&
				UIntSetTest(GetEleOrder(Ele, 1), UIntSet) &&
				UniversalSetTest(GetEleOrder(Ele, 2), UniversalSet)) {
				if (GetUIntElement(GetEleOrder(Ele, 0)) < GetUIntElement(GetEleOrder(Ele, 1)) &&
					GetUIntElement(GetEleOrder(Ele, 1)) < GetEleOrder(Ele, 2).Size) {
					return true;
				}
			}
		}
		return false;
	}

	Set CutStreamByRangeOrder(EmptyElement, CutStreamByRangeOrderTest);

	bool CutStreamByRangeFunction(Element& Domain, Element& Range) {
		unsigned int Start = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int End = GetUIntElement(GetEleOrder(Domain, 1));
		char* midStream = GetEleOrder(Domain, 2).KeySpace + Start;
		Range.Size = Start - End;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Range.KeySpace[midI] = midStream[midI];
		}
		return true;
	}

	Map CutStreamByRange(&CutStreamByRangeOrder, &NullElementSet, CutStreamByRangeFunction);

	bool CutStreamByRangesOrderTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 3) {
			if (UnsignedIntOrderSetTest(GetEleOrder(Ele, 0), UnsignedIntOrderSet) &&
				UIntSetTest(GetEleOrder(Ele, 1), UIntSet) &&
				UniversalSetTest(GetEleOrder(Ele, 2), UniversalSet)) {
				unsigned int OrderedLength = GetEleOrder(Ele, 0).Size / sizeof(unsigned int);
				if (GetUIntElement(GetEleOrder(Ele, 0)) != 0) {
					return false;
				}
				for (unsigned int midI = 1; midI < OrderedLength; midI++) {
					if (GetUIntOrder(GetEleOrder(Ele, 0), midI - 1) >= GetUIntOrder(GetEleOrder(Ele, 1), midI)) {
						return false;
					}
				}
				if (GetUIntElement(GetEleOrder(Ele, 1)) < OrderedLength - 1) {
					return  (GetUIntOrder(GetEleOrder(Ele, 0), GetUIntElement(GetEleOrder(Ele, 1)) + 1) <= GetEleOrder(Ele, 2).Size);
				}
			}
		}
		return false;
	}

	Set CutStreamByRangesOrder(EmptyElement, CutStreamByRangesOrderTest);

	bool CutStreamByRangesFunction(Element& Domain, Element& Range) {
		unsigned int Start = GetUIntOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
		unsigned int End = GetUIntOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)) + 1);
		char* midStream = GetEleOrder(Domain, 2).KeySpace + Start;
		Range.Size = Start - End;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Range.KeySpace[midI] = midStream[midI];
		}
		return true;
	}

	Map CutStreamByRanges(&CutStreamByRangesOrder, &NullElementSet, CutStreamByRangesFunction);

	bool StringSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(std::string);
	}

	Set StringSet(EmptyElement, StringSetTest);

	bool NewStringFunction(Element& Domain, Element& Range)
	{
		Range.KeySpace = (char*)new std::string;
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		Range.Size = sizeof(std::string);

		return true;
	}

	Map NewString(&NullElementSet, &NullElementSet, NewStringFunction);

	bool ReleaseStringFunction(Element& Domain, Element& Range)
	{
		if (Range.KeySpace != nullptr &&
			Range.Size != 0) {
			delete(std::string*)Range.KeySpace;
		}
		Range.Size = 0;

		return true;
	}

	Map ReleaseString(&NullElementSet, &StringSet, ReleaseStringFunction);

	bool StreamToStringFunction(Element& Domain, Element& Range)
	{
		GetStringElement(Range).clear();
		GetStringElement(Domain) = Range.KeySpace;
		return true;
	}

	Map StreamToString(&StreamSet, &StringSet, StreamToStringFunction);

	bool StringToStreamFunction(Element& Domain, Element& Range)
	{
		Range.Size = GetStringElement(Domain).size() + 1;
		Range.KeySpace = new char[Range.Size];
		memcpy_s(Range.KeySpace, Range.Size, GetStringElement(Domain).c_str(),Range.Size);
		return false;
	}

	Map StringToStream(&StringSet, &NullElementSet, StringToStreamFunction);

	bool SameInitialSubStreamTest(Element& Ele, Set& S)
	{
		if (Ele.Size < S.SetParameter.Size) {
			return false;
		}
		for (unsigned int midI = 0; midI < S.SetParameter.Size; midI++) {
			if (Ele.KeySpace[midI] != S.SetParameter.KeySpace[midI]) {
				return false;
			}
		}
		return true;
	}

	Set SameInitialSubStream(EmptyElement, SameInitialSubStreamTest);

	bool StreamLexicographicalOrderBeforeFunction(Element& Domain, Element& Range)
	{
		unsigned int Length1 = GetEleOrder(Domain, 0).Size;
		unsigned int Length2 = GetEleOrder(Domain, 1).Size;
		unsigned int LengthMin = Length1 * (Length1 < Length2) + Length2 * (Length2 <= Length1);
		char* midKey1 = GetEleOrder(Domain, 0).KeySpace;
		char* midKey2 = GetEleOrder(Domain, 1).KeySpace;
		bool Equal = true;
		for (unsigned int midI = 0; midI < LengthMin; midI++) {
			if (midKey2[midI] > midKey1[midI]) {
				GetBoolElement(Range) = true;
				return true;
			}
			else if (midKey2[midI] < midKey1[midI]) {
				GetBoolElement(Range) = false;
				return true;
			}
		}
		GetBoolElement(Range) = (Length1 < Length2);
		return true;
	}

	Map StreamLexicographicalOrderBefore(&OrderedPairSet, &BoolSet, StreamLexicographicalOrderBeforeFunction);

	bool UIntToStreamFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, Length;
		unsigned int midUInt = GetUIntElement(Domain);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Length = 0;
		while (midUInt >= 10) {
			Length++;
			midUInt /= 10;
		}
		Length++;

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		midUInt = GetUIntElement(Domain);
		for (midI = Length - 1; midI != UINT_MAX; midI--) {
			Range.KeySpace[midI] = '0' + midUInt % 10;
			midUInt /= 10;
		}

		return true;
	}

	Map UIntToStream(&UIntSet, &NullElementSet, UIntToStreamFunction);

	bool StreamOrderToStreamFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int AddressShift;

		unsigned int Test;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			GetUIntElement(UIntElement) += GetEleOrder(Domain, midI).Size;
		}

		ResizeElementFunction(UIntElement, Range);

		AddressShift = 0;
		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			Test = GetEleOrder(Domain, midI).Size;
			memcpy_s(Range.KeySpace + AddressShift, GetEleOrder(Domain, midI).Size,
				GetEleOrder(Domain, midI).KeySpace, GetEleOrder(Domain, midI).Size);
			AddressShift += GetEleOrder(Domain, midI).Size;
		}

		return true;
	}

	Map StreamOrderToStream(&ElementOrderSet, &NullElementSet, StreamOrderToStreamFunction);

	bool StreamReadElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = *(unsigned int*)(GetEleOrder(Domain, 0).KeySpace + GetUIntElement(GetEleOrder(Domain, 1)));
		if (Range.Size != 0) {
			Range.KeySpace = (GetEleOrder(Domain, 0).KeySpace + GetUIntElement(GetEleOrder(Domain, 1)) + sizeof(unsigned int));
		}
		else {
			Range.KeySpace = nullptr;
		}
		return true;
	}

	Map StreamReadElement(&OrderedPairSet, &NullElementSet, StreamReadElementFunction);

	bool StreamGetElementFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = *(unsigned int*)(GetEleOrder(Domain, 0).KeySpace + GetUIntElement(GetEleOrder(Domain, 1)));
		
		unsigned int UIntTest = GetUIntElement(UIntElement);

		ResizeElementFunction(UIntElement, Range);

		if (GetUIntElement(UIntElement) != 0) {
			memcpy_s(Range.KeySpace,
				GetUIntElement(UIntElement),
				(GetEleOrder(Domain, 0).KeySpace + GetUIntElement(GetEleOrder(Domain, 1)) + sizeof(unsigned int)),
				GetUIntElement(UIntElement));
		}

		return true;
	}

	Map StreamGetElement(&OrderedPairSet, &NullElementSet, StreamGetElementFunction);

	bool StreamPutElementFunction(Element& Domain, Element& Range)
	{
		*(unsigned int*)(Range.KeySpace + GetUIntElement(GetEleOrder(Domain, 1))) = GetEleOrder(Domain, 0).Size;

		if (GetEleOrder(Domain, 0).Size != 0) {
			memcpy_s(Range.KeySpace + GetUIntElement(GetEleOrder(Domain, 1)) + sizeof(unsigned int),
				GetEleOrder(Domain, 0).Size,
				GetEleOrder(Domain, 0).KeySpace,
				GetEleOrder(Domain, 0).Size);
		}

		return true;
	}

	Map StreamPutElement(&OrderedPairSet, &StreamSet, StreamPutElementFunction);
}