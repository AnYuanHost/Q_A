#include"Lex_Base.h"

namespace Q_A {
    bool DeteminingStateEdgeSetTest(Element& Ele, Set& S)
    {
        if (Ele.Size == sizeof(Element) * 5) {
            if (ExpressionSetTest(GetEleOrder(Ele, 1), ExpressionSet) &&
                MapSetTest(GetEleOrder(Ele, 3), MapSet)) {
                return true;
            }
        }
        return false;
    }

    Set DeteminingStateEdgeSet(EmptyElement, DetminingStateEdgeSetTest);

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

    Set DeteminingStateNote(EmptyElement, DeteminingStateNoteTest);

    bool DeteminingStateHeadTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size == sizeof(Element) * 6) {
                if (DeteminingStateNoteTest(GetEleOrder(Ele,1),DeteminingStateNote) &&
                    ActiveMapSetTest(GetEleOrder(Ele,2),ActiveMapSet) &&
                    ActiveMapSetTest(GetEleOrder(Ele,3),ActiveMapSet) &&
                    OrderedPairTest(GetEleOrder(Ele,4),OrderedPairSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 5), ElementOrderSet)) {
                    unsigned int Length = GetEleOrder(Ele, 5).Size / sizeof(Element);
                    for (unsigned int midI = 0; midI < Length; midI++) {
                        if (!DeteminingStateNoteTest(GetEleOrder(GetEleOrder(Ele, 5), midI), DeteminingStateNote)) {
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

    Map SetDeteminingStateEdgeExpression(&ExpressionSet, &ElementOrderSet, SetDeteminingStateEdgeExpressionFunction);

    bool SetDeteminingStateNextStateFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 2) |= Domain;
        return true;
    }

    Map SetDeteminingStateNextState(&DeteminingStateNote, &ElementOIrderSet, SetDeteminingStateNextStateFunction);

    bool SetDeteminingStateEdgeOperationMapFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 3) |= Domain;
        return true;
    }

    Map SetDeteminingStateEdgeOperationMap(&MapSet, &ElemnentOrderSet, SetDeteminingStateEdgeOperationMapFunction);

    bool SetDeteminingStateEdgeTransmitMapFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 4) |= Domain;
        return true;
    }

    Map SetDeteminingStateEdgeTransmitMap(&MapSet, &ElementOrderSet, SetDeteminingStateEdgeTransmitMapFunction);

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

    bool NewDeteminingHeadFunction(Element& Domain, Element& Range)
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
        if (!NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 4))) {
            return false;
        }
        return true;
    }

    Map NewDeteminingHead(&NullElementSet, &NullElementSet, NewDeteminingHeadFunction);
}