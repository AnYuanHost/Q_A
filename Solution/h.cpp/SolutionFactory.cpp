#include"SolutionFactory.h"

#include"InformationCreater.h"
#include"All_Solution.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Math/h.cpp/All_Math.h"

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

        NewSolutionLanguageExplainManagerDictionariesFunction(EmptyElement, GetEleOrder(Range, SF_ParameterInformation));

        return true;
    }

    Map NewSolutionFactory(&NullElementSet, &NullElementSet, NewSolutionFactoryFunction);

    bool SetSolutionFactorySolutionInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        GetEleOrder(Range, SF_SolutionInformation) |= Domain;

        return true;
    }

    Map SetSolutionFactorySolutionInformation(&SolutionLanguageExplainManagerSet, &SolutionFactory, SetSolutionFactorySolutionInformationFunction);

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

    bool SetSolutionFactoryAddressOrderFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        if (!NullElementSetTest(GetEleOrder(Range, SF_AddressOrder), NullElementSet)) {
            Element ExcElement;
            throw ExcElement;
        }

        GetEleOrder(Range, SF_AddressOrder) &= Domain;

        return true;
    }

    Map SetSolutionFactoryAddressOrder(&ElementOrderSet, &SolutionFactory, SetSolutionFactoryAddressOrderFunction);

    bool SolutionFactoryCopyInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;

        GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_FirstMap) |=
            GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_FirstMap);

        GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_SecoundMap) |=
            GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap);

        CopySolutionLanguageParameterDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_FirstMapParameter), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_FirstMapParameter));

        CopySolutionLanguageParameterDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_SecoundMapParameter), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_SecoundMapParameter));

        CopySolutionLanguageContextDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_FMPContext), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_FMPContext));
        
        CopySolutionLanguageContextDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_SMPContext), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_SMPContext));

        /*
        CopyLoginOutInformationDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_LoginInformation), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_LoginInformation));
        */

        GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LoginInformation) |=
            GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_LoginInformation);

        /*
        CopyLoginOutInformationDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_LogoutInformation), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_LogoutInformation));
        */

        GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LogoutInformation)
            |= GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_LogoutInformation);

        return true;
    }

    Map SolutionFactoryCopyInformation(&NullElementSet, &SolutionFactory, SolutionFactoryCopyInformationFunction);

    bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace RSFCRIF_Parameter;

        if (GetUIntElement(GetEleOrder(Domain, Domain_Depth)) ==
            GetUIntElement(GetEleOrder(Domain, Domain_UInt))) {
            CopyElementFunction(GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1),
                Range);
        }
        else {
            GetEleOrder(Domain, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter),
                ((unsigned int*)GetEleOrder(Domain, Domain_Address).KeySpace)[GetUIntElement(GetEleOrder(Domain, Domain_UInt))]);
            GetUIntElement(GetEleOrder(Domain, Domain_UInt))++;
            RecursionSolutionFactoryConstructRealityInformationFunction(Domain, Range);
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
        using namespace RSFCRIF_Parameter;

        Element ParameterInformation;
        ParameterInformation |= GetEleOrder(Range, SF_ParameterInformation);

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element Depth;
        NewUIntElementFunction(EmptyElement, Depth);

        Element ParaOrder;
        GetUIntElement(UIntElement) = 4;
        UIntNewElementOrderFunction(UIntElement, ParaOrder);

        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));

        unsigned int ZeroAddress;

        unsigned int midI;
        for (midI = 0; midI < End; midI++) {
            ZeroAddress = ((unsigned int*)GetEleOrder(GetEleOrder(GetEleOrder(
                ParameterInformation, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_FirstAddress).KeySpace)[0];

            if (ZeroAddress % 2 == 0) {
                GetEleOrder(ParaOrder, Domain_NodeParameter) |= 
                    GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_MatchMap), ZeroAddress / 2), DomainTree);
            }
            else {
                GetEleOrder(ParaOrder, Domain_NodeParameter) |=
                    GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_MatchMap), ZeroAddress / 2), RangeTree);
            }

            GetUIntElement(Depth) = GetEleOrder(GetEleOrder(GetEleOrder(ParameterInformation, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_FirstAddress).Size / sizeof(unsigned int);
            GetEleOrder(ParaOrder, Domain_Depth) |= Depth;

            GetUIntElement(UIntElement) = 1;
            GetEleOrder(ParaOrder, Domain_UInt) |= UIntElement;

            GetEleOrder(ParaOrder, Domain_Address) |= GetEleOrder(GetEleOrder(GetEleOrder(
                ParameterInformation, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_FirstAddress);

            RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
                ParameterInformation, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_Information));
        }

        ZeroElementFunction(EmptyElement, ParameterInformation);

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
                    CopyElementFunction(GetEleOrder(Domain, GetUIntElement(GetEleOrder(GetEleOrder(NodeZero, AntecedentQuestionOrder), midJ / 2))),
                        GetEleOrder(GetEleOrder(NodeOne, AntecedentQuestionOrder), midJ));
                    CopyElementFunction(GetEleOrder(GetEleOrder(NodeZero, AntecedentQuestionOrder), midJ + 1),
                        GetEleOrder(GetEleOrder(NodeOne, AntecedentQuestionOrder), midJ + 1));
                }
            }

            if (!NullElementSetTest(GetEleOrder(NodeZero, PostQuestionOrder), NullElementSet)) {
                GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(NodeZero, PostQuestionOrder));
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(NodeOne, PostQuestionOrder));

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(NodeZero, PostQuestionOrder)); midJ += 2) {
                    CopyElementFunction(GetEleOrder(Domain, GetUIntElement(GetEleOrder(GetEleOrder(NodeZero, PostQuestionOrder), midJ / 2))),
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

    Map SolutionFactorySecoundNodeOrderAddressCreater(&ElementOrderSet, &SolutionFactory, SolutionFactorySecoundNodeOrderInlinkConstructFunction);

    bool SolutionFactorySecoundNodeOrderAPLinkConstructFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace QuestionNode_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        Element Node;

        unsigned int AntecedentNumber, PostNumber;
        unsigned int RemoveAntecedentNumber, RemovePostNumber;
        unsigned int AntecedentOrder[64];
        unsigned int PostOrder[64];
        unsigned int RemoveAntecedentOrder[64];
        unsigned int RemovePostOrder[64];

        unsigned int NodeNumber = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap));

        AntecedentNumber = 0;
        PostNumber = 0;
        RemoveAntecedentNumber = 0;
        RemovePostNumber = 0;

        unsigned int midI, midJ, midK;
        for (midI = 0; midI < NodeNumber; midI++) {
            if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_SecoundMap), midI), AntecedentQuestionOrder)) == 0) {

                RemoveAntecedentOrder[RemoveAntecedentNumber] = midI;
                RemoveAntecedentNumber++;
                
                GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Domain, midI));
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_QuestionFlowMap);
                ReadQuestionFlowMapFunction(ParaPair, Node);

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)); midJ += 2) {
                    for (midK = 0; midK < AntecedentNumber; midK++) {

                        if (GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) == AntecedentOrder[midK]) {
                            break;
                        }
                    }

                    if (midK == AntecedentNumber) {
                        AntecedentOrder[AntecedentNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ));

                        AntecedentNumber++;
                    }
                }

                ZeroElementFunction(EmptyElement, Node);
            }

            if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_SecoundMap), midI), PostQuestionOrder)) == 0) {

                RemovePostOrder[RemovePostNumber] = midI;
                RemovePostNumber++;

                GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Domain, midI));
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_QuestionFlowMap);
                ReadQuestionFlowMapFunction(ParaPair, Node);

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)); midJ += 2) {
                    for (midK = 0; midK < PostNumber; midK++) {

                        if (GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) == PostOrder[midK]) {
                            break;
                        }
                    }

                    if (midK == PostNumber) {
                        PostOrder[PostNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ));

                        PostNumber++;
                    }
                }

                ZeroElementFunction(EmptyElement, Node);

            }
        }

        for (midI = 1; midI < AntecedentNumber; midI++) {
            for (midJ = AntecedentNumber - 1; midJ > midI; midJ--) {
                if (AntecedentOrder[midJ - 1] > AntecedentOrder[midJ]) {
                    midK = AntecedentOrder[midI - 1];
                    AntecedentOrder[midJ - 1] = AntecedentOrder[midJ];
                    AntecedentOrder[midJ] = midK;
                }
            }
        }

        for (midI = 1; midI < PostNumber; midI++) {
            for (midJ = PostNumber - 1; midJ > midI; midJ--) {
                if (PostOrder[midJ - 1] > PostOrder[midJ]) {
                    midK = PostOrder[midI - 1];
                    PostOrder[midJ - 1] = PostOrder[midJ];
                    PostOrder[midJ] = midK;
                }
            }
        }



        return true;
    }

    Map SolutionFactorySecoundNodeOrderAPLinkConstruct(&ElementOrderSet, &SolutionFactory, SolutionFactorySecoundNodeOrderAPLinkConstructFunction);

    bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;

        ZeroElementFunction(EmptyElement, GetEleOrder(Range, SF_SolutionInformation));

        ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_FirstMapParameter));
        ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_SecoundMapParameter));

        ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_FMPContext));
        ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SF_ParameterInformation), SL_SMPContext));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_ParameterInformation));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_InformationCreaterSuperIndex));

        ReleaseAddressOrderFunction(EmptyElement, GetEleOrder(Range, SF_AddressOrder));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolutionFactory(&NullElementSet, &SolutionFactory, ReleaseSolutionFactoryFunction);
}