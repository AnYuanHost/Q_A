#include "StandedTernaryForm.h"

namespace Q_A {
    bool StandedTernaryFormTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size == sizeof(Element) * 5) {
                if (StreamSetTest(GetEleOrder(Ele, 0),StreamSet) &&
                    StreamSetTest(GetEleOrder(Ele, 1), StreamSet)&&
                    StreamSetTest(GetEleOrder(Ele, 2), StreamSet)&&
                    StreamSetTest(GetEleOrder(Ele, 3), StreamSet)&&
                    StreamSetTest(GetEleOrder(Ele, 4), StreamSet)) {
                    return true;
                }
            }
        }
        return false;
    }

    Set StandedTernaryForm(EmptyElement, StandedTernaryFormTest);

    bool StandedTernaryFormExecuteFunction(Element& Domain, Element& Range)
    {
        Element midMap(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
        Element Parameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
        Element midUInt1(sizeof(unsigned int), new char[sizeof(unsigned int)]);
        Element midUInt2(sizeof(unsigned int), new char[sizeof(unsigned int)]);
        Element midEle;
        Element SuperIndex;
        bool State1 = true, State2 = true;
        if (midMap.KeySpace == nullptr ||
            Parameter.KeySpace == nullptr ||
            midUInt1.KeySpace == nullptr ||
            midUInt2.KeySpace == nullptr) {
            return false;
        }

        ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(Range, 0), 0), SuperIndex);
        SuperIndexToElementRQFunction(SuperIndex, GetEleOrder(midMap, 2));
        ReleaseElementFunction(EmptyElement, SuperIndex);
        
        GetEleOrder(Parameter, 0) |= GetEleOrder(Range, 1);
        GetEleOrder(Parameter, 1) |= GetEleOrder(GetEleOrder(Range, 0), 1);
        GetEleOrder(Parameter, 2) |= GetEleOrder(GetEleOrder(Range, 0), 2);

        SelectElementEnvironmentFunction(Parameter, midUInt1);

        if (GetUIntElement(midUInt1) == UINT_MAX) {
            
            return false;
        }
        else {
            GetEleOrder(midMap, 1) &= GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), 0), GetUIntElement(midUInt1));
        }

        GetEleOrder(Parameter, 1) |= GetEleOrder(GetEleOrder(Range, 0), 3);
        GetEleOrder(Parameter, 2) |= GetEleOrder(GetEleOrder(Range, 0), 4);

        SelectElementEnvironmentFunction(Parameter, midUInt2);

        if (GetUIntElement(midUInt2) == UINT_MAX) {
            return false;
        }

        GetEleOrder(midMap, 2) &= GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), 0), GetUIntElement(midUInt2));
        
        return false;
    }

    Map StandedTernaryFormExecute(&NullElementSet, &OrderedPairSet, StandedTernaryFormExecuteFunction);
}
