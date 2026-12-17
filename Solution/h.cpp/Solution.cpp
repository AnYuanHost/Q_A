#include"Solution.h"
#include<cstdarg>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/ESM_Exception.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Solution_Language.h"


	// QA_DIAG-gated diagnostic printer (same convention as
	// SolutionBootstrap.cpp): routine probes stay silent unless
	// the env var is set; crash/AV fingerprints keep fprintf.
	static void SvcDiagF(const char* Fmt, ...)
	{
		static int Dbg = -1;
		if (Dbg < 0) {
			char* E = nullptr; size_t EL = 0;
			Dbg = (_dupenv_s(&E, &EL, "QA_DIAG") == 0 && E != nullptr) ? 1 : 0;
			if (E) free(E);
		}
		if (!Dbg) return;
		va_list A; va_start(A, Fmt); vfprintf(stderr, Fmt, A); va_end(A);
	}
namespace Q_A {

    using namespace Solution_Struct;
    using namespace SolutionStateCode;

    std::recursive_mutex SolutionManagerMutex;

    bool SolutionSetTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (GetEleOrderSize(Ele) == SolutionOrderSize) {
                if (UIntSetTest(GetEleOrder(Ele, SolutionState), UIntSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_RemoveNode), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_AddNode), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_LoginElement), ElementOrderSet) &&
                    ElementOrderSetTest(GetEleOrder(Ele, Solution_LogoutElement), ElementOrderSet)) {
                    unsigned int midI;
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_RemoveNode)); midI++) {
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, Solution_RemoveNode), midI), UIntSet)) {
                            return false;
                        }
                    }
                    for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, Solution_AddNode)); midI++) {
                        if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, Solution_AddNode), midI), UIntSet)) {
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
        unsigned int midI;

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SolutionState));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_RemoveNode)); midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_RemoveNode), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_RemoveNode));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_AddNode)); midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_AddNode));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_LoginElement)); midI += 2 ) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_LoginElement), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_LoginElement));

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, Solution_LogoutElement)); midI += 2) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, Solution_LogoutElement), midI));
        }
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, Solution_LogoutElement));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseSolution(&NullElementSet, &SolutionSet, ReleaseSolutionFunction);

#ifndef EXCEPTION_EXECUTE_HANDLER
#include <excpt.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#endif
    __declspec(noinline) static bool SafeLoginOutEES(Element& Sol, Element& Eng)
    {
        __try { SolutionLoginOutKRSElementEnvironmentSearcherFunction(Sol, Eng); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    __declspec(noinline) static bool SafeRemoveQFMNode(Element& Addr, Element& QF)
    {
        __try { RemoveQuestionFlowMapNodeFunction(Addr, QF); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    __declspec(noinline) static bool SafeOrderAddQFM(Element& Addr, Element& QF)
    {
        __try { OrderAddQuestionFlowMapFunction(Addr, QF); return true; }
        __except ((fprintf(stderr, "[ADDQ] av code=0x%08X%c",
            (unsigned int)GetExceptionCode(), 10), fflush(stderr)),
            EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    bool SolutionReplaceKRSQuestionFlowMapFunction(Element& Domain, Element& Range)
    {
        std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
        using namespace Solution_Struct;
        using namespace QuestionNode_Struct;
        using namespace QuestionNode_StateCode;
        using namespace QuestionFlowMap_Struct;
        using namespace SolutionLanguageExplainManager_Struct;
        using namespace SolutionLanguageNodeOrder_Struct;

        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        Element Node;
        Element RealityNode;

        Element  UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        unsigned int ARemove[64], PRemove[64];
        unsigned int AAdd[64], PAdd[64];
        unsigned int AP[64], PA[64];
        
        Element ARemoveNode[64], PRemoveNode[64];
        Element AAddNode[64], PAddNode[64];
        Element APNode[64], PANode[64];

        unsigned int ARemoveNumber = 0, PRemoveNumber = 0;
        unsigned int AAddNumber = 0, PAddNumber = 0;
        unsigned int APNumber = 0, PANumber = 0;

        unsigned int RemoveAddress[64];
        // 与 RemoveAddress 平行：命中处的**槽下标**（RemoveAddress 存的是
        // Solution_AddNode 序号）。压缩/移位必须按槽下标升序，两者不可混用。
        unsigned int RemoveSlot[64];
        unsigned int RemoveNumber;
        Element NewOrder;

        unsigned int midI, midJ, midK, midL;
        unsigned int Index;


        // 启动竞争防御：引擎线程可能在 SLM 未就绪时进入——
        // Domain[Solution_Information] 结构损坏即拒绝，避免解空链
        // AV（间歇 SEH 根因）。SL_APNode 缺失不拒绝：纯注入型部署
        // 解法（RemoveNode 为 null、无 A-P 边界）合法存在，缺边界
        // 仅意味无需重接，RemoveNode/AddNode 照常执行。
        bool HasAPBoundary;
        {
            bool StructOk = Domain.KeySpace != nullptr &&
                ElementOrderSetTest(Domain, ElementOrderSet) &&
                GetEleOrderSize(Domain) > Solution_Information;
            if (StructOk) {
                Element& Info = GetEleOrder(Domain, Solution_Information);
                StructOk = Info.KeySpace != nullptr &&
                    ElementOrderSetTest(Info, ElementOrderSet);
            }
            if (!StructOk) {
                Element ExcElement;
                throw ExcElement;
            }
            Element& Info = GetEleOrder(Domain, Solution_Information);
            HasAPBoundary = GetEleOrderSize(Info) > SL_APNode;
            if (HasAPBoundary) {
                Element& APN = GetEleOrder(Info, SL_APNode);
                HasAPBoundary = APN.KeySpace != nullptr &&
                    ElementOrderSetTest(APN, ElementOrderSet);
            }
        }

        // 边界子序尺寸安全读取：SL_APNode 或其子槽缺失/非序时按
        // 0 处理（对应边界为空），健全解法的收集语义不变。
        auto BoundarySize = [&](unsigned int Slot) -> unsigned int {
            if (!HasAPBoundary) return 0;
            Element& APN = GetEleOrder(GetEleOrder(Domain, Solution_Information), SL_APNode);
            if (GetEleOrderSize(APN) <= Slot) return 0;
            Element& Sub = GetEleOrder(APN, Slot);
            if (Sub.KeySpace == nullptr || !ElementOrderSetTest(Sub, ElementOrderSet)) return 0;
            return GetEleOrderSize(Sub);
        };

		SvcDiagF("[RPLS] s=1 fan=%u fpn=%u san=%u spn=%u apb=%d\n",
			BoundarySize(SL_FirstMapANode), BoundarySize(SL_FirstMapPNode),
			BoundarySize(SL_SecoundMapANode), BoundarySize(SL_SecoundMapPNode),
			(int)HasAPBoundary); fflush(stderr);

		{
			// 边界与 Remove/Add 表实况：ap i=0 rn=0 an=1 这类异常必须先看清
			// "图1 有没有 PNode"、"RemoveNode 是 null 还是空"，再决定改哪一侧。
			unsigned int RN = NullElementSetTest(GetEleOrder(Domain, Solution_RemoveNode), NullElementSet)
				? 0xDEADu : GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode));
			unsigned int AN = NullElementSetTest(GetEleOrder(Domain, Solution_AddNode), NullElementSet)
				? 0xDEADu : GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));
			fprintf(stderr, "[RPLS] bounds fan=%u fpn=%u san=%u spn=%u apb=%d rmv=%u add=%u sz=%u%c",
				BoundarySize(SL_FirstMapANode), BoundarySize(SL_FirstMapPNode),
				BoundarySize(SL_SecoundMapANode), BoundarySize(SL_SecoundMapPNode),
				(int)HasAPBoundary, RN, AN, (unsigned int)Domain.Size, 10);
			fflush(stderr);
		}
// 边界为 0 但 `Solution_RemoveNode` 非空：说明 ANode 边界没写，
	// 而移除表里确实有要消费的占位。此时按 RemoveNode 的项数遍历——
	// 否则 `ARemoveNumber` 恒为 0，被替换的占位地址永远不会被登记为
	// "已消费"，它会残留在子图节点的前驱表里，
	// 派单时去解析已释放的槽直接 AV
	// （实测 `[PP1] a=0 p=8` → `[PDMX] seh code=0xC0000005`，
	//  `MathUIntAdd` 每轮派单失败）。
	unsigned int ANodeBound = BoundarySize(SL_FirstMapANode);
	unsigned int RemoveN = NullElementSetTest(GetEleOrder(Domain, Solution_RemoveNode), NullElementSet)
		? 0u : GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode));
	bool DirectIndex = (ANodeBound == 0 && RemoveN > 0);
	if (DirectIndex) ANodeBound = RemoveN;
for (midI = 0; midI < ANodeBound; midI++) {
            if (DirectIndex) {
            	Index = midI;
            }
            else {
            	Element& IdxEle = GetEleOrder(GetEleOrder(GetEleOrder(
            		GetEleOrder(Domain, Solution_Information), SL_APNode), SL_FirstMapANode), midI);
            	if (IdxEle.KeySpace == nullptr || IdxEle.Size < sizeof(unsigned int)) {
            		SvcDiagF("[RPLS] bidx-bad i=%u\n", midI);
            		continue;
            	}
            	Index = GetUIntElement(IdxEle);
            }

            if (ARemoveNumber >= 64) {
            	SvcDiagF("[RPLS] bcap-full aremove\n");
            	break;
            }
            {
            	unsigned int NodeN = GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode));
            	if (Index >= NodeN) {
            		SvcDiagF("[RPLS] bidx-oob i=%u idx=%u n=%u\n", midI, Index, NodeN);
            		continue;
            	}
            }
            		SvcDiagF("[RPLS] s=%d\n", 10); fflush(stderr);
