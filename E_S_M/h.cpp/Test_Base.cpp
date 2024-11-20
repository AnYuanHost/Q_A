#include"Test_Base.h"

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
}