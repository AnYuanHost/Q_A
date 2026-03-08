#include"Solution.h"
#include"Solution_Language.h"

namespace Q_A {

    using namespace Solution_Struct;
    using namespace SolutionStateCode;

    bool SolutionSetTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (GetEleOrderSize(Ele) == SolutionOrderSize) {
                if (UIntSetTest(GetEleOrder(Ele, SolutionState), UIntSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_RemoveNode), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_AddNode), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_LoginElement), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_LogoutElement), ElementOrderSet) &&
                    SolutionLanguageExplainManagerSetTest(GetEleOrder(Ele, Solution_Solution), SolutionLanguageExplainManagerSet)) {
                    unsigned int midI;
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_RemoveNode)); midI++) {
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, Solution_RemoveNode), midI), UIntSet)) {
                            return false;
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_AddNode)); midI += 2) {
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, Solution_AddNode), midI), UIntSet)) {
                            return false;
                        }
                        if(!QuestionNodeSetTest(GetEleOrder(GetEleOrder(Ele, Solution_AddNode), midI + 1), QuestionNodeSet)) {
                            return false;
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_LoginElement)); midI++) {
                        if (!OrderedPairTest(GetEleOrder(GetEleOrder(Ele, Solution_LoginElement), midI), OrderedPairSet)) {
                            return false;
                        }
                        if (!SuperIndexSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_LoginElement), midI), 0), SuperIndexSet) &&
                            !UniversalSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_LoginElement), midI), 1), UniversalSet)) {
                            return false;
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_LogoutElement)); midI++) {
                        if (!OrderedPairTest(GetEleOrder(GetEleOrder(Ele, Solution_LogoutElement), midI), OrderedPairSet)) {
                            return false;
                        }
                        if (!SuperIndexSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_LogoutElement), midI), 0), SuperIndexSet) &&
                            !UniversalSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_LogoutElement), midI), 1), UniversalSet)) {
                            return false;
                        }
                    }
                    return true;
                }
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

        NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SolutionState));
        GetUIntElement(GetEleOrder(Range, SolutionState)) = Solution_Pending;

        return true;
    }

    Map NewSolution(&NullElementSet, &NullElementSet, NewSolutionFunction);

    bool ReleaseSolutionFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, midJ;

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SolutionState));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_RemoveNode)); midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_RemoveNode), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_RemoveNode));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_AddNode)); midI += 2) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI));
            ReleaseQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI + 1));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_AddNode));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_LoginElement)); midI++) {
            if (!OrderedPairTest(GetEleOrder(GetEleOrder(Range, Solution_LoginElement), midI), OrderedPairSet)) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_LoginElement), midI), 0));
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_LoginElement), midI), 1));
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_LoginElement), midI));
            }
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_LoginElement));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_LogoutElement)); midI++) {
            if (!OrderedPairTest(GetEleOrder(GetEleOrder(Range, Solution_LogoutElement), midI), OrderedPairSet)) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_LogoutElement), midI), 0));
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_LogoutElement), midI), 1));
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_LogoutElement), midI));
            }
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_LogoutElement));

        ZeroElementFunction(EmptyElement, GetEleOrder(Range, Solution_Solution));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolution(&NullElementSet, &SolutionSet, ReleaseSolutionFunction);

    bool SolutionReplaceKRSQuestionFlowMapFunction(Element& Domain, Element& Range)
    {
        using namespace Solution_Struct;
        using namespace QuestionNode_Struct;
        using namespace QuestionNode_StateCode;
        using namespace QuestionFlowMap_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace SolutionLanguageNodeOrder_Struct;

        unsigned int End = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));

        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        Element Node;
        Element RealityNode;

        Element  UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        unsigned int ARemoveOrder[64], PRemoveOrder[64];
        unsigned int APOrder[64], PAOrder[64];
        unsigned int AOrder[64], POrder[64];
        unsigned int ARemoveNumber, PRemoveNumber;
        unsigned int APNumber, PANumber;
        unsigned int ANumber, PNumber;

        unsigned int AimNumber;
        unsigned int SubNumber;
        unsigned int SubOrder[64];
        unsigned int ResultAddress;

        Element ANodeOrder[64], PNodeOrder[64];
        Element APNodeOrder[64], PANodeOrder[64];

        ARemoveNumber = PRemoveNumber = 0;
        APNumber = PANumber = 0;
        ANumber = PNumber = 0;

        Element NewOrder;

        unsigned int midI, midJ, midK, midL;

        for (midI = 0; midI < End; midI += 2) {
            if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
                Domain, Solution_AddNode), midI + 1), MapActiveState)) & QN_Parallel == QN_Parallel) {
                continue;
            }

            if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI + 1), AntecedentQuestionOrder)) == 0) {
                APOrder[APNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI));
                APNumber++;
            }

            if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI + 1), PostQuestionOrder)) == 0) {
                PAOrder[PANumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI));
                PANumber++;
            }
        }

        for (midI = 0; midI < APNumber; midI++) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI);
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);
            ReadQuestionFlowMapFunction(ParaPair, Node);

            if (GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)) == 0) {

                ARemoveOrder[ARemoveNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI));
                ARemoveNumber++;

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)); midJ += 2) {
                    for (midK = 0; midK < ANumber; midK++) {
                        if (GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) ==
                            AOrder[midK]) {
                            break;
                        }
                    }

                    if (ANumber == midK) {
                        AOrder[ANumber] = GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ));
                        ANumber++;
                    }
                }
            }

            if (GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)) == 0) {

                PRemoveOrder[PRemoveNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI));
                PRemoveNumber++;

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)); midJ += 2) {
                    for (midK = 0; midK < PNumber; midK++) {
                        if (GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) ==
                            POrder[midK]) {
                            break;
                        }
                    }

                    if (PNumber == midK) {
                        POrder[PNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midK));
                        PNumber++;
                    }
                }
            }

            ZeroElementFunction(EmptyElement, Node);
        }

        SortUIntAddressOrderFunction(AOrder, ANumber);
        SortUIntAddressOrderFunction(POrder, PNumber);
        SortUIntAddressOrderFunction(ARemoveOrder, ARemoveNumber);
        SortUIntAddressOrderFunction(PRemoveOrder, PRemoveNumber);
        SortUIntAddressOrderFunction(APOrder, APNumber);
        SortUIntAddressOrderFunction(PAOrder, PANumber);

        for (midI = 0; midI < ANumber; midI++) {
            GetUIntElement(UIntElement) = AOrder[midI];
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);

            ReadQuestionFlowMapFunction(ParaPair, ANodeOrder[midI]);
        }

        for (midI = 0; midI < PNumber; midI++) {
            GetUIntElement(UIntElement) = POrder[midI];
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);

            ReadQuestionFlowMapFunction(ParaPair, PNodeOrder[midI]);
        }

        for (midI = 0; midI < APNumber; midI++) {
            GetUIntElement(UIntElement) = APOrder[midI];
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);

            ReadQuestionFlowMapFunction(ParaPair, APNodeOrder[midI]);
        }

        for (midI = 0; midI < PANumber; midI++) {
            GetUIntElement(UIntElement) = PAOrder[midI];
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);

            ReadQuestionFlowMapFunction(ParaPair, PANodeOrder[midI]);
        }

        for (midI = 0; midI < APNumber; midI++) {

            GetUIntElement(UIntElement) = ANumber * 2;
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(APNodeOrder[midI], AntecedentQuestionOrder));

            for (midJ = 0; midJ < ANumber; midJ++) {
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(APNodeOrder[midI], AntecedentQuestionOrder), midJ * 2));
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(APNodeOrder[midI], AntecedentQuestionOrder), midJ * 2 + 1));

                GetUIntElement(GetEleOrder(GetEleOrder(APNodeOrder[midI], AntecedentQuestionOrder), midJ * 2)) = AOrder[midJ];
            }
        }

        for (midI = 0; midI < PANumber; midI++) {

            GetUIntElement(UIntElement) = PNumber * 2;
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(PANodeOrder[midI], PostQuestionOrder));

            for (midJ = 0; midJ < PNumber; midJ++) {
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PANodeOrder[midI], PostQuestionOrder), midI * 2));
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PANodeOrder[midI], PostQuestionOrder), midI * 2 + 1));

                GetUIntElement(GetEleOrder(GetEleOrder(PANodeOrder[midI], PostQuestionOrder), midI * 2)) = POrder[midI];
            }
        }

        for (midI = 0; midI < ANumber; midI++) {
            SubNumber = 0;

            for (midJ = 0; midJ < ARemoveNumber; midJ++) {
                SelectQuestionLinkOrderFunction(
                    GetEleOrder(ANodeOrder[midI], PostQuestionOrder), ARemoveOrder[midJ], ResultAddress);

                if (ResultAddress == UINT_MAX) {
                    continue;
                }
                else {
                    SubOrder[SubNumber] = midJ;
                    SubNumber++;
                }
            }

            SubOrder[SubNumber] = ARemoveNumber;
            SubNumber++;
            
            AimNumber = GetEleOrderSize(GetEleOrder(ANodeOrder[midI], PostQuestionOrder)) / 2 - SubNumber + APNumber;

            GetUIntElement(UIntElement) = AimNumber * 2;
            UIntNewElementOrderFunction(UIntElement, NewOrder);

            for (midJ = 0; midJ < GetUIntElement(UIntElement); midJ++) {
                NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
            }

            midK = midL = 0;
            for (midJ = 0; midJ < SubNumber; midJ++) {
                for (midK; midK < SubOrder[midJ]; midK++) {
                    GetUIntElement(GetEleOrder(NewOrder, midL * 2)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(ANodeOrder[midI], PostQuestionOrder), midK * 2));
                    GetUIntElement(GetEleOrder(NewOrder, midL * 2 + 1)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(ANodeOrder[midI], PostQuestionOrder), midK * 2 + 1));
                    midL++;
                }
            }

            for (midJ = 0; midJ < APNumber; midJ++) {
                GetUIntElement(GetEleOrder(NewOrder, midL * 2)) = APOrder[midJ];
                GetUIntElement(GetEleOrder(NewOrder, midL * 2 + 1)) = midI;
            }

            SortQuestionNodeLinkOrderFunction(EmptyElement, NewOrder);

            for (midJ = 0; midJ < AimNumber; midJ++) {
                SelectUIntAddressOrderFunction(APOrder, APNumber, GetUIntElement(GetEleOrder(NewOrder, midJ * 2)), ResultAddress);

                if (ResultAddress == UINT_MAX) {
                    GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(NewOrder, midJ * 2));
                    GetEleOrder(ParaPair, 0) |= UIntElement;
                    GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);
                    ReadQuestionFlowMapFunction(ParaPair, RealityNode);

                    GetUIntElement(GetEleOrder(GetEleOrder(RealityNode, AntecedentQuestionOrder),
                        GetUIntElement(GetEleOrder(NewOrder, midJ * 2 + 1)) * 2 + 1)) =
                        midJ;

                    ZeroElementFunction(EmptyElement, RealityNode);
                }
                else {
                    GetUIntElement(GetEleOrder(NewOrder, midJ * 2 + 1)) = midI;
                    GetUIntElement(GetEleOrder(GetEleOrder(APNodeOrder[ResultAddress], AntecedentQuestionOrder), midI * 2 + 1)) = midJ;
                }
            }

            ReleaseQuestionNodeLinkOrderFunction(EmptyElement, GetEleOrder(ANodeOrder[midI], PostQuestionOrder));
            GetEleOrder(ANodeOrder[midI], PostQuestionOrder) &= NewOrder;
        }

        for (midI = 0; midI < PNumber; midI++) {
            SubNumber = 0;

            for (midJ = 0; midJ < PRemoveNumber; midJ++) {
                SelectQuestionLinkOrderFunction(
                    GetEleOrder(PNodeOrder[midI], AntecedentQuestionOrder), PRemoveOrder[midJ], ResultAddress);

                if (ResultAddress == UINT_MAX) {
                    continue;
                }
                else {
                    SubOrder[SubNumber] = midJ;
                    SubNumber++;
                }
            }

            SubOrder[SubNumber] = PRemoveNumber;
            SubNumber++;

            AimNumber = GetEleOrderSize(GetEleOrder(PNodeOrder[midI], AntecedentQuestionOrder)) / 2 - SubNumber + PANumber;

            GetUIntElement(UIntElement) = AimNumber * 2;
            UIntNewElementOrderFunction(UIntElement, NewOrder);

            for (midJ = 0; midJ < GetUIntElement(UIntElement); midJ++) {
                NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
            }

            midK = midL = 0;
            for (midJ = 0; midJ < SubNumber; midJ++) {
                for (midK; midK < SubOrder[midJ]; midK++) {
                    GetUIntElement(GetEleOrder(NewOrder, midL * 2)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(PNodeOrder[midI], AntecedentQuestionOrder), midK * 2));
                    GetUIntElement(GetEleOrder(NewOrder, midL * 2 + 1)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(PNodeOrder[midI], AntecedentQuestionOrder), midK * 2 + 1));
                    midL++;
                }
            }

            for (midJ = 0; midJ < PANumber; midJ++) {
                GetUIntElement(GetEleOrder(NewOrder, midL * 2)) = PAOrder[midJ];
                GetUIntElement(GetEleOrder(NewOrder, midL * 2 + 1)) = midI;
            }

            SortQuestionNodeLinkOrderFunction(EmptyElement, NewOrder);

            for (midJ = 0; midJ < AimNumber; midJ++) {
                SelectUIntAddressOrderFunction(PAOrder, PANumber, GetUIntElement(GetEleOrder(NewOrder, midJ * 2)), ResultAddress);

                if (ResultAddress == UINT_MAX) {
                    GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(NewOrder, midJ * 2));
                    GetEleOrder(ParaPair, 0) |= UIntElement;
                    GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);
                    ReadQuestionFlowMapFunction(ParaPair, RealityNode);

                    GetUIntElement(GetEleOrder(GetEleOrder(RealityNode, PostQuestionOrder),
                        GetUIntElement(GetEleOrder(NewOrder, midJ * 2 + 1)) * 2 + 1)) =
                        midJ;

                    ZeroElementFunction(EmptyElement, RealityNode);
                }
                else {
                    GetUIntElement(GetEleOrder(NewOrder, midJ * 2 + 1)) = midI;
                    GetUIntElement(GetEleOrder(GetEleOrder(PANodeOrder[ResultAddress], PostQuestionOrder), midI * 2 + 1)) = midJ;
                }
            }

            ReleaseQuestionNodeLinkOrderFunction(EmptyElement, GetEleOrder(PNodeOrder[midI], AntecedentQuestionOrder));
            GetEleOrder(PNodeOrder[midI], AntecedentQuestionOrder) &= NewOrder;
        }

        for (midI = 0; midI < ANumber; midI++) {
            ZeroElementFunction(EmptyElement, ANodeOrder[midI]);
        }

        for (midI = 0; midI < PNumber; midI++) {
            ZeroElementFunction(EmptyElement, PNodeOrder[midI]);
        }

        for (midI = 0; midI < APNumber; midI++) {
            ZeroElementFunction(EmptyElement, APNodeOrder[midI]);
        }

        for (midI = 0; midI < PANumber; midI++) {
            ZeroElementFunction(EmptyElement, PANodeOrder[midI]);
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode)); midI++) {
            RemoveQuestionFlowMapNodeFunction(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), Domain);
        }

        return true;
    }

    Map SolutionReplaceKRSQuestionFlowMap(&SolutionSet, &QuestionFlowMap, SolutionReplaceKRSQuestionFlowMapFunction);

    bool SortUIntAddressOrderFunction(unsigned int* Array, unsigned int Size)
    {
        unsigned int midI, midJ, midUInt;

        for (midI = 1; midI < Size; midI++) {
            for (midJ = Size - 1; midJ > midI; midJ--) {
                if (Array[midJ] < Array[midJ - 1]) {
                    midUInt = Array[midJ];
                    Array[midJ] = Array[midJ - 1];
                    Array[midI - 1] = midUInt;
                }
            }
        }

        return true;
    }

    bool SelectUIntAddressOrderFunction(unsigned int* Array, unsigned int Size, unsigned int UIntInformation, unsigned int& ResultAddress)
    {
        unsigned int midI;

        for (midI = 0; midI < Size; midI++) {
            if (UIntInformation == Array[midI]) {
                ResultAddress = midI;
                break;
            }
        }

        if (midI == Size) {
            ResultAddress = UINT_MAX;
        }

        return true;
    }

    bool SelectQuestionLinkOrderFunction(Element& LinkOrder, unsigned int UIntInformation, unsigned int& ResultAddress)
    {
        unsigned int midI;
        for (midI = 0; midI < GetEleOrderSize(LinkOrder); midI += 2) {
            if (UIntInformation == GetUIntElement(GetEleOrder(LinkOrder, midI + 1))) {
                ResultAddress = midI / 2;
                break;
            }
        }

        if (midI == GetEleOrderSize(LinkOrder)) {
            ResultAddress = UINT_MAX;
        }

        return true;
    }

    bool SolutionLoginOutKRSElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
    {
        using namespace Solution_Struct;
        using namespace KRSPollingDrivenZero_Struct;

        unsigned int midI;

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_LoginElement)); midI++) {
            GetMapElement(GetEleOrder(GetEleOrder(Range, 1), KRSPDZ_EES_Login)).MapActive(
                GetEleOrder(GetEleOrder(Domain, Solution_LoginElement), midI),
                GetEleOrder(Range, 0)
            );
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_LogoutElement)); midI++) {
            GetMapElement(GetEleOrder(GetEleOrder(Range, 1), KRSPDZ_EES_Logout)).MapActive(
                GetEleOrder(GetEleOrder(Domain, Solution_LogoutElement), midI),
                GetEleOrder(Range, 0)
            );
        }

        return true;
    }

    Map SolutionLoginOutKRSElementEnvironmentSearcher(&SolutionSet, &OrderedPairSet, SolutionLoginOutKRSElementEnvironmentSearcherFunction);

    bool SolutionReplaceKRSPollingDrivenFunction(Element& Domain, Element& Range)
    {
        using namespace KRSPollingDrivenZero_Struct;
        using namespace QuestionNode_StateCode;
        using namespace QuestionFlowMap_Struct;
        using namespace QuestionNode_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        unsigned int midI, midJ;
        unsigned int StateOrderFirst, StateOrderEnd;
        unsigned int NodeLastAddress, NodeNextAddress;

        Element RemoveNode;
        Element APNode;
        Element ZeroElement;

        Element* QFMMap = &GetEleOrder(Range, KRSPDZ_QuestionMap);

        Element ExpandAddress;
        NewUIntElementFunction(EmptyElement, ExpandAddress);

        GetUIntElement(GetEleOrder(Domain, SolutionState)) = Solution_Replacing;

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode)); midI++) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI);
            GetEleOrder(ParaPair, 1) |= *QFMMap;
            ReadQuestionFlowMapFunction(ParaPair, RemoveNode);

            switch (GetUIntElement(GetEleOrder(RemoveNode, MapActiveState)) & 0x7) {
            case QN_Untractable:
            case QN_TraUntractable:
                StateOrderFirst = QFM_UntractableF;
                StateOrderEnd = QFM_UntractableE;
                break;
            case QN_Pending:
                StateOrderFirst = QFM_PendingF;
                StateOrderEnd = QFM_PendingE;
                break;
            default:
                Element ExcElement;
                throw ExcElement;
            }

            NodeLastAddress = GetUIntElement(GetEleOrder(RemoveNode, LastAddress));
            NodeNextAddress = GetUIntElement(GetEleOrder(RemoveNode, NextAddress));
            if (NodeLastAddress != UINT_MAX) {
                GetUIntElement(UIntElement) = NodeLastAddress;
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= *QFMMap;
                ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
                GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
                ZeroElementFunction(EmptyElement, ZeroElement);
            }
            else {
                GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderFirst)) = NodeNextAddress;
            }
            if (NodeNextAddress != UINT_MAX) {
                GetUIntElement(UIntElement) = NodeNextAddress;
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= *QFMMap;
                ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
                GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
                ZeroElementFunction(EmptyElement, ZeroElement);
            }
            else {
                GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderEnd)) = NodeLastAddress;
            }

            RemoveQuestionFlowMapNodeFunction(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), *QFMMap);
            ZeroElementFunction(EmptyElement, RemoveNode);
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode)); midI += 2) {
            switch (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
                Domain, Solution_AddNode), midI + 1), MapActiveState)) & 0x7) {
            case QN_Tractable:
                StateOrderFirst = QFM_TractableF;
                StateOrderEnd = QFM_TractableE;
                break;
            case QN_Pending:
                StateOrderFirst = QFM_PendingF;
                StateOrderEnd = QFM_PendingE;
                break;
            case QN_Untractable:
            case QN_TraUntractable:
                StateOrderFirst = QFM_UntractableF;
                StateOrderEnd = QFM_UntractableE;
                break;
            default:
                Element ExcElement;
                throw ExcElement;
            }

            ExpandQuestionFlowMapFunction(*QFMMap, ExpandAddress);

            NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderEnd));
            if (NodeLastAddress != UINT_MAX) {
                GetUIntElement(UIntElement) = NodeLastAddress;
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= *QFMMap;
                ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
                GetUIntElement(GetEleOrder(ZeroElement, NextAddress))
                    = GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderEnd))
                    = GetUIntElement(ExpandAddress);
                ZeroElementFunction(EmptyElement, ZeroElement);
                GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI + 1), LastAddress)) = NodeLastAddress;
            }
            else {
                GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderFirst))
                    = GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderEnd))
                    = GetUIntElement(ExpandAddress);
            }

            GetEleOrder(ParaPair, 0) |= ExpandAddress;
            GetEleOrder(ParaPair, 1) &= GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI + 1);
            PutQuestionFlowMapFunction(ParaPair, *QFMMap);
        }

        GetEleOrder(ParaPair, 0) |= GetEleOrder(Range, 0);
        GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 1);
        SolutionLoginOutKRSElementEnvironmentSearcherFunction(Domain, ParaPair);

        return true;
    }

    Map SolutionReplaceKRSPollingDriven(&SolutionSet, &ElementOrderSet, SolutionReplaceKRSPollingDrivenFunction);

    using namespace KRSSolutionManager_Struct;

    bool KRSSolutionManagerTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (GetEleOrderSize(Ele) == 2) {
                if (ElementOrderSetTest(GetEleOrder(Ele, KRSSolutionParameter), ElementOrderSet)) {
                    if (GetEleOrderSize(GetEleOrder(Ele, KRSSolutionParameter)) == 5) {
                        if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, KRSSolutionParameter), KRSSolutionOrderPageSize), UIntSet) &&
                            UIntSetTest(GetEleOrder(GetEleOrder(Ele, KRSSolutionParameter), KRSSolutionOrderExpandSize), UIntSet) &&
                            UIntSetTest(GetEleOrder(GetEleOrder(Ele, KRSSolutionParameter), KRSSolutionOrderRetainSize), UIntSet) &&
                            UIntSetTest(GetEleOrder(GetEleOrder(Ele, KRSSolutionParameter), KRSSolutionOrderEnd), UIntSet) &&
                            UIntSetTest(GetEleOrder(GetEleOrder(Ele, KRSSolutionParameter), KRSSolutionOrderEmptySize), UIntSet)) {
                            return true;
                        }
                    }
                }
            }
        }

        return false;
    }

    Set KRSSolutionManager(EmptyElement, KRSSolutionManagerTest);

    bool NewKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        GetUIntElement(UIntElement) = 2;

        UIntNewElementOrderFunction(UIntElement, Range);

        GetUIntElement(UIntElement) = 5;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSSolutionParameter));
        {
            NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize));
            NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderExpandSize));
            NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderRetainSize));
            NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd));
            NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEmptySize));
            GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize))     = 16;
            GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderExpandSize))   = 2;
            GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderRetainSize))   = 3;
            GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd))          = 0;
            GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEmptySize))    = 0;
        }

        return true;
    }

    Map NewKRSSolutionManager(&NullElementSet, &NullElementSet, NewKRSSolutionManagerFunction);

    bool ReadKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSSolutionParameter), KRSSolutionOrderPageSize));
        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), KRSSolutionParameter), KRSSolutionOrderEnd));

        unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

        if (Address >= End) {
            Element ExcElement;
            throw ExcElement;
        }

        Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
            Domain, 1), KRSSolutionOrder), Address / PageSize), Address % PageSize);

        return true;
    }

    Map ReadKRSSolutionManager(&OrderedPairSet, &NullElementSet, ReadKRSSolutionManagerFunction);

    bool LoginKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        unsigned int midI;
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize));
        unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderExpandSize));
        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd));

        if (End == GetEleOrderSize(GetEleOrder(Range, KRSSolutionOrder)) * PageSize) {
            Element ElementOrder;
            unsigned int AimOrderSize = GetEleOrderSize(GetEleOrder(Range, KRSSolutionOrder)) + ExpandSize;
            GetUIntElement(UIntElement) = AimOrderSize;
            UIntNewElementOrderFunction(UIntElement, ElementOrder);
            for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, KRSSolutionOrder)); midI++) {
                GetEleOrder(ElementOrder, midI) &= GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), midI);
            }
            GetUIntElement(UIntElement) = PageSize;
            for (midI; midI < AimOrderSize; midI++) {
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(ElementOrder, midI));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSSolutionOrder));
            GetEleOrder(Range, KRSSolutionOrder) &= ElementOrder;
        }

        GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), End / PageSize), End % PageSize) &= Domain;

        GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd))++;

        return true;
    }

    Map LoginKRSSolutionManager(&SolutionSet, &KRSSolutionManager, LoginKRSSolutionManagerFunction);

    bool LogoutKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        unsigned int Address = GetUIntElement(Domain);

        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize));

        if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), Address / PageSize), Address % PageSize), NullElementSet)) {
            Element ExcElement;
            throw ExcElement;
        }

        ReleaseSolutionFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), Address / PageSize), Address % PageSize) );

        GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEmptySize))++;

        return true;
    }

    Map LogoutKRSSolutionManager(&UIntSet, &KRSSolutionManager, LogoutKRSSolutionManagerFunction);

    bool DefragmentKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, midJ;
        unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, KRSSolutionOrder));
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize));
        unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderRetainSize));
        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd));
        unsigned int EmptySize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEmptySize));

        unsigned int AimSize;
        bool SwapState;

        if (End == 0) {
            Element ExcElement;
            throw ExcElement;
        }

        for (midI = 0; midI < End; midI++) {
            SwapState = true;
            for (midJ = End - 1; midJ > 0; midJ--) {
                if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), midJ / PageSize), midJ % PageSize), NullElementSet) &&
                    NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), (midJ - 1) / PageSize), (midJ - 1) % PageSize), NullElementSet)) {
                    SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), midJ / PageSize), midJ % PageSize),
                        GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), (midJ - 1) / PageSize), (midJ - 1) % PageSize));
                    SwapState = false;
                }
            }
            if (SwapState) {
                break;
            }
        }

        AimSize = (End - EmptySize - 1) / PageSize + RetainSize;
        if (AimSize < OrderSize) {
            Element ElementOrder;
            Element UIntElement;
            NewUIntElementFunction(EmptyElement, UIntElement);
            GetUIntElement(UIntElement) = (End - EmptySize - 1) / PageSize + RetainSize;
            UIntNewElementOrderFunction(UIntElement, ElementOrder);

            for (midI = 0; midI < AimSize; midI++) {
                GetEleOrder(ElementOrder, midI) &= GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), midI);
            }
            for (midI; midI < OrderSize; midI++) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), midI));
            }

            GetEleOrder(Range, KRSSolutionOrder) &= ElementOrder;
        }

        GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd)) = End - EmptySize;
        GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEmptySize)) = 0;

        return true;
    }

    Map DefragmentKRSSolutionManager(&NullElementSet, &KRSSolutionManager, DefragmentKRSSolutionManagerFunction);

    bool ReleaseKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize));
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderExpandSize));
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderRetainSize));
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd));
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEmptySize));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSSolutionParameter));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseKRSSolutionManager(&NullElementSet, &ElementOrderSet, ReleaseKRSSolutionManagerFunction);
}