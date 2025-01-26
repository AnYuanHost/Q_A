#include"Solution.h"

namespace Q_A {
    using namespace Solution_Struct;

    bool SolutionSetTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (GetEleOrderSize(Ele) == SolutionOrderSize) {
                return true;
            }
        }
        return false;
    }

    Set SolutionSet(EmptyElement, SolutionSetTest);

    bool NewSolutionFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        GetUIntElement(UIntElement) = SolutionOrderSize;
        UIntNewElementOrderFunction(UIntElement, Range);

        return true;
    }

    Map NewSolution(&NullElementSet, &NullElementSet, NewSolutionFunction);

    bool ReleaseSolutionFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolution(&NullElementSet, &SolutionSet, ReleaseSolutionFunction);
}