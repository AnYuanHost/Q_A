#include"Stream_Base.h"

namespace Q_A {

	bool CutStreamByRangeOrderTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 3) {
			if (GetEleOrder(Ele, 0).Size == sizeof(unsigned int) &&
				GetEleOrder(Ele, 1).Size == sizeof(unsigned int)) {
				if (GetUIntElement(GetEleOrder(Ele,1)) >= GetUIntElement(GetEleOrder(Ele, 0)) &&
					GetUIntElement(GetEleOrder(Ele,1)) <= GetEleOrder(Ele, 2).Size) {
					return true;
				}
			}
		}
		return false;
	}

	Set CutStreamByRangeOrder(EmptyElement, CutStreamByRangeOrderTest);

	bool CutStreamByRangeFunction(Element& Domain, Element& Range)
	{
		unsigned int Start = GetUIntElement(GetEleOrder(Domain ,0));
		char* Stream = GetEleOrder(Domain, 2).KeySpace;
		Range.Size = GetUIntElement(GetEleOrder(Domain, 1)) - Start;
		Range.KeySpace = new char[Range.Size];
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Range.KeySpace[midI] = Stream[midI + Start];
		}
		return true;
	}

	Map CutStreamByRange(&CutStreamByRangeOrder, &NullElementSet, CutStreamByRangeFunction);

	bool CutStreamByRangesOrderTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 3) {
			if ((GetEleOrder(Ele, 0).Size % sizeof(unsigned int) == 0) &&
				GetEleOrder(Ele, 1).Size == sizeof(unsigned int)) {
				if (GetUIntElement(GetEleOrder(Ele, 1)) < GetEleOrder(Ele, 0).Size / sizeof(unsigned int) - 1) {
					unsigned int* UIntOrder = (unsigned int*)GetEleOrder(Ele, 0).KeySpace;
					if (UIntOrder[GetUIntElement(GetEleOrder(Ele, 1))] <= GetEleOrder(Ele, 2).Size) {
						return true;
					}
				}
			}
		}
		return false;
	}

	Set CutStreamByRangesOrder(EmptyElement, CutStreamByRangesOrderTest);

	bool CutStreamByRangesFunction(Element& Domain, Element& Range)
	{
		unsigned int Index = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int* UIntOrder = (unsigned int *)GetEleOrder(Domain, 0).KeySpace;
		unsigned int End = UIntOrder[Index + 1];
		unsigned int Start = UIntOrder[Index];
		char* Stream = GetEleOrder(Domain, 2).KeySpace;
		Range.Size = End - Start;
		Range.KeySpace = new char[Range.Size];
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Range.KeySpace[midI] = Stream[midI + Start];
		}
		return false;
	}

	Map CutStreamByRanges(&CutStreamByRangesOrder, &NullElementSet, CutStreamByRangesFunction);
}