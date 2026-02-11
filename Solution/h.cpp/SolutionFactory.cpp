#include"SolutionFactory.h"

namespace Q_A {

    bool SolutionFactoryTest(Element& Ele, Set& S)
    {
        return false;
    }

    Set SolutionFactory(EmptyElement, SolutionFactoryTest);

    bool NewSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        GetUIntElement(UIntElement) = 5;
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

        CopyLoginOutInformationDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_LoginInformation), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_LoginInformation));

        CopyLoginOutInformationDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_LogoutInformation), GetEleOrder(GetEleOrder(
                Range, SF_ParameterInformation), SL_LogoutInformation));

        return true;
    }

    Map SolutionFactoryCopyInformation(&NullElementSet, &SolutionFactory, SolutionFactoryCopyInformationFunction);

    bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace RSFCRIF_Parameter;

        if (GetEleOrder(Domain, Domain_QuestionNodeOrder).Size == 0 &&
            GetEleOrder(Domain, Domain_LanguageNodeOrder).Size == 0) {
            if (GetEleOrder(GetEleOrder(Domain, Domain_QuestionNodeOrder), 0).Size == 0) {
                return true;
            }
            else {
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Range, Range_SolutionParameterDictionaries);
                SelectSolutionLanguageContextDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_UIntElement));

                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(Domain, Domain_UIntElement);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Range, Range_SolutionParameterDictionaries);
                ReadSolutionLanguageParameterDictionariesInformationFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_ZeroElement));

                if (NullElementSetTest(GetEleOrder(Domain, Domain_ZeroElement), NullElementSet)) {
                    CopyElementFunction(GetEleOrder(GetEleOrder(Domain, Domain_QuestionNodeOrder), 1), GetEleOrder(Domain, Domain_ZeroElement));

                    GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(Domain, Domain_UIntElement);
                    GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ZeroElement);
                    PutSolutionLanguageParameterDictionariesInformationFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Range, Range_SolutionParameterDictionaries));
                }

                ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));
            }
        }

        return true;
    }

    Map RecursionSolutionFactoryConstructRealityInformation(&ElementOrderSet, &OrderedPairSet, RecursionSolutionFactoryConstructRealityInformationFunction);

    bool SolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace QuestionFlowMap_Struct;
        using namespace QuestionNode_Struct;

        unsigned int midI;

        return true;
    }

    Map SolutionFactoryConstructRealityInformation(&NullElementSet, &SolutionFactory, SolutionFactoryConstructRealityInformationFunction);

    bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;

        ZeroElementFunction(EmptyElement, GetEleOrder(Range, SF_SolutionInformation));

        ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, GetEleOrder(Range, SF_ParameterInformation));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_InformationCreaterSuperIndex));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolutionFactory(&NullElementSet, &SolutionFactory, ReleaseSolutionFactoryFunction);
}