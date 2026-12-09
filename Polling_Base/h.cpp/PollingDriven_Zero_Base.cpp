#include"PollingDriven_Zero_Base.h"

#include<atomic>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"PollingDriven_Base.h"
#include"QuestionNode_Base.h"
#include"PDZ_KRS_Pipe.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Math/h.cpp/All_Math.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"

namespace Q_A {

	using namespace PollingDriven_Struct;

	// ── 轮次闸门：一次 step = 一层（2026-11-24）──────────────────────────
	// 语义要求（用户口径）：
	//   · 只有节点被执行完成才算推进一轮；
	//   · 并行节点可以在同一轮内一起完成；
	//   · 串行的两个节点不得在同一轮完成（后继必须留给下一轮）。
	// 实现：step 开始时把"本轮已完成地址"清零；AllotPD（派单工作线程）
	// 派单前检查候选节点的图内前驱是否已在本轮完成——是则本轮跳过
	// （节点留在 Tractable 链，下一次 step 再派）。派发执行完若节点已落定
	// （Processed/Success）立刻登记，使同一次遍历里的串行后继也被挡住。
	// 用固定数组 + 原子计数（不用 STL 容器）：写者是派单线程、读者是 step
	// 线程，容器无法无锁共享；"先写槽位再发布计数"保证读者看到计数时槽位已就绪。
	constexpr unsigned int PDZ_ROUND_CAP = 128;
	std::atomic<unsigned int> gPDZRoundDoneN{ 0 };
	unsigned int gPDZRoundDoneAddr[PDZ_ROUND_CAP] = { 0 };
	// 逐条目「输出已写回 EES」标志：落定时先置 0，
	// 退役 put-back 完成后由 PdZRoundMarkKeyReady 置 1。
	volatile unsigned int gPDZRoundKeyReady[PDZ_ROUND_CAP] = { 0 };
	// 「已写回」地址旁路表：退役写回（PdZRoundMarkKeyReady）**可能早于**
	// 落定登记（PdZRoundAddDone）——两者是两次独立派发
	// （PollingDrivenComplate 与 PollingDrivenMain），先后取决于链的
	// 拓扑。只写 gPDZRoundKeyReady 的话，先到的标记会因为表里还没有
	// 这个地址而被丢弃，于是门控永远读到 rdy=0，下游被无限拦截：
	// 实证 `[GATE] hold a=3 mi=BootstrapBuildKeyedSolution p2=hit1/rdy0`
	// 每轮重复，构建段一次都没跑起来。
	unsigned int gPDZRoundWrittenAddr[PDZ_ROUND_CAP] = { 0 };
	volatile unsigned int gPDZRoundWrittenN = 0;
	std::atomic<unsigned int> gPDZRoundHeld{ 0 };
	std::atomic<unsigned int> gPDZRoundDoneNow{ 0 };

	bool PdZRoundAddDone(unsigned int Addr)
	{
		unsigned int Idx = gPDZRoundDoneN.load();
		if (Idx >= PDZ_ROUND_CAP) return false;
		gPDZRoundDoneAddr[Idx] = Addr;
		// 新条目默认「输出未就绪」：要等这个节点真正退役、
		// 把 Range put-back 到 EES 之后，下游才能读到新值。
		gPDZRoundKeyReady[Idx] = 0;
		gPDZRoundDoneN.store(Idx + 1);
		gPDZRoundDoneNow.fetch_add(1);
		return true;
	}

	// ★ 「剛刚落定」不等于「产出已就绪」：节点被认领并落定时，
	// 它的输出叶还可能被它自己持有（签出中），要等它退役时才 put-back
	// 到 EES。因此门控必须用「那个输出键在 EES 里已非空」作为判据，
	// 而不是「前驱地址出现在本轮完成集合里」。
	// 实测：a=2（生产者）在 a=0（捕获器）已落定后仍读到空 BCR，
	// 因为 BCR 的 128 字节要到 a=0 退役时才写回。
	bool PdZRoundKeyReady(unsigned int PreAddr)
	{
		// 旁路表优先：写回确实发生过就是就绪，与登记先后无关。
		unsigned int WN = gPDZRoundWrittenN;
		for (unsigned int I = 0; I < WN && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundWrittenAddr[I] == PreAddr) return true;
		}
		// 再看该前驱是否在本轮落定集合里；不在则不属于本轮门控范围。
		unsigned int Idx = UINT_MAX;
		unsigned int N = gPDZRoundDoneN.load();
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundDoneAddr[I] == PreAddr) { Idx = I; break; }
		}
		if (Idx == UINT_MAX) return false;
		return gPDZRoundKeyReady[Idx] != 0;
	}

	void PdZRoundMarkKeyReady(unsigned int Addr)
	{
		if (Addr == UINT_MAX) return;
		unsigned int N = gPDZRoundDoneN.load();
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundDoneAddr[I] == Addr) { gPDZRoundKeyReady[I] = 1; }
		}
		// 无论登记是否已存在，都记进旁路表——先写回后登记的顺序下
		// 只有这一份能保住"已就绪"这件事。
		unsigned int WN = gPDZRoundWrittenN;
		unsigned int FreeSlot = UINT_MAX;
		for (unsigned int I = 0; I < WN && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundWrittenAddr[I] == Addr) return;
			if (FreeSlot == UINT_MAX && gPDZRoundWrittenAddr[I] == UINT_MAX) FreeSlot = I;
		}
		if (FreeSlot != UINT_MAX) {
			gPDZRoundWrittenAddr[FreeSlot] = Addr;
		}
		else if (WN < PDZ_ROUND_CAP) {
			gPDZRoundWrittenAddr[WN] = Addr;
			gPDZRoundWrittenN = WN + 1;
		}
	}

	// 已被替换/消费掉的占位地址：它们不再代表任何节点，
	// 但会残留在后建节点的前驱表里。门控必须直接跳过，
	// 否则会去 QFM 里解析一个不存在的槽并抛 C++ 异常
	// （实测 `[PP1] a=0 p=8 hit=0` → `[PDMX] seh code=0xE06D7363`，
	// `MathUIntAdd` 因此每轮派单失败）。
	unsigned int gPDZConsumedAddr[PDZ_ROUND_CAP] = { 0 };
	volatile unsigned int gPDZConsumedN = 0;

	void PdZMarkConsumed(unsigned int Addr)
	{
		if (Addr == UINT_MAX) return;
		unsigned int N = gPDZConsumedN;
		unsigned int FreeSlot = UINT_MAX;
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZConsumedAddr[I] == Addr) return;
			if (FreeSlot == UINT_MAX && gPDZConsumedAddr[I] == UINT_MAX) FreeSlot = I;
		}
		if (FreeSlot != UINT_MAX) {
			gPDZConsumedAddr[FreeSlot] = Addr;
		}
		else if (N < PDZ_ROUND_CAP) {
			gPDZConsumedAddr[N] = Addr;
			gPDZConsumedN = N + 1;
		}
	}

	void PdZUnmarkConsumed(unsigned int Addr)
	{
		if (Addr == UINT_MAX) return;
		unsigned int N = gPDZConsumedN;
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZConsumedAddr[I] == Addr) gPDZConsumedAddr[I] = UINT_MAX;
		}
		unsigned int WN = gPDZRoundWrittenN;
		for (unsigned int I = 0; I < WN && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundWrittenAddr[I] == Addr) gPDZRoundWrittenAddr[I] = UINT_MAX;
		}
		unsigned int DN = gPDZRoundDoneN.load();
		for (unsigned int I = 0; I < DN && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundDoneAddr[I] == Addr) {
				gPDZRoundKeyReady[I] = 0;
				gPDZRoundDoneAddr[I] = UINT_MAX;
			}
		}
	}

	bool PdZIsConsumed(unsigned int Addr)
	{
		if (Addr == UINT_MAX) return false;
		unsigned int N = gPDZConsumedN;
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZConsumedAddr[I] == Addr) return true;
		}
		return false;
	}

	// 本轮被"前驱门控"挡下的节点地址：它们本轮**一次都没跑**，
	// 所以它们的消费者必须一起延后。否则会出现
	//   a=1 被拦（延后）→ a=2 读 a=1 状态仍是 0x2（Tractable）
	//   → 判定"前驱已落定"→ a=2 抢先跑，读到空 BCR
	// （实证 `[GATE] hold a=1 p0=hit1` 与
	//  `[PP1] a=2 p=1 hit=0` 同轮出现）。
	unsigned int gPDZRoundHeldAddr[PDZ_ROUND_CAP] = { 0 };
	volatile unsigned int gPDZRoundHeldN = 0;

	void PdZRoundMarkHeld(unsigned int Addr)
	{
		unsigned int N = gPDZRoundHeldN;
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundHeldAddr[I] == Addr) return;
		}
		if (N < PDZ_ROUND_CAP) {
			gPDZRoundHeldAddr[N] = Addr;
			gPDZRoundHeldN = N + 1;
		}
	}

	bool PdZRoundWasHeld(unsigned int Addr)
	{
		unsigned int N = gPDZRoundHeldN;
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundHeldAddr[I] == Addr) return true;
		}
		return false;
	}

	void PdZRoundClearHeld()
	{
		gPDZRoundHeldN = 0;
	}

	void PdZResetConsumedAll()
	{
		gPDZConsumedN = 0;
		gPDZRoundWrittenN = 0;
		gPDZRoundHeldN = 0;
		gPDZRoundDoneN.store(0);
	}

	bool PdZRoundHit(unsigned int Addr)
	{
		unsigned int N = gPDZRoundDoneN.load();
		for (unsigned int I = 0; I < N && I < PDZ_ROUND_CAP; I++) {
			if (gPDZRoundDoneAddr[I] == Addr) return true;
		}
		return false;
	}

	Element PollingDrivenZero_MapSearcher;

	bool InitializePollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PDZ_MS_Parameter;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element NameTemplate;

		GetUIntElement(UIntElement) = PDZ_MS_MapNumber * 2;
		UIntNewElementOrderFunction(UIntElement, PollingDrivenZero_MapSearcher);

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 28,
			(char*)"PollingDrivenZeroAskReplace", 28);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AskReplace << 1));
		SuperIndexToElementRQFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AskReplace << 1),
			GetEleOrder(PollingDrivenZero_MapSearcher, (PDZ_MS_AskReplace << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);

		GetUIntElement(UIntElement) = 25;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 25,
			(char*)"PollingDrivenZeroReplace", 25);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_Replace << 1));
		SuperIndexToElementRQFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_Replace << 1),
			GetEleOrder(PollingDrivenZero_MapSearcher, (PDZ_MS_Replace << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);
		
		GetUIntElement(UIntElement) = 27;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 27,
			(char*)"PollingDrivenZeroRecyclePD", 27);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_RecyclePD << 1));
		SuperIndexToElementRQFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_RecyclePD << 1),
			GetEleOrder(PollingDrivenZero_MapSearcher, (PDZ_MS_RecyclePD << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);

		GetUIntElement(UIntElement) = 25;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 25,
			(char*)"PollingDrivenZeroAllotPD", 25);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AllotPD << 1));
		SuperIndexToElementRQFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AllotPD << 1),
			GetEleOrder(PollingDrivenZero_MapSearcher, (PDZ_MS_AllotPD << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);

		GetUIntElement(UIntElement) = 22;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 22,
			(char*)"PollingDrivenZeroPush", 22);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_Push << 1));
		SuperIndexToElementRQFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_Push << 1),
			GetEleOrder(PollingDrivenZero_MapSearcher, (PDZ_MS_Push << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);

		GetUIntElement(UIntElement) = 28;
		ResizeElementFunction(UIntElement, NameTemplate);
		memcpy_s(NameTemplate.KeySpace, 28,
			(char*)"PollingDrivenZeroRecycleMap", 28);
		ElementNameToSuperIndexRQFunction(NameTemplate,
			GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_RecycleMap << 1));
		SuperIndexToElementRQFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_RecycleMap << 1),
			GetEleOrder(PollingDrivenZero_MapSearcher, (PDZ_MS_RecycleMap << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, NameTemplate);

		return true;
	}

	Map InitializePollingDrivenZero_MapSearcher(&NullElementSet, &NullElementSet, InitializePollingDrivenZero_MapSearcherFunction);

	bool SelectPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PDZ_MS_Parameter;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= Domain;

		for (unsigned int midI = 0; midI < PDZ_MS_MapNumber; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(PollingDrivenZero_MapSearcher, midI << 1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Range |= GetEleOrder(PollingDrivenZero_MapSearcher, (midI << 1) | 0x1);
				return true;
			}
		}
		return true;
	}

	Map SelectPollingDrivenZero_MapSearcher(&SuperIndexSet, &NullElementSet, SelectPollingDrivenZero_MapSearcherFunction);

	bool InTestPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PDZ_MS_Parameter;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;

		for (unsigned int midI = 0; midI < PDZ_MS_MapNumber; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(PollingDrivenZero_MapSearcher, midI << 1);
			ElementEqualFunction(ParaPair, Range);
			if (GetBoolElement(Range)) {
				return true;
			}
		}
		GetBoolElement(Range) = false;
		return true;
	}

	Map InTestPollingDrivenZero_MapSearcher(&SuperIndexSet, &BoolSet, InTestPollingDrivenZero_MapSearcherFunction);

	bool ReleasePollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PDZ_MS_Parameter;
		unsigned int midI;
		for (midI = 0; midI < PDZ_MS_MapNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(PollingDrivenZero_MapSearcher, midI << 1));
		}
		ReleaseElementFunction(EmptyElement, PollingDrivenZero_MapSearcher);
		return true;
	}

	Map ReleasePollingDrivenZero_MapSearcher(&NullElementSet, &UniversalSet, ReleasePollingDrivenZero_MapSearcherFunction);

	using namespace PollingDrivenZero_Struct;

	using namespace PDZRecursionStateCode;

	bool PollingDrivenZeroTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 8) {
				return true;
			}
		}
		return false;
	}

	Set PollingDrivenZero(EmptyElement, PollingDrivenZeroTest);

	bool NewPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = PDZ_OrderNumber;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDZ_ActiveMap));

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDZ_RecursionOrder));

		NewUIntElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDZ_Map));

		return true;
	}

	Map NewPollingDrivenZero(&NullElementSet, &NullElementSet, NewPollingDrivenZeroFunction);

	bool SetPollingDrivenZeroQuestionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, PDZ_QuestionMap), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PDZ_QuestionMap) &= Domain;

		return true;
	}

	Map SetPollingDrivenZeroQuestionMap(&QuestionFlowMap, &PollingDrivenZero, SetPollingDrivenZeroQuestionMapFunction);

	bool SetPollingDrivenZeroPDZ_KRS_PipeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, PDZ_KRS_Pipeline), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, PDZ_KRS_Pipeline) |= Domain;
		return true;
	}

	Map SetPollingDrivenZeroPDZ_KRS_Pipe(&PDZ_KRS_Pipe, &PollingDrivenZero, SetPollingDrivenZeroPDZ_KRS_PipeFunction);

	bool SetPollingDrivenZeroEESFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, PDZ_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PDZ_EES) &= GetEleOrder(Domain, 0);

		GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_EES_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetPollingDrivenZeroEES(&OrderedPairSet, &PollingDrivenZero, SetPollingDrivenZeroEESFunction);

	bool SetPollingDrivenZeroUniversalMapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetEleOrder(Range, PDZ_UMapSet) |= Domain;

		return true;
	}

	Map SetPollingDrivenZeroUniversalMapSearcher(&UniversalMapSearcherOrder, &PollingDrivenZero, SetPollingDrivenZeroUniversalMapSearcherFunction);

	bool SetPollingDrivenZeroPrivateMapSearcherFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetEleOrder(Range, PDZ_PMapSet) |= Domain;

		return true;
	}

	Map SetPollingDrivenZeroPrivateMapSearcher(&UniversalSet, &PollingDrivenZero, SetPollingDrivenZeroPrivateMapSearcherFunction);

	bool SetPollingDrivenZeroRecursionQuestionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph) &= Domain;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = 0;

		return true;
	}

	Map SetPollingDrivenZeroRecursionQuestionMap(&QuestionFlowMap, &PollingDrivenZero, SetPollingDrivenZeroRecursionQuestionMapFunction);

	bool InitializePollingDrivenRecursionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return true;
	}

	Map InitializePollingDrivenRecursionMap(&NullElementSet, &PollingDrivenZero, InitializePollingDrivenRecursionMapFunction);

	Map RecursionPollingDrivenMap(&NullElementSet, &NullElementSet, EmptyMapFunction);

	bool ReleasePollingDrivenRecursionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return true;
	}

	Map ReleasePollingDrivenRecursionMap(&NullElementSet, &PollingDrivenZero, ReleasePollingDrivenRecursionMapFunction);

	bool PDZConstructMapDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace RQNCMDPD_Domain;

		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParameterElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParameterElement);

		GetEleOrder(ParameterElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParameterElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PDZ_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(ParameterElement, EESParameter));

		GetEleOrder(ParameterElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_Get);
		GetEleOrder(ParameterElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParameterElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		return true;
	}

	Map PDZConstructMapDomain(&OrderedPairSet, &NullElementSet, PDZConstructMapDomainFunction);

	bool PDZSelectMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		SelectPollingDrivenZero_MapSearcherFunction(GetEleOrder(Domain, 0), Range);

		return true;
	}

	Map PDZSelectMap(&OrderedPairSet, & NullElementSet, PDZSelectMapFunction);

	bool PDZDestructMapDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace RQNCMDPD_Domain;

		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParameterElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParameterElement);

		GetEleOrder(ParameterElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParameterElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PDZ_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(ParameterElement, EESParameter));

		GetEleOrder(ParameterElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_Put);
		GetEleOrder(ParameterElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDZ_Map), PDZ_EES_Map), PDZ_EES_RelieveOccupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(ParameterElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterElement, DomainUInt));

		return true;
	}

	Map PDZDestructMapDomain(&OrderedPairSet, &ElementOrderSet, PDZDestructMapDomainFunction);

	bool PollingDrivenZeroActiveFunction(Element& Domain, Element& Range)
	{
		// Entry fingerprint: with this the difference between "the dispatch
		// phase never ran" and "it ran and skipped every node" is one line.
		{
			static unsigned int s_Ent = 0;
			if (s_Ent < 20) {
				s_Ent++;
				fprintf(stderr, "[PDENT] active enter%c", 10);
				fflush(stderr);
			}
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ActiveNode;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph);

		FirstTractableQuestionFlowMapFunction(*PDZQFMMap, NodeAddress);

		// Fingerprint: a node can sit on the tractable chain for ever while the
		// head pointer keeps naming it. That happens when the loop reads the
		// node, sees a state other than QN_Tractable, and advances - so both
		// the head address and the state actually observed have to be logged.
		{
			static unsigned int s_Disp = 0;
			unsigned int Head0 = GetUIntElement(NodeAddress);
			if (s_Disp < 40) {
				s_Disp++;
				fprintf(stderr, "[DISP] head=%u%c", Head0, 10);
				fflush(stderr);
			}
		}

		while(1){
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, ActiveNode);

			{
				static unsigned int s_Disp2 = 0;
				if (s_Disp2 < 40) {
					s_Disp2++;
					unsigned int St0 = NullElementSetTest(ActiveNode, NullElementSet) ?
						0xDEAD : GetUIntElement(GetEleOrder(ActiveNode, MapActiveState));
					fprintf(stderr, "[DISP] cur=%u st=0x%X null=%d next=%u%c",
						GetUIntElement(NodeAddress), St0,
						NullElementSetTest(ActiveNode, NullElementSet) ? 1 : 0,
						GetUIntElement(CycleNextAddress), 10);
					fflush(stderr);
				}
			}
			if ((GetUIntElement(GetEleOrder(ActiveNode, MapActiveState)) & 0x7) == QN_Tractable) {
				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, ActiveNode);

				GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 0) |= EmptyElement;

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, MapInformation);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZSelectMapFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 2));

				GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 1) |= Range;

				try {
					ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, PDZ_ActiveMap));
				}
				catch (Element& ExcElement) {

				}

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, DomainTree);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZDestructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 0));

				GetEleOrder(ParaPair, 0) |= GetEleOrder(ActiveNode, RangeTree);
				GetEleOrder(ParaPair, 1) |= Range;
				PDZDestructMapDomainFunction(ParaPair, GetEleOrder(GetEleOrder(Range, PDZ_ActiveMap), 1));

				GetUIntElement(UIntElement) = QN_Success;
				SetQuestionNodeStateFunction(UIntElement, ActiveNode);
			}

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetUIntElement(NodeAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map PollingDrivenZeroActive(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroActiveFunction);

	bool PollingDrivenZeroReplaceTractableFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_StateCode;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		Element ZeroElement;

		Element PendingAddress;
		NewUIntElementFunction(EmptyElement, PendingAddress);
		Element TractableAddress;
		NewUIntElementFunction(EmptyElement, TractableAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		unsigned int NodeLastAddress;
		unsigned int NodeNextAddress;

		Element PDZQNElement;
		Element PDZMapSuperIndex;
		Element PDZMap;

		Element TractableElement;
		Element PendingElement;

		Element* PDZQFMMap;
		PDZQFMMap = &GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph);

		FirstPendingQuestionFlowMapFunction(*PDZQFMMap, PendingAddress);

		while (1) {
			if (GetUIntElement(PendingAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= PendingAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= PendingAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, PDZQNElement);

			unsigned int UIntTest = GetUIntElement(PendingAddress);

			PDZMapSuperIndex |= GetEleOrder(PDZQNElement, MapInformation);
			SelectPollingDrivenZero_MapSearcherFunction(PDZMapSuperIndex, PDZMap);

			if (!NullElementSetTest(PDZMap, NullElementSet)) {
				NodeLastAddress = GetUIntElement(GetEleOrder(PDZQNElement, LastAddress));
				NodeNextAddress = GetUIntElement(GetEleOrder(PDZQNElement, NextAddress));
				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeNextAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, PendingElement);
					GetUIntElement(GetEleOrder(PendingElement, NextAddress)) = NodeNextAddress;
					ZeroElementFunction(EmptyElement, PendingElement);
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingF)) = NodeNextAddress;
				}
				if (NodeNextAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, PendingElement);
					GetUIntElement(GetEleOrder(PendingElement, LastAddress)) = NodeLastAddress;
					ZeroElementFunction(EmptyElement, PendingElement);
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
				}

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE));
				if (NodeLastAddress == UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE))
						= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableF))
						= GetUIntElement(PendingAddress);
					GetUIntElement(GetEleOrder(PDZQNElement, LastAddress))
						= GetUIntElement(GetEleOrder(PDZQNElement, NextAddress))
						= UINT_MAX;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(PendingAddress);
					
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, TractableElement);

					GetUIntElement(GetEleOrder(TractableElement, NextAddress)) = GetUIntElement(PendingAddress);

					ZeroElementFunction(EmptyElement, TractableElement);

					GetUIntElement(GetEleOrder(PDZQNElement, LastAddress)) = NodeLastAddress;
				}

				GetUIntElement(UIntElement) = QN_Tractable;
				SetQuestionNodeStateFunction(UIntElement, PDZQNElement);
			}

			GetUIntElement(PendingAddress) = GetUIntElement(CycleNextAddress);

			ZeroElementFunction(EmptyElement, PDZQNElement);
			ZeroElementFunction(EmptyElement, PDZMapSuperIndex);
			ZeroElementFunction(EmptyElement, PDZMap);
		}

		return true;
	}

	Map PollingDrivenZeroReplaceTractable(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroReplaceTractableFunction);;

	bool PollingDrivenZeroReplacePendingFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace PDZRecursionStateCode;
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace PDZ_MS_Parameter;

		unsigned int midI;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ZeroElement;

		Element PendingAddress;
		NewUIntElementFunction(EmptyElement, PendingAddress);
		Element ExpandAddress;
		NewUIntElementFunction(EmptyElement, ExpandAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);
		Element PendingSuperIndex;

		unsigned int NodeLastAddress;
		unsigned int NodeNextAddress;
		unsigned int NodeAntecedentAddress;
		unsigned int NodeAntePostIndex;

		Element PDZRElement;
		Element PendingElement;
		Element UntractableElement;

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph);

		FirstPendingQuestionFlowMapFunction(*PDZQFMMap, PendingAddress);

		while (1) {
			if (GetUIntElement(PendingAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= PendingAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= PendingAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, PDZRElement);

			PendingSuperIndex |= GetEleOrder(PDZRElement, MapInformation);
			PDZRecursionSuperIndexTestFunction(PendingSuperIndex, BoolElement);
			ZeroElementFunction(EmptyElement, PendingSuperIndex);

			if (GetBoolElement(BoolElement)) {
				NodeLastAddress = GetUIntElement(GetEleOrder(PDZRElement, LastAddress));
				NodeNextAddress = GetUIntElement(GetEleOrder(PDZRElement, NextAddress));
				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, PendingElement);
					GetUIntElement(GetEleOrder(PendingElement, NextAddress)) = NodeNextAddress;
					ZeroElementFunction(EmptyElement, PendingElement);
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingF)) = NodeNextAddress;
				}
				if (NodeNextAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeNextAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, PendingElement);
					GetUIntElement(GetEleOrder(PendingElement, LastAddress)) = NodeLastAddress;
					ZeroElementFunction(EmptyElement, PendingElement);
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
				}

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE));
				if (NodeLastAddress == UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE))
						= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF))
						= GetUIntElement(PendingAddress);
					GetUIntElement(GetEleOrder(PDZRElement, LastAddress))
						= GetUIntElement(GetEleOrder(PDZRElement, NextAddress))
						= UINT_MAX;
				}
				else {
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, UntractableElement);
					GetUIntElement(GetEleOrder(UntractableElement, NextAddress)) = GetUIntElement(PendingAddress);
					ZeroElementFunction(EmptyElement, UntractableElement);

					GetUIntElement(GetEleOrder(PDZRElement, LastAddress)) = NodeLastAddress;
					GetUIntElement(GetEleOrder(PDZRElement, NextAddress)) = UINT_MAX;

					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(PendingAddress);
				}

				GetUIntElement(UIntElement) = QN_Untractable;
				SetQuestionNodeStateFunction(UIntElement, PDZRElement);

				NewQuestionNodeFunction(EmptyElement, PendingElement);

				switch (GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState))) {
				case PDZ_AskReplace:
					CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AskReplace << 1),
						GetEleOrder(PendingElement, MapInformation));
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZ_Replace;
					break;
				case PDZ_Replace:
					CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_Replace << 1),
						GetEleOrder(PendingElement, MapInformation));
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZ_RecyclePD;
					break;
				case PDZ_RecyclePD:
					CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_RecyclePD << 1),
						GetEleOrder(PendingElement, MapInformation));
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZ_NewPD;
					break;
				case PDZ_NewPD:
					CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AllotPD << 1),
						GetEleOrder(PendingElement, MapInformation));
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZ_Push;
					break;
				case PDZ_Push:
					CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_Push << 1),
						GetEleOrder(PendingElement, MapInformation));
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZ_RecycleMap;
					break;
				case PDZ_RecycleMap:
					CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_RecycleMap << 1),
						GetEleOrder(PendingElement, MapInformation));
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) = PDZ_AskReplace;
					break;
				}

				PDZExpandCallerId = 3;
				ExpandQuestionFlowMapFunction(*PDZQFMMap, ExpandAddress);

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE));
				if (NodeLastAddress == UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE))
						= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingF))
						= GetUIntElement(ExpandAddress);
					GetUIntElement(GetEleOrder(PendingElement, LastAddress))
						= GetUIntElement(GetEleOrder(PendingElement, NextAddress))
						= UINT_MAX;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE))
						= GetUIntElement(ExpandAddress);
					GetUIntElement(GetEleOrder(PendingElement, LastAddress)) = NodeLastAddress;
					GetUIntElement(GetEleOrder(PendingElement, NextAddress)) = UINT_MAX;

					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);

					ZeroElementFunction(EmptyElement, ZeroElement);
				}

				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, ZeroElement);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ZeroElement, 0));
				NewUIntElementFunction(EmptyElement, GetEleOrder(ZeroElement, 1));

				GetUIntElement(GetEleOrder(ZeroElement, 0)) = GetUIntElement(PendingAddress);
				GetUIntElement(GetEleOrder(ZeroElement, 1)) = 0;

				SetQuestionNodePostFunction(ZeroElement, PendingElement);

				GetQuestionNodeAntecedentFunction(PDZRElement, ZeroElement);
				SetQuestionNodeAntecedentFunction(ZeroElement, PendingElement);

				GetUIntElement(UIntElement) = 2; 
				UIntNewElementOrderFunction(UIntElement, ZeroElement);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ZeroElement, 0));
				NewUIntElementFunction(EmptyElement, GetEleOrder(ZeroElement, 1));

				GetUIntElement(GetEleOrder(ZeroElement, 0)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(ZeroElement, 1)) = 0;

				SetQuestionNodeAntecedentFunction(ZeroElement, PDZRElement);

				for (midI = 0; midI < GetEleOrderSize(GetEleOrder(PendingElement, AntecedentQuestionOrder)); midI += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(PendingElement, AntecedentQuestionOrder), midI), NullElementSet)) {
						continue;
					}
					
					NodeAntecedentAddress = GetUIntElement(GetEleOrder(GetEleOrder(PendingElement, AntecedentQuestionOrder), midI));
					NodeAntePostIndex = GetUIntElement(GetEleOrder(GetEleOrder(PendingElement, AntecedentQuestionOrder), midI | 0x1));
					
					GetUIntElement(UIntElement) = NodeAntecedentAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

					GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), NodeAntePostIndex))
						= GetUIntElement(ExpandAddress);

					ZeroElementFunction(EmptyElement, ZeroElement);
				}

				GetEleOrder(ParaPair, 0) |= ExpandAddress;
				GetEleOrder(ParaPair, 1) &= PendingElement;
				PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

				ZeroElementFunction(EmptyElement, PDZRElement);
			}

			GetUIntElement(PendingAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map PollingDrivenZeroReplacePending(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroReplacePendingFunction);

	bool PollingDrivenZeroRecursionReplaceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace PDZ_MS_Parameter;

		if (GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) == PDZ_End) {
			return true;
		}

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph);

		unsigned int APIndex;
		unsigned int NodeNextAddress, NodeLastAddress;

		FirstPendingQuestionFlowMapFunction(*PDZQFMMap, CycleAddress);

		Element PendingNode;
		Element ExpandNode;
		Element ZeroElement;

		Element ExpandAddress;
		NewUIntElementFunction(EmptyElement, ExpandAddress);
		Element LastExpandAddress;
		NewUIntElementFunction(EmptyElement, LastExpandAddress);

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, PendingNode);
			if ((GetUIntElement(GetEleOrder(PendingNode, MapActiveState)) & 0x100) == 0x100) {
				ZeroElementFunction(EmptyElement, PendingNode);
				GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
				continue;
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(PendingNode, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(PendingNode, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingF)) = NodeNextAddress;
			}
			if (NodeNextAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeNextAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
			}
			
			NewQuestionNodeFunction(EmptyElement, ExpandNode);
			PDZExpandCallerId = 4;
			ExpandQuestionFlowMapFunction(*PDZQFMMap, ExpandAddress);

			GetEleOrder(ExpandNode, AntecedentQuestionOrder) &= GetEleOrder(PendingNode, AntecedentQuestionOrder);
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ExpandNode, AntecedentQuestionOrder)); midI+=2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), midI), NullElementSet)) {
					continue;
				}
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), midI));
				APIndex = GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), midI | 0x1));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), APIndex << 1)) = GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
			}

			GetUIntElement(UIntElement) = QN_Tractable;
			SetQuestionNodeStateFunction(UIntElement, ExpandNode);

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(ExpandNode, LastAddress)) = NodeLastAddress;
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableE))
					= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableF))
					= GetUIntElement(ExpandAddress);
			}

			CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, PDZ_MS_AskReplace << 1),
				GetEleOrder(ExpandNode, MapInformation));

			GetEleOrder(ParaPair, 0) |= ExpandAddress;
			GetEleOrder(ParaPair, 1) &= ExpandNode;
			PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

			GetUIntElement(LastExpandAddress) = GetUIntElement(ExpandAddress);

			for (midI = 1; midI < PDZ_MS_MapNumber; midI++) {
				NewQuestionNodeFunction(EmptyElement, ExpandNode);
				PDZExpandCallerId = 5;
				ExpandQuestionFlowMapFunction(*PDZQFMMap, ExpandAddress);

				GetEleOrder(ParaPair, 0) |= LastExpandAddress;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(ZeroElement, PostQuestionOrder));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1));
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1)) = 0;
				ZeroElementFunction(EmptyElement, ZeroElement);

				UIntNewElementOrderFunction(UIntElement, GetEleOrder(ExpandNode, AntecedentQuestionOrder));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 0));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 1));
				GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 0)) = GetUIntElement(LastExpandAddress);
				GetUIntElement(GetEleOrder(GetEleOrder(ExpandNode, AntecedentQuestionOrder), 1)) = 0;

				CopyElementFunction(GetEleOrder(PollingDrivenZero_MapSearcher, midI << 1),
					GetEleOrder(ExpandNode, MapInformation));

				GetUIntElement(UIntElement) = QN_TraUntractable;
				SetQuestionNodeStateFunction(UIntElement, ExpandNode);

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE));
				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);
					ZeroElementFunction(EmptyElement, ZeroElement);
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(ExpandAddress);
					GetUIntElement(GetEleOrder(ExpandNode, LastAddress)) = NodeLastAddress;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE))
						= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF))
						= GetUIntElement(ExpandAddress);
				}

				GetEleOrder(ParaPair, 0) |= ExpandAddress;
				GetEleOrder(ParaPair, 1) &= ExpandNode;
				PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

				GetUIntElement(LastExpandAddress) = GetUIntElement(ExpandAddress);
			}
			
			GetEleOrder(ParaPair, 0) |= LastExpandAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(ZeroElement, PostQuestionOrder));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1));
			GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 0)) = GetUIntElement(CycleAddress);
			GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), 1)) = 0;
			ZeroElementFunction(EmptyElement, ZeroElement);

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(PendingNode, AntecedentQuestionOrder));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 0));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 1));
			GetUIntElement(GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 0)) = GetUIntElement(LastExpandAddress);
			GetUIntElement(GetEleOrder(GetEleOrder(PendingNode, AntecedentQuestionOrder), 1)) = 0;

			GetUIntElement(UIntElement) = QN_Untractable;
			SetQuestionNodeStateFunction(UIntElement, PendingNode);

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(CycleAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(CycleAddress);
				GetUIntElement(GetEleOrder(PendingNode, LastAddress)) = NodeLastAddress;
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableE))
					= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF))
					= GetUIntElement(CycleAddress);
			}

			ZeroElementFunction(EmptyElement, PendingNode);

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);

		}

		return true;
	}

	Map PollingDrivenZeroRecursionReplace(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroRecursionReplaceFunction);

	bool PollingDrivenZeroRecursionPushFunction(Element& Domain, Element& Range)
	{
		{
			static unsigned int s = 0;
			if (s < 8) { s++; fprintf(stderr, "[ENTRY3] RecursionPush%c", 10); fflush(stderr); }
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		// Push back-pushes the RECURSION graph and nothing else. That graph is
		// the zero-polling machine's own working map: its sub-image replacement
		// is driven entirely by the machine's main loop, and no caller is
		// supposed to move it onto another map. An earlier change rebind-ed it
		// to PDZ_QuestionMap whenever the two pointers differed, which made the
		// pump back-push the business graph and left the recursion graph stale -
		// the machine then never re-entered its own phases.
		//
		// The business graph is reached through PDZ_QuestionMap (AllotPD /
		// PushBack read it directly); the recursion graph stays where the engine
		// construction put it.
		return BackPushQuestionFlowMapFunction(EmptyElement,
			GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph));
	}

	Map PollingDrivenZeroRecursionPush(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroRecursionPushFunction);

	bool PollingDrivenZeroRecursionRecycleFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;

		if (GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) == PDZ_End) {
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ProcessedAddress;
		NewUIntElementFunction(EmptyElement, ProcessedAddress);
		Element ProcessedElement;
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		unsigned int midI;
		unsigned int BackIndex;

		Element ZeroElement;

		Element* PDZQFMMap = &GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionGraph);

		FirstProcessedQuestionFlowMapFunction(*PDZQFMMap, ProcessedAddress);

		while (1) {
			unsigned int UIntTest = GetUIntElement(ProcessedAddress);

			if (GetUIntElement(ProcessedAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= ProcessedAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= ProcessedAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, ProcessedElement);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ProcessedElement, PostQuestionOrder)); midI += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ProcessedElement, PostQuestionOrder), midI), NullElementSet)) {
					continue;
				}
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedElement, PostQuestionOrder), midI));
				BackIndex = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedElement, PostQuestionOrder), midI | 0x1)) << 1;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), BackIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), BackIndex | 0x1));
				ZeroElementFunction(EmptyElement, ZeroElement);
			}

			RemoveQuestionFlowMapNodeFunction(ProcessedAddress, *PDZQFMMap);
			ZeroElementFunction(EmptyElement, ProcessedElement);

			GetUIntElement(ProcessedAddress) = GetUIntElement(CycleNextAddress);
		}

		GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF))
			= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedE))
			= UINT_MAX;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End));
		unsigned int LazyNumber = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_LazyNumber));

		if (End == LazyNumber) {
			return true;
		}
		// 期二：QFM 碎片整理在飞门控——defrag 重排节点地址，
		// PD 元素持有的节点视图（PD_QuestionNode 共享 KeySpace）
		// 即刻悬垂；仅在全局无在飞执行时整理。
		if (End / (End - LazyNumber) > 10 &&
			QuestionFlowExecInFlight(EmptyElement) == 0) {
			DefragmentQuestionFlowMapFunction(EmptyElement, *PDZQFMMap);
		}

		return true;
	}

	Map PollingDrivenZeroRecursionRecycle(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroRecursionRecycleFunction);

	bool PollingDrivenZeroMainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int TurnNumber = 0;

		while (1) {
			{
				static unsigned int s_Trn = 0;
				if (s_Trn < 12) {
					s_Trn++;
					fprintf(stderr, "[PDTRN] turn=%u end=%u trF=%u%c", TurnNumber,
						GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder),
							PDZ_RecursionGraph).KeySpace != nullptr ?
							GetEleOrder(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder),
								PDZ_RecursionGraph), 1) : EmptyElement), 0u, 10);
					fflush(stderr);
				}
			}
			PollingDrivenZeroRecursionReplaceFunction(EmptyElement, Range);
			PollingDrivenZeroActiveFunction(EmptyElement, Range);
			PollingDrivenZeroRecursionPushFunction(EmptyElement, Range);
			PollingDrivenZeroRecursionRecycleFunction(EmptyElement, Range);

			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState)) == PDZ_End) {
				//break;
			}

			TurnNumber++;
		}

		return true;
	}

	Map PollingDrivenZeroMain(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroMainFunction);

	bool PollingDrivenZeroLogInOutFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_ReplacePackage;

		unsigned int midI;

		Element* OrderOrder = &GetEleOrder(Domain, Package_LoginElement);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI++) {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_EES_Map), PDZ_EES_Login)).MapActive(
				GetEleOrder(*OrderOrder, midI),
				GetEleOrder(Range, PDZ_EES)
			);
		}

		OrderOrder = &GetEleOrder(Domain, Package_LogoutElement);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI++) {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_EES_Map), PDZ_EES_Logout)).MapActive(
				GetEleOrder(*OrderOrder, midI),
				GetEleOrder(Range, PDZ_EES)
			);
		}

		return true;
	}

	Map PollingDrivenZeroLogInOut(&QuestionFlowMapReplacePackage, &PollingDrivenZero, PollingDrivenZeroLogInOutFunction);

	bool PollingDrivenZeroAskReplaceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PDZ_KRS_Pipe_Struct;

		if (NullElementSetTest(GetEleOrder(GetEleOrder(Range, PDZ_KRS_Pipeline), PDZ_KRS_Pipe_Request), NullElementSet) ||
			NullElementSetTest(GetEleOrder(GetEleOrder(Range, PDZ_KRS_Pipeline), PDZ_KRS_Pipe_OrderPackage), NullElementSet)) {
			GetEleOrder(GetEleOrder(Range, PDZ_KRS_Pipeline), PDZ_KRS_Pipe_Request) |= GetEleOrder(Range, PDZ_QuestionMap);
		}
		return true;
	}

	Map PollingDrivenZeroAskReplace(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroAskReplaceFunction);

	bool PollingDrivenZeroReplaceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace PDZ_KRS_Pipe_Struct;
		using namespace QuestionFlowMap_ReplacePackage;

		Element* PackageElement = &GetEleOrder(GetEleOrder(Range, PDZ_KRS_Pipeline), PDZ_KRS_Pipe_OrderPackage);
		if (NullElementSetTest(*PackageElement, NullElementSet)) {
			return true;
		}

		ReplaceQuestionFlowMapFunction(*PackageElement, GetEleOrder(Range, PDZ_QuestionMap));

		PollingDrivenZeroLogInOutFunction(*PackageElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(*PackageElement, Package_LoginElement));
		ReleaseElementFunction(EmptyElement, GetEleOrder(*PackageElement, Package_LogoutElement));

		ReleaseElementFunction(EmptyElement, *PackageElement);

		return true;
	}

	Map PollingDrivenZeroReplace(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroReplaceFunction);

	bool PollingDrivenZeroRecyclePDFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		unsigned int midI, midJ;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ZeroElement;

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, PDZ_PDOrder)); midI++) {
			PollingDrivenComplateTestFunction(GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midI), BoolElement);

			if (GetBoolElement(BoolElement)) {
				PollingDrivenComplateFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midI));

				GetUIntElement(UIntElement) = QN_Success;
				SetQuestionNodeStateFunction(UIntElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midI), PD_QuestionNode));

				ReleasePollingDrivenFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midI));

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, PDZ_PDOrder)) - 1;
				UIntNewElementOrderFunction(UIntElement, ZeroElement);
				for (midJ = 0; midJ < midI; midJ++) {
					GetEleOrder(ZeroElement, midJ) &= GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midJ);
				}
				for (midJ++; midJ < GetEleOrderSize(GetEleOrder(Range, PDZ_PDOrder)); midJ++) {
					GetEleOrder(ZeroElement, midJ - 1) &= GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midJ);
				}
				
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_PDOrder));
				GetEleOrder(Range, PDZ_PDOrder) &= ZeroElement;
				midI--;
			}
		}

		return true;
	}

	Map PollingDrivenZeroRecyclePD(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroRecyclePDFunction);

	bool PollingDrivenZeroAllotPDFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* PDZQFMMap = &GetEleOrder(Range, PDZ_QuestionMap);

		Element TractableAddress;
		NewUIntElementFunction(EmptyElement, TractableAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element TractableNode;
		Element ZeroElement;
		Element PDElement;

		FirstTractableQuestionFlowMapFunction(*PDZQFMMap, TractableAddress);

		while (1) {
			if (GetUIntElement(TractableAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= TractableAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= TractableAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, TractableNode);

			if ((GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & 0x7) == QN_Tractable) {

				// ── 轮次闸门 ──────────────────────────────────────────────
				// 本轮已经完成的节点若出现在本节点的图内前驱里，说明它是
				// 串行后继：本轮不许执行，留在 Tractable 链等下一轮
				// （并行节点前驱不在集合里，照常同轮完成）。
				if (gPDZRoundDoneN.load() != 0 &&
					ElementOrderSetTest(GetEleOrder(TractableNode, AntecedentQuestionOrder),
						ElementOrderSet)) {
					Element& RAnte = GetEleOrder(TractableNode, AntecedentQuestionOrder);
					bool RBlocked = false;
					for (unsigned int RA = 0; RA + 1 < GetEleOrderSize(RAnte); RA += 2) {
						Element& RAE = GetEleOrder(RAnte, RA);
						if (NullElementSetTest(RAE, NullElementSet)) continue;
						if (RAE.KeySpace == nullptr || RAE.Size < sizeof(unsigned int)) continue;
						if (PdZRoundHit(GetUIntElement(RAE))) {
							RBlocked = true;
							break;
						}
					}
					if (RBlocked) {
						gPDZRoundHeld.fetch_add(1);
						ZeroElementFunction(EmptyElement, TractableNode);
						GetUIntElement(TractableAddress) = GetUIntElement(CycleNextAddress);
						continue;
					}
				}

				// 静默栅：与 KRS 版一致——静默后仅白名单基础设施节点派发。
				if (QuestionFlowQuiesced(Range) &&
					!QuestionFlowQuiesceBypass(GetEleOrder(TractableNode, MapInformation))) {
					QuestionFlowQuiesceClear(Range);
				}
				unsigned int DAddr = GetUIntElement(TractableAddress);
				GetUIntElement(UIntElement) = QN_Wait;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);

				NewPollingDrivenFunction(EmptyElement, PDElement);

				SetQuestionNodePollingDrivenFunction(TractableNode, PDElement);

				GetEleOrder(PDElement, PD_EES) |= GetEleOrder(Range, PDZ_EES);
				GetEleOrder(PDElement, PD_UMapSet) |= GetEleOrder(Range, PDZ_UMapSet);
				GetEleOrder(PDElement, PD_PMapSet) |= GetEleOrder(Range, PDZ_PMapSet);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_EES_Map) |= GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_EES_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_Thread_Map) |= GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_Thread_Map);
				GetEleOrder(GetEleOrder(PDElement, PD_Map), PD_PMapSet_Map) |= GetEleOrder(GetEleOrder(Range, PDZ_Map), PDZ_PMapSet_Map);

				PollingDrivenMainFunction(EmptyElement, PDElement);

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, PDZ_PDOrder)) + 1;
				UIntNewElementOrderFunction(UIntElement, ZeroElement);
				for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, PDZ_PDOrder)); midI++) {
					GetEleOrder(ZeroElement, midI) &= GetEleOrder(GetEleOrder(Range, PDZ_PDOrder), midI);
				}
				GetEleOrder(ZeroElement, midI) &= PDElement;
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_PDOrder));
				GetEleOrder(Range, PDZ_PDOrder) &= ZeroElement;

				// 派发即"本节点在本轮执行完"（AllotPD 是内联执行：
				// PollingDrivenMain 返回时节点已完成、后继已被推为 Tractable）。
				// 不按回读状态判定：异步派单路径下派发瞬间状态可能仍是 Wait，
				// 用状态判会永远登记不上（实测 round 恒为 0）。
				if (DAddr != UINT_MAX) PdZRoundAddDone(DAddr);
			}

			ZeroElementFunction(EmptyElement, TractableNode);
			GetUIntElement(TractableAddress) = GetUIntElement(CycleNextAddress);
		}

		return true;
	}

	Map PollingDrivenZeroAllotPD(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroAllotPDFunction);

	bool PollingDrivenZeroPushFunction(Element& Domain, Element& Range)
	{
		{
			static unsigned int s = 0;
			if (s < 8) { s++; fprintf(stderr, "[ENTRY2] ZeroPush%c", 10); fflush(stderr); }
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return BackPushQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, PDZ_QuestionMap));
	}

	Map PollingDrivenZeroPush(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroPushFunction);

	bool PollingDrivenZeroRecycleMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace PollingDriven_Struct;

		unsigned int midI, midJ;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ProcessedAddress;
		NewUIntElementFunction(EmptyElement, ProcessedAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		Element* PDZQFMMap = &GetEleOrder(Range, PDZ_QuestionMap);

		Element ProcessedElement;
		Element ZeroElement;

		unsigned int PostIndex;

		FirstProcessedQuestionFlowMapFunction(*PDZQFMMap, ProcessedAddress);

		while (1) {
			if (GetUIntElement(ProcessedAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= ProcessedAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= ProcessedAddress;
			GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
			ReadQuestionFlowMapFunction(ParaPair, ProcessedElement);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(ProcessedElement, PostQuestionOrder)); midI+=2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(ProcessedElement, PostQuestionOrder), midI), NullElementSet)) {
					continue;
				}
				
				PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(ProcessedElement, PostQuestionOrder), midI | 0x1)) << 1;
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(ProcessedElement, PostQuestionOrder), midI);
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex | 0x1));
				ZeroElementFunction(EmptyElement, ZeroElement);

				RemoveQuestionFlowMapNodeFunction(ProcessedAddress, *PDZQFMMap);
				ZeroElementFunction(EmptyElement, ProcessedElement);
			}

			ZeroElementFunction(EmptyElement, ProcessedElement);
			GetUIntElement(ProcessedAddress) = GetUIntElement(CycleNextAddress);
		}

		GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF))
			= GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedE))
			= UINT_MAX;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End));
		unsigned int LazyNumber = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_LazyNumber));

		if (LazyNumber == End || 
			(GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_ProcessedF)) == UINT_MAX &&
			GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_UntractableF)) == UINT_MAX &&
			GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), QFM_TractableF)) == UINT_MAX)) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState))
				= PDZRecursionStateCode::PDZ_End;
			return true;
		}

		unsigned int LeastAddress = End - LazyNumber;

		unsigned int EmptyAddress = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_FirstEmpty));
		unsigned int FirstNodeAddress = 0, EndNodeAddress = 0;
		unsigned int NodeLastAddress, NodeNextAddress;

		Element SwapElement;

		if (End == LazyNumber) {
			return true;
		}
		if (End / (End - LazyNumber) > 10) {
			for (midI = End - 1; midI >= LeastAddress; midI--) {
				GetUIntElement(UIntElement) = midI;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= *PDZQFMMap;

				// 期二在飞免疫 + 空槽过滤：空槽不可 GetEleOrder；
				// QN_Wait（执行中）节点不搬迁，压实下界抬到该槽之上。
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (NullElementSetTest(ZeroElement, NullElementSet)) {
					ZeroElementFunction(EmptyElement, ZeroElement);
					continue;
				}
				unsigned int PeekState;
				if (SafeReadQuestionNodeState(ZeroElement, PeekState) && PeekState == QN_Wait) {
					ZeroElementFunction(EmptyElement, ZeroElement);
					LeastAddress = midI + 1;
					break;
				}
				ZeroElementFunction(EmptyElement, ZeroElement);

				GetQuestionFlowMapFunction(ParaPair, SwapElement);

				switch (GetUIntElement(GetEleOrder(SwapElement, MapActiveState)) & 0x7) {
				case QN_Untractable:
					FirstNodeAddress = QFM_UntractableF;
					EndNodeAddress = QFM_UntractableE;
					break;
				case QN_Pending:
					FirstNodeAddress = QFM_PendingF;
					EndNodeAddress = QFM_PendingE;
					break;
				case QN_Processed:
					FirstNodeAddress = QFM_ProcessedF;
					EndNodeAddress = QFM_ProcessedE;
					break;
				default:
					FirstNodeAddress = QFM_TractableF;
					EndNodeAddress = QFM_TractableE;
					break;
				}

				NodeLastAddress = GetUIntElement(GetEleOrder(SwapElement, LastAddress));
				NodeNextAddress = GetUIntElement(GetEleOrder(SwapElement, NextAddress));
				if (NodeNextAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeNextAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					// 后继回指新址：写后继的 LastAddress（原误写其 NextAddress）。
					GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = EmptyAddress;
					ZeroElementFunction(ParaPair, ZeroElement);
				}
				else {
					// 节点为链尾：修 FE 尾槽（原误写 QFM_Parameter/FirstNodeAddress）。
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), EndNodeAddress)) = EmptyAddress;
				}
				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(UIntElement) = NodeLastAddress;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					// 前驱顺指新址：写前驱的 NextAddress（原误写其 LastAddress）。
					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = EmptyAddress;
					ZeroElementFunction(ParaPair, ZeroElement);
				}
				else {
					// 节点为链头：修 FE 头槽（原误写 QFM_Parameter/EndNodeAddress）。
					GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_FEAddress), FirstNodeAddress)) = EmptyAddress;
				}

				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, AntecedentQuestionOrder)); midJ += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ), NullElementSet)) {
						continue;
					}

					PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ | 0x1)) << 1;
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ);
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), PostIndex)) = EmptyAddress;
					ZeroElementFunction(EmptyElement, ZeroElement);
				}
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, PostQuestionOrder)); midJ += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ), NullElementSet)) {
						continue;
					}

					PostIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ | 0x1)) << 1;
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ);
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), PostIndex)) = EmptyAddress;
					ZeroElementFunction(EmptyElement, ZeroElement);
				}

				GetUIntElement(UIntElement) = EmptyAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) &= SwapElement;
				PutQuestionFlowMapFunction(ParaPair, *PDZQFMMap);

				for (midJ = EmptyAddress + 1; midJ < LeastAddress; midJ++) {
					GetUIntElement(UIntElement) = midJ;
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= *PDZQFMMap;
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
					if (NullElementSetTest(ZeroElement, NullElementSet)) {
						EmptyAddress = midJ;
						break;
					}
					ZeroElementFunction(EmptyElement, ZeroElement);
				}
				if (midJ == LeastAddress) {
					break;
				}
			}
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_PageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_RetainSize));
		unsigned int AimOrderSize = (LeastAddress + RetainSize * PageSize - 1) + 1;

		if (AimOrderSize < GetEleOrderSize(GetEleOrder(*PDZQFMMap, QFM_Order))) {
			GetUIntElement(UIntElement) = AimOrderSize;
			Element EleOrder;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			for (midI = 0; midI < AimOrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Order), midI);
			}
			for (midI; midI < GetEleOrderSize(GetEleOrder(*PDZQFMMap, QFM_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Order), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(*PDZQFMMap, QFM_Order));
			GetEleOrder(*PDZQFMMap, QFM_Order) &= EleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_LazyNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_FirstEmpty)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(*PDZQFMMap, QFM_Parameter), QFM_End)) = LeastAddress;

		return true;
	}

	Map PollingDrivenZeroRecycleMap(&NullElementSet, &PollingDrivenZero, PollingDrivenZeroRecycleMapFunction);

	bool ReleasePollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_ActiveMap));

		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, PDZ_QuestionMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDZ_RecursionOrder), PDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_RecursionOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDZ_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDrivenZero(&NullElementSet, &PollingDrivenZero, ReleasePollingDrivenZeroFunction);

	Map PollingDrivenZeroZeroMap(&NullElementSet, &NullElementSet, EmptyMapFunction);

	Element PollingDrivenZeroZeroMapSuperIndex;

	bool InitializePollingDrivenZeroZeroMapSuperIndexFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Name;
		GetUIntElement(UIntElement) = 23;
		ResizeElementFunction(UIntElement, Name);
		memcpy_s(Name.KeySpace, 23,
			(char*)"RecursionMapSuperIndex", 23);

		ElementNameToSuperIndexRQFunction(Name, PollingDrivenZeroZeroMapSuperIndex);

		return true;
	}

	Map InitializePollingDrivenZeroZeroMapSuperIndex(&NullElementSet, &NullElementSet, InitializePollingDrivenZeroZeroMapSuperIndexFunction);

	bool ReleasePollingDrivenZeroZeroMapSuperIndexFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return ReleaseElementFunction(EmptyElement, PollingDrivenZeroZeroMapSuperIndex);
	}

	Map ReleasePollingDrivenZeroZeroMapSuperIndex(&NullElementSet, &NullElementSet, ReleasePollingDrivenZeroZeroMapSuperIndexFunction);

	Element RecursionMapSuperIndex;

	bool InitializeRecursionSuperIndexFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element RecursionSuperIndexName;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 24;

		ResizeElementFunction(UIntElement, RecursionSuperIndexName);

		memcpy_s(RecursionSuperIndexName.KeySpace, 24,
			(char*)"RecursionSuperIndexName", 24);

		ElementNameToSuperIndexRQFunction(RecursionSuperIndexName, RecursionMapSuperIndex);

		return true;
	}

	Map InitializeRecursionSuperIndex(&NullElementSet, &NullElementSet, InitializeRecursionSuperIndexFunction);

	bool PDZRecursionSuperIndexTestFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement,ParaPair);
		
		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= RecursionMapSuperIndex;
		ElementEqualFunction(ParaPair, Range);

		return true;
	}

	Map PDZRecursionSuperIndexTest(&SuperIndexSet, &BoolSet, PDZRecursionSuperIndexTestFunction);

	bool ReleaseRecursionSuperIndexFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		ReleaseElementFunction(EmptyElement, RecursionMapSuperIndex);

		return true;
	}

	Map ReleaseRecursionSuperIndex(&NullElementSet, &NullElementSet, ReleaseRecursionSuperIndexFunction);
}