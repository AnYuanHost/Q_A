#include"Solution.h"

namespace Q_A {
    using namespace SolutionFactory_Struct;

    bool SolutionFactorySetTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (GetEleOrderSize(Ele) == SolutionFactoryOrderSize) {
                return true;
            }
        }
        return false;
    }

    Set SolutionFactorSet(EmptyElement, SolutionFactorySetTest);

    bool NewSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        GetUIntElement(UIntElement) = SolutionFactoryOrderSize;
        UIntNewElementOrderFunction(UIntElement, Range);

        return true;
    }

    Map NewSolutionFactory(&NullElementSet, &NullElementSet, NewSolutionFactoryFunction);

    bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolutionFactory(&NullElementSet, &SolutionFactorSet, ReleaseSolutionFactoryFunction);

    using namespace SystemSolutionOrder_Struct;

    bool NewKRSSolutionOrderFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        GetUIntElement(UIntElement) = SystemSolutionOrderNumber;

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

    using namespace KRSSolutionManager_Struct;

    bool NewKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        GetUIntElement(UIntElement) = SolutionManagerSize;

        UIntNewElementOrderFunction(UIntElement, Range);
        
        NewKRSSolutionOrderFunction(EmptyElement, GetEleOrder(Range, SystemSolutionOrder));

        return true;
    }

    Map NewKRSSolutionManager(&NullElementSet, &NullElementSet, NewKRSSolutionManagerFunction);

    bool ReleaseKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        ReleaseKRSSolutionOrderFunction(EmptyElement, GetEleOrder(Range, SystemSolutionOrder));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseKRSSolutionManager(&NullElementSet, &ElementOrderSet, ReleaseKRSSolutionManagerFunction);
}