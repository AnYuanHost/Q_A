#include"QuestionNode_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Solution/h.cpp/Solution.h"
#include<unordered_map>
#include<unordered_set>
#include<atomic>
#include<Windows.h>
#include<cstdio>
#include<cstring>

namespace Q_A {

	using namespace QuestionNode_Struct;

	std::recursive_mutex QuestionFlowMapMutex;

	// 例行指纹开关：QA_DIAG=1 时才输出 [RMVF] 等热路径探针；
	// 节点移除是高频操作，无门控 fprintf 会把 daemon_err 冲到 GB 级。
	static bool QN_DiagOn()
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

	// 回收链指纹开关：沙盒插件起 daemon 时会删掉 QA_DIAG，改用独立变量，
	// 使"整条业务图在一次回收里被清空"可被单独打开观察。
	static bool QuestionFlowMapDiagOn()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_QFMDIAG");
			On = (E != nullptr) ? 1 : 0;
			free(E);
		}
		return On != 0;
	}

	// ===== 期二：SEH 安全元素读（野 KeySpace 下"查描述符"自身会 AV）=====
	// noinline + 无对象展开——此类函数体内方可 __try（C2712）。
#ifndef EXCEPTION_EXECUTE_HANDLER
#include <excpt.h>
#endif
	__declspec(noinline) static Element* SafeEleOrderAt(Element& E, unsigned int I)
	{
		__try {
			if (E.KeySpace == nullptr || I >= GetEleOrderSize(E)) {
				return nullptr;
			}
			return &GetEleOrder(E, I);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
	}

	__declspec(noinline) bool SafeQuestionNodeField(Element& Nd, unsigned int Field, Element*& Out)
	{
		__try {
			Out = nullptr;
			if (Nd.KeySpace == nullptr || Field >= GetEleOrderSize(Nd)) {
				return false;
			}
			Out = &GetEleOrder(Nd, Field);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { Out = nullptr; return false; }
	}

	__declspec(noinline) bool SafeReadQuestionNodeState(Element& Nd, unsigned int& State)
	{
		__try {
			if (Nd.KeySpace == nullptr || Nd.Size != 9 * sizeof(Element) ||
				!ElementOrderSetTest(Nd, ElementOrderSet)) {
				return false;
			}
			State = GetUIntElement(GetEleOrder(Nd, MapActiveState)) & 0x7;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	// 读**完整**状态字（基础态 + 标志位）。
	//
	// ★ 为什么要单独一个函数：上面那个 `& 0x7` 把 `0x100`(Inspire) 位
	// 剥掉了，于是**任何**基于它的 `ANState & QN_Inspire` 判断恒为假。
	//
	// 实测后果：`[ALOE] a=15 mi=ParadigmArithStep st=0x2` 而同一节点
	// `[DRIFT] old=0x102 want=0x5` —— 派单侧看到 0x2（无 Inspire），
	// 设置侧看到 0x102（有 Inspire）。占位被当普通工作节点派单，
	// `PDMain` 找不到算子参数、`cst=9` 抛、`ok=0`，捕获器也就认领不到。
	//
	// 不改原函数：它有 9 个调用点，多处以等号比较基础态，
	// 返回带标志位的整字会让那些比较全部失真。
	__declspec(noinline) bool SafeReadQuestionNodeStateFull(Element& Nd, unsigned int& State)
	{
		__try {
			if (Nd.KeySpace == nullptr || Nd.Size != 9 * sizeof(Element) ||
				!ElementOrderSetTest(Nd, ElementOrderSet)) {
				return false;
			}
			State = GetUIntElement(GetEleOrder(Nd, MapActiveState));
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	// 安全释放：遗留坏槽（描述符完好但 KeySpace 野）的节点被摘除时，
	// 对野 KeySpace 的 delete[] 会 AV/堆损坏——SEH 截获后置空描述符，
	// 摘除路径不再致命。[REL] av 为遗留坏槽现形指纹，常态应保持静默。
	// 堆块起点校验：
	// 1) Service_Base.exe 覆盖全局 operator new/new[]，在返回指针前加 32B MemProbeHeader
	//    并导出权威活跃表查询 MemProbeLiveQuery(P)；此时 P 不是 Win32 HeapAlloc 块首，
	//    直接调 HeapValidate(P) 会 100% 返回 0，导致 DeepCopyElementFunction 全部退化为浅拷贝、
	//    SafeReleaseEle 全部漏释放。故优先走宿主导出的 MemProbeLiveQuery。
	// 2) 未安装魔数分配器的进程（如 Bootstrap_Base.exe）回退 HeapValidate 块首校验。
	__declspec(noinline) static bool SafeIsHeapBlockStart(const void* P)
	{
		if (P == nullptr || (((uintptr_t)P & (sizeof(void*) - 1)) != 0)) {
			return false;
		}
		typedef int (*MemProbeQueryFn)(void*);
		static int s_Resolved = 0;
		static MemProbeQueryFn s_Query = nullptr;
		if (s_Resolved == 0) {
			HMODULE Mod = GetModuleHandleA(nullptr);
			if (Mod != nullptr) {
				s_Query = (MemProbeQueryFn)GetProcAddress(Mod, "MemProbeLiveQuery");
			}
			s_Resolved = 1;
		}
		if (s_Query != nullptr) {
			return s_Query(const_cast<void*>(P)) != 0;
		}
		__try {
			return HeapValidate(GetProcessHeap(), 0, (LPCVOID)P) != 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	__declspec(noinline) static bool SafeReleaseEle(Element& E)
	{
		__try {
			if (E.KeySpace != nullptr && !SafeIsHeapBlockStart(E.KeySpace)) {
				// 热路径（每个非堆视图元素一次）：只在显式开启时打印，
				// 否则 QA_DIAG 下单轮就能刷出百万行把 step 拖死。
				static int RelDiag = -1;
				if (RelDiag < 0) {
					char* E2 = nullptr; size_t L2 = 0;
					_dupenv_s(&E2, &L2, "QA_DIAG_REL");
					RelDiag = (E2 != nullptr) ? 1 : 0;
					free(E2);
				}
				if (RelDiag) {
					fprintf(stderr, "[REL] nonheap ks=%p sz=%u\n", E.KeySpace, E.Size);
					fflush(stderr);
				}
				E.Size = 0;
				E.KeySpace = nullptr;
				return false;
			}
			ReleaseElementFunction(EmptyElement, E);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[REL] av ks=%p sz=%u\n", E.KeySpace, E.Size);
			fflush(stderr);
			E.Size = 0;
			E.KeySpace = nullptr;
			return false;
		}
	}

	// "序"子描述符合法性预扫：ElementOrderSetTest 仅判 Size%16==0，
	// 16/32 字节扁平数据会被误分类为序——递归前要求每个子槽
	// KeySpace 为空或为堆块起点、Size 有界；任一不满足即判定父级
	// 实为扁平数据，禁止按描述符递归（否则把数据字节 delete[]）。
	__declspec(noinline) static bool SafeOrderChildrenPlausible(Element& Ord)
	{
		__try {
			for (unsigned int i = 0; i < GetEleOrderSize(Ord); i++) {
				Element* C = SafeEleOrderAt(Ord, i);
				if (C == nullptr) {
					return false;
				}
				if (C->Size > 0x4000000) {
					return false;
				}
				if (C->KeySpace != nullptr && !SafeIsHeapBlockStart(C->KeySpace)) {
					return false;
				}
			}
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	bool ReleaseQuestionParameterNodeFunction(Element& Domain, Element& Range);

	// 参数树子节点递归释放：子描述符可能位于野序缓冲（坏槽），
	// 解引用须在 __try 内。
	__declspec(noinline) static void SafeReleaseParamChild(Element* C)
	{
		__try {
			if (C != nullptr) {
				ReleaseQuestionParameterNodeFunction(EmptyElement, *C);
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[REL] paramchild-av\n");
			fflush(stderr);
		}
	}

	// 参数树指针叶点内体所有权表：PointerSetTest 仅判 Size==8，
	// 借址指针与 8 字节扁平数据不可分——仅拷贝路径 new Element 的
	// 点内体登记为自有，释放时核销；未登记指针一律不触碰点内体
	// （借址属他物、扁平数据即野指针，解引用即坏槽）。
	static std::unordered_set<Element*> OwnedParamPointees;

	// 指针参数叶整体释放：被指针体本身可能悬空（坏槽），解引用求参
	// 须在 __try 内进行。
	__declspec(noinline) static bool SafeReleaseParamPointee(Element& PtrEle)
	{
		__try {
			// 先取指针再放自身 8B 缓冲——缓冲释放必须在点内体处理
			// 之前完成，避免点内体 AV 时连指针叶缓冲一并漏。
			Element* P = nullptr;
			if (GetPointerElement(PtrEle) != nullptr) {
				P = (Element*)GetPointerElement(PtrEle);
			}
			ReleaseElementFunction(EmptyElement, PtrEle);
			if (P != nullptr && OwnedParamPointees.erase(P) != 0) {
				// 登记的自有点内体：递归释放覆盖 pair 叶/序/扁平，
				// 并释放拷贝路径 new Element 的对象本体。
				SafeReleaseParamChild(P);
				delete P;
			}
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[REL] pointee-av ks=%p\n", PtrEle.KeySpace);
			fflush(stderr);
			PtrEle.Size = 0;
			PtrEle.KeySpace = nullptr;
			return false;
		}
	}

	// 参数树叶子释放：叶子为 NewOrderedPair 缓冲 + Size=0 终端标记
	// （SolutionFactory 部署约定）。Null 检查不命中、序分支按
	// GetEleOrderSize==0 不遍历、ReleaseElementFunction 因 Size==0
	// 跳过 delete——两槽子元素与 pair 缓冲须经此整体回收。
	__declspec(noinline) static void SafeReleaseLeafPair(Element& Leaf)
	{
		__try {
			Element* Slots = (Element*)Leaf.KeySpace;
			SafeReleaseParamChild(&Slots[0]);
			SafeReleaseParamChild(&Slots[1]);
			if (SafeIsHeapBlockStart(Leaf.KeySpace)) {
				delete[] Leaf.KeySpace;
			}
			Leaf.Size = 0;
			Leaf.KeySpace = nullptr;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[REL] leafpair-av ks=%p\n", Leaf.KeySpace);
			fflush(stderr);
			Leaf.Size = 0;
			Leaf.KeySpace = nullptr;
		}
	}

	// 参数树叶子 pair 子槽读取：Size==0 使 SafeEleOrderAt 边界检查
	// 恒判空，叶子槽位须按缓冲直读并把描述符拷出（读与拷均在
	// __try 内，坏槽野 KeySpace 不致越界解引用逃出）。
	__declspec(noinline) static bool SafeLeafPairSlot(Element& Leaf, unsigned int I, Element& Out)
	{
		__try {
			if (Leaf.KeySpace == nullptr || I >= 2) {
				return false;
			}
			Element* S = &((Element*)Leaf.KeySpace)[I];
			Out.Size = S->Size;
			Out.KeySpace = S->KeySpace;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	static std::unordered_map<char*, unsigned int> QuestionFlowExecCountMap;

	// 期一修复：Enter 侧以节点 RangeTree 缓冲为键（每 PD 唯一），
	// InFlight 查询侧以引擎元素为键——键不匹配致引擎级在飞计数
	// 恒为 0，排空门/静默收尾形同虚设。改为进程级原子计数（跨
	// 引擎保守合并）；引擎级分桶待期二所有权协议落地后恢复。
	static std::atomic<unsigned int> QuestionFlowGlobalInFlight(0);

	// defrag 阶段指纹——搬迁中 AV 时由调用侧 SEH 读值定位崩溃阶段。
	volatile unsigned int PDZDefragStage = 0;
	volatile unsigned int PDZDefragMid = 0;
	// expand 阶段指纹：1=参数读完 2=lazy扫描 3=lazy回写 4=扩页 5=尾槽写入。
	volatile unsigned int PDZExpandStage = 0;
	// Expand 调用点指纹：1=KRS递归替换 2=QFM包应用 3-5=内层PDZ展开
	// 6=递归图构建——[EXP] 指纹随打，定位哪条路径摸到野图。
	volatile unsigned int PDZExpandCallerId = 0;

	// Set by the host (see QuestionNode_Base.h): true = this slot is still
	// held by a live post placeholder, so the hole-reuse scan must skip it.
	static bool (*gQuestionFlowSlotReserve)(unsigned int) = nullptr;
	void QuestionFlowSlotReserveHookSet(bool (*Fn)(unsigned int))
	{
		gQuestionFlowSlotReserve = Fn;
	}

	void QuestionFlowExecEnter(Element& Engine)
	{
		QuestionFlowGlobalInFlight++;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr) {
			QuestionFlowExecCountMap[Engine.KeySpace]++;
		}
	}

	void QuestionFlowExecLeave(Element& Engine)
	{
		if (QuestionFlowGlobalInFlight > 0) {
			QuestionFlowGlobalInFlight--;
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr &&
			QuestionFlowExecCountMap[Engine.KeySpace] > 0) {
			QuestionFlowExecCountMap[Engine.KeySpace]--;
		}
	}

	unsigned int QuestionFlowExecInFlight(Element& Engine)
	{
		return QuestionFlowGlobalInFlight;
	}

	static std::unordered_map<char*, bool> QuestionFlowQuiesceMap;

	void QuestionFlowQuiesceSet(Element& Engine)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr) {
			QuestionFlowQuiesceMap[Engine.KeySpace] = true;
		}
	}

	void QuestionFlowQuiesceClear(Element& Engine)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr) {
			QuestionFlowQuiesceMap.erase(Engine.KeySpace);
		}
	}

	bool QuestionFlowQuiesced(Element& Engine)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace == nullptr) {
			return false;
		}
		return QuestionFlowQuiesceMap[Engine.KeySpace];
	}

	// 静默期仍须派发的节点 map 名：引擎机件 + 自举基础设施
	// （主循环捕获/构建/收尾判定 + 收尾/注销图的全部原语）。
	// 业务解法节点不在表中——静默后一律不再派发。
	bool QuestionFlowQuiesceBypass(Element& NodeMI)
	{
		static const char* AllowNames[] = {
			"KRSPollingDrivenZeroReplace", "KRSPollingDrivenZeroRecyclePD",
			"KRSPollingDrivenZeroAllotPD", "KRSPollingDrivenZeroPushBack",
			"KRSPollingDrivenZeroRecycle",
			"BootstrapInspireWindDown", "BootstrapCatchInspire",
			"BootstrapBuildKeyedSolution", "BootstrapInspireRearm",
			"BootstrapWaitInspireDrain", "BootstrapPostInspireQuestion",
			"BootstrapSetBool", "BootstrapClearBool",
			"BootstrapSetEngineExit", "BootstrapReleaseByType",
			"ReleaseElement", "ReleaseSolutionLanguageExplainManager",
			"ReleaseSolutionFactory", "NewBoolElement" };
		if (NodeMI.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midK = 0; midK < sizeof(AllowNames) / sizeof(AllowNames[0]); midK++) {
			size_t NameLen = strlen(AllowNames[midK]);
			if (NodeMI.Size == NameLen + 1 &&
				memcmp(NodeMI.KeySpace, AllowNames[midK], NameLen) == 0) {
				return true;
			}
		}
		return false;
	}

	bool SetQuestionNodeStateFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;

		// 状态字是 **基础态 | 标志位**：`0x100`(Inspire) 是"这是启发占位"，
		// 与基础态正交。旧写法整体覆盖，于是泵把 Tractable 改成 Wait、
		// 再改成 Success 时把 Inspire 位一并抹掉——占位节点在捕获器眼里
		// 就变成了"已部署的普通节点"（`[CATCH] skip raw=0x2/0x5`），
		// 一个都不捕获，整条替换链在第一个占位处静止，而且没有任何报错。
		// 只允许在**显式请求**时清除标志位：Domain 带 0x100 位即表示
		// 调用方要重设标志，否则只改基础态、保留原有标志。
		{
			unsigned int Want = GetUIntElement(Domain);
			Element& Slot = GetEleOrder(Range, MapActiveState);
			// 标志位漂移指纹：谁把 Inspire 位抹掉了，必须能直接指认。
			// 只在"原来有 Inspire、新值没有"时打，每个调用点 4 次。
			if (Slot.KeySpace != nullptr && Slot.Size == sizeof(unsigned int) &&
				(GetUIntElement(Slot) & 0x100u) != 0 && (Want & 0x100u) == 0) {
				static unsigned int s_Drift = 0;
				if (s_Drift < 4) {
					s_Drift++;
					char DMI[40] = { 0 };
					try {
						Element& DM = GetEleOrder(Range, MapInformation);
						if (DM.KeySpace != nullptr && DM.Size > 0) {
							unsigned int DL = DM.Size - 1 < 39 ? DM.Size - 1 : 39;
							memcpy(DMI, DM.KeySpace, DL);
						}
					}
					catch (...) {}
					fprintf(stderr, "[DRIFT] mi=%s old=0x%X want=0x%X%c",
						DMI, GetUIntElement(Slot), Want, 10);
					fflush(stderr);
				}
			}
			if (Want & 0x100u) {
				GetUIntElement(Slot) = Want;
			}
			else if (Slot.KeySpace != nullptr && Slot.Size == sizeof(unsigned int)) {
				GetUIntElement(Slot) = (GetUIntElement(Slot) & ~0x7u) | (Want & 0x7u);
			}
			else {
				GetUIntElement(Slot) = Want;
			}
		}

		return true;
	}

	Map SetQuestionNodeState(&UIntSet, &QuestionNodeSet, SetQuestionNodeStateFunction);

	bool QuestionParameterNodeTest(Element& Ele, Set& S)
	{
		if (PointerSetTest(Ele, PointerSet)) {
			return true;
		}
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (!SafeOrderChildrenPlausible(Ele)) {
				// Size%16==0 歧义：扁平数据（如 16/32 字节流）按叶接受，
				// 不把数据字节当描述符递归校验。
				return true;
			}
			unsigned int midI, OrderSize;
			OrderSize = GetEleOrderSize(Ele);
			for (midI = 0; midI < OrderSize; midI++) {
				if (!QuestionParameterNodeTest(GetEleOrder(Ele, midI), S)) {
					return false;
				}
			}
			// 序全部子元素通过即参数节点——原实现落到 return false，
			// 集合仅剩 Size==8 元素，脚本路径 Range 校验恒失败，
			// ReleaseQuestionParameterNode 被静默跳过致整树泄漏。
			return true;
		}
		return false;
	}

	Set QuestionParameterNode(EmptyElement, QuestionParameterNodeTest);

	bool ReleaseQuestionParameterNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (NullElementSetTest(Range, NullElementSet)) {
			return true;
		}
		// 叶优先：Null 之后 Size==0 且 KeySpace 非空即 pair 叶
		// （Size 作终端标记）——须显式走叶子回收，序分支按
		// GetEleOrderSize==0 永远到不了它的两个子槽。
		if (Range.Size == 0) {
			SafeReleaseLeafPair(Range);
			return true;
		}
		if (PointerSetTest(Range, NullElementSet)) {
			SafeReleaseParamPointee(Range);
			return true;
		}
		if (ElementOrderSetTest(Range, ElementOrderSet)) {
			// Size 损坏（非 Element 整数倍/越上限）→ 序本体整体释放，
			// 不做逐子遍历；正常路径逐子 SEH 隔离递归。
			if (GetEleOrderSize(Range) > 0x100000 ||
				!SafeOrderChildrenPlausible(Range)) {
				SafeReleaseEle(Range);
				return true;
			}
			for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {
				SafeReleaseParamChild(&GetEleOrder(Range, midI));
			}
			SafeReleaseEle(Range);
			return true;
		}
		// 非标扁平叶（流/标量缓冲）：pair 子槽内非常规尺寸元素
		// 此前三分支全不中，缓冲静默泄漏——兜底释放。
		SafeReleaseEle(Range);
		return true;
	}

	Map ReleaseQuestionParameterNode(&NullElementSet, &QuestionParameterNode, ReleaseQuestionParameterNodeFunction);

	bool QuestionNodeSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 6) {
				if (ElementOrderSetTest(GetEleOrder(Ele, AntecedentQuestionOrder), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, PostQuestionOrder), ElementOrderSet) &&
					SuperIndexSetTest (GetEleOrder(Ele, MapInformation), SuperIndexSet) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, DomainTree), QuestionParameterNode) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, RangeTree), QuestionParameterNode) &&
					UIntSetTest(GetEleOrder(Ele, MapActiveState), UIntSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, SuperIndex), SuperIndexSet)){
					unsigned int midI, PageSize;
					PageSize = GetEleOrderSize(GetEleOrder(Ele, AntecedentQuestionOrder));
					for (midI = 0; midI < PageSize; midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, AntecedentQuestionOrder), midI), UIntSet)) {
							return false;
						}
					}
					PageSize = GetEleOrderSize(GetEleOrder(Ele, PostQuestionOrder));
					for (midI = 0; midI < PageSize; midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, PostQuestionOrder), midI), UIntSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}
		return false;
	}

	Set QuestionNodeSet(EmptyElement, QuestionNodeSetTest);

	bool NewQuestionNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 9;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, MapActiveState));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, LastAddress));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, NextAddress));

		GetUIntElement(GetEleOrder(Range, MapActiveState)) = QuestionNode_StateCode::QN_Zero;
		GetUIntElement(GetEleOrder(Range, LastAddress)) = UINT_MAX;
		GetUIntElement(GetEleOrder(Range, NextAddress)) = UINT_MAX;

		return true;
	}

	Map NewQuestionNode(&NullElementSet, &NullElementSet, NewQuestionNodeFunction);

	bool SetQuestionNodeSuperIndexFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SuperIndex) &= Domain;

		return true;
	}

	Map SetQuestionNodeSuperIndex(&SuperIndexSet, &QuestionNodeSet, SetQuestionNodeSuperIndexFunction);

	bool SetQuestionNodeAntecedentFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, AntecedentQuestionOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, AntecedentQuestionOrder) &= Domain;
		return true;
	}

	Map SetQuestionNodeAntecedent(&ElementOrderSet, &QuestionNodeSet, SetQuestionNodeAntecedentFunction);

	bool GetQuestionNodeAntecedentFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Domain, AntecedentQuestionOrder);
		return true;
	}

	Map GetQuestionNodeAntecedent(&QuestionNodeSet, &NullElementSet, GetQuestionNodeAntecedentFunction);

	bool SetQuestionNodePostFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, PostQuestionOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, PostQuestionOrder) &= Domain;
		return true;
	}

	Map SetQuestionNodePost(&ElementOrderSet, &QuestionNodeSet, SetQuestionNodePostFunction);

	bool GetQuestionNodePostFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Range, PostQuestionOrder);
		return true;
	}

	Map GetQuestionNodePost(&QuestionNodeSet, &NullElementSet, GetQuestionNodePostFunction);

	bool SetQuestionNodeMapInformationFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, MapInformation), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, MapInformation) &= Domain;
		return true;
	}

	Map SetQuestionNodeMapInformation(&SuperIndexSet, &QuestionNodeSet, SetQuestionNodeMapInformationFunction);

	bool GetQuestionNodeDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Domain, DomainTree);
		return true;
	}

	Map GetQuestionNodeDomain(&QuestionNodeSet, &NullElementSet, GetQuestionNodeDomainFunction);

	bool SetQuestionNodeDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, DomainTree), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, DomainTree) &= Domain;
		return true;
	}

	Map SetQuestionNodeDomain(&QuestionParameterNode, &QuestionNodeSet, SetQuestionNodeDomainFunction);

	bool GetQuestionNodeRangeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Domain, RangeTree);
		return true;
	}

	Map GetQuestionNodeRange(&QuestionNodeSet, &NullElementSet, GetQuestionNodeRangeFunction);

	bool SetQuestionNodeRangeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, RangeTree), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, RangeTree) &= Domain;
		return true;
	}

	Map SetQuestionNodeRange(&QuestionParameterNode, &QuestionNodeSet, SetQuestionNodeRangeFunction);

	// 链序字段整体安全释放：序本体 Size 损坏（坏槽）时不再逐子遍历，
	// 仅释放序缓冲；子元素统一经 SafeEleOrderAt/SafeReleaseEle 隔离。
	__declspec(noinline) static void SafeReleaseLinkOrder(Element* OrdF)
	{
		if (OrdF == nullptr) {
			return;
		}
		__try {
			if (OrdF->Size == 0 || OrdF->KeySpace == nullptr) {
				ZeroElementFunction(EmptyElement, *OrdF);
				return;
			}
			if (OrdF->Size % sizeof(Element) != 0 ||
				GetEleOrderSize(*OrdF) > 0x100000) {
				SafeReleaseEle(*OrdF);
				return;
			}
			for (unsigned int midI = 0; midI < GetEleOrderSize(*OrdF); midI++) {
				Element* C = SafeEleOrderAt(*OrdF, midI);
				if (C != nullptr) {
					SafeReleaseEle(*C);
				}
			}
			SafeReleaseEle(*OrdF);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[REL] linkorder-av ks=%p sz=%u\n", OrdF->KeySpace, OrdF->Size);
			fflush(stderr);
		}
	}

	bool ReleaseQuestionNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);

		SafeReleaseLinkOrder(SafeEleOrderAt(Range, AntecedentQuestionOrder));
		SafeReleaseLinkOrder(SafeEleOrderAt(Range, PostQuestionOrder));

		Element* F;
		F = SafeEleOrderAt(Range, DomainTree);
		if (F != nullptr) {
			ReleaseQuestionParameterNodeFunction(EmptyElement, *F);
		}
		F = SafeEleOrderAt(Range, RangeTree);
		if (F != nullptr) {
			ReleaseQuestionParameterNodeFunction(EmptyElement, *F);
		}

		F = SafeEleOrderAt(Range, MapInformation);
		if (F != nullptr) {
			SafeReleaseEle(*F);
		}
		F = SafeEleOrderAt(Range, MapActiveState);
		if (F != nullptr) {
			SafeReleaseEle(*F);
		}
		F = SafeEleOrderAt(Range, LastAddress);
		if (F != nullptr) {
			SafeReleaseEle(*F);
		}
		F = SafeEleOrderAt(Range, NextAddress);
		if (F != nullptr) {
			SafeReleaseEle(*F);
		}
		F = SafeEleOrderAt(Range, SuperIndex);
		if (F != nullptr) {
			SafeReleaseEle(*F);
		}

		SafeReleaseEle(Range);
		return true;
	}

	Map ReleaseQuestionNode(&NullElementSet, &QuestionNodeSet, ReleaseQuestionNodeFunction);

	// 通用递归深拷贝：产出独立持有全部嵌套存储的元素。
	// 部署边界专用——CopyElementFunction 仅拷贝顶层缓冲，ElementOrder 的
	// 子描述符 KeySpace 仍与源共享，源释放后即"描述符完好但 KeySpace 野"。
	// 注意：PointerSetTest 仅判 Size==sizeof(void*)——8 字节扁平元素
	// （流/UInt64）会被误判为指针，故本函数不做指针识别，Size==8 元素
	// 一律按扁平字节拷贝（与修复前语义一致）；真指针叶仅在参数树约定
	// 域由 RecursionCopyQuestionNodeTreeFunction 单独处理。
	// 序的子项是否可安全交给 DeepCopyElementFunction：
	// 空描述符放行；非空描述符只要求 Size 有界且 KeySpace 为有效堆分配起点。
	// 注意：此处不得要求 SafeOrderChildrenPlausible(S)——16/32/48 字节的字符串或
	// Map 表同样满足 Size%16==0，但它们是合法扁平字节叶；递归进入 DeepCopyElementFunction
	// 后会在第 822 行判定非序并回落 CopyElementFunction 按字节完整拷贝。
	// 若在此处返回 false，16 字节整数倍的字符串/表会被静默丢成 {0, nullptr}。
	static bool OrderChildCopyable(Element& S)
	{
		if (S.KeySpace == nullptr) {
			return S.Size == 0;
		}
		if (S.Size > 0x4000000) {
			return false;
		}
		return SafeIsHeapBlockStart(S.KeySpace);
	}

	// 叶槽是否可安全交给递归：空槽直接放行；有键空间时要求它指向一个
	// 可读、起始于堆块首的缓冲（`SafeIsHeapBlockStart` 已带 SEH）。
	static bool LeafSlotCopyable(Element& Slot)
	{
		if (Slot.KeySpace == nullptr) {
			return true;
		}
		return SafeIsHeapBlockStart(Slot.KeySpace);
	}

	bool DeepCopyElementFunction(Element& Src, Element& Dst)
	{
		if (NullElementSetTest(Src, NullElementSet)) {
			ZeroElementFunction(EmptyElement, Dst);
			return true;
		}
		if (Src.KeySpace != nullptr && Src.Size == 0) {
			// 叶描述符：Size==0 终端标记，KeySpace 携 {绑定,名} 对偶——
			// 序分支按 GetEleOrderSize==0 跳过、扁平拷贝丢对偶为 null。
			// 两槽统一交给递归走一遍分支判定。
			//
			// 旧实现先把两槽置成空元素再递归，看似安全，实际把**未判形态**
			// 的源槽直接送进递归：源槽的 KeySpace 若非空而 Size 恰是 16 的倍数
			// （流型名字缓冲、或指向结构体的裸指针），`ElementOrderSetTest`
			// 会把它当序去逐项解引用，递归数层后 AV（实测
			// DeepCopyElement+0x144 连续 6 帧后崩在 task.post）。
			// 归零交给递归入口的 `NullElementSetTest`/分支各自处理即可。
			Dst.Size = 0;
			Dst.KeySpace = new char[2 * sizeof(Element)];
			Element* DP = (Element*)Dst.KeySpace;
			DP[0].Size = 0; DP[0].KeySpace = nullptr;
			DP[1].Size = 0; DP[1].KeySpace = nullptr;
			// 源槽先做形态校验再交付递归：只放行"空"或"键空间可读"的槽，
			// 可疑形态（流缓冲/裸指针被误判成序）按空处理，宁可少拷一槽，
			// 也不能在递归里解引用野描述符。
			if (LeafSlotCopyable(((Element*)Src.KeySpace)[0])) {
				DeepCopyElementFunction(((Element*)Src.KeySpace)[0], DP[0]);
			}
			if (LeafSlotCopyable(((Element*)Src.KeySpace)[1])) {
				DeepCopyElementFunction(((Element*)Src.KeySpace)[1], DP[1]);
			}
			return true;
		}
		if (ElementOrderSetTest(Src, ElementOrderSet) && GetEleOrderSize(Src) > 0 &&
			SafeOrderChildrenPlausible(Src)) {
			Element UIntE;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = GetEleOrderSize(Src);
			UIntNewElementOrderFunction(UIntE, Dst);
			ReleaseElementFunction(EmptyElement, UIntE);
			for (unsigned int midI = 0; midI < GetEleOrderSize(Src); midI++) {
				// 逐项的形态校验必须在**进入递归前**做。
				//
				// `SafeOrderChildrenPlausible` 只保证"直接子项"的 KeySpace 起点
				// 是堆块；子项自身的 Size 若是 16 的倍数（流型名字缓冲、或
				// 指向结构体的裸指针），递归里 `ElementOrderSetTest` 仍会把它
				// 当序继续下钻，几层后解引用野描述符 —— 实测
				// `DeepCopyElement+0x144` 连续 6 帧后 AV 在 task.post。
				// 这里对每个子项再判一次：只有"空"或"可信序/可信裸缓冲"
				// 才递归，其余按空保留。
				Element& S = GetEleOrder(Src, midI);
				Element& D = GetEleOrder(Dst, midI);
				if (OrderChildCopyable(S)) {
					DeepCopyElementFunction(S, D);
				}
			}
			return true;
		}
		return CopyElementFunction(Src, Dst);
	}

	// 参数树指针叶安全读取：被指针体可能悬空（坏槽/流数据误判），
	// 触碰验证须在 __try 内。
	__declspec(noinline) static bool SafePointee(Element& PtrEle, Element*& Out)
	{
		__try {
			Out = nullptr;
			if (GetPointerElement(PtrEle) == nullptr) {
				return false;
			}
			Out = (Element*)GetPointerElement(PtrEle);
			volatile unsigned int S = Out->Size;
			(void)S;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { Out = nullptr; return false; }
	}

	bool RecursionCopyQuestionNodeTreeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (PointerSetTest(GetEleOrder(Domain, 0), PointerSet)) {
			// 参数树约定域：Size==8 即指针叶。原实现未分配被指针体即
			// 解引用 nullptr（潜伏 AV）——分配后递归深拷贝；被指针体
			// 不可读（坏源）则退化为 8 字节扁平拷贝。
			Element* SrcP = nullptr;
			if (SafePointee(GetEleOrder(Domain, 0), SrcP)) {
				NewPointerElementFunction(EmptyElement, Range);
				GetPointerElement(Range) = new Element;
				// 登记自有——释放侧据此区分借址/8B 扁平误分类。
				OwnedParamPointees.insert((Element*)GetPointerElement(Range));
				DeepCopyElementFunction(*SrcP, *(Element*)GetPointerElement(Range));
			}
			else {
				CopyElementFunction(GetEleOrder(Domain, 0), Range);
			}
		}
		else if (GetEleOrder(Domain, 0).Size == 0) {
			// 参数树叶子：2 槽 pair 缓冲 + Size=0 终端标记——原实现
			// 走序分支按 GetEleOrderSize==0 产空序，叶子 pair 内容
			// （语境项/参数信息）拷贝时整体丢失。显式按 2 槽重建。
			if (GetEleOrder(Domain, 0).KeySpace != nullptr) {
				Element SrcSlot;
				NewOrderedPairFunction(EmptyElement, Range);
				if (SafeLeafPairSlot(GetEleOrder(Domain, 0), 0, SrcSlot)) {
					DeepCopyElementFunction(SrcSlot, GetEleOrder(Range, 0));
				}
				ZeroElementFunction(EmptyElement, SrcSlot);
				if (SafeLeafPairSlot(GetEleOrder(Domain, 0), 1, SrcSlot)) {
					DeepCopyElementFunction(SrcSlot, GetEleOrder(Range, 1));
				}
				Range.Size = 0;
			}
		}
		else if (ElementOrderSetTest(GetEleOrder(Domain, 0), ElementOrderSet) &&
			SafeOrderChildrenPlausible(GetEleOrder(Domain, 0))) {
			Element ParaOrder;

			GetUIntElement(GetEleOrder(Domain, 1)) = 2;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 1), ParaOrder);

			GetUIntElement(GetEleOrder(Domain, 1)) = GetEleOrderSize(GetEleOrder(Domain, 0));
			UIntNewElementOrderFunction(GetEleOrder(Domain, 1), Range);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				RecursionCopyQuestionNodeTreeFunction(ParaOrder, GetEleOrder(Range, midI));
			}
		}
		else {
			// 非标扁平源：此前按序误切（GetEleOrderSize 截整），
			// 按字节保真拷贝。
			CopyElementFunction(GetEleOrder(Domain, 0), Range);
		}

		return true;
	}

	Map RecursionCopyQuestionNodeTree(&ElementOrderSet, &NullElementSet, RecursionCopyQuestionNodeTreeFunction);

	bool CopyQuestionNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		NewQuestionNodeFunction(EmptyElement, Range);

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, AntecedentQuestionOrder));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, AntecedentQuestionOrder));

		unsigned int midI;

		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, AntecedentQuestionOrder), midI),
				GetEleOrder(GetEleOrder(Range, AntecedentQuestionOrder), midI));
		}

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, PostQuestionOrder));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PostQuestionOrder));

		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, PostQuestionOrder), midI),
				GetEleOrder(GetEleOrder(Range, PostQuestionOrder), midI));
		}

		CopyElementFunction(GetEleOrder(Domain, MapInformation), GetEleOrder(Range, MapInformation));

		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, DomainTree);
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

		RecursionCopyQuestionNodeTreeFunction(ParaOrder, GetEleOrder(Range, DomainTree));

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, RangeTree);
		
		RecursionCopyQuestionNodeTreeFunction(ParaOrder, GetEleOrder(Range, RangeTree));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

		CopyElementFunction(GetEleOrder(Domain, MapActiveState), GetEleOrder(Range, MapActiveState));

		CopyElementFunction(GetEleOrder(Domain, LastAddress), GetEleOrder(Range, LastAddress));

		CopyElementFunction(GetEleOrder(Domain, NextAddress), GetEleOrder(Range, NextAddress));

		CopyElementFunction(GetEleOrder(Domain, SuperIndex), GetEleOrder(Range, SuperIndex));

		return true;
	}

	Map CopyQuestionNode(&QuestionNodeSet, &NullElementSet, CopyQuestionNodeFunction);

	bool SortQuestionNodeLinkOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		bool SwapState;
		unsigned int midI, midJ, SwapKey;
		for (midI = 0; midI < GetEleOrderSize(Range); midI += 2) {
			SwapState = true;

			for (midJ = GetEleOrderSize(Range) - 2; midJ > midI; midJ -= 2) {
				if (GetUIntElement(GetEleOrder(Range, midJ)) < GetUIntElement(GetEleOrder(Range, midJ - 2))) {

					SwapKey = GetUIntElement(GetEleOrder(Range, midJ));
					GetUIntElement(GetEleOrder(Range, midJ)) = GetUIntElement(GetEleOrder(Range, midJ - 2));
					GetUIntElement(GetEleOrder(Range, midJ - 2)) = SwapKey;

					SwapKey = GetUIntElement(GetEleOrder(Range, midJ + 1));
					GetUIntElement(GetEleOrder(Range, midJ + 1)) = GetUIntElement(GetEleOrder(Range, midJ - 1));
					GetUIntElement(GetEleOrder(Range, midJ - 1)) = SwapKey;

					SwapState = false;
				}
			}

			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortQuestionNodeLinkOrder(&NullElementSet, &ElementOrderSet, SortQuestionNodeLinkOrderFunction);

	bool ReleaseQuestionNodeLinkOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionNodeLinkOrder(&NullElementSet, &ElementOrderSet, ReleaseQuestionNodeLinkOrderFunction);

	using namespace QuestionFlowMap_Struct;

	using namespace QuestionFlowMap_ReplacePackage;

	bool QuestionFlowMapReplacePackageTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 6) {
				if (ElementOrderSetTest(GetEleOrder(Ele, Package_RemoveNode), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_AddNode), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_ResetANP), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_ResetPNA), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_LoginElement), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_LogoutElement), ElementOrderSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set QuestionFlowMapReplacePackage(EmptyElement, QuestionFlowMapReplacePackageTest);

	bool QuestionFlowMapTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (ElementOrderSetTest(GetEleOrder(Ele, QFM_FEAddress), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, QFM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, QFM_FEAddress)) == 8 &&
						GetEleOrderSize(GetEleOrder(Ele, QFM_Parameter)) == 6) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_ProcessedF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_TractableF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_PendingF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_UntractableF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_ProcessedE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_TractableE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_PendingE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_UntractableE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_RetainSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_LazyNumber), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_FirstEmpty), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set QuestionFlowMap(EmptyElement, QuestionFlowMapTest);

	bool NewQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 8;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QFM_FEAddress));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = UINT_MAX;

		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QFM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty)) = UINT_MAX;

		return true;
	}

	Map NewQuestionFlowMap(&NullElementSet, &NullElementSet, NewQuestionFlowMapFunction);

	static void ExpandQFMImpl(Element& Domain, Element& Range);

	// Expand SEH 内层：defrag 截断 QFM_Order 后若槽/页元数据与
	// QFM_End 不一致，分配路径 AV 时打印三元组定位坏态。
	// 野指针前置判定：domks 指向未提交/不可读区（引擎元素被释放后
	// 滞留的描述符副本）时直接走 UINT_MAX 哨兵——免 AV，指纹照常
	// 落 svc_engine_crash.log，caller 归因链不丢。
	__declspec(noinline) static bool ExpandQFMDomainReadable(Element& Domain)
	{
		if (Domain.KeySpace == nullptr) {
			return false;
		}
		SIZE_T Need = Domain.Size < sizeof(Element) * 4 ? Domain.Size : sizeof(Element) * 4;
		char* Addr = (char*)Domain.KeySpace;
		while (Need > 0) {
			MEMORY_BASIC_INFORMATION MBI;
			if (VirtualQuery(Addr, &MBI, sizeof(MBI)) == 0 ||
				MBI.State != MEM_COMMIT ||
				(MBI.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
					PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0) {
				return false;
			}
			SIZE_T Avail = (SIZE_T)MBI.RegionSize - (Addr - (char*)MBI.BaseAddress);
			Addr = (char*)MBI.BaseAddress + MBI.RegionSize;
			Need = Avail >= Need ? 0 : Need - Avail;
		}
		return true;
	}

	__declspec(noinline) static void ExpandQFMBody(Element& Domain, Element& Range)
	{
		unsigned int DbgEnd = 0, DbgPageSize = 0, DbgOrderSize = 0;
		if (!ExpandQFMDomainReadable(Domain)) {
			fprintf(stderr, "[EXP] wild-dom domks=%p domsz=%u stage=%u caller=%u\n",
				Domain.KeySpace, Domain.Size, PDZExpandStage, PDZExpandCallerId);
			fflush(stderr);
			FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
			if (F) {
				fprintf(F, "[%llu] [EXP] wild-dom domks=%p domsz=%u stage=%u caller=%u\n",
					(unsigned long long)GetTickCount64(),
					Domain.KeySpace, Domain.Size, PDZExpandStage, PDZExpandCallerId);
				fclose(F);
			}
			__try {
				if (Range.KeySpace != nullptr && Range.Size >= sizeof(unsigned int)) {
					GetUIntElement(Range) = UINT_MAX;
				}
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {}
			return;
		}
		__try {
			DbgEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_End));
			DbgPageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_PageSize));
			DbgOrderSize = GetEleOrderSize(GetEleOrder(Domain, QFM_Order));
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
		__try {
			ExpandQFMImpl(Domain, Range);
			return;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			unsigned int DbgCode = GetExceptionCode();
			fprintf(stderr, "[EXP] av code=0x%08X end=%u page=%u ord=%u domks=%p stage=%u caller=%u domsz=%u\n",
				DbgCode, DbgEnd, DbgPageSize, DbgOrderSize, Domain.KeySpace, PDZExpandStage, PDZExpandCallerId, Domain.Size);
			fflush(stderr);
			FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
			if (F) {
				fprintf(F, "[%llu] [EXP] av code=0x%08X end=%u page=%u ord=%u domks=%p stage=%u caller=%u domsz=%u\n",
					(unsigned long long)GetTickCount64(), DbgCode,
					DbgEnd, DbgPageSize, DbgOrderSize, Domain.KeySpace, PDZExpandStage, PDZExpandCallerId, Domain.Size);
				fclose(F);
			}
			// 不再向外抛：SEH 穿透持锁作用域不做 C++ 展开，lock_guard
			// 不析构会把 QFMLock 泄漏成跨线程死锁。回 UINT_MAX 哨兵，
			// 各调用方按哨兵跳过分派（坏槽不分配强过野写）。
			__try {
				if (Range.KeySpace != nullptr && Range.Size >= sizeof(unsigned int)) {
					GetUIntElement(Range) = UINT_MAX;
				}
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}
	}

	bool ExpandQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Domain.KeySpace == nullptr || Domain.Size < 3) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		ExpandQFMBody(Domain, Range);
		return true;
	}

	// 坏节点触碰体检（与 ServiceInspectQFlow 同款）：描述符完好但
	// 内层 KeySpace 野的节点在此 AV→false。薄 __try 壳（无对象展开）。
	__declspec(noinline) static int BadSubIndex(Element& Node)
{
	unsigned int FCount = GetEleOrderSize(Node);
	if (FCount > 16) { FCount = 16; }
	for (unsigned int F = 0; F < FCount; F++) {
		__try {
			Element& Sub = GetEleOrder(Node, F);
			if (Sub.KeySpace == nullptr || Sub.Size == 0) { continue; }
			volatile char T0 = Sub.KeySpace[0];
			volatile char T1 = Sub.KeySpace[Sub.Size - 1];
			(void)T0; (void)T1;
			if ((F == AntecedentQuestionOrder || F == PostQuestionOrder ||
				F == DomainTree || F == RangeTree) &&
				Sub.Size >= sizeof(Element) && Sub.Size % sizeof(Element) == 0) {
				unsigned int SCount = GetEleOrderSize(Sub);
				if (SCount > 64) { SCount = 64; }
				for (unsigned int S = 0; S < SCount; S++) {
					Element& SSub = GetEleOrder(Sub, S);
					if (SSub.KeySpace == nullptr || SSub.Size == 0) { continue; }
					volatile char U0 = SSub.KeySpace[0];
					volatile char U1 = SSub.KeySpace[SSub.Size - 1];
					(void)U0; (void)U1;
				}
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return (int)F; }
	}
	return -1;
}

__declspec(noinline) static bool SafeQuestionNodeTouch(Element& Node)
	{
		__try {
			unsigned int FCount = GetEleOrderSize(Node);
			if (FCount > 16) { FCount = 16; }
			for (unsigned int F = 0; F < FCount; F++) {
				Element& Sub = GetEleOrder(Node, F);
				if (Sub.KeySpace == nullptr || Sub.Size == 0) { continue; }
				volatile char T0 = Sub.KeySpace[0];
				volatile char T1 = Sub.KeySpace[Sub.Size - 1];
				(void)T0; (void)T1;
				if ((F == AntecedentQuestionOrder || F == PostQuestionOrder ||
				F == DomainTree || F == RangeTree) &&
				Sub.Size >= sizeof(Element) && Sub.Size % sizeof(Element) == 0) {
					unsigned int SCount = GetEleOrderSize(Sub);
					if (SCount > 64) { SCount = 64; }
					for (unsigned int S = 0; S < SCount; S++) {
						Element& SSub = GetEleOrder(Sub, S);
						if (SSub.KeySpace == nullptr || SSub.Size == 0) { continue; }
						volatile char U0 = SSub.KeySpace[0];
						volatile char U1 = SSub.KeySpace[SSub.Size - 1];
						(void)U0; (void)U1;
					}
				}
			}
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	// 启动体检清扫：引擎就绪后对主 QFM 全槽触碰——历史遗留坏节点
	// （旧构建竞态残留）按摘除语义清除：坏节点已不可读，直接清槽+
	// 空槽登记，链引用由后续链扫描的空判跳过。
	unsigned int SweepQuestionFlowMapFunction(Element& QFM)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(QFM, QFM_Parameter), QFM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(QFM, QFM_Parameter), QFM_PageSize));
		unsigned int PageCount = GetEleOrderSize(GetEleOrder(QFM, QFM_Order));
		unsigned int Swept = 0;
		for (unsigned int A = 0; A < End && PageSize > 0 && A / PageSize < PageCount; A++) {
			Element& Page = GetEleOrder(GetEleOrder(QFM, QFM_Order), A / PageSize);
			if (Page.KeySpace == nullptr || GetEleOrderSize(Page) <= A % PageSize) { continue; }
			Element& Node = GetEleOrder(Page, A % PageSize);
			if (NullElementSetTest(Node, NullElementSet)) { continue; }
			if (SafeQuestionNodeTouch(Node)) { continue; }
			// 坏节点：清描述符 + 空槽登记（LazyNumber 供 Expand 复用）。
			ZeroElementFunction(EmptyElement, Node);
			GetUIntElement(GetEleOrder(GetEleOrder(QFM, QFM_Parameter), QFM_LazyNumber))++;
			Swept++;
			fprintf(stderr, "[SWEEP] bad node at %u cleared\n", A);
			fflush(stderr);
		}
		if (Swept) {
			FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
			if (F) { fprintf(F, "[%llu] [SWEEP] swept=%u end=%u\n",
				(unsigned long long)GetTickCount64(), Swept, End); fclose(F); }
		}
		return Swept;
	}

	static void ExpandQFMImpl(Element& Domain, Element& Range)
	{
		PDZExpandStage = 1;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_End));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Domain, QFM_Order));

		// 空槽复用回收：LazyNumber>0 说明存在懒摘除空槽——先复用再扩尾，
		// End 仅在无洞时增长；节点地址永不搬迁，图外持有的地址引用
		// （Solution_AddNode/RemoveNode 序、PD 元素视图等）零失效面。
		// "描述符完好但 KeySpace 野"的坏槽读作空元素——复用即覆写修复。
		unsigned int LazyNumber = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_LazyNumber));
		if (LazyNumber > 0 && End > 0 && PageSize > 0) {
			PDZExpandStage = 2;
			Element ProbePair;
			NewOrderedPairFunction(EmptyElement, ProbePair);
			GetEleOrder(ProbePair, 1) |= Domain;
			Element Probe, HoleUInt;
			NewUIntElementFunction(EmptyElement, HoleUInt);
			Element PageU;
			NewUIntElementFunction(EmptyElement, PageU);
			GetUIntElement(PageU) = PageSize;
			for (unsigned int HoleAddr = 0;
				HoleAddr < End && HoleAddr / PageSize < OrderSize;
				HoleAddr++) {
				GetUIntElement(HoleUInt) = HoleAddr;
				GetEleOrder(ProbePair, 0) |= HoleUInt;
				ReadQuestionFlowMapFunction(ProbePair, Probe);
				// Reserved-slot veto: a hole that still anchors a live
				// Pending|Inspire post placeholder must not be recycled. Handing
				// it out again makes the new node overwrite that placeholder
				// before its capture chain runs, so the posted task is silently
				// lost ([POSTK] ret=1 with no matching [SCOPE] build, and every
				// post in a round reporting the same address).
				if (gQuestionFlowSlotReserve != nullptr &&
					gQuestionFlowSlotReserve(HoleAddr)) {
					ZeroElementFunction(EmptyElement, Probe);
					continue;
				}
				if (!NullElementSetTest(Probe, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Probe);
					continue;
				}
				ZeroElementFunction(EmptyElement, Probe);
				PDZExpandStage = 3;
				// 坏页自愈：空页整页重建；短页迁移保留可读槽。
				Element& HolePage = GetEleOrder(
					GetEleOrder(Domain, QFM_Order), HoleAddr / PageSize);
				if (HolePage.KeySpace == nullptr) {
					UIntNewElementOrderFunction(PageU, HolePage);
				}
				else if (GetEleOrderSize(HolePage) < PageSize) {
					// 迁移必须深拷贝：`&=` 只搬描述符指针，随后的
					// ReleaseElementFunction(HolePage) 会把那些子元素一起释放，
					// 新页里全是悬空描述符——后续 NewQuestionNode 往那些槽位写
					// 就是 AV（实证 addr=0xFFFFFFFFFFFFFFFF / 0x1A）。
					Element NewPage;
					UIntNewElementOrderFunction(PageU, NewPage);
					unsigned int OldN = GetEleOrderSize(HolePage);
					for (unsigned int Pi = 0; Pi < OldN; Pi++) {
						Element& SrcEl = GetEleOrder(HolePage, Pi);
						Element& DstEl = GetEleOrder(NewPage, Pi);
						if (NullElementSetTest(SrcEl, NullElementSet)) {
							NewQuestionNodeFunction(EmptyElement, DstEl);
							continue;
						}
						CopyElementFunction(SrcEl, DstEl);
					}
					// 补齐：短页剩下的槽位也要是合法节点，否则后续按 PageSize
					// 访问会读到未初始化的槽。
					for (unsigned int Pi = OldN; Pi < PageSize; Pi++) {
						NewQuestionNodeFunction(EmptyElement, GetEleOrder(NewPage, Pi));
					}
					ReleaseElementFunction(EmptyElement, HolePage);
					HolePage &= NewPage;
				}
				NewQuestionNodeFunction(EmptyElement,
					GetEleOrder(HolePage, HoleAddr % PageSize));
				GetUIntElement(Range) = HoleAddr;
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_LazyNumber))--;
				ReleaseElementFunction(EmptyElement, PageU);
				ReleaseElementFunction(EmptyElement, ProbePair);
				ReleaseElementFunction(EmptyElement, HoleUInt);
				return;
			}
			ReleaseElementFunction(EmptyElement, PageU);
			ReleaseElementFunction(EmptyElement, ProbePair);
			ReleaseElementFunction(EmptyElement, HoleUInt);
		}

		// End>=capacity 自愈扩页：原 == 判定漏掉 End 漂移越过容量
		// 的坏态——End/PageSize 越界即野读。按缺口扩足页数。
		if (PageSize == 0 || End >= PageSize * OrderSize) {
			PDZExpandStage = 4;
			if (PageSize == 0) {
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_PageSize)) = 16;
				PageSize = 16;
			}
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_ExpandSize));
			if (ExpandSize == 0) { ExpandSize = 1; }
			unsigned int NeedOrder = End / PageSize + 1 + ExpandSize;
			unsigned int AimOrder = (OrderSize + ExpandSize > NeedOrder) ?
				OrderSize + ExpandSize : NeedOrder;
			unsigned int midI;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element EleOrder;
			GetUIntElement(UIntElement) = AimOrder;
			UIntNewElementOrderFunction(UIntElement, EleOrder);

			GetUIntElement(UIntElement) = PageSize;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Domain, QFM_Order), midI);
			}
			for (midI; midI < AimOrder; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, QFM_Order));
			GetEleOrder(Domain, QFM_Order) &= EleOrder;
		}

		PDZExpandStage = 5;
		// 尾页自愈：扩页后仍校验——空页整页重建，短页迁移保留可读槽。
		{
			Element& TailPage = GetEleOrder(
				GetEleOrder(Domain, QFM_Order), End / PageSize);
			if (TailPage.KeySpace == nullptr ||
				End % PageSize >= GetEleOrderSize(TailPage)) {
				Element PageU2;
				NewUIntElementFunction(EmptyElement, PageU2);
				GetUIntElement(PageU2) = PageSize;
				if (TailPage.KeySpace == nullptr) {
					UIntNewElementOrderFunction(PageU2, TailPage);
				}
				else {
					Element NewPage;
					UIntNewElementOrderFunction(PageU2, NewPage);
					for (unsigned int Pi = 0; Pi < GetEleOrderSize(TailPage); Pi++) {
						GetEleOrder(NewPage, Pi) &= GetEleOrder(TailPage, Pi);
					}
					ReleaseElementFunction(EmptyElement, TailPage);
					TailPage &= NewPage;
				}
				ReleaseElementFunction(EmptyElement, PageU2);
			}
			NewQuestionNodeFunction(EmptyElement,
				GetEleOrder(TailPage, End % PageSize));
		}

		GetUIntElement(Range) = End;
		GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_End))++;
	}

	Map ExpandQuestionFlowMap(&QuestionFlowMap, &UIntSet, ExpandQuestionFlowMapFunction);

	bool DefragmentQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;

		PDZDefragStage = 1;
		unsigned int FEAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));

		if (FEAddress == UINT_MAX) {
			PDZDefragStage = 0;
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		unsigned int LeastAddress = End - GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		Element EmptyAddress;
		NewUIntElementFunction(EmptyElement, EmptyAddress);
		GetUIntElement(EmptyAddress) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));

		Element SwapElement;
		Element ZeroElement;

		unsigned int midI, midJ;
		unsigned int BackIndex;
		unsigned int NodeLastAddress, NodeNextAddress;
		unsigned int FirstNodeAddress, EndNodeAddress;

		for (midI = End - 1; midI >= LeastAddress; midI--) {
			PDZDefragMid = midI;
			PDZDefragStage = 2;
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;

			// 期二在飞免疫：Read 探状态——QN_Wait（执行中）节点不搬迁；
			// 压实下界抬到该槽之上，QFM_End 截断越过它会使活节点孤儿化。
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			unsigned int PeekState;
			if (!NullElementSetTest(ZeroElement, NullElementSet) &&
				SafeReadQuestionNodeState(ZeroElement, PeekState) && PeekState == QN_Wait) {
				ZeroElementFunction(EmptyElement, ZeroElement);
				LeastAddress = midI + 1;
				break;
			}
			ZeroElementFunction(EmptyElement, ZeroElement);

			PDZDefragStage = 3;
			GetQuestionFlowMapFunction(ParaPair, SwapElement);

			if (NullElementSetTest(SwapElement, NullElementSet)) {
				continue;
			}
			PDZDefragStage = 4;

			switch (GetUIntElement(GetEleOrder(SwapElement, MapActiveState)) & 0x7) {
			case QN_TraUntractable:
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

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, AntecedentQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ), NullElementSet)) {
					continue;
				}
				BackIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ | 0x1));
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ);
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet) &&
					ElementOrderSetTest(GetEleOrder(ZeroElement, PostQuestionOrder), ElementOrderSet) &&
					(BackIndex << 1) < GetEleOrderSize(GetEleOrder(ZeroElement, PostQuestionOrder))) {
					GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), BackIndex << 1))
						= GetUIntElement(EmptyAddress);
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, PostQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ), NullElementSet)) {
					continue;
				}
				BackIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ | 0x1));
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ);
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet) &&
					ElementOrderSetTest(GetEleOrder(ZeroElement, AntecedentQuestionOrder), ElementOrderSet) &&
					(BackIndex << 1) < GetEleOrderSize(GetEleOrder(ZeroElement, AntecedentQuestionOrder))) {
					GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), BackIndex << 1))
						= GetUIntElement(EmptyAddress);
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(SwapElement, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(SwapElement, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet) &&
					GetEleOrderSize(ZeroElement) > NextAddress) {
					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(EmptyAddress);
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), FirstNodeAddress)) = GetUIntElement(EmptyAddress);
			}
			if (NodeNextAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeNextAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet) &&
					GetEleOrderSize(ZeroElement) > LastAddress) {
					GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = GetUIntElement(EmptyAddress);
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), EndNodeAddress)) = GetUIntElement(EmptyAddress);
			}

			PDZDefragStage = 6;
			GetEleOrder(ParaPair, 0) |= EmptyAddress;
			GetEleOrder(ParaPair, 1) &= SwapElement;
			PutQuestionFlowMapFunction(ParaPair, Range);
			PDZDefragStage = 7;

			for (midJ = GetUIntElement(EmptyAddress) + 1; midJ < LeastAddress; midJ++) {
				GetUIntElement(UIntElement) = midJ;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (NullElementSetTest(ZeroElement, NullElementSet)) {
					GetUIntElement(EmptyAddress) = midJ;
					ZeroElementFunction(EmptyElement, ZeroElement);
					break;
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			if (midJ == LeastAddress) {
				break;
			}
		}

		ZeroElementFunction(EmptyElement, ZeroElement);

		PDZDefragStage = 8;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		unsigned int AimOrderSize = (LeastAddress + RetainSize * PageSize - 1) + 1;

		if (AimOrderSize < GetEleOrderSize(GetEleOrder(Range, QFM_Order))) {
			GetUIntElement(UIntElement) = AimOrderSize;
			Element EleOrder;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			for (midI = 0; midI < AimOrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, QFM_Order), midI);
			}
			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, QFM_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Order), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Order));
			GetEleOrder(Range, QFM_Order) &= EleOrder;
		}
		
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End)) = LeastAddress;
		PDZDefragStage = 0;

		return true;
	}

	Map DefragmentQuestionFlowMap(&NullElementSet, &QuestionFlowMap, DefragmentQuestionFlowMapFunction);

	bool GetQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_PageSize));

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_End));
		unsigned int PageNumber = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order));

		if (Address == UINT_MAX || Address >= End || PageSize == 0 ||
			Address / PageSize >= PageNumber) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map GetQuestionFlowMap(&OrderedPairSet, &NullElementSet, GetQuestionFlowMapFunction);

	bool PutQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));

		// 越界防线：陈旧/哨兵地址静默丢弃——裸 GetEleOrder 越界写
		// 会踩相邻堆元数据（Get/Read 已防御，Put 此前裸写）。
		if (Address == UINT_MAX || PageSize == 0 ||
			Address / PageSize >= GetEleOrderSize(GetEleOrder(Range, QFM_Order))) {
			return true;
		}
		// 入图结构断言：坏节点（内层 KeySpace 野）拒绝入图——问题
		// 前移到写入点，杜绝"入图即坏"的下游 AV 面。
		{
			Element& NodeIn = GetEleOrder(Domain, 1);
			if (!NullElementSetTest(NodeIn, NullElementSet) &&
				!SafeQuestionNodeTouch(NodeIn)) {
				{ Element& _MI = GetEleOrder(NodeIn, 2);
				unsigned int _N = _MI.Size < 48 ? _MI.Size : 48;
				fprintf(stderr, "[PUT-BAD] reject addr=%u mi=%.*s badsub=%d\n",
					Address, (int)_N, _MI.KeySpace ? _MI.KeySpace : "?",
					BadSubIndex(NodeIn));
			}
				fflush(stderr);
				return true;
			}
		}

		// 写回必须**深拷**：`&=` 只搬节点外层的 {Size, KeySpace} 描述符，
		// 槽位于是与调用方的临时节点共用同一块缓冲。调用方随后
		// `ZeroElementFunction(临时节点)` 一清，槽里的 MapInformation /
		// DomainTree / RangeTree 全部跟着变空（实测写回后立刻回读，
		// 结构在、内容全 0）。节点是长生命周期的图资产，必须自己持有。
		{
			Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order),
				Address / PageSize), Address % PageSize);
			Element& Src = GetEleOrder(Domain, 1);
			// 覆盖检测：清零**之前**先看槽里是谁。
			// 地址复用（槽已回收）是正常的；若槽里还有别的活跃节点，
			// 那就是覆盖 —— 会解释"捕获器只跑一次就再没出现"。
			// 只读不写，不改变业务行为。
			if (QN_DiagOn()) {
				static unsigned int s_Ov = 0;
				if (s_Ov < 60) {
					s_Ov++;
					char OMI[40] = { 0 }, NMI[40] = { 0 };
					unsigned int OSZ = 0, OSt = 0xFFFF;
					bool OEmpty = true;
					try {
						if (Slot.KeySpace != nullptr && Slot.Size >= 3 * sizeof(Element)) {
							OEmpty = false;
							OSZ = (unsigned)Slot.Size;
							Element& M0 = GetEleOrder(Slot, QuestionNode_Struct::MapInformation);
							if (M0.KeySpace != nullptr) {
								unsigned int L = M0.Size - 1 < 39 ? M0.Size - 1 : 39;
								memcpy(OMI, M0.KeySpace, L);
							}
							Element& S0 = GetEleOrder(Slot, QuestionNode_Struct::MapActiveState);
							if (S0.KeySpace != nullptr && S0.Size >= 4)
								OSt = GetUIntElement(S0) & 0x107;
						}
						Element& M1 = GetEleOrder(Src, QuestionNode_Struct::MapInformation);
						if (M1.KeySpace != nullptr) {
							unsigned int L = M1.Size - 1 < 39 ? M1.Size - 1 : 39;
							memcpy(NMI, M1.KeySpace, L);
						}
					}
					catch (...) {}
					fprintf(stderr, "[QFOv] addr=%u old=(%s st=0x%X sz=%u) new=%s%s%c",
						Address, OEmpty ? "" : OMI, OSt, OSZ, NMI,
						OEmpty ? "" : (strcmp(OMI, NMI) != 0 ? " COLLIDE" : " reuse"), 10);
					fflush(stderr);
				}
			}
			ZeroElementFunction(EmptyElement, Slot);
			if (Src.KeySpace != nullptr && Src.Size > 0) {
				Slot.KeySpace = new char[Src.Size];
				Slot.Size = Src.Size;
				memcpy(Slot.KeySpace, Src.KeySpace, Src.Size);
				if (QN_DiagOn()) {
					static unsigned int s_Wq = 0;
					if (s_Wq < 60) {
						s_Wq++;
						char WMI[40] = { 0 };
						unsigned int WTN = 0;
						try {
							if (GetEleOrderSize(Slot) > QuestionNode_Struct::DomainTree) {
								Element& M = GetEleOrder(Slot, QuestionNode_Struct::MapInformation);
								if (M.KeySpace != nullptr) {
									unsigned int L = M.Size - 1 < 39 ? M.Size - 1 : 39;
									memcpy(WMI, M.KeySpace, L);
								}
								Element& DT = GetEleOrder(Slot, QuestionNode_Struct::DomainTree);
								if (ElementOrderSetTest(DT, ElementOrderSet))
									WTN = (unsigned)GetEleOrderSize(DT);
							}
						}
						catch (...) {}
						fprintf(stderr, "[QFP] addr=%u mi=%s dtn=%u ssz=%u%c",
							Address, WMI, WTN, (unsigned)Slot.Size, 10);
						fflush(stderr);
					}
				}
			}
		}

		return true;
	}

	Map PutQuestionFlowMap(&OrderedPairSet, &QuestionFlowMap, PutQuestionFlowMapFunction);

	// GetExceptionInformation() may only be evaluated inside the __except
	// expression; this filter raises the report.
	static int ACoreReadFault(unsigned int Code, void* Info)
	{
		fprintf(stderr, "[CYCX] code=0x%08X info=%p%c", Code, Info, 10);
		fflush(stderr);
		return 1;
	}

	__declspec(noinline) static bool ReadQFMInner(Element& Domain, Element& Range)
	{
		__try {
		if (Domain.KeySpace == nullptr || GetEleOrderSize(Domain) < 2 ||
			GetEleOrder(Domain, 1).KeySpace == nullptr ||
			GetEleOrderSize(GetEleOrder(Domain, 1)) <= QFM_Parameter) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		Element& ParamRef = GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter);
		Element& FERef = GetEleOrder(GetEleOrder(Domain, 1), QFM_FEAddress);
		if (ParamRef.KeySpace == nullptr || ParamRef.Size != 6 * sizeof(Element) ||
			FERef.KeySpace == nullptr || FERef.Size != 8 * sizeof(Element)) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(ParamRef, QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(ParamRef, QFM_End));
		unsigned int PageNumber = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order));

		// 防御：无效/过期地址（并发摘除或构建异常）返回空元素而非越界解引用。
		if (Address == UINT_MAX || Address >= End || PageSize == 0 ||
			Address / PageSize >= PageNumber) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
		Element& PageRef = GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order), Address / PageSize);
		if (PageRef.KeySpace == nullptr ||
			Address % PageSize >= GetEleOrderSize(PageRef) ||
			GetEleOrder(PageRef, Address % PageSize).KeySpace == nullptr) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order), Address / PageSize), Address % PageSize);

		return true;
		}
		__except (ACoreReadFault(GetExceptionCode(), GetExceptionInformation()),
			EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[CYC] read-av\n");
			fflush(stderr);
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
	}

	bool ReadQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		bool R = ReadQFMInner(Domain, Range);
		// 读回出口指纹：节点 MI 与 `DomainTree` 项数。
		// 工厂侧已证明树是好的（`[DTF] srcn=1 dstn=1`），运行时却是 0 项，
		// 所以丢失必在"写回图 → 读回"之间。这里打读回侧实际拿到的项数，
		// 与写回侧（`[QFP]`）成对即可定位是哪一次拷贝丢的。
		if (QN_DiagOn()) {
			static unsigned int s_Rd = 0;
			if (s_Rd < 60) {
				s_Rd++;
				char MI[40] = { 0 };
				unsigned int TN = 0;
				try {
					if (Range.KeySpace == nullptr || Range.Size == 0 ||
						!ElementOrderSetTest(Range, ElementOrderSet) ||
						GetEleOrderSize(Range) <= QuestionNode_Struct::DomainTree) {
						fprintf(stderr, "[QFR] skip-shape rsz=%u%c", (unsigned)Range.Size, 10);
						fflush(stderr);
						return R;
					}
					Element& M = GetEleOrder(Range, QuestionNode_Struct::MapInformation);
					if (M.KeySpace != nullptr) {
						unsigned int L = M.Size - 1 < 39 ? M.Size - 1 : 39;
						memcpy(MI, M.KeySpace, L);
					}
					Element& DT = GetEleOrder(Range, QuestionNode_Struct::DomainTree);
					if (ElementOrderSetTest(DT, ElementOrderSet))
						TN = (unsigned)GetEleOrderSize(DT);
				}
				catch (...) {}
				fprintf(stderr, "[QFR] mi=%s dtn=%u rsz=%u%c", MI, TN, (unsigned)Range.Size, 10);
				fflush(stderr);
			}
		}
		return R;
	}

	Map ReadQuestionFlowMap(&OrderedPairSet, &NullElementSet, ReadQuestionFlowMapFunction);

	bool RemoveQuestionFlowMapNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;

		unsigned int Address = GetUIntElement(Domain);
		extern void PDZRetryForget(unsigned int, const void*);
		PDZRetryForget(Address, Range.KeySpace);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));

		if (QN_DiagOn()) { fprintf(stderr, "[RMVF] a=%u end=%u\n", Address, End); fflush(stderr); }

		if (Address >= End) {
			if (QN_DiagOn()) { fprintf(stderr, "[RMVF] a=%u skip=range\n", Address); fflush(stderr); }
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int FE = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Node;

		Element LinkNode;

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		ReadQuestionFlowMapFunction(ParaPair, Node);

		// 期二在飞免疫：空槽/坏槽无可移除；QN_Wait（执行中）节点拒绝
		// 摘链释放——执行体与回写路径仍按地址引用该节点，摘除即悬空。
		// 留待 QN_Success->Processed 后由正常回收路径摘除。
		unsigned int NdState;
		if (NullElementSetTest(Node, NullElementSet) ||
			!SafeReadQuestionNodeState(Node, NdState)) {
			if (QN_DiagOn()) { fprintf(stderr, "[RMVF] a=%u skip=null\n", Address); fflush(stderr); }
			ZeroElementFunction(EmptyElement, Node);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return true;
		}
		if (NdState == QN_Wait) {
			if (QN_DiagOn()) { fprintf(stderr, "[RMVF] a=%u skip=wait\n", Address); fflush(stderr); }
			ZeroElementFunction(EmptyElement, Node);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return true;
		}

		if (Address < FE) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty)) = Address;
		}

		// 悬挂引用清理：本地址被回收后会立刻被新节点复用，而别的节点
		// 的前驱/后继序里还记着这个地址——复用后就指向一个完全陌生的
		// 节点（实测：占位 ParadigmConclusionDerive 的前驱记着 5，
		// 5 回收后分给了 UIntDiv，于是它永远等一个"不是 Stage2"的节点：
		// [SCN] ante-wait a=6(ParadigmConclusionDerive) blk=5 bst=0x4 逐轮重复，
		// 链不再推进）。这里把指向本地址的引用置为 UINT_MAX（等价死前驱，
		// 判定侧已按"已满足"处理）。
		try {
			Element& AllOrder = GetEleOrder(Range, QFM_Order);
			for (unsigned int AP = 0; AP < GetEleOrderSize(AllOrder); AP++) {
				Element& APg = GetEleOrder(AllOrder, AP);
				if (NullElementSetTest(APg, NullElementSet) ||
					!ElementOrderSetTest(APg, ElementOrderSet)) continue;
				for (unsigned int AS = 0; AS < GetEleOrderSize(APg); AS++) {
					Element& ANd = GetEleOrder(APg, AS);
					if (NullElementSetTest(ANd, NullElementSet) ||
						!ElementOrderSetTest(ANd, ElementOrderSet)) continue;
					for (int Which = 0; Which < 2; Which++) {
						Element& Lnk = GetEleOrder(ANd,
							Which == 0 ? AntecedentQuestionOrder : PostQuestionOrder);
						if (NullElementSetTest(Lnk, NullElementSet) ||
							!ElementOrderSetTest(Lnk, ElementOrderSet)) continue;
						for (unsigned int LK = 0; LK + 1 < GetEleOrderSize(Lnk); LK += 2) {
							Element& LE = GetEleOrder(Lnk, LK);
							if (LE.KeySpace == nullptr ||
								LE.Size < sizeof(unsigned int)) continue;
							if (GetUIntElement(LE) == Address) {
								GetUIntElement(LE) = UINT_MAX;
							}
						}
					}
				}
			}
		}
		catch (...) {}


		// 脱链按链头实际指向而不按节点当前状态字：消费/墓碑路径
		// 会先改写状态再摘除（0x103 占位符被写成 0x101 后 RemoveNode
		// 走 Processed 分支），按状态选链会漏摘真链头——FE 头指向
		// 已释放槽，BusinessLive 永真、Reach 走查断在死头、补链
		// 重复 OrderAdd 放大腐化。节点最多居一链，四链头尾全查幂等。
		{
			Element& FEOrd = GetEleOrder(Range, QFM_FEAddress);
			unsigned int RmA = GetUIntElement(Domain);
			unsigned int RmL = GetUIntElement(GetEleOrder(Node, LastAddress));
			unsigned int RmN = GetUIntElement(GetEleOrder(Node, NextAddress));
			// Self-loop guard. A chain node must never point at itself, but
			// single-node chains have been observed with last==addr, next==MAX
			// ([PF0] rm a=6 RmN=4294967295 RmL=6). Removing such a node then
			// sets PendingF=RmN=MAX while PendingE=RmL=its own freed address,
			// leaving F=MAX/E=<dead> -- the head/tail mismatch that makes the
			// chain unwalkable and strands every later placeholder ([CHAIN]
			// F=4294967295 E=6). Collapse a self reference to MAX so both
			// ends clear together.
			if (RmL == RmA) RmL = UINT_MAX;
			if (RmN == RmA) RmN = UINT_MAX;
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_UntractableF)) == RmA) {
				GetUIntElement(GetEleOrder(FEOrd, QFM_UntractableF)) = RmN;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_UntractableE)) == RmA) {
				GetUIntElement(GetEleOrder(FEOrd, QFM_UntractableE)) = RmL;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_PendingF)) == RmA) {
				GetUIntElement(GetEleOrder(FEOrd, QFM_PendingF)) = RmN;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_PendingE)) == RmA) {
				GetUIntElement(GetEleOrder(FEOrd, QFM_PendingE)) = RmL;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_ProcessedF)) == RmA) {
				// Fingerprint: the business (QuestionMap) chains are only
				// reachable two ways -- a node's own completion (PushBack
				// moves Tractable->Processed) or this recycle sweep. When a
				// whole live graph collapses in one sweep, the only way to
				// tell "those nodes really finished" from "this Range is not
				// the map those addresses live in" is to print both the
				// recycled address and the map it was recycled from.
				if (QuestionFlowMapDiagOn()) {
					fprintf(stderr, "[RMP] rm=%u next=%u last=%u trF=%u ks=%p%c", RmA, RmN, RmL,
						GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF)),
						(void*)Range.KeySpace, 10);
					fflush(stderr);
				}
				GetUIntElement(GetEleOrder(FEOrd, QFM_ProcessedF)) = RmN;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_ProcessedE)) == RmA) {
				GetUIntElement(GetEleOrder(FEOrd, QFM_ProcessedE)) = RmL;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF)) == RmA) {
				if (QN_DiagOn()) {
					fprintf(stderr, "[RMHEAD] rm=%u head-now=%u next=%u last=%u%c", RmA, RmN,
						GetUIntElement(GetEleOrder(Node, NextAddress)),
						GetUIntElement(GetEleOrder(Node, LastAddress)), 10);
					fflush(stderr);
				}
				GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF)) = RmN;
			}
			if (GetUIntElement(GetEleOrder(FEOrd, QFM_TractableE)) == RmA) {
				GetUIntElement(GetEleOrder(FEOrd, QFM_TractableE)) = RmL;
			}
		}

		if (GetUIntElement(GetEleOrder(Node, LastAddress)) != UINT_MAX) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, LastAddress);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);
			if (!NullElementSetTest(LinkNode, NullElementSet)) {
				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(GetEleOrder(Node, NextAddress));
			}

			ZeroElementFunction(EmptyElement, LinkNode);
		}

		if (GetUIntElement(GetEleOrder(Node, NextAddress)) != UINT_MAX) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, NextAddress);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);
			if (!NullElementSetTest(LinkNode, NullElementSet)) {
				GetUIntElement(GetEleOrder(LinkNode, LastAddress)) = GetUIntElement(GetEleOrder(Node, LastAddress));
			}

			ZeroElementFunction(EmptyElement, LinkNode);
		}

		ZeroElementFunction(EmptyElement, Node);

		ReleaseQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), Address / PageSize), Address % PageSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber))++;

		if (QN_DiagOn()) { fprintf(stderr, "[RMVF] a=%u del st=%u\n", Address, NdState); fflush(stderr); }
		return true;
	}

	Map RemoveQuestionFlowMapNode(&UIntSet, &QuestionFlowMap, RemoveQuestionFlowMapNodeFunction);

	bool TurnOrderToActiveQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int NodeLastAddress;
		unsigned int NodeNextAddress;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ZeroElement;
		Element TurnNode;

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		ReadQuestionFlowMapFunction(ParaPair, TurnNode);

		NodeLastAddress = GetUIntElement(GetEleOrder(TurnNode, LastAddress));
		NodeNextAddress = GetUIntElement(GetEleOrder(TurnNode, NextAddress));
		if (NodeLastAddress != UINT_MAX) {
			GetUIntElement(UIntElement) = NodeLastAddress;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
			ZeroElementFunction(EmptyElement, ZeroElement);
		}
		else {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = NodeNextAddress;
		}
		if (NodeNextAddress != UINT_MAX) {
			GetUIntElement(UIntElement) = NodeNextAddress;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
			ZeroElementFunction(EmptyElement, ZeroElement);
		}
		else {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
		}

		NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		if (NodeLastAddress == UINT_MAX) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE))
				= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF))
				= GetUIntElement(Domain);
			GetUIntElement(GetEleOrder(TurnNode, LastAddress))
				= GetUIntElement(GetEleOrder(TurnNode, NextAddress))
				= UINT_MAX;
		}
		else {
			GetUIntElement(UIntElement) = NodeLastAddress;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(Domain);
			ZeroElementFunction(EmptyElement, ZeroElement);

			GetUIntElement(GetEleOrder(TurnNode, LastAddress)) = NodeLastAddress;
			GetUIntElement(GetEleOrder(TurnNode, NextAddress)) = UINT_MAX;

			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(Domain);
		}

		GetUIntElement(UIntElement) = QuestionNode_StateCode::QN_Tractable;
		SetQuestionNodeStateFunction(UIntElement, TurnNode);

		ZeroElementFunction(EmptyElement, TurnNode);

		return true;
	}

	Map TurnOrderToActiveQuestionFlowMap(&UIntSet, &QuestionFlowMap, TurnOrderToActiveQuestionFlowMapFunction);

	static unsigned int& ACoreDbgLinkCount()
	{
		static unsigned int N = 0;
		return N;
	}

	static unsigned int& ACoreDbgTailCount()
	{
		static unsigned int N = 0;
		return N;
	}

	bool OrderAddQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element KeyNode;

		Element LinkNode;
		// Resolve the chain-head/tail order ONCE. Every access below used to
		// re-walk GetEleOrder(Range, QFM_FEAddress), and a concurrent recycle
		// can swap that child between two reads of it: [CASEX] prints uf/ue
		// fine and the very next read of the SAME element AVs. Hoisting the
		// reference makes every read in this call hit one stable element.
		if (!ElementOrderSetTest(Range, ElementOrderSet) ||
			GetEleOrderSize(Range) <= QFM_FEAddress ||
			!ElementOrderSetTest(GetEleOrder(Range, QFM_FEAddress), ElementOrderSet) ||
			GetEleOrderSize(GetEleOrder(Range, QFM_FEAddress)) <= QFM_UntractableE) {
			ZeroElementFunction(EmptyElement, UIntElement);
			ZeroElementFunction(EmptyElement, ParaPair);
			return true;
		}
		Element& FE = GetEleOrder(Range, QFM_FEAddress);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		// FINGERPRINT: Domain is the node address. When it is out of the arena
		// (>= QFM_End) the read below walks past the page table and faults, and
		// the SEH wrapper in SafeLinkOffChainNode reports only "ok=0" - the
		// repair pass then silently gives up on a node that does exist.
		if (QN_DiagOn()) {
			Element& AP = GetEleOrder(Range, QFM_Parameter);
			unsigned int AE = AP.KeySpace != nullptr ?
				GetUIntElement(GetEleOrder(AP, QFM_End)) : 0xFFFFFFFFu;
			unsigned int AD = GetUIntElement(Domain);
			if (ACoreDbgLinkCount() < 12) {
				ACoreDbgLinkCount()++;
				fprintf(stderr, "[LINKX] addr=%u qfend=%u ok=%d%c", AD, AE,
					(int)(AD < AE), 10);
				fflush(stderr);
			}
		}
		ReadQuestionFlowMapFunction(ParaPair, KeyNode);

		switch (GetUIntElement(GetEleOrder(KeyNode, MapActiveState)) & 0x7) {
		case QN_TraUntractable:
		case QN_Untractable:

			if (GetUIntElement(GetEleOrder(FE, QFM_UntractableF)) == UINT_MAX) {
				if (QN_DiagOn()) {
					static unsigned int s_Link = 0;
					if (s_Link < 8) {
						s_Link++;
						fprintf(stderr, "[LINK] newhead a=%u ordsz=%u fk=%d%c",
							GetUIntElement(Domain),
							GetEleOrderSize(GetEleOrder(Range, QFM_Order)),
							GetEleOrder(FE, QFM_UntractableF).KeySpace != nullptr,
							10);
						fflush(stderr);
					}
				}
				GetUIntElement(GetEleOrder(FE, QFM_UntractableE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(FE, QFM_UntractableF)) = GetUIntElement(Domain);
				if (QN_DiagOn()) {
					static unsigned int s_Link2 = 0;
					if (s_Link2 < 8) {
						s_Link2++;
						fprintf(stderr, "[LINK] head-now=%u%c",
							GetUIntElement(GetEleOrder(FE, QFM_UntractableF)), 10);
						fflush(stderr);
					}
				}

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(FE, QFM_UntractableE));
				if (QN_DiagOn()) {
					Element& PP0 = GetEleOrder(Range, QFM_Parameter);
					unsigned int E0 = PP0.KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(PP0, QFM_End)) : 0u;
					unsigned int PS0 = PP0.KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(PP0, QFM_PageSize)) : 0u;
					unsigned int PG0 = GetEleOrderSize(GetEleOrder(Range, QFM_Order));
					unsigned int TAIL = GetUIntElement(UIntElement);
					if (ACoreDbgTailCount() < 16) {
						ACoreDbgTailCount()++;
						fprintf(stderr, "[TAILX] tail=%u end=%u ps=%u pgs=%u ok=%d%c",
							TAIL, E0, PS0, PG0,
							(int)(TAIL < E0 && PS0 != 0 && TAIL / PS0 < PG0), 10);
						fflush(stderr);
					}
				}
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, LinkNode);
				// 死尾自愈：链尾槽已被移除时按空链重启本链——原实现会
				// 把新节点追加到死尾后成不可达孤儿（tractable 挂死根因）。
				if (NullElementSetTest(LinkNode, NullElementSet)) {
					GetUIntElement(GetEleOrder(FE, QFM_UntractableE)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(FE, QFM_UntractableF)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
				}
				else {
				// LinkNode is a fresh local: when ReadQFMInner bails out on a
				// shape check it returns an element with KeySpace == nullptr
				// WITHOUT throwing, so NullElementSetTest is the only signal
				// that the tail slot is unusable. Writing NextAddress through a
				// null KeySpace here is the 0xC0000005 the repair pass sees as
				// "ok=0" - the node then never rejoins the chain and freezes.
				if (LinkNode.KeySpace == nullptr ||
					!ElementOrderSetTest(LinkNode, ElementOrderSet) ||
					GetEleOrderSize(LinkNode) <= NextAddress) {
					ZeroElementFunction(EmptyElement, LinkNode);
					GetUIntElement(GetEleOrder(FE, QFM_UntractableE)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(FE, QFM_UntractableF)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
					goto utra_done;
				}
				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(FE, QFM_UntractableE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(FE, QFM_UntractableE)) = GetUIntElement(Domain);

				}
			utra_done:;
			}

			break;

		case QN_Pending:

			if (GetUIntElement(GetEleOrder(FE, QFM_PendingE)) == UINT_MAX) {
				
				GetUIntElement(GetEleOrder(FE, QFM_PendingE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(FE, QFM_PendingF)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(FE, QFM_PendingE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);
				// 死尾自愈：链尾槽已被移除时按空链重启本链——原实现会
				// 把新节点追加到死尾后成不可达孤儿（tractable 挂死根因）。
				if (NullElementSetTest(LinkNode, NullElementSet)) {
					GetUIntElement(GetEleOrder(FE, QFM_PendingE)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(FE, QFM_PendingF)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
				}
				else {


				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(FE, QFM_PendingE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(FE, QFM_PendingE)) = GetUIntElement(Domain);

				}
			}

			break;

		case QN_Processed:

			if (GetUIntElement(GetEleOrder(FE, QFM_ProcessedE)) == UINT_MAX) {
				
				GetUIntElement(GetEleOrder(FE, QFM_ProcessedE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(FE, QFM_ProcessedF)) = GetUIntElement(Domain);
			
				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(FE, QFM_ProcessedE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);
				// 死尾自愈：链尾槽已被移除时按空链重启本链——原实现会
				// 把新节点追加到死尾后成不可达孤儿（tractable 挂死根因）。
				if (NullElementSetTest(LinkNode, NullElementSet)) {
					GetUIntElement(GetEleOrder(FE, QFM_ProcessedE)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(FE, QFM_ProcessedF)) = GetUIntElement(Domain);
					GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
				}
				else {


				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(FE, QFM_ProcessedE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(FE, QFM_ProcessedE)) = GetUIntElement(Domain);

				}
			}

			break;

		default:

			if (GetUIntElement(GetEleOrder(FE, QFM_TractableE)) == UINT_MAX) {

				GetUIntElement(GetEleOrder(FE, QFM_TractableE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(FE, QFM_TractableF)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(FE, QFM_TractableE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);
				// 死尾自愈：链尾槽已被移除时按空链重启本链——原实现会
				// 把新节点追加到死尾后成不可达孤儿（tractable 挂死根因）。
				if (NullElementSetTest(LinkNode, NullElementSet)) {
					// Dead-tail restart. Only the TAIL may be reseated here.
					//
					// The head is a different fact: if the tail slot was
					// removed while the head still names a live node, that
					// head is correct and overwriting it silently drops every
					// node between it and this new one - measured as trF
					// jumping 1 -> 0 while node 1 was still pending.
					fprintf(stderr, "[DEADTAIL] a=%u head=%u tail=%u%c", GetUIntElement(Domain),
						GetUIntElement(GetEleOrder(FE, QFM_TractableF)),
						GetUIntElement(GetEleOrder(FE, QFM_TractableE)), 10);
					fflush(stderr);
					GetUIntElement(GetEleOrder(FE, QFM_TractableE)) = GetUIntElement(Domain);
					if (GetUIntElement(GetEleOrder(FE, QFM_TractableF)) == UINT_MAX) {
						GetUIntElement(GetEleOrder(FE, QFM_TractableF)) = GetUIntElement(Domain);
					}
					GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
				}
				else {


				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(FE, QFM_TractableE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(FE, QFM_TractableE)) = GetUIntElement(Domain);
				}
			}

			break;
		}

		ZeroElementFunction(EmptyElement, KeyNode);

		return true;
	}

	Map OrderAddQuestionFlowMap(&UIntSet, &QuestionFlowMap, OrderAddQuestionFlowMapFunction);

	bool FirstTractableQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_TractableF));

		return true;
	}

	Map FirstTractableQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstTractableQuestionFlowMapFunction);

	bool FirstPendingQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_PendingF));

		return true;
	}

	Map FirstPendingQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstPendingQuestionFlowMapFunction);

	bool FirstProcessedQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_ProcessedF));

		return true;
	}

	Map FirstProcessedQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstProcessedQuestionFlowMapFunction);

	bool FirstUntractableQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_UntractableF));

		return true;
	}

	Map FirstUntractableQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstUntractableQuestionFlowMapFunction);

	__declspec(noinline) static bool NextQFMInner(Element& Domain, Element& Range)
	{
		__try {
		// 入口参数防御：Domain[1]（QFM）或其参数槽失效时按链尾返回，
		// 避免对悬空/失效元素解引用（坏链/旧引擎 Range 经此进入）。
		if (Domain.KeySpace == nullptr || GetEleOrderSize(Domain) < 2) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		Element& QFMRef = GetEleOrder(Domain, 1);
		if (QFMRef.KeySpace == nullptr || GetEleOrderSize(QFMRef) <= QFM_Parameter ||
			GetEleOrderSize(QFMRef) <= QFM_Order) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		// QFM 结构校验：引擎 redeploy/释放后旧 QFM 槽可能被回收覆写，
		// 垃圾描述符可通过非空检查——用参数/FE 槽的精确结构尺寸识别。
		Element& ParamRef = GetEleOrder(QFMRef, QFM_Parameter);
		Element& FERef = GetEleOrder(QFMRef, QFM_FEAddress);
		if (ParamRef.KeySpace == nullptr || ParamRef.Size != 6 * sizeof(Element) ||
			FERef.KeySpace == nullptr || FERef.Size != 8 * sizeof(Element) ||
			GetEleOrderSize(ParamRef) <= QFM_PageSize) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(ParamRef, QFM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		// 坏链防御：地址越界/页表缺失/槽位已释放 → 视为链尾，
		// 使所有链遍历跳过坏项而非对空 KeySpace 解引用。
		Element& OrderRef = GetEleOrder(GetEleOrder(Domain, 1), QFM_Order);
		if (Address == UINT_MAX || PageSize == 0 ||
			OrderRef.KeySpace == nullptr ||
			Address / PageSize >= GetEleOrderSize(OrderRef)) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		Element& PageRef = GetEleOrder(OrderRef, Address / PageSize);
		if (PageRef.KeySpace == nullptr ||
			Address % PageSize >= GetEleOrderSize(PageRef)) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		Element& NodeRef = GetEleOrder(PageRef, Address % PageSize);
		if (NodeRef.KeySpace == nullptr ||
			NextAddress >= GetEleOrderSize(NodeRef)) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		unsigned int NextA = GetUIntElement(GetEleOrder(NodeRef, NextAddress));
		// 期二 1-环熔断：节点自指必为链写损坏——按链端返回，
		// 阻断所有遍历 while(1) 在同一节点上空转。
		if (NextA == Address) {
			fprintf(stderr, "[CYC] next-self addr=%u\n", Address);
			fflush(stderr);
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		GetUIntElement(Range) = NextA;

		return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
	}

	bool NextQuestionFlowMapAddressFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return NextQFMInner(Domain, Range);
	}

	Map NextQuestionFlowMapAddress(&OrderedPairSet, &UIntSet, NextQuestionFlowMapAddressFunction);


	// Append one off-chain TraUntractable node back onto the Untractable
	// chain.  Used by the repair pass: state and chain position must agree,
	// otherwise neither the head-walk nor the successor scan can reach it.
	// GetExceptionInformation() may only be evaluated inside the __except
	// expression, so the report is raised from a filter function.
	static int ACoreLinkFault(unsigned int Code, void* Info, unsigned int Addr)
	{
		fprintf(stderr, "[LINKEX] addr=%u code=0x%08X info=%p%c",
			Addr, Code, Info, 10);
		fflush(stderr);
		return 1;	// EXCEPTION_EXECUTE_HANDLER
	}

	__declspec(noinline) static bool SafeLinkOffChainNode(Element& Addr,
		Element& QF, Element& Ok)
	{
		__try {
			OrderAddQuestionFlowMapFunction(Addr, QF);
			GetBoolElement(Ok) = true;
			return true;
		}
		__except (ACoreLinkFault(GetExceptionCode(),
			GetExceptionInformation(), GetUIntElement(Addr)),
			EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	// Relink a node that holds an untractable-family state but is not reachable
	// from the chain head.
	//
	// Why this cannot go through OrderAddQuestionFlowMapFunction: that function
	// re-reads the node's state and dispatches on it, so a node already marked
	// Untractable/TraUntractable takes the SPLICE branch, which appends it to
	// the tail - and if the node is the tail itself (a one-node chain, or a
	// chain whose tail is this node) the splice writes NextAddress into the
	// node being linked and then faults on the stale tail. The symptom is
	// `[LINKEX] addr=N code=0xC0000005` followed by the node staying off-chain
	// forever, which from the solution side reads as "the primitive never ran".
	//
	// The repair pass knows the chain it wants (by the node's own state), so it
	// links directly: tail.Next = addr, addr.Next = UINT_MAX, tail = addr.
	// Returns false when the tail slot itself is unusable - the caller then
	// restarts the chain at this node instead of dropping it.
	__declspec(noinline) static bool SafeRepairLinkNode(unsigned int AddrU,
		unsigned int Front, unsigned int Back, Element& QF)
	{
		__try {
			using namespace QuestionFlowMap_Struct;
			using namespace QuestionNode_Struct;
			Element& Param = GetEleOrder(QF, QFM_Parameter);
			if (Param.KeySpace == nullptr) return false;
			unsigned int PS = GetUIntElement(GetEleOrder(Param, QFM_PageSize));
			unsigned int End = GetUIntElement(GetEleOrder(Param, QFM_End));
			if (PS == 0 || AddrU >= End) return false;
			Element& Ord = GetEleOrder(QF, QFM_Order);
			if (!ElementOrderSetTest(Ord, ElementOrderSet)) return false;
			if (AddrU / PS >= GetEleOrderSize(Ord)) return false;
			Element& Page = GetEleOrder(Ord, AddrU / PS);
			if (Page.KeySpace == nullptr || AddrU % PS >= GetEleOrderSize(Page)) return false;
			Element& Node = GetEleOrder(Page, AddrU % PS);
			if (NullElementSetTest(Node, NullElementSet)) return false;
			if (!ElementOrderSetTest(Node, ElementOrderSet) ||
				GetEleOrderSize(Node) <= NextAddress) return false;
			Element& FE = GetEleOrder(QF, QFM_FEAddress);
			if (FE.KeySpace == nullptr || GetEleOrderSize(FE) <= Back) return false;

			// ★ 已经在链**头**且没有前驱的节点不要再"重连"：下面那句
			// `Node.NextAddress = UINT_MAX` 会把它从链头挤掉，
			// 于是 `[ALLOTQ] head=` 变成别的地址，链头节点永远不派单
			// （实测捕获器 `DbgCatchKeyedPending` 在 a=0，而派单起点是 4）。

			GetUIntElement(GetEleOrder(Node, NextAddress)) = UINT_MAX;

			unsigned int Tail = GetUIntElement(GetEleOrder(FE, Back));
			bool Head = (Tail == UINT_MAX || Tail == AddrU);
			if (!Head && Tail < End) {
				Element& TP = GetEleOrder(Ord, Tail / PS);
				if (TP.KeySpace != nullptr && Tail % PS < GetEleOrderSize(TP)) {
					Element& TN = GetEleOrder(TP, Tail % PS);
					if (!NullElementSetTest(TN, NullElementSet) &&
						ElementOrderSetTest(TN, ElementOrderSet) &&
						GetEleOrderSize(TN) > NextAddress) {
						GetUIntElement(GetEleOrder(TN, NextAddress)) = AddrU;
					}
					else {
						Head = true;
					}
				}
				else {
					Head = true;
				}
			}
			GetUIntElement(GetEleOrder(FE, Back)) = AddrU;
			if (Head || GetUIntElement(GetEleOrder(FE, Front)) == UINT_MAX) {
				GetUIntElement(GetEleOrder(FE, Front)) = AddrU;
			}
			return true;
		}
		__except (ACoreLinkFault(GetExceptionCode(),
			GetExceptionInformation(), AddrU),
			EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	bool BackPushQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		unsigned int midI, midJ;
		unsigned int PostQuestionOrderSize;

		// Range(QFM) 结构校验：失效/垃圾 QFM 元素直接按空链返回，
		// 避免引擎 redeploy 后节点遗留 Range 进入时裸解引用。
		if (Range.KeySpace == nullptr || Range.Size != 3 * sizeof(Element)) {
			return true;
		}
		{
			Element& ParamChk = GetEleOrder(Range, QFM_Parameter);
			Element& FEChk = GetEleOrder(Range, QFM_FEAddress);
			if (ParamChk.KeySpace == nullptr || ParamChk.Size != 6 * sizeof(Element) ||
				FEChk.KeySpace == nullptr || FEChk.Size != 8 * sizeof(Element)) {
				return true;
			}
		}

		// 参数槽字段 sanity：槽内元素可能为残留垃圾描述符，
		// PageSize/End 取合理域外值即视为坏 QFM 直接返回。
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		unsigned int QFMEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		// Always-on: the three chain heads are the only entry points the pump
		// dispatches from. A node that is on the Tractable chain but whose
		// head pointer is UINT_MAX is unreachable and will never run - which
		// looks identical to "the primitive is broken" from the outside.
		{
			// Print on CHANGE only: a fixed budget of N lines runs out long
			// before the interesting round, which is exactly how the earlier
			// "probe shows nothing" conclusions went wrong.
			Element& FEH = GetEleOrder(Range, QFM_FEAddress);
			unsigned int T1 = GetUIntElement(GetEleOrder(FEH, QFM_TractableF));
			unsigned int T2 = GetUIntElement(GetEleOrder(FEH, QFM_TractableE));
			unsigned int T3 = GetUIntElement(GetEleOrder(FEH, QFM_UntractableF));
			unsigned int T4 = GetUIntElement(GetEleOrder(FEH, QFM_UntractableE));
			// Keyed by the map's own KeySpace: two live QFMs alternate here, and
			// a single shared "previous value" set makes them look like one map
			// toggling, which sends the reader after the wrong object.
			static void* pKs = nullptr, *pKs2 = nullptr;
			static unsigned int p1 = UINT_MAX, p2 = UINT_MAX, p3 = UINT_MAX, p4 = UINT_MAX;
			static unsigned int p1b = UINT_MAX, p2b = UINT_MAX, p3b = UINT_MAX, p4b = UINT_MAX;
			Element& KsE = GetEleOrder(Range, QFM_Order);
			void* ThisKs = KsE.KeySpace;
			bool First = (pKs == nullptr || pKs == ThisKs);
			if (First) {
				if (T1 == p1 && T2 == p2 && T3 == p3 && T4 == p4) goto heads_done;
				pKs = ThisKs; p1 = T1; p2 = T2; p3 = T3; p4 = T4;
			}
			else {
				if (T1 == p1b && T2 == p2b && T3 == p3b && T4 == p4b) goto heads_done;
				pKs2 = ThisKs; p1b = T1; p2b = T2; p3b = T3; p4b = T4;
			}
			if (QN_DiagOn()) {
				fprintf(stderr, "[HEADSX] ks=%p trF=%u trE=%u unF=%u unE=%u end=%u%c",
					ThisKs, T1, T2, T3, T4, QFMEnd, 10);
				fflush(stderr);
			}
			heads_done:;
		}
		if (PageSize == 0 || PageSize > 65536 || QFMEnd > 0x10000000) {
			return true;
		}
		Element& QFMOrderRef = GetEleOrder(Range, QFM_Order);
		// 坏链地址消毒：越界/页表缺失/页槽缺失/节点已释放均视为坏地址，
		// 使链写路径走 UINT_MAX 分支而非裸解引用。
		auto BadAddr = [&](unsigned int A)->bool {
			if (A == UINT_MAX || PageSize == 0 || A >= QFMEnd) {
				return true;
			}
			Element* Pg = SafeEleOrderAt(QFMOrderRef, A / PageSize);
			if (Pg == nullptr) {
				return true;
			}
			Element* Nd = SafeEleOrderAt(*Pg, A % PageSize);
			if (Nd == nullptr) {
				return true;
			}
			unsigned int St;
			return Nd->KeySpace == nullptr || Nd->Size != 9 * sizeof(Element) ||
				!SafeReadQuestionNodeState(*Nd, St);
		};

		unsigned int NodeAddress;
		unsigned int NodeLastAddress, NodeNextAddress;

		unsigned int PostAddress;

		unsigned int CycleNextAddress;

		NodeAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));

		unsigned int PostAddressArray[64];
		unsigned int PostNumber = 0;

		unsigned int PostAddAddress;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element TractableNode;

		unsigned int UIntTest = UINT_MAX;

		Element* EleTest;

		// 期二环判：链长不可能超过 QFM_End——超限即成环，跳出并留指纹。
		unsigned int ChainCap = QFMEnd + 64;
		unsigned int ChainIter = 0;

		while (1) {
			if (NodeAddress == UINT_MAX) {
				break;
			}
			if (++ChainIter > ChainCap) {
				fprintf(stderr, "[CYC] backpush addr=%u cap=%u\n", NodeAddress, ChainCap);
				fflush(stderr);
				break;
			}

			if (BadAddr(NodeAddress)) {
				break;
			}
			TractableNode |= GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), NodeAddress / PageSize), NodeAddress % PageSize);
			
			CycleNextAddress = GetUIntElement(GetEleOrder(TractableNode, NextAddress));

			if ((GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & 0x7) == QN_Success) {

				Element* EleTest = &GetEleOrder(TractableNode, MapInformation);

				NodeLastAddress = GetUIntElement(GetEleOrder(TractableNode, LastAddress));
				NodeNextAddress = GetUIntElement(GetEleOrder(TractableNode, NextAddress));
				if (NodeLastAddress == NodeAddress) NodeLastAddress = UINT_MAX;
				if (NodeNextAddress == NodeAddress) NodeNextAddress = UINT_MAX;
				const bool WasTrHead =
					(GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) == NodeAddress);
				const bool WasTrTail =
					(GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) == NodeAddress);

				if (!WasTrHead && NodeLastAddress != UINT_MAX && !BadAddr(NodeLastAddress)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress)) =
						NodeNextAddress;
				}
				else {
					if (QN_DiagOn()) {
						fprintf(stderr, "[SUCCHEAD] last=MAX next=%u%c", NodeNextAddress, 10);
						fflush(stderr);
					}
					NodeLastAddress = UINT_MAX;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = NodeNextAddress;
				}

				if (!WasTrTail && NodeNextAddress != UINT_MAX && !BadAddr(NodeNextAddress)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeNextAddress / PageSize), NodeNextAddress % PageSize), LastAddress)) =
						NodeLastAddress;
				}
				else {
					NodeNextAddress = UINT_MAX;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) =
						WasTrHead ? UINT_MAX : NodeLastAddress;
				}

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));

				if (NodeLastAddress == UINT_MAX || BadAddr(NodeLastAddress)) {
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE))
						= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF))
						= NodeAddress;
					GetUIntElement(GetEleOrder(TractableNode, NextAddress)) 
					= GetUIntElement(GetEleOrder(TractableNode, LastAddress)) = UINT_MAX;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
						= NodeAddress;
					GetUIntElement(GetEleOrder(TractableNode, LastAddress)) = NodeLastAddress;
					GetUIntElement(GetEleOrder(TractableNode, NextAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = NodeAddress;
				}

				PostQuestionOrderSize = ElementOrderSetTest(GetEleOrder(TractableNode, PostQuestionOrder), ElementOrderSet)
					? GetEleOrderSize(GetEleOrder(TractableNode, PostQuestionOrder)) : 0;
                // A node that just settled but has no successors is the
                // direct evidence of a chain break.  Filter out the control
                // plane (bootstrap / route / polling) so only business maps
                // are reported.
                if (QN_DiagOn()) {
                    static unsigned int s_NoPost = 0;
                    if (PostQuestionOrderSize == 0 && s_NoPost < 8) {
                        char NMI2[48] = { 0 };
                        try {
                            Element& MI2 = GetEleOrder(TractableNode, MapInformation);
                            if (MI2.KeySpace != nullptr && MI2.Size > 0) {
                                unsigned int ML2 = MI2.Size - 1 < 47 ? MI2.Size - 1 : 47;
                                memcpy(NMI2, MI2.KeySpace, ML2);
                            }
                        }
                        catch (...) {}
                        bool Infra = false;
                        const char* SKIP2[5] = { "Bootstrap", "ServiceRoute",
                            "KRSPolling", "Dbg", "Service" };
                        for (unsigned int si2 = 0; si2 < 5; si2++) {
                            if (strncmp(NMI2, SKIP2[si2], strlen(SKIP2[si2])) == 0) {
                                Infra = true; break;
                            }
                        }
                        if (!Infra) {
                            s_NoPost++;
                            fprintf(stderr, "[PB] no-post a=%u mi=%s%c",
                                NodeAddress, NMI2, 10);
                            fflush(stderr);
                        }
                        // Dump the Untractable chain head and the first
                        // few members: a node that never shows up in
                        // [PROM] blk is simply not reachable from here.
                        {
                            static unsigned int s_ChainDump = 0;
                            if (!Infra && s_ChainDump < 3) {
                                s_ChainDump++;
                                unsigned int UF = GetUIntElement(GetEleOrder(
                                    GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
                                fprintf(stderr, "[PB] utraF=%u chain:", UF);
                                unsigned int CA = UF, CI = 0;
                                while (CA != UINT_MAX && CI < 16 && !BadAddr(CA)) {
                                    Element& CN = GetEleOrder(GetEleOrder(
                                        GetEleOrder(Range, QFM_Order), CA / PageSize),
                                        CA % PageSize);
                                    unsigned int CS = GetUIntElement(
                                        GetEleOrder(CN, MapActiveState)) & 0x7;
                                    fprintf(stderr, " %u:0x%X", CA, CS);
                                    CA = GetUIntElement(GetEleOrder(CN, NextAddress));
                                    CI++;
                                }
                                fputc(10, stderr);
                                fflush(stderr);
                            }
                        }
                        // Trace business maps that just settled: shows
                        // whether SolutionFactory actually wired the
                        // graph-2 edges into PostQuestionOrder.
                        static unsigned int s_Settle = 0;
                        if (!Infra && s_Settle < 24) {
                            s_Settle++;
                            fprintf(stderr, "[PB] settle a=%u mi=%s post=%u:",
                                NodeAddress, NMI2, PostQuestionOrderSize);
                            for (unsigned int pi2 = 0;
                                 pi2 < PostQuestionOrderSize && pi2 < 16; pi2 += 2) {
                                fprintf(stderr, " %u", GetUIntElement(GetEleOrder(
                                    GetEleOrder(TractableNode, PostQuestionOrder), pi2)));
                            }
                            fputc(10, stderr);
                            fflush(stderr);
                        }
                    }
                }

				for (midI = 0; midI < PostQuestionOrderSize; midI+=2) {

					PostAddress = GetUIntElement(GetEleOrder(GetEleOrder(TractableNode, PostQuestionOrder), midI));

					for (midJ = 0; midJ < PostNumber; midJ++) {
						if (PostAddress == PostAddressArray[midJ]) {
							break;
						}
					}

					if (midJ == PostNumber) {
						if (PostNumber >= (sizeof(PostAddressArray) / sizeof(PostAddressArray[0]))) {
							fprintf(stderr, "[PB] post-overflow addr=%u\n", PostAddress);
							fflush(stderr);
						}
						else {
							PostAddressArray[PostNumber] = PostAddress;
							PostNumber++;
						}
					}
				}

				GetUIntElement(UIntElement) = QN_Processed;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);
			}

			ZeroElementFunction(EmptyElement, TractableNode);

			NodeAddress = CycleNextAddress;
		}

		bool PendingState;
		Element* UntractableEle;
		unsigned int UntractableAddress;
		unsigned int TractableAddress;

		// 兜底提升：前驱被 SolutionReplace/Recycle 先行摘除时，后继不
		// 在本轮 PostAddressArray——把整条不可执行链追加进评估集，
		// 死前驱（空/越界/QN_Zero）已满足的节点可被兜底晋升。
		// Repair pass: a node whose state no longer matches the chain it
		// sits on is invisible to both the head-walk above and the head
		// scan below, so its successors freeze forever.  Walk the whole
		// QFM arena instead of the chain and re-enqueue any TraUntractable
		// node that is not reachable from the Untractable head.
		{
			unsigned int QFMEnd2 = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
			unsigned int PS2 = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
			unsigned int PageN2 = GetEleOrderSize(GetEleOrder(Range, QFM_Order));
			if (PS2 != 0 && QFMEnd2 != 0) {
				static unsigned int s_Repair = 0;
				for (unsigned int ai2 = 0; ai2 < QFMEnd2; ai2++) {
					if (ai2 / PS2 >= PageN2) break;
					Element& PN2 = GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order),
						ai2 / PS2), ai2 % PS2);
					if (NullElementSetTest(PN2, NullElementSet)) continue;
					unsigned int ST2 = GetUIntElement(GetEleOrder(PN2, MapActiveState)) & 0x7;
					if (ST2 != QN_TraUntractable && ST2 != QN_Untractable &&
						ST2 != QN_Tractable && ST2 != QN_Pending) continue;
					// Already reachable from its matching chain head? Skip.
					// (ST2==QN_Tractable must check QFM_TractableF rather than QFM_UntractableF;
					// checking QFM_UntractableF falsely relinked live Tractable nodes onto
					// TractableE and corrupted LastAddress, causing Recycle to follow into Tractable!)
					if (ST2 != QN_Pending) {
						unsigned int CheckHeadSlot = (ST2 == QN_Tractable)
							? QFM_TractableF : QFM_UntractableF;
						unsigned int UH = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), CheckHeadSlot));
						unsigned int CI2 = 0;
						bool OnChain = false;
						while (UH != UINT_MAX && CI2++ < ChainCap) {
							if (UH == ai2) { OnChain = true; break; }
							if (BadAddr(UH)) break;
							Element& CN2 = GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order),
								UH / PS2), UH % PS2);
							UH = GetUIntElement(GetEleOrder(CN2, NextAddress));
						}
						if (OnChain) continue;
					}
					// ★ Pending 不是链成员，也不是"可派单"状态：AllotPD 只沿
					// Tractable 链派单，BackPush 兜底扫只认 Untractable/
					// TraUntractable/Tractable，捕获器只认 0x103/0x104。于是
					// 图内被判成 Pending 的业务节点三个出口全断，永久冻结
					// （实证 ContextMaintainPut 恒 0x3，下游 Get/UIntSub 全部
					// 0x7 待前驱）。这里给它补一条出口：前驱全部落定即提升为
					// Tractable，等价于 Untractable 走的那条路。
					// ★ 带 Inspire 位的 Pending 是**等人的占位**，不能晋升。
					//
					// 晋升会把节点搬去 Tractable 链（SafeRepairLinkNode 到
					// QFM_TractableF/E），而捕获器只扫 Pending 与 Untractable
					// 两条链——占位一旦上了 Tractable 链就再也无人认领，
					// 它自己又因 ALOI 判据不被派单，于是永久滞留：
					//
					//   [PB] pend-promote a=1 ok=1
					//   [BL] trhead a=1 st=0x102 mi=MathUIntAdd   ← 再也回不来
					//
					// 实测这就是第二跳缺席的根因：`MathUIntAdd` 的占位本已在
					// `[ADDQ] a=1 st=0x104` 正确入图，随后被这一行搬走，
					// 捕获器此后每轮都只看到空链，`UIntAdd` 永不执行。
					//
					// 所以只晋升**纯业务**节点（无 Inspire 位）。占位留在
					// Pending 链原处等捕获/替换，正是它该待的地方。
					if (ST2 == QN_Pending) {
						// ★ AntecedentQuestionOrder 常见形态是**叶子**：
						// KeySpace 非空、Size==0（框架的叶描述符特例），此时
						// GetEleOrderSize 得 0，按序读会把"有前驱"误判成"无前驱"。
						// 叶子与序必须分开处理：
						//   序   → 逐 Address+Index 对判状态
						//   叶子 → 内容是 {Address, Index} 单对，按对判状态
						bool Ready = true;
						try {
							Element& AOrd = GetEleOrder(PN2, AntecedentQuestionOrder);
							if (AOrd.KeySpace != nullptr && AOrd.Size == 0) {
								Element* AP = (Element*)AOrd.KeySpace;
								if (AP[0].KeySpace != nullptr &&
									AP[0].Size >= sizeof(unsigned int)) {
									unsigned int AAddr = GetUIntElement(AP[0]);
									extern bool PdZIsConsumed(unsigned int Addr);
									if (AAddr != UINT_MAX && !BadAddr(AAddr) && !PdZIsConsumed(AAddr)) {
										Element& AN = GetEleOrder(GetEleOrder(GetEleOrder(
											Range, QFM_Order), AAddr / PS2), AAddr % PS2);
										unsigned int AS = GetUIntElement(
											GetEleOrder(AN, MapActiveState)) & 0x7;
										if (AS != QN_Processed && AS != QN_Success &&
											AS != QN_Zero) {
											Ready = false;
										}
									}
								}
							}
							else if (ElementOrderSetTest(AOrd, ElementOrderSet)) {
								for (unsigned int ai3 = 0;
									ai3 + 1 < GetEleOrderSize(AOrd) && ai3 < 64; ai3 += 2) {
									unsigned int APx = GetUIntElement(GetEleOrder(AOrd, ai3));
									extern bool PdZIsConsumed(unsigned int Addr);
									if (APx == UINT_MAX || BadAddr(APx) || PdZIsConsumed(APx)) continue;
									Element& AN = GetEleOrder(GetEleOrder(GetEleOrder(
										Range, QFM_Order), APx / PS2), APx % PS2);
									unsigned int AS = GetUIntElement(GetEleOrder(AN, MapActiveState)) & 0x7;
									if (AS != QN_Processed && AS != QN_Success &&
										AS != QN_Zero) {
										Ready = false;
										break;
									}
								}
							}
						}
						catch (...) { Ready = false; }
						if (Ready) {
							// ★ 带 Inspire 位的占位**不晋升**，但也不能被遗弃。
							//
							// 晋升 = 改基础态为 Tractable + 重挂到 Tractable 链，
							// 而捕获器只扫 Pending/Untractable，占位一上 Tractable 链
							// 就永远无人认领。所以跳过晋升、保持 Pending 原处。
							//
							// 这条守卫必须**放在 `if (Ready)` 内部**：早先把它放在
							// `if (ST2 == QN_Pending)` 之前，会连下面那条
							// "Pending → relink 到 Untractable 链" 的修复通路一起
							// 跳过，占位既不晋升也不重挂、链头又已被替换摘掉，
							// 于是永久离链（实证占位在链上只活了 13 行：
							// `[HEADSX] unF=1 unE=1` → 13 行后 `unF=MAX`，
							// 随后才出现 `[PB] pend-keep-inspire a=1`）。
							if ((GetUIntElement(GetEleOrder(PN2, MapActiveState)) & QN_Inspire) != 0) {
								if (QN_DiagOn()) {
									static unsigned int s_PendKeep = 0;
									if (s_PendKeep < 12) {
										s_PendKeep++;
										fprintf(stderr, "[PB] pend-keep-inspire a=%u%c", ai2, 10);
										fflush(stderr);
									}
								}
								continue;
							}
							GetUIntElement(GetEleOrder(PN2, MapActiveState)) =
								(GetUIntElement(GetEleOrder(PN2, MapActiveState)) & ~0x7u)
								| QN_Tractable;
							bool RelinkedP = SafeRepairLinkNode(ai2,
								QFM_TractableF, QFM_TractableE, Range);
							if (QN_DiagOn()) {
								static unsigned int s_Pend = 0;
								if (s_Pend < 12) {
									s_Pend++;
									fprintf(stderr, "[PB] pend-promote a=%u ok=%d%c",
										ai2, (int)RelinkedP, 10);
									fflush(stderr);
								}
							}
						}
						continue;
					}
					// Off-chain but non-terminal: put it back on the chain.
					bool Relinked = SafeRepairLinkNode(ai2,
						ST2 == QN_Tractable ? QFM_TractableF : QFM_UntractableF,
						ST2 == QN_Tractable ? QFM_TractableE : QFM_UntractableE,
						Range);
					if (QN_DiagOn() && s_Repair < 12) {
						s_Repair++;
						fprintf(stderr, "[PB] relink a=%u st=0x%X ok=%d%c",
							ai2, ST2, (int)Relinked, 10);
						fflush(stderr);
					}
				}
			}
		}
		{
			unsigned int UAddr = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
			unsigned int UIter = 0;
			while (UAddr != UINT_MAX && UIter++ < ChainCap &&
				PostNumber < (sizeof(PostAddressArray) / sizeof(PostAddressArray[0]))) {
				if (BadAddr(UAddr)) {
					break;
				}
				Element& UNode = GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order),
					UAddr / PageSize), UAddr % PageSize);
				unsigned int UNxt = GetUIntElement(GetEleOrder(UNode, NextAddress));
				for (midI = 0; midI < PostNumber; midI++) {
					if (PostAddressArray[midI] == UAddr) {
						break;
					}
				}
				if (midI == PostNumber) {
					PostAddressArray[PostNumber] = UAddr;
					PostNumber++;
				}
				UAddr = UNxt;
			}
		}

		for (midI = 0; midI < PostNumber; midI++) {

			UntractableAddress = PostAddressArray[midI];

			if (BadAddr(UntractableAddress)) {
				continue;
			}
			UntractableEle = &GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), UntractableAddress / PageSize), UntractableAddress % PageSize);

			// 仅处理处于 Untractable/TraUntractable 链的后继：Tractable/
			// Pending/Processed 节点已在正确链上，强行摘链会破坏链结构
			// （内建编排节点的 Post 链即属此类）。
			{
				unsigned int SuccState = 0;
				if (!NullElementSetTest(*UntractableEle, NullElementSet)) {
					SuccState =
						GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)) & 0x7;
				}
				if (SuccState != QN_Untractable && SuccState != QN_TraUntractable) {
					continue;
				}
			}

			// ★ 带 Inspire 位的占位**不能**走这段"前驱就绪即搬链"的逻辑。
			//
			// 前驱一就绪，本段就会把它从 Untractable 链上整体摘除
			// （见后面的 `PendingState` 收尾：链头写 `NodeNextAddress`、
			// 链尾写 `NodeLastAddress`，单节点链于是两端口同时变 MAX），
			// 而它既不会进 Tractable 链（`trF` 不变），也不会被捕获器
			// 再看到——捕获器只扫 Pending/Untractable 两条链。
			//
			// 实测占位在链上只活 12 行，且 `unF` 由 1 变 MAX 时
			// `trF` 保持 5 不变，正是"摘除但没有搬去任何链"的指纹。
			//
			// 占位的职责是**等人来替换**，不是等前驱就绪后执行。
			if ((GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState))
				& QuestionNode_StateCode::QN_Inspire) != 0) {
				if (QN_DiagOn()) {
					static unsigned int s_UntKeep = 0;
					if (s_UntKeep < 12) {
						s_UntKeep++;
						char KMI[40] = { 0 };
						try {
							Element& KM = GetEleOrder(*UntractableEle, MapInformation);
							if (KM.KeySpace != nullptr && KM.Size > 0) {
								unsigned int KL = KM.Size < 39 ? KM.Size : 39;
								memcpy(KMI, KM.KeySpace, KL);
							}
						}
						catch (...) {}
						fprintf(stderr, "[PB] unt-keep-inspire a=%u st=0x%X mi=%s%c",
							UntractableAddress,
							GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)),
							KMI, 10);
						fflush(stderr);
					}
				}
				continue;
			}

			PendingState = true;

			for (midJ = 0; ElementOrderSetTest(GetEleOrder(*UntractableEle, AntecedentQuestionOrder), ElementOrderSet) &&
				midJ < GetEleOrderSize(GetEleOrder(*UntractableEle, AntecedentQuestionOrder)); midJ+=2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*UntractableEle, AntecedentQuestionOrder), midJ), NullElementSet)) {
					continue;
				}

				TractableAddress = GetUIntElement(GetEleOrder(GetEleOrder(*UntractableEle, AntecedentQuestionOrder), midJ));
				// 死前驱或已被替换消费的父占位视为已满足：父挂起节点被 SolutionReplace 消费后
				// 其槽为空/越界/已标记消费——等同已处理；继续等待会把整条子图冻死。
				extern bool PdZIsConsumed(unsigned int Addr);
				if (BadAddr(TractableAddress) || PdZIsConsumed(TractableAddress)) {
					continue;
				}
				Element& AntNode = GetEleOrder(GetEleOrder(GetEleOrder(
					Range, QFM_Order), TractableAddress / PageSize),
					TractableAddress % PageSize);
				if (NullElementSetTest(AntNode, NullElementSet)) {
					continue;
				}
				unsigned int AntState =
					GetUIntElement(GetEleOrder(AntNode, MapActiveState)) & 0x7;
				// QN_Zero 前驱=已摘除槽位残留（RemoveNode 释放节点后
				// 槽位仍存但状态归零）——与死前驱同义，视为已满足，
				// 否则其存活过的整条后继链被永久冻结。
				if (AntState == QN_Zero) {
					continue;
				}
				// 机件节点（`KRSPollingDrivenZero*`）不是数据生产者：它永不
				// 落定成 Processed/Success（收尾节点常驻 0x7），把它当图内
				// 前驱会让后继永久等一个不会发生的事件。实测
				// `[PROM] blk a=0 ante=9 ast=0x7 mi= ami=KRSPollingDrivenZeroRecycle`
				// 每轮重复，`MathUIntAdd` 停在链头一次都不跑。
				{
					bool InfraAnte = false;
					try {
						Element& AMM = GetEleOrder(AntNode, MapInformation);
						if (AMM.KeySpace != nullptr && AMM.Size > 19 &&
							memcmp(AMM.KeySpace, "KRSPollingDrivenZero", 19) == 0) {
							InfraAnte = true;
						}
					}
					catch (...) {}
					if (InfraAnte) {
						continue;
					}
				}
				// ★ 严禁把 QN_Tractable 视为"前驱已满足"！
				// QN_Tractable 表示前驱尚未执行完（甚至尚未被 AllotPD 派发）；
				// 若将其当作已满足，单次 BackPush 循环就会沿拓扑链级联把整张图2的全部
				// TraUntractable 串行节点一次性全晋升为 QN_Tractable，导致下一轮 AllotPD
				// 把所有串行层并发派发、一步跑完整条链且破坏数据依赖顺序。
				if (AntState != QN_Processed && AntState != QN_Success) {
					PendingState = false;
					// [PROM] blk: ante not satisfied -> node cannot promote.
					// rate-limited; shows which ante addr blocks and its raw state.
					if (QN_DiagOn()) {
						static unsigned int s_PromBlk = 0;
						s_PromBlk++;
						if (s_PromBlk <= 128 || (s_PromBlk % 4096) == 0) {
							char BMI[48] = { 0 };
							char AMI[48] = { 0 };
							try {
								Element& BM = GetEleOrder(*UntractableEle, MapInformation);
								if (BM.KeySpace != nullptr && BM.Size > 0) {
									unsigned int BL = BM.Size - 1 < 47 ? BM.Size - 1 : 47;
									memcpy(BMI, BM.KeySpace, BL);
								}
							}
							catch (...) {}
							try {
								Element& AM = GetEleOrder(AntNode, MapInformation);
								if (AM.KeySpace != nullptr && AM.Size > 0) {
									unsigned int AL = AM.Size - 1 < 47 ? AM.Size - 1 : 47;
									memcpy(AMI, AM.KeySpace, AL);
								}
							}
							catch (...) {}
							fprintf(stderr, "[PROM] blk a=%u ante=%u ast=0x%X mi=%s ami=%s qend=%u\n",
								UntractableAddress, TractableAddress, AntState, BMI, AMI, QFMEnd);
							fflush(stderr);
						}
					}
					break;
				}
			}

			if (PendingState) {
				NodeNextAddress = GetUIntElement(GetEleOrder(*UntractableEle, NextAddress));
				NodeLastAddress = GetUIntElement(GetEleOrder(*UntractableEle, LastAddress));
				if (NodeLastAddress == UntractableAddress) NodeLastAddress = UINT_MAX;
				if (NodeNextAddress == UntractableAddress) NodeNextAddress = UINT_MAX;
				const bool WasUnHead =
					(GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) == UntractableAddress);
				const bool WasUnTail =
					(GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) == UntractableAddress);
				if (!WasUnHead && NodeLastAddress != UINT_MAX && !BadAddr(NodeLastAddress)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
						= NodeNextAddress;
				}
				else {
					NodeLastAddress = UINT_MAX;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = NodeNextAddress;
				}
				if (!WasUnTail && NodeNextAddress != UINT_MAX && !BadAddr(NodeNextAddress)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeNextAddress / PageSize), NodeNextAddress % PageSize), LastAddress))
						= NodeLastAddress;
				}
				else {
					NodeNextAddress = UINT_MAX;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) =
						WasUnHead ? UINT_MAX : NodeLastAddress;
				}

			switch (GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)) & 0x7) {
				case QN_TraUntractable:
				{
					NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
					if (NodeLastAddress != UINT_MAX && !BadAddr(NodeLastAddress)) {
						GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, LastAddress)) = NodeLastAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress)) = UINT_MAX;
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = UntractableAddress;

					}
					else {
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF))
							= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress))
							= GetUIntElement(GetEleOrder(*UntractableEle, LastAddress))
							= UINT_MAX;
					}

					GetUIntElement(UIntElement) = QN_Tractable |
						(GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)) & ~0x7u);
					SetQuestionNodeStateFunction(UIntElement, *UntractableEle);
				}
					break;
				case QN_Untractable:
				{
					NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
					if (NodeLastAddress != UINT_MAX && !BadAddr(NodeLastAddress)) {
						GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, LastAddress)) = NodeLastAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress)) = UINT_MAX;
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = UntractableAddress;

					}
					else {
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF))
							= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress))
							= GetUIntElement(GetEleOrder(*UntractableEle, LastAddress))
							= UINT_MAX;
					}

					GetUIntElement(UIntElement) = QN_Pending |
						(GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)) & ~0x7u);
					SetQuestionNodeStateFunction(UIntElement, *UntractableEle);
				}
					break;
				}
			}
		}

		return true;
	}

	Map BackPushQuestionFlowMap(&NullElementSet, &QuestionFlowMap, BackPushQuestionFlowMapFunction);

	bool LazyExpandQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber))++;

		return true;
	}

	Map LazyExpandQuestionFlowMap(&NullElementSet, &QuestionFlowMap, LazyExpandQuestionFlowMapFunction);

	bool ReplaceQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_StateCode;

		unsigned int midI, midJ;
		unsigned int NodeFirstAddress, NodeEndAddress;
		unsigned int NodeLastAddress, NodeNextAddress;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ExpandAddress;
		NewUIntElementFunction(EmptyElement, ExpandAddress);

		Element* OrderOrder;

		Element QFMNode;
		Element ZeroElement;

		OrderOrder = &GetEleOrder(Domain, Package_RemoveNode);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(*OrderOrder, midI);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, QFMNode);

			// 期二在飞免疫：空槽/坏槽或 QN_Wait（执行中）节点不移除——
			// 下方摘链先于 Remove 执行，执行窗口内摘除使执行体引用悬空。
			unsigned int QNState;
			if (NullElementSetTest(QFMNode, NullElementSet) ||
				!SafeReadQuestionNodeState(QFMNode, QNState) || QNState == QN_Wait) {
				ZeroElementFunction(EmptyElement, QFMNode);
				ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
				continue;
			}

			unsigned int UIntTest = GetUIntElement(GetEleOrder(QFMNode, MapActiveState));
			switch (GetUIntElement(GetEleOrder(QFMNode, MapActiveState)) & 0x7) {
			case QN_Untractable:
			case QN_TraUntractable:
				NodeFirstAddress = QFM_UntractableF;
				NodeEndAddress = QFM_UntractableE;
				break;
			case QN_Pending:
				NodeFirstAddress = QFM_PendingF;
				NodeEndAddress = QFM_PendingE;
				break;
			case QN_Processed:
				NodeFirstAddress = QFM_ProcessedF;
				NodeEndAddress = QFM_ProcessedE;
				break;
			default:
				NodeFirstAddress = QFM_TractableF;
				NodeEndAddress = QFM_TractableE;
				break;
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(QFMNode, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(QFMNode, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet)) {
					GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeFirstAddress)) = NodeNextAddress;
			}
			if (NodeNextAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeNextAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (!NullElementSetTest(ZeroElement, NullElementSet)) {
					GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress)) = NodeLastAddress;
			}

			RemoveQuestionFlowMapNodeFunction(GetEleOrder(*OrderOrder, midI), Range);
			ZeroElementFunction(EmptyElement, QFMNode);

			ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		OrderOrder = &GetEleOrder(Domain, Package_AddNode);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI++) {
			QFMNode &= GetEleOrder(*OrderOrder, midI);

			switch (GetUIntElement(GetEleOrder(QFMNode, MapActiveState)) & 0x7) {
			case QN_Tractable:
				NodeFirstAddress = QFM_TractableF;
				NodeEndAddress = QFM_TractableE;
				break;
			case QN_Pending:
				NodeFirstAddress = QFM_PendingF;
				NodeEndAddress = QFM_PendingE;
				break;
			case QN_Untractable:
			case QN_TraUntractable:
				NodeFirstAddress = QFM_UntractableF;
				NodeEndAddress = QFM_UntractableE;
				break;
			default:
				NodeFirstAddress = NodeEndAddress = UINT_MAX;
				break;
			}

			if (NodeFirstAddress == UINT_MAX && NodeEndAddress == UINT_MAX) {
				continue;
			}

			PDZExpandCallerId = 2;
			ExpandQuestionFlowMapFunction(Range, ExpandAddress);

			// Expand 失败哨兵：分不到地址即弃置该节点——
			// UINT_MAX 落链/落槽都会制造二次损坏。
			if (GetUIntElement(ExpandAddress) == UINT_MAX) {
				// Always-on: dropping the node here is silent, yet the caller
				// shows [ADDQ] ok=1 because the map itself returned normally.
				// The node then exists in the arena but is on NO chain, so the
				// pump never dispatches it - the exact "built but never runs"
				// signature.
				fprintf(stderr, "[ADDSKIP] node=0x%X expand=MAX%c",
					GetUIntElement(GetEleOrder(QFMNode, MapActiveState)), 10);
				fflush(stderr);
				ReleaseElementFunction(EmptyElement, QFMNode);
				continue;
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress));
			if (NodeLastAddress == UINT_MAX) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeFirstAddress))
					= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress))
					= GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(QFMNode, LastAddress))
					= GetUIntElement(GetEleOrder(QFMNode, NextAddress))
					= UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(QFMNode, LastAddress)) = NodeLastAddress;
				GetUIntElement(GetEleOrder(QFMNode, NextAddress)) = UINT_MAX;
			}

			GetEleOrder(ParaPair, 0) |= ExpandAddress;
			GetEleOrder(ParaPair, 1) &= QFMNode;
			PutQuestionFlowMapFunction(ParaPair, Range);
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		OrderOrder = &GetEleOrder(Domain, Package_ResetANP);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI += 2) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(*OrderOrder, midI);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, QFMNode);
			if (NullElementSetTest(QFMNode, NullElementSet)) {
				ZeroElementFunction(EmptyElement, QFMNode);
				ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
				continue;
			}

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(QFMNode, PostQuestionOrder)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(QFMNode, PostQuestionOrder), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(QFMNode, PostQuestionOrder));
			GetEleOrder(QFMNode, PostQuestionOrder) &= GetEleOrder(*OrderOrder, midI | 0x1);

			ZeroElementFunction(EmptyElement, QFMNode);
			ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		OrderOrder = &GetEleOrder(Domain, Package_ResetPNA);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI += 2) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(*OrderOrder, midI);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, QFMNode);
			if (NullElementSetTest(QFMNode, NullElementSet)) {
				ZeroElementFunction(EmptyElement, QFMNode);
				ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
				continue;
			}

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(QFMNode, AntecedentQuestionOrder)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(QFMNode, AntecedentQuestionOrder), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(QFMNode, AntecedentQuestionOrder));
			GetEleOrder(QFMNode, AntecedentQuestionOrder) &= GetEleOrder(*OrderOrder, midI | 0x1);

			ZeroElementFunction(EmptyElement, QFMNode);
			ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		return true;
	}

	Map ReplaceQuestionFlowMap(&QuestionFlowMapReplacePackage, &QuestionFlowMap, ReplaceQuestionFlowMapFunction);

	bool ReleaseQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_FEAddress));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionFlowMap(&NullElementSet, &QuestionFlowMap, ReleaseQuestionFlowMapFunction);

	bool QuoteQuestionFlowMapTest(Element& Ele, Set& S)
	{
		return QuestionFlowMapTest(Ele, S);
	}

	Set QuoteQuestionFlowMap(EmptyElement, QuoteQuestionFlowMapTest);

	bool NewQuoteQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return NewQuestionFlowMapFunction(EmptyElement, Range);
	}

	Map NewQuoteQuestionFlowMap(&NullElementSet, &NullElementSet, NewQuoteQuestionFlowMapFunction);

	bool ReleaseQuoteQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_FEAddress));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuoteQuestionFlowMap(&NullElementSet, &QuoteQuestionFlowMap, ReleaseQuoteQuestionFlowMapFunction);

	/*
	bool QuestionNodeOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, QNO_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, QNO_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_First), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_ExpandSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_RetainSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_OrderSize), UIntSet)) {
						unsigned int midI, midJ;
						unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_PageSize));
						unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Ele, QNO_Order));
						for (midI = 0; midI < OrderSize; midI++) {
							for (midJ = 0; midJ < PageSize; midJ++) {
								if (!(NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, QNO_Order), midI), midJ), NullElementSet) ||
									QuestionNodeSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, QNO_Order), midI), midJ), QuestionNodeSet))) {
									return false;
								}
							}
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set QuestionNodeOrder(EmptyElement, QuestionNodeOrderTest);

	bool NewQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 2;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QNO_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize)) = 32;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize)) = 4;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize)) = 0;

		// 页数组必须预建，且容量要覆盖"扩容判据成立之前"的整个区间。
		//
		// 崩溃机理（实测）：扩容只在 QNOSize % PageSize == 0 时判定，即每
		// PageSize 个节点才检查一次。若预建 1 页（32 槽）而判据是
		// QNOSize/PageSize == 页数，则 QNOSize=32 才会扩到 2 页；但写第 33
		// 个节点时 QNOSize 已经是 32，写的正是第 2 页第 0 槽——那一页此时
		// 还不存在 → 空 KeySpace 解引用 → 整个使用方静默失败。
		// 现象就是"32 个节点通过、33 个失败"，与节点形态无关。
		//
		// 修法：一次性预建足够宽的页数组，让常规规模走不到扩容分支；
		// 扩容判据同步收紧为 >= 并只新建新增页（见 ExpandQuestionNodeOrder）。
		{
			const unsigned int PresetPages = 64;	// 64 * 32 = 2048 个节点
			Element NewOrder;
			GetUIntElement(UIntElement) = PresetPages;
			UIntNewElementOrderFunction(UIntElement, NewOrder);
			GetUIntElement(UIntElement) = 32;
			for (unsigned int pi = 0; pi < PresetPages; pi++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, pi));
			}
			GetEleOrder(Range, QNO_Order) &= NewOrder;
		}

		return true;
	}

	Map NewQuestionNodeOrder(&NullElementSet, &NullElementSet, NewQuestionNodeOrderFunction);

	bool ExpandQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		unsigned int QNOSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, QNO_Order));

		if (QNOSize / PageSize >= OrderSize) {
			unsigned int midI;
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
			Element UIntElement;
			Element EleOrder;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = OrderSize + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, QNO_Order), midI);
			}
			// 只新建新增页：对已有页再调一次会整页重置、丢掉已写入的节点。
			GetUIntElement(UIntElement) = PageSize;
			for (midI = OrderSize; midI < OrderSize + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Order));
			GetEleOrder(Range, QNO_Order) &= EleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize))++;

		return true;
	}

	Map ExpandQuestionNodeOrder(&NullElementSet, &QuestionNodeOrder, ExpandQuestionNodeOrderFunction);

	bool ReadQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_OrderSize));
		if (Address >= OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_PageSize));

		if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadQuestionNodeOrder(&OrderedPairSet, &NullElementSet, ReadQuestionNodeOrderFunction);

	bool GetQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End));
		unsigned int Start = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First));

		if (Address >= End || Address < Start) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_PageSize));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize);

		unsigned int midI;

		if (Address == Start) {
			for (midI = Start + 1; midI < End; midI++) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), midI / PageSize), midI % PageSize), NullElementSet)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First)) = midI;
					break;
				}
			}
			if (midI >= End) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First)) = UINT_MAX;
			}
		}

		if (Address == End) {
			for (midI = End - 1; midI != UINT_MAX; midI--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), midI / PageSize), midI % PageSize), NullElementSet)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End)) = midI;
					break;
				}
			}
			if (midI == UINT_MAX) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End)) = UINT_MAX;
			}
		}

		return true;
	}

	Map GetQuestionNodeOrder(&OrderedPairSet, &NullElementSet, GetQuestionNodeOrderFunction);

	bool PutQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));

		if (Address >= OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), Address / PageSize), Address % PageSize), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), Address / PageSize), Address % PageSize) &= Range;

		unsigned int Start = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));

		if (Address < Start) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First)) = Address;
		}
		if (End == UINT_MAX) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = Address;
		}
		else {
			if (Address > End) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = Address;
			}
		}

		return true;
	}

	Map PutQuestionNodeOrder(&OrderedPairSet, &QuestionNodeOrder, PutQuestionNodeOrderFunction);

	bool QuestionNodeOrderEmptyTestFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, QNO_Parameter), QNO_First)) == UINT_MAX) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map QuestionNodeOrderEmptyTest(&QuestionNodeOrder, &BoolSet, QuestionNodeOrderEmptyTestFunction);

	bool ReleaseQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, QNO_Order));
		unsigned int midI, midJ;
		for (midI = 0; midI < OrderSize; midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), midI), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Order), midI));
		}
		
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionNodeOrder(&NullElementSet, &QuestionNodeOrder, ReleaseQuestionNodeOrderFunction);

	bool QuestionMapSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				if (QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Processed), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Tractable), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Pending), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Untractable), QuestionNodeOrder)) {
					return true;
				}
			}
		}
		return false;
	}

	Set QuestionMapSet(EmptyElement, QuestionMapSetTest);

	bool ResloveQuestionMapAddressFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int UInt = GetUIntElement(Domain);

		GetUIntElement(GetEleOrder(Range, 1)) = UInt & 0x3ffffff;

		GetUIntElement(GetEleOrder(Range, 0)) = UInt >> (7 * 8 + 6);

		return true;
	}


	Map ResloveQuestionMapAddress(&UIntSet, &OrderedPairSet, ResloveQuestionMapAddressFunction);

	bool CompoundQuestionMapAddressFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) << (7 * 8 + 6) | GetUIntElement(GetEleOrder(Domain, 1));

		return true;
	}

	Map CompoudQuestionMapAddress(&OrderedPairSet, &UIntSet, CompoundQuestionMapAddressFunction);

	bool NewQuestionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Processed));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Tractable));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Pending));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Untractable));

		return true;
	}

	Map NewQuestionMap(&NullElementSet, &NullElementSet, NewQuestionMapFunction);

	bool ReleaseQuestionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Processed));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Tractable));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Pending));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Untractable));

		ReleaseElementFunction(EmptyElement, Range);

		return false;
	}

	Map ReleaseQuestionMap(&NullElementSet, &QuestionMapSet, ReleaseQuestionMapFunction);
	*/
}
