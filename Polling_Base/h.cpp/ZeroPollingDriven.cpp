#include"ZeroPollingDriven.h"

#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"All_Polling_Base.h"
#include"Thread_Base/h.cpp/All_Thread_Base.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
    using namespace PollingDrivenZero_Struct;
    using namespace QuestionFlowMap_Struct;

    bool LoginEESMapFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        GetUIntElement(UIntElement) = 6;
        UIntNewElementOrderFunction(UIntElement, Range);

        for (unsigned int midI = 0; midI < 6; midI++) {
            GetEleOrder(Range, midI).Size = sizeof(Map);
        }

        GetEleOrder(Range, PDZ_EES_Get).KeySpace = (char*)&GetElementEnvironmentSearcher;
        GetEleOrder(Range, PDZ_EES_Put).KeySpace = (char*)&PutElementEnvironmentSearcher;
        GetEleOrder(Range, PDZ_EES_Occupy).KeySpace = (char*)&OccupyElementEnvironmentSearcher;
        GetEleOrder(Range, PDZ_EES_RelieveOccupy).KeySpace = (char*)&RelieveOccupyElementEnvironmentSearcher;
        GetEleOrder(Range, PDZ_EES_Login).KeySpace = (char*)&LoginElementEnvironmentSearcher;
        GetEleOrder(Range, PDZ_EES_Logout).KeySpace = (char*)&LogoutElementEnvironmentSearcher;

        return true;
    }

    Map LoginEESMap(&NullElementSet, &NullElementSet, LoginEESMapFunction);

    bool NewZeroPollingDrivenZeroFunction(Element& Domain, Element& Range)
    {
        using namespace QuestionNode_StateCode;
        using namespace QuestionNode_Struct;

        Element ZeroElement;

        Element EESElement;

        Element ParameterOrder;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element BoolElement;
        NewBoolElementFunction(EmptyElement, BoolElement);

        Element _8BitTemplate;
        New8BitElementFunction(EmptyElement, _8BitTemplate);
        Element _8BitSuperIndex;

        Element RecursionGraph;
        Element QuestionMap;

        GetUIntElement(UIntElement) = 3;
        UIntNewElementOrderFunction(UIntElement, ParameterOrder);

        NewElementEnvironmentSearcherFunction(EmptyElement, EESElement);

        NewElementEnvironmentFunction(EmptyElement, GetEleOrder(ParameterOrder, 0));
        ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParameterOrder, 1));

        PutEESEnvironmentFunction(ParameterOrder, EESElement);

        GetUIntElement(UIntElement) = 3;
        UIntNewElementOrderFunction(UIntElement, ZeroElement);

        GetUIntElement(UIntElement) = 0;
        UIntToSuperIndexFunction(UIntElement, _8BitSuperIndex);
        CopyElementFunction(_8BitSuperIndex, GetEleOrder(ZeroElement, 0));
        New8BitSearcherFunction(EmptyElement, GetEleOrder(ZeroElement, 1));
        LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ZeroElement, 2));

        LoginSubEESEESFunction(ZeroElement, EESElement);

        Get8BitElement(_8BitTemplate) = SubEES_8Bit_Code::Quote_ElementEnvironmentSearcher;
        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;

        LoginElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        ZeroElement |= EESElement;

        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;
        GetEleOrder(ParameterOrder, 2) &= ZeroElement;
        PutElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        Get8BitElement(_8BitTemplate) = SubEES_8Bit_Code::Quote_ElementEnvironment;
        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;

        LoginElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        ZeroElement |= GetEleOrder(EESElement, EES_Base_Struct::EESEnvironment);

        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;
        GetEleOrder(ParameterOrder, 2) &= ZeroElement;

        PutElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        NewQuestionFlowMapFunction(EmptyElement, RecursionGraph);
        NewQuestionNodeFunction(EmptyElement, ZeroElement);

        CopyElementFunction(RecursionMapSuperIndex, GetEleOrder(ZeroElement, MapInformation));
        ExpandQuestionFlowMapFunction(RecursionGraph, UIntElement);
        GetEleOrder(ParameterOrder, 0) |= UIntElement;
        GetEleOrder(ParameterOrder, 1) &= ZeroElement;
        PutQuestionFlowMapFunction(ParameterOrder, RecursionGraph);

        GetUIntElement(GetEleOrder(GetEleOrder(RecursionGraph, QFM_FEAddress), QFM_PendingE))
            = GetUIntElement(GetEleOrder(GetEleOrder(RecursionGraph, QFM_FEAddress), QFM_PendingF))
            = GetUIntElement(UIntElement);

        NewPollingDrivenZeroFunction(EmptyElement, Range);

        GetEleOrder(ParameterOrder, 0) &= EESElement;
        LoginEESMapFunction(EmptyElement, GetEleOrder(ParameterOrder, 1));
        SetPollingDrivenZeroEESFunction(ParameterOrder, Range);

        SetPollingDrivenZeroRecursionQuestionMapFunction(RecursionGraph, Range);

        GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZRecursionStateCode::PDZ_AskReplace;

        NewQuestionFlowMapFunction(EmptyElement, QuestionMap);
        NewQuestionNodeFunction(EmptyElement, ZeroElement);

        ExpandQuestionFlowMapFunction(QuestionMap, UIntElement);

        CopyElementFunction(PollingDrivenZeroZeroMapSuperIndex, GetEleOrder(ZeroElement, MapInformation));
        GetUIntElement(GetEleOrder(ZeroElement, MapActiveState)) = QN_Pending;
        GetUIntElement(GetEleOrder(GetEleOrder(QuestionMap, QFM_FEAddress), QFM_PendingE))
            = GetUIntElement(GetEleOrder(GetEleOrder(QuestionMap, QFM_FEAddress), QFM_PendingF))
            = GetUIntElement(UIntElement);

        GetEleOrder(ParameterOrder, 0) |= UIntElement;
        GetEleOrder(ParameterOrder, 1) &= ZeroElement;
        PutQuestionFlowMapFunction(ParameterOrder, QuestionMap);

        SetPollingDrivenZeroQuestionMapFunction(QuestionMap, Range);

        SetPollingDrivenZeroUniversalMapSearcherFunction(UniversalMapSearcherElement, Range);

        LoginThreadMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_Thread_Map));

        return true;
    }

    Map NewZeroPollingDrivenZero(&NullElementSet, &NullElementSet, &NewZeroPollingDrivenZeroFunction);

    namespace Code_Test {
        bool ZeroPollingDrivenZeroTotalTestFunction(Element& Domain, Element& Range)
        {
            using namespace QuestionNode_StateCode;
            using namespace QuestionNode_Struct;
            using namespace QuestionFlowMap_ReplacePackage;
            using namespace PDZ_KRS_Pipe_Struct;

            InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
            InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);
            InitializeRecursionSuperIndexFunction(EmptyElement, EmptyElement);
            InitializePollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
            InitializePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
            NewUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);

            Element PDZElement;
            Element Pipeline;

            Element UIntElement;
            NewUIntElementFunction(EmptyElement, UIntElement);
            Element BoolElement;
            NewBoolElementFunction(EmptyElement, BoolElement);
            Element ParaPair;
            NewOrderedPairFunction(EmptyElement, ParaPair);

            Element MapOrder;

            Element MapName;

            Element PutHWNode;

            GetUIntElement(UIntElement) = 6;
            UIntNewElementOrderFunction(UIntElement, MapOrder);

            GetUIntElement(UIntElement) = 1;
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(MapOrder, Package_RemoveNode));
            NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(MapOrder, Package_RemoveNode), 0));
            GetUIntElement(GetEleOrder(GetEleOrder(MapOrder, Package_RemoveNode), 0)) = 0;

            GetUIntElement(UIntElement) = 1;
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(MapOrder, Package_AddNode));

            NewQuestionNodeFunction(EmptyElement, PutHWNode);

            GetUIntElement(UIntElement) = 17;
            ResizeElementFunction(UIntElement, MapName);
            memcpy_s(MapName.KeySpace, 17,
                "CMDPutHelloWorld", 17);
            ElementNameToSuperIndexRQFunction(MapName, GetEleOrder(PutHWNode, MapInformation));
            ReleaseElementFunction(EmptyElement, MapName);

            GetUIntElement(GetEleOrder(PutHWNode, MapActiveState)) = QN_Tractable;

            GetEleOrder(GetEleOrder(MapOrder, Package_AddNode), 0) &= PutHWNode;

            NewPDZ_KRS_PipeFunction(EmptyElement, Pipeline);
            GetEleOrder(Pipeline, PDZ_KRS_Pipe_OrderPackage) &= MapOrder;

            NewZeroPollingDrivenZeroFunction(EmptyElement, PDZElement);

            SetPollingDrivenZeroPDZ_KRS_PipeFunction(Pipeline, PDZElement);

            PollingDrivenZeroMainFunction(EmptyElement, PDZElement);

            ReleasePollingDrivenZeroFunction(EmptyElement, PDZElement);

            ReleaseRecursionSuperIndexFunction(EmptyElement, EmptyElement);
            ReleasePollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
            ReleasePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
            ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);
            ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);

            return true;
        }

        Map ZeroPollingDrivenZeroTotalTest(&NullElementSet, &NullElementSet, ZeroPollingDrivenZeroTotalTestFunction);
    }
}