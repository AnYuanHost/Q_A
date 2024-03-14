#include"Code_Base.h"

namespace Q_A {
    bool PermutationDeviceParameterSetTest(Element& Ele, Set& S)
    {
        return Ele.Size == sizeof(unsigned int) * 2;
    }

    Set PermutationDeviceParameterSet(EmptyElement, PermutationDeviceParameterSetTest);

    bool UnsignedIntOrderSetTest(Element& Ele, Set& S)
    {
        return Ele.Size % sizeof(unsigned int) == 0;
    }

    Set UnsignedIntOrderSet(EmptyElement, UnsignedIntOrderSetTest);

    bool UIntOrderOrderSetTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele,ElementOrderSet)) {
            unsigned int Number = Ele.Size / sizeof(Element);
            for (unsigned int midI = 0; midI < Number; midI++) {
                if (!UnsignedIntOrderSetTest(GetEleOrder(Ele, midI), UnsignedIntOrderSet)) {
                    return false;
                }
            }
            return true;
        }
        return false;
    }

    Set UIntOrderOrderSet(EmptyElement, UIntOrderOrderSetTest);

    bool InitializeCodeBaseFunction(Element& Domain, Element& Range)
    {
        if (Range.Size) {
            delete[] Range.KeySpace;
        }
        Range.Size = sizeof(unsigned int) * 3;
        Range.KeySpace = new char[Range.Size];
        GetUIntOrder(Range, 0) = 0;
        GetUIntOrder(Range, 1) = 0;
        GetUIntOrder(Range, 2) = 0;
        return true;
    }

    Map InitializeCodeBase(&NullElementSet, &NullElementSet, InitializeCodeBaseFunction);

    bool NextCodeBaseFunction(Element& Domain, Element& Range)
    {
        unsigned int MapNumber = GetUIntOrder(Range, 0);
        unsigned int midI, Index;
        bool NextState = true;
        while (NextState) {
            Index = 2;
            for (midI = 0; midI < MapNumber; midI++) {
                if (GetUIntOrder(Range, Index) == GetUIntElement(GetEleOrder(Domain, 1))) {
                    GetUIntOrder(Range, Index) = 0;
                }
                else {
                    GetUIntOrder(Range, Index)++;
                    if (GetUIntOrder(Range, Index) != GetUIntOrder(Range, Index + 1)) {
                        NextState = false;
                    }
                    break;
                }
                Index++;
                if (GetUIntOrder(Range, Index) == GetUIntElement(GetEleOrder(Domain, 1))) {
                    GetUIntOrder(Range, Index) = 0;
                }
                else {
                    GetUIntOrder(Range, Index)++;
                    if (GetUIntOrder(Range, Index) != GetUIntOrder(Range, Index - 1)) {
                        NextState = false;
                    }
                    break;
                }
            }
        }
        if (NextState) {
            if (GetUIntElement(GetEleOrder(Domain, 1)) != MapNumber + 3) {
                GetUIntElement(GetEleOrder(Domain, 1))++;
            }
            else {
                delete[] Range.KeySpace;
                Range.Size = (MapNumber + 4) * (unsigned int)sizeof(unsigned int);
                Range.KeySpace = new char[Range.Size];
                if (Range.KeySpace == nullptr) {
                    return false;
                }
                GetUIntElement(GetEleOrder(Domain, 1)) = 2;
            }
        }
        return true;
    }

    Map NextCodeBase(&PermutationDeviceParameterSet, &UnsignedIntOrderSet, NextCodeBaseFunction);

    bool CodeBaseInterpreterParameterTest(Element& Ele, Set& S)
    {
        if (Ele.Size != sizeof(Element) * 3) {
            return false;
        }
        return ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
            PointerSSetTest(GetEleOrder(Ele, 1), PointerSSet) &&
            UnsignedIntOrderSetTest(GetEleOrder(Ele, 2), UnsignedIntOrderSet);
    }

    Set CodeBaseInterpreterParameter(EmptyElement, CodeBaseInterpreterParameterTest);

    bool CodeBaseInterpreterFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, midJ, midK, MapNumber = 0;
        unsigned int* CodeBasePointer = (unsigned int*)GetEleOrder(Domain, 2).KeySpace;
        Element* MapOrder;
        for (midI = 0; midI < CodeBasePointer[0]; midI++) {
            midJ = midI * 3 + 2;
            MapNumber += 1 + (CodeBasePointer[midJ] > 0) * 2 + (CodeBasePointer[midJ + 1] > 0) * 2;
        }
        Range.Size = sizeof(Element) * MapNumber * 3;
        Range.KeySpace = new char[Range.Size];
        MapOrder = (Element*)Range.KeySpace;
        for (midI = 0, midK = 0; midI < CodeBasePointer[0]; midI++) {
            midJ = midI * 3 + 1;
            if (CodeBasePointer[midJ + 1] > 0) {
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = GetEleOrder(Domain, 0).Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = GetEleOrder(Domain, 1).KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midJ + 1] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = Range.Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = Range.KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midK / 3];
                midK++;
                MapOrder[midK].Size = sizeof(Map);
                MapOrder[midK].KeySpace = (char*)&PutADomainEleMapActiveOrder;
                midK++;
            }
            if (CodeBasePointer[midJ + 2] > 0) {
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = GetEleOrder(Domain, 0).Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = GetEleOrder(Domain, 1).KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midJ + 2] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = Range.Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = Range.KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midK / 3] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Map);
                MapOrder[midK].KeySpace = (char*)&PutADomainEleMapActiveOrder;
                midK++;
            }
            MapOrder[midK + 2].Size = sizeof(Map);
            midK += 3;
            if (CodeBasePointer[midJ + 1] > 0) {
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = Range.Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = Range.KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midK / 3] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = GetEleOrder(Domain, 0).Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = GetEleOrder(Domain, 1).KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midJ + 1] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Map);
                MapOrder[midK].KeySpace = (char*)&GetADomainEleMapActiveOrder;
                midK++;
            }
            if (CodeBasePointer[midJ + 2] > 0) {
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = Range.Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = Range.KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midK / 3] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Element) * 2;
                MapOrder[midK].KeySpace = new char[MapOrder[midK].Size];
                GetEleOrder(MapOrder[midK], 0).Size = GetEleOrder(Domain, 0).Size;
                GetEleOrder(MapOrder[midK], 0).KeySpace = GetEleOrder(Domain, 1).KeySpace;
                GetEleOrder(MapOrder[midK], 1).Size = sizeof(unsigned int);
                GetEleOrder(MapOrder[midK], 1).KeySpace = new char[sizeof(unsigned int)];
                GetUIntElement(GetEleOrder(MapOrder[midK], 1)) = CodeBasePointer[midJ + 2] - 1;
                midK++;
                MapOrder[midK].Size = sizeof(Map);
                MapOrder[midK].KeySpace = (char*)&GetADomainEleMapActiveOrder;
                midK++;
            }
        }
        return true;
    }

    Map CodeBaseInterpreter(&CodeBaseInterpreterParameter, &NullElementSet, CodeBaseInterpreterFunction);

    bool ElementOrderInterpreterFunction(Element& Domain, Element& Range)
    {
        if (Range.Size) {
            delete[] Range.KeySpace;
        }
        Range.Size = GetUIntElement(GetEleOrder(Domain, 1)) * sizeof(Element);
        Range.KeySpace = (char*)new Element[GetUIntElement(GetEleOrder(Domain, 1))];
        return true;
    }

    Map ElementOrderInterpreter(&PermutationDeviceParameterSet, &NullElementSet, ElementOrderInterpreterFunction);

    bool ReleaseCodeBaseMapOrderFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, midJ;
        unsigned int Length = Domain.Size / sizeof(unsigned int);
        Element* MapOrder = (Element*)Range.KeySpace;
        unsigned int* Code = (unsigned int*)Domain.KeySpace;
        for (midI = 0, midJ = 0; midI < Length; midI += 3) {
            if (Code[midI + 1] > 0) {
                delete[] GetEleOrder(MapOrder[midJ], 1).KeySpace;
                delete[] MapOrder[midJ].KeySpace;
                midJ++;
            }
            if (Code[midI + 2] > 0) {
                delete[] GetEleOrder(MapOrder[midJ], 1).KeySpace;
                delete[] MapOrder[midJ].KeySpace;
                midJ++;
            }
            midJ++;
            if (Code[midI + 1] > 0) {
                delete[] GetEleOrder(MapOrder[midJ], 0).KeySpace;
                delete[] MapOrder[midJ].KeySpace;
                midJ++;
            }
            if (Code[midI + 2] > 0) {
                delete[] GetEleOrder(MapOrder[midJ], 0).KeySpace;
                delete[] MapOrder[midJ].KeySpace;
                midJ++;
            }
        }
        Range.Size = 0;
        delete[] Range.KeySpace;
        return true;
    }

    Map ReleaseCodeBaseMapOrder(&UnsignedIntOrderSet, &MapActiveOrderSet, ReleaseCodeBaseMapOrderFunction);

    bool AskAndAnswerExampleTest(Element& Ele, Set& S)
    {
        return Ele.Size == sizeof(Element) * 2;
    }

    Set AskAndAnswerExample(EmptyElement, AskAndAnswerExampleTest);
}