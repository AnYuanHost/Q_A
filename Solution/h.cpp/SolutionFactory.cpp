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

    // 递归复制一棵参数树，让接收方**自己持有**缓冲区。
    //
    // 不能用 `|=`：它只搬描述符，接收方与源共用同一块缓冲，源一旦被
    // `ZeroElementFunction` 清理，接收方内容就跟着变空。
    // 也不能用 `DeepCopyElementFunction`：它在异构节点树上会 AV。
    //
    // 三类节点必须分开处理，判据**不能**只看 `ElementOrderSetTest`：
    // 它的实现是 `Size % sizeof(Element) == 0`，而叶子对偶的 Size 恒为 0，
    // 于是叶子会被判成"零项的序"整个丢掉。正确判据是：
    //   · 有子项           -> 序，按子项递归
    //   · 无子项 + 非空缓冲 -> 裸缓冲元素（UInt/SuperIndex/流），逐字节拷
    //   · 无子项 + 空缓冲   -> 叶子对偶，递归拷它的两个槽
    static void CopyTreeOwning(Element& Src, Element& Dst)
    {
        ZeroElementFunction(EmptyElement, Dst);
        if (Src.KeySpace == nullptr) return;

        if (Src.Size != 0 && GetEleOrderSize(Src) > 0) {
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

        if (Src.Size == 0) {
            // 叶子对偶：内容在 KeySpace 指向的两个槽里，逐字节拷 Size
            // 一个字节都拷不到，必须把两个槽递归拷出来再重建形态。
            //
            // `Size == 0 && 子项数 == 0 && KeySpace != nullptr` 是**非法**
            // 描述符（既不是叶子也不是裸缓冲），按空处理，绝不能拿它去
            // `GetEleOrder(Src, 0)`——那是越界读野槽。
            unsigned int N = GetEleOrderSize(Src);
            if (N < 2) return;
            Element U;
            NewUIntElementFunction(EmptyElement, U);
            GetUIntElement(U) = 2;
            UIntNewElementOrderFunction(U, Dst);
            ReleaseElementFunction(EmptyElement, U);
            CopyTreeOwning(GetEleOrder(Src, 0), GetEleOrder(Dst, 0));
            CopyTreeOwning(GetEleOrder(Src, 1), GetEleOrder(Dst, 1));
            return;
        }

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
        // 叶子对偶**恰好**是 `{空元素, 参数名}` 两项。`N == 2` 这条必须
        // 写死：`.lan` 解析器建多参数树时首项同样是空元素（`( a b c )`
        // 的第 0 槽就是占位的空），只用"首项为空"判叶子会把含 3 项的序
        // 也当叶子，只解析第 1 项、其余全部丢弃（实测 [BR] N=3 leaf=1）。
        bool IsLeafPair = false;
        if (NodeParameterN == 2 && ElementOrderSetTest(NodeParameter, ElementOrderSet)) {
            IsLeafPair = NullElementSetTest(GetEleOrder(NodeParameter, 0), NullElementSet) &&
                !NullElementSetTest(GetEleOrder(NodeParameter, 1), NullElementSet);
        }
        if (NodeParameter.KeySpace == nullptr ||
            NullElementSetTest(NodeParameter, NullElementSet) ||
            NodeParameterN == 0) {
            // 真·无参数树（空 DomainTree/RangeTree——合法脚本构造）。
            // 产空叶子直接返回，避免对空 KeySpace 读槽 1 越界。
            //
            // ⚠ 这里**不能**用 `NewOrderedPairFunction` + `Range.Size = 0`：
            // 那会立刻留下一个 `{Size=0, KeySpace=新建的 32 字节, 子项=2}`
            // 的序，紧接着被清零成 `{Size=0, KeySpace=非空, 子项=0}` —— 一个
            // 非法描述符。上层看到"KeySpace 非空"就以为有内容，实际一项都没有
            // （实测 [PO] rgN=0 rgsz=0 rgks=1）。真空叶子的正确形态是
            // `{Size=0, KeySpace=nullptr}`。
            ZeroElementFunction(EmptyElement, Range);
            return true;
        }
        if (NodeParameterN < 2) {
            // 单项"序"不是合法形态：参数树要么是叶子对偶 {空, 名字}，
            // 要么是一个带子项的序，单项的只可能是上游被写坏的残留。
            // 同样必须产出 `{Size=0, KeySpace=nullptr}`，不能留半个序。
            ZeroElementFunction(EmptyElement, Range);
            return true;
        }
        if (IsLeafPair) {
            // 叶子对偶 {空, 参数名}：落到单参数分支按名解析。
            // 这里**不能**因为 Size==0 走空元素分支。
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

                // 名不经两个字典（语境表、参数表）== 这不是参数引用。典型
                // 就是脚本里"无参数"的节点：它的参数树是 `( EmptyElement )`，
                // 工厂把默认节点名当作参数名送进来。整棵树不该因此抛异常
                // —— 那会让整份方案部署失败、整条链一条节点都不进图。
                // 正确形态是**真空叶子**（{Size=0, KeySpace=nullptr}），
                // 与"无参数树"分支产出的形状一致。
                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ParaPair));
                    // 同上：真空叶子必须是 `{Size=0, KeySpace=nullptr}`。
                    // `NewOrderedPairFunction` + `Size = 0` 会留下一个
                    // "Size=0 / KeySpace 非空 / 2 个空槽" 的残骸，上层看到
                    // KeySpace 非空就当有内容，实际一项都没有。
                    ZeroElementFunction(EmptyElement, Range);
                    return true;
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

                CopyElementFunction(GetEleOrder(Domain, Domain_ZeroElement), GetEleOrder(Range, 1));

                ZeroElementFunction(EmptyElement, GetEleOrder(Domain, Domain_ZeroElement));
            }
            return true;
        }

        // 普通参数序：逐项递归，产同长子序。
        GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = GetEleOrderSize(GetEleOrder(Domain, Domain_NodeParameter));
        UIntNewElementOrderFunction(GetEleOrder(Domain, Domain_UInt), Range);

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
            RecursionSolutionFactoryConstructRealityInformationFunction(Domain, GetEleOrder(Range, midI));
            // 递归只产出叶子对偶的第一半（语境超索引），第二半（检索
            // 信息）必须在这里补上，否则叶子是 {超索引, 空}，PD 侧取值
            // 必然拿空。
            {
                Element& Lf = GetEleOrder(Range, midI);
                Element& NPm = GetEleOrder(Domain, Domain_NodeParameter);
                // 判据必须连带"确实有两个槽"：`KeySpace != nullptr && Size == 0`
                // 也会命中**非法描述符**（子项为 0），此时 `((Element*)KeySpace)[0]`
                // 越界读野槽（实测 [PO] rgks=1 rgN=0 就是这种残骸）。
                if (Lf.KeySpace != nullptr && Lf.Size == 0 &&
                    GetEleOrderSize(Lf) >= 2 &&
                    NPm.KeySpace != nullptr && NPm.Size == 0 &&
                    GetEleOrderSize(NPm) >= 2) {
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
        CopyTreeOwning(GetEleOrder(GetEleOrder(Domain, 0), DomainTree),
            GetEleOrder(ParaOrder, Domain_NodeParameter));

        {
            // Range 侧必须先清成空元素：`AimNode.DomainTree` 读进来时是一个
            // `{Size=0, KeySpace=非空, 子项=0}` 的**非法描述符**（图槽里的空模板），
            // 递归的 `NewOrderedPairFunction(Range)` 在这种既有描述符上 `|=`
            // 不生效，产出依旧是 0 项（实测 [PO] rgN=0 rgks=1）。
            ZeroElementFunction(EmptyElement, GetEleOrder(Range, DomainTree));
        }
        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, DomainTree));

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
                try {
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