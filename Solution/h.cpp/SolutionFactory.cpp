#include"SolutionFactory.h"

#include"InformationCreater.h"
#include"All_Solution.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Math/h.cpp/All_Math.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"

namespace Q_A {

    bool SolutionFactoryTest(Element& Ele, Set& S)
    {
        if (1) {
            return true;
        }

        return false;
    }

    Set SolutionFactory(EmptyElement, SolutionFactoryTest);

    bool NewSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        GetUIntElement(UIntElement) = SF_OrderSize;
        UIntNewElementOrderFunction(UIntElement, Range);

        NewSolutionLanguageExplainManagerDictionariesFunction(EmptyElement, GetEleOrder(Range, SF_ParameterDictionaries));

        return true;
    }

    Map NewSolutionFactory(&NullElementSet, &NullElementSet, NewSolutionFactoryFunction);

    bool SetSolutionFactorySolutionInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        GetEleOrder(Range, SF_SolutionInformation) |= Domain;

        return true;
    }

    Map SetSolutionFactorySolutionInformation(&SolutionLanguageExplainManager, &SolutionFactory, SetSolutionFactorySolutionInformationFunction);

    bool SetSolutionFactoryQuestionFlowMapFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        GetEleOrder(Range, SF_QuestionFlowMap) |= Domain;

        return true;
    }

    Map SetSolutionFactoryQuestionFlowMap(&QuestionFlowMap, &SolutionFactory, SetSolutionFactoryQuestionFlowMapFunction);

    bool SetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        if (!NullElementSetTest(GetEleOrder(Range, SF_MatchMap), NullElementSet)) {
            Element ExcElement;
            throw ExcElement;
        }

        GetEleOrder(Range, SF_MatchMap) &= Domain;

        return true;
    }

    Map SetSolutionFactoryMatchMap(&QuoteQuestionFlowMap, &SolutionFactory, SetSolutionFactoryMatchMapFunction);

    bool GetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        Range &= GetEleOrder(Domain, SF_MatchMap);

        return true;
    }

    Map GetSolutionFactoryMatchMap(&SolutionFactory, &NullElementSet, GetSolutionFactoryMatchMapFunction);

    bool SetSolutionFactoryInformationCreaterSuperIndexFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_InformationCreaterSuperIndex));

        CopyElementFunction(Domain, GetEleOrder(Range, SF_InformationCreaterSuperIndex));

        return true;
    }

    Map SetSolutionFactoryInformationCreaterSuperIndex(&SuperIndexSet, &SolutionFactory, SetSolutionFactoryInformationCreaterSuperIndexFunction);

    bool SetSolutionFactoryAddressManagerFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        if (!NullElementSetTest(GetEleOrder(Range, SF_AddressCreater), NullElementSet)) {
            Element ExcElement;
            throw ExcElement;
        }

        GetEleOrder(Range, SF_AddressCreater) |= Domain;

        return true;
    }

    Map SetSolutionFactoryAddressManager(&ElementOrderSet, &SolutionFactory, SetSolutionFactoryAddressManagerFunction);

    bool SolutionFactoryNewSolutionFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        NewSolutionFunction(EmptyElement, GetEleOrder(Range, SF_Solution));

        return true;
    }

    Map SolutionFactoryNewSolution(&NullElementSet, &SolutionFactory, SolutionFactoryNewSolutionFunction);

    bool SolutionFactoryGetSolutionFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        Range &= GetEleOrder(Domain, SF_Solution);

        return true;
    }

    Map SolutionFactoryGetSolution(&SolutionFactory, &NullElementSet, SolutionFactoryGetSolutionFunction);

    bool SolutionFactoryAskAddressFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap));

        GetEleOrder(ParaPair, 0) |= UIntElement;
        GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_AddressCreater);
        NextAddressCreaterManagerFunction(ParaPair, GetEleOrder(Range, SF_AddressOrder));

        return true;
    }

    Map SolutionFactoryAskAddress(&NullElementSet, &SolutionFactory, SolutionFactoryAskAddressFunction);

    bool SolutionFactoryCopyParameterInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;

        GetEleOrder(GetEleOrder(Range, SF_ParameterDictionaries), SL_FirstMap) |=
            GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_FirstMap);

        GetEleOrder(GetEleOrder(Range, SF_ParameterDictionaries), SL_SecoundMap) |=
            GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap);

        CopySolutionLanguageParameterDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_MapParameter), GetEleOrder(GetEleOrder(
                Range, SF_ParameterDictionaries), SL_MapParameter));

        CopySolutionLanguageContextDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_MPContext), GetEleOrder(GetEleOrder(
                Range, SF_ParameterDictionaries), SL_MPContext));

        /*
        CopyLoginOutInformationDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_LoginInformation), GetEleOrder(GetEleOrder(
                Range, SF_ParameterDictionaries), SL_LoginInformation));
        */

        GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LoginInformation) |=
            GetEleOrder(GetEleOrder(Range, SF_ParameterDictionaries), SL_LoginInformation);

        /*
        CopyLoginOutInformationDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_LogoutInformation), GetEleOrder(GetEleOrder(
                Range, SF_ParameterDictionaries), SL_LogoutInformation));
        */

        GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LogoutInformation)
            |= GetEleOrder(GetEleOrder(Range, SF_ParameterDictionaries), SL_LogoutInformation);

        return true;
    }

    Map SolutionFactoryCopyParameterInformation(&NullElementSet, &SolutionFactory, SolutionFactoryCopyParameterInformationFunction);

    bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace DomainInformationTypeName;
        using namespace RSFCRIF_Parameter;

        if (GetEleOrder(Domain, Domain_NodeParameter).Size == 0) {
            NewOrderedPairFunction(EmptyElement, Range);
            Range.Size = 0;

            if (GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 0).KeySpace == "EmptyElement") {
                GetEleOrder(Range, 1) |= EmptyElement;
            }
            else {
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_Dictionaries);
                SelectSolutionLanguageParameterDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_UInt));

                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    Element ExcElement;
                    throw ExcElement;
                }

                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(Domain, Domain_UInt);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_Dictionaries);
                ReadSolutionLanguageParameterDictionariesInformationFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_ZeroElement));

                CopyElementFunction(GetEleOrder(Domain, Domain_ZeroElement), GetEleOrder(Range, 1));
            }
        }
        else {
            GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = GetEleOrderSize(GetEleOrder(Domain, Domain_NodeParameter));
            UIntNewElementOrderFunction(GetEleOrder(Domain, Domain_UInt), Range);

            Element NodeParameter;
            NodeParameter |= GetEleOrder(Domain, Domain_NodeParameter);

            for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {
                GetEleOrder(Domain, Domain_NodeParameter) |= GetEleOrder(NodeParameter, midI);
                RecursionSolutionFactoryConstructRealityInformationFunction(Domain, GetEleOrder(Range, midI));
            }
            
            ZeroElementFunction(EmptyElement, NodeParameter);
        }

        return true;
    }

    Map RecursionSolutionFactoryConstructRealityInformation(&ElementOrderSet, &NullElementSet, RecursionSolutionFactoryConstructRealityInformationFunction);

    bool SolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace QuestionFlowMap_Struct;
        using namespace QuestionNode_Struct;
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace Solution_Struct;
        using namespace RSFCRIF_Parameter;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        Element ParaOrder;
        GetUIntElement(UIntElement) = 5;
        UIntNewElementOrderFunction(UIntElement, ParaOrder);

        unsigned int End = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap));

        GetEleOrder(ParaOrder, Domain_Dictionaries) |= GetEleOrder(Range, SF_ParameterDictionaries);
        NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_UInt));
        NewOrderedPairFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_ParaPair));

        unsigned int midI;
        for (midI = 0; midI < End; midI++) {
            GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_SecoundMap), midI), DomainTree);

            RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_AddNode), (midI * 2) + 1), DomainTree));

            GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_SecoundMap), midI), RangeTree);

            RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_AddNode), (midI * 2) + 1), RangeTree));
        }

        return true;
    }

    Map SolutionFactoryConstructRealityInformation(&NullElementSet, &SolutionFactory, SolutionFactoryConstructRealityInformationFunction);

    bool SolutionFactoryConstructRealityNodeFunction(Element& Domain, Element& Range)
    {
        using namespace QuestionNode_Struct;

        NewQuestionNodeFunction(EmptyElement, Range);

        CopyElementFunction(GetEleOrder(Domain, MapInformation), GetEleOrder(Range, MapInformation));

        return true;
    }

    Map SolutionFactoryConstructRealityNode(&QuestionNodeSet, &NullElementSet, SolutionFactoryConstructRealityNodeFunction);

    bool SolutionFactoryConstructSecoundNodeOrderFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace Solution_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace SolutionLanguageNodeOrder_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap), SLNO_Parameter), SLNO_End));
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap), SLNO_Parameter), SLNO_PageSize));

        GetUIntElement(UIntElement) = End * 2;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode));

        unsigned int midI;
        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)); midI += 2) {
            CopyElementFunction(GetEleOrder(GetEleOrder(Range, SF_AddressOrder), midI / 2), GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI));
            
            SolutionFactoryConstructRealityNodeFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_SecoundMap), SLNO_Order), midI / PageSize), midI % PageSize),
                GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI + 1));
        }

        return true;
    }

    Map SolutionFactoryConstructSecoundNodeOrder(&NullElementSet, &SolutionFactory, SolutionFactoryConstructSecoundNodeOrderFunction);

    bool SolutionFactorySecoundNodeOrderInlinkConstructFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace Solution_Struct;
        using namespace SolutionLanguageNodeOrder_Struct;
        using namespace QuestionNode_Struct;

        unsigned int End = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)) / 2;

        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        Element NodeZero;
        Element NodeOne;

        unsigned int midI, midJ;
        for (midI = 0; midI < End; midI++) {
            NodeZero |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap), midI);
            NodeOne |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI * 2 + 1);

            if (!NullElementSetTest(GetEleOrder(NodeZero, AntecedentQuestionOrder), NullElementSet)) {
                GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(NodeZero, AntecedentQuestionOrder));
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(NodeOne, AntecedentQuestionOrder));

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(NodeZero, AntecedentQuestionOrder)); midJ += 2) {
                    CopyElementFunction(GetEleOrder(GetEleOrder(Range, SF_AddressOrder), GetUIntElement(GetEleOrder(GetEleOrder(NodeZero, AntecedentQuestionOrder), midJ / 2))),
                        GetEleOrder(GetEleOrder(NodeOne, AntecedentQuestionOrder), midJ));
                    CopyElementFunction(GetEleOrder(GetEleOrder(NodeZero, AntecedentQuestionOrder), midJ + 1),
                        GetEleOrder(GetEleOrder(NodeOne, AntecedentQuestionOrder), midJ + 1));
                }
            }

            if (!NullElementSetTest(GetEleOrder(NodeZero, PostQuestionOrder), NullElementSet)) {
                GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(NodeZero, PostQuestionOrder));
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(NodeOne, PostQuestionOrder));

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(NodeZero, PostQuestionOrder)); midJ += 2) {
                    CopyElementFunction(GetEleOrder(GetEleOrder(Range, SF_AddressOrder), GetUIntElement(GetEleOrder(GetEleOrder(NodeZero, PostQuestionOrder), midJ / 2))),
                        GetEleOrder(GetEleOrder(NodeOne, PostQuestionOrder), midJ));
                    CopyElementFunction(GetEleOrder(GetEleOrder(NodeZero, PostQuestionOrder), midJ + 1),
                        GetEleOrder(GetEleOrder(NodeOne, PostQuestionOrder), midJ + 1));
                }
            }

            ZeroElementFunction(EmptyElement, NodeZero);
            ZeroElementFunction(EmptyElement, NodeOne);
        }

        return true;
    }

    Map SolutionFactorySecoundNodeOrderAddressCreater(&NullElementSet, &SolutionFactory, SolutionFactorySecoundNodeOrderInlinkConstructFunction);

    bool SolutionFactorySecoundNodeOrderAPLinkConstructFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace QuestionNode_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        unsigned int APQuestionNodeNumber;
        unsigned int APQuestionNodeAddress[64];
        unsigned int APSolutionNodeNumber;
        unsigned int APSolutionNodeAddress[64];



        return true;
    }

    Map SolutionFactorySecoundNodeOrderAPLinkConstruct(&NullElementSet, &SolutionFactory, SolutionFactorySecoundNodeOrderAPLinkConstructFunction);

    bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;

        ZeroElementFunction(EmptyElement, GetEleOrder(Range, SF_SolutionInformation));

        ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SF_ParameterDictionaries), SL_MapParameter));

        ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SF_ParameterDictionaries), SL_MPContext));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_ParameterDictionaries));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_InformationCreaterSuperIndex));

        ReleaseAddressOrderFunction(EmptyElement, GetEleOrder(Range, SF_AddressOrder));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolutionFactory(&NullElementSet, &SolutionFactory, ReleaseSolutionFactoryFunction);
}