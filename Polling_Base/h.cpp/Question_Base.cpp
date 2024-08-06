#include"Question_Base.h"

namespace Q_A {
    bool QuestionFlowNodeTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size / sizeof(Element) == 5) {
                if (ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
                    MapSetTest(GetEleOrder(Ele, 2), MapSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 3), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 4), ElementOrderSet)) {
                    return true;
                }
            }
        }
        return false;
    }

    Set QuestionFlowNode(EmptyElement, QuestionFlowNodeTest);

    bool NewQuestionFlowNodeFunction(Element& Domain, Element& Range)
    {
        Range.Size = sizeof(Element) * 5;
        Range.KeySpace = new char[Range.Size];
        if (Range.KeySpace == nullptr) {
            return false;
        }
        GetEleOrder(Range, 0) |= EmptyElement;
        GetEleOrder(Range, 1) |= EmptyElement;
        GetEleOrder(Range, 2) |= EmptyElement;
        GetEleOrder(Range, 3) |= EmptyElement;
        GetEleOrder(Range, 4) |= EmptyElement;
        return true;
    }

    Map NewQuestionFlowNode(&NullElementSet, &NullElementSet, NewQuestionFlowNodeFunction);

    bool ReleaseQuestionFlowNodeFunction(Element& Domain, Element& Range) {
        unsigned int midI;
        unsigned int Number;
        Number = GetEleOrder(Range, 0).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));
        Number = GetEleOrder(Range, 1).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
        Number = GetEleOrder(Range, 3).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 3), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 3));
        Number = GetEleOrder(Range, 4).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 4), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 4));
        ReleaseElementFunction(EmptyElement, Range);
        return true;
    }

    Map ReleaseQuestionFlowNode(&NullElementSet, &QuestionFlowNode, ReleaseQuestionFlowNodeFunction);
}