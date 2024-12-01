#include"ElementEnvironment.h"

namespace Q_A {

    using namespace ElementEnvironment;

    Element ElementEnvironment_Root;

    bool ElementEnvironmentSetTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size == sizeof(Element) * 3) {
                if (SuperIndexSetTest(GetEleOrder(Ele, EleEnvSuperIndex), SuperIndexSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, EleEnvOrder), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, EleEnvParameter), ElementOrderSet)) {
                    if (GetEleOrder(Ele, EleEnvParameter).Size / sizeof(Element) != 5) {
                        return false;
                    }
                    for (unsigned int midI = 0; midI < 5; midI++) {
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, EleEnvParameter), midI), UIntSet)) {
                            return false;
                        }
                    }
                    return true;
                }
            }
        }
        return false;
    }

    Set ElementEnvironmentSet(EmptyElement, ElementEnvironmentSetTest);

    bool NewElementEnvironmentFunction(Element& Domain, Element& Range)
    {
        Element midUIntElement;
        NewUIntElementFunction(EmptyElement, midUIntElement);
        GetUIntElement(midUIntElement) = 3;
        UIntNewElementOrderFunction(midUIntElement, Range);
        ZeroElementFunction(EmptyElement, GetEleOrder(Range, EleEnvSuperIndex));
        ZeroElementFunction(EmptyElement, GetEleOrder(Range, EleEnvOrder));
        GetUIntElement(midUIntElement) = 5;
        UIntNewElementOrderFunction(midUIntElement, GetEleOrder(Range, EleEnvParameter));

        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd));
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd)) = 0;
        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd));
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd)) = 0;
        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize)) = 32;
        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageExpand));
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageExpand)) = 2;
        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageRetain));
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageRetain)) = 3;

        return true;
    }

    Map NewElementEnvironment(&NullElementSet, &NullElementSet, NewElementEnvironmentFunction);

    bool ElementEnvironmentSetSuperIndexFunction(Element& Domain, Element& Range)
    {
        GetEleOrder(Range, EleEnvSuperIndex) &= Domain;
        return true;
    }

    Map ElementEnvironmentSetSuperIndex(&SuperIndexSet, &ElementEnvironmentSet, ElementEnvironmentSetSuperIndexFunction);

    bool ElementEnvironmentGetSuperIndexFunction(Element& Domain, Element& Range)
    {
        Range &= GetEleOrder(Domain, EleEnvSuperIndex);
        return true;
    }

    Map ElementEnvironmentGetSuperIndex(&ElementEnvironmentSet, &NullElementSet, ElementEnvironmentGetSuperIndexFunction);

    bool ElementEnvironmentExpandFunction(Element& Domain, Element& Range)
    {
        unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd));
        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd));
        
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));

        unsigned int OrderSize = GetEleOrder(Range, EleEnvOrder).Size / sizeof(Element);
        
        if (PageEnd == OrderSize && End == 0) {
            unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvParameter));
            Element UIntElement;
            NewUIntElementFunction(EmptyElement, UIntElement);
            GetUIntElement(UIntElement) = OrderSize + ExpandSize;
            Element midOrder;
            UIntNewElementOrderFunction(UIntElement, midOrder);
            for (unsigned int midI = 0; midI < OrderSize; midI++) {
                GetEleOrder(midOrder, midI) &= GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI);
            }
            GetUIntElement(UIntElement) = PageSize;
            for (unsigned int midI = 0; midI < ExpandSize; midI++) {
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(midOrder, midI + OrderSize));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvOrder));
            GetEleOrder(Range, EleEnvOrder) &= midOrder;
        }

        End++;
        if (End == PageSize) {
            End = 0;
            PageEnd++;
        }

        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd)) = PageEnd;
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd)) = End;

        return true;
    }

    Map ElementEnvironmentExpand(&NullElementSet, &ElementEnvironmentSet, ElementEnvironmentExpandFunction);

    bool ElementEnvironmentGetElementFunction(Element& Domain, Element& Range)
    {
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvPageSize));
        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
        Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvOrder), Address / PageSize), Address % PageSize);
        return true;
    }

    Map ElementEnvironmentGetElement(&OrderedPairSet, &NullElementSet, ElementEnvironmentGetElementFunction);

    bool ElementEnvironmentPutElementFunction(Element& Domain, Element& Range)
    {
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));
        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
        GetEleOrder(GetEleOrder(GetEleOrder(Range, EleEnvOrder), Address / PageSize), Address % PageSize) &= GetEleOrder(Domain, 1);
        return true;
    }

    Map ElementEnvironmentPutElement(&OrderedPairSet, &ElementEnvironmentSet, &ElementEnvironmentPutElementFunction);

    bool ElementEnvironmentRetainFunction(Element& Domain, Element& Range)
    {
        unsigned int midI;

        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));
        unsigned int AimEndAddress = GetUIntElement(Domain);
        unsigned int PageRatain = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageRetain));

        unsigned int OrderSize = GetEleOrder(Range, EleEnvOrder).Size / sizeof(Element);

        if (AimEndAddress == 0) {
            if (OrderSize >= PageRatain) {
                Element midUIntElement;
                NewUIntElementFunction(EmptyElement, midUIntElement);
                GetUIntElement(midUIntElement) = PageRatain;
                Element midEleOrder;
                UIntNewElementOrderFunction(midUIntElement, midEleOrder);
                for (midI = 0; midI < PageRatain; midI++) {
                    GetEleOrder(midEleOrder, midI) &= GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI);
                }
                for (midI; midI < OrderSize; midI++) {
                    ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI));
                }
                ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvOrder));
                GetEleOrder(Range, EleEnvOrder) &= midEleOrder;
            }
        }
        else if (((AimEndAddress - 1) / PageSize + PageRatain) < OrderSize) {
            unsigned int AimPage = (AimEndAddress - 1) / PageSize + PageRatain;
            Element midUIntElement;
            NewUIntElementFunction(EmptyElement, midUIntElement);
            GetUIntElement(midUIntElement) = AimPage;
            Element midEleOrder;
            UIntNewElementOrderFunction(midUIntElement, midEleOrder);
            for (midI = 0; midI < AimPage; midI++) {
                GetEleOrder(midEleOrder, midI) &= GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI);
            }
            for (midI; midI < OrderSize; midI++) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvOrder));
            GetEleOrder(Range, EleEnvOrder) &= midEleOrder;
        }

        return true;
    }

    Map ElementEnvironmentRetain(&UIntSet, &ElementEnvironmentSet, &ElementEnvironmentRetainFunction);

    bool ElementEnvironmentNextAddressFunction(Element& Domain, Element& Range)
    {
        GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd))
            * GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize))
            + GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd));
        return true;
    }

    Map ElementEnvironmentNextAddress(&ElementEnvironmentSet, &UIntSet, ElementEnvironmentNextAddressFunction);

    bool ReleaseElementEnvironmentFunction(Element& Domain, Element& Range)
    {
        unsigned int midI;

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvSuperIndex));

        for (midI = 0; midI < GetEleOrder(Range, EleEnvOrder).Size / sizeof(Element);midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvOrder));

        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd));
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd));
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageExpand));
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageRetain));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvParameter));

        return true;
    }

    Map ReleaseElementEnvironment(&NullElementSet, &ElementEnvironmentSet, &ReleaseEelemntEnvironmentFunction);

    namespace Code_Test {
        bool NewElementEnvironmentTestFunction(Element& Domain, Element& Range)
        {
            Element BoolElement;
            NewBoolElementFunction(EmptyElement, BoolElement);

            bool ExcState;

            try {
                NewElementEnvironmentFunction(EmptyElement, GetEleOrder(Range, 0));

                throw Element(ExceptionCode::Success, nullptr);
            }
            catch (Element& MapException) {

                try {

                    if (NullElementSetTest(MapException, NullElementSet)) {
                        GetBoolElement(BoolElement) = ElementEnvironmentSetTest(GetEleOrder(Range, 0), ElementEnvironmentSet);

                        BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

                        throw Element(ExceptionCode::Success, nullptr);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;

                        BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

                        throw Element(ExceptionCode::Success, nullptr);
                    }

                }
                catch (Element& TestException) {
                    if (NullElementSetTest(MapException, NullElementSet) &&
                        NullElementSetTest(TestException, NullElementSet)) {
                        throw Element(ExceptionCode::Success, nullptr);
                    }
                    else {
                        try {
                            ExcState = false;

                            Element PairException;
                            NewOrderedPairFunction(EmptyElement, PairException);
                            GetEleOrder(PairException, 0) &= MapException;
                            GetEleOrder(PairException, 1) &= TestException;

                            ExcState = true;
                            throw PairException;
                        }
                        catch (Element& ExcException) {
                            if (ExcState) {
                                throw ExcException;
                            }
                            else {
                                throw Element(ExceptionCode::ExceptionException, nullptr);
                            }
                        }
                    }
                }
            }

            return true;
        }

        Map NewElementEnvironmentTest(&NullElementSet, &OrderedPairSet, NewElementEnvironmentTestFunction);

        bool ElementEnvironmentExpandTestFunction(Element& Domain, Element& Range)
        {
            Element BoolElement;
            NewBoolElementFunction(EmptyElement, BoolElement);

            bool ExcState;

            unsigned int midI;

            for (midI = 0; midI < 100; midI++) {
                try {
                    ElementEnvironmentExpandFunction(EmptyElement, GetEleOrder(Range, 0));

                    unsigned int Test = std::ios::app;

                    throw Element(ExceptionCode::Success, nullptr);
                }
                catch (Element MapException) {

                }

                GetBoolElement(BoolElement) = (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageEnd)) *
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize)) +
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvEnd))) == midI + 1;

                BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));
            }

            return true;
        }

        Map ElementEnvironmentExpandTest(&NullElementSet, &OrderedPairSet, ElementEnvironmentExpandTestFunction);

        bool ReleaseElementEnvironmentTestFunction(Element& Domain, Element& Range)
        {
            ReleaseElementEnvironmentFunction(EmptyElement, GetEleOrder(Range, 1));

            return true;
        }

        Map ReleaseElementEnvironmentTest(&NullElementSet, &OrderedPairSet, ReleaseElementEnvironmentTestFunction);

        bool EleEnvTotalTestFunction(Element& Domain, Element& Range)
        {
            Element UnitScore;
            NewTestScorePairFunction(EmptyElement, UnitScore);

            Element midScore;
            NewTestScorePairFunction(EmptyElement, midScore);

            Element EleEnvElement;

            Element TestParameterPair;
            NewOrderedPairFunction(EmptyElement, TestParameterPair);

            GetEleOrder(TestParameterPair, 0) &= EleEnvElement;
            GetEleOrder(TestParameterPair, 1) |= UnitScore;

            NewElementEnvironmentTestFunction(EmptyElement, TestParameterPair);

            EleEnvElement &= GetEleOrder(TestParameterPair, 0);

            GetEleOrder(TestParameterPair, 0) |= Range;

            AddTestScorePairFunction(TestParameterPair, Range);

            ZeroTestScorePairFunction(EmptyElement, UnitScore);

            GetEleOrder(TestParameterPair, 0) |= EleEnvElement;
            GetEleOrder(TestParameterPair, 1) |= UnitScore;

            ElementEnvironmentExpandTestFunction(EmptyElement, TestParameterPair);

            GetEleOrder(TestParameterPair, 0) |= Range;

            AddTestScorePairFunction(TestParameterPair, Range);

            ZeroTestScorePairFunction(EmptyElement, UnitScore);

            return false;
        }

        Map EleEnvTotalTest(&NullElementSet, &TestScorePair , EleEnvTotalTestFunction);
    }
}