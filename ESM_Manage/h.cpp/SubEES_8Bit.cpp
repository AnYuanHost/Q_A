#include"SubEES_8Bit.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ElementEnvironment.h"
#include"EES_Base.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
    bool _8BitSetTest(Element& Ele, Set& S)
    {
        return Ele.Size == 1;
    }

    Set _8BitSet(EmptyElement, _8BitSetTest);

    bool New8BitElementFunction(Element& Domain, Element& Range)
    {
        Range.Size = 1;
        Range.KeySpace = new char[1];
        if (Range.KeySpace == nullptr) {
            throw Element(ExceptionCode::MemoryOut, nullptr);
        }
        Range.KeySpace[0] = 0;
        return true;
    }

    Map New8BitElement(&NullElementSet, &NullElementSet, New8BitElementFunction);

    bool _8BitSearcherTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size == sizeof(Element) * 3) {
                if (SuperIndexSetTest(GetEleOrder(Ele, SEES_8Bit_SuperIndex), SuperIndexSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, SEES_8Bit_Order), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, SEES_8Bit_Parameter), ElementOrderSet)) {
                    if (GetEleOrder(Ele, SEES_8Bit_Order).Size == sizeof(Element) * UCHAR_MAX * 2) {
                        unsigned int midI;
                        for (midI = 0; midI < UCHAR_MAX; midI++) {
                            if (!_8BitSetTest(GetEleOrder(GetEleOrder(Ele, 1), midI * 3), _8BitSet)) {
                                break;
                            }
                        }
                        if (midI != UCHAR_MAX) {
                            return false;
                        }
                    }
                    if (GetEleOrder(Ele, SEES_8Bit_Parameter).Size == sizeof(Element) * 2){
                        if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_8Bit_Parameter), SEES_8Bit_First), UIntSet) &&
                            UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy), UIntSet)) {
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    Set _8BitSearcher(EmptyElement, _8BitSearcherTest);

    bool New8BitSearcherFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        GetUIntElement(UIntElement) = 3;
        UIntNewElementOrderFunction(UIntElement, Range);

        ZeroElementFunction(EmptyElement, GetEleOrder(Range, SEES_8Bit_SuperIndex));

        GetUIntElement(UIntElement) = (UCHAR_MAX + 1) * 3;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SEES_8Bit_Order));

        for (unsigned int midI = 0; midI <= UCHAR_MAX; midI++) {
            New8BitElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), midI * 3));
        }

        GetUIntElement(UIntElement) = 2;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SEES_8Bit_Parameter));

        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First));
        NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy));

        GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First)) = UINT_MAX;
        GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy)) = UINT_MAX;

        return true;
    }

    Map New8BitSearcher(&NullElementSet, &NullElementSet, New8BitSearcherFunction);

    bool Select8BitSearcherFunction(Element& Domain, Element& Range)
    {
        unsigned int Address = Get8BitElement(GetEleOrder(Domain, 0));
        if (Get8BitElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), Address * 3)) == 0) {
            GetUIntElement(Range) = UINT_MAX;
        }
        else {
            GetUIntElement(Range) = Address;
        }
        return true;
    }

    Map Select8BitSearcher(&OrderedPairSet, &UIntSet, Select8BitSearcherFunction);

    bool Sort8BitSearcherFunction(Element& Domain, Element& Range)
    {
        unsigned int UIntAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy));
        unsigned int midI, midJ;
        unsigned int LeastAddress;

        bool BoolState;

        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);
        Element BoolElement;
        NewBoolElementFunction(EmptyElement, BoolElement);

        for (midI = UCHAR_MAX + 1; midI > UIntAddress; midI--) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (UIntAddress * 3) + 1);
            LeastAddress = UIntAddress;
            BoolState = true;
            for (midJ = UIntAddress + 1; midJ < midI; midJ++) {
                if (Get8BitElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), midJ * 3)) == 0 &&
                    !NullElementSetTest(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (midJ * 3) + 1), NullElementSet)) {
                    GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (midJ * 3) + 1);
                    SuperIndexGreaterFunction(ParaPair, BoolElement);
                    if (GetBoolElement(BoolElement)) {
                        SwapElementFunction(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (LeastAddress * 3) + 1),
                            GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (midJ * 3) + 1));
                    }
                    LeastAddress = midJ;
                    GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (midJ * 3) + 1);
                    BoolState = false;
                }
            }
            if (BoolState) {
                break;
            }
        }
        return true;
    }

    Map Sort8BitSearcher(&NullElementSet, &_8BitSearcher, Sort8BitSearcherFunction);

    bool Login8BitSearcherFunction(Element& Domain, Element& Range)
    {
        unsigned int UIntAddress;
        Element Address;
        NewUIntElementFunction(EmptyElement, Address);
        Element ParameterPair;
        NewOrderedPairFunction(EmptyElement, ParameterPair);

        GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 0);
        GetEleOrder(ParameterPair, 1) |= Range;
        Select8BitSearcherFunction(ParameterPair, Address);

        if (GetUIntElement(Address) != UINT_MAX) {
            Element ExcElement;
            throw ExcElement;
        }

        UIntAddress = Get8BitElement(GetEleOrder(Domain, 0));

        if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (UIntAddress * 3) + 1), NullElementSet)) {
            Element ExcElement;
            throw ExcElement;
        }

        Get8BitElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), UIntAddress * 3)) =
            Get8BitElement(GetEleOrder(Domain, 0));
        CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (UIntAddress * 3) + 1));
        NewBoolElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (UIntAddress * 3) + 2));


        if (GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First)) == UINT_MAX) {
            GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First)) = UIntAddress;
        }
        else {
            if (UIntAddress < GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First))) {
                GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First)) = UIntAddress;
            }
        }

        return true;
    }

    Map Login8BitSearcher(&OrderedPairSet, &_8BitSearcher, Login8BitSearcherFunction);

    bool Logout8BitSearcherFunction(Element& Domain, Element& Range)
    {
        unsigned int UIntAddress;
        Element Address;
        NewUIntElementFunction(EmptyElement, Address);
        Element ParameterPair;
        NewOrderedPairFunction(EmptyElement, ParameterPair);

        GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 0);
        GetEleOrder(ParameterPair, 1) |= GetEleOrder(Domain, 1);
        Select8BitSearcherFunction(ParameterPair, Address);

        if (GetUIntElement(Address) == UINT_MAX) {
            Element ExcElement;
            throw ExcElement;
        }

        UIntAddress = GetUIntElement(Address);

        CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), (UIntAddress * 3) + 1), Range);
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), (UIntAddress * 3) + 2));

        Get8BitElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), UIntAddress * 3)) = 0;

        if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_FirstLazy)) == UINT_MAX) {
            GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_FirstLazy)) = UIntAddress;
        }
        else {
            if (UIntAddress < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_FirstLazy))) {
                GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_FirstLazy)) = UIntAddress;
            }
        }

        if (UIntAddress == GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_First))) {
            unsigned int midI;
            for (midI = UIntAddress + 1; midI <= UCHAR_MAX; midI++) {
                if (Get8BitElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), midI * 3)) != 0) {
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_First)) = midI;
                    return true;
                }
            }
            GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Parameter), SEES_8Bit_First)) = UINT_MAX;
        }

        return true;
    }

    Map Logout8BitSearcher(&OrderedPairSet, &NullElementSet, Logout8BitSearcherFunction);

    bool Get8BitIn8BitSearcherFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) > UCHAR_MAX) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }

        CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), GetUIntElement(GetEleOrder(Domain, 0)) * 3),
            Range);

        return true;
    }

    Map Get8BitIn8BitSearcher(&OrderedPairSet, &NullElementSet, Get8BitIn8BitSearcherFunction);

    bool GetSuperIndexIn8BitSearcherFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) > UCHAR_MAX) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }

        Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), (GetUIntElement(GetEleOrder(Domain, 0)) * 3) + 1);

        return true;
    }

    Map GetSuperIndexIn8BitSearcher(&OrderedPairSet, &NullElementSet, GetSuperIndexIn8BitSearcherFunction);

    bool Put8BitTo8BitSearcherFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) > UCHAR_MAX) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }

        Get8BitElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), GetUIntElement(GetEleOrder(Domain, 0)) * 3)) = Get8BitElement(GetEleOrder(Domain, 1));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 1));

        return true;
    }

    Map Put8BitTo8BitSearcher(&OrderedPairSet, &_8BitSearcher, Put8BitTo8BitSearcherFunction);

    bool PutSuperIndexTo8BitSearcherFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) > UCHAR_MAX) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }

        GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (GetUIntElement(GetEleOrder(Domain, 0)) * 3) + 1) &= GetEleOrder(Domain, 1);

        return true;
    }

    Map PutSuperIndexTo8BitSearcher(&OrderedPairSet, &_8BitSearcher, PutSuperIndexTo8BitSearcherFunction);

    bool Read8BitIn8BitSearcherFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) > UCHAR_MAX) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }

        Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), GetUIntElement(GetEleOrder(Domain, 0)) * 3);

        return true;
    }

    Map Read8BitIn8BitSearcher(&OrderedPairSet, &NullElementSet, Read8BitIn8BitSearcherFunction);

    bool ReadSuperIndexIn8BitSearcherFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) > UCHAR_MAX) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }
        
        Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), (GetUIntElement(GetEleOrder(Domain, 0)) * 3) + 1);

        return true;
    }

    Map ReadSuperIndexIn8BitSearcher(&OrderedPairSet, &NullElementSet, ReadSuperIndexIn8BitSearcherFunction);

    bool GetOccupy8BitSearcherFunction(Element& Domain, Element& Range)
    {
        GetBoolElement(Range) = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), GetUIntElement(GetEleOrder(Domain, 0)) * 3 + 2));

        return true;
    }

    Map GetOccupy8BitSearcher(&OrderedPairSet, &BoolSet, GetOccupy8BitSearcherFunction);

    bool SetOccupy8BitSearcherFunction(Element& Domain, Element& Range)
    {
        GetBoolElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), GetUIntElement(GetEleOrder(Domain, 0)) * 3 + 2)) =
            GetBoolElement(GetEleOrder(Domain, 1));

        return true;
    }

    Map SetOccupy8BitSearcher(&OrderedPairSet, &_8BitSearcher, SetOccupy8BitSearcherFunction);

    bool First8BitSearcherAddressFunction(Element& Domain, Element& Range)
    {
        GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_8Bit_Parameter), SEES_8Bit_First));

        return true;
    }

    Map First8BitSearcherAddress(&_8BitSearcher, &UIntSet, First8BitSearcherAddressFunction);

    bool FirstEmpty8BitSearcherAddressFunction(Element& Domain, Element& Range)
    {
        GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy));

        return true;
    }

    Map FirstEmpty8BitSearcherAddress(&_8BitSearcher, &UIntSet, FirstEmpty8BitSearcherAddressFunction);

    bool Next8BitSearcherAddressFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) == UINT_MAX) {
            GetUIntElement(Range) = UINT_MAX;
            return true;
        }

        bool LazyState;
        unsigned int midI;

        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

        LazyState = Get8BitElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), GetUIntElement(GetEleOrder(Domain, 0)) * 3)) == 0;

        if (LazyState) {
            for (midI = Address + 1; midI <= UCHAR_MAX; midI++) {
                if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), (midI * 3) + 1), NullElementSet)) {
                    if (Get8BitElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), midI * 3)) == 0) {
                        GetUIntElement(Range) = midI;
                        return true;
                    }
                }
            }
        }
        else {
            for (midI = Address + 1; midI <= UCHAR_MAX; midI++) {
                if (Get8BitElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), midI * 3)) != 0) {
                    GetUIntElement(Range) = midI;
                    return true;
                }
            }
        }

        GetUIntElement(Range) = UINT_MAX;

        return true;
    }

    Map Next8BitSearcherAddress(&OrderedPairSet, &UIntSet, Next8BitSearcherAddressFunction);

    bool Retain8BitSearcherFunction(Element& Domain, Element& Range)
    {
        unsigned int midI;
        for (midI = 1; midI < UCHAR_MAX; midI++) {
            if (Get8BitElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), midI * 3)) == 0) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), midI * 3 + 1));
            }
        }


        GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy)) = UINT_MAX;
        return true;
    }

    Map Retain8BitSearcher(&UIntSet, &_8BitSearcher, Retain8BitSearcherFunction);

    bool _8BitSearcherOutTestFunction(Element& Domain, Element& Range)
    {
        if (GetUIntElement(GetEleOrder(Domain, 0)) >= UCHAR_MAX) {
            GetBoolElement(Range) = true;
            return true;
        }
        if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_8Bit_Order), (GetUIntElement(GetEleOrder(Domain, 0)) * 3) + 1), NullElementSet)) {
            GetBoolElement(Range) = false;
        }
        else {
            GetBoolElement(Range) = true;
        }
        return true;
    }

    Map _8BitSearcherOutTest(&OrderedPairSet, &BoolSet, _8BitSearcherOutTestFunction);

    bool Release8BitSearcherFunction(Element& Domain, Element& Range)
    {
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_8Bit_SuperIndex));

        for (unsigned int midI = 0; midI <= UCHAR_MAX; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), midI * 3));
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (midI * 3) + 1));
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Order), (midI * 3) + 2));
        }

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_8Bit_Order));

        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_First));
        ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_8Bit_Parameter), SEES_8Bit_FirstLazy));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_8Bit_Parameter));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map Release8BitSearcher(&NullElementSet, &_8BitSearcher, Release8BitSearcherFunction);

    bool LoginMap8BitSearcherFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        GetUIntElement(UIntElement) = EES_Base_Struct::SubEESMapSize;

        UIntNewElementOrderFunction(UIntElement, Range);

        for (unsigned int midI = 0; midI < EES_Base_Struct::SubEESMapSize; midI++) {
            GetEleOrder(Range, midI).Size = sizeof(Map);
        }

        GetEleOrder(Range, EES_Base_Struct::SubEESLogin         ).KeySpace = (char*)&Login8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESSelect        ).KeySpace = (char*)&Select8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESLogout        ).KeySpace = (char*)&Logout8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESSort          ).KeySpace = (char*)&Sort8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESGetInf        ).KeySpace = (char*)&Get8BitIn8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESGetSuperIndex ).KeySpace = (char*)&GetSuperIndexIn8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESPutInf        ).KeySpace = (char*)&Put8BitTo8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESPutSuperIndex ).KeySpace = (char*)&PutSuperIndexTo8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESReadInf       ).KeySpace = (char*)&Read8BitIn8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESReadSuperIndex).KeySpace = (char*)&ReadSuperIndexIn8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::NewSubEESAddress    ).KeySpace = (char*)&NewUIntElement;
        GetEleOrder(Range, EES_Base_Struct::FirstSubEESAddress  ).KeySpace = (char*)&First8BitSearcherAddress;
        GetEleOrder(Range, EES_Base_Struct::ReleaseSubEESAddress).KeySpace = (char*)&ReleaseElement;
        GetEleOrder(Range, EES_Base_Struct::FESubEESAddress     ).KeySpace = (char*)&FirstEmpty8BitSearcherAddress;
        GetEleOrder(Range, EES_Base_Struct::NextSubEESAddress   ).KeySpace = (char*)&Next8BitSearcherAddress;
        GetEleOrder(Range, EES_Base_Struct::SubEESRetain        ).KeySpace = (char*)&Retain8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESDefragment    ).KeySpace = (char*)&EmptyMap;
        GetEleOrder(Range, EES_Base_Struct::SubEESOutTest       ).KeySpace = (char*)&_8BitSearcherOutTest;
        GetEleOrder(Range, EES_Base_Struct::SubEESGetOccupy     ).KeySpace = (char*)&GetOccupy8BitSearcher;
        GetEleOrder(Range, EES_Base_Struct::SubEESPutOccupy     ).KeySpace = (char*)&SetOccupy8BitSearcher;

        return true;
    }

    Map LoginMap8BitSearcher(&NullElementSet, &NullElementSet, LoginMap8BitSearcherFunction);

    namespace Code_Test {
        bool _8BitSearcherTotalTestFunction(Element& Domain, Element& Range)
        {
            unsigned int midI;

            Element _8BitSearcherElement;

            Element ParameterPair;
            NewOrderedPairFunction(EmptyElement, ParameterPair);
            Element UIntElement;
            NewUIntElementFunction(EmptyElement, UIntElement);

            Element KeyTemplate;
            New8BitElementFunction(EmptyElement, KeyTemplate);

            Element ZeroElement;

            Element SuperIndexElement;

            Element _8BitTemplate;
            New8BitElementFunction(EmptyElement, _8BitTemplate);

            New8BitSearcherFunction(EmptyElement, _8BitSearcherElement);

            for (midI = 1; midI < 21; midI++) {
                GetUIntElement(UIntElement) = midI * 3;
                Get8BitElement(_8BitTemplate) = midI * 3;
                GetEleOrder(ParameterPair, 0) |= _8BitTemplate;
                UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParameterPair, 1));

                Login8BitSearcherFunction(ParameterPair, _8BitSearcherElement);

                ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));

                unsigned int UIntTest = Get8BitElement(GetEleOrder(GetEleOrder(_8BitSearcherElement, SEES_8Bit_Order), (midI * 3) * 3));
                UIntTest = UIntTest;
            }

            for (midI = 1; midI < 21; midI += 2) {
                Get8BitElement(_8BitTemplate) = midI * 3;
                GetEleOrder(ParameterPair, 0) |= _8BitTemplate;
                GetEleOrder(ParameterPair, 1) |= _8BitSearcherElement;

                Logout8BitSearcherFunction(ParameterPair, ZeroElement);

                ReleaseElementFunction(EmptyElement, ZeroElement);
            }

            Release8BitSearcherFunction(EmptyElement, _8BitSearcherElement);

            return true;
        }

        Map _8BitSearcherTotalTest(&NullElementSet, &NullElementSet, _8BitSearcherTotalTestFunction);
    }
}