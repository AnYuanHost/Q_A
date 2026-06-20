#include"Lex_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Math/h.cpp/All_Math.h"
#include"Stream_Base.h"

namespace Q_A {
    bool DeteminingStateEdgeSetTest(Element& Ele, Set& S)
    {
        if (Ele.Size == sizeof(Element) * 5) {
            if (ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
                MapSetTest(GetEleOrder(Ele, 3), MapSet)) {
                unsigned int Length = GetEleOrder(Ele, 1).Size / sizeof(Element);
                for (unsigned int midI = 0; midI < 0; midI++) {
                    if (!ExpressionSetTest(GetEleOrder(GetEleOrder(Ele, 1), midI), ExpressionSet)) {
                        return false;
                    }
                }
                return true;
            }
        }
        return false;
    }

    Set DeteminingStateEdgeSet(EmptyElement, DeteminingStateEdgeSetTest);

    bool DeteminingStateNoteTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            unsigned int Length = Ele.Size / sizeof(Element);
            for (unsigned int midI = 0; midI < Length; midI++) {
                if (!DeteminingStateEdgeSetTest(GetEleOrder(Ele, midI), DeteminingStateEdgeSet)) {
                    return false;
                }
            }
            return true;
        }
        return false;
    }

    Set DeteminingStateNoteSet(EmptyElement, DeteminingStateNoteTest);

    bool DeteminingStateHeadTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size == sizeof(Element) * 6) {
                if (DeteminingStateNoteTest(GetEleOrder(Ele,1),DeteminingStateNoteSet) &&
                    ActiveMapSetTest(GetEleOrder(Ele,2),ActiveMapSet) &&
                    ActiveMapSetTest(GetEleOrder(Ele,3),ActiveMapSet) &&
                    OrderedPairTest(GetEleOrder(Ele,4),OrderedPairSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 5), ElementOrderSet)) {
                    unsigned int Length = GetEleOrder(Ele, 5).Size / sizeof(Element);
                    for (unsigned int midI = 0; midI < Length; midI++) {
                        if (!DeteminingStateNoteTest(GetEleOrder(GetEleOrder(Ele, 5), midI), DeteminingStateNoteSet)) {
                            return false;
                        }
                    }
                    return true;
                }
            }
        }
        return false;
    }

    Set DeteminingStateHead(EmptyElement, DeteminingStateHeadTest);

    bool NewDeteminingStateEdgeFunction(Element& Domain, Element& Range)
    {
        Range.Size = sizeof(Element) * 5;
        Range.KeySpace = new char[Range.Size];
        if (Range.KeySpace == nullptr) {
            return false;
        }
        return true;
    }

    Map NewDeteminingStateEdge(&NullElementSet, &NullElementSet, NewDeteminingStateEdgeFunction);

    bool SetDeteminingStateEdgeExpressionFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 1) &= Domain;
        return true;
    }

    Map SetDeteminingStateEdgeExpression(&ElementOrderSet, &ElementOrderSet, SetDeteminingStateEdgeExpressionFunction);

    bool SetDeteminingStateNextStateFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 2) |= Domain;
        return true;
    }

    Map SetDeteminingStateNextState(&DeteminingStateNoteSet, &ElementOrderSet, SetDeteminingStateNextStateFunction);

    bool SetDeteminingStateEdgeOperationMapFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 3) |= Domain;
        return true;
    }

    Map SetDeteminingStateEdgeOperationMap(&MapSet, &ElementOrderSet, SetDeteminingStateEdgeOperationMapFunction);

    bool SetDeteminingStateEdgeTransmitElementFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 4) |= Domain;
        return true;
    }

    Map SetDeteminingStateEdgeTransmitElement(&UniversalSet, &ElementOrderSet, SetDeteminingStateEdgeTransmitElementFunction);

    bool GetDeteminingStateEdgeExpressionFunction(Element& Domain, Element& Range)
    {
        Range &= GetEleOrder(Domain, 1);
        return true;
    }

    Map GetDeteminingStateEdgeExpression(&DeteminingStateEdgeSet, &NullElementSet, GetDeteminingStateEdgeExpressionFunction);

    bool SetDeteminingStateNoteByEdgeFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, GetUIntElement(GetEleOrder(Domain, 1))) &= GetEleOrder(Domain, 0);
        return true;
    }

    Map SetDeteminingStateNoteByEdge(&UniversalIndexPair, &ElementOrderSet, SetDeteminingStateNoteByEdgeFunction);

    bool NewDeteminingStateHeadFunction(Element& Domain, Element& Range)
    {
        Range.Size = sizeof(Element) * 6;
        Range.KeySpace = new char[Range.Size];
        if (Range.KeySpace == nullptr) {
            return false;
        }
        if (!NewActiveMapFunction(EmptyElement, GetEleOrder(Range, 2)) ||
            !NewActiveMapFunction(EmptyElement, GetEleOrder(Range, 3))) {
            return false;
        }
        GetEleOrder(GetEleOrder(Range, 3), 2).KeySpace = (char*)&CarePointer;
        if (!NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 4))) {
            return false;
        }
        return true;
    }

    Map NewDeteminingStateHead(&NullElementSet, &NullElementSet, NewDeteminingStateHeadFunction);

    bool SetDeteminingStateHeadStreamFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 0) |= Domain;
        return true;
    }

    Map SetDeteminingStateHeadStream(&StreamSet, &ElementOrderSet, SetDeteminingStateHeadStreamFunction);

    bool SetDeteminingStateHeadNodeOrderFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 5) |= Domain;
        return true;
    }

    Map SetDeteminingStateHeadNodeOrder(&ElementOrderSet, &ElementOrderSet, SetDeteminingStateHeadNodeOrderFunction);

    bool SetDeteminingStateHeadFirstNodeFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 1) |= GetEleOrder(GetEleOrder(Range, 5), GetUIntElement(Domain));
        return true;
    }

    Map SetDeteminingStateHeadFirstNode(&UIntSet, &ElementOrderSet, SetDeteminingStateHeadFirstNodeFunction);

    bool JumpDeteminingStateFunction(Element& Domain, Element& Range)
    {
        Element* midElement;
        midElement = &GetEleOrder(Range, 1);
        Element* midEdge;
        unsigned int NextNodeNumber = midElement->Size / sizeof(Element);
        for (unsigned int midI = 0; midI < NextNodeNumber; midI++) {
            midEdge = &GetEleOrder(*midElement, midI);
            GetEleOrder(*midEdge, 0) &= GetEleOrder(Range, 0);
            for (unsigned int midJ = 0; midJ < GetEleOrder(*midEdge, 1).Size / sizeof(Element); midJ++) {

            }
            GetExpressionValueFunction(EmptyElement,GetEleOrder(*midEdge, 1));
            GetEleOrder(Range, 0) &= GetEleOrder(*midEdge, 0);
            if (GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(*midEdge, 1), 1), 1))) {
                GetEleOrder(GetEleOrder(Range, 2), 2) |= GetEleOrder(*midEdge, 3);
                if (GetMapElement(GetEleOrder(*midEdge, 3)).Domain->TestFunction(EmptyElement, *GetMapElement(GetEleOrder(*midEdge, 3)).Domain)) {
                    GetEleOrder(GetEleOrder(Range, 2), 0) &= GetEleOrder(Range, 0);
                    ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, 2));
                }
                else {
                    GetEleOrder(GetEleOrder(Range, 4), 1) &= GetEleOrder(Range, 0);
                    GetEleOrder(GetEleOrder(Range, 2), 0) &= GetEleOrder(Range, 4);
                    ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, 2));
                    GetEleOrder(Range, 4) &= GetEleOrder(GetEleOrder(Range, 2), 0);
                    GetEleOrder(Range, 0) &= GetEleOrder(GetEleOrder(Range, 4), 1);

                }
                GetEleOrder(Range, 0) &= GetEleOrder(GetEleOrder(Range, 2), 0);
                GetEleOrder(GetEleOrder(Range, 3), 0) &= GetEleOrder(GetEleOrder(Range, 2), 1);
                GetEleOrder(GetEleOrder(Range, 3), 1) |= GetEleOrder(*midEdge, 4);
                ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, 3));
                GetEleOrder(Range, 1) |= GetEleOrder(*midEdge, 2);
                return true;
            }
        }
        return false;
    }

    Map JumpDeteminingState(&NullElementSet, &DeteminingStateHead, JumpDeteminingStateFunction);

    bool ReleaseDeteminingStateHeadFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 4), 0));
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 4), 1));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 4));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 2));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 3));
        ReleaseElementFunction(EmptyElement, Range);
        return true;
    }

    Map ReleaseDeteminingStateHead(&NullElementSet, &DeteminingStateHead, ReleaseDeteminingStateHeadFunction);
}