#include"ElementEnvironment.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"EES_Base.h"
#include<stdio.h>
#include<stdlib.h>

namespace Q_A {

    using namespace ElementEnvironment;

    static bool EnvDiagOn()
    {
        static int On = -1;
        if (On < 0) {
            char* E = nullptr; size_t L = 0;
            _dupenv_s(&E, &L, "QA_DIAG_ENV");
            On = (E != nullptr) ? 1 : 0;
            free(E);
        }
        return On != 0;
    }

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
        GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize)) = 64;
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
        unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain, EleEnvParameter), EleEnvPageEnd));
        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, EleEnvParameter), EleEnvEnd));
        
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, EleEnvParameter), EleEnvPageSize));

        unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Domain, EleEnvOrder));
        
        if (PageEnd == OrderSize && End == 0) {
            unsigned int midI;
            unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, EleEnvParameter), EleEnvPageExpand));
            Element UIntElement;
            NewUIntElementFunction(EmptyElement, UIntElement);
            GetUIntElement(UIntElement) = OrderSize + ExpandSize;
            Element midOrder;
            UIntNewElementOrderFunction(UIntElement, midOrder);
            for (midI = 0; midI < OrderSize; midI++) {
                GetEleOrder(midOrder, midI) &= GetEleOrder(GetEleOrder(Domain, EleEnvOrder), midI);
            }
            GetUIntElement(UIntElement) = PageSize;
            for (midI = 0; midI < ExpandSize; midI++) {
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(midOrder, midI + OrderSize));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, EleEnvOrder));
            GetEleOrder(Domain, EleEnvOrder) &= midOrder;
        }

        GetUIntElement(Range) = PageEnd * PageSize + End;

        End++;
        if (End == PageSize) {
            End = 0;
            PageEnd++;
        }

        GetUIntElement(GetEleOrder(GetEleOrder(Domain, EleEnvParameter), EleEnvPageEnd)) = PageEnd;
        GetUIntElement(GetEleOrder(GetEleOrder(Domain, EleEnvParameter), EleEnvEnd)) = End;

        return true;
    }

    Map ElementEnvironmentExpand(&ElementEnvironmentSet, &UIntSet, ElementEnvironmentExpandFunction);

    bool ElementEnvironmentReadElementFunction(Element& Domain, Element& Range)
    {
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvPageSize));
        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
        if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvPageEnd)) * PageSize +
            GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvEnd))) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }
        // 与 ElementEnvironmentGetElementFunction 同一坐标：项区是
        // **行描述符**的序（每页 PageSize 个行描述符，每个行描述符内部
        // 再挂自己的子项），所以"地址"先定位到行描述符，再进到行内子槽。
        // 旧写法把 Address 直接当成页内**扁平槽号**投进页序——页只有
        // PageSize 个元素，任何 Address >= PageSize 都落到别的行描述符
        // 描述符上（读到 Size=0 的空描述符），这就是 `[RTD] routes
        // n=0 rsz=10`：路由项在地址 0 上正常，地址 1..15 全是空。
        Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvOrder), Address / PageSize), Address % PageSize);
        if (EnvDiagOn()) { fprintf(stderr, "[EER] addr=%u env=%p order=%p outsz=%u oks=%p%c", Address, (void*)(&Domain + 1),
            (void*)GetEleOrder(GetEleOrder(Domain, 1), EleEnvOrder).KeySpace, Range.Size, (void*)Range.KeySpace, 10); fflush(stderr); }
        return true;
    }

    Map ElementEnvironmentReadElement(&OrderedPairSet, &NullElementSet, ElementEnvironmentReadElementFunction);

    bool ElementEnvironmentGetElementFunction(Element& Domain, Element& Range)
    {
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvPageSize));
        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
        if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvPageEnd)) * PageSize +
            GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvParameter), EleEnvEnd))) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }
        Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EleEnvOrder), Address / PageSize), Address % PageSize);
        return true;
    }

    Map ElementEnvironmentGetElement(&OrderedPairSet, &NullElementSet, ElementEnvironmentGetElementFunction);

    bool ElementEnvironmentPutElementFunction(Element& Domain, Element& Range)
    {
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));
        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd)) * PageSize +
            GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd));
        if (Address >= End) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }
        if (EnvDiagOn()) { fprintf(stderr, "[EEP] addr=%u env=%p order=%p oldsz=%u newsz=%u nks=%p%c", Address, (void*)&Range,
            (void*)GetEleOrder(Range, EleEnvOrder).KeySpace,
            GetEleOrder(GetEleOrder(GetEleOrder(Range, EleEnvOrder), Address / PageSize), Address % PageSize).Size,
            GetEleOrder(Domain, 1).Size, (void*)GetEleOrder(Domain, 1).KeySpace, 10); fflush(stderr); }
        GetEleOrder(GetEleOrder(GetEleOrder(Range, EleEnvOrder), Address / PageSize), Address % PageSize) &= GetEleOrder(Domain, 1);
        return true;
    }

    Map ElementEnvironmentPutElement(&OrderedPairSet, &ElementEnvironmentSet, &ElementEnvironmentPutElementFunction);

    bool ElementEnvironmentRetainFunction(Element& Domain, Element& Range)
    {
        unsigned int midI;

        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageSize));
        unsigned int AimEndAddress = GetUIntElement(Domain);
        unsigned int PageRetain = GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageRetain));

        unsigned int OrderSize = GetEleOrder(Range, EleEnvOrder).Size / sizeof(Element);

        if (AimEndAddress >= GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvPageEnd)) * PageSize +
            GetUIntElement(GetEleOrder(GetEleOrder(Range, EleEnvParameter), EleEnvEnd))) {
            throw Element(ExceptionCode::OrderOut, nullptr);
        }

        if (AimEndAddress == 0) {
            if (OrderSize >= PageRetain) {
                Element midUIntElement;
                NewUIntElementFunction(EmptyElement, midUIntElement);
                GetUIntElement(midUIntElement) = PageRetain;
                Element midEleOrder;
                UIntNewElementOrderFunction(midUIntElement, midEleOrder);
                for (midI = 0; midI < PageRetain; midI++) {
                    GetEleOrder(midEleOrder, midI) &= GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI);
                }
                for (midI; midI < OrderSize; midI++) {
                    ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EleEnvOrder), midI));
                }
                ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EleEnvOrder));
                GetEleOrder(Range, EleEnvOrder) &= midEleOrder;
            }
        }
        else if (((AimEndAddress - 1) / PageSize + PageRetain) < OrderSize) {
            unsigned int AimPage = (AimEndAddress - 1) / PageSize + PageRetain;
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

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseElementEnvironment(&NullElementSet, &ElementEnvironmentSet, &ReleaseElementEnvironmentFunction);

    bool ElementEnvironmentLoginMapFunction(Element& Domain, Element& Range)
    {
        unsigned int midI;

        Element midUIntElement;
        NewUIntElementFunction(EmptyElement, midUIntElement);

        GetUIntElement(midUIntElement) = EES_Base_Struct::EEMapSize;

        UIntNewElementOrderFunction(midUIntElement, Range);

        for (midI = 0; midI < EES_Base_Struct::EEMapSize; midI++) {
            GetEleOrder(Range, midI).Size = sizeof(Map);
        }

        GetEleOrder(Range, EES_Base_Struct::EEExpand         ).KeySpace = (char*)&ElementEnvironmentExpand;
        GetEleOrder(Range, EES_Base_Struct::EEReadElement    ).KeySpace = (char*)&ElementEnvironmentReadElement;
        GetEleOrder(Range, EES_Base_Struct::EEGetElement     ).KeySpace = (char*)&ElementEnvironmentGetElement;
        GetEleOrder(Range, EES_Base_Struct::EEPutElement     ).KeySpace = (char*)&ElementEnvironmentPutElement;
        GetEleOrder(Range, EES_Base_Struct::EERetain         ).KeySpace = (char*)&ElementEnvironmentRetain;
        GetEleOrder(Range, EES_Base_Struct::EENewAddress     ).KeySpace = (char*)&NewUIntElement;
        GetEleOrder(Range, EES_Base_Struct::EEReleaseAddress ).KeySpace = (char*)&ReleaseElement;

        return true;
    }

    Map ElementEnvironmentLoginMap(&NullElementSet, &NullElementSet, ElementEnvironmentLoginMapFunction);

    namespace Code_Test {
        bool NewElementEnvironmentTestFunction(Element& Domain, Element& Range)
        {
            Element BoolElement;

            bool BoolState;

            bool ExcState;

            bool MapState;
            bool TestState;

            try {
                NewBoolElementFunction(EmptyElement, BoolElement);

                NewTestScorePairFunction(EmptyElement, GetEleOrder(Range, 1));
            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element InitPair;
                    NewOrderedPairFunction(EmptyElement, InitPair);
                    GetEleOrder(InitPair, 0) = Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(InitPair, 1) &= InitException;
                    BoolState = true;
                    throw InitPair;
                }
                catch (Element& ExcException) {
                    if (BoolState) {
                        throw ExcException;
                    }
                    else {
                        throw Element(ExceptionCode::InitException, nullptr);
                    }
                }
            }

            try {
                NewElementEnvironmentFunction(EmptyElement, GetEleOrder(Range, 0));

                ThrowSuccessFunction(EmptyElement, EmptyElement);
            }
            catch (Element& MapException) {

                try {

                    ExceptionSuccessTestFunction(MapException, BoolElement);
                    MapState = GetBoolElement(BoolElement);

                    if (MapState) {
                        GetBoolElement(BoolElement) = ElementEnvironmentSetTest(GetEleOrder(Range, 0), ElementEnvironmentSet);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;

                        BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

                        try {
                            BoolState = false;
                            Element MapErrorPair;
                            NewOrderedPairFunction(EmptyElement, MapErrorPair);
                            GetEleOrder(MapErrorPair, 0) = Element(ExceptionCode::MapError, nullptr);
                            GetEleOrder(MapErrorPair, 1) &= MapException;
                            BoolState = true;
                            throw MapErrorPair;
                        }
                        catch (Element& ExcException) {
                            if (BoolState) {
                                throw ExcException;
                            }
                            else {
                                throw Element(ExceptionCode::ExceptionException, nullptr);
                            }
                        }
                    }

                    BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);

                }
                catch (Element& TestException) {

                    ExceptionSuccessTestFunction(TestException, BoolElement);
                    TestState = GetBoolElement(BoolElement);

                    if (MapState && TestState) {
                        ThrowSuccessFunction(EmptyElement, EmptyElement);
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
                        catch (Element& ExcProductException) {
                            if (ExcState) {
                                throw ExcProductException;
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

        bool ElementEnvironmentSetGetSuperIndexTestFunction(Element& Domain, Element& Range)
        {
            bool BoolState;

            Element BoolElement;

            Element ParameterPair;

            Element ExceptionPair;

            bool MapState;
            bool TestState;

            Element AimSuperIndex;
            Element TestSuperIndex;
            
            try {
                NewBoolElementFunction(EmptyElement, BoolElement);

                NewOrderedPairFunction(EmptyElement, ParameterPair);

                Element midUIntElement;
                NewUIntElementFunction(EmptyElement, midUIntElement);

                GetUIntElement(midUIntElement) = 100;

                UIntToSuperIndexFunction(midUIntElement, AimSuperIndex);

                CopyElementFunction(AimSuperIndex, TestSuperIndex);

                NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 1));

                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 0));
                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 1));

                NewOrderedPairFunction(EmptyElement, ExceptionPair);
            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element ExcPair;
                    NewOrderedPairFunction(EmptyElement, ExcPair);
                    GetEleOrder(ExcPair, 0) = Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(ExcPair, 1) &= InitException;
                    BoolState = true;
                    throw InitException;
                }
                catch (Element& ExcException) {
                    if (BoolState) {
                        throw ExcException;
                    }
                    else {
                        throw Element(ExceptionCode::ExceptionException, nullptr);
                    }
                }
            }

            try {
                ElementEnvironmentSetSuperIndexFunction(AimSuperIndex, GetEleOrder(Range, 0));

                ThrowSuccessFunction(EmptyElement, EmptyElement);
            }
            catch (Element& MapException) {

                ExceptionSuccessTestFunction(MapException, BoolElement);
                MapState = GetBoolElement(BoolElement);

                try {
                    if (MapState) {
                        //GetEleOrder(ParameterPair, 0) |= GetEleOrder(GetEleOrder(Range, 0), EleEnvSuperIndex);
                        //GetEleOrder(ParameterPair, 1) |= TestSuperIndex;

                        //ElementEqualFunction(ParameterPair, BoolElement);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;
                    }

                    BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 0));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);

                }
                catch (Element& TestException) {

                    ExceptionSuccessTestFunction(TestException, BoolElement);
                    TestState = GetBoolElement(BoolElement);

                    if (MapState && TestState) {
                        GetEleOrder(ExceptionPair, 0) = Element(ExceptionCode::Success, nullptr);
                    }
                    else {
                        try {
                            NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
                            GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) &= MapException;
                            GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= TestException;

                            ThrowSuccessFunction(EmptyElement, EmptyElement);
                        }
                        catch (Element& ExcProductException) {
                            
                            ExceptionSuccessTestFunction(ExcProductException, BoolElement);

                            if (!GetBoolElement(BoolElement)) {
                                try {
                                    Element ExcProPair;

                                    NewOrderedPairFunction(EmptyElement, ExcProPair);
                                    GetEleOrder(ExcProPair, 0) = Element(ExceptionCode::ExcProException, nullptr);
                                    GetEleOrder(ExcProPair, 1) &= ExcProductException;

                                    GetEleOrder(ExceptionPair, 0) &= ExcProPair;

                                    ThrowSuccessFunction(EmptyElement, EmptyElement);
                                }
                                catch (Element& ExcException) {
                                    ExceptionSuccessTestFunction(ExcException, BoolElement);
                                    if (!GetBoolElement(BoolElement)) {
                                        GetEleOrder(ExceptionPair, 0) = Element(ExceptionCode::ExceptionException, nullptr);
                                    }
                                }
                            }
                        }
                    }
                }
            }

            try {
                ElementEnvironmentGetSuperIndexFunction(GetEleOrder(Range, 0), AimSuperIndex);

                ThrowSuccessFunction(EmptyElement, EmptyElement);
            }
            catch (Element& MapException) {

                ExceptionSuccessTestFunction(MapException, BoolElement);
                MapState = GetBoolElement(BoolElement);

                try {
                    if (MapState) {
                        //GetEleOrder(ParameterPair, 0) |= AimSuperIndex;
                        //GetEleOrder(ParameterPair, 1) |= TestSuperIndex;

                        //ElementEqualFunction(ParameterPair, BoolElement);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;
                    }

                    BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);

                }
                catch (Element& TestException) {

                    ExceptionSuccessTestFunction(TestException, BoolElement);
                    TestState = GetBoolElement(BoolElement);

                    if (MapState && TestState) {
                        Element SuccessException(ExceptionCode::Success, nullptr);
                        GetEleOrder(ExceptionPair, 1) &= SuccessException;
                    }
                    else {
                        try {
                            NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
                            GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) &= MapException;
                            GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= TestException;

                            ThrowSuccessFunction(EmptyElement, EmptyElement);
                        }
                        catch (Element& ExcProductException) {

                            ExceptionSuccessTestFunction(ExcProductException, BoolElement);

                            if (!GetBoolElement(BoolElement)) {
                                try {
                                    Element ExcProPair;

                                    NewOrderedPairFunction(EmptyElement, ExcProPair);
                                    GetEleOrder(ExcProPair, 0) = Element(ExceptionCode::ExcProException, nullptr);
                                    GetEleOrder(ExcProPair, 1) &= ExcProductException;

                                    GetEleOrder(ExceptionPair, 1) &= ExcProPair;

                                    ThrowSuccessFunction(EmptyElement, EmptyElement);
                                }
                                catch (Element& ExcException) {
                                    ExceptionSuccessTestFunction(ExcException, BoolElement);
                                    if (!GetBoolElement(BoolElement)) {
                                        GetEleOrder(ExceptionPair, 1) = Element(ExceptionCode::ExceptionException, nullptr);
                                    }
                                }
                            }
                        }
                    }
                }
            }

            ReleaseElementFunction(EmptyElement, ParameterPair);
            throw ExceptionPair;

            return true;
        }

        Map ElementEnvironmentSetGetSuperIndexTest(&NullElementSet, &OrderedPairSet, ElementEnvironmentSetGetSuperIndexTestFunction);

        bool ElementEnvironmentExpandTestFunction(Element& Domain, Element& Range)
        {
            Element BoolElement;

            Element EleOrderSize;

            Element ParameterPair;

            Element ExceptionOrder;

            bool BoolState;

            unsigned int midI;

            bool MapState;
            bool TestState;

            unsigned int FalseContinueNumber;

            unsigned int AimEnd;

            unsigned int ExceptionOrderSize;

            try{
                NewTestScorePairFunction(EmptyElement, GetEleOrder(Range, 1));

                NewBoolElementFunction(EmptyElement, BoolElement);

                NewUIntElementFunction(EmptyElement, EleOrderSize);
                GetUIntElement(EleOrderSize) = 4;

                NewOrderedPairFunction(EmptyElement, ParameterPair);

                FalseContinueNumber = 0;
            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element InitPair;
                    NewOrderedPairFunction(EmptyElement, InitPair);
                    GetEleOrder(InitPair, 0) = Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(InitPair, 1) &= InitException;
                    BoolState = true;
                    throw InitPair;
                }
                catch (Element& ExcException) {
                    if (BoolState) {
                        throw ExcException;
                    }
                    else {
                        throw Element(ExceptionCode::ExceptionException, nullptr);
                    }
                }
            }

            for (midI = 0; midI < 1000; midI++) {
                try {
                    AimEnd = (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageEnd)) *
                        GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize)) +
                        GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvEnd)));

                    ElementEnvironmentExpandFunction(EmptyElement, GetEleOrder(Range, 0));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);
                }
                catch (Element& MapException) {

                    ExceptionSuccessTestFunction(MapException, BoolElement);
                    MapState = GetBoolElement(BoolElement);

                    try {
                        if (MapState) {
                            GetBoolElement(BoolElement) = (
                                (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageEnd)) *
                                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize)) +
                                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvEnd))) ==
                                AimEnd
                                );

                            if (GetBoolElement(BoolElement)) {
                                FalseContinueNumber = 0;
                            }
                            else {
                                FalseContinueNumber++;
                            }

                        }
                        else {
                            GetBoolElement(BoolElement) = false;
                            FalseContinueNumber++;
                        }

                        BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

                        ThrowSuccessFunction(EmptyElement, EmptyElement);

                    }
                    catch (Element& TestException) {
                        ExceptionSuccessTestFunction(TestException, BoolElement);
                        TestState = GetBoolElement(BoolElement);

                        if (MapState && TestState) {
                            continue;
                        }

                        try {
                            Element ExcOrder;

                            UIntNewElementOrderFunction(EleOrderSize, ExcOrder);

                            NewUIntElementFunction(EmptyElement, GetEleOrder(ExcOrder, 0));
                            GetUIntElement(GetEleOrder(ExcOrder, 0)) = midI;

                            NewUIntElementFunction(EmptyElement, GetEleOrder(ExcOrder, 1));
                            GetUIntElement(GetEleOrder(ExcOrder, 1)) = AimEnd;

                            GetEleOrder(ExcOrder, 2) &= MapException;
                            GetEleOrder(ExcOrder, 3) &= TestException;

                            ElementOrderationFunction(EmptyElement, ExcOrder);
                            
                            GetEleOrder(ParameterPair, 0) &= ExceptionOrder;
                            GetEleOrder(ParameterPair, 1) &= ExcOrder;

                            ExceptionOrderSize = ExceptionOrder.Size;
                            ElementOrderMergeFunction(ParameterPair, ExceptionOrder);
                        }
                        catch (Element& ExcProException) {
                            try {
                                if (ExceptionOrder.Size == 0) {
                                    ExceptionOrder &= GetEleOrder(ParameterPair, 0);
                                }

                                Element ExcProPair;
                                NewOrderedPairFunction(EmptyElement, ExcProPair);
                                GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
                                GetEleOrder(ExcProPair, 1) &= ExcProException;

                                if (ExceptionOrder.Size == ExceptionOrderSize) {
                                    ElementOrderationFunction(EmptyElement, ExcProPair);
                                    GetEleOrder(ParameterPair, 0) &= ExceptionOrder;
                                    GetEleOrder(ParameterPair, 1) &= ExcProPair;
                                    ElementOrderMergeFunction(ParameterPair, ExceptionOrder);
                                }
                                else {
                                    GetEleOrder(ExceptionOrder, ExceptionOrderSize / sizeof(Element) - 1) |= Element(ExceptionCode::ExcProException, nullptr);
                                }
                            }
                            catch (Element& ExcException) {
                                ExceptionOrder |= Element(ExceptionCode::ExceptionException, nullptr);
                                throw ExceptionOrder;
                            }
                        }
                    }
                }

                if (FalseContinueNumber == 5) {
                    break;
                }

            }

            throw ExceptionOrder;

            return true;
        }

        Map ElementEnvironmentExpandTest(&NullElementSet, &OrderedPairSet, ElementEnvironmentExpandTestFunction);

        bool ElementEnvironmentPutGetElementTestFunction(Element& Domain, Element& Range)
        {
            bool BoolState;

            Element BoolElement;

            Element AimAddress;
            Element AimUInt; 
            Element TestUInt;

            bool MapState;
            bool TestState;

            Element ParameterPair;

            Element ExceptionPair;

            unsigned int PageSize;

            try {
                PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize));

                NewBoolElementFunction(EmptyElement, BoolElement);

                NewUIntElementFunction(EmptyElement, AimAddress);
                GetUIntElement(AimAddress) = (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageEnd)) *
                    PageSize +
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvEnd))) / 2;
                
                NewUIntElementFunction(EmptyElement, AimUInt);
                GetUIntElement(AimUInt) = 1024;

                CopyElementFunction(AimUInt, TestUInt);

                NewOrderedPairFunction(EmptyElement, ParameterPair);

                NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 1));
                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 0));
                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 1));

                NewOrderedPairFunction(EmptyElement, ExceptionPair);

            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element InitPair;
                    NewOrderedPairFunction(EmptyElement, InitPair);
                    GetEleOrder(InitPair, 0) = Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(InitPair, 1) &= InitException;
                    BoolState = true;
                    throw InitPair;
                }
                catch (Element& ExcException) {
                    if (BoolState) {
                        throw ExcException;
                    }
                    else {
                        throw Element(ExceptionCode::ExceptionException, nullptr);
                    }
                }
            }

            try {
                GetEleOrder(ParameterPair, 0) |= AimAddress;
                GetEleOrder(ParameterPair, 1) &= AimUInt;

                ElementEnvironmentPutElementFunction(ParameterPair, GetEleOrder(Range, 0));

                ThrowSuccessFunction(EmptyElement, EmptyElement);

            }
            catch (Element& MapException) {

                try {
                    ExceptionSuccessTestFunction(MapException, BoolElement);
                    MapState = GetBoolElement(BoolElement);

                    if (MapState) {
                        GetEleOrder(ParameterPair, 0) |= TestUInt;
                        GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0),
                            EleEnvOrder), GetUIntElement(AimAddress) / PageSize), GetUIntElement(AimAddress) % PageSize);
                        ElementEqualFunction(ParameterPair, BoolElement);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;
                    }

                    BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 0));
                
                    ThrowSuccessFunction(EmptyElement, EmptyElement);
                }
                catch (Element& TestException) {

                    ExceptionSuccessTestFunction(TestException, BoolElement);
                    TestState = GetBoolElement(BoolElement);

                    if (MapState && TestState) {
                        GetEleOrder(ExceptionPair, 0) = Element(ExceptionCode::Success, nullptr);
                    }

                    try {
                        NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
                        GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) &= MapException;
                        GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= TestException;
                    }
                    catch (Element& ExcProException) {
                        try {
                            NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
                            GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) = Element(ExceptionCode::ExcProException, nullptr);
                            GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= ExcProException;
                        }catch(Element& ExcException){
                            GetEleOrder(ExceptionPair, 0) = Element(ExceptionCode::ExceptionException, nullptr);
                        }
                    }
                }
            }

            try {
                GetEleOrder(ParameterPair, 0) |= AimAddress;
                GetEleOrder(ParameterPair, 1) |= GetEleOrder(Range, 0);

                ElementEnvironmentGetElementFunction(ParameterPair, AimUInt);

                ThrowSuccessFunction(EmptyElement, EmptyElement);

            }
            catch (Element& MapException) {

                try {
                    ExceptionSuccessTestFunction(MapException, BoolElement);
                    MapState = GetBoolElement(BoolElement);

                    if (MapState) {
                        GetEleOrder(ParameterPair, 0) |= TestUInt;
                        GetEleOrder(ParameterPair, 1) |= AimUInt;
                        ElementEqualFunction(ParameterPair, BoolElement);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;
                    }

                    BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);
                }
                catch (Element& TestException) {

                    ExceptionSuccessTestFunction(TestException, BoolElement);
                    TestState = GetBoolElement(BoolElement);

                    if (MapState && TestState) {
                        GetEleOrder(ExceptionPair, 1) = Element(ExceptionCode::Success, nullptr);
                    }

                    try {
                        NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
                        GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) &= MapException;
                        GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= TestException;
                    }
                    catch (Element& ExcProException) {
                        try {
                            NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
                            GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) = Element(ExceptionCode::ExcProException, nullptr);
                            GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= ExcProException;
                        }
                        catch (Element& ExcException) {
                            GetEleOrder(ExceptionPair, 1) = Element(ExceptionCode::ExceptionException, nullptr);
                        }
                    }
                }
            }

            throw ExceptionPair;

            return true;
        }

        Map ElementEnvironmentPutGetElementTest(&NullElementSet, &OrderedPairSet, ElementEnvironmentPutGetElementTestFunction);

        bool ElementEnvironmentRetainTestFunction(Element& Domain, Element& Range)
        {
            Element BoolElement;

            bool BoolState;

            bool MapState;
            bool TestState;

            unsigned int AimAddressArray[3];

            Element UIntEnd;
            Element UIntElement;

            Element ParameterPair;

            Element ExceptionOrder;

            try {
                NewBoolElementFunction(EmptyElement, BoolElement);
                NewUIntElementFunction(EmptyElement, UIntEnd);

                AimAddressArray[0] = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageEnd)) *
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize)) +
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvEnd)) - 2;
                AimAddressArray[1] = AimAddressArray[0] - GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize));
                AimAddressArray[2] = AimAddressArray[1] - (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageRetain)) + 1) *
                    GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize));
                if (AimAddressArray[2] >= 1024) {
                    throw Element(ExceptionCode::OrderOut, nullptr);
                }

                NewUIntElementFunction(EmptyElement, UIntEnd);
                NewUIntElementFunction(EmptyElement, UIntElement);

                GetUIntElement(UIntElement) = 3;
                UIntNewElementOrderFunction(UIntElement, ExceptionOrder);

                NewOrderedPairFunction(EmptyElement, ParameterPair);

                UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, 1));
                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 0));
                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 1));
                NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 2));
            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element InitPair;
                    NewOrderedPairFunction(EmptyElement, InitPair);
                    GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(InitPair, 1) &= InitException;
                    BoolState = true;
                    throw InitPair;
                }
                catch (Element& ExcException) {
                    if (BoolState) {
                        throw ExcException;
                    }
                    else {
                        throw Element(ExceptionCode::ExceptionException, nullptr);
                    }
                }
            }

            for (unsigned int midI = 0; midI < 3; midI++) {
                try {
                    GetUIntElement(UIntEnd) = AimAddressArray[midI];
                    ElementEnvironmentRetainFunction(UIntEnd, GetEleOrder(Range, 0));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);
                }
                catch (Element& MapException) {
                    try {
                        ExceptionSuccessTestFunction(MapException, BoolElement);
                        MapState = GetBoolElement(BoolElement);

                        if (MapState) {
                            GetEleOrder(ParameterPair, 0) |= UIntEnd;

                            GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageEnd)) *
                                GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvPageSize)) +
                                GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), EleEnvParameter), EleEnvEnd));

                            GetEleOrder(ParameterPair, 1) |= UIntElement;
                        }
                        else {
                            GetBoolElement(BoolElement) = false;
                        }

                        BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), midI));
                        ThrowSuccessFunction(EmptyElement, EmptyElement);
                    }
                    catch (Element& TestException) {
                        try {
                            ExceptionSuccessTestFunction(TestException, BoolElement);
                            TestState = GetBoolElement(BoolElement);

                            if (MapState && TestState) {
                                GetEleOrder(ExceptionOrder, midI) |= Element(ExceptionCode::Success, nullptr);
                            }
                            else {
                                NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionOrder, midI));
                                GetEleOrder(GetEleOrder(ExceptionOrder, midI), 0) &= MapException;
                                GetEleOrder(GetEleOrder(ExceptionOrder, midI), 1) &= TestException;
                            }
                        }
                        catch (Element& ExcProException) {
                            try {
                                NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionOrder, midI));
                                GetEleOrder(GetEleOrder(ExceptionOrder, midI), 0) = Element(ExceptionCode::ExcProException, nullptr);
                                GetEleOrder(GetEleOrder(ExceptionOrder, midI), 1) &= ExcProException;
                            }
                            catch (Element& ExcException) {
                                GetEleOrder(ExceptionOrder, midI) = Element(ExceptionCode::ExceptionException, nullptr);
                            }
                        }
                    }
                }
            }

            throw ExceptionOrder;

            return true;
        }

        Map ElementEnvironmentRetainTest(&NullElementSet, &OrderedPairSet, ElementEnvironmentRetainTestFunction);

        bool ReleaseElementEnvironmentTestFunction(Element& Domain, Element& Range)
        {
            Element BoolElement;

            bool BoolState;

            bool MapState;
            bool TestState;

            try {
                NewBoolElementFunction(EmptyElement, BoolElement);

                NewTestScorePairFunction(EmptyElement, GetEleOrder(Range, 1));
            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element InitPair;
                    NewOrderedPairFunction(EmptyElement, InitException);
                    GetEleOrder(InitException, 0) = Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(InitException, 1) &= InitException;
                    BoolState = true;
                    throw InitPair;
                }
                catch (Element& ExcException) {
                    if (BoolState) {
                        throw ExcException;
                    }
                    else {
                        throw Element(ExceptionCode::ExceptionException, nullptr);
                    }
                }
            }

            try {
                ReleaseElementEnvironmentFunction(EmptyElement, GetEleOrder(Range, 0));

                ThrowSuccessFunction(EmptyElement, EmptyElement);
            }
            catch (Element& MapException) {

                try {

                    ExceptionSuccessTestFunction(MapException, BoolElement);
                    MapState = GetBoolElement(BoolElement);

                    if (MapState) {
                        GetBoolElement(BoolElement) = NullElementSetTest(GetEleOrder(Range, 0), NullElementSet);
                    }
                    else {
                        GetBoolElement(BoolElement) = false;
                    }

                    BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

                    ThrowSuccessFunction(EmptyElement, EmptyElement);

                }
                catch (Element& TestException) {

                    ExceptionSuccessTestFunction(TestException, BoolElement);
                    TestState = GetBoolElement(BoolElement);

                    if (MapState && TestState) {
                        ThrowSuccessFunction(EmptyElement, EmptyElement);
                    }
                    else {
                        try {
                            BoolState = false;

                            Element PairException;
                            NewOrderedPairFunction(EmptyElement, PairException);
                            GetEleOrder(PairException, 0) &= MapException;
                            GetEleOrder(PairException, 1) &= TestException;

                            BoolState = true;
                            throw PairException;
                        }
                        catch (Element& ExcException) {
                            if (BoolState) {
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

        Map ReleaseElementEnvironmentTest(&NullElementSet, &OrderedPairSet, ReleaseElementEnvironmentTestFunction);

        bool EleEnvTotalTestFunction(Element& Domain, Element& Range)
        {
            bool BoolState;

            //unsigned int midI;

            Element EleEnvElement;

            Element ZeroElement;
            Element BoolElement;

            Element ParameterPair;

            Element ExceptionOrder;

            Element midUIntElement;
            Element midTestScore;

            bool InitState;

            try {
                NewBoolElementFunction(EmptyElement, BoolElement);
                NewUIntElementFunction(EmptyElement, midUIntElement);

                NewOrderedPairFunction(EmptyElement, ParameterPair);

                ElementOrderationFunction(EmptyElement, ExceptionOrder);
                GetEleOrder(ExceptionOrder, 0) |= Element(ExceptionCode::Success, nullptr);
            }
            catch (Element& InitException) {
                try {
                    BoolState = false;
                    Element InitPair;
                    NewOrderedPairFunction(EmptyElement, InitPair);
                    GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
                    GetEleOrder(InitPair, 1) &= InitException;
                    BoolState = true;
                    throw InitPair;
                }
                catch (Element& ExcProException) {
                    if (BoolState) {
                        throw ExcProException;
                    }
                    else {
                        try {
                            BoolState = false;
                            Element ExcProPair;
                            NewOrderedPairFunction(EmptyElement, ExcProPair);
                            GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
                            GetEleOrder(ExcProPair, 1) &= ExcProException;
                            BoolState = true;
                            throw ExcProPair;
                        }
                        catch (Element& ExcException) {
                            if (BoolState) {
                                throw ExcException;
                            }
                            else {
                                throw Element(ExceptionCode::ExceptionException, nullptr);
                            }
                        }
                    }
                }
            }

            try {
                GetEleOrder(ParameterPair, 0) &= EleEnvElement;
                GetEleOrder(ParameterPair, 1) &= midTestScore;
                NewElementEnvironmentTestFunction(EmptyElement, ParameterPair);
                ThrowSuccessFunction(EmptyElement, EmptyElement);
            }
            catch (Element& MapException) {
                EleEnvElement &= GetEleOrder(ParameterPair, 0);
                midTestScore &= GetEleOrder(ParameterPair, 1);

                ExceptionSuccessTestFunction(MapException, BoolElement);
                try {
                    Element ExceptionElement;
                    if (GetBoolElement(BoolElement)) {
                        ExceptionElement &= MapException;
                    }
                    else {
                        NewOrderedPairFunction(EmptyElement, ExceptionElement);
                        GetEleOrder(ExceptionElement, 0) |= Element(ExceptionCode::MapError, nullptr);
                        GetEleOrder(ExceptionElement, 1) &= MapException;
                    }

                    ElementOrderationFunction(EmptyElement, ExceptionElement);

                    GetEleOrder(ParameterPair, 0) &= ExceptionOrder;
                    GetEleOrder(ParameterPair, 1) &= ExceptionElement;
                    ElementOrderMergeFunction(ParameterPair, ExceptionOrder);
                }
                catch (Element& ExcProException) {
                    GetEleOrder(ExceptionOrder, 0) |= Element(ExceptionCode::ExcProException, nullptr);
                    throw ExceptionOrder;
                }
            }

            return true;
        }

        Map EleEnvTotalTest(&NullElementSet, &NullElementSet, EleEnvTotalTestFunction);

        bool EleEnvTotalTestReadExceptionFunction(Element& Domain, Element& Range)
        {
            unsigned int Score1, Score2;
            Element ElePointer;

            Score1 = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 4), 0));
            Score2 = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 4), 1));

            Score1 = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), 0));
            Score2 = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), 0));

            ElePointer |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), 0);
            ElePointer |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), 1);

            return true;
        }

        Map EleEnvTotalTestReadException(&OrderedPairSet, &NullElementSet, EleEnvTotalTestReadExceptionFunction);
    }
}