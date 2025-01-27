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

    using namespace SolutionOrder_Struct;

    bool NewKRSSolutionOrderFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        GetUIntElement(UIntElement) = SolutionOrderNumber;

        UIntNewElementOrderFunction(UIntElement, Range);

        return true;
    }

    Map NewKRSSolutionOrder(&NullElementSet, &NullElementSet, NewKRSSolutionOrderFunction);

    bool ReleaseKRSSolutionOrderFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseKRSSolutionOrder(&NullElementSet, &ElementOrderSet, ReleaseKRSSolutionOrderFunction);

    using namespace SolutionManager_Struct;

    bool NewSolutionManagerFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        GetUIntElement(UIntElement) = SolutionManagerSize;

        UIntNewElementOrderFunction(UIntElement, Range);
        
        NewKRSSolutionOrderFunction(EmptyElement, GetEleOrder(Range, SolutionOrderToKRS));

        return true;
    }

    Map NewSolutionManager(&NullElementSet, &NullElementSet, NewSolutionManagerFunction);

    bool ReleaseSolutionManagerFunction(Element& Domain, Element& Range)
    {
        ReleaseKRSSolutionOrderFunction(EmptyElement, GetEleOrder(Range, SolutionOrderToKRS));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolutionManager(&NullElementSet, &ElementOrderSet, ReleaseSolutionManagerFunction);
}