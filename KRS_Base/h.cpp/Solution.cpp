#include"Solution.h"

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
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_ResetANP), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_ResetPNA), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_LoginElement), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_LogoutElement), ElementOrderSet)) {
                    unsigned int midI, midJ;
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_RemoveNode)); midI++) {
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, Solution_RemoveNode), midI), UIntSet)) {
                            return false;
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_AddNode)); midI++) {
                        if(QuestionNodeSetTest(GetEleOrder(GetEleOrder(Ele, Solution_AddNode), midI), QuestionNodeSet)) {
                            return false;
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_ResetANP)); midI++) {
                        if (!OrderedPairTest(GetEleOrder(GetEleOrder(Ele, Solution_ResetANP), midI), OrderedPairSet)) {
                            return false;
                        }
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_ResetANP), midI), 0), UIntSet) &&
                            !ElementOrderSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_ResetANP), midI), 1), OrderedPairSet)) {
                            return false;
                        }
                        for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_ResetANP), midI), 1)); midJ++) {
                            if (!UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                                Ele, Solution_ResetANP), midI), 1), midJ), UIntSet)) {
                                return false;
                            }
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_ResetPNA)); midI++) {
                        if (!OrderedPairTest(GetEleOrder(GetEleOrder(Ele, Solution_ResetPNA), midI), OrderedPairSet)) {
                            return false;
                        }
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_ResetPNA), midI), 0), UIntSet) &&
                            !ElementOrderSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_ResetPNA), midI), 1), ElementOrderSet)) {
                            return false;
                        }
                        for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Ele, Solution_ResetPNA), midI), 1)); midJ++) {
                            if (!UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                                Ele, Solution_ResetPNA), midI), 1), midJ), UIntSet)) {
                                return false;
                            }
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_LoginElement)); midI++) {
                        if (OrderedPairTest(GetEleOrder(GetEleOrder(Ele, Solution_LoginElement), midI), OrderedPairSet)) {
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

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_AddNode)); midI++) {
            if (!OrderedPairTest(GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI), OrderedPairSet)) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI), 0));
                if (QuestionNodeSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI), 1), QuestionNodeSet)) {
                    ReleaseQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI), 1));
                }
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI));
            }
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_AddNode));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_ResetANP)); midI++) {
            if (!OrderedPairTest(GetEleOrder(GetEleOrder(Range, Solution_ResetANP), midI), OrderedPairSet)) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_ResetANP), midI), 0));
                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_ResetANP), midI), 1)); midJ++) {
                    ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                        Range, Solution_ResetANP), midI), 1), midJ));
                }
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_ResetANP), midI), 1));
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_ResetANP), midI));
            }
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_ResetANP));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_ResetPNA)); midI++) {
            if (!OrderedPairTest(GetEleOrder(GetEleOrder(Range, Solution_ResetPNA), midI), OrderedPairSet)) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_ResetPNA), midI), 0));
                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_ResetPNA), midI), 1)); midJ++) {
                    ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                        Range, Solution_ResetPNA), midI), 1), midJ));
                }
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, Solution_ResetPNA), midI), 1));
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_ResetPNA), midI));
            }
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_ResetPNA));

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

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolution(&NullElementSet, &SolutionSet, ReleaseSolutionFunction);

    bool SolutionReplaceQuestionFlowMapFunction(Element& Domain, Element& Range)
    {
        using namespace KRSPollingDrivenZero_Struct;
        using namespace QuestionNode_StateCode;
        using namespace QuestionFlowMap_Struct;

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

            switch (GetUIntElement(GetEleOrder(RemoveNode, MapActiveState))) {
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

            BreakQuestionFlowMapFunction(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), *QFMMap);
            ZeroElementFunction(EmptyElement, RemoveNode);
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode)); midI++) {
            switch (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
                Domain, Solution_AddNode), midI), MapActiveState))) {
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
                GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), LastAddress)) = NodeLastAddress;
            }
            else {
                GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderFirst))
                    = GetUIntElement(GetEleOrder(GetEleOrder(*QFMMap, QFM_FEAddress), StateOrderEnd))
                    = GetUIntElement(ExpandAddress);
            }

            GetEleOrder(ParaPair, 0) |= ExpandAddress;
            GetEleOrder(ParaPair, 1) &= GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI);
            PutQuestionFlowMapFunction(ParaPair, *QFMMap);
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_ResetANP)); midI++) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_ResetANP), midI), 0);
            GetEleOrder(ParaPair, 1) |= *QFMMap;
            ReadQuestionFlowMapFunction(ParaPair, APNode);

            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(APNode, PostQuestionOrder)); midJ++) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(APNode, PostQuestionOrder), midJ));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(APNode, PostQuestionOrder));

            GetEleOrder(APNode, PostQuestionOrder) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_ResetANP), midI), 1);
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_ResetPNA)); midI++) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_ResetPNA), midI), 0);
            GetEleOrder(ParaPair, 1) |= *QFMMap;
            ReadQuestionFlowMapFunction(ParaPair, APNode);

            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(APNode, PostQuestionOrder)); midJ++) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(APNode, PostQuestionOrder), midJ));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(APNode, PostQuestionOrder));

            GetEleOrder(APNode, PostQuestionOrder) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_ResetPNA), midI), 1);
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_LoginElement)); midI++) {
            GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Login)).MapActive(
                GetEleOrder(GetEleOrder(Domain, Solution_LoginElement), midI),
                GetEleOrder(Range, KRSPDZ_EES)
            );
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_LogoutElement)); midI++) {
            GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Logout)).MapActive(
                GetEleOrder(GetEleOrder(Domain, Solution_LogoutElement), midI),
                GetEleOrder(Range, KRSPDZ_EES)
            );
        }

        return true;
    }

    Map SolutionReplaceQuestionFlowMap(&SolutionSet, &KRSPollingDrivenZero, SolutionReplaceQuestionFloaMapFunction);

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

    using namespace KRSSolutionManager_Struct;

    bool NewKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        UIntNewElementOrderFunction(UIntElement, Range);

        return true;
    }

    Map NewKRSSolutionManager(&NullElementSet, &NullElementSet, NewKRSSolutionManagerFunction);

    bool ReleaseKRSSolutionManagerFunction(Element& Domain, Element& Range)
    {

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseKRSSolutionManager(&NullElementSet, &ElementOrderSet, ReleaseKRSSolutionManagerFunction);
}