ARemove[ARemoveNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), Index));
            
            GetUIntElement(UIntElement) = ARemove[ARemoveNumber];

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= Range;
            ReadQuestionFlowMapFunction(ParaPair, ARemoveNode[ARemoveNumber]);
		SvcDiagF("[RPLS] s=%d\n", 11); fflush(stderr);


            if (!NullElementSetTest(ARemoveNode[ARemoveNumber], NullElementSet))
            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(ARemoveNode[ARemoveNumber], AntecedentQuestionOrder)); midJ += 2) {
				SvcDiagF("[RPLS] s=%d\n", 12); fflush(stderr);
                Element& _AE1 = GetEleOrder(GetEleOrder(ARemoveNode[ARemoveNumber], AntecedentQuestionOrder), midJ);
                if (_AE1.KeySpace == nullptr || _AE1.Size < sizeof(unsigned int)) {
                    SvcDiagF("[RPLS] ante-bad i=%u j=%u sz=%zu\n", midI, midJ, GetEleOrderSize(GetEleOrder(ARemoveNode[ARemoveNumber], AntecedentQuestionOrder))); fflush(stderr);
                    continue;
                }

                for (midK = 0; midK < APNumber; midK++) {
                    if (GetUIntElement(GetEleOrder(GetEleOrder(ARemoveNode[ARemoveNumber], AntecedentQuestionOrder), midJ)) == AP[midK]) {
                        break;
                    }
                }

                if (midK == APNumber) {
                    if (APNumber >= 64) {
                    	Element ExcElement;
                    	throw ExcElement;
                    }
                    AP[APNumber] = GetUIntElement(GetEleOrder(GetEleOrder(ARemoveNode[ARemoveNumber], AntecedentQuestionOrder), midJ));

                    GetUIntElement(UIntElement) = AP[APNumber];

                    GetEleOrder(ParaPair, 0) |= UIntElement;
                    GetEleOrder(ParaPair, 1) |= Range;
                    ReadQuestionFlowMapFunction(ParaPair, APNode[APNumber]);
						SvcDiagF("[RPLS] s=%d\n", 13); fflush(stderr);


                    APNumber++;
                }
            }

            ARemoveNumber++;
        }

        		SvcDiagF("[RPLS] s=%d\n", 2); fflush(stderr);
	unsigned int PNodeBound = BoundarySize(SL_FirstMapPNode);
	bool DirectPIndex = (PNodeBound == 0 && RemoveN > 0);
	if (DirectPIndex) PNodeBound = RemoveN;
for (midI = 0; midI < PNodeBound; midI++) {
            if (DirectPIndex) {
            	Index = midI;
            }
            else {
            	Element& IdxEle = GetEleOrder(GetEleOrder(GetEleOrder(
            		GetEleOrder(Domain, Solution_Information), SL_APNode), SL_FirstMapPNode), midI);
            	if (IdxEle.KeySpace == nullptr || IdxEle.Size < sizeof(unsigned int)) {
            		SvcDiagF("[RPLS] bidx-bad i=%u\n", midI);
            		continue;
            	}
            	Index = GetUIntElement(IdxEle);
            }

            if (PRemoveNumber >= 64) {
            	SvcDiagF("[RPLS] bcap-full premove\n");
            	break;
            }
            {
            	unsigned int NodeN = GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode));
            	if (Index >= NodeN) {
            		SvcDiagF("[RPLS] bidx-oob i=%u idx=%u n=%u\n", midI, Index, NodeN);
            		continue;
            	}
            }
            PRemove[PRemoveNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), Index));

            GetUIntElement(UIntElement) = PRemove[PRemoveNumber];

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= Range;
            ReadQuestionFlowMapFunction(ParaPair, PRemoveNode[PRemoveNumber]);

            if (!NullElementSetTest(PRemoveNode[PRemoveNumber], NullElementSet))
            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(PRemoveNode[PRemoveNumber], PostQuestionOrder)); midJ += 2) {
                Element& _AE2 = GetEleOrder(GetEleOrder(PRemoveNode[PRemoveNumber], PostQuestionOrder), midJ);
                if (_AE2.KeySpace == nullptr || _AE2.Size < sizeof(unsigned int)) {
                    SvcDiagF("[RPLS] post-bad j=%u sz=%u\n", midJ, GetEleOrderSize(GetEleOrder(PRemoveNode[PRemoveNumber], PostQuestionOrder))); fflush(stderr);
                    continue;
                }
                for (midK = 0; midK < PANumber; midK++) {
                    if (GetUIntElement(GetEleOrder(GetEleOrder(PRemoveNode[PRemoveNumber], PostQuestionOrder), midJ)) == PA[midK]) {
                        break;
                    }
                }

                if (midK == PANumber) {
                    if (PANumber >= 64) {
                    	Element ExcElement;
                    	throw ExcElement;
                    }
                    PA[PANumber] = GetUIntElement(GetEleOrder(GetEleOrder(PRemoveNode[PRemoveNumber], PostQuestionOrder), midJ));

                    GetUIntElement(UIntElement) = PA[PANumber];

                    GetEleOrder(ParaPair, 0) |= UIntElement;
                    GetEleOrder(ParaPair, 1) |= Range;
                    ReadQuestionFlowMapFunction(ParaPair, PANode[PANumber]);

                    PANumber++;
                }
            }

            PRemoveNumber++;
        }

        		SvcDiagF("[RPLS] s=%d\n", 3); fflush(stderr);
	unsigned int AddN = NullElementSetTest(GetEleOrder(Domain, Solution_AddNode), NullElementSet)
		? 0u : GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));
	unsigned int SecANodeBound = BoundarySize(SL_SecoundMapANode);
	if (SecANodeBound > 0) {
		for (midI = 0; midI < SecANodeBound; midI++) {
            {
            	Element& IdxEle = GetEleOrder(GetEleOrder(GetEleOrder(
            		GetEleOrder(Domain, Solution_Information), SL_APNode), SL_SecoundMapANode), midI);
            	if (IdxEle.KeySpace == nullptr || IdxEle.Size < sizeof(unsigned int)) {
            		SvcDiagF("[RPLS] bidx-bad i=%u\n", midI);
            		continue;
            	}
            	Index = GetUIntElement(IdxEle);
            }

            if (AAddNumber >= 64) {
            	SvcDiagF("[RPLS] bcap-full aadd\n");
            	break;
            }
            {
            	unsigned int NodeN = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));
            	if (Index >= NodeN) {
            		SvcDiagF("[RPLS] bidx-oob i=%u idx=%u n=%u\n", midI, Index, NodeN);
            		continue;
            	}
            }
            AAdd[AAddNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), Index));
            fprintf(stderr, "[RPLA] i=%u idx=%u addr=%u%c", midI, Index,
                AAdd[AAddNumber], 10); fflush(stderr);

            GetUIntElement(UIntElement) = AAdd[AAddNumber];

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= Range;
            ReadQuestionFlowMapFunction(ParaPair, AAddNode[AAddNumber]);

            AAddNumber++;
        }
	}
	else if (AddN > 0) {
		for (midI = 0; midI < AddN && AAddNumber < 64; midI++) {
			Element& AE = GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI);
			if (AE.KeySpace == nullptr || AE.Size < sizeof(unsigned int)) continue;
			unsigned int CandAddr = GetUIntElement(AE);
			Element CandNode;
			GetUIntElement(UIntElement) = CandAddr;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, CandNode);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (NullElementSetTest(CandNode, NullElementSet)) continue;
			Element& AnteOrd = GetEleOrder(CandNode, AntecedentQuestionOrder);
			if (NullElementSetTest(AnteOrd, NullElementSet) || GetEleOrderSize(AnteOrd) == 0) {
				AAdd[AAddNumber] = CandAddr;
				AAddNode[AAddNumber] |= CandNode;
				ZeroElementFunction(EmptyElement, CandNode);
				AAddNumber++;
			}
			else {
				ZeroElementFunction(EmptyElement, CandNode);
			}
		}
	}

        		SvcDiagF("[RPLS] s=%d ap=%u pa=%u aadd=%u padd=%u\n", 4, APNumber, PANumber, AAddNumber, PAddNumber); fflush(stderr);
	unsigned int SecPNodeBound = BoundarySize(SL_SecoundMapPNode);
	if (SecPNodeBound > 0) {
		for (midI = 0; midI < SecPNodeBound; midI++) {
            {
            	Element& IdxEle = GetEleOrder(GetEleOrder(GetEleOrder(
            		GetEleOrder(Domain, Solution_Information), SL_APNode), SL_SecoundMapPNode), midI);
            	if (IdxEle.KeySpace == nullptr || IdxEle.Size < sizeof(unsigned int)) {
            		SvcDiagF("[RPLS] bidx-bad i=%u\n", midI);
            		continue;
            	}
            	Index = GetUIntElement(IdxEle);
            }

            if (PAddNumber >= 64) {
            	SvcDiagF("[RPLS] bcap-full padd\n");
            	break;
            }
            {
            	unsigned int NodeN = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));
            	if (Index >= NodeN) {
            		SvcDiagF("[RPLS] bidx-oob i=%u idx=%u n=%u\n", midI, Index, NodeN);
            		continue;
            	}
            }
            PAdd[PAddNumber] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), Index));

            GetUIntElement(UIntElement) = PAdd[PAddNumber];

            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= Range;
            ReadQuestionFlowMapFunction(ParaPair, PAddNode[PAddNumber]);

            PAddNumber++;
        }
	}
	else if (AddN > 0) {
		for (midI = 0; midI < AddN && PAddNumber < 64; midI++) {
			Element& AE = GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI);
			if (AE.KeySpace == nullptr || AE.Size < sizeof(unsigned int)) continue;
			unsigned int CandAddr = GetUIntElement(AE);
			Element CandNode;
			GetUIntElement(UIntElement) = CandAddr;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, CandNode);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (NullElementSetTest(CandNode, NullElementSet)) continue;
			Element& PostOrd = GetEleOrder(CandNode, PostQuestionOrder);
			if (NullElementSetTest(PostOrd, NullElementSet) || GetEleOrderSize(PostOrd) == 0) {
				PAdd[PAddNumber] = CandAddr;
				PAddNode[PAddNumber] |= CandNode;
				ZeroElementFunction(EmptyElement, CandNode);
				PAddNumber++;
			}
			else {
				ZeroElementFunction(EmptyElement, CandNode);
			}
		}
	}

        // AP 只在对父节点后置序的命中中增长。若"图1 有尾节点边界"却一个
        // 命中都没有，子图首节点就会成为孤儿（state=wait, ante=[]），
        // 永远不被派单。这里按图1 尾边界（SL_FirstMapPNode）回落一次：
        // 边界下标 -> ARemove 里登记过的父节点地址 -> 作为上游接上。
        // 当 ARemoveNode 已无图内未结算前驱（APNumber == 0）时，子图局部根已无上游需等待，
        // 不得把即将被 SafeRemoveQFMNode 删除的 ARemove 自身塞回 AP（否则子图首节点前驱指向死地址）。
        if (false && APNumber == 0 && ARemoveNumber > 0) {
            unsigned int FanP = BoundarySize(SL_FirstMapPNode);
            for (unsigned int ai = 0; ai < FanP && ai < ARemoveNumber; ai++) {
                GetUIntElement(UIntElement) = ARemove[ai];
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= Range;
                Element ProbeNode;
                bool ReadOk = false;
                try { ReadQuestionFlowMapFunction(ParaPair, ProbeNode); ReadOk = true; }
                catch (...) { ReadOk = false; }
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                // 读不到节点（该地址已被消费/移除）就**不要**登记进 AP：
                // 旧写法无条件 `APNumber++`，于是 `APNode[k]` 留成空元素，
                // 下游 `GetEleOrder(APNode[k], PostQuestionOrder)` 直接踩野指针
                //（实测 `[RPLX] seh-stage=4 sub=3 code=0xC0000005`）。
                // 而 sub=3 崩掉会连带 `[RMRK]`（消费登记）永远执行不到。
                if (!ReadOk || NullElementSetTest(ProbeNode, NullElementSet) ||
                    ProbeNode.KeySpace == nullptr ||
                    GetEleOrderSize(ProbeNode) <= PostQuestionOrder) {
                    fprintf(stderr, "[RPLS] ap-skip ai=%u a=%u bad=1%c", ai,
                        ARemove[ai], 10);
                    fflush(stderr);
                    ZeroElementFunction(EmptyElement, ProbeNode);
                    continue;
                }
                ZeroElementFunction(EmptyElement, ProbeNode);
                AP[APNumber] = ARemove[ai];
                GetUIntElement(UIntElement) = AP[APNumber];
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= Range;
                ReadQuestionFlowMapFunction(ParaPair, APNode[APNumber]);
                APNumber++;
            }
            fprintf(stderr, "[RPLS] ap-fallback fanp=%u ap=%u%c", FanP, APNumber, 10);
            fflush(stderr);
        }

        for (midI = 0; midI < AAddNumber; midI++) {
            GetUIntElement(UIntElement) = APNumber * 2;
            if (NullElementSetTest(AAddNode[midI], NullElementSet)) { continue; }
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(AAddNode[midI], AntecedentQuestionOrder));
            // ANode 边界语义：局部前置为空的节点若未拼到全局上游（AP 空），
            // 即成为全局根——部署态须为 Tractable（否则永驻不可执行链）。
            // 启发节点（MI 是另一个键控解法）不能强设 Tractable：
            // 它必须保持 Untractable|Inspire，由 BackPush 推进 Pending 链再由捕获链构建。
            // 否则该节点被 AllotPD 当可执行节点派单，解法未安装 → PD 构造失败
            // → 回退 Tractable → 无限重试（[ALOTH] a=10 raw=0x2 mi=CalcResultError 实证）。
            // â 0x104(Untractable|Inspire) 是合法的图内可替换占位：它不执行、
            // 只等被捕获替换成另一条子链。若在此被强设 Tractable，Inspire 位
            // 被清掉 -> 捕获扫描再也不认领它 -> 子链永不展开，下游
            // （含 ServiceFormSubmit）永久 ante-wait。只对真正的可执行工作
            // 节点（无 Inspire 位）做根提升。
            // ★ 根提升必须尊重 .lan 声明：只有**声明为 Pending** 的局部根才
            // 需要"等前驱落定后执行 → 直接可执行"的兜底。声明 TraUntractable
            // 的节点语义是"等图内前驱结算"，它在图1/图2 边界上本就没有局部
            // 前驱（靠 Replace 的 AP 接上游），一律提成 Tractable 会把它从
            // 等待链摘下来直接派单，下游于是永远等不到前驱结算
            // （实证 ContextMaintainPut 声明 0x7、Replace 后变 0x2，
            if (APNumber == 0 &&
                (GetUIntElement(GetEleOrder(AAddNode[midI], MapActiveState)) & QN_Inspire) == 0 &&
                ((GetUIntElement(GetEleOrder(AAddNode[midI], MapActiveState)) & 0x7u) == QN_Pending ||
                 (GetUIntElement(GetEleOrder(AAddNode[midI], MapActiveState)) & 0x7u) == QN_TraUntractable)) {
                GetUIntElement(GetEleOrder(AAddNode[midI], MapActiveState)) =
                    (GetUIntElement(GetEleOrder(AAddNode[midI], MapActiveState)) & ~0x7u) | QN_Tractable;
            }
            
            if (false && APNumber == 0) {
                unsigned int Fan = BoundarySize(SL_FirstMapPNode);
                for (unsigned int ai = 0; ai < Fan; ai++) {
                    Element& IdxE = GetEleOrder(GetEleOrder(GetEleOrder(
                        GetEleOrder(Domain, Solution_Information), SL_APNode),
                        SL_FirstMapPNode), ai);
                    if (IdxE.KeySpace == nullptr || IdxE.Size < sizeof(unsigned int)) continue;
                    unsigned int idx = GetUIntElement(IdxE);
                    if (idx >= ARemoveNumber) continue;
                    AP[APNumber] = ARemove[idx];
                    GetUIntElement(UIntElement) = AP[APNumber];
                    GetEleOrder(ParaPair, 0) |= UIntElement;
                    GetEleOrder(ParaPair, 1) |= Range;
                    ReadQuestionFlowMapFunction(ParaPair, APNode[APNumber]);
                    APNumber++;
                }
            }
            if (APNumber == 0) {
                // 无上游可接：把前驱表整体清空。留着旧槽会让前驱读到
                // 未初始化的 0xFFFFFFFF 哨兵，节点永远"等一个不存在的地址"。
                ZeroElementFunction(EmptyElement, GetEleOrder(AAddNode[midI], AntecedentQuestionOrder));
                UIntNewElementOrderFunction(UIntElement, GetEleOrder(AAddNode[midI], AntecedentQuestionOrder));
                continue;
            }
            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(AAddNode[midI], AntecedentQuestionOrder)); midJ += 2) {
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(AAddNode[midI], AntecedentQuestionOrder), midJ));
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(AAddNode[midI], AntecedentQuestionOrder), midJ + 1));

                // â 上位引用只在前驱序与 AP 数量一致时才一一对应；
                // 数量不足时越界读 AP[] 会拿到未初始化的 0xFFFFFFFF，
                // 节点从此死等一个不存在的地址（实证 ante=[4294967295]）。
                if (midJ / 2 < APNumber) {
                    GetUIntElement(GetEleOrder(GetEleOrder(AAddNode[midI], AntecedentQuestionOrder), midJ)) = AP[midJ / 2];
                }
                else {
                    ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(AAddNode[midI], AntecedentQuestionOrder), midJ));
                }
            }
        }

        for (midI = 0; midI < PAddNumber; midI++) {
            GetUIntElement(UIntElement) = PANumber * 2;
            if (NullElementSetTest(PAddNode[midI], NullElementSet)) { continue; }
            UIntNewElementOrderFunction(UIntElement, GetEleOrder(PAddNode[midI], PostQuestionOrder));

            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(PAddNode[midI], PostQuestionOrder)); midJ += 2) {
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PAddNode[midI], PostQuestionOrder), midJ));
                NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PAddNode[midI], PostQuestionOrder), midJ + 1));

                GetUIntElement(GetEleOrder(GetEleOrder(PAddNode[midI], PostQuestionOrder), midJ)) = PA[midJ / 2];
            }
        }

        		SvcDiagF("[RPLS] s=%d\n", 5); fflush(stderr);
for (midI = 0; midI < APNumber; midI++) {

            if (NullElementSetTest(APNode[midI], NullElementSet)) { continue; }
            RemoveNumber = 0;
            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder)); midJ += 2) {

                Element& _AE4 = GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ);
                if (_AE4.KeySpace == nullptr || _AE4.Size < sizeof(unsigned int)) {
                    SvcDiagF("[RPLS] ap-post-bad i=%u j=%u sz=%u\n", midI, midJ, GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder))); fflush(stderr);
                    continue;
                }

                // 记录的是**槽下标 → 对应的 Solution_AddNode 序号**，
                // 不是 midJ/2：分配地址**不再保证连续**。
                // 地址创建器在 LazyNumber>0 时先按页复用空槽（ExpandQFMImpl），
                // 一次只给出一个地址、逐页找第一个空位，于是 N 个节点可能拿到
                // 跨页不连续的地址。早期这里用 midJ/2 直接当 AAdd 下标，
                // 只在该页洞数 == 新增数时才碰巧对齐——否则把父节点后置序里的
                // 引用写成另一个新节点的地址，或者中途 break 让循环变量越过
                // 提前退出的 PAddNumber，再在 1 元素序上算出长度 4294967294
                // 抛异常，整轮替换被丢弃、子图节点全部悬空
                // （实证：[BKC] dead-early key=ParadigmSyllogismCaseRun nodes=3）。
                for (midK = 0; midK < ARemoveNumber; midK++) {
                    if (GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ)) == ARemove[midK]) {
                        if (RemoveNumber < 64) {
                            RemoveAddress[RemoveNumber] = midK;
                            RemoveSlot[RemoveNumber] = midJ / 2;
                            RemoveNumber++;
                        }
                        break;
                    }
                }

                if (midK == ARemoveNumber) {
                    SvcDiagF("[RPLS] ap-post-miss i=%u j=%u val=%u arn=%u\n", midI, midJ, GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ)), ARemoveNumber); fflush(stderr);
                    continue;
                }
            }

                // 诊断：命中槽与 AAdd 的对应关系（前驱表里出现 0xFFFFFFFF
            // 说明某个后置槽从未被写入，必须能看到这两张表的实际内容）。
            {
                fprintf(stderr, "[RPLS] ap i=%u rn=%u an=%u:", midI, RemoveNumber, AAddNumber);
                for (midJ = 0; midJ < RemoveNumber && midJ < 16; midJ++)
                    fprintf(stderr, " s%u->a%u", RemoveSlot[midJ], RemoveAddress[midJ]);
                fprintf(stderr, " adds:");
                for (midJ = 0; midJ < AAddNumber && midJ < 16; midJ++)
                    fprintf(stderr, " %u", AAdd[midJ]);
                fputc(10, stderr); fflush(stderr);
            }
        if (RemoveNumber == AAddNumber) {
                for (midJ = 0; midJ < RemoveNumber; midJ++) {
                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), RemoveSlot[midJ] * 2)) = AAdd[midJ];
                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), RemoveSlot[midJ] * 2 + 1)) = midI;
                
                    if (!NullElementSetTest(AAddNode[midJ], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(AAddNode[midJ], AntecedentQuestionOrder), midI * 2 + 1)) = RemoveSlot[midJ];
                    }
                }
            }
            else if (RemoveNumber > AAddNumber) {
                // 槽数守卫：旧序元素数可能比"要减掉的元素数"还少（后置序被
                // 别处压缩过）。无符号相减会下溢成 ~4G，`UIntNewElementOrderFunction`
                // 随即按天文数字分配 -> 抛异常/内存爆掉。
                unsigned int OldEleN3 = GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder));
                unsigned int DropEleN = (RemoveNumber - AAddNumber) * 2;
                if (OldEleN3 < DropEleN) {
                    GetUIntElement(UIntElement) = 0;
                }
                else {
                    GetUIntElement(UIntElement) = OldEleN3 - DropEleN;
                }
                UIntNewElementOrderFunction(UIntElement, NewOrder);

                for (midJ = 0; midJ < AAddNumber; midJ++) {
                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), RemoveSlot[midJ] * 2)) = AAdd[midJ];
                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), RemoveSlot[midJ] * 2 + 1)) = midI;
                    
                    if (!NullElementSetTest(AAddNode[midJ], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(AAddNode[midJ], AntecedentQuestionOrder), midI * 2 + 1)) = RemoveSlot[midJ];
                    }
                }

                // 压缩剩余槽。两处下标语义已改为**槽下标**（原来混用 midJ/2），
                // 且终点必须是「槽数」= 序长/2；原来拿序长（=2×槽数）当终点，
                // 多跑一倍，把 midK 推过容量后写入越界
                // （实测 [RPLX] seh-stage=4 code=0xC0000005）。
                unsigned int Slots = GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder)) / 2;
                for (midJ = RemoveSlot[AAddNumber - 1] + 1, midK = RemoveSlot[AAddNumber - 1] + 1, midL = AAddNumber; midJ < Slots; midJ++) {
                    if (midL < RemoveNumber && midJ == RemoveSlot[midL]) {
                        midL++;
                        continue;
                    }

                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midK * 2)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ * 2));

                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midK * 2 + 1)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ * 2 + 1));

                    midK++;
                }

                for (midJ = 0; midJ < GetEleOrderSize(NewOrder); midJ++) {
                    NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
                    GetUIntElement(GetEleOrder(NewOrder, midJ)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ));
                }

                ReleaseElementFunction(EmptyElement, GetEleOrder(APNode[midI], PostQuestionOrder));
                GetEleOrder(APNode[midI], PostQuestionOrder) &= NewOrder;
            }
            else {
                // `APNode[midI]` 可能不可用：`ap-fallback` 登记的是
                // `ARemove[ai]`，而当 RemoveNumber=0 / 该地址已被替换时，
                // 这里解引用就是 `[RPLX] seh-stage=4 sub=3 code=0xC0000005`——
                // 它把整趟 Replace 打断，于是后面的 `[RMRK]`（消费登记）
                // 永远执行不到，`ARemove` 看起来恒为 0。
                //
                // 不能 `continue`：那会跳过本分支必须完成的状态转移
                //（实测那样比基线更早崩成 `[MF] bad-free /*FOREIGN*/`）。
                // 正确做法是**用一个合法的空上游顶替**，让后续代码照常跑完。
                if (NullElementSetTest(APNode[midI], NullElementSet) ||
                    APNode[midI].KeySpace == nullptr ||
                    GetEleOrderSize(APNode[midI]) <= PostQuestionOrder) {
                    fprintf(stderr, "[RPLS] ap-else-fix i=%u apsz=%u n=%u%c", midI,
                        (unsigned)APNode[midI].Size,
                        (unsigned)GetEleOrderSize(APNode[midI]), 10);
                    fflush(stderr);
                    Element FixU, FixNode;
                    NewUIntElementFunction(EmptyElement, FixU);
                    GetUIntElement(FixU) = 2;
                    UIntNewElementOrderFunction(FixU, FixNode);
                    ReleaseElementFunction(EmptyElement, FixU);
                    if (GetEleOrderSize(FixNode) > PostQuestionOrder) {
                        Element EmptyOrd;
                        NewOrderedPairFunction(EmptyElement, EmptyOrd);
                        GetEleOrder(FixNode, PostQuestionOrder) &= EmptyOrd;
                        ReleaseElementFunction(EmptyElement, EmptyOrd);
                    }
                    ZeroElementFunction(EmptyElement, APNode[midI]);
                    APNode[midI] &= FixNode;
                }
                GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder)) + (AAddNumber - RemoveNumber) * 2;
                UIntNewElementOrderFunction(UIntElement, NewOrder);

                for (midJ = 0; midJ < RemoveNumber; midJ++) {
                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), RemoveSlot[midJ] * 2)) = AAdd[midJ];
                    GetUIntElement(GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), RemoveSlot[midJ] * 2 + 1)) = midI;

                    if (!NullElementSetTest(AAddNode[midJ], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(AAddNode[midJ], AntecedentQuestionOrder), midI * 2 + 1)) = RemoveSlot[midJ];
                    }
                }

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder)); midJ++) {
                    GetEleOrder(NewOrder, midJ) &= GetEleOrder(GetEleOrder(APNode[midI], PostQuestionOrder), midJ);
                }
                // ★ 新槽必须先建成 UInt 元素，但**范围只能是新增那一段**
                //   `[旧元素数, 2×槽数)`，不能从 0 起。
                //
                // `UIntNewElementOrderFunction` 建 NewOrder 时只把每个元素
                // `ZeroElementFunction`（KeySpace=nullptr），并不是合法 UInt；
                // 下面 `GetUIntElement(GetEleOrder(NewOrder, midJ*2)) = ...`
                // 要往元素自己的 KeySpace 里写，没建成 UInt 就是野指针写
                //（实测 `[GV] av=addr=0 write=1` 落在
                //  SolutionReplaceKRSQuestionFlowMapFunction+0x2641 的
                //  `mov dword ptr [rcx],eax`，rcx 正是 null）。
                //
                // 旧写法是 `for (midJ = 0; midJ < GetEleOrderSize(NewOrder)/2; midJ++)`：
                // 上界用的是**槽数**却当元素下标（只覆盖一半新槽），起点却是 0，
                // 于是把上一句刚 `&=` 拷贝进来的**旧后置序前段整体清零**——
                // 数据丢失与新槽未建成两件错事同时发生，而它恰好只在
                // `RemoveNumber < AAddNumber` 时暴露（实测 ParadigmArithStep
                // 子图节点建出来了但结果槽永不写回）。
                {
                    unsigned int OldEleN = GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder));
                    for (midJ = OldEleN; midJ < GetEleOrderSize(NewOrder); midJ++) {
                        NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
                    }
                }
                for (midJ = GetEleOrderSize(GetEleOrder(APNode[midI], PostQuestionOrder)) / 2, midK = RemoveNumber; midJ < GetEleOrderSize(NewOrder) / 2;midJ++, midK++) {
                    GetUIntElement(GetEleOrder(NewOrder, midJ * 2)) = AAdd[midK];
                    GetUIntElement(GetEleOrder(NewOrder, midJ * 2 + 1)) = midI;

                    if (!NullElementSetTest(AAddNode[midK], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(AAddNode[midK], AntecedentQuestionOrder), midI * 2 + 1)) = midJ;
                    }
                }

                ReleaseElementFunction(EmptyElement, GetEleOrder(APNode[midI], PostQuestionOrder));
                GetEleOrder(APNode[midI], PostQuestionOrder) &= NewOrder;
            }
        }

        		SvcDiagF("[RPLS] s=%d\n", 6); fflush(stderr);
for (midI = 0; midI < PANumber; midI++) {

            if (NullElementSetTest(PANode[midI], NullElementSet)) { continue; }
            RemoveNumber = 0;
            for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder)); midJ += 2) {

                Element& _AE3 = GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ);
                if (_AE3.KeySpace == nullptr || _AE3.Size < sizeof(unsigned int)) {
                    SvcDiagF("[RPLS] pa-ante-bad i=%u j=%u sz=%u\n", midI, midJ, GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder))); fflush(stderr);
                    continue;
                }

                for (midK = 0; midK < PRemoveNumber; midK++) {
                    if (GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ)) == PRemove[midK]) {
                        // 同为**槽下标 → Solution_AddNode 序号**（P 侧镜像）。
                        // 地址不连续，不能用 midJ/2。
                        if (RemoveNumber < 64) {
                            RemoveAddress[RemoveNumber] = midK;
                            RemoveSlot[RemoveNumber] = midJ / 2;
                            RemoveNumber++;
                        }
                        break;
                    }
                }

                if (midK == PRemoveNumber) {
                    SvcDiagF("[RPLS] pa-ante-miss i=%u j=%u val=%u prn=%u\n", midI, midJ, GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ)), PRemoveNumber); fflush(stderr);
                    continue;
                }
            }

            if (RemoveNumber == PAddNumber) {
                for (midJ = 0; midJ < RemoveNumber; midJ++) {
                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), RemoveSlot[midJ] * 2)) = PAdd[midJ];
                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), RemoveSlot[midJ] * 2 + 1)) = midI;

                    if (!NullElementSetTest(PAddNode[midJ], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(PAddNode[midJ], PostQuestionOrder), midI * 2 + 1)) = RemoveSlot[midJ];
                    }
                }
            }
            else if (RemoveNumber > PAddNumber) {
                GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder)) - (RemoveNumber - PAddNumber) * 2;
                UIntNewElementOrderFunction(UIntElement, NewOrder);

                for (midJ = 0; midJ < PAddNumber; midJ++) {
                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), RemoveSlot[midJ] * 2)) = PAdd[midJ];
                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), RemoveSlot[midJ] * 2 + 1)) = midI;

                    if (!NullElementSetTest(PAddNode[midJ], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(PAddNode[midJ], PostQuestionOrder), midI * 2 + 1)) = RemoveSlot[midJ];
                    }
                }

                // 同 AP 段：终点必须取「槽数」，不是序长（见上）。
                unsigned int PSlots = GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder)) / 2;
                for (midJ = RemoveSlot[PAddNumber - 1] + 1, midK = RemoveSlot[PAddNumber - 1] + 1, midL = PAddNumber; midJ < PSlots; midJ++) {
                    if (midL < RemoveNumber && midJ == RemoveSlot[midL]) {
                        midL++;
                        continue;
                    }

                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midK * 2)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ * 2));

                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midK * 2 + 1)) =
                        GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ * 2 + 1));

                    midK++;
                }

                for (midJ = 0; midJ < GetEleOrderSize(NewOrder); midJ++) {
                    GetEleOrder(NewOrder, midJ) &= GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ);
                }

                ReleaseElementFunction(EmptyElement, GetEleOrder(PANode[midI], AntecedentQuestionOrder));
                GetEleOrder(PANode[midI], AntecedentQuestionOrder) &= NewOrder;
            }
            else {
                GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder)) + (PAddNumber - RemoveNumber) * 2;
                UIntNewElementOrderFunction(UIntElement, NewOrder);

                for (midJ = 0; midJ < RemoveNumber; midJ++) {
                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), RemoveSlot[midJ] * 2)) = PAdd[midJ];
                    GetUIntElement(GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), RemoveSlot[midJ] * 2 + 1)) = midI;

                    if (!NullElementSetTest(PAddNode[midJ], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(PAddNode[midJ], PostQuestionOrder), midI * 2 + 1)) = RemoveSlot[midJ];
                    }
                }

                for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder)); midJ++) {
                    GetEleOrder(NewOrder, midJ) &= GetEleOrder(GetEleOrder(PANode[midI], AntecedentQuestionOrder), midJ);
                }
                // ★ 同 AP 段：只把**新增那一段**元素建成 UInt，范围
                // `[旧元素数, 2×槽数)`，不能从 0 起（从 0 起会把上一句刚拷贝
                // 进来的旧前驱序前段清零）。P 侧是 AP 侧的镜像，缺陷与后果相同。
                {
                    unsigned int OldEleN2 = GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder));
                    for (midJ = OldEleN2; midJ < GetEleOrderSize(NewOrder); midJ++) {
                        NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
                    }
                }
                for (midJ = GetEleOrderSize(GetEleOrder(PANode[midI], AntecedentQuestionOrder)) / 2, midK = RemoveNumber; midJ < GetEleOrderSize(NewOrder) / 2; midJ++, midK++) {
                    GetUIntElement(GetEleOrder(NewOrder, midJ * 2)) = PAdd[midK];
                    GetUIntElement(GetEleOrder(NewOrder, midJ * 2 + 1)) = midI;

                    if (!NullElementSetTest(PAddNode[midK], NullElementSet)) {
                    	GetUIntElement(GetEleOrder(GetEleOrder(PAddNode[midK], PostQuestionOrder), midI * 2 + 1)) = midJ;
                    }
                }

                ReleaseElementFunction(EmptyElement, GetEleOrder(PANode[midI], AntecedentQuestionOrder));
                GetEleOrder(PANode[midI], AntecedentQuestionOrder) &= NewOrder;
            }
        }

        // 防御：移除/新增地址可能因并发替换或构建异常而失效——
        // 越界、页号超出页序、槽为空者一律跳过，避免解引用悬空页。
        unsigned int QFEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
        unsigned int QFPageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
        unsigned int QFPageNumber = GetEleOrderSize(GetEleOrder(Range, QFM_Order));
        		SvcDiagF("[RPLS] s=%d\n", 7); fflush(stderr);
fprintf(stderr, "[RMV] n=%zu end=%u\n",
            GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode)), QFEnd); fflush(stderr);
        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode)); midI++) {
          try {
            unsigned int Addr = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI));
            if (Addr == UINT_MAX || Addr >= QFEnd ||
                (QFPageSize != 0 && Addr / QFPageSize >= QFPageNumber)) {
                continue;
            }
            Element ChkNode;
            GetUIntElement(UIntElement) = Addr;
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= Range;
            ReadQuestionFlowMapFunction(ParaPair, ChkNode);
            bool ChkEmpty = NullElementSetTest(ChkNode, NullElementSet);
            ZeroElementFunction(EmptyElement, ChkNode);
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            if (ChkEmpty) {
                fprintf(stderr, "[RMV] a=%u skip=empty\n", Addr); fflush(stderr);
                continue;
            }
            bool RmOk = SafeRemoveQFMNode(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), Range);
            fprintf(stderr, "[RMV] a=%u ok=%d\n", Addr, (int)RmOk); fflush(stderr);
          }
          catch (...) {
          }
        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode)); midI++) {
          try {
            unsigned int Addr = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI));
            if (Addr == UINT_MAX || Addr >= QFEnd ||
                (QFPageSize != 0 && Addr / QFPageSize >= QFPageNumber)) {
                continue;
            }
            Element ChkNode;
            GetUIntElement(UIntElement) = Addr;
            GetEleOrder(ParaPair, 0) |= UIntElement;
            GetEleOrder(ParaPair, 1) |= Range;
            ReadQuestionFlowMapFunction(ParaPair, ChkNode);
            bool ChkOk = !NullElementSetTest(ChkNode, NullElementSet) &&
                ElementOrderSetTest(ChkNode, ElementOrderSet) &&
                GetEleOrderSize(ChkNode) > MapInformation;
            ZeroElementFunction(EmptyElement, ChkNode);
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
            ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            if (!ChkOk) {
                continue;
            }
            // Trace every AddNode enqueue attempt.
            {
                Element& AE = GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI);
                Element PN;
                GetEleOrder(ParaPair, 0) |= AE;
                GetEleOrder(ParaPair, 1) |= Range;
                ReadQuestionFlowMapFunction(ParaPair, PN);
                unsigned int AS = NullElementSetTest(PN, NullElementSet) ? 0xFFFFu
                    : (GetUIntElement(GetEleOrder(PN, QuestionNode_Struct::MapActiveState)) & 0x107);
                bool AOk = SafeOrderAddQFM(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), Range);
                ZeroElementFunction(EmptyElement, PN);
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
                static unsigned int s_AddDbg = 0;
                if (s_AddDbg < 12) {
                    s_AddDbg++;
                    // `qf=` 必不可少：本次运行里有**两张** QFM（主引擎图 end=16、
                // 子图 end=10），捕获器只扫自己收到的那张。只打 `a=` 与
                // `st=` 无法判断占位挂进了哪一张，会得出"挂了却扫不到"的
                // 假矛盾。`end=` 用来区分同基址复用的情况。
                fprintf(stderr, "[ADDQ] a=%u st=0x%X ok=%d qf=%p end=%u%c",
                        GetUIntElement(AE), AS, (int)AOk,
                        (void*)GetEleOrder(GetEleOrder(Range, QuestionFlowMap_Struct::QFM_Order), 0).KeySpace,
                        GetUIntElement(GetEleOrder(GetEleOrder(Range, QuestionFlowMap_Struct::QFM_Parameter),
                            QuestionFlowMap_Struct::QFM_End)),
                        10);
                    fflush(stderr);
                }
            }
          }
          catch (...) {
          }
        }

        // 被消费掉的占位地址从此不会再有自己的输出写回，轮次门控里的
        // 「前驱已写回」永久为假，所有以它为图内前驱的下游被拦住。
        // `Solution_RemoveNode` 存的是 Solution 自己的节点序号，**不是**
        // QFM 地址（实测 `[RMRK] rmn=1: 16`，而真正的占位是 a=8）——
        // 必须用解析后的 `ARemove[]`。
        {
            extern void PdZRoundMarkKeyReady(unsigned int Addr);
            extern void PdZMarkConsumed(unsigned int Addr);
            extern void PdZUnmarkConsumed(unsigned int Addr);
            fprintf(stderr, "[RMRK] n=%u:", ARemoveNumber);
            for (midI = 0; midI < ARemoveNumber; midI++) {
                fprintf(stderr, " %u", ARemove[midI]);
                try { PdZRoundMarkKeyReady(ARemove[midI]); } catch (...) {}
                try { PdZMarkConsumed(ARemove[midI]); } catch (...) {}
            }
            // 新注入的活跃节点可能复用此前被消费的空槽地址（如连续子替换复用 a=0）；
            // 必须将该地址从已消费/已写回旁路表中清除，否则下游节点的前驱门控会误判新节点已完结而提前抢跑。
            for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode)); midI++) {
                Element& AE2 = GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI);
                if (AE2.KeySpace != nullptr && AE2.Size >= sizeof(unsigned int)) {
                    unsigned int AddAddr = GetUIntElement(AE2);
                    if (AddAddr != UINT_MAX) {
                        try { PdZUnmarkConsumed(AddAddr); } catch (...) {}
                    }
                }
            }
            fprintf(stderr, "%c", 10);
            fflush(stderr);
        }
        for (midI = 0; midI < ARemoveNumber; midI++) {
            ZeroElementFunction(EmptyElement, ARemoveNode[midI]);
        }
        for (midI = 0; midI < PRemoveNumber; midI++) {
            ZeroElementFunction(EmptyElement, PRemoveNode[midI]);
        }
        for (midI = 0; midI < APNumber; midI++) {
            ZeroElementFunction(EmptyElement, APNode[midI]);
        }
        for (midI = 0; midI < PANumber; midI++) {
            ZeroElementFunction(EmptyElement, PANode[midI]);
        }
        for (midI = 0; midI < AAddNumber; midI++) {
            ZeroElementFunction(EmptyElement, AAddNode[midI]);
        }
        for (midI = 0; midI < PAddNumber; midI++) {
            ZeroElementFunction(EmptyElement, PAddNode[midI]);
        }

        // [PROBE] 部署落点核查：回读注入节点的页内状态与链指针。
        char* DiagEnv = nullptr; size_t DiagEnvLen = 0;
        _dupenv_s(&DiagEnv, &DiagEnvLen, "QA_DIAG");
        if (DiagEnv != nullptr) {
            for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode)); midI++) {
                unsigned int Addr = GetUIntElement(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI));
                Element PB;
                GetUIntElement(UIntElement) = Addr;
                GetEleOrder(ParaPair, 0) |= UIntElement;
                GetEleOrder(ParaPair, 1) |= Range;
                ReadQuestionFlowMapFunction(ParaPair, PB);
                char MIT[64] = {0};
                Element& MIRef = GetEleOrder(PB, MapInformation);
                if (MIRef.KeySpace != nullptr && MIRef.Size != 0) {
                    unsigned int N = MIRef.Size - 1 < 63 ? MIRef.Size - 1 : 63;
                    memcpy(MIT, MIRef.KeySpace, N);
                }
                unsigned int St = NullElementSetTest(PB, NullElementSet) ? 0xFF
                    : (GetUIntElement(GetEleOrder(PB, MapActiveState)) & 0x7);
                printf("[INJ] addr=%u st=%u last=%u next=%u mi=%s\n",
                    Addr, St,
                    GetUIntElement(GetEleOrder(PB, LastAddress)),
                    GetUIntElement(GetEleOrder(PB, NextAddress)), MIT);
                fflush(stdout);
                ZeroElementFunction(EmptyElement, PB);
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
                ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
            }
        }
        free(DiagEnv);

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
        using namespace QuestionNode_Struct;


        Element ParaPair;
        NewOrderedPairFunction(EmptyElement, ParaPair);

        unsigned int midI;

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_LoginElement)); midI += 2) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, Solution_LoginElement), midI);
            GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, Solution_LoginElement), midI + 1);

            bool DoInit = false;
            try {
                bool Logged = GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Login)).MapActive(
                    ParaPair,
                    GetEleOrder(Range, KRSPDZ_EES)
                );
                if (Logged) { DoInit = true; }
                if (!Logged) {
                    // 语境子表缺失（Login 对未注册语境静默 return false）：
                    // 直载部署的引擎 EES 未经挂载期语境登记——就地建
                    // SuperIndexSubEES 语境（仿 BootstrapEnsureInspireContext）
                    // 后重试登录，否则绑定叶 Get 恒抛 OrderOut。
                    using namespace EES_Base_Struct;
                    Element UIntEl;
                    NewUIntElementFunction(EmptyElement, UIntEl);
                    Element SubPrm;
                    NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubPrm);
                    Element SubEle;
                    NewSuperIndexSubEESFunction(SubPrm, SubEle);
                    Element LoginOrd;
                    GetUIntElement(UIntEl) = 3;
                    UIntNewElementOrderFunction(UIntEl, LoginOrd);
                    GetEleOrder(LoginOrd, SubEESSuperIndex) |= GetEleOrder(ParaPair, 0);
                    GetEleOrder(LoginOrd, SubEESEle) &= SubEle;
                    LoginSuperIndexSubEESMapSetFunction(EmptyElement,
                        GetEleOrder(LoginOrd, SubEESMap));
                    LoginSubEESEESFunction(LoginOrd, GetEleOrder(Range, KRSPDZ_EES));
                    ReleaseElementFunction(EmptyElement, LoginOrd);
                    ReleaseElementFunction(EmptyElement, UIntEl);
                    if (GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Login)).MapActive(
                        ParaPair,
                        GetEleOrder(Range, KRSPDZ_EES)
                    )) {
                        DoInit = true;
                    }
                }
            }
            catch (Element&) {
                // 登录失败不致命：项已存在（重复登录）或下游构装会显式
                // 暴露真问题；此处上抛会使 Pending 方案每轮替换中断重试，
                // 形成死循环。吞掉让本 pass 完整走完。
                }
            catch (...) {
            }

            // 初始值：Unlimited 语境项以参数信息自身为键——仅"新登录
            // 成功"（DoInit）的槽 Put 同款元素作初值，字面值叶子
            // （UInt 6、"6+7="）才能被 Occupy+Get 读回；纯输出槽随后
            // 由 Map 覆写。已存在键（Login 抛）跳过分写——并发部署
            // 共享语境槽时，重部署不得覆盖在飞引擎的活值。
            if (DoInit) {
                try {
                    Element PutOrd;
                    Element UIntElP;
                    NewUIntElementFunction(EmptyElement, UIntElP);
                    GetUIntElement(UIntElP) = 3;
                    UIntNewElementOrderFunction(UIntElP, PutOrd);
                    ReleaseElementFunction(EmptyElement, UIntElP);
                    GetEleOrder(PutOrd, 0) |= GetEleOrder(ParaPair, 0);
                    GetEleOrder(PutOrd, 1) |= GetEleOrder(ParaPair, 1);
                    Element InitVal;
                    CopyElementFunction(GetEleOrder(ParaPair, 1), InitVal);
                    GetEleOrder(PutOrd, 2) &= InitVal;
                    PutElementEnvironmentSearcherFunction(PutOrd,
                        GetEleOrder(Range, KRSPDZ_EES));
                    ZeroElementFunction(EmptyElement, GetEleOrder(PutOrd, 0));
                    ZeroElementFunction(EmptyElement, GetEleOrder(PutOrd, 1));
                    ReleaseElementFunction(EmptyElement, PutOrd);
                }
                catch (Element&) {
                }
                catch (...) {
                }
            }

        }

        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_LogoutElement)); midI += 2) {
            GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, Solution_LogoutElement), midI);
            GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, Solution_LogoutElement), midI + 1);


            GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map), KRSPDZ_EES_Logout)).MapActive(
                ParaPair,
                GetEleOrder(Range, KRSPDZ_EES)
            );
        }

        return true;
    }

    Map SolutionLoginOutKRSElementEnvironmentSearcher(&SolutionSet, &KRSPollingDrivenZero, SolutionLoginOutKRSElementEnvironmentSearcherFunction);

    bool SolutionReplaceKRSPollingDrivenFunction(Element& Domain, Element& Range)
    {
        using namespace KRSPollingDrivenZero_Struct;
        using namespace QuestionNode_StateCode;
        using namespace QuestionFlowMap_Struct;
        using namespace QuestionNode_Struct;
        using namespace Solution_Struct;

        SolutionLoginOutKRSElementEnvironmentSearcherFunction(Domain, Range);

        GetUIntElement(GetEleOrder(Domain, SolutionState)) = Solution_Replacing;

        if (!NullElementSetTest(GetEleOrder(Domain, Solution_RemoveNode), NullElementSet) ||
            !NullElementSetTest(GetEleOrder(Domain, Solution_AddNode), NullElementSet)) {
            SolutionReplaceKRSQuestionFlowMapFunction(Domain, GetEleOrder(Range, KRSPDZ_QuestionMap));
            // 被消费掉的占位地址从此不会再有自己的输出写回，`rdy` 永远
            // 为假。若不在替换成功处补一次「已就绪」，所有以它为图内
            // 前驱的下游都会被前驱门控永久拦住——实测 `MathUIntAdd`
            // 建出来后停在链头，`[PRED] a=0 p=8 st=0x2 rdy=0` 每轮重复。

        }

        return true;
    }

    Map SolutionReplaceKRSPollingDriven(&SolutionSet, &KRSPollingDrivenZero, SolutionReplaceKRSPollingDrivenFunction);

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
        SvcDiagF("[SLMLOGIN] End=%u ps=%u osz=%u%c", End, PageSize,
            GetEleOrderSize(GetEleOrder(Range, KRSSolutionOrder)), 10);
        fflush(stderr);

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

        SvcDiagF("[SLMLOGIN] pre-move%c", 10); fflush(stderr);
        GetEleOrder(GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), End / PageSize), End % PageSize) &= Domain;
        SvcDiagF("[SLMLOGIN] moved%c", 10); fflush(stderr);

        GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd))++;
        SvcDiagF("[SLMLOGIN] ret%c", 10); fflush(stderr);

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
        // 槽位与页本体回收：原实现只放 Parameter——整棵槽序
        // （页 × 解法树）在引擎拆除时全部泄漏。逐槽释放解法、
        // 逐页释放页缓冲后再放序本体。
        {
            unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderPageSize));
            unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, KRSSolutionParameter), KRSSolutionOrderEnd));
            for (unsigned int midI = 0; midI < End; midI++) {
                Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
                    Range, KRSSolutionOrder), midI / PageSize), midI % PageSize);
                if (!NullElementSetTest(Slot, NullElementSet)) {
                    ReleaseSolutionFunction(EmptyElement, Slot);
                }
            }
            for (unsigned int midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, KRSSolutionOrder)); midI++) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSSolutionOrder), midI));
            }
            ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSSolutionOrder));
        }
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