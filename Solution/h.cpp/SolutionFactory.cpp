#include"SolutionFactory.h"

#include"All_Solution.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Math/h.cpp/All_Math.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"

#include<cstdlib>

namespace Q_A {

    static bool SF_DiagOn()
    {
        static int On = -1;
        if (On < 0) {
            char* E = nullptr; size_t L = 0;
            _dupenv_s(&E, &L, "QA_DIAG");
            On = (E != nullptr && E[0] != '0') ? 1 : 0;
            free(E);
        }
        return On != 0;
    }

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

        if (SF_DiagOn()) {
            Element& SrcD = GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_MapParameter);
            unsigned int SO = GetEleOrderSize(GetEleOrder(SrcD, SLPD_Order));
            unsigned int SE = GetUIntElement(GetEleOrder(GetEleOrder(SrcD, SLPD_Parameter), SLPD_End));
            fprintf(stderr, "[CPD] src pages=%u end=%u", SO, SE);
            if (SO > 0) {
                Element& P0 = GetEleOrder(GetEleOrder(SrcD, SLPD_Order), 0);
                fprintf(stderr, " page0 sz=%u n=%u", P0.Size, GetEleOrderSize(P0));
                if (GetEleOrderSize(P0) > 0) {
                    Element& R0 = GetEleOrder(P0, 0);
                    unsigned int NameSz = 0, TypeSz = 0, CtxSz = 0;
                    if (R0.KeySpace != nullptr && GetEleOrderSize(R0) >= 7) {
                        NameSz = GetEleOrder(R0, SLPD_ParameterName).Size;
                        TypeSz = GetEleOrder(R0, SLPD_BIType).Size;
                        CtxSz = GetEleOrder(R0, SLPD_ContextInformation).Size;
                    }
                    fprintf(stderr, " row0 sz=%u n=%u namesz=%u typesz=%u ctxsz=%u",
                        R0.Size, GetEleOrderSize(R0), NameSz, TypeSz, CtxSz);
                }
            }
            fprintf(stderr, "%c", 10);
        }
        CopySolutionLanguageParameterDictionariesFunction(GetEleOrder(GetEleOrder(
            Range, SF_SolutionInformation), SL_MapParameter), GetEleOrder(
                Range, SF_ParameterDictionaries));
        if (SF_DiagOn()) {
            Element& DstD = GetEleOrder(Range, SF_ParameterDictionaries);
            unsigned int DO = GetEleOrderSize(GetEleOrder(DstD, SLPD_Order));
            fprintf(stderr, "[CPD2] dst pages=%u", DO);
            if (DO > 0) {
                Element& P0 = GetEleOrder(GetEleOrder(DstD, SLPD_Order), 0);
                fprintf(stderr, " page0 sz=%u n=%u", P0.Size, GetEleOrderSize(P0));
                if (GetEleOrderSize(P0) > 0) {
                    Element& R0 = GetEleOrder(P0, 0);
                    fprintf(stderr, " row0 sz=%u n=%u namesz=%u", R0.Size, GetEleOrderSize(R0),
                        (R0.KeySpace != nullptr && GetEleOrderSize(R0) >= 7)
                            ? GetEleOrder(R0, SLPD_ParameterName).Size : 0u);
                }
            }
            fprintf(stderr, "%c", 10);
        }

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

    // 递归复制一棵参数树，让接收方**自己持有**缓冲区。
    //
    // 不能用 `|=`：它只搬描述符，接收方与源共用同一块缓冲，源一旦被
    // `ZeroElementFunction` 清理，接收方内容就跟着变空。
    // 也不能用 `DeepCopyElementFunction`：它在异构节点树上会 AV。
    //
    // 三类节点必须分开处理，判据**不能**只看 `ElementOrderSetTest`，
    // 也不能只看 `GetEleOrderSize`：
    //   · 叶子对偶是**特殊节点**：`Size == 0` 且 `KeySpace != nullptr`，
    //     内容是 KeySpace 指向的两个槽。它自己的 Size 恒为 0，所以
    //     `GetEleOrderSize` 也返回 0 —— 只按子项数判断会把每个叶子当成
    //     "空"丢掉（实测 [CT1] N=2 dstN=2 但子项全空）。
    //   · 裸缓冲元素（UInt/SuperIndex/流）：`Size > 0` 且 `Size` 不是
    //     `sizeof(Element)` 的整数倍（或没有子项），逐字节拷。
    //   · 序：`Size > 0` 且 `Size % sizeof(Element) == 0` 且有子项。
    //
    // 判据顺序：先认叶子对偶（两个条件同时成立），再认序，最后裸缓冲。
    // 叶子对偶的**定义**：`Size == 0` 且 `KeySpace != nullptr`。
    //
    // 它的两个槽数量是构造不变式（`NewOrderedPairFunction` 恒建 2 槽），
    // **绝不能**用 `GetEleOrderSize` 去数：`GetEleOrderSize` 就是
    // `Size / sizeof(Element)`，而叶子的 `Size` 恒为 0，无论如何都返回 0。
    // 旧实现先判 `Size == 0` 再拿 `GetEleOrderSize(Src) < 2` 早退，等于
    // 把**每一个**合法叶子都当成空丢掉——这正是参数名在拷贝后全为空、
    // 整条链路（工厂→写回→PD）看到的叶子都是空壳的根因。
    static constexpr unsigned int LeafPairSlots = 2;

    static bool IsLeafPairElement(Element& Ele)
    {
        return Ele.Size == 0 && Ele.KeySpace != nullptr;
    }

    // 单个裸缓冲元素的深拷（接收方自己持有缓冲）。
    //
    // `CopyElementFunction` 只复制 {Size, KeySpace} 描述符，两个位置共用
    // 同一块缓冲；任一侧被 ZeroElementFunction 清理，另一侧内容立刻变空。
    // 凡是"把内容交给活得更久的对象"都必须走这里。
    // ★ 禁止按 `Src.Size % sizeof(Element) == 0` 早退：15/31/47 字符的参数名或
    // 语境加工名（如 `"OperandResult#0\0"` 恰好 16B）正是 `sizeof(Element)` 的
    // 整数倍，早退会把它们的语境键/参数名静默丢成空元素，导致输出叶 `l0(0B)` 未绑定。
    static void CopyOwned(Element& Src, Element& Dst)
    {
        ZeroElementFunction(EmptyElement, Dst);
        if (Src.KeySpace == nullptr || Src.Size == 0) return;
        Dst.KeySpace = new char[Src.Size];
        Dst.Size = Src.Size;
        memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
    }

    static void CopyTreeOwning(Element& Src, Element& Dst)
    {
        ZeroElementFunction(EmptyElement, Dst);
        if (Src.KeySpace == nullptr) return;

        // ① 叶子对偶：Size == 0 且 KeySpace != nullptr（两个条件同时成立）。
        if (IsLeafPairElement(Src)) {
            Element U;
            NewUIntElementFunction(EmptyElement, U);
            GetUIntElement(U) = LeafPairSlots;
            UIntNewElementOrderFunction(U, Dst);
            ReleaseElementFunction(EmptyElement, U);
            // ★ 槽建好之后必须把 `Size` 重新压回 0。
            //
            // `UIntNewElementOrderFunction` 会设 `Size = 2 * sizeof(Element)`，
            // 于是拷出来的是 `{Size=32, KeySpace=两槽}` —— 一个**普通序**，
            // 不再是叶子对偶。下游所有按 `Size == 0` 认叶子的地方于是全部
            // 判错（实测：拷贝后 IsLeafPair=0）。叶子的 `Size` 恒为 0 是
            // 定义的一部分，不是可选项。
            Dst.Size = 0;
            // 叶子对偶的两槽 `{绑定/语境SI, 参数名/项键}` 恒为裸字节缓冲（或空槽），
            // 必须走 CopyOwned 逐字节深拷，避免 16B/32B 字符串名落入下方序分支被解引用。
            for (unsigned int I = 0; I < LeafPairSlots; I++) {
                CopyOwned(((Element*)Src.KeySpace)[I], ((Element*)Dst.KeySpace)[I]);
            }
            return;
        }

        // ② 序：Size 是 sizeof(Element) 的整数倍且确实有子项。
        if (Src.Size % sizeof(Element) == 0 && GetEleOrderSize(Src) > 0) {
            unsigned int N = GetEleOrderSize(Src);
            Element U;
            NewUIntElementFunction(EmptyElement, U);
            GetUIntElement(U) = N;
            UIntNewElementOrderFunction(U, Dst);
            ReleaseElementFunction(EmptyElement, U);
            for (unsigned int I = 0; I < N; I++) {
                CopyTreeOwning(GetEleOrder(Src, I), GetEleOrder(Dst, I));
            }
            return;
        }

        // ③ 裸缓冲元素：逐字节拷。
        Dst.KeySpace = new char[Src.Size];
        Dst.Size = Src.Size;
        memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
    }

    // 取参数行的**叶子键**，按键族分流。
    // 键族判据：SLPD_ContextInformation 非空 == 部署期会把该行种成语境项
    // （Common 字面量或 Login 态），此时行内 SLPD_BaseInformation 已被
    // FstreamConstructSolutionParameterInformation 覆写成**槽号**——那正是
    // InitSandboxCommonVars / SeedSandboxLoginVars 播种时用的项键。
    // 其余行（.pi 里直接写 SuperIndex n 的固定语境键）BaseInformation 保持
    // 规范值，部署期走 FillInspireContextDictionaries 的同一条路。
    //
    // 不能用 SLPD_Information：沙盒 CompileSolutionSLM 路径从不写该槽（恒空）。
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
                GetEleOrderSize(Row) <= SLPD_ContextInformation) return false;
            Element& BaseE = GetEleOrder(Row, SLPD_BaseInformation);
            if (BaseE.KeySpace == nullptr || BaseE.Size == 0) return false;
            CopyElementFunction(BaseE, Out);
            return Out.KeySpace != nullptr;
        }
        catch (...) { return false; }
    }

    // 取参数行的**参数名**流（SLPD_ParameterName）。
    //
    // 语法事实：`.pi` 解析器把每个参数名以**字节流**形式存进该槽
    // （`StringToStreamFunction` 复制 `std::string::c_str()`，Size = 长度 + 1），
    // 与 `SelectSolutionLanguageParameterDictionaries` 比较时用的是同一个
    // 字节流语义。**不能**把该缓冲当成 `std::string` 去读——那是未定义行为。
    static bool ReadParamName(Element& ParamDict,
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
                GetEleOrderSize(Row) <= SLPD_ParameterName) return false;
            Element& NameE = GetEleOrder(Row, SLPD_ParameterName);
            if (NameE.KeySpace == nullptr || NameE.Size == 0) return false;
            CopyOwned(NameE, Out);
            return Out.KeySpace != nullptr;
        }
        catch (...) { return false; }
    }

    // 取参数行的**语境键**（SLPD_ContextInformation）。该槽是部署期播种
    // 实际使用的键族指纹：非空即"这一行会被种进语境"，空即"预先存在的
    // 固定语境键"。工厂用它在"槽号"与"规范值"之间选择叶对偶的第二半。
    static bool ReadParamContextKey(Element& ParamDict,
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
                GetEleOrderSize(Row) <= SLPD_ContextInformation) return false;
            Element& CtxE = GetEleOrder(Row, SLPD_ContextInformation);
            if (CtxE.KeySpace == nullptr || CtxE.Size == 0) return false;
            CopyElementFunction(CtxE, Out);
            return Out.KeySpace != nullptr;
        }
        catch (...) { return false; }
    }


    bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range)
    {
        using namespace SolutionLanguageParameterDictionaries_Struct;
        using namespace DomainInformationTypeName;
        using namespace RSFCRIF_Parameter;

        // 三路分支的判据必须是 KeySpace/子项数，**不能**是 Size：
        // 叶子对偶自身的 Size 恒为 0（{Size=0, KeySpace=双槽}），与"完全没有
        // 参数树"的 {Size=0, KeySpace=nullptr} 在 Size 上无从区分。旧实现
        // 只用 Size==0 分流，于是每个合法参数叶都掉进"无参数树"分支，产出
        // {空, EmptyElement}，下游 UIntSub 等裸取元素的原语拿到空域即 AV。
        //
        // 但"子项数 >= 2"也不等于叶子：`( Got Value )` 这种两个参数的树
        // 同样是 2 个子项。真正的叶子判据是**第一子项为 EmptyElement**——
        // `.lan` 解析器 `FstreamConstructSolutionRecursionInformationFunction`
        // 一律以空元素起头，`( EmptyElement )` 于是产出 {空, 参数名}。
        Element& NodeParameter = GetEleOrder(Domain, Domain_NodeParameter);
        unsigned int NodeParameterN = GetEleOrderSize(NodeParameter);
        if (SF_DiagOn()) {
            static unsigned int s_En = 0;
            if (s_En < 60) {
                s_En++;
                fprintf(stderr, "[DTEn] sz=%u ks=%d N=%u%c",
                    (unsigned)NodeParameter.Size,
                    NodeParameter.KeySpace != nullptr ? 1 : 0,
                    NodeParameterN, 10);
                fflush(stderr);
            }
        }
        if (SF_DiagOn()) {
            static unsigned int sBt = 0;
            if (sBt < 60) {
                sBt++;
                unsigned int Slots = 0;
                if (NodeParameter.KeySpace != nullptr) {
                    Slots = (NodeParameter.Size == 0) ? 2 : NodeParameterN;
                }
                const char* kind = (NodeParameter.KeySpace == nullptr) ? "null"
                    : (NodeParameter.Size == 0 ? "leafish" : "order");
                fprintf(stderr, "[BT] sz=%u ks=%d N=%u slots=%u kind=%s", NodeParameter.Size,
                    NodeParameter.KeySpace != nullptr ? 1 : 0, NodeParameterN, Slots, kind);
                if (Slots >= 2) {
                    Element& S0 = ((Element*)NodeParameter.KeySpace)[0];
                    Element& S1 = ((Element*)NodeParameter.KeySpace)[1];
                    fprintf(stderr, " s0sz=%u s0ks=%d s1sz=%u s1ks=%d",
                        S0.Size, S0.KeySpace != nullptr ? 1 : 0,
                        S1.Size, S1.KeySpace != nullptr ? 1 : 0);
                }
                fprintf(stderr, "%c", 10);
            }
        }
        // 叶子对偶的判据：`Size == 0 && KeySpace != nullptr`，内容是**恒定的
        // 两个槽** `{空元素, 参数名}`。
        //
        // ⚠ **绝不能**把 `NodeParameterN == 2` 写进判据。`NodeParameterN` 来自
        // `GetEleOrderSize`（= `Size / sizeof(Element)`），而叶子的 `Size` 恒为 0，
        // 于是叶子对偶的 `NodeParameterN` 永远是 0。旧实现的 `N == 2` 守卫让它
        // **一次都不可能命中**（独立探针实测 IsLeafPair=0），于是每个参数叶都
        // 掉进"普通参数序"分支被递归成空壳。`.lan` 解析器
        // `FstreamConstructSolutionRecursionInformationFunction` 也确实是
        // `NewOrderedPairFunction` 之后立刻 `Size = 0`，第 1 槽装名字流。
        //
        // 但也不能只判"首项为空"：多参数树 `( a b c )` 的首项同样是空占位，
        // 那样会把序误判成叶子、只取第 1 项而丢掉其余。
        // 真正的区分点是**第 1 槽是否承载名字**：叶子的第 0 槽恒空、第 1 槽非空。
        bool IsLeafPair = false;
        if (IsLeafPairElement(NodeParameter)) {
            Element& Slot0 = ((Element*)NodeParameter.KeySpace)[0];
            Element& Slot1 = ((Element*)NodeParameter.KeySpace)[1];
            IsLeafPair = NullElementSetTest(Slot0, NullElementSet) &&
                !NullElementSetTest(Slot1, NullElementSet);
        }
        if (NodeParameter.KeySpace == nullptr ||
            NullElementSetTest(NodeParameter, NullElementSet)) {
            // 真·无参数树（空 DomainTree/RangeTree——合法脚本构造）。
            // 产空叶子直接返回，避免对空 KeySpace 读槽 1 越界。
            //
            // ⚠ 这里**不能**用 `NewOrderedPairFunction` + `Range.Size = 0`：
            // 那会立刻留下一个 `{Size=0, KeySpace=新建的 32 字节, 子项=2}`
            // 的序，紧接着被清零成 `{Size=0, KeySpace=非空, 子项=0}` —— 一个
            // 非法描述符。上层看到"KeySpace 非空"就以为有内容，实际一项都没有
            // （实测 [PO] rgN=0 rgsz=0 rgks=1）。真空叶子的正确形态是
            // `{Size=0, KeySpace=nullptr}`。
            if (SF_DiagOn()) {
                fprintf(stderr, "[DTNul] sz=%u ks=%d take-null-return%c",
                    (unsigned)NodeParameter.Size,
                    NodeParameter.KeySpace != nullptr ? 1 : 0, 10);
                fflush(stderr);
            }
            ZeroElementFunction(EmptyElement, Range);
            return true;
        }
        // 非叶子的 `NodeParameter` 必定是一个序，它的子项数才是 `NodeParameterN`；
        // 叶子对偶的 `NodeParameterN` 恒为 0，**不能**参与这里的判断。
        if (SF_DiagOn()) {
            static unsigned int s_Sp = 0;
            if (s_Sp < 500) {
                s_Sp++;
                fprintf(stderr, "[DTSp] leaf=%d nprmN=%u nprmsz=%u%c",
                    (int)IsLeafPair, NodeParameterN,
                    (unsigned)NodeParameter.Size, 10);
                fflush(stderr);
            }
        }
        if (!IsLeafPair && NodeParameterN < 1) {
            // 只有**0 项**才是"上游写坏的残留"，必须产出
            // `{Size=0, KeySpace=nullptr}`，不能留半个序。
            //
            // ★ 1 项序是**合法形态**，不能一起清掉：`.lan` 的
            // **平铺写法**（不带参数括号）每行一个记号，单参数节点
            // 必然解析成单项序。实测 `BootstrapInspireInitialize.lan`
            // 里的 `UIntSuccessor / One / One / TraUntractable`
            // 就是这种写法，它的参数树是 `nprmN=1 nprmsz=16`，
            // 被旧守卫 `N < 2` 判成残留后整棵树被清空 ——
            // 于是运行时 `DomainTree` 是 0 项，取参数即抛
            // `[PDMX] cst=14`，节点 `ok=0`，后继永远 `rdy0`，
            // 整条初始化链死在这里（`[DTG] inn=1 outn=0 outsz=0 odks=0`）。
            ZeroElementFunction(EmptyElement, Range);
            return true;
        }
        if (IsLeafPair) {
            // 叶子对偶 {空, 参数名}：落到单参数分支按名解析。
            // 这里**不能**因为 Size==0 走空元素分支。
            //
            // ★ 先把 Range 实化成叶子对偶（两个空槽），再往槽里写。
            //
            // 递归的 Range 进入时是 `{Size=0, KeySpace=nullptr}`，此时
            // `GetEleOrder(Range, 0)` 就是对空指针解引用。旧实现直接写
            // `GetEleOrder(Range, 0) |= ...`，靠"恰好上层已经建好槽"侥幸
            // 不崩；一旦上层改成本函数自己清零（现在正是如此），这条路径
            // 立刻变成未定义行为。实化之后 Size 必须压回 0，叶子才是叶子。
            {
                Element UIntPair;
                NewUIntElementFunction(EmptyElement, UIntPair);
                GetUIntElement(UIntPair) = LeafPairSlots;
                UIntNewElementOrderFunction(UIntPair, Range);
                ReleaseElementFunction(EmptyElement, UIntPair);
                Range.Size = 0;
            }
            // ★ `Domain_ParaPair` 是**整次递归共用**的临时槽，每一层都必须
            // 先确认它已实化、再清空、再写。
            //
            // `|=` 只替换描述符、不释放旧内容；更关键的是这里读的是同一个
            // `ParaPair`，上一层留下的描述符会一直挂着，下一层的 `EmptyElementName`
            // 比较会拿上一次的残留槽去做，行为随递归顺序漂移。实测这条路径
            // 曾直接 AV 在 +0x126。
            Element& ParaPair = GetEleOrder(Domain, Domain_ParaPair);
            if (ParaPair.KeySpace == nullptr ||
                GetEleOrderSize(ParaPair) < 2) {
                // 未实化（或只有残骸）：临时槽本身也不能假设已被建好，
                // 否则 `GetEleOrder(ParaPair, 0)` 就是对空指针解引用。
                Element UIntPair;
                NewUIntElementFunction(EmptyElement, UIntPair);
                GetUIntElement(UIntPair) = LeafPairSlots;
                UIntNewElementOrderFunction(UIntPair, ParaPair);
                ReleaseElementFunction(EmptyElement, UIntPair);
            }
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            {
                Element& NodeName = GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                if (NodeName.KeySpace != nullptr) {
                    GetEleOrder(ParaPair, 0) |= NodeName;
                }
            }
            GetEleOrder(ParaPair, 1) |= EmptyElementName;
            ElementEqualFunction(ParaPair, GetEleOrder(Domain, Domain_Bool));

            if (GetBoolElement(GetEleOrder(Domain, Domain_Bool)) == true) {
                ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
            }
            else {
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                {
                    Element& NodeName = GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                    if (NodeName.KeySpace != nullptr) {
                        GetEleOrder(ParaPair, 0) |= NodeName;
                    }
                }
                // ★ 参数字典的行号必须**按名字查**，不能沿用 `.lan` 的文件顺序号。
                //
                // 参数字典在每次 `Login...(ParameterDictionaries)` 末尾都会
                // `Sort...ParameterDictionaries` 重排成**名字字母序**，而
                // `SelectSolutionLanguageParameterDictionaries` 是按字母序做
                // 二分查找的。`.lan` 解出来的 `Domain_UInt` 是**该方案 .pi 的
                // 文件顺序号**，两者不是一个坐标系。
                //
                // 实测（`DbgInspireLoop.pi`）：文件顺序 `Engine=0`，而字典里
                // `row=0` 是 `ACM`、`Engine` 在 `row=4`。绑定于是拿着 0/1 去读
                // ACM/BCR 两行，`Engine` 与 `DbgRoutes` 双双绑成空元素，
                // 下游 `[CATCH] bad-domain engks=nullptr`、`[RTD] routes n=0`。
                {
                    Element& PD0 = GetEleOrder(Domain, Domain_ParameterDictionaries);
                    Element SelRow;
                    NewUIntElementFunction(EmptyElement, SelRow);
                    GetUIntElement(SelRow) = UINT_MAX;
                    GetEleOrder(ParaPair, 1) |= PD0;
                    SelectSolutionLanguageParameterDictionariesFunction(ParaPair, SelRow);
                    unsigned int HitRow = GetUIntElement(SelRow);
                    if (HitRow != UINT_MAX) {
                        GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = HitRow;
                    }
                    ReleaseElementFunction(EmptyElement, SelRow);
                    ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                }
                GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                // ★ 命中的**语境行号**必须另存，绝不能写回 `Domain_UInt`。
                //
                // `Domain_UInt` 在这里是**参数字典的行号**（第 648 行的
                // `ParamIndex`、以及上游递归写入的当前项序号）。旧实现把它
                // 直接当 `Select` 的输出槽，于是参数行号被语境行号覆盖，
                // 紧接着按"参数行号"去读参数字典时读的是另一行 ——
                // `( Engine DbgRoutes )` 两个参数于是都取不到自己的语境键，
                // 绑成空元素传出（实测 [CATCH] bad-domain engks=nullptr）。
                Element CtxRowSel;
                NewUIntElementFunction(EmptyElement, CtxRowSel);
                GetUIntElement(CtxRowSel) = UINT_MAX;
                // ★ 查语境字典的键必须是该参数行的 `SLPD_ContextInformation`，
                // 不能是参数名本身。
                //
                // `.pi` 里写 `Unlimited` 的参数在部署期会被 `[CTXALLOC]` 改名
                // （实测 `param=Engine -> ctx=Engine#0`），参数行与语境字典
                // 记的都是**加工名**。拿原始参数名 `Engine` 去二分查找，
                // `hit` 恒为 `UINT_MAX`（实测 `[CD] hit=4294967295 key="Engine"`），
                // 于是整条参数被当"不是参数引用"判成真空叶。
                {
                    unsigned int RowIdx = GetUIntElement(GetEleOrder(Domain, Domain_UInt));
                    Element CtxKeyProbe;
                    ZeroElementFunction(EmptyElement, CtxKeyProbe);
                    if (ReadParamContextKey(GetEleOrder(Domain, Domain_ParameterDictionaries),
                        RowIdx, CtxKeyProbe) &&
                        CtxKeyProbe.KeySpace != nullptr && CtxKeyProbe.Size != 0) {
                        ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                        GetEleOrder(ParaPair, 0) |= CtxKeyProbe;
                    }
                    ZeroElementFunction(EmptyElement, CtxKeyProbe);
                }
                SelectSolutionLanguageContextDictionariesFunction(ParaPair, CtxRowSel);


                // 名不经两个字典（语境表、参数表）== 这不是参数引用。典型
                // 就是脚本里"无参数"的节点：它的参数树是 `( EmptyElement )`，
                // 工厂把默认节点名当作参数名送进来。整棵树不该因此抛异常
                // —— 那会让整份方案部署失败、整条链一条节点都不进图。
                // 正确形态是**真空叶子**（{Size=0, KeySpace=nullptr}），
                // 与"无参数树"分支产出的形状一致。
                if (GetUIntElement(CtxRowSel) == UINT_MAX) {
                    ReleaseElementFunction(EmptyElement, CtxRowSel);
                    ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ParaPair));
                    // 同上：真空叶子必须是 `{Size=0, KeySpace=nullptr}`。
                    // `NewOrderedPairFunction` + `Size = 0` 会留下一个
                    // "Size=0 / KeySpace 非空 / 2 个空槽" 的残骸，上层看到
                    // KeySpace 非空就当有内容，实际一项都没有。
                    ZeroElementFunction(EmptyElement, Range);
                    return true;
                }

                // ★ 第一半（语境超索引）必须**按该参数的语境键去查**，
                // 不能用参数行号去索引语境字典。
                //
                // `SLPD_*` 与 `SLCD_*` 是两个**独立的地址空间**：
                // `ReadSolutionLanguageContextDictionariesFunction` 的
                // `Domain[0]` 是**语境字典里的行号**，而 `Domain_UInt` 是
                // **参数字典里的行号**。旧实现把后者直接当者用，于是拿
                // 参数行号去读语境行 —— 读出来是别的语境的槽，尺寸 2 字节
                // （实测 [CE] src sz=2），根本不是超索引。
                //
                // 正确做法：取该参数行的 `SLPD_ContextInformation`（部署期
                // 会话把它写成语境名/键），在语境字典里按它做二分查找，
                // 命中行号再读 `SLCD_SuperIndex`。
                {
                    Element& LeafHalf = GetEleOrder(Domain, Domain_ZeroElement);
                    Element CtxKey;
                    ZeroElementFunction(EmptyElement, CtxKey);
                        // 目标参数名（路由表）：[CK]/[CD] 两处探针共用该判据。原先各自用
                        // 静态配额（前 20 / 前 12），启动阶段就被别的参数用光，
                        // DbgRoutes 一条都打不出来。
                        bool WantCk = false;
                    bool HaveKey = false;
                    unsigned int ParamIndexUsed = UINT_MAX;
                    {
                        unsigned int ParamIndex = GetUIntElement(GetEleOrder(Domain, Domain_UInt));
                        ParamIndexUsed = ParamIndex;
                        Element& ParamDict = GetEleOrder(Domain, Domain_ParameterDictionaries);
                        Element Probe;
                        ZeroElementFunction(EmptyElement, Probe);
                        if (ReadParamContextKey(ParamDict, ParamIndex, Probe) &&
                            Probe.KeySpace != nullptr && Probe.Size != 0) {
                            CopyOwned(Probe, CtxKey);
                            HaveKey = true;
                        }
                        ZeroElementFunction(EmptyElement, Probe);
                        // 语境键为空时退回参数名本身：`.pi` 里写 Unlimited
                        // 的行在部署期已被写回加工名，固定语境键的行则是
                        // 直接写 SuperIndex n 的那种。
                        if (!HaveKey) {
                            Element NameProbe;
                            ZeroElementFunction(EmptyElement, NameProbe);
                            if (ReadParamName(ParamDict, ParamIndex, NameProbe)) {
                                CopyOwned(NameProbe, CtxKey);
                                HaveKey = (CtxKey.KeySpace != nullptr && CtxKey.Size != 0);
                            }
                            ZeroElementFunction(EmptyElement, NameProbe);
                        }
                    WantCk = (HaveKey && CtxKey.KeySpace != nullptr &&
                        CtxKey.Size > 1 && (memcmp(CtxKey.KeySpace, "DbgRoutes", 9) == 0 ||
                        memcmp(CtxKey.KeySpace, "Engine", 6) == 0));
                    }
                    if (SF_DiagOn()) {
                        static unsigned int sCk = 0;
                        if (WantCk || sCk < 3) {
                            sCk++;
                            unsigned int PI = ParamIndexUsed;
                            Element& PD2 = GetEleOrder(Domain, Domain_ParameterDictionaries);
                            unsigned int PS2 = 0, EN2 = 0;
                            try {
                                Element& Pd = GetEleOrder(PD2, SolutionLanguageParameterDictionaries_Struct::SLPD_Parameter);
                                PS2 = GetUIntElement(GetEleOrder(Pd, SolutionLanguageParameterDictionaries_Struct::SLPD_PageSize));
                                EN2 = GetUIntElement(GetEleOrder(Pd, SolutionLanguageParameterDictionaries_Struct::SLPD_End));
                            } catch (...) {}
                            if (sCk <= 3) {
                                Element& Pd = GetEleOrder(PD2, SolutionLanguageParameterDictionaries_Struct::SLPD_Parameter);
                                Element& Pg = GetEleOrder(GetEleOrder(PD2, SolutionLanguageParameterDictionaries_Struct::SLPD_Order), PI / (PS2 ? PS2 : 1));
                                Element& Rw = GetEleOrder(Pg, (PI % (PS2 ? PS2 : 1)) * 7);
                                fprintf(stderr, "[ROW] idx=%u rowsz=%u n=%u:", PI, Rw.Size, GetEleOrderSize(Rw));
                                for (unsigned int si = 0; si < GetEleOrderSize(Rw) && si < 7; si++) {
                                    Element& C = GetEleOrder(Rw, si);
                                    fprintf(stderr, " [%u sz=%u ks=%d %.*s]", si, C.Size,
                                        C.KeySpace != nullptr ? 1 : 0,
                                        (int)(C.Size < 12 && C.Size > 0 && C.KeySpace ? C.Size : 0),
                                        (C.KeySpace && C.Size < 12 && C.Size > 0) ? C.KeySpace : "");
                                }
                                fprintf(stderr, "%c", 10);
                            }
                            fprintf(stderr, "[CK] param=%u idx=%u pdPS=%u pdEnd=%u have=%d key=\"%.*s\"%c",
                                ParamIndexUsed, PI, PS2, EN2, HaveKey ? 1 : 0,
                                (int)(CtxKey.Size < 24 ? CtxKey.Size : 24),
                                CtxKey.KeySpace != nullptr ? CtxKey.KeySpace : "-", 10);
                        }
                    }
                    if (HaveKey) {
                        ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                        // ★ 不能对 `ParaPair[1]` 调 `ZeroElementFunction`。
                        //
                        // 它此前已用 `|=` 与 `Domain_ContextDictionaries`
                        // **浅绑定**（只搬描述符、不搬所有权）。清空它
                        // `delete` 的不是临时槽，而是语境字典本身的缓冲。
                        // 重新 `|=` 一次即覆盖描述符，无需先清。
                        GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                        GetEleOrder(ParaPair, 0) |= CtxKey;
                        // 命中行号必须另存：`Domain_UInt` 仍是**参数行号**，
                        // 后面的 `SLPD_ContextInformation` / 参数名读取都要用它。
                        Element CtxRow;
                        NewUIntElementFunction(EmptyElement, CtxRow);
                        SelectSolutionLanguageContextDictionariesFunction(ParaPair, CtxRow);
                        if (SF_DiagOn()) {
                            static unsigned int sCd = 0;
                            bool Want2 = WantCk;
                            if (!Want2 && CtxKey.KeySpace != nullptr) {
                                if (memcmp(CtxKey.KeySpace, "Engine", 6) == 0) Want2 = true;
                            }
                            if (Want2 || sCd < 3) {
                                sCd++;
                                Element& CD = GetEleOrder(Domain, Domain_ContextDictionaries);
                                unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(CD, SolutionLanguageContextDictionaries_Struct::SLCD_Parameter), SolutionLanguageContextDictionaries_Struct::SLCD_PageSize));
                                unsigned int En = GetUIntElement(GetEleOrder(GetEleOrder(CD, SolutionLanguageContextDictionaries_Struct::SLCD_Parameter), SolutionLanguageContextDictionaries_Struct::SLCD_End));
                                fprintf(stderr, "[CD] pages=%u ps=%u end=%u hit=%u key=\"%.12s\"",
                                    GetEleOrderSize(GetEleOrder(CD, SolutionLanguageContextDictionaries_Struct::SLCD_Order)),
                                    Pg, En, GetUIntElement(CtxRow), CtxKey.KeySpace ? CtxKey.KeySpace : "-");
                                if (En > 0 && Pg > 0) {
                                    Element& Pag0 = GetEleOrder(GetEleOrder(CD, SolutionLanguageContextDictionaries_Struct::SLCD_Order), 0);
                                    Element& R0 = GetEleOrder(Pag0, 0);
                                    Element& N0 = GetEleOrder(R0, SolutionLanguageContextDictionaries_Struct::SLCD_Information);
                                    fprintf(stderr, " pg0sz=%u n=%u r0sz=%u n0sz=%u n0ks=%d",
                                        Pag0.Size, GetEleOrderSize(Pag0), R0.Size,
                                        N0.Size, N0.KeySpace != nullptr ? 1 : 0);
                                }
                                fprintf(stderr, "%c", 10);
                            }
                        }
                        if (GetUIntElement(CtxRow) != UINT_MAX) {
                            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                            // 同上：`ParaPair[1]` 与语境字典浅绑定，不能清空。
                            GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                            GetEleOrder(ParaPair, 0) |= CtxRow;
                            ReadSolutionLanguageContextDictionariesFunction(
                                ParaPair, LeafHalf);
                        }
                        ReleaseElementFunction(EmptyElement, CtxRow);
                    }
                    ZeroElementFunction(EmptyElement, CtxKey);
                }
                ReleaseElementFunction(EmptyElement, CtxRowSel);

                // ★ 必须深拷。`CopyElementFunction` 只复制描述符
                // {Size, KeySpace}，`Range[0]` 于是与临时槽 `Domain_ZeroElement`
                // **共用同一块缓冲**；紧接着的 ZeroElementFunction 把临时槽
                // 清空，共用缓冲被释放，叶子第一半（语境超索引）当场变空。
                // 写前先清槽：`|=` 会把 Size/KeySpace 直接覆盖成源描述符，
                // 不清的话旧内容既不释放也不再可达。
                ZeroElementFunction(EmptyElement, GetEleOrder(Range, 0));
                if (SF_DiagOn()) {
                    static unsigned int sCe = 0;
                    if (sCe < 20) {
                        sCe++;
                        Element& ZE = GetEleOrder(Domain, Domain_ZeroElement);
                        fprintf(stderr, "[CE] src sz=%u ks=%d ctxAddr=%u bool=%d", ZE.Size,
                            ZE.KeySpace != nullptr ? 1 : 0,
                            GetUIntElement(GetEleOrder(Domain, Domain_UInt)),
                            GetBoolElement(GetEleOrder(Domain, Domain_Bool)) ? 1 : 0);
                        fprintf(stderr, "%c", 10);
                    }
                }
                CopyOwned(GetEleOrder(Domain, Domain_ZeroElement), GetEleOrder(Range, 0));
                if (SF_DiagOn()) {
                    static unsigned int sCe2 = 0;
                    if (sCe2 < 20) {
                        sCe2++;
                        Element& L0 = GetEleOrder(Range, 0);
                        fprintf(stderr, "[CE2] dst sz=%u ks=%d%c", L0.Size,
                            L0.KeySpace != nullptr ? 1 : 0, 10);
                    }
                }

                ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));

                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                {
                    Element& NodeName = GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                    if (NodeName.KeySpace != nullptr) {
                        GetEleOrder(ParaPair, 0) |= NodeName;
                    }
                }
                GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Domain_ParameterDictionaries);
                SelectSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Domain, Domain_UInt));

                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    Element ExcElement;
                    throw ExcElement;
                }

                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, Domain_UInt);
                GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Domain_ParameterDictionaries);
                // 叶子对偶第二半 = 该参数**在语境里的键**。两族并存：
                //   · SLPD_ContextInformation 非空 —— 部署期会把这个参数种进
                //     语境（Common 字面量或 Login 态）。此时 .pi 解析已把
                //     SLPD_BaseInformation 覆写成**槽号**，播种用的项键就是它，
                //     叶子必须读槽号，否则 {ctxSI, 字面量} 会落到另一个变量的
                //     槽上（223 个 .pi 里 40 个存在这种字面量撞槽号的情形，
                //     如 ContextMaintainSelfTest 的 One=1 撞 Code64 的槽 1）。
                //   · ContextInformation 为空 —— .pi 直接写 SuperIndex n 的
                //     固定语境键，BaseInformation 保持规范值，部署期走
                //     FillInspireContextDictionaries 的同一条路。
                {
                    unsigned int ParamIndex = GetUIntElement(GetEleOrder(Domain, Domain_UInt));
                    Element& ParamDict = GetEleOrder(Domain, Domain_ParameterDictionaries);
                    Element& LeafKey = GetEleOrder(Domain, Domain_ZeroElement);
                    Element CtxKeyProbe;
                    ReadParamContextKey(ParamDict, ParamIndex, CtxKeyProbe);
                    ZeroElementFunction(EmptyElement, CtxKeyProbe);
                    (void)ReadParamBaseInformation(ParamDict, ParamIndex, LeafKey);
                }

                // 第二半同理必须深拷（语境键）。只拷描述符的话，
                // 上面那句 ZeroElementFunction 一跑，叶子第二半也变空。
                ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
                CopyOwned(GetEleOrder(Domain, Domain_ZeroElement), GetEleOrder(Range, 1));

                ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));

                if (SF_DiagOn()) {
                    static unsigned int sLf = 0;
                    if (sLf < 40) {
                        sLf++;
                        Element& L0 = GetEleOrder(Range, 0);
                        Element& L1 = GetEleOrder(Range, 1);
                        unsigned int B0 = (L0.KeySpace != nullptr && L0.Size >= 4)
                            ? *(unsigned int*)L0.KeySpace : 0xDEADu;
                        fprintf(stderr, "[LF] rs=%u l0sz=%u l0=%u l1sz=%u l1ks=%d l1=%.*s%c",
                            Range.Size, L0.Size, B0, L1.Size,
                            L1.KeySpace != nullptr ? 1 : 0,
                            (int)(L1.Size < 16 ? L1.Size : 16),
                            L1.KeySpace != nullptr ? L1.KeySpace : "-", 10);
                    }
                }
            }
            return true;
        }

        // 普通参数序：逐项递归，产同长子序。
        GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = GetEleOrderSize(GetEleOrder(Domain, Domain_NodeParameter));
        // 指纹：进入"普通参数序"分支时的计数值与建序后的实际大小。
        // `[DTG] inn=1 outn=0 outsz=0 odks=0` 说明有 1 个输入项但产出为空，
        // 而这条分支本应建出同长子序——先确认 NewOrder 用的计数值对不对。
        if (SF_DiagOn()) {
            static unsigned int s_Or = 0;
            if (s_Or < 400) {
                s_Or++;
                fprintf(stderr, "[DTOr] cnt=%u pre=%u nprm=%u%c",
                    GetUIntElement(GetEleOrder(Domain, Domain_UInt)),
                    (unsigned)Range.Size,
                    (unsigned)GetEleOrder(Domain, Domain_NodeParameter).Size, 10);
                fflush(stderr);
            }
        }
        UIntNewElementOrderFunction(GetEleOrder(Domain, Domain_UInt), Range);
        if (SF_DiagOn()) {
            static unsigned int s_Or2 = 0;
            if (s_Or2 < 400) {
                s_Or2++;
                fprintf(stderr, "[DTOr] post sz=%u n=%u%c",
                    (unsigned)Range.Size, (unsigned)GetEleOrderSize(Range), 10);
                fflush(stderr);
            }
        }

        Element NodeParameterCopy;
        CopyTreeOwning(GetEleOrder(Domain, Domain_NodeParameter), NodeParameterCopy);

        for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {
            // 必须先清空再赋值。
            //
            // `|=` 只在**子槽为空**时才赋值：`Domain_NodeParameter` 在上一次
            // 循环/上一层递归结束时可能残留着一个非空描述符（尤其 Size==0 的
            // 叶子对偶），此时 `|= 子项` 静默不生效，递归拿到的是空元素，
            // 整个序分支逐项产出空 —— 实测 [RC] npN=0 npks=0、
            // [SD] src(N=2 a1sz=7 a1k=1) dst(N=0)。
            ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_NodeParameter));
            GetEleOrder(Domain, Domain_NodeParameter) |= GetEleOrder(NodeParameterCopy, midI);
            // 递归的每一层都要拿到**当前项的序号**。上面第 855 行把这个槽写成
            // 了"参数个数"，递归里读出 `SLPD_ContextInformation` 时用的就是它：
            // 个数恒等于 N，除以页大小后落在最后一页的同一行，`(Engine DbgRoutes)`
            // 于是两项都取到同一个（通常不存在的）语境行、绑成空。
            // 实测 [BT] names=Engine,DbgRoutes 名称全对，但 [CK]/[CD] 里一个
            // Engine 都没有，[CATCH] 收到 engks=nullptr。
            GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = midI;
            RecursionSolutionFactoryConstructRealityInformationFunction(Domain, GetEleOrder(Range, midI));
            // 递归只产出叶子对偶的第一半（语境超索引），第二半（检索
            // 信息）必须在这里补上，否则叶子是 {超索引, 空}，PD 侧取值
            // 必然拿空。
            {
                Element& Lf = GetEleOrder(Range, midI);
                Element& NPm = GetEleOrder(Domain, Domain_NodeParameter);
                // 判据就是叶子对偶的定义本身（Size==0 && KeySpace!=nullptr）。
                // **不能**再加 `GetEleOrderSize(...) >= 2`：那对叶子恒为 0，
                // 等于把这里也写成永远不成立，第二半永远补不上（叶子成了
                // {超索引, 空}，PD 侧取值必空）。两个槽的数量是构造不变式。
                if (IsLeafPairElement(Lf) && IsLeafPairElement(NPm)) {
                    // 必须真正拷一份：`CopyElementFunction` 是浅拷贝，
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

        ZeroElementFunction(EmptyElement, NodeParameterCopy);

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

        // `|=` 只做浅绑定：ParaOrder 与 AimNode 共用同一块 DomainTree 缓冲，
        // 而递归里对 `Domain_ZeroElement` 的 ZeroElementFunction 会顺着这条
        // 共享链把名字清空（实测 [P0] 两个槽都在、但参数名长度 np1sz=0）。
        // AimNode.DomainTree 是图节点的**浅视图**，ParaOrder 若与它共享缓冲，
        // 递归里对 Domain_ZeroElement 的写入会顺着这条链改写图节点本身。
        // 先把它深拷进 ParaOrder，递归操作的是这份私有副本。
        // 指纹：`AimNode.DomainTree` 与拷入 `ParaOrder` 后的项数。
        // `UIntSuccessor ( One One )` 这类**输入输出同名**节点运行时
        // `DomainTree` 是 0 项，导致参数树建不出来、`cst=14` 取参即抛。
        // 先分清"图节点里就是 0 项"与"拷丢了"。
        {
            try {
                Element& SrcDT = GetEleOrder(GetEleOrder(Domain, 0), DomainTree);
                unsigned int SN = ElementOrderSetTest(SrcDT, ElementOrderSet)
                    ? (unsigned)GetEleOrderSize(SrcDT) : 0u;
                CopyTreeOwning(GetEleOrder(GetEleOrder(Domain, 0), DomainTree),
                    GetEleOrder(ParaOrder, Domain_NodeParameter));
                if (SF_DiagOn()) {
                    Element& DstDT = GetEleOrder(ParaOrder, Domain_NodeParameter);
                    unsigned int DN2 = ElementOrderSetTest(DstDT, ElementOrderSet)
                        ? (unsigned)GetEleOrderSize(DstDT) : 0u;
                    fprintf(stderr, "[DTF] srcsz=%u srcn=%u dstn=%u%c",
                        (unsigned)SrcDT.Size, SN, DN2, 10);
                    fflush(stderr);
                }
            }
            catch (...) {
                CopyTreeOwning(GetEleOrder(GetEleOrder(Domain, 0), DomainTree),
                    GetEleOrder(ParaOrder, Domain_NodeParameter));
            }
        }

        {
            // Range 侧必须先清成空元素：`AimNode.DomainTree` 读进来时是一个
            // `{Size=0, KeySpace=非空, 子项=0}` 的**非法描述符**（图槽里的空模板），
            // 递归的 `NewOrderedPairFunction(Range)` 在这种既有描述符上 `|=`
            // 不生效，产出依旧是 0 项（实测 [PO] rgN=0 rgks=1）。
            ZeroElementFunction(EmptyElement, GetEleOrder(Range, DomainTree));
        }
        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, DomainTree));
        // 产物侧指纹：`[DTF]` 打的是**输入**（Domain_NodeParameter），
        // 这里打**产出**（Range.DomainTree）。两者项数不一致即说明
        // 递归构造在"有输入、无产出"上出了问题——
        // 实测 `UIntSuccessor ( One One )` 写回图时 `DomainTree` 已是 0 项
        //（`[QFP] addr=4 dtn=0`），而输入侧是 1 项（`[DTF] srcn=1`）。
        if (SF_DiagOn()) {
            try {
                Element& OD = GetEleOrder(Range, DomainTree);
                unsigned int ON = ElementOrderSetTest(OD, ElementOrderSet)
                    ? (unsigned)GetEleOrderSize(OD) : 0u;
                Element& ID = GetEleOrder(ParaOrder, Domain_NodeParameter);
                unsigned int IN2 = ElementOrderSetTest(ID, ElementOrderSet)
                    ? (unsigned)GetEleOrderSize(ID) : 0u;
                fprintf(stderr, "[DTG] inn=%u outn=%u outsz=%u odks=%d%c",
                    IN2, ON, (unsigned)OD.Size, OD.KeySpace != nullptr ? 1 : 0, 10);
                fflush(stderr);
            }
            catch (...) {}
        }

        // Range 侧与 DomainTree 侧必须做同样的前置清零。
        // AimNode.RangeTree 从图槽读进来时同样是 {Size=0, KeySpace=非空,
        // 子项=0} 的非法描述符：递归里靠 |= 填子项，在这种既有描述符上不生效,
        // 于是产出恒为 0 项（实测所有节点 rt 均为 0，读输出槽永远 miss）。
        { ZeroElementFunction(EmptyElement, GetEleOrder(Range, RangeTree)); }

        CopyTreeOwning(GetEleOrder(GetEleOrder(Domain, 0), RangeTree),
            GetEleOrder(ParaOrder, Domain_NodeParameter));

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
        if (SF_DiagOn()) {
            fprintf(stderr, "[C2ND] end=%u page=%u addn=%u%c", End, PageSize,
                (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)), 10);
        }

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

            if (SF_DiagOn()) { fprintf(stderr, "[C2ND] it=%u%c", midI, 10); fflush(stderr); }
            GetUIntElement(UIntElement) = midI;
            GetEleOrder(ParaOrder, 0) |= UIntElement;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap);
            ReadSolutionLanguageNodeOrderFunction(ParaOrder, OneNode);
            if (SF_DiagOn()) { fprintf(stderr, "[C2ND] it=%u read-ok%c", midI, 10); fflush(stderr); }

            SolutionFactoryConstructRealityMapInformationFunction(OneNode, AimNode);

            SolutionFactorySecoundNodeStateConstructFunction(OneNode, AimNode);

            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_AddressOrder);
            SolutionFactorySecoundNodeOrderInlinkConstructFunction(ParaOrder, AimNode);

            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SF_ContextDictionaries);
            SolutionFactoryConstructRealityInformationFunction(ParaOrder, AimNode);

            // ★ 把构造好的节点**写回问答流图**。
            //
            // 这一句此前根本不存在：整段循环只在从图里读出来的 AimNode 快照上
            // 做填充，随后 `ZeroElementFunction(AimNode)` 把它丢掉 —— 图里的
            // 槽位始终是 `NewQuestionFlowMap` 建出来的空节点模板，工厂构造的
            // 参数树（DomainTree/RangeTree/State/Inlink）从来没有落盘。
            // 这也是 `SetSolutionFactoryQuestionFlowMap` 用 `|=` 就够的原因：
            // 工厂并不真读图，它读的是一个可分配地址上的空壳。
            //
            // 写回走 `PutQuestionFlowMap`（`{地址, 节点}` 序偶），地址取自
            // `Solution_AddNode[midI]`；不能靠 `OrderAddQuestionFlowMap`——
            // 那个只维护链指针，不搬节点内容。
            {
                Element PutDom;
                NewOrderedPairFunction(EmptyElement, PutDom);
                GetEleOrder(PutDom, 0) |= GetEleOrder(GetEleOrder(
                    GetEleOrder(Range, SF_Solution), Solution_AddNode), midI);
                GetEleOrder(PutDom, 1) |= AimNode;
                // 写回前指纹：`DomainTree`/`RangeTree` 的项数。
                // 整链 `BootstrapInspireLoop` 的 BuildKeyed 节点声明了 21 个
                // 参数，但运行时其参数树只建出 2 项。二分点就在这里：
                // 写回前若已经是 2 项，问题在 `.lan` 解析/节点序；
                // 若是 21 项而读回只有 2 项，问题在 Put/Read 这一对。
                {
                    try {
                        Element& DT = GetEleOrder(AimNode, QuestionNode_Struct::DomainTree);
                        Element& RT = GetEleOrder(AimNode, QuestionNode_Struct::RangeTree);
                        // 地址是 UInt 叶子（Size=4），必须用 GetUIntElement 读**值**；
                        // 用 GetEleOrderSize 会得到 4/16=0，看起来像"地址全是 0"。
                        unsigned int AddV = 0;
                        {
                            Element& AE = GetEleOrder(GetEleOrder(
                                GetEleOrder(Range, SF_Solution), Solution_AddNode), midI);
                            if (AE.KeySpace != nullptr && AE.Size >= sizeof(unsigned int))
                                AddV = GetUIntElement(AE);
                        }
                        printf("[C2NW] it=%u add=%u dtsz=%u dtn=%u rtsz=%u rtn=%u%c",
                            midI, AddV,
                            (unsigned)DT.Size,
                            ElementOrderSetTest(DT, ElementOrderSet) ?
                                (unsigned)GetEleOrderSize(DT) : 0u,
                            (unsigned)RT.Size,
                            ElementOrderSetTest(RT, ElementOrderSet) ?
                                (unsigned)GetEleOrderSize(RT) : 0u, 10);
                        fflush(stdout);
                    }
                    catch (...) {}
                }
                try {
                    extern void PdZUnmarkConsumed(unsigned int Addr);
                    Element& AE0 = GetEleOrder(GetEleOrder(
                        GetEleOrder(Range, SF_Solution), Solution_AddNode), midI);
                    if (AE0.KeySpace != nullptr && AE0.Size >= sizeof(unsigned int)) {
                        PdZUnmarkConsumed(GetUIntElement(AE0));
                    }
                    PutQuestionFlowMapFunction(PutDom, GetEleOrder(Range, SF_QuestionFlowMap));
                }
                catch (...) {}
                ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
                ReleaseElementFunction(EmptyElement, PutDom);
            }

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

            // 查不到就不能当行号用：`UINT_MAX` 会让后续 Read* 越界解引用
            // （实测 daemon 在 task.post 的构建阶段 AV）。
            if (GetUIntElement(UIntElement) == UINT_MAX) {
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                continue;
            }

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_LoginElement), midI * 2 + 1));

            // `ParaPair` 是循环内复用槽，`|=` 只在空槽上才真的赋值：
            // 不清空的话这里读的仍是上一轮的残留描述符（实测 AV 在 +0x5AD）。
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextInformation);

            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            GetEleOrder(ParaPair, 0) |= ContextInformation;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ContextDictionaries);
            SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

            // 语境名查不到时该行没有登录元素可写，跳过而不是拿 UINT_MAX
            // 当行号继续索引。
            if (GetUIntElement(UIntElement) == UINT_MAX) {
                ZeroElementFunction(EmptyElement, ContextInformation);
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                continue;
            }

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

            if (GetUIntElement(UIntElement) == UINT_MAX) {
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                continue;
            }

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
                Range, SF_Solution), Solution_LogoutElement), midI * 2 + 1));

            // `ParaPair` 是循环内复用槽，`|=` 只在空槽上才真的赋值：
            // 不清空的话这里读的仍是上一轮的残留描述符（实测 AV 在 +0x5AD）。
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextInformation);

            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            GetEleOrder(ParaPair, 0) |= ContextInformation;
            GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_ContextDictionaries);
            SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

            // 语境名查不到时该行没有登录元素可写，跳过而不是拿 UINT_MAX
            // 当行号继续索引。
            if (GetUIntElement(UIntElement) == UINT_MAX) {
                ZeroElementFunction(EmptyElement, ContextInformation);
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                continue;
            }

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