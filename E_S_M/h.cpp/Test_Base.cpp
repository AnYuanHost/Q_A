#include"Test_Base.h"
#include"Exception.h"

namespace Q_A {
    bool TestScorePairTest(Element& Ele, Set& S)
    {
        if (OrderedPairTest(Ele, OrderedPairSet)) {
            if (UIntSetTest(GetEleOrder(Ele, 0), UIntSet) &&
                UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
                if (GetUIntElement(GetEleOrder(Ele, 0)) <=
                    GetUIntElement(GetEleOrder(Ele, 1))) {
                    return true;
                }
            }
        }
        return false;
    }

    Set TestScorePair(EmptyElement, TestScorePairTest);

    bool NewTestScorePairFunction(Element& Domain, Element& Range)
    {
        NewOrderedPairFunction(EmptyElement, Range);
        NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
        NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
        return true;
    }

    Map NewTestScorePair(&NullElementSet, &NullElementSet, NewTestScorePairFunction);

    bool ZeroTestScorePairFunction(Element& Domain, Element& Range)
    {
        GetUIntElement(GetEleOrder(Range, 0)) = 0;
        GetUIntElement(GetEleOrder(Range, 1)) = 0;
        return true;
    }

    Map ZeroTestScorePair(&NullElementSet, &TestScorePair, ZeroTestScorePairFunction);

    bool BoolAddTestScorePairFunction(Element& Domain, Element& Range)
    {
        if (GetBoolElement(Domain)) {
            GetUIntElement(GetEleOrder(Range, 0))++;
        }
        GetUIntElement(GetEleOrder(Range, 1))++;
        return true;
    }

    Map BoolAddTestScorePair(&BoolSet, &TestScorePair, BoolAddTestScorePairFunction);

    bool AddTestScorePairFunction(Element& Domain, Element& Range)
    {
        GetUIntElement(GetEleOrder(Range, 0)) =
            GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), 0)) +
            GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), 0));
        GetUIntElement(GetEleOrder(Range, 1)) =
            GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), 1)) +
            GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), 1));
        return true;
    }

    Map AddTestScorePair(&OrderedPairSet, &TestScorePair, AddTestScorePairFunction);

    bool ReleaseTestScorePairFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
        ReleaseElementFunction(EmptyElement, Range);
        return true;
    }

    Map ReleaseTestScorePair(&NullElementSet, &TestScorePair, ReleaseTestScorePairFunction);

    namespace Code_Method{
        unsigned int GetTestScorePair(Element& Pair, unsigned int Index)
        {
            return GetUIntElement(GetEleOrder(Pair, Index));
        }


    }
}