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

    bool AntecedentQuestionResetSizeFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, Number;
        Number = GetEleOrder(Range, 0).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));
        Number = GetUIntElement(Domain);
        GetEleOrder(Range, 0).Size = Number * sizeof(Element);
        GetEleOrder(Range, 0).KeySpace = new char[GetEleOrder(Range, 0).Size];
        if (GetEleOrder(Range, 0).KeySpace == nullptr) {
            return false;
        }
        return true;
    }

    Map AntecedentQuestionResetSize(&UIntSet, &QuestionFlowNode, AntecedentQuestionResetSizeFunction);

    bool AntecedentQuestionResetFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Domain, 1))));
        return CopyElementFunction(GetEleOrder(Domain,0), GetEleOrder(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Domain, 1))));
    }

    Map AntecedentQuestionReset(&OrderedPairSet, &QuestionFlowNode, AntecedentQuestionResetFunction);

    bool PostQuestionResetSizeFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, Number;
        Number = GetEleOrder(Range, 1).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
        Number = GetUIntElement(Domain);
        GetEleOrder(Range, 1).Size = Number * sizeof(Element);
        GetEleOrder(Range, 1).KeySpace = new char[GetEleOrder(Range, 0).Size];
        if (GetEleOrder(Range, 1).KeySpace == nullptr) {
            return false;
        }
        return true;
    }

    Map PostQuestionResetSize(&UIntSet, &QuestionFlowNode, PostQuestionResetSizeFunction);

    bool PostQuestionResetFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), GetUIntElement(GetEleOrder(Domain, 1))));
        return CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(Range, 1), GetUIntElement(GetEleOrder(Domain, 1))));
    }

    Map PostQuestionReset(&OrderedPairSet, &QuestionFlowNode, PostQuestionResetFunction);

    bool QuestionDomainResetSizeFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, Number;
        Number = GetEleOrder(Range, 3).Size / sizeof(Element);
        for (midI = 0; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 3), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 3));
        Number = GetUIntElement(Domain);
        GetEleOrder(Range, 3).Size = Number * sizeof(Element);
        GetEleOrder(Range, 3).KeySpace = new char[GetEleOrder(Range, 3).Size];
        if (GetEleOrder(Range, 3).KeySpace == nullptr) {
            return false;
        }
        return true;
    }

    Map QuestionDomainResetSize(&UIntSet, &QuestionFlowNode, QuestionDomainResetSizeFunction);

    bool QuestionDomainResetFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 3), GetUIntElement(GetEleOrder(Domain, 1))));
        return CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(Range, 3), GetUIntElement(GetEleOrder(Domain, 1))));
    }

    Map QuestionDomainReset(&OrderedPairSet, &QuestionFlowNode, QuestionDomainResetFunction);

    bool QuestionRangeResetSizeFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, Number;
        Number = GetEleOrder(Range, 4).Size / sizeof(Element);
        for (midI = 4; midI < Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 4), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 4));
        Number = GetUIntElement(Domain);
        GetEleOrder(Range, 4).Size = Number * sizeof(Element);
        GetEleOrder(Range, 4).KeySpace = new char[GetEleOrder(Range, 4).Size];
        if (GetEleOrder(Range, 4).KeySpace == nullptr) {
            return false;
        }
        return true;
    }

    Map QuestionRangeResetSize(&UIntSet, &QuestionFlowNode, QuestionDomainResetFunction);

    bool QuestionRangeResetFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 4), GetUIntElement(GetEleOrder(Domain, 1))));
        return CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(Range, 4), GetUIntElement(GetEleOrder(Domain, 1))));
    }

    Map QuestionRangeReset(&OrderedPairSet, &QuestionFlowNode, QuestionRangeResetFunction);

    bool QuestionMapResetFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, 2) |= Domain;
        return true;
    }

    Map QuestionMapReset(&MapSet, &QuestionFlowNode, QuestionMapResetFunction);

    bool QAFlowGraphTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size / sizeof(Element) == 4) {
                if (ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 2), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, 3), ElementOrderSet)) {
                    unsigned int midI, Size;
                    Size = GetEleOrder(Ele, 0).Size / sizeof(Element);
                    for (midI = 0; midI < Size; midI++) {
                        if (!QuestionFlowNodeTest(GetEleOrder(GetEleOrder(Ele, 0), midI), QuestionFlowNode)) {
                            return false;
                        }
                    }
                    Size = GetEleOrder(Ele, 1).Size / sizeof(Element);
                    for (midI = 0; midI < Size; midI++) {
                        if (!QuestionFlowNodeTest(GetEleOrder(GetEleOrder(Ele, 1), midI), QuestionFlowNode)) {
                            return false;
                        }
                    }
                    Size = GetEleOrder(Ele, 2).Size / sizeof(Element);
                    for (midI = 0; midI < Size; midI++) {
                        if (!QuestionFlowNodeTest(GetEleOrder(GetEleOrder(Ele, 2), midI), QuestionFlowNode)) {
                            return false;
                        }
                    }
                    Size = GetEleOrder(Ele, 3).Size / sizeof(Element);
                    for (midI = 0; midI < Size; midI++) {
                        if (!QuestionFlowNodeTest(GetEleOrder(GetEleOrder(Ele, 3), midI), QuestionFlowNode)) {
                            return false;
                        }
                    }
                    return true;
                }
            }
        }
        return false;
    }

    Set QAFlowGraph(EmptyElement, QAFlowGraphTest);

    bool NewQAFlowGraphFunction(Element& Domain, Element& Range)
    {
        Range.Size = sizeof(Element) * 4;
        Range.KeySpace = new char[Range.Size];
        if (Range.KeySpace == nullptr) {
            return false;
        }
        return true;
    }

    Map NewQAFlowGraph(&NullElementSet, &NullElementSet, NewQAFlowGraphFunction);

    bool ReleaseQAFlowGraphFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, midJ, Size;
        for (midJ = 0; midJ < 4; midJ++) {
            Size = GetEleOrder(Domain, midJ).Size / sizeof(Element);
            for (midI = 0; midI < Size; midI++) {
                if (!GetMapElement(Domain).MapActive(EmptyElement, GetEleOrder(GetEleOrder(Range, midJ), midI))) {
                    return false;
                }
            }
            if (!ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midJ))) {
                return false;
            }
        }
        if (!ReleaseElementFunction(EmptyElement, Range)) {
            return false;
        }
        return true;
    }

    Map ReleaseQAFlowGraph(&MapSet, &QAFlowGraph, ReleaseQAFlowGraphFunction);

}