#include"Stream_Base.h"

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

	bool StreamToStringFunction(Element& Domain, Element& Range)
	{
		GetStringElement(Range).clear();
		GetStringElement(Range) = Range.KeySpace;
		return true;
	}

	Map StreamToString(&UniversalSet, &StringSet, StreamToStringFunction);

	bool StringToStreamFunction(Element& Domain, Element& Range)
	{
		Range.Size = GetStringElement(Domain).size();
		Range.KeySpace = new char[Range.Size];
		memcpy_s(Range.KeySpace, Range.Size,GetStringElement(Domain).c_str(),Range.Size);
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
		unsigned int LengthMin = Length1 * (Length1 < Length2) + Length2 * (Length2 <= Length1) - 1;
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
}