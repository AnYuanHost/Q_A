#include"SolutionFactory.h"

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

        NewSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SF_ParameterDictionaries));

        NewSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SF_ContextDictionaries));

        return true;
    }

    Map NewSolutionFactory(&NullElementSet, &NullElementSet, NewSolutionFactoryFunction);

    bool SetSolutionFactorySolutionInformationFunction(Element& Domain, Element& Range)
    {
    	std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
        using namespace SolutionFactory_Struct;

        GetEleOrder(Range, SF_SolutionInformation) |= Domain;

        return true;
    }

    Map SetSolutionFactorySolutionInformation(&SolutionLanguageExplainManager, &SolutionFactory, SetSolutionFactorySolutionInformationFunction);

    bool SetSolutionFactoryQuestionFlowMapFunction(Element& Domain, Element& Range)
    {
    	std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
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

    bool SolutionFactorySetSolutionInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace Solution_Struct;

        GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_Information) |= GetEleOrder(Range, SF_SolutionInformation);

        return true;
    }

    Map SolutionFactorySetSolutionInformation(&NullElementSet, &SolutionFactory, SolutionFactorySetSolutionInformationFunction);

    bool SolutionFactoryAskAddressFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace SolutionLanguageNodeOrder_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_SecoundMap), SLNO_Parameter), SLNO_End));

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
        using namespace SolutionLanguageParameterDictionaries_Struct;

        CopySolutionLanguageParameterDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_MapParameter), GetEleOrder(
                Range, SF_ParameterDictionaries));

        CopySolutionLanguageContextDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_MPContext), GetEleOrder(
                Range, SF_ContextDictionaries));

        return true;
    }

    Map SolutionFactoryCopyParameterInformation(&NullElementSet, &SolutionFactory, SolutionFactoryCopyParameterInformationFunction);

    bool SolutionFactoryConstructRealityMapInformationFunction(Element& Domain, Element& Range)
    {
        using namespace QuestionNode_Struct;

        CopyElementFunction(GetEleOrder(Domain, MapInformation), GetEleOrder(Range, MapInformation));

        return true;
    }

    Map SolutionFactoryConstructRealityMapInformation(&QuestionNodeSet, &QuestionNodeSet, SolutionFactoryConstructRealityMapInformationFunction);

    // 取参数行的**规范值**（SLPD_BaseInformation）作为叶子对偶的第二半。
    // 不能用 SLPD_Information：沙盒 CompileSolutionSLM 路径从不写它（恒空），
    // 拿它当"实际检索信息"等于每个参数都绑不上。权威口径见
    // ServiceEngine 的 InitSandboxCommonVarsInner。
    static bool ReadParamBaseInformation(Element& ParamDict,
        unsigned int Index, Element& Out)
    {
        using namespace SolutionLanguageParameterDictionaries_Struct;
        try {
            Element& PD = GetEleOrder(ParamDict, SLPD_Parameter);
            unsigned int PageSize = GetUIntElement(GetEleOrder(PD, SLPD_PageSize));
            unsigned int End = GetUIntElement(GetEleOrder(PD, SLPD_End));
            if (PageSize == 0 || Index >= End) return false;
            Element& Page = GetEleOrder(GetEleOrder(ParamDict, SLPD_Order), Index / PageSize);
            if (!ElementOrderSetTest(Page, ElementOrderSet)) return false;
            Element& Row = GetEleOrder(Page, (Index % PageSize) * SLPD_OrderSize);
            if (!ElementOrderSetTest(Row, ElementOrderSet) ||
                GetEleOrderSize(Row) <= SLPD_BaseInformation) return false;
            CopyElementFunction(GetEleOrder(Row, SLPD_BaseInformation), Out);
            return Out.KeySpace != nullptr;
        }
        catch (...) { return false; }
    }


    bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace DomainInformationTypeName;
        using namespace RSFCRIF_Parameter;

        if (GetEleOrder(Domain, Domain_NodeParameter).Size == 0) {
            NewOrderedPairFunction(EmptyElement, Range);
            Range.Size = 0;

            // 无参数树（空 DomainTree/RangeTree——合法脚本构造）：
            // 产空叶子直接返回，避免对空 KeySpace 读槽 1 越界。
            if (NullElementSetTest(GetEleOrder(Domain, Domain_NodeParameter), NullElementSet)) {
                return true;
            }


            GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
            GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= EmptyElementName;
            ElementEqualFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_Bool));

            if (GetBoolElement(GetEleOrder(Domain, Domain_Bool)) == true) {
                GetEleOrder(Range, 1) |= EmptyElement;
            }
            else {
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                SelectSolutionLanguageContextDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_UInt));

                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    Element ExcElement;
                    throw ExcElement;
                }

                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(Domain, Domain_UInt);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                ReadSolutionLanguageContextDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_ZeroElement));

                CopyElementFunction(GetEleOrder(Domain, Domain_ZeroElement), GetEleOrder(Range, 0));

                ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));

                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ParameterDictionaries);
                SelectSolutionLanguageParameterDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_UInt));

                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    Element ExcElement;
                    throw ExcElement;
                }

                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(Domain, Domain_UInt);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ParameterDictionaries);
                // 叶子对偶第二半 = 参数规范值（SLPD_BaseInformation）。
                // 原来读 SLPD_Information，而沙盒编译路径从不写该槽（恒空），
                // 于是每个参数叶的第二半都是空，参数永远绑不上。
                if (!ReadParamBaseInformation(GetEleOrder(Domain, Domain_ParameterDictionaries),
                    GetUIntElement(GetEleOrder(Domain, Domain_UInt)),
                    GetEleOrder(Domain, Domain_ZeroElement))) {
                    ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));
                }

                CopyElementFunction(GetEleOrder(Domain, Domain_ZeroElement), GetEleOrder(Range, 1));

                ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));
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
                // 递归只产出叶子对偶的第一半（语境超索引），第二半（检索
                // 信息）必须在这里补上，否则叶子是 {超索引, 空}，PD 侧取值
                // 必然拿空。
                {
                    Element& Lf = GetEleOrder(Range, midI);
                    Element& NPm = GetEleOrder(Domain, Domain_NodeParameter);
                    if (Lf.KeySpace != nullptr && Lf.Size == 0 &&
                        NPm.KeySpace != nullptr && NPm.Size == 0) {
                        // 必须真正拷一份：CopyElementFunction 是浅拷贝，
                        // 两个位置会共用同一块 KeySpace，之后任一侧释放
                        // 就是二次释放（实测 [MF] bad-free size=4294967296
                        // 直接把 daemon 打崩在 .pi 解析阶段）。
                        Element& Src = ((Element*)NPm.KeySpace)[0];
                        Element& Dst = ((Element*)Lf.KeySpace)[1];
                        if (Src.KeySpace != nullptr && Src.Size > 0) {
                            ZeroElementFunction(EmptyElement, Dst);
                            Dst.KeySpace = new char[Src.Size];
                            Dst.Size = Src.Size;
                            memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
                        }
                    }
                }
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
        GetUIntElement(UIntElement) = 7;
        UIntNewElementOrderFunction(UIntElement, ParaOrder);

        NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_UInt));
        NewBoolElementFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_Bool));
        NewOrderedPairFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_ParaPair));
        GetEleOrder(ParaOrder, Domain_ParameterDictionaries) |= GetEleOrder(Domain, 1);
        GetEleOrder(ParaOrder, Domain_ContextDictionaries) |= GetEleOrder(Domain, 2);

        GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, 0), DomainTree);

        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, DomainTree));

        // Fingerprint: the node's own Domain/Range trees as the factory sees
        // them. A node whose RangeTree is empty here ends up with no output
        // slot at all, and any primitive that writes through the engine's
        // Range (CopyElement) then writes into a detached element - the value
        // never reaches the declared output.
        {
            static unsigned int s_F = 0;
            if (s_F < 60) {
                s_F++;
                Element& DT9 = GetEleOrder(GetEleOrder(Domain, 0), DomainTree);
                Element& RT9 = GetEleOrder(GetEleOrder(Domain, 0), RangeTree);
                char MI9[40] = { 0 };
                Element& MIE = GetEleOrder(GetEleOrder(Domain, 0), MapInformation);
                if (MIE.KeySpace != nullptr && MIE.Size > 0) {
                    unsigned int L9 = MIE.Size - 1 < 39 ? MIE.Size - 1 : 39;
                    memcpy(MI9, MIE.KeySpace, L9);
                }
                fprintf(stderr, "[RFI] mi=%s dt(sz=%u n=%u) rt(sz=%u n=%u)%c",
                    MI9, DT9.Size, GetEleOrderSize(DT9),
                    RT9.Size, GetEleOrderSize(RT9), 10);
                fflush(stderr);
            }
        }
        GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, 0), RangeTree);

        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, RangeTree));

        ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_UInt));
        ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_Bool));
        ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, Domain_ParaPair));

        return true;
    }

    Map SolutionFactoryConstructRealityInformation(&ElementOrderSet, &QuestionNodeSet, SolutionFactoryConstructRealityInformationFunction);

    bool SolutionFactoryConstructSecoundNodeOrderFunction(Element& Domain, Element& Range)
    {
    	std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
        using namespace SolutionFactory_Struct;
        using namespace Solution_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace SolutionLanguageNodeOrder_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element ParaOrder;
        GetUIntElement(UIntElement) = 3;
        UIntNewElementOrderFunction(UIntElement, ParaOrder);

        Element OneNode;
        Element AimNode;

        unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap), SLNO_Parameter), SLNO_End));
        unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap), SLNO_Parameter), SLNO_PageSize));
        // 第二图节点数指纹：构建只产出 1 个节点（[BBI] add=1）而脚本写着 4 个时，
        // 唯一能区分"解析未读到"与"工厂循环提前退出"的就是这里的 End/PageSize。
        fprintf(stderr, "[C2ND] end=%u page=%u addn=%u%c", End, PageSize,
            (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)), 10);
        fflush(stderr);

        GetUIntElement(UIntElement) = End;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode));

        unsigned int midI;
        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)); midI++) {
            CopyElementFunction(GetEleOrder(GetEleOrder(Range, SF_AddressOrder), midI), 
                GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI));

            // ParaOrder is one order reused by every iteration of this loop and
            // every slot write below is `|=`, which only fills an EMPTY child.
            // Without clearing, iteration N reads whatever iteration N-1 left
            // behind - and when a graph slot is consumed more than once the
            // extra iteration resolves to the previous node's dictionary. The
            // measured symptom is a solution whose second graph is complete in
            // the source but never expands at runtime (a 3-node script with one
            // parameter read by two nodes stays a single pending node).
            for (unsigned int ClearI = 0; ClearI < GetEleOrderSize(ParaOrder); ClearI++) {
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, ClearI));
            }
            GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI);
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_QuestionFlowMap);
            ReadQuestionFlowMapFunction(ParaOrder, AimNode);

            fprintf(stderr, "[C2ND] it=%u%c", midI, 10); fflush(stderr);
            GetUIntElement(UIntElement) = midI;
            GetEleOrder(ParaOrder, 0) |= UIntElement;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap);
            ReadSolutionLanguageNodeOrderFunction(ParaOrder, OneNode);
            fprintf(stderr, "[C2ND] it=%u read-ok%c", midI, 10); fflush(stderr);

            SolutionFactoryConstructRealityMapInformationFunction(OneNode, AimNode);

            SolutionFactorySecoundNodeStateConstructFunction(OneNode, AimNode);

            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_AddressOrder);
            SolutionFactorySecoundNodeOrderInlinkConstructFunction(ParaOrder, AimNode);

            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SF_ContextDictionaries);
            SolutionFactoryConstructRealityInformationFunction(ParaOrder, AimNode);


            ZeroElementFunction(EmptyElement, OneNode);
            ZeroElementFunction(EmptyElement, AimNode);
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

        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        unsigned int midI;

        if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, 0), AntecedentQuestionOrder), NullElementSet)) {
            GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 0), AntecedentQuestionOrder));
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, AntecedentQuestionOrder));

            for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 0), AntecedentQuestionOrder)); midI += 2) {
                CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), AntecedentQuestionOrder), midI))),
                    GetEleOrder(GetEleOrder(Range, AntecedentQuestionOrder), midI));
                CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), AntecedentQuestionOrder), midI + 1),
                    GetEleOrder(GetEleOrder(Range, AntecedentQuestionOrder), midI + 1));
            }
        }

        if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, 0), PostQuestionOrder), NullElementSet)) {
            GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 0), PostQuestionOrder));
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PostQuestionOrder));

            for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 0), PostQuestionOrder)); midI += 2) {
                CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), PostQuestionOrder), midI))),
                    GetEleOrder(GetEleOrder(Range, PostQuestionOrder), midI));
                CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), PostQuestionOrder), midI + 1),
                    GetEleOrder(GetEleOrder(Range, PostQuestionOrder), midI + 1));
            }
        }

        return true;
    }

    Map SolutionFactorySecoundNodeOrderInlinkConstruct(&OrderedPairSet, &QuestionNodeSet, SolutionFactorySecoundNodeOrderInlinkConstructFunction);

    bool SolutionFactorySecoundNodeStateConstructFunction(Element& Domain, Element& Range)
    {
        using namespace QuestionNode_Struct;
        using namespace QuestionNode_StateCode;

        unsigned int State = GetUIntElement(GetEleOrder(Domain, MapActiveState));
        // .lan 图2 启发性节点（Untractable）：实例化为
        // QN_Untractable|QN_Inspire——先入不可行链，BackPushQuestionFlowMap
        // 在全部图内前驱落定后晋升为 QN_Pending|QN_Inspire（保 0x100），
        // 再由捕获-构建-替换原地展开为子任务链。保证子链读到的共享
        // 语境项已被前驱 CopyElement 写入（防引用叶传播竞态）。
        if ((State & 0x7) == QN_Untractable) {
            State = QN_Untractable | QN_Inspire;
        }
        // ★ 非根 Pending 归一为 Untractable（不加 Inspire 位）：
        // 图2 里写 Pending 的本意是「等图内前驱落定后再执行」，但 Pending
        // 在这套状态机里**只对图2 首节点有意义**——替换时由
        // SolutionReplaceKRSQuestionFlowMap 按 A-P 边界把它接上上游。
        // 一旦这个 Pending 节点带图内前驱不是"无"，它就成了死状态：
        //   · 不在 Tractable 链 → 不被 AllotPD 派单执行；
        //   · BackPush 的兜底晋升只扫 Untractable/TraUntractable 链 → 够不着它；
        //   · 没有 Inspire 位 → 捕获器不认领（只认 0x103/0x104）。
        // 三个出口全断，整条下游子图（含共享槽的等待者）永久冻结。
        // 归一成 Untractable 后走的正是设计好的那条路：BackPush 在前驱
        // 全部 Processed/Success 时把它提升到 Tractable，再由 AllotPD 执行。
        // 实证：ParadigmSyllogismRun.lan 图2 的非根首节点 SyllogismDecode
        // 写 Pending，其下游 SyllogismStage1..ParadigmTrace 全部 0x104 恒不变，
        // [SCN] ante-wait 每轮重复打同一组 a=54..59，step 持续空转。
        if ((State & 0x7) == QN_Pending) {
            bool HasAntecedent = false;
            try {
                // 判据读 **Domain**（.lan 节点语言序的 AntecedentQuestionOrder），
                // 不能读 Range：本函数在 Same-Order-InlinkConstruct **之前**
                // 被调用，此刻 Range 里还没有把图内前驱写进去。
                Element& Ante = GetEleOrder(Domain, AntecedentQuestionOrder);
                if (!NullElementSetTest(Ante, NullElementSet) &&
                    ElementOrderSetTest(Ante, ElementOrderSet)) {
                    HasAntecedent = GetEleOrderSize(Ante) >= 2;
                }
            }
            catch (...) { HasAntecedent = false; }
            if (HasAntecedent) {
                State = (State & ~0x7u) | QN_Untractable;
            }
        }
        GetUIntElement(GetEleOrder(Range, MapActiveState)) = State;


        return true;
    }

    Map SolutionFactorySecoundNodeStateConstruct(&QuestionNodeSet, &QuestionNodeSet, SolutionFactorySecoundNodeStateConstructFunction);

    bool SolutionFactoryConstructLoginOutFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace Solution_Struct;
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace LoginOutInformationDictionaries_Struct;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        Element ContextInformation;

        unsigned int midI;

        unsigned int UIntTest = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LoginInformation));

        GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LoginInformation), LIOID_Number)) * 2;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_LoginElement));

        for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LoginInformation), LIOID_Number)); midI++) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_LoginInformation), LIOID_Order), midI);
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_LoginElement), midI * 2 + 1));

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextInformation);

            GetEleOrder(ParaPair, 0) |= ContextInformation;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ContextDictionaries);
            SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ContextDictionaries);
            ReadSolutionLanguageContextDictionariesFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_LoginElement), midI * 2));

            ZeroElementFunction(EmptyElement, ContextInformation);
        }

        GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LogoutInformation), LIOID_Number)) * 2;
        UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_LogoutElement));

        for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_LogoutInformation), LIOID_Number)); midI++) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_SolutionInformation), SL_LogoutInformation), LIOID_Order), midI);
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_LogoutElement), midI * 2 + 1));

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextInformation);

            GetEleOrder(ParaPair, 0) |= ContextInformation;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ContextDictionaries);
            SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ContextDictionaries);
            ReadSolutionLanguageContextDictionariesFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_LogoutElement), midI * 2));

            ZeroElementFunction(EmptyElement, ContextInformation);
        }

        return true;
    }

    Map SolutionFactoryConstructLoginOut(&NullElementSet, &SolutionFactory, SolutionFactoryConstructLoginOutFunction);

    bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionFactory_Struct;
        using namespace SolutionLanguageExplainManager_Struct;

        ZeroElementFunction(EmptyElement, GetEleOrder(Range, SF_SolutionInformation));

        ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SF_ParameterDictionaries));

        ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SF_ContextDictionaries));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SF_InformationCreaterSuperIndex));

        ReleaseAddressOrderFunction(EmptyElement, GetEleOrder(Range, SF_AddressOrder));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolutionFactory(&NullElementSet, &SolutionFactory, ReleaseSolutionFactoryFunction);
}