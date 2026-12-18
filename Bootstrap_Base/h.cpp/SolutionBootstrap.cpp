#include <cstdarg>
#include<excpt.h>
#include <set>
#include <algorithm>
#include <vector>
#include <functional>
#include <windows.h>
#include"SolutionBootstrap.h"
#include"SolutionMatch.h"
#include"SolutionMatchTest.h"
#include"BootstrapIntentionalitySuperIndex.h"

#include"Intentionality/h.cpp/All_Intentionality.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Lib/h.cpp/CoreKRS_Manager.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"

#include"I_O/h.cpp/All_I_O.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Language/h.cpp/All_Language.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Math/h.cpp/All_Math.h"
#include"Language_IO/h.cpp/All_Language_IO.h"

#include<cstdio>
#include<cstdarg>
#include<map>
#include<vector>
#include<deque>
#include<crtdbg.h>
#include<mutex>
#include<thread>
#include<chrono>
#include<set>
#include<Windows.h>

namespace Q_A {
	// ── 自举构建阻断闸门（问答流图维护期间）─────────────────────────────
	// 维护知识库压实问答流图时不能有新解法被投入：新建节点会立刻改写
	// 地址空间，把正在被搬动的链/引用指向错误位置。维护完成后由维护原语
	// 在同一条语句里解除，智能体随即恢复产生新解决方案。
	std::atomic<bool> gBootstrapBuildBlock{ false };



	// 构建期阶段指纹（无锁可读）：BootstrapBuildKeyedSolution 成功建出解法后
	// 还要做链尾登记/失败计数复位/自愈记账/状态改写，任一步骤卡住都会让
	// 整条链停摆且不留日志。外部看门狗只能靠这个 volatile 判断停在哪一步。
	static volatile unsigned int gBsDiagStage = 0;
	void BsDiagStageSet(unsigned int S) { gBsDiagStage = S; }
	unsigned int BsDiagStageGet() { return gBsDiagStage; }


	// 例行诊断开关：QA_DIAG=1 时输出 [BK]/[CT]/[PIQ]/[WD]/[RPL]/[CHN] 等
	// 周期探针；崩溃/AV 指纹（fprintf 直写）不受控。
	static void SvcDiagF(const char* Fmt, ...)
	{
		static int Dbg = -1;
		if (Dbg < 0) {
			char* E = nullptr; size_t EL = 0;
			Dbg = (_dupenv_s(&E, &EL, "QA_DIAG") == 0 && E != nullptr && E[0] != '0') ? 1 : 0;
			if (E) free(E);
		}
		if (!Dbg) return;
		va_list A; va_start(A, Fmt); vfprintf(stderr, Fmt, A); va_end(A);
	}

	static bool SvcDiagFOn()
	{
		static int Dbg = -1;
		if (Dbg < 0) {
			char* E = nullptr; size_t EL = 0;
			Dbg = (_dupenv_s(&E, &EL, "QA_DIAG") == 0 && E != nullptr && E[0] != '0') ? 1 : 0;
			if (E) free(E);
		}
		return Dbg != 0;
	}

	// BSDM 字典 SLM 查找由宿主注入
	// （Bootstrap_Base.exe 是独立可执行，无 BSDM 实现；
	// 直接 extern 会 LNK2001）。
	typedef bool (*BSDMFindSLMFn)(Element&, Element&, Element&);
	static BSDMFindSLMFn gBSDMFindSLM = nullptr;
	void BootstrapSetBSDMFindSLM(BSDMFindSLMFn Fn) { gBSDMFindSLM = Fn; }
	static bool SvcBSDMFindSLM(Element& A, Element& B, Element& C)
	{
		return gBSDMFindSLM != nullptr && gBSDMFindSLM(A, B, C);
	}

	static std::set<unsigned int>& HealDoneSet()
	{
		static std::set<unsigned int> S;
		return S;
	}
	void BootstrapResetHealDone();

	// 挂起构建短期去重：主通道/自愈通道已构建的挂起地址 → MI 指纹。
	// 挂起在 SolutionReplace 的 RemoveNode 消费前仍留在 Pending 链上，
	// 若不去重，每轮泵都会再次认领构建，产出多份同源解法实例并发写
	// 同一共享 EES 槽（Answer 变垃圾值 / 重复表单）。
	// 用 MI 指纹而非纯地址：挂起被消费后地址可被新挂起复用，MI 变了即放行；
	// 地址不再出现在挂起链时由 BootstrapHealBuiltPrune 清理。
	static std::recursive_mutex& HealBuiltMutex()
	{
		static std::recursive_mutex M;
		return M;
	}
	// 海报/投递 SLM 缓存与一次性编译互斥——原函数内 static 提升到文件级
	// 供看门狗救援（节点线程死于持锁 -> SRW 孤儿 -> 全体阻塞）。
	static std::recursive_mutex PosterSLMMutex;
	static std::recursive_mutex PostSLMPrepareMutex;
	static std::map<unsigned int, unsigned long long>& BuiltBlacklist();
	static std::map<unsigned int, unsigned long long>& HealBuiltFp()
	{
		static std::map<unsigned int, unsigned long long> M;
		return M;
	}
	static std::map<unsigned int, unsigned int>& HealSkipCnt()
	{
		static std::map<unsigned int, unsigned int> M;
		return M;
	}
	static unsigned long long BootstrapMIFingerprint(Element& MI)
	{
		if (MI.KeySpace == nullptr) return 0;
		unsigned long long H = 1469598103934665603ull ^ (unsigned long long)(unsigned int)MI.Size;
		for (unsigned int i = 0; i < MI.Size && i < 32; i++) {
			H ^= (unsigned long long)(unsigned char)MI.KeySpace[i];
			H *= 1099511628211ull;
		}
		return H;
	}
	// 节点实例指纹：挂起被消费后 QFMap 地址会被新挂起复用，仅靠 MI 指纹
	// 无法区分"旧挂起的记录"与"复用了同地址、同 MI 的新挂起"（会把新
	// 挂起误判成已构建而永久跳过，链路卡死）。叠加节点自身存储指针与
	// 前驱序尺寸，实例变了指纹即变。
	static unsigned long long BootstrapNodeFingerprint(Element& Node)
	{
		using namespace QuestionNode_Struct;
		unsigned long long H = BootstrapMIFingerprint(GetEleOrder(Node,  MapInformation));
		H ^= (unsigned long long)(size_t)Node.KeySpace;
		H *= 1099511628211ull;
		H ^= (unsigned long long)(unsigned int)Node.Size;
		H *= 1099511628211ull;
		try {
			Element& Ante = GetEleOrder(Node,  AntecedentQuestionOrder);
			H ^= (unsigned long long)(size_t)Ante.KeySpace;
			H *= 1099511628211ull;
			H ^= (unsigned long long)(unsigned int)Ante.Size;
		}
		catch (...) {}
		return H;
	}
	static void BootstrapHealBuiltNote(unsigned int A, Element& Node)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		HealBuiltFp()[A] = BootstrapNodeFingerprint(Node);
		HealSkipCnt().erase(A);
		fflush(stderr);
	}
	// ── 已开工黑名单（consume-once） ────────────────────────────────
	// 用户强制口径：一旦某个占位「匹配通过并开始用解决方案管理构造解法」，
	// 该节点就进入黑名单，永远不再被第二次选用——「每次开始生成具体方案时，
	// 旧节点都会被处理掉，不会被使用第二次」。
	//
	// 为什么不能只靠 HealBuiltFp（构建成功后才登记）：那本质上是事后记录，
	// 中间有一段窗口——
	//   · 匹配通过 → 正在构造（可能耗时、可能抛异常/SEH）
	//   · 构造成功但 reap 失败（占位还活着、仍是 0x103/0x104）
	// 窗口期内同一节点会被本轮后续 Pass、或下一轮泵重新捕获并再构造一次，
	// 于是同一占位堆出多份完全相同的子图（实证 ParadigmSyllogismRun 被
	// 构建 8 次、地址 54..63 被反复复用给不同算子）。多个副本彼此互为前驱，
	// 谁都无法落定 —— 这就是「卡顿」的机制。
	//
	// 因此这里在构建开始之前就登记，按「地址 + 节点实例指纹」双键：
	//   · 先查：命中则跳过该项（本轮、下轮都不再选它）；
	//   · 登记：地址 → 指纹快照。节点被摘除后地址可能被新占位复用，届时
	//     指纹不同即自动失效，不会误杀新节点。
	static std::map<unsigned int, unsigned long long>& BuiltBlacklist()
	{
		static std::map<unsigned int, unsigned long long> M;
		return M;
	}
	static const size_t kBootstrapBlacklistCap = 8192;

	// 开工登记：在「匹配通过、即将构造」的那一刻调用。
	// **纯地址键**：一旦某地址开工，就永久封禁该地址，不再看指纹。
	// 用指纹做二次判据是错的——节点被 reap 后槽位被新占位接管，KeySpace
	// 指针随之变化，指纹必然不同，于是旧记录全部失效、同一地址反复开工
	// （实证 a=8 被构建 11 次、[BKF] reap ok=1 之后又被重新分配构建）。
	// 用户口径：判据只认「这个地址已经用过」，不认「这是不是同一个节点」。
	// 地址被合法复用时由 BootstrapHealBuiltForget（新挂起落到该地址）清除，
	// 那条路径是唯一的解封出口。
	static void BootstrapMarkConstructing(unsigned int A)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		if (BuiltBlacklist().size() >= kBootstrapBlacklistCap) {
			BuiltBlacklist().clear();
			fprintf(stderr, "[BKB] blacklist-reset cap=%u\n",
				(unsigned int)kBootstrapBlacklistCap);
			fflush(stderr);
		}
		BuiltBlacklist()[A] = 1ull;
	}

	static bool BootstrapIsConstructing(unsigned int A)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		return BuiltBlacklist().find(A) != BuiltBlacklist().end();
	}

	// 地址被新占位接管时清除黑名单条目。
	static void BootstrapBuiltBlacklistForget(unsigned int A)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		BuiltBlacklist().erase(A);
	}

	void BootstrapResetHealDone()
	{
		HealDoneSet().clear();
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		BuiltBlacklist().clear();
		HealBuiltFp().clear();
		HealSkipCnt().clear();
	}

	// 同上，但指纹已由调用方算好：节点可能刚被 RemoveQuestionFlowMapNode
	// 摘除，副本里指向槽位存储的 KeySpace 已悬空，此时再算指纹就是一次 AV。
	static void BootstrapHealBuiltNoteFp(unsigned int A, unsigned long long Fp)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		HealBuiltFp()[A] = Fp;
		HealSkipCnt().erase(A);
		fflush(stderr);
	}
	// 遗忘：新 Pending 节点落到某地址时，清掉该槽位的陈旧 heal 记录。
	// 否则槽位复用 + 同模板指纹会让新挂起被误判"已构建"heal-skip，
	// 任务被移除却从不构建（衍生任务链静默消失）。
	static void BootstrapHealBuiltForget(unsigned int A)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		HealBuiltFp().erase(A);
		HealSkipCnt().erase(A);
		// 开工黑名单**不在这里**清：本函数也被“子图首节点落地”的路径
		// 调用（BootstrapInspire* 投递收尾），而那恰恰是占位“已被用掉”的证据。
		// 在那里解封会让同一占位被反复重用、堆出多份相同子图。
		fflush(stderr);
	}
	// 跳过次数上限：挂起若因替换/消费失败长期滞留 Pending 链（解法已 GC
	// 而 RemoveNode 未生效），无限跳过会把链路锁死。超限后强制重建一次，
	// 让替换路径重新认领该挂起（正常消费场景远达不到上限）。
	// 该挂起是否仍被一个未完成的解法持有（RemoveNode 含此地址、状态非 Done）。
	// 指针/地址指纹在分配器复用下会误判，改用解法管理器里的真实引用判定：
	// 只有"仍活着"的解法才允许跳过重建。
	static bool BootstrapHasLiveSolutionFor(Element& Engine, unsigned int Addr)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace KRSSolutionManager_Struct;
		using namespace Solution_Struct;
		using namespace SolutionStateCode;
		bool Found = false;
		try {
			if (GetEleOrderSize(Engine) <= KRSPDZ_SolutionManager) return false;
			Element& Mgr = GetEleOrder(Engine,  KRSPDZ_SolutionManager);
			if (!ElementOrderSetTest(Mgr, ElementOrderSet) ||
				GetEleOrderSize(Mgr) <= KRSSolutionParameter) return false;
			Element& Prm = GetEleOrder(Mgr,  KRSSolutionParameter);
			if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
				GetEleOrderSize(Prm) <= KRSSolutionOrderEnd) return false;
			unsigned int End = GetUIntElement(GetEleOrder(Prm,  KRSSolutionOrderEnd));
			Element U, Pair, Sol;
			NewUIntElementFunction(EmptyElement, U);
			NewOrderedPairFunction(EmptyElement, Pair);
			for (unsigned int i = 0; i < End && !Found; i++) {
				GetUIntElement(U) = i;
				GetEleOrder(Pair,  0) |= U;
				GetEleOrder(Pair,  1) |= Mgr;
				try { ReadKRSSolutionManagerFunction(Pair, Sol); }
				catch (...) { ZeroElementFunction(EmptyElement, Sol); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  1));
				if (NullElementSetTest(Sol, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Sol);
					continue;
				}
				unsigned int St = GetUIntElement(GetEleOrder(Sol,  SolutionState));
				if (St != Solution_Complate) {
					Element& RN = GetEleOrder(Sol,  Solution_RemoveNode);
					if (ElementOrderSetTest(RN, ElementOrderSet)) {
						for (unsigned int k = 0; k < GetEleOrderSize(RN); k++) {
							Element& E = GetEleOrder(RN,  k);
							if (E.KeySpace != nullptr && E.Size == sizeof(unsigned int) &&
								GetUIntElement(E) == Addr) { Found = true; break; }
						}
					}
				}
				ZeroElementFunction(EmptyElement, Sol);
			}
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, U);
		}
		catch (...) {}
		return Found;
	}
	static bool BootstrapHealBuiltHit(Element& Engine, unsigned int A, Element& Node, bool CountSkip = false)
	{
		unsigned long long Fp = 0;
		{
			std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
			std::map<unsigned int, unsigned long long>::iterator It = HealBuiltFp().find(A);
			if (It == HealBuiltFp().end()) return false;
			Fp = It->second;
		}
		if (Fp != BootstrapNodeFingerprint(Node)) {
			std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
			HealSkipCnt().erase(A);
			return false;
		}
		// 指纹相符还要确认那条构建真的"还活着"：地址被新挂起复用时，
		// 旧记录会让新挂起被永久跳过（链路卡死）。
		if (!BootstrapHasLiveSolutionFor(Engine, A)) {
			std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
			HealSkipCnt().erase(A);
			HealBuiltFp().erase(A);
			return false;
		}
		if (CountSkip) {
			std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
			unsigned int& C = HealSkipCnt()[A];
			C++;
			if (C >= 12) {
				SvcDiagF("[BK] heal-force a=%u n=%u\n", A, C);
				fflush(stderr);
				HealSkipCnt().erase(A);
				HealBuiltFp().erase(A);
				return false;
			}
		}
		return true;
	}
	static void BootstrapHealBuiltPrune(const std::set<unsigned int>& Alive)
	{
		std::lock_guard<std::recursive_mutex> G(HealBuiltMutex());
		for (std::map<unsigned int, unsigned long long>::iterator It = HealBuiltFp().begin();
			It != HealBuiltFp().end(); ) {
			if (Alive.count(It->first) == 0) {
				HealSkipCnt().erase(It->first);
				It = HealBuiltFp().erase(It);
			}
			else ++It;
		}
	}

	/*

	using namespace BootstrapCaptureDictionaries_Struct;

	bool BootstrapCaptureDictionariesTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  BootstrapCapture_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele,  BootstrapCapture_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele,  BootstrapCapture_Parameter)) == 1) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BootstrapCapture_Parameter),  BootstrapCapture_Number), UIntSet)) {
							return false;
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set BootstrapCaptureDictionaries(EmptyElement, BootstrapCaptureDictionariesTest);

	bool NewBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  BootstrapCapture_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number)) = 0;

		return true;
	}

	Map NewBootstrapCaptureDictionaries(&NullElementSet, &NullElementSet, NewBootstrapCaptureDictionariesFunction);

	bool LoginBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number));

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  midI),  BootstrapCapture_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;

		GetUIntElement(UIntElement) = OrderSize + 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(EleOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI);
		}

		NewOrderedPairFunction(EmptyElement, GetEleOrder(EleOrder,  OrderSize));
		CopyElementFunction(GetEleOrder(Domain,  0), GetEleOrder(GetEleOrder(EleOrder,  OrderSize),  BootstrapCapture_SuperIndex));
		GetEleOrder(GetEleOrder(EleOrder,  OrderSize),  BootstrapCapture_Dictionaries) &= GetEleOrder(Domain,  1);

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BootstrapCapture_Order));
		GetEleOrder(Range,  BootstrapCapture_Order) &= EleOrder;

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number))++;

		return true;
	}

	Map LoginBootstrapCaptureDictionaries(&OrderedPairSet, &BootstrapCaptureDictionaries, LoginBootstrapCaptureDictionariesFunction);

	bool LogoutBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number));

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair,  0) |= Domain;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI),  BootstrapCapture_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				break;
			}
		}

		if (midI == OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;
		GetUIntElement(UIntElement) = OrderSize - 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		unsigned int Index = midI;
		for (midI = 0; midI < Index; midI++) {
			GetEleOrder(EleOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI);
		}

		unsigned int midJ;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI),  BootstrapCapture_SuperIndex));
		for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI),  BootstrapCapture_Dictionaries)); midJ++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI),  BootstrapCapture_Dictionaries),  midJ));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI),  BootstrapCapture_Dictionaries));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI));

		for (midI++; midI < OrderSize; midI++) {
			GetEleOrder(EleOrder,  midI - 1) &= GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Order),  midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BootstrapCapture_Order));
		GetEleOrder(Range,  BootstrapCapture_Order) &= EleOrder;

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number))--;

		return true;
	}

	Map LogoutBootstrapCaptureDictionaries(&SuperIndexSet, &BootstrapCaptureDictionaries, LogoutBootstrapCaptureDictionariesFunction);

	bool SelectBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BootstrapCapture_Parameter),  BootstrapCapture_Number)); midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BootstrapCapture_Order),  midI),  BootstrapCapture_Dictionaries)); midJ+=2){
				GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
				GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BootstrapCapture_Order),  midI),  BootstrapCapture_Dictionaries),  midJ);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BootstrapCapture_Order),  midI),  BootstrapCapture_Dictionaries),  midJ | 0x1),
						Range);
					break;
				}
			}
		}
		

		return true;
	}

	Map SelectBootstrapCaptureDictionaries(&OrderedPairSet, &NullElementSet, SelectBootstrapCaptureDictionariesFunction);

	bool SelectAllBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;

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

		FirstProcessedQuestionFlowMapFunction(GetEleOrder(Domain,  0), CycleAddress);

		unsigned int PendingNumber = 0;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair,  0) |= CycleAddress;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  0);
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);

			PendingNumber++;
		}

		if (PendingNumber == 0) {
			return true;
		}

		Element PendingOrder;

		GetUIntElement(UIntElement) = PendingNumber;
		UIntNewElementOrderFunction(UIntElement, PendingOrder);

		FirstProcessedQuestionFlowMapFunction(GetEleOrder(Domain,  0), CycleAddress);

		PendingNumber = 0;

		Element ZeroElement;
		Element SuperIndex;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair,  0) |= CycleAddress;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  0);
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair,  0) |= CycleAddress;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  0);
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

			GetEleOrder(ParaPair,  0) |= GetEleOrder(ZeroElement,  MapInformation);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
			SelectBootstrapCaptureDictionariesFunction(ParaPair, SuperIndex);

			if (!NullElementSetTest(SuperIndex, NullElementSet)) {
				NewOrderedPairFunction(EmptyElement, GetEleOrder(PendingOrder,  PendingNumber));
				CopyElementFunction(CycleAddress, GetEleOrder(GetEleOrder(PendingOrder,  PendingNumber),  0));
				GetEleOrder(GetEleOrder(PendingOrder,  PendingNumber),  1) &= SuperIndex;
				
				PendingNumber++;
			}

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		GetUIntElement(UIntElement) = PendingNumber;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < PendingNumber; midI++) {
			GetEleOrder(Range,  midI) &= GetEleOrder(PendingOrder,  midI);
		}

		return true;
	}

	Map SelectAllBootstrapCaptureDictionaries(&ElementOrderSet, &NullElementSet, SelectAllBootstrapCaptureDictionariesFunction);

	bool ReleaseBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BootstrapCapture_Parameter),  BootstrapCapture_Number));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BootstrapCapture_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapCaptureDictionaries(&NullElementSet, &BootstrapCaptureDictionaries, ReleaseBootstrapCaptureDictionariesFunction);

	bool BootstrapCaptureOutTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain,  0)) > (GetEleOrderSize(GetEleOrder(Domain,  1)) / 2);

		return true;
	}

	Map BootstrapCaptureOutTest(&OrderedPairSet, &BoolSet, BootstrapCaptureOutTestFunction);

	*/

	bool BootstrapSolutionDictionariesManagerTest(Element& Ele, Set& S)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  BSDM_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDM_Parameter),  BSDM_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDM_Parameter),  BSDM_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDM_Parameter),  BSDM_ExpandSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDM_Parameter),  BSDM_RetainSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDM_Parameter),  BSDM_EmptyNumber), UIntSet)) {
						return true;
					}
				}
			}
		}
		return false;
	}

	Set BootstrapSolutionDictionariesManager(EmptyElement, BootstrapSolutionDictionariesManagerTest);

	bool NewBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = BSDM_ParameterSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  BSDM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_EmptyNumber)) = 0;

		return true;
	}

	Map NewBootstrapSolutionDictionariesManager(&NullElementSet, &NullElementSet, NewBootstrapSolutionDictionariesManagerFunction);

	bool SelectBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		// 页表读必须与写互斥：Selection 是二分读，写侧（Login/压实/摘要登录）
		// 会重排页并释放旧页。post 请求线程与 inspire.start 线程并发时，
		// 读侧会拿到刚被释放的页描述符 → GetEleOrder 解引用空 KeySpace → AV
		// （实测 [CANDREG] step=E sel=0 av=0xC0000005，而同一函数在
		//  inspire.start 线程里毫发无伤）。
		std::lock_guard<std::recursive_mutex> KWLock(KRSWriteMutex);

		// Domain[1] 必须是**合法的 BSDM 形状**才能进二分：BSDM 是异构树，
		// 被当视图借用时若源已释放/被改写，`GetEleOrder(Domain,1)` 拿到的是
		// 空描述符，下一行读 BSDM_Parameter 就是野偏移
		// （实证 [SEH] 0xC0000005 @ SelectBootstrapSolutionDictionariesManager
		//  ← BootstrapPostInspireQuestion，整个 post 因此返回失败）。
		// 三道形状闸：Domain 本身、BSDM 三子槽、Parameter 的 End/EmptyNumber。
		if (GetEleOrderSize(Domain) < 2 ||
			Domain.KeySpace == nullptr ||
			GetEleOrder(Domain, 1).KeySpace == nullptr ||
			GetEleOrderSize(GetEleOrder(Domain, 1)) <= BSDM_Parameter ||
			GetEleOrder(GetEleOrder(Domain, 1),  BSDM_Parameter).KeySpace == nullptr ||
			GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1),  BSDM_Parameter)) <= BSDM_EmptyNumber ||
			GetEleOrder(GetEleOrder(Domain, 1),  BSDM_Order).KeySpace == nullptr) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		// 空表判定必须防下溢：EmptyNumber 在未建页时可能大于 End，
		// 无符号相减会得到巨大值 → 下面把 End 当非零继续走页表索引，
		// 而页表本身是空序 → GetEleOrder(空页,  偏移) 直接 AV
		// （实测 [CANDREG] step=E sel=0 av=0xC0000005）。
		unsigned int ProbeEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_End));
		unsigned int ProbeEmpty = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_EmptyNumber));
		if (ProbeEmpty >= ProbeEnd) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		// 页表为空序时同样无从二分：直接判未命中，而不是解引空 KeySpace。
		{
			Element& Ord = GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Order);
			if (Ord.KeySpace == nullptr || GetEleOrderSize(Ord) == 0) {
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_End));

		unsigned int midAddress;
		unsigned int Start = 0;

		if (SvcDiagFOn()) {
			Element& O = GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Order);
			Element& O0 = GetEleOrder(O,  0);
			fprintf(stderr, "[BSDMsel] d0ks=%p d1ks=%p ordn=%u pg0=%p pg0sz=%u end=%u page=%u%c",
				(void*)GetEleOrder(Domain,  0).KeySpace,
				(void*)GetEleOrder(Domain,  1).KeySpace,
				(unsigned int)GetEleOrderSize(O), (void*)O0.KeySpace, O0.Size,
				End, PageSize, 10);
			fflush(stderr);
		}

		while (1) {
			if (Start >= End) {
				break;
			}

			midAddress = (Start + End) / 2;

			{
				Element& OrdC = GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Order);
				unsigned int PageCount = GetEleOrderSize(OrdC);
				unsigned int PageIdx = midAddress / PageSize;
				if (PageSize == 0 || OrdC.KeySpace == nullptr || PageIdx >= PageCount) {
					GetUIntElement(Range) = UINT_MAX;
					return true;
				}
				Element& PgC = GetEleOrder(OrdC,  PageIdx);
				if (PgC.KeySpace == nullptr ||
					(midAddress % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex >= GetEleOrderSize(PgC)) {
					GetUIntElement(Range) = UINT_MAX;
					return true;
				}
			}
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BSDMsel] chk-c d0ks=%p%c",
					(void*)GetEleOrder(Domain,  0).KeySpace, 10); fflush(stderr);
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
			GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain,  1),  BSDM_Order),  midAddress / PageSize),  (midAddress % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BSDMsel] loop mid=%u p0ks=%p p1ks=%p dsz=%u%c", midAddress,
					(void*)GetEleOrder(ParaPair,  0).KeySpace,
					(void*)GetEleOrder(ParaPair,  1).KeySpace,
					GetEleOrder(ParaPair,  0).Size, 10);
				fflush(stderr);
			}
			ElementEqualFunction(ParaPair, BoolElement);
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BSDMsel] eq mid=%u r=%d%c", midAddress,
					(int)GetBoolElement(BoolElement), 10); fflush(stderr);
			}
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midAddress;
				return true;
			}

			SuperIndexLessFunction(ParaPair, BoolElement);
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BSDMsel] lt mid=%u r=%d%c", midAddress,
					(int)GetBoolElement(BoolElement), 10); fflush(stderr);
			}
			if (GetBoolElement(BoolElement)) {
				End = midAddress;
			}
			else {
				Start = midAddress + 1;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectBootstrapSolutionDictionariesManager(&OrderedPairSet, &UIntSet, SelectBootstrapSolutionDictionariesManagerFunction);

	bool LoginBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= Range;
		SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Address);

		if (GetUIntElement(Address) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End));

		// 扩容判据必须按"需要的页数"算，而不是 End%PageSize==0：
		// End=6/PageSize=16 时 6%16!=0，旧判据认为不必扩容，
		// 但写入地址是页 0、页内偏移 (6%16)*BSDM_OrderSize=18，
		// 而页容量只有 PageSize=16 项 —— 越界写到相邻页槽，
		// 表现为字典页表被踩坏、后续 Select 读到空 KeySpace 即 AV
		// （实测 [BSDMsel] end=6 page=16 ordn=2 → 随后 ordN=0）。
		// 需要的页数 = 写入地址所在页 + 1（End 是下一条记录序号）。
		unsigned int NeedPages = PageSize == 0 ? 0 : (End / PageSize) + 1;
		{
			// 类型自检：本函数按 BSDM 的 OrderSize(=3) 计算写入偏移。
			// 若 Range 实际是 BEPD(OrderSize=4)，偏移会小 1/4 并踩到相邻页槽，
			// 甚至越过 Order 数组本身——而两者 Order/Parameter 槽位完全相同
			// (0/1)，混用时没有任何形状判据会拒绝，只能靠页槽数分辨：
			// BSDM 页 = PageSize*3 槽，BEPD 页 = PageSize*4 槽。
			unsigned int OrdN = (unsigned int)GetEleOrderSize(GetEleOrder(Range, BSDM_Order));
			unsigned int P0N = OrdN > 0 ? (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, BSDM_Order), 0)) : 0;
			if (OrdN > 0 && PageSize != 0 &&
				P0N != PageSize * BSDM_OrderSize && P0N != 0) {
				fprintf(stderr, "[BSDMc!] dict-is-not-BSDM ordn=%u p0n=%u expect=%u end=%u ps=%u%c",
					OrdN, P0N, PageSize * BSDM_OrderSize, End, PageSize, 10);
				fflush(stderr);
			}
		}
		if (PageSize != 0 &&
			GetEleOrderSize(GetEleOrder(Range,  BSDM_Order)) < NeedPages) {

			unsigned int PageEnd = GetEleOrderSize(GetEleOrder(Range,  BSDM_Order));
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_ExpandSize));
			
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			unsigned int TgtPages = NeedPages + ExpandSize;
			if (TgtPages < PageEnd) TgtPages = PageEnd;
			GetUIntElement(UIntElement) = TgtPages;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < PageEnd; midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  BSDM_Order),  midI);
			}

			GetUIntElement(UIntElement) = PageSize * BSDM_OrderSize;
			for (midI = PageEnd; midI < TgtPages; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  midI));
			}

			if (SvcDiagFOn()) {
				fprintf(stderr, "[BSDMw] login-rebuild oldN=%u newN=%u end=%u page=%u%c",
					PageEnd, TgtPages, End, PageSize, 10); fflush(stderr);
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BSDM_Order));
			GetEleOrder(Range,  BSDM_Order) &= NewOrder;
		}

		// 写入位置必须先验证：`GetEleOrder` 不做边界检查，越界时返回的是
		// 数组外的堆指针，`CopyElementFunction` 就成了堆溢出写。
		// 实测（QA_BEPD_GUARD 只读哨兵 + map 反查）写者正是本函数
		// `+0x167` 的 DeepCopyElement，目标落在 Order 数组 +0x128 处，
		// 把邻近的 48 字节页表踩成 Size=3/4，随后 BepdRow 读到坏页、
		// prepare 抛异常、整个内核退化为 host dispatch（8 次里 7 次）。
		// 判据同时校验页号与页内槽号，任一越界就不写（由调用方重试或放弃）。
		{
			unsigned int OrdN = (unsigned int)GetEleOrderSize(GetEleOrder(Range, BSDM_Order));
			unsigned int PgIdx = PageSize == 0 ? 0 : (End / PageSize);
			unsigned int Slot = PageSize == 0 ? 0 : ((End % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
			bool ShapeOk = PageSize != 0 && OrdN > 0 && PgIdx < OrdN;
			unsigned int PgN = ShapeOk ? (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, BSDM_Order), PgIdx)) : 0;
			if (ShapeOk && Slot >= PgN) {
				fprintf(stderr, "[BSDMw!] write-oob end=%u page=%u ordn=%u pgn=%u slot=%u%c",
					End, PgIdx, OrdN, PgN, Slot, 10);
				fflush(stderr);
				ShapeOk = false;
			}
			if (ShapeOk && SvcDiagFOn()) {
				Element& Pg = GetEleOrder(GetEleOrder(Range, BSDM_Order), PgIdx);
				fprintf(stderr, "[BSDMw] end=%u pg=%u ordn=%u pgn=%u slot=%u pgks=%p ordks=%p%c",
					End, PgIdx, OrdN, PgN, Slot, (void*)Pg.KeySpace,
					(void*)GetEleOrder(Range, BSDM_Order).KeySpace, 10);
				fflush(stderr);
			}
			if (!ShapeOk) {
				Element ExcElement;
				throw ExcElement;
			}
			CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  BSDM_Order),  PgIdx),  Slot));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End))++;

		SortBootstrapSolutionDictionariesManagerFunction(EmptyElement, Range);

		return true;
	}

	Map LoginBootstrapSolutionDictionariesManager(&SuperIndexSet, &BootstrapSolutionDictionariesManager, LoginBootstrapSolutionDictionariesManagerFunction);

	bool LogoutBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= Range;
		SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(UIntElement);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range,  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap),  BSDMDM_Release)).MapActive(
				EmptyElement,
				GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries)
			);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_EmptyNumber))++;

		return true;
	}

	Map LogoutBootstrapSolutionDictionariesManager(&SuperIndexSet, &BootstrapSolutionDictionariesManager, LogoutBootstrapSolutionDictionariesManagerFunction);

	bool ReadBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain,  0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Parameter),  BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Order),  Address / PageSize),  (Address % PageSize)* BSDM_OrderSize + BSDM_Dictionaries);

		return true;
	}

	Map ReadBootstrapSolutionDictionariesManagerDictionaries(&OrderedPairSet, &NullElementSet, ReadBootstrapSolutionDictionariesManagerDictionariesFunction);

	bool SetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain,  0)) >= GetUIntElement(GetEleOrder(GetEleOrder(
			Range,  BSDM_Parameter),  BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		{
			// 越界守卫：Address 必须落在已建页的容量内。
			unsigned int OrdN = (unsigned int)GetEleOrderSize(GetEleOrder(Range, BSDM_Order));
			unsigned int PgIdx = PageSize == 0 ? 0 : (Address / PageSize);
			unsigned int Slot = PageSize == 0 ? 0 : ((Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);
			unsigned int PgN = (PgIdx < OrdN) ? (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, BSDM_Order), PgIdx)) : 0;
			if (PageSize == 0 || PgIdx >= OrdN || Slot >= PgN) {
				fprintf(stderr, "[BSDMo!] set-dict-oob addr=%u ps=%u ordn=%u pg=%u pgn=%u slot=%u%c",
					Address, PageSize, OrdN, PgIdx, PgN, Slot, 10);
				fflush(stderr);
				Element ExcElement;
				throw ExcElement;
			}
		}

		if (SvcDiagFOn()) {
			Element& Tgt = GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order),
				Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);
			Element& Src = GetEleOrder(Domain, 1);
			fprintf(stderr, "[BSDMs] addr=%u tgtks=%p tgtsz=%u srcks=%p srcsz=%u srcn=%u%c",
				Address, (void*)Tgt.KeySpace, Tgt.Size, (void*)Src.KeySpace, Src.Size,
				(unsigned int)GetEleOrderSize(Src), 10);
			fflush(stderr);
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries)
			&= GetEleOrder(Domain,  1);

		if (SvcDiagFOn()) { fprintf(stderr, "[BSDMs] after addr=%u done%c", Address, 10); fflush(stderr); }

		return true;
	}

	Map SetBootstrapSolutionDictionariesManagerDictionaries(&OrderedPairSet, &BootstrapSolutionDictionariesManager, SetBootstrapSolutionDictionariesManagerDictionariesFunction);

	// BSDM 两次挂接的 SEH 壳。
	//
	// 目标槽位于历史遗留的页表里，形状不受控；`try/catch` 接不到访问违例
	// （实测 av=8 会在前一条候选被 [BEPDse] 接住之后、下一条候选挂接时冒出）。
	// 挂接失败只该少一条候选字典，不该让内核启动降级。
	__declspec(noinline) bool SetBsdmDictionariesGuarded(Element& Domain, Element& Range)
	{
		__try {
			return SetBootstrapSolutionDictionariesManagerDictionariesFunction(Domain, Range);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[BSDMse] set-dict-av code=0x%08X%c",
				(unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
			return false;
		}
	}

	__declspec(noinline) bool SetBsdmDictionariesMapGuarded(Element& Domain, Element& Range)
	{
		__try {
			return SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Domain, Range);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[BSDMse] set-map-av code=0x%08X%c",
				(unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
			return false;
		}
	}

	bool GetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain,  0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Parameter),  BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);

		return true;
	}

	Map GetBootstrapSolutionDictionariesManagerDictionaries(&OrderedPairSet, &NullElementSet, GetBootstrapSolutionDictionariesManagerDictionariesFunction);

	bool ReadBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain,  0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Parameter),  BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap);

		return true;
	}

	Map ReadBootstrapSolutionDictionariesManagerDictionariesMap(&OrderedPairSet, &NullElementSet, ReadBootstrapSolutionDictionariesManagerDictionariesMapFunction);

	bool SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain,  0)) >= GetUIntElement(GetEleOrder(GetEleOrder(
			Range,  BSDM_Parameter),  BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		{
			unsigned int OrdN = (unsigned int)GetEleOrderSize(GetEleOrder(Range, BSDM_Order));
			unsigned int PgIdx = PageSize == 0 ? 0 : (Address / PageSize);
			unsigned int Slot = PageSize == 0 ? 0 : ((Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap);
			unsigned int PgN = (PgIdx < OrdN) ? (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, BSDM_Order), PgIdx)) : 0;
			if (PageSize == 0 || PgIdx >= OrdN || Slot >= PgN) {
				fprintf(stderr, "[BSDMo!] set-map-oob addr=%u ps=%u ordn=%u pg=%u pgn=%u slot=%u%c",
					Address, PageSize, OrdN, PgIdx, PgN, Slot, 10);
				fflush(stderr);
				Element ExcElement;
				throw ExcElement;
			}
			if (SvcDiagFOn()) {
				Element& Tgt = GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order), PgIdx), Slot);
				Element& Src = GetEleOrder(Domain, 1);
				fprintf(stderr, "[BSDMM] addr=%u slot=%u tgtks=%p tgtsz=%u srcks=%p srcsz=%u srcn=%u%c",
					Address, Slot, (void*)Tgt.KeySpace, Tgt.Size, (void*)Src.KeySpace, Src.Size,
					(unsigned int)GetEleOrderSize(Src), 10);
				fflush(stderr);
			}
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap)
			&= GetEleOrder(Domain,  1);

		if (SvcDiagFOn()) { fprintf(stderr, "[BSDMM] after addr=%u%c", Address, 10); fflush(stderr); }

		return true;
	}

	Map SetBootstrapSolutionDictionariesManagerDictionariesMap(&OrderedPairSet, &BootstrapSolutionDictionariesManager, SetBootstrapSolutionDictionariesManagerDictionariesMapFunction);

	bool GetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain,  0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Parameter),  BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  BSDM_Order),  Address / PageSize),  (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap);

		return true;
	}

	Map GetBootstrapSolutionDictionariesManagerDictionariesMap(&OrderedPairSet, &NullElementSet, GetBootstrapSolutionDictionariesManagerDictionariesMapFunction);

	bool SortBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End));

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ, midK;
		unsigned int Start;

		for (midI = 0; midI < End; midI++) {
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  BSDM_Order),  midI / PageSize),  (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
				break;
			}
		}

		if (midI == End) {
			return true;
		}
		else {
			Start = midI;
		}

		bool SwapState;

		for (midI = End - 1; midI > Start; midI--) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  BSDM_Order),  midI / PageSize),  (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
				continue;
			}

			SwapState = true;

			for (midJ = Start; midJ < midI;) {
				for (midK = midJ + 1; midK <= midI; midK++) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  midK / PageSize),  (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
						break;
					}
				}

				if (midK > midI || midK >= End) {
					break;
				}
				else {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  midK / PageSize),  (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
					GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);

					SuperIndexLessFunction(ParaPair, BoolElement);

					if (GetBoolElement(BoolElement)) {
						SwapState = false;

						SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex),
							GetEleOrder(GetEleOrder(GetEleOrder(
								Range,  BSDM_Order),  midK / PageSize),  (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

						SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_Dictionaries),
							GetEleOrder(GetEleOrder(GetEleOrder(
								Range,  BSDM_Order),  midK / PageSize),  (midK % PageSize) * BSDM_OrderSize + BSDM_Dictionaries));

						SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap),
							GetEleOrder(GetEleOrder(GetEleOrder(
								Range,  BSDM_Order),  midK / PageSize),  (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap));
					}

					midJ = midK;
				}
			}

			if (SwapState) {
				break;
			}
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, BoolElement);

		return true;
	}

	Map SortBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, SortBootstrapSolutionDictionariesManagerFunction);

	bool DefragmentBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End));

		unsigned int midI, midJ;

		bool SwapState;

		for (midI = End - 1; midI > 0; midI--) {
			SwapState = true;

			for (midJ = 0; midJ < midI; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet) &&
					!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  (midJ + 1) / PageSize),  ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
					SwapState = false;

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range,  BSDM_Order),  (midJ + 1) / PageSize),  ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_Dictionaries),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range,  BSDM_Order),  (midJ + 1) / PageSize),  ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_Dictionaries));

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  BSDM_Order),  midJ / PageSize),  (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range,  BSDM_Order),  (midJ + 1) / PageSize),  ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap));
				}
			}

			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map DefragmentBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, DefragmentBootstrapSolutionDictionariesManagerFunction);

	bool RetainBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_RetainSize));
		unsigned int EmptyNumber = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_EmptyNumber));

		// 必须防下溢：EmptyNumber 可能大于 End（未建页/登出计数超前），
		// 无符号相减会得到巨大值，随后 AimPageSize 也巨大 —— 页表被"扩"到
		// 天文数字或反复重分配，读侧随即读到被释放的页（[BSDMsel] ordN 突变）。
		if (EmptyNumber > End) EmptyNumber = End;
		if (PageSize == 0) return true;
		unsigned int AimSize = End - EmptyNumber;
		unsigned int AimPageSize = (AimSize + PageSize - 1) / PageSize;

		if (GetEleOrderSize(GetEleOrder(Range,  BSDM_Order)) > (AimPageSize + RetainSize)) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			GetUIntElement(UIntElement) = AimPageSize + RetainSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < AimPageSize + RetainSize; midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  BSDM_Order),  midI);
			}

			for (midI; midI < GetEleOrderSize(GetEleOrder(Range,  BSDM_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Order),  midI));
			}

			fprintf(stderr, "[BSDMw] retain-cut aim=%u retain=%u curN=%u end=%u empty=%u%c",
				AimPageSize, RetainSize,
				(unsigned int)GetEleOrderSize(GetEleOrder(Range,  BSDM_Order)),
				End, EmptyNumber, 10); fflush(stderr);
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BSDM_Order));

			GetEleOrder(Range,  BSDM_Order) &= NewOrder;
		}

		return true;
	}

	Map RetainBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, RetainBootstrapSolutionDictionariesManagerFunction);

	bool ReleaseBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDM_Parameter),  BSDM_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BSDM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, ReleaseBootstrapSolutionDictionariesManagerFunction);

	// ---------- BootstrapEmptyParentDictionaries (BEPD) ----------

	bool BootstrapEmptyParentDictionariesTest(Element& Ele, Set& S)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  BEPD_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BEPD_Parameter),  BEPD_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BEPD_Parameter),  BEPD_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BEPD_Parameter),  BEPD_ExpandSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BEPD_Parameter),  BEPD_RetainSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BEPD_Parameter),  BEPD_EmptyNumber), UIntSet)) {
						return true;
					}
				}
			}
		}
		return false;
	}

	Set BootstrapEmptyParentDictionaries(EmptyElement, BootstrapEmptyParentDictionariesTest);

	// ── 序槽位的**所有权**替换（全仓唯一入口）──────────────────────────
	//
	// `Slot &= New` 是**描述符搬移**：它把 `New` 的 {Size, KeySpace} 直接
	// 赋给 `Slot`，并把 `New` 清空。看起来"接管"，实际上如果 `New` 的
	// 缓冲本身是从别处 `&=` 搬来的，而那块内存随后被 Release，槽位就
	// 指向已 free 的内存——描述符看着完好（Size 正常），内容全是回收后
	// 的残值。
	//
	// 实测（候选字典扩容）：先 Release 旧页数组、再 `&= NewOrder`，
	// `[pre] new0sz=1024 new0n=64` → `[post] p0n=64` 看似成功，
	// 但**下一层**读同一页 `raw[0..3]=0 rown=0`，字段数组已回收。
	//
	// 本函数把"释放旧 + 接管新"这两步做在一个明确顺序里：
	//   1) 先把 New 的所有权移到局部 Tmp（New 清空，缓冲不受 Slot 影响）
	//   2) 再释放 Slot 原内容
	//   3) 最后把 Tmp 移进 Slot
	// 这样任何一步都不会释放到将被接管的缓冲。
	//
	// 禁止再在任何地方手写 "Release(...); X &= Y;" 这种顺序。
	static void ReplaceOrderOwning(Element& Slot, Element& New)
	{
		// ★ `|=` **只复制描述符，不清空右侧**！
		// `Element::operator|=`（`E_S_M/E_S_M.cpp:97`）只有两句：
		//     Size = Ele.Size;  KeySpace = Ele.KeySpace;
		// 所以 `Tmp |= New` 之后 `New.KeySpace` 仍指向同一块缓冲，
		// 本函数返回时 `New`（调用方的局部 `NewOrder`）析构会 `delete[]`
		// 它——而这块缓冲此时已归 `Slot` 所有 ⇒ **双重释放**。
		// 实测 `[GRW2] post newks=...FD20 slotks=...FD20`（两处同址），
		// 紧接着 `[MF] bad-free ptr=...FD20 size=48 FOREIGN`
		// （报 FOREIGN 是因为 magic 校验追不上别名，不代表不是我们的）。
		//
		// 因此每次"搬"之后必须显式清空来源，否则所有权没有真正转移。
		// 这也是本文件里大量 `|=` 浅绑定事故的总根源。
		Element Tmp;
		if (New.KeySpace != nullptr) {
			Tmp |= New;
			ZeroElementFunction(EmptyElement, New);   // 真正交出所有权
		}
		ReleaseElementFunction(EmptyElement, Slot);
		if (Tmp.KeySpace != nullptr) {
			Slot |= Tmp;
			ZeroElementFunction(EmptyElement, Tmp);
		}
	}

	// ── 条目查找（BEPD 的唯一"按键找行号"入口）──────────────────────────
	//
	// `ParaPair` 这类临时序对在多点复用，而 `|=` 只在**空槽**上才真的赋值：
	// 上一轮残留的描述符会让下一轮静默沿用旧值（实测同一 key 一轮命中、
	// 下一轮不命中）。这里每次进入都先清空两个槽。
	// 当前 BEPD 操作上下文编号：调用方进入关键路径前设置，用于把
	// "页变成野指针"的那一刻和具体调用点关联起来。
	static volatile unsigned int s_BepdCtx = 0;

	// 字典本体是否具备可用的三件套（Order/Parameter + 五个 UInt 参数）。
	static bool BepdShapeOk(Element& Dict)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		if (Dict.KeySpace == nullptr ||
			Dict.Size == 0 ||
			GetEleOrderSize(Dict) <= BEPD_Parameter) return false;
		Element& Prm = GetEleOrder(Dict, BEPD_Parameter);
		// BEPD_Parameter 必须是**实化的 5 槽序**；仅"描述符非空"不够：
		// 一个新登录时旧 `&= {0,nullptr}` 过的槽位，KeySpace 仍指向一块
		// 已清空的缓冲，`GetUIntElement` 会读到 0 或被判空。
		if (Prm.KeySpace == nullptr || Prm.Size == 0) return false;
		if (GetEleOrderSize(Prm) <= BEPD_EmptyNumber) return false;
		// 五个参数槽都必须是合法 UInt（4 字节缓冲）。
		unsigned int Probes[5] = { BEPD_PageSize, BEPD_End, BEPD_ExpandSize,
			BEPD_RetainSize, BEPD_EmptyNumber };
		for (unsigned int I = 0; I < 5; I++) {
			Element& P = GetEleOrder(Prm, Probes[I]);
			if (P.KeySpace == nullptr || P.Size != sizeof(unsigned int)) return false;
		}
		return true;
	}

	static bool BepdFindKey(Element& Dict, Element& Key, unsigned int* Out)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		if (!BepdShapeOk(Dict)) return false;
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		GetEleOrder(Pair, 0) |= Key;
		GetEleOrder(Pair, 1) |= Dict;
		Element Addr;
		NewUIntElementFunction(EmptyElement, Addr);
		bool Ok = false;
		try {
			Ok = SelectBootstrapEmptyParentDictionariesFunction(Pair, Addr);
		}
		catch (...) { Ok = false; }
		unsigned int A = GetUIntElement(Addr);
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Addr);
		if (!Ok) return false;
		*Out = A;
		return A != UINT_MAX;
	}

	// ── BEPD 条目寻址的**唯一**入口 ─────────────────────────────────────
	//
	// 布局事实：`BEPD_Order` 每页 `PageSize` 个条目，每个条目
	// `BEPD_OrderSize` 个槽；页与条目是**扁平**排列的，所以第 N 条的位置是
	//
	//     页号   = N / (PageSize * BEPD_OrderSize)
	//     页内   = (N % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize
	//     第 S 槽 = GetEleOrder(Row, S)
	//
	// 此前各处混用了两种写法：页号按 `N / PageSize` 算、页内偏移按
	// `(N % PageSize) * OrderSize + S` 算，两者各自都"差一层"，
	// 于是第 2 条起就写到别的条目（或根本不存在）的槽上，
	// 表现为 `CopyElementFunction` 直接 AV。
	//
	// 现在所有 BEPD 条目访问一律经过这里，禁止再手写页号/偏移。
	// 只读查找：不修改字典（`Select` 二分查找走这条）。
	static Element* BepdRowReadOnly(Element& Dict, unsigned int N)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		Element& Prm = GetEleOrder(Dict, BEPD_Parameter);
		if (Prm.KeySpace == nullptr || GetEleOrderSize(Prm) < 3) return nullptr;
		unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, BEPD_PageSize));
		unsigned int Stride = PageSize * BEPD_OrderSize;
		if (Stride == 0) return nullptr;
		Element& Order = GetEleOrder(Dict, BEPD_Order);
		if (Order.KeySpace == nullptr) return nullptr;
		unsigned int PageIdx = N / Stride;
		if (PageIdx >= GetEleOrderSize(Order)) return nullptr;
		Element& Page = GetEleOrder(Order, PageIdx);
		if (Page.KeySpace == nullptr) return nullptr;
		unsigned int Off = (N % Stride) * BEPD_OrderSize;
		if (Off + BEPD_OrderSize > GetEleOrderSize(Page)) return nullptr;
		Element& Row = GetEleOrder(Page, Off);
		// 只读路径**不**补建：形状不对就当没有这一行，由调用方决定
		// （二分查找按"未命中"处理，不写字典）。
		if (Row.KeySpace == nullptr || Row.Size != sizeof(Element) * BEPD_OrderSize) return nullptr;
		return &Row;
	}

	static Element* BepdRow(Element& Dict, unsigned int N)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		Element& Prm = GetEleOrder(Dict, BEPD_Parameter);
		// `BEPD_Parameter` 是 5 槽序：判"至少这几槽都在"，不能写成
		// `GetEleOrderSize(Prm) <= BEPD_PageSize`——那是拿 0 和 16 比，
		// 健康字典也会被判坏，随后每次都返回空指针。
		if (Prm.KeySpace == nullptr || GetEleOrderSize(Prm) < 3) return nullptr;
		unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, BEPD_PageSize));
		unsigned int Stride = PageSize * BEPD_OrderSize;
		if (Stride == 0) return nullptr;
		Element& Order = GetEleOrder(Dict, BEPD_Order);
		if (Order.KeySpace == nullptr) return nullptr;
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BRo] N=%u oks=%p ordn=%u o0ks=%p o0sz=%u tid=%lu%c",
				N, (void*)Order.KeySpace, (unsigned int)GetEleOrderSize(Order),
				(void*)GetEleOrder(Order, 0).KeySpace, GetEleOrder(Order, 0).Size,
				(unsigned long)GetCurrentThreadId(), 10);
			if (GetEleOrder(Order, 0).Size < Stride * sizeof(Element)) {
				for (unsigned int PI = 0; PI < 3 && PI < GetEleOrderSize(Order); PI++) {
					Element& P = GetEleOrder(Order, PI);
					fprintf(stderr, "[BRo!] pg%u ks=%p sz=%u ordtest=%d dic=%p dsz=%u prmks=%p%c",
						PI, (void*)P.KeySpace, P.Size,
						(int)ElementOrderSetTest(P, ElementOrderSet),
						(void*)Dict.KeySpace, Dict.Size,
						(void*)GetEleOrder(Dict, BEPD_Parameter).KeySpace, 10);
				}
				unsigned int W[8] = {0,0,0,0,0,0,0,0};
				if (Order.KeySpace != nullptr) {
					unsigned int NW = Order.Size / 4 < 8 ? Order.Size / 4 : 8;
					memcpy(W, Order.KeySpace, NW * 4);
				}
				fprintf(stderr, "[BRo#] raw=%08X %08X %08X %08X %08X %08X ordsz=%u%c",
					W[0], W[1], W[2], W[3], W[4], W[5], Order.Size, 10);
			}
			fflush(stderr);
		}
		unsigned int PageIdx = N / Stride;
		if (PageIdx >= GetEleOrderSize(Order)) {
			fprintf(stderr, "[BRx] N=%u page=%u pages=%u stride=%u ps=%u -> page-oob%c",
				N, PageIdx, (unsigned int)GetEleOrderSize(Order), Stride, PageSize, 10);
			fflush(stderr);
			return nullptr;
		}
		Element& Page = GetEleOrder(Order, PageIdx);
		if (SvcDiagFOn()) {
			static unsigned int sPgDbg = 0;
			if (sPgDbg < 12) {
				sPgDbg++;
				fprintf(stderr, "[BRp] N=%u pg=%u pgsz=%u pgn=%u pgks=%p ordks=%p%c",
					N, PageIdx, Page.Size, (unsigned int)GetEleOrderSize(Page),
					(void*)Page.KeySpace, (void*)Order.KeySpace, 10);
				fflush(stderr);
			}
		}
		if (Page.KeySpace == nullptr) {
			fprintf(stderr, "[BRx] N=%u page=%u pageks=null pages=%u%c",
				N, PageIdx, (unsigned int)GetEleOrderSize(Order), 10);
			fflush(stderr);
			return nullptr;
		}
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BRs] N=%u pg=%u pgsz=%u pgn=%u pgks=%p ctx=%u%c",
				N, PageIdx, Page.Size, (unsigned int)GetEleOrderSize(Page),
				(void*)Page.KeySpace, s_BepdCtx, 10);
			fflush(stderr);
		}
		unsigned int Off = (N % Stride) * BEPD_OrderSize;
		if (Off + BEPD_OrderSize > GetEleOrderSize(Page)) {
			fprintf(stderr, "[BRx] N=%u off=%u pgn=%u pages=%u pks=%p ordn=%u ordsz=%u%c",
				N, Off, (unsigned int)GetEleOrderSize(Page),
				(unsigned int)GetEleOrderSize(Order), (void*)Page.KeySpace,
				(unsigned int)GetEleOrderSize(Order), Order.Size, 10); fflush(stderr);
			return nullptr;
		}
		// 行槽可能只被实化到"够写"的程度（构造/扩容时整页按
		// `PageSize * OrderSize` 建满，但排序/搬移后个别槽可能只留空描述符）。
		// 这里只要求**缓冲区可写**，不要求 Size 恰好等于满行：
		// 空描述符 `{0,nullptr}` 是合法起点，写入方会自己建槽。
		Element& Row = GetEleOrder(Page, Off);
		// 行槽必须是**满行**（`BEPD_OrderSize` 个槽）。
		//
		// 只判 `KeySpace == nullptr` 不够：页里可能残留一个"尺寸不对"的
		// 元素（例如单个 4 字节 UInt，Size=4），它既非空也不是行，按
		// `GetEleOrder(Row, S)` 写就是越界解引用（实测页 SIZE 从 1024
		// 退化成 4，随后 AV 在引擎准备阶段）。
		if (Row.KeySpace == nullptr || Row.Size != sizeof(Element) * BEPD_OrderSize) {
			// 空槽或残骸：就地重建为满行，让调用方可以按 `GetEleOrder(Row, S)` 写。
			Element Shape;
			Element UIntShape;
			NewUIntElementFunction(EmptyElement, UIntShape);
			GetUIntElement(UIntShape) = BEPD_OrderSize;
			UIntNewElementOrderFunction(UIntShape, Shape);
			ReleaseElementFunction(EmptyElement, UIntShape);
			// 重建必须**释放旧缓冲**再接管：只做 `&=` 会让旧缓冲泄漏，
			// 且页里残留的那个 4 字节元素与新建的行共用描述符来源，
			// 是之前"页尺寸从 1024 退化成 4"的直接原因。
			// ★ 不能直接 delete[]：哪怕 Row 是页内子元素，
			// 它的 KeySpace 也可能是「父页一块整体分配 + 按偏移切分」
			// 的内部指针，对它 delete[] 就是非法释放
			// （实测 [MF] bad-free kind=FOREIGN，紧跟在
			//  [BEPDlg-g] after ordn=3 之后，直接把 post 打成 ok=False）。
			// 空描述符就够了：旧缓冲的所有权属上层，
			// 这里只是不再引用它。
			Row.Size = 0;
			Row.KeySpace = nullptr;
			Row &= Shape;
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BRr] rebuild N=%u pg=%u off=%u rowsz=%u tid=%lu%c",
					N, PageIdx, Off, Row.Size, (unsigned long)GetCurrentThreadId(), 10);
				fflush(stderr);
			}
		}
		return &Row;
	}

	static Element* BepdSlot(Element& Dict, unsigned int N, unsigned int Slot)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		// 槽级访问一律走只读版本：`BepdSlot` 的调用方既可能是读（Select）
		// 也可能是写（Login），写入方自己会先 `BepdRow` 补建，读方不该
		// 因为一次查找而改动字典。
		Element* Row = BepdRowReadOnly(Dict, N);
		if (Row == nullptr) return nullptr;
		if (Slot >= GetEleOrderSize(*Row)) return nullptr;
		return &GetEleOrder(*Row, Slot);
	}

	Element* BepdEntrySlot(Element& Dict, unsigned int EntryIdx, unsigned int Field)
	{
		return BepdSlot(Dict, EntryIdx, Field);
	}

	// 安全版槽访问：给外部（ServiceEngine 的候选页段等）用。
	//
	// 手写 `GetEleOrder(GetEleOrder(Dict, BEPD_Order), page)` 这种链式访问
	// 只要任一层为空，`GetEleOrder` 就返回 `nullptr + 偏移`，
	// 随后解引用即 AV（实测 addr=4/8/9 与 FFFFFFFFFFFFFFFF 交替出现，
	// 崩溃点在 r0..r4 之间随机漂移——是同一处堆破坏的不同暴露面）。
	// 这里把"三层都非空且槽号在界内"一次判完，越界返回 nullptr。
	Element* BepdSafeSlotAt(Element& Dict, unsigned int PageIdx, unsigned int Slot)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		if (Dict.KeySpace == nullptr) return nullptr;
		Element& Order = GetEleOrder(Dict, BEPD_Order);
		if (Order.KeySpace == nullptr) return nullptr;
		if (PageIdx >= (unsigned int)GetEleOrderSize(Order)) return nullptr;
		Element& Page = GetEleOrder(Order, PageIdx);
		if (Page.KeySpace == nullptr) return nullptr;
		if (Slot >= (unsigned int)GetEleOrderSize(Page)) return nullptr;
		return &GetEleOrder(Page, Slot);
	}

	bool NewBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  BEPD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_EmptyNumber)) = 0;

		return true;
	}

	Map NewBootstrapEmptyParentDictionaries(&NullElementSet, &NullElementSet, NewBootstrapEmptyParentDictionariesFunction);

	bool SelectBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BEPD_Parameter),  BEPD_PageSize));
		unsigned int AimEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BEPD_Parameter),  BEPD_End))
			- GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BEPD_Parameter),  BEPD_EmptyNumber));

		unsigned int Start = 0, End = AimEnd, MidAddress;

		while (Start < End) {
			MidAddress = (Start + End) / 2;

			Element* SlotSI = BepdSlot(GetEleOrder(Domain, 1), MidAddress, BEPD_SuperIndex);
			if (SlotSI == nullptr) break;
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaPair,  1) |= *SlotSI;

			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = MidAddress;
				return true;
			}

			SuperIndexLessFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				End = MidAddress;
			}
			else {
				Start = MidAddress + 1;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectBootstrapEmptyParentDictionaries(&OrderedPairSet, &UIntSet, SelectBootstrapEmptyParentDictionariesFunction);

	bool SortBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		// 条目按超索引升序排列（`Select` 是二分查找，必须有序）。
		//
		// 旧实现是"相邻交换"的冒泡：每轮 `BepdRow(midJ-1)` / `BepdRow(midJ)`
		// 各自现算页号，交换一次后两个行指针里有一个已经指向别的页
		// （跨页边界时），后续比较就全乱；且 `continue` 会跳过剩余比较。
		// 这里改成"先取键序 → 稳定排序 → 按最终次序整行搬回"，
		// 全程只用**序号**寻址，不再持有会失效的 `Element*`。
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, BEPD_Parameter), BEPD_End));
		if (End < 2) return true;

		struct SortEntry { unsigned int Ord; unsigned int Src; std::string KeyBytes; };
		std::vector<SortEntry> Entries;
		Entries.reserve(End);

		for (unsigned int I = 0; I < End; I++) {
			Element* SlotSI = BepdSlot(Range, I, BEPD_SuperIndex);
			SortEntry E;
			E.Src = I;
			if (SlotSI != nullptr && !NullElementSetTest(*SlotSI, NullElementSet) &&
				SlotSI->KeySpace != nullptr && SlotSI->Size > 0) {
				E.Ord = 0u;
				E.KeyBytes.assign(SlotSI->KeySpace, SlotSI->Size);
			}
			else {
				// 空条目排在最后（它们只是"未用槽"，不是有效候选）。
				E.Ord = UINT_MAX;
			}
			Entries.push_back(std::move(E));
		}

		// 稳定排序：先按"是否为空"分组（空在后），再按超索引字节序（长度优先、再比字节）。
		std::stable_sort(Entries.begin(), Entries.end(),
			[](const SortEntry& A, const SortEntry& B) -> bool {
				if (A.Ord != B.Ord) return A.Ord < B.Ord;
				if (A.Ord == UINT_MAX) return false;
				if (A.KeyBytes.size() != B.KeyBytes.size()) return A.KeyBytes.size() < B.KeyBytes.size();
				if (A.KeyBytes.empty()) return false;
				return memcmp(A.KeyBytes.data(), B.KeyBytes.data(), A.KeyBytes.size()) < 0;
			});

		// 按排列置换 0..End-1 的行内 4 槽描述符（POD 快照，不触发 Element 析构，不破坏子序树）。
		{
			struct PodDesc { unsigned int Size; char* KeySpace; };
			struct PodRow { PodDesc Slots[BEPD_OrderSize]; };
			std::vector<PodRow> Shadow(Entries.size());
			for (size_t I = 0; I < Entries.size(); I++) {
				for (unsigned int S = 0; S < BEPD_OrderSize; S++) {
					Shadow[I].Slots[S].Size = 0;
					Shadow[I].Slots[S].KeySpace = nullptr;
				}
				Element* Row = BepdRowReadOnly(Range, Entries[I].Src);
				if (Row == nullptr) continue;
				for (unsigned int S = 0; S < BEPD_OrderSize; S++) {
					Element& Src = GetEleOrder(*Row, S);
					Shadow[I].Slots[S].Size = Src.Size;
					Shadow[I].Slots[S].KeySpace = Src.KeySpace;
				}
			}
			for (size_t I = 0; I < Entries.size(); I++) {
				Element* Row = BepdRow(Range, static_cast<unsigned int>(I));
				if (Row == nullptr) continue;
				for (unsigned int S = 0; S < BEPD_OrderSize; S++) {
					Element& Dst = GetEleOrder(*Row, S);
					Dst.Size = Shadow[I].Slots[S].Size;
					Dst.KeySpace = Shadow[I].Slots[S].KeySpace;
				}
			}
		}
		return true;
	}

	Map SortBootstrapEmptyParentDictionaries(&NullElementSet, &BootstrapEmptyParentDictionaries, SortBootstrapEmptyParentDictionariesFunction);

	// Sort 的 SEH 壳：`Login` 尾部必调，排序要按字节比较键、按最终次序整行搬回，
	// 这两步都直接解引用行内槽。一次 `Login` 的中途失败会把字典留在"部分写"
	// 状态，紧随其后的排序就会踩到这种半成品上（实测 [BEPDse] 之后紧跟
	// av=8 且不带任何指纹）。排序失败不该让整条登记链崩掉，代价只是
	// 该字典暂时不有序，下一次成功 `Login` 会重排。
	__declspec(noinline) bool SortBepdGuarded(Element& Domain, Element& Range)
	{
		__try {
			return SortBootstrapEmptyParentDictionariesFunction(Domain, Range);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[BEPDse] sort-av code=0x%08X%c",
				(unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
			return false;
		}
	}

	// Domain = <SolutionSuperIndex, SolutionInformation>; AllowLoad defaults to false —
	// 条目登录即休眠（分支候选零命中起步）。恒通条目（引擎自驱动循环页）由
	// 挂接方经 SetBootstrapEmptyParentAllowLoad 显式放行；分支候选由
	// 筛选调控原语 FilterApplyAllowLoad 放行所选。
	bool LoginBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		// 注意：本函数**不**再自建 `ParaPair`。查重走 `BepdFindKey`（自带临时对），
		// 行写入走 `BepdRow`。此前这里新建了一个对却从未释放，而 `|=`
		// 又把 `Domain[0]`／`Range` 的描述符搬进来，函数结束时该局部对象
		// 析构会连调用方的缓冲一起释放（实测 [MF] DOUBLE-FREE(ours)）。
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		// 按键查重：已存在则拒绝（由上层按需先 Logout）。
		{
			unsigned int Found = UINT_MAX;
			bool Dup = BepdFindKey(Range, GetEleOrder(Domain,  0), &Found);
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BEPDlg-dup] dup=%d found=%u end=%u%c", Dup ? 1 : 0, Found,
					GetUIntElement(GetEleOrder(GetEleOrder(Range, BEPD_Parameter), BEPD_End)), 10);
				fflush(stderr);
			}
			if (Dup) {
				Element ExcElement;
				throw ExcElement;
			}
		}

		if (SvcDiagFOn()) {
			Element& PrmI = GetEleOrder(Range, BEPD_Parameter);
			fprintf(stderr, "[BEPDlg-in] rsz=%u rks=%d rn=%u prmsz=%u prmks=%d prmn=%u dsz=%u dks=%d tid=%lu%c",
				Range.Size, Range.KeySpace != nullptr ? 1 : 0, (unsigned int)GetEleOrderSize(Range),
				PrmI.Size, PrmI.KeySpace != nullptr ? 1 : 0,
				(unsigned int)GetEleOrderSize(PrmI),
				Domain.Size, GetEleOrder(Domain, 0).KeySpace != nullptr ? 1 : 0,
				(unsigned long)GetCurrentThreadId(), 10);
			fflush(stderr);
			if (PrmI.KeySpace != nullptr) {
				fprintf(stderr, "[BEPDlg-in]  p0sz=%u p1sz=%u p2sz=%u p3sz=%u p4sz=%u%c",
					GetEleOrder(PrmI, 0).Size, GetEleOrder(PrmI, 1).Size,
					GetEleOrder(PrmI, 2).Size, GetEleOrder(PrmI, 3).Size,
					GetEleOrder(PrmI, 4).Size, 10);
				fflush(stderr);
			}
		}
		// 字典形状必须先验：参数序缺失时下面四个 GetUIntElement 全是空指针
		// 解引用（实测 AV 在 Login+0x32C，早于任何业务判断）。
		if (!BepdShapeOk(Range)) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_End));
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_ExpandSize));

		// End 是下一条记录的序号，必须是有限值：它来自字典里的一个 UInt 槽，
		// 任何一次误写都会让它变成 UINT_MAX，而 `End / PageSize` 会把页号
		// 推到天文数字，`GetEleOrder` 又没有任何边界检查——最终是一个
		// 0xFFFFFFFFFFFFFFFF 的解引用（实测 [GV] av=FFFFFFFFFFFFFFFF）。
		if (End == UINT_MAX) {
			fprintf(stderr, "[BEPDlg!] end-underflow%c", 10); fflush(stderr);
			Element ExcElement;
			throw ExcElement;
		}

		// 入口形状校验：`Domain[0]` 必须是可拷的裸缓冲，PageSize 必须非零。
		// 两者缺一，下面 `CopyElementFunction` 和 `End / PageSize` 就是未定义
		// 行为（实测 AV 在 CopyElementFunction+0xE1）。
		if (PageSize == 0) PageSize = 16;
		if (GetEleOrder(Domain, 0).KeySpace == nullptr) {
			Element ExcElement;
			throw ExcElement;
		}
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BEPDlg-s1] ps=%u end=%u exp=%u ordn=%u%c", PageSize, End, ExpandSize,
				(unsigned int)GetEleOrderSize(GetEleOrder(Range, BEPD_Order)), 10); fflush(stderr);
		}
		// 页数按**扁平布局**判断：条目 N 落在第 N/(PageSize*OrderSize) 页。
		// 旧判据 `End/PageSize == 页数` 是按"每页一条"算的，扁平化后
		// 第 2 条就往不存在的页写。
		{
			unsigned int Stride = PageSize * BEPD_OrderSize;
			unsigned int NeedPages = Stride == 0 ? 1 : (End / Stride) + 1;
			if (NeedPages > GetEleOrderSize(GetEleOrder(Range,  BEPD_Order))) {
				Element NewOrder;
				unsigned int OldPages = GetEleOrderSize(GetEleOrder(Range,  BEPD_Order));
				unsigned int TgtPages = NeedPages + ExpandSize > OldPages
					? NeedPages + ExpandSize : OldPages;

				GetUIntElement(UIntElement) = TgtPages;
				UIntNewElementOrderFunction(UIntElement, NewOrder);

				// 先搬已有页。这里必须**逐字节拷贝**，不能用 `|=`：
				// `|=` 只搬描述符，旧页数组随后被 `ReplaceOrderOwning` 释放，
				// 新页槽就指向已 free 的内存（实测扩容后 `[BEPDx]` 根本不打印，
				// 直接 AV 在 `GetEleOrder(*Row, ...)`）。
				unsigned int midI;
				for (midI = 0; midI < OldPages; midI++) {
					Element& DstPage = GetEleOrder(NewOrder,  midI);
					Element& SrcPage = GetEleOrder(GetEleOrder(Range,  BEPD_Order),  midI);
					ZeroElementFunction(EmptyElement, DstPage);
					if (SrcPage.KeySpace == nullptr || SrcPage.Size == 0) continue;
					DstPage.Size = SrcPage.Size;
					DstPage.KeySpace = new char[SrcPage.Size];
					memcpy(DstPage.KeySpace, SrcPage.KeySpace, SrcPage.Size);
				}
				// 新增页整页建满：BepdRow 页内偏移为 `(N % Stride) * BEPD_OrderSize`，
				// 故单页容量必须为 `Stride * BEPD_OrderSize` 个槽。
				GetUIntElement(UIntElement) = Stride * BEPD_OrderSize;
				for (; midI < TgtPages; midI++) {
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  midI));
				}

				// ★ 所有权替换必须走唯一入口，且顺序是"先接管、再释放旧"。
				// 旧页缓冲已经被上面逐页搬到 NewOrder 里，此处若先
				// `Release(旧页数组)`，NewOrder 的页槽就会指向已释放内存
				//（实测扩容后下一层读页 raw[0..3]=0）。
				if (SvcDiagFOn()) {
					fprintf(stderr, "[BEPDlg-g] grow oldN=%u tgt=%u new0sz=%u%c", OldPages, TgtPages,
						GetEleOrder(NewOrder, 0).Size, 10); fflush(stderr);
				}
				ReplaceOrderOwning(GetEleOrder(Range,  BEPD_Order), NewOrder);
				if (SvcDiagFOn()) {
					fprintf(stderr, "[BEPDlg-g] after ordn=%u p0sz=%u p0n=%u%c",
						(unsigned int)GetEleOrderSize(GetEleOrder(Range, BEPD_Order)),
						GetEleOrder(GetEleOrder(Range, BEPD_Order), 0).Size,
						(unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, BEPD_Order), 0)), 10);
					fflush(stderr);
				}
			}
		}



		{
			if (SvcDiagFOn()) { fprintf(stderr, "[BEPDlg-r] calling BepdRow end=%u%c", End, 10); fflush(stderr); }
			Element* Row = BepdRow(Range, End);
			if (SvcDiagFOn()) { fprintf(stderr, "[BEPDlg-r] row=%p%c", (void*)Row, 10); fflush(stderr); }
			if (Row == nullptr) {
				Element ExcElement;
				throw ExcElement;
			}
			if (SvcDiagFOn()) {
				Element& D0 = GetEleOrder(Domain,  0);
				Element& T0 = GetEleOrder(*Row, BEPD_SuperIndex);
				fprintf(stderr, "[BEPDx] dsz=%u dks=%d dcap=%u rowsz=%u rown=%u tsz=%u%c",
					D0.Size, D0.KeySpace != nullptr ? 1 : 0,
					(D0.KeySpace != nullptr && D0.Size >= 12 && ((unsigned char*)D0.KeySpace)[0] == 1 &&
					 ((unsigned char*)D0.KeySpace)[1] == 0x80) ? 12u : 0u,
					Row->Size, (unsigned int)GetEleOrderSize(*Row), T0.Size, 10);
				fprintf(stderr, "[BEPDlg-s2] rowsz=%u rown=%u%c", Row->Size,
					(unsigned int)GetEleOrderSize(*Row), 10);
				fprintf(stderr, "[BEPDlg-w] before write%c", 10);
				fflush(stderr);
			}
			CopyElementFunction(GetEleOrder(Domain,  0), GetEleOrder(*Row, BEPD_SuperIndex));
			if (SvcDiagFOn()) { fprintf(stderr, "[BEPDlg-w] si ok%c", 10); fflush(stderr); }
			NewBoolElementFunction(EmptyElement, GetEleOrder(*Row, BEPD_AllowLoad));
			GetBoolElement(GetEleOrder(*Row, BEPD_AllowLoad)) = false;
			if (SvcDiagFOn()) { fprintf(stderr, "[BEPDlg-w] allow ok%c", 10); fflush(stderr); }
			GetEleOrder(*Row, BEPD_SolutionInformation) &= GetEleOrder(Domain,  1);
			if (SvcDiagFOn()) { fprintf(stderr, "[BEPDlg-w] solinfo ok%c", 10); fflush(stderr); }
		}

		// Domain[2]（可选）= 该候选的父问题签名（写进 BEPD_KeyInformation）。
		// 不传 = 保持旧的两字段登录行为（KeyInformation 留空，筛选时按
		// 无条件兜底放行）。筛选用 Mode 3 时必须传，否则同一父方案下
		// 的多个候选无法区分"哪个候选对应哪类父问题"。
		{
			Element* KIPtr = BepdSlot(Range, End, BEPD_KeyInformation);
			if (KIPtr != nullptr && GetEleOrderSize(Domain) > 2 &&
				!NullElementSetTest(GetEleOrder(Domain,  2), NullElementSet)) {
				Element& KISlot = *KIPtr;
				try {
					ReleaseElementFunction(EmptyElement, KISlot);
					// 深拷贝：CopyElement 对序只是"子描述符的浅字节拷贝"，
					// 调用方（脚本槽）随后释放心跳即让字典条目悬空——筛选段
					// 会拿悬空键域做同构判定，产出随机的 0/多命中。
					DeepCopyElementFunction(GetEleOrder(Domain,  2), KISlot);
				}
				catch (...) { }
			}
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_End))++;

		SortBepdGuarded(EmptyElement, Range);

		{
			Element& Ord = GetEleOrder(Range, BEPD_Order);
			if (SvcDiagFOn()) {
				unsigned int OrdN = (unsigned int)GetEleOrderSize(Ord);
				Element* Ord0 = (Ord.KeySpace != nullptr && OrdN > 0) ? &GetEleOrder(Ord, 0) : nullptr;
				fprintf(stderr, "[BEPDlg-o] out end=%u oks=%p ordn=%u o0ks=%p o0sz=%u dic=%p dsz=%u%c",
					GetUIntElement(GetEleOrder(GetEleOrder(Range, BEPD_Parameter), BEPD_End)),
					(void*)Ord.KeySpace, OrdN,
					(void*)(Ord0 != nullptr ? Ord0->KeySpace : nullptr),
					Ord0 != nullptr ? Ord0->Size : 0u,
					(void*)Range.KeySpace, Range.Size, 10);
				unsigned int W[8] = {0,0,0,0,0,0,0,0};
				if (Ord.KeySpace != nullptr) {
					unsigned int NW = Ord.Size / 4 < 8 ? Ord.Size / 4 : 8;
					memcpy(W, Ord.KeySpace, NW * 4);
				}
				fprintf(stderr, "[BEPDlg-o#] raw=%08X %08X %08X %08X %08X %08X ordsz=%u%c",
					W[0], W[1], W[2], W[3], W[4], W[5], Ord.Size, 10);
				fflush(stderr);
			}
			if (GetEnvironmentVariableA("QA_BEPD_GUARD", nullptr, 0) != 0 &&
				Ord.KeySpace != nullptr && Ord.Size != 0) {
				DWORD OldProt = 0;
				VirtualProtect(Ord.KeySpace, Ord.Size, PAGE_READONLY, &OldProt);
				fprintf(stderr, "[BEPDlg-o^] guard ks=%p sz=%u%c",
					(void*)Ord.KeySpace, Ord.Size, 10);
				fflush(stderr);
			}
		}

		return true;
	}

	Map LoginBootstrapEmptyParentDictionaries(&OrderedPairSet, &BootstrapEmptyParentDictionaries, LoginBootstrapEmptyParentDictionariesFunction);

	// Login 的 SEH 壳。
	//
	// 为什么需要：`Login` 自己的 `try/catch` 只能接 C++ 异常，接不到访问违例。
	// 3.6 段按符号登记分支候选时会连续调用它 5 次，任何一次踩到历史遗留的
	// 坏槽（实测 av=0 / 0x20 / FFFFFFFFFFFFFFFF 交替、失败落在候选 r0..r4
	// 之间漂移）都会直接 AV，把整个 prepare 打回 host dispatch。
	// 语义上"某个候选登记失败"只该少一个候选，不该拖垮内核启动，所以把
	// 这一层边界显式化：单次失败记 [BEPDse] 然后当作"未登记"返回。
	// 边界条件与 SvcSeedSemGuarded 相同——壳内不得存在 C++ 对象展开，
	// 因此壳只做一次调用。
	__declspec(noinline) bool LoginBepdGuarded(Element& Domain, Element& Range)
	{
		__try {
			return LoginBootstrapEmptyParentDictionariesFunction(Domain, Range);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[BEPDse] login-av code=0x%08X%c",
				(unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
			return false;
		}
	}

	bool LogoutBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= Range;
		SelectBootstrapEmptyParentDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int Address = GetUIntElement(UIntElement);

		for (unsigned int midI = 0; midI < BEPD_OrderSize; midI++) {
			Element* SlotP = BepdSlot(Range, Address, midI);
			if (SlotP != nullptr) {
				ReleaseElementFunction(EmptyElement, *SlotP);
			}
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_EmptyNumber))++;
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map LogoutBootstrapEmptyParentDictionaries(&SuperIndexSet, &BootstrapEmptyParentDictionaries, LogoutBootstrapEmptyParentDictionariesFunction);

	// Domain = <Address, BEPD>; Range = full entry copy <SuperIndex, AllowLoad, SolutionInformation>
	bool ReadBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = BEPD_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);
		ReleaseElementFunction(EmptyElement, UIntElement);

		for (unsigned int midI = 0; midI < BEPD_OrderSize; midI++) {
			Element* SlotP = BepdSlot(GetEleOrder(Domain,  1), Address, midI);
			if (SlotP != nullptr) {
				CopyElementFunction(*SlotP, GetEleOrder(Range,  midI));
			}
		}

		return true;
	}

	Map ReadBootstrapEmptyParentDictionaries(&OrderedPairSet, &NullElementSet, ReadBootstrapEmptyParentDictionariesFunction);

	// Domain = <Address, AllowLoad(Bool)>; Range = BEPD
	bool SetBootstrapEmptyParentAllowLoadFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));
		Element* SlotP = BepdSlot(Range, Address, BEPD_AllowLoad);
		if (SlotP != nullptr && SlotP->KeySpace != nullptr && SlotP->Size >= sizeof(bool)) {
			GetBoolElement((*SlotP)) = GetBoolElement(GetEleOrder(Domain,  1));
		}

		return true;
	}

	Map SetBootstrapEmptyParentAllowLoad(&OrderedPairSet, &BootstrapEmptyParentDictionaries, SetBootstrapEmptyParentAllowLoadFunction);

	// Domain = <Address, KeyInformation>; Range = BEPD。
	// 键域声明：非空 KeyInformation 使条目仅命中 MapInformation 相等
	// （为序则任一元素命中）的节点；空键域维持无条件兜底。
	bool SetBootstrapEmptyParentKeyInformationFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));
		Element* SlotP = BepdSlot(Range, Address, BEPD_KeyInformation);
		if (SlotP != nullptr) {
			ReleaseElementFunction(EmptyElement, *SlotP);
			DeepCopyElementFunction(GetEleOrder(Domain,  1), *SlotP);
		}

		return true;
	}

	Map SetBootstrapEmptyParentKeyInformation(&OrderedPairSet, &BootstrapEmptyParentDictionaries, SetBootstrapEmptyParentKeyInformationFunction);

	// ===== 候选字典求解：按问题键取"被放行的唯一候选" =====
	// 铁律第一/二段的落地点：投递端给的是**问题**，构建段要的却是切片的
	// 解法管理器（SLM）。这里把"问题键 → 候选条目"这一段做成语义明确的
	// 原语，宿主（Service_Base）在按名查不到解法时回退到它。
	//
	// Domain = {BEPD, 问题键}
	// Range = UInt，命中条目序号；UINT_MAX = 未命中
	//
	// 判定：
	//   AllowLoad == false → 跳过（候选休眠，只有筛选段能唤醒）
	//   KeyInformation 为空 → 跳过（这是"无条件条目"，用在构建路径上会
	//                        抢走所有按名查找，必须在筛选段里另行处理）
	//   KeyInformation 为序 → 任一元素与问题键相等即命中
	//   KeyInformation 单值 → 等于问题键即命中
	// 多个命中取序号最小的一条（确定性收敛）。
	bool BootstrapBranchCandidateSelectFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = UINT_MAX;

		Element& BEPD = GetEleOrder(Domain,  0);
		Element& Key = GetEleOrder(Domain,  1);
		if (NullElementSetTest(BEPD, NullElementSet) ||
			!BootstrapEmptyParentDictionariesTest(BEPD,
				BootstrapEmptyParentDictionaries) ||
			NullElementSetTest(Key, NullElementSet)) {
			return true;
		}

		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);

		auto Same = [&](Element& A, Element& B) -> bool {
			bool R = false;
			GetEleOrder(Pair,  0) |= A;
			GetEleOrder(Pair,  1) |= B;
			try { ElementEqualFunction(Pair, BoolE); R = GetBoolElement(BoolE); }
			catch (...) { R = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  1));
			return R;
		};
		// 键域匹配统一走"去尾 NUL 的字节比较"：脚本槽里的符号常带 NUL，
		// 与字典键域的 Size 不一定逐字节相同，ElementEqual 会直接判不等。
		auto SameNorm = [&](Element& A, Element& B) -> bool {
			std::string X, Y;
			if (A.KeySpace != nullptr && A.Size > 0) X.assign(A.KeySpace, A.Size);
			if (B.KeySpace != nullptr && B.Size > 0) Y.assign(B.KeySpace, B.Size);
			while (!X.empty() && X.back() == 0) X.pop_back();
			while (!Y.empty() && Y.back() == 0) Y.pop_back();
			return !X.empty() && X == Y;
		};

		// 形状测试只验了 BEPD 顶层三子槽存在，没验**子槽的数量**：
		// `BEPD_Parameter` 少一项时读 `BEPD_End` 就是越界；`BEPD_Order`
		// 页表为空时 `I / (EPg*OrderSize)` 也能整除出页号再解引用。
		// 这两处都会 AV，而调用方是投递路径（整个 post 返回失败）。
		if (GetEleOrderSize(GetEleOrder(BEPD,  BEPD_Parameter)) <= BEPD_End ||
			GetEleOrderSize(GetEleOrder(BEPD,  BEPD_Parameter)) <= BEPD_PageSize ||
			GetEleOrder(GetEleOrder(BEPD,  BEPD_Parameter),  BEPD_End).KeySpace == nullptr ||
			GetEleOrder(GetEleOrder(BEPD,  BEPD_Parameter),  BEPD_PageSize).KeySpace == nullptr ||
			GetEleOrder(BEPD,  BEPD_Order).KeySpace == nullptr ||
			GetEleOrderSize(GetEleOrder(BEPD,  BEPD_Order)) == 0) {
			ReleaseElementFunction(EmptyElement, BoolE);
			ReleaseElementFunction(EmptyElement, Pair);
			return true;
		}

		unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(
			BEPD,  BEPD_Parameter),  BEPD_PageSize));
		unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			BEPD,  BEPD_Parameter),  BEPD_End));
		if (EPg == 0) EEnd = 0;

		// Domain[2]（可选）= 1 → 不看 AllowLoad（筛选段语义：候选登录即休眠，
		// 必须由筛选段自己从全部候选里挑，否则"选择要放行、放行又要选择"。
		// 不传 / 传 0 = 只认已放行条目（构建段语义）。
		bool IgnoreAllow = false;
		if (GetEleOrderSize(Domain) > 2 &&
			!NullElementSetTest(GetEleOrder(Domain,  2), NullElementSet)) {
			try { IgnoreAllow = GetUIntElement(GetEleOrder(Domain,  2)) != 0; }
			catch (...) { IgnoreAllow = false; }
		}

		for (unsigned int I = 0; I < EEnd; I++) {
			Element* FlagP = BepdSlot(BEPD, I, BEPD_AllowLoad);
			Element* KIP = BepdSlot(BEPD, I, BEPD_KeyInformation);
			if (FlagP == nullptr || KIP == nullptr) continue;
			Element& Flag = *FlagP;
			if (NullElementSetTest(Flag, NullElementSet) || Flag.Size == 0) continue;
			if (!IgnoreAllow && !GetBoolElement(Flag)) continue;
			Element& KI = *KIP;
			if (NullElementSetTest(KI, NullElementSet) || KI.KeySpace == nullptr) continue;
			// 16/32 字节的扁平任务键名串（如 "SyllogismDecode\0" 恰为 16B == sizeof(Element)）
			// 会通过 ElementOrderSetTest(Size % 16 == 0)，直接按 Element 读会把 ASCII 字节
			// 当成 KeySpace 非规范指针导致 0xC0000005。先验证每个子元素描述符确为合法用户态缓冲。
			bool KiIsOrder = ElementOrderSetTest(KI, ElementOrderSet) && GetEleOrderSize(KI) > 0;
			if (KiIsOrder) {
				unsigned int KiN = GetEleOrderSize(KI);
				if (KiN > 256) KiIsOrder = false;
				for (unsigned int K = 0; KiIsOrder && K < KiN; K++) {
					Element& KE = GetEleOrder(KI, K);
					if (KE.Size == 0 && KE.KeySpace == nullptr) continue;
					unsigned long long PtrU = (unsigned long long)(uintptr_t)KE.KeySpace;
					if (KE.Size > 4096 || KE.KeySpace == nullptr ||
						PtrU < 0x10000ull || (PtrU >> 48) != 0ull) {
						KiIsOrder = false;
					}
				}
			}
			if (KiIsOrder && GetEleOrderSize(KI) == 0) continue;

			bool Hit = false;
			if (KiIsOrder) {
				for (unsigned int K = 0; K < GetEleOrderSize(KI) && !Hit; K++) {
					Element& KE = GetEleOrder(KI,  K);
					if (NullElementSetTest(KE, NullElementSet)) continue;
					Hit = SameNorm(KE, Key);
				}
			}
			else {
				Hit = SameNorm(KI, Key);
			}
			if (Hit) {
				GetUIntElement(Range) = I;
				break;
			}
		}

		ReleaseElementFunction(EmptyElement, BoolE);
		ReleaseElementFunction(EmptyElement, Pair);
		return true;
	}

	Map BootstrapBranchCandidateSelect(&OrderedPairSet, &UIntSet, BootstrapBranchCandidateSelectFunction);

	bool ReleaseBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  BEPD_Order)); midI++) {
			Element& Page = GetEleOrder(GetEleOrder(Range,  BEPD_Order),  midI);
			for (midJ = 0; midJ < GetEleOrderSize(Page); midJ++) {
				Element& Row = GetEleOrder(Page,  midJ);
				if (Row.KeySpace != nullptr && Row.Size == sizeof(Element) * BEPD_OrderSize) {
					for (unsigned int S = 0; S < BEPD_OrderSize; S++) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Row,  S));
					}
				}
				ReleaseElementFunction(EmptyElement, Row);
			}
			ReleaseElementFunction(EmptyElement, Page);
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BEPD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BEPD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapEmptyParentDictionaries(&NullElementSet, &BootstrapEmptyParentDictionaries, ReleaseBootstrapEmptyParentDictionariesFunction);

	// ---------- BSDMDM cursor adapters ----------
	// Uniform cursor semantics over paged dictionaries:
	//   NewAddress      : Domain=Empty -> Range = first valid entry address (UINT_MAX if none)
	//   NextAddress     : Domain=<Address, Dict> -> Range = next valid entry address (UINT_MAX if none)
	//   OutTest         : Domain=<Address, Dict> -> Bool (true = cursor exhausted / invalid)
	//   Read            : Domain=<Address, Dict> -> Range = entry value copy
	//   ReleaseAddress  : Domain=Empty -> releases the cursor element in Range
	//   Release         : Domain=Empty -> Range = whole dictionary released

	static bool BEPDEntryValidTest(Element& BEPD, unsigned int Address)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(BEPD,  BEPD_Parameter),  BEPD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(BEPD,  BEPD_Parameter),  BEPD_End));

		if (Address >= End) {
			return false;
		}
		return !NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			BEPD,  BEPD_Order),  Address / (PageSize * BEPD_OrderSize)), (Address % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize), BEPD_SuperIndex), NullElementSet);
	}

	static bool SMIMDEntryValidTest(Element& SMIMD, unsigned int Address)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(SMIMD,  SMIMD_Parameter),  SMIMD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(SMIMD,  SMIMD_Parameter),  SMIMD_End));

		if (Address >= End) {
			return false;
		}
		return !NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
			SMIMD,  SMIMD_Order),  Address / PageSize),  (Address % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex), NullElementSet);
	}

	bool BEPDDMReadFunction(Element& Domain, Element& Range)
	{
		ReadBootstrapEmptyParentDictionariesFunction(Domain, Range);
		return true;
	}

	Map BEPDDMRead(&OrderedPairSet, &NullElementSet, BEPDDMReadFunction);

	bool BEPDDMNewAddressFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BEPD_Parameter),  BEPD_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			if (BEPDEntryValidTest(Range, midI)) {
				break;
			}
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = (midI < End) ? midI : UINT_MAX;
		SwapElementFunction(UIntElement, Range);

		return true;
	}

	Map BEPDDMNewAddress(&NullElementSet, &BootstrapEmptyParentDictionaries, BEPDDMNewAddressFunction);

	bool BEPDDMNextAddressFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BEPD_Parameter),  BEPD_End));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0)) + 1;

		for (; Address < End; Address++) {
			if (BEPDEntryValidTest(GetEleOrder(Domain,  1), Address)) {
				break;
			}
		}

		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = (Address < End) ? Address : UINT_MAX;

		return true;
	}

	Map BEPDDMNextAddress(&OrderedPairSet, &UIntSet, BEPDDMNextAddressFunction);

	bool BEPDDMReleaseAddressFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map BEPDDMReleaseAddress(&NullElementSet, &UIntSet, BEPDDMReleaseAddressFunction);

	bool BEPDDMOutTestFunction(Element& Domain, Element& Range)
	{
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		GetBoolElement(Range) = (Address == UINT_MAX) ||
			!BEPDEntryValidTest(GetEleOrder(Domain,  1), Address);

		return true;
	}

	Map BEPDDMOutTest(&OrderedPairSet, &BoolSet, BEPDDMOutTestFunction);

	bool BEPDDMReleaseFunction(Element& Domain, Element& Range)
	{
		ReleaseBootstrapEmptyParentDictionariesFunction(Domain, Range);
		return true;
	}

	Map BEPDDMRelease(&NullElementSet, &BootstrapEmptyParentDictionaries, BEPDDMReleaseFunction);

	static void BSDMDMPutMap(Map& M, Element& Range, unsigned int Index)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = sizeof(Map);
		ResizeElementFunction(UIntElement, GetEleOrder(Range,  Index));
		GetMapElement(GetEleOrder(Range,  Index)) = M;
	}

	bool GetBEPDDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, Range);

		BSDMDMPutMap(BEPDDMRead, Range, BSDMDM_Read);
		BSDMDMPutMap(BEPDDMNewAddress, Range, BSDMDM_NewAddress);
		BSDMDMPutMap(BEPDDMNextAddress, Range, BSDMDM_NextAddress);
		BSDMDMPutMap(BEPDDMReleaseAddress, Range, BSDMDM_ReleaseAddress);
		BSDMDMPutMap(BEPDDMOutTest, Range, BSDMDM_OutTest);
		BSDMDMPutMap(BEPDDMRelease, Range, BSDMDM_Release);

		return true;
	}

	Map GetBEPDDictionariesMap(&NullElementSet, &NullElementSet, GetBEPDDictionariesMapFunction);

	bool SMIMDDMReadFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element MidElement;
		MidElement |= Range;

		ReadSolutionMatchInformationManagerDictionariesFunction(Domain, MidElement);

		CopyElementFunction(MidElement, Range);

		ZeroElementFunction(EmptyElement, MidElement);

		return true;
	}

	Map SMIMDDMRead(&OrderedPairSet, &NullElementSet, SMIMDDMReadFunction);

	bool SMIMDDMNewAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SMIMD_Parameter),  SMIMD_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			if (SMIMDEntryValidTest(Range, midI)) {
				break;
			}
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = (midI < End) ? midI : UINT_MAX;
		SwapElementFunction(UIntElement, Range);

		return true;
	}

	Map SMIMDDMNewAddress(&NullElementSet, &SolutionMatchInformationManagerDictionaries, SMIMDDMNewAddressFunction);

	bool SMIMDDMNextAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SMIMD_Parameter),  SMIMD_End));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0)) + 1;

		for (; Address < End; Address++) {
			if (SMIMDEntryValidTest(GetEleOrder(Domain,  1), Address)) {
				break;
			}
		}

		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = (Address < End) ? Address : UINT_MAX;

		return true;
	}

	Map SMIMDDMNextAddress(&OrderedPairSet, &UIntSet, SMIMDDMNextAddressFunction);

	bool SMIMDDMReleaseAddressFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map SMIMDDMReleaseAddress(&NullElementSet, &UIntSet, SMIMDDMReleaseAddressFunction);

	bool SMIMDDMOutTestFunction(Element& Domain, Element& Range)
	{
		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		GetBoolElement(Range) = (Address == UINT_MAX) ||
			!SMIMDEntryValidTest(GetEleOrder(Domain,  1), Address);

		return true;
	}

	Map SMIMDDMOutTest(&OrderedPairSet, &BoolSet, SMIMDDMOutTestFunction);

	bool SMIMDDMReleaseFunction(Element& Domain, Element& Range)
	{
		ReleaseSolutionMatchInformationManagerDictionariesFunction(Domain, Range);
		return true;
	}

	Map SMIMDDMRelease(&NullElementSet, &SolutionMatchInformationManagerDictionaries, SMIMDDMReleaseFunction);

	bool GetSMIMDDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, Range);

		BSDMDMPutMap(SMIMDDMRead, Range, BSDMDM_Read);
		BSDMDMPutMap(SMIMDDMNewAddress, Range, BSDMDM_NewAddress);
		BSDMDMPutMap(SMIMDDMNextAddress, Range, BSDMDM_NextAddress);
		BSDMDMPutMap(SMIMDDMReleaseAddress, Range, BSDMDM_ReleaseAddress);
		BSDMDMPutMap(SMIMDDMOutTest, Range, BSDMDM_OutTest);
		BSDMDMPutMap(SMIMDDMRelease, Range, BSDMDM_Release);

		return true;
	}

	Map GetSMIMDDictionariesMap(&NullElementSet, &NullElementSet, GetSMIMDDictionariesMapFunction);

	// ---------- Generic match-and-emit ----------

	// Build the parent-side "level -1" SMMAO cursor for one inspire node:
	// group count mirrors the solution first-level SMIO; the node lands in the
	// group whose MapInformation equals the node's MapInformation.
	static bool BootstrapConstructParentFirstLevel(Element& NodeMapInformation, Element& FirstSMIO,
		unsigned int NodeAddress, Element& SMMAO)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (NullElementSetTest(FirstSMIO, NullElementSet)) {
			NewSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);
			return false;
		}

		GetEleOrder(ParaPair,  0) |= NodeMapInformation;
		GetEleOrder(ParaPair,  1) |= FirstSMIO;
		SelectSolutionMatchInformationOrderFunction(ParaPair, UIntElement);

		unsigned int AimGroup = GetUIntElement(UIntElement);

		NewSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);

		unsigned int GroupEnd = GetUIntElement(GetEleOrder(FirstSMIO,  SMIO_End));

		GetUIntElement(GetEleOrder(SMMAO,  SMMAO_End)) = GroupEnd;

		GetUIntElement(UIntElement) = GroupEnd * SMMAO_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(SMMAO,  SMMAO_Order));

		for (unsigned int midI = 0; midI < GroupEnd; midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(
				SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_Number));

			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(
				SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder));

			if (midI == AimGroup) {
				GetUIntElement(GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_Number)) = 1;

				GetUIntElement(UIntElement) = SMMAO_OffsetOrderSize;
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder));
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder));

				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder),  SMMAO_Offset));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder),  SMMAO_SOffset));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder),  SMMAO_Address));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					SMMAO,  SMMAO_Order),  midI * SMMAO_OrderSize + SMMAO_AddressOrder),  SMMAO_Address)) = NodeAddress;
			}
		}

		return AimGroup != UINT_MAX;
	}


	// SEH 保护：深匹配/释放内部 0xC0000005 不能杀死节点线程——
	// 捕获后跳过该字典条目（C++ Element 异常同样以 SEH 码穿过 __except）。
	__declspec(noinline) static bool BMIReadNodeGuarded(Element& ParaPair, Element& Node)
	{
		__try {
			ReadQuestionFlowMapFunction(ParaPair, Node);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	__declspec(noinline) static bool BMIPageInfoGuarded(Element& Dictionaries,
		unsigned int& PageSize, unsigned int& End)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;
		__try {
			PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  SMIMD_Parameter),  SMIMD_PageSize));
			End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  SMIMD_Parameter),  SMIMD_End));
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	__declspec(noinline) static bool BMIEntryValidGuarded(Element& SMIMD, unsigned int Address)
	{
		__try {
			return SMIMDEntryValidTest(SMIMD, Address);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	__declspec(noinline) static bool BMIFetchSMIMGuarded(Element& Dictionaries,
		unsigned int midI, unsigned int PageSize, Element& SMIM)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;
		__try {
			SMIM |= GetEleOrder(GetEleOrder(GetEleOrder(
				Dictionaries,  SMIMD_Order),  midI / PageSize),  (midI % PageSize) * SMIMD_OrderSize + SMIMD_Manager);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	__declspec(noinline) static bool BMITestSMIMGuarded(Element& SMIM)
	{
		__try {
			return SolutionMatchInformationManagerTest(SMIM, SolutionMatchInformationManager);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	__declspec(noinline) static bool BMIPFLGuarded(Element& NodeMI, Element& FirstSMIO,
		unsigned int NodeAddress, Element& SMMAO)
	{
		__try {
			return BootstrapConstructParentFirstLevel(NodeMI, FirstSMIO, NodeAddress, SMMAO);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	__declspec(noinline) static bool BMICallGuarded(
		bool (*Fn)(Element&, Element&), Element& D, Element& R)
	{
		__try {
			return Fn(D, R);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	// Append one element to an ElementOrder collector (grow by one slot).
	static void BootstrapResultOrderPushBack(Element& NewEle, Element& Collector)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int OldSize = 0;
		if (!NullElementSetTest(Collector, NullElementSet)) {
			OldSize = GetEleOrderSize(Collector);
		}

		Element NewOrder;
		GetUIntElement(UIntElement) = OldSize + 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		for (unsigned int midI = 0; midI < OldSize; midI++) {
			GetEleOrder(NewOrder,  midI) &= GetEleOrder(Collector,  midI);
		}

		if (!NullElementSetTest(Collector, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, Collector);
		}
		Collector &= NewOrder;

		GetEleOrder(Collector,  OldSize) &= NewEle;
	}

	// ==== 候选适配判据（"匹配再筛选"里的筛选，发生在匹配阶段）====
	// 前置声明：深拷贝（SEH 壳，定义在文件靠后的构建段内）与分支筛选内部钩子。
	static bool BsDeepCopyGuarded(Element& Src, Element& Dst);
	static bool BsSlmDeepCopy(Element& Src, Element& Dst);
	static bool BsIsSafeElementOrder(const Element& E, unsigned int MaxItems = 256);
	static bool BsLookupEmbeddedSLMInBSDM(Element& EES, Element& SolutionSI, Element& OutSLM,
		const Element* PageKeySI = nullptr);
	static void BsRecordBsdmPageContext(unsigned int PageKeyU, unsigned int ContextU);
	static unsigned int BsLookupBsdmPageContext(unsigned int PageKeyU);
	static Element* BsFetchInspireEESActive();
	static void BsRememberInspireEES(Element& EES);
	static void BsBranchNoteFilterApplied(unsigned int PageSI, bool HasPicked);
	static void BsBranchFilterEnsureAutoLoaded(Element& Engine, Element& BSDM);
	static bool BsJudgePassWithContext(Element& KeyInfo, Element& NodeTree,
		Element* CandSLM, Element* EES, unsigned int& Judged);
	// 空父任务字典条目的 KeyInformation 有两种形态：
	//   ① 单值 / 纯值序（键域）：与节点 MapInformation 相等才成为候选（既有语义）。
	//   ② 序，首元素为父问题键，其后的序偶 {参数名, 期望值} 为适配判据：
	//      父任务节点该参数的实际值必须相等，否则本候选在匹配阶段即被筛除。
	// 于是"同一父任务的多个可选方案"完全由字典条目表达：匹配把所有候选过一遍，
	// 判据把不适配的筛掉，投递端只给父问题键与参数，不写死任何方案名。
	static std::string BsJudgeTrimNul(const std::string& S)
	{
		std::string R = S;
		while (!R.empty() && R.back() == 0) R.pop_back();
		return R;
	}

	static std::string BsJudgeBytes(Element& E)
	{
		if (E.KeySpace == nullptr || E.Size == 0) return std::string();
		return std::string(E.KeySpace, E.Size);
	}

	// 在节点参数树里按参数名找叶值（叶 = Size==0 的序偶，[0]=绑定值、[1]=参数名流）。
	static bool BsJudgeParameterValue(Element& Tree, const std::string& Name,
		std::string& OutBytes)
	{
		if (Tree.KeySpace == nullptr || Tree.Size == 0) return false;
		if (!ElementOrderSetTest(Tree, ElementOrderSet)) return false;
		unsigned int N = GetEleOrderSize(Tree);
		for (unsigned int midI = 0; midI < N; midI++) {
			Element& Leaf = GetEleOrder(Tree,  midI);
			if (NullElementSetTest(Leaf, NullElementSet)) continue;
			if (Leaf.Size == 0) {
				std::string LeafName = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(Leaf,  1)));
				if (!LeafName.empty() && LeafName == Name) {
					OutBytes = BsJudgeBytes(GetEleOrder(Leaf,  0));
					return true;
				}
				continue;
			}
			if (BsJudgeParameterValue(Leaf, Name, OutBytes)) return true;
		}
		return false;
	}

	static bool BsIsSafeElementOrder(const Element& E, unsigned int MaxItems)
	{
		if (NullElementSetTest(const_cast<Element&>(E), NullElementSet) ||
			E.KeySpace == nullptr || E.Size == 0 ||
			(E.Size % sizeof(Element)) != 0) {
			return false;
		}
		if (!ElementOrderSetTest(const_cast<Element&>(E), ElementOrderSet)) return false;
		unsigned int N = GetEleOrderSize(E);
		if (N == 0 || N > MaxItems) return false;
		for (unsigned int I = 0; I < N; I++) {
			const Element& C = GetEleOrder(const_cast<Element&>(E), I);
			if (C.KeySpace == nullptr) {
				if (C.Size != 0) return false;
				continue;
			}
			unsigned long long PtrU = (unsigned long long)(uintptr_t)C.KeySpace;
			if (PtrU < 0x10000ull || (PtrU >> 48) != 0ull || C.Size > (64u << 20)) {
				return false;
			}
		}
		return true;
	}

	static bool BsJudgeIsPair(Element& E)
	{
		if (!BsIsSafeElementOrder(E, 16)) return false;
		if (GetEleOrderSize(E) != 2) return false;
		if (NullElementSetTest(GetEleOrder(E,  0), NullElementSet)) return false;
		if (NullElementSetTest(GetEleOrder(E,  1), NullElementSet)) return false;
		return true;
	}

	static bool BsReadLiveEESValueBytes(Element& CtxSI, Element& ItemKey, Element& EES,
		std::string& OutBytes)
	{
		if (NullElementSetTest(CtxSI, NullElementSet) ||
			NullElementSetTest(ItemKey, NullElementSet) ||
			NullElementSetTest(EES, NullElementSet)) return false;
		Element UIntE, Ord, Val;
		ElementViewGuard GVal(Val);
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, Ord);
		ReleaseElementFunction(EmptyElement, UIntE);
		GetEleOrder(Ord, 0) |= CtxSI;
		GetEleOrder(Ord, 1) |= ItemKey;
		GetEleOrder(Ord, 2) |= EES;
		bool Ok = false;
		try {
			ReadElementEnvironmentSearcherFunction(Ord, Val);
			if (!NullElementSetTest(Val, NullElementSet) &&
				Val.KeySpace != nullptr && Val.Size > 0) {
				OutBytes.assign(Val.KeySpace, Val.Size);
				Ok = true;
			}
		}
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, Val);
		ZeroElementFunction(EmptyElement, GetEleOrder(Ord, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Ord, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Ord, 2));
		ReleaseElementFunction(EmptyElement, Ord);
		return Ok;
	}

	static bool BsJudgeParameterValueWithContext(Element& Tree, const std::string& Name,
		Element* CandSLM, Element* EES, std::string& OutBytes)
	{
		// 1) 在节点参数树中查找参数名匹配的叶子：{LP[0]=语境SI或字面量值, LP[1]=参数名}
		std::function<bool(Element&)> FindLeaf = [&](Element& Cur) -> bool {
			if (Cur.KeySpace == nullptr || Cur.Size == 0) return false;
			if (!BsIsSafeElementOrder(Cur, 256)) return false;
			unsigned int N = GetEleOrderSize(Cur);
			for (unsigned int midI = 0; midI < N; midI++) {
				Element& Leaf = GetEleOrder(Cur, midI);
				if (NullElementSetTest(Leaf, NullElementSet)) continue;
				if (Leaf.Size == 0 && Leaf.KeySpace != nullptr) {
					std::string LeafName = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(Leaf, 1)));
					if (!LeafName.empty() && LeafName == Name) {
						if (EES != nullptr &&
							BsReadLiveEESValueBytes(GetEleOrder(Leaf, 0), GetEleOrder(Leaf, 1), *EES, OutBytes)) {
							return true;
						}
						OutBytes = BsJudgeBytes(GetEleOrder(Leaf, 0));
						return true;
					}
					continue;
				}
				if (FindLeaf(Leaf)) return true;
			}
			return false;
		};
		if (FindLeaf(Tree)) return true;

		// 2) 若节点叶子已编译为 SuperIndex 项键（如 OpInS -> SI(917522)），经候选 SLM 的 SLPD 定位 BaseInformation 再读 EES
		if (EES != nullptr && !NullElementSetTest(*EES, NullElementSet)) {
			Element UIntE, CtxSI;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(UIntE, CtxSI);
			ReleaseElementFunction(EmptyElement, UIntE);

			if (CandSLM != nullptr &&
				SolutionLanguageExplainManagerSetTest(*CandSLM, SolutionLanguageExplainManager)) {
				using namespace SolutionLanguageExplainManager_Struct;
				using namespace SolutionLanguageParameterDictionaries_Struct;
				try {
					Element& SLPD = GetEleOrder(*CandSLM, SL_MapParameter);
					Element NameStr, NameStream, PP, Addr, BI;
					ElementViewGuard GBI(BI);
					NewStringFunction(EmptyElement, NameStr);
					GetStringElement(NameStr) = Name;
					StringToStreamFunction(NameStr, NameStream);
					ReleaseStringFunction(EmptyElement, NameStr);
					NewOrderedPairFunction(EmptyElement, PP);
					NewUIntElementFunction(EmptyElement, Addr);
					GetUIntElement(Addr) = UINT_MAX;
					GetEleOrder(PP, 0) |= NameStream;
					GetEleOrder(PP, 1) |= SLPD;
					try { SelectSolutionLanguageParameterDictionariesFunction(PP, Addr); }
					catch (...) { GetUIntElement(Addr) = UINT_MAX; }
					ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
					if (GetUIntElement(Addr) != UINT_MAX) {
						GetEleOrder(PP, 0) |= Addr;
						try { ReadBaseInformationSolutionLanguageParameterDictionariesFunction(PP, BI); }
						catch (...) { ZeroElementFunction(EmptyElement, BI); }
						ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
						if (!NullElementSetTest(BI, NullElementSet) &&
							BsReadLiveEESValueBytes(CtxSI, BI, *EES, OutBytes)) {
							ZeroElementFunction(EmptyElement, BI);
							ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
							ReleaseElementFunction(EmptyElement, Addr);
							ReleaseElementFunction(EmptyElement, PP);
							ReleaseElementFunction(EmptyElement, NameStream);
							ReleaseElementFunction(EmptyElement, CtxSI);
							return true;
						}
					}
					ZeroElementFunction(EmptyElement, BI);
					ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
					ReleaseElementFunction(EmptyElement, Addr);
					ReleaseElementFunction(EmptyElement, PP);
					ReleaseElementFunction(EmptyElement, NameStream);
				}
				catch (...) {}
			}

			// 3) 直接以 {0xFF00, 参数名流} 读取 EES 共享项兜底
			Element NameStr2, NameStream2;
			NewStringFunction(EmptyElement, NameStr2);
			GetStringElement(NameStr2) = Name;
			StringToStreamFunction(NameStr2, NameStream2);
			ReleaseStringFunction(EmptyElement, NameStr2);
			bool GotDirect = BsReadLiveEESValueBytes(CtxSI, NameStream2, *EES, OutBytes);
			ReleaseElementFunction(EmptyElement, NameStream2);
			ReleaseElementFunction(EmptyElement, CtxSI);
			if (GotDirect) return true;
		}
		return false;
	}

	static bool BsJudgePassWithContext(Element& KeyInfo, Element& NodeTree,
		Element* CandSLM, Element* EES, unsigned int& Judged)
	{
		Judged = 0;
		if (NullElementSetTest(KeyInfo, NullElementSet)) return true;
		if (!BsIsSafeElementOrder(KeyInfo, 256)) return true;
		unsigned int N = GetEleOrderSize(KeyInfo);
		if (N >= 1 && !NullElementSetTest(GetEleOrder(KeyInfo, 0), NullElementSet)) {
			std::string ProbName = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(KeyInfo, 0)));
			std::string FltKey = BootstrapBranchFilterKeyOf(ProbName);
			// 若该问题已绑定专属筛选解决方案，AllowLoad==true 本身就是专属筛选方案的裁决结果，
			// 不再用静态字节相等去二次否决专属筛选方案选出的分支。
			if (!FltKey.empty() && FltKey != "-") {
				return true;
			}
		}
		for (unsigned int midI = 1; midI < N; midI++) {
			Element& E = GetEleOrder(KeyInfo,  midI);
			if (NullElementSetTest(E, NullElementSet)) continue;
			if (!BsJudgeIsPair(E)) continue;
			std::string Name = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(E,  0)));
			std::string Want = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(E,  1)));
			if (Name.empty()) continue;

			std::string Have;
			if (!BsJudgeParameterValueWithContext(NodeTree, Name, CandSLM, EES, Have)) {
				SvcDiagF("[JUD] miss-param %s\n", Name.c_str()); fflush(stderr);
				return false;
			}
			if (BsJudgeTrimNul(Have) != Want) {
				SvcDiagF("[JUD] reject %s have=%s want=%s\n",
					Name.c_str(), BsJudgeTrimNul(Have).c_str(), Want.c_str());
				fflush(stderr);
				return false;
			}
			Judged++;
		}
		return true;
	}

	// 逐条判据过滤。Judged 返回实际判定条数（0 = 该候选没有声明判据）。
	static bool BsJudgePass(Element& KeyInfo, Element& NodeTree, unsigned int& Judged)
	{
		Judged = 0;
		if (NullElementSetTest(KeyInfo, NullElementSet)) return true;
		if (!ElementOrderSetTest(KeyInfo, ElementOrderSet)) return true;
		unsigned int N = GetEleOrderSize(KeyInfo);
		for (unsigned int midI = 1; midI < N; midI++) {
			Element& E = GetEleOrder(KeyInfo,  midI);
			if (NullElementSetTest(E, NullElementSet)) continue;
			if (!BsJudgeIsPair(E)) continue;
			std::string Name = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(E,  0)));
			std::string Want = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(E,  1)));
			if (Name.empty()) continue;

			std::string Have;
			if (!BsJudgeParameterValue(NodeTree, Name, Have)) {
				SvcDiagF("[JUD] miss-param %s\n", Name.c_str()); fflush(stderr);
				return false;
			}
			if (BsJudgeTrimNul(Have) != Want) {
				SvcDiagF("[JUD] reject %s have=%s want=%s\n",
					Name.c_str(), BsJudgeTrimNul(Have).c_str(), Want.c_str());
				fflush(stderr);
				return false;
			}
			Judged++;
		}
		return true;
	}

	// 判据判定的对外开放口（单元测试/诊断用；引擎内部走上面的静态实现）。
	bool BootstrapCandidateJudgeTestFunction(Element& KeyInfo, Element& NodeTree,
		unsigned int& Judged)
	{
		return BsJudgePass(KeyInfo, NodeTree, Judged);
	}

	bool BootstrapMatchInspireFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace BootstrapMatchInspireDomain_Struct;
		using namespace BootstrapMatchInspireResult_Struct;
		using namespace BootstrapEmptyParentDictionaries_Struct;
		using namespace SolutionMatchInformationManagerDictionaries_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionMatchFactory_Struct;
		using namespace QuestionNode_Struct;

		Element Dictionaries;
		Dictionaries |= GetEleOrder(Domain,  BMID_Dictionaries);

		Element ResultOrder;

		if (BootstrapEmptyParentDictionariesTest(Dictionaries, BootstrapEmptyParentDictionaries)) {
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  BEPD_Parameter),  BEPD_PageSize));
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  BEPD_Parameter),  BEPD_End));

			// 键域门控：读节点 MapInformation 一次——非空键域条目仅命中
			// 与之相等（键域为序则任一元素命中）的节点；空键域无条件兜底。
			Element NodeMI;
			// 节点参数树深拷贝：判据比对用（节点视图随 Put/替换失效，不能持视图）。
			Element NodeTree;
			{
				Element ParaPairMI, NodeMIHolder;
				NewOrderedPairFunction(EmptyElement, ParaPairMI);
				GetEleOrder(ParaPairMI,  0) |= GetEleOrder(Domain,  BMID_NodeAddress);
				GetEleOrder(ParaPairMI,  1) |= GetEleOrder(Domain,  BMID_QuestionFlowMap);
				try { ReadQuestionFlowMapFunction(ParaPairMI, NodeMIHolder); }
				catch (...) { ZeroElementFunction(EmptyElement, NodeMIHolder); }
				if (!NullElementSetTest(NodeMIHolder, NullElementSet)) {
					CopyElementFunction(GetEleOrder(NodeMIHolder,  MapInformation), NodeMI);
					try {
						if (!BsDeepCopyGuarded(GetEleOrder(NodeMIHolder,  DomainTree), NodeTree)) {
							ZeroElementFunction(EmptyElement, NodeTree);
						}
					}
					catch (...) { ZeroElementFunction(EmptyElement, NodeTree); }
				}
				ZeroElementFunction(EmptyElement, NodeMIHolder);
				ReleaseElementFunction(EmptyElement, ParaPairMI);
			}
			Element BoolMI, PairMI;
			NewBoolElementFunction(EmptyElement, BoolMI);
			NewOrderedPairFunction(EmptyElement, PairMI);
			// 诊断探针：前 24 次候选页扫描打印"这次匹配的是哪个挂起节点"。
			// 有它才能区分"节点没进挂起链"与"键域/判据没命中"。
			{
				static unsigned int BsProbeN = 0;
				if (BsProbeN < 24) {
					BsProbeN++;
					char MB2[48]; unsigned int ML2 = 0;
					if (NodeMI.KeySpace != nullptr && NodeMI.Size > 0) {
						ML2 = NodeMI.Size < 40u ? NodeMI.Size : 40u;
						for (unsigned int q = 0; q < ML2; q++) {
							char c = NodeMI.KeySpace[q];
							MB2[q] = (c >= 32 && c < 127) ? c : '.';
						}
					}
					MB2[ML2] = 0;
					fprintf(stderr, "[JUD] catch mi=%s end=%u%c", MB2, End, 10);
					fflush(stderr);
				}
			}

			for (unsigned int midI = 0; midI < End; midI++) {
				if (!BEPDEntryValidTest(Dictionaries, midI)) {
					continue;
				}
				if (!GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Dictionaries,  BEPD_Order),  midI / (PageSize * BEPD_OrderSize)), (midI % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize), BEPD_AllowLoad))) {
					continue;
				}

				Element& KeyInfo = GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Dictionaries,  BEPD_Order),  midI / (PageSize * BEPD_OrderSize)), (midI % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize), BEPD_KeyInformation);
				bool Scoped = false;
				if (!NullElementSetTest(KeyInfo, NullElementSet)) {
					if (NullElementSetTest(NodeMI, NullElementSet)) {
						continue;
					}
					bool Hit = false;
					if (BsIsSafeElementOrder(KeyInfo, 256)) {
						for (unsigned int midK = 0; midK < GetEleOrderSize(KeyInfo) && !Hit; midK++) {
							GetEleOrder(PairMI,  0) |= NodeMI;
							GetEleOrder(PairMI,  1) |= GetEleOrder(KeyInfo,  midK);
							ElementEqualFunction(PairMI, BoolMI);
							Hit = GetBoolElement(BoolMI);
						}
					}
					else {
						GetEleOrder(PairMI,  0) |= NodeMI;
						GetEleOrder(PairMI,  1) |= KeyInfo;
						ElementEqualFunction(PairMI, BoolMI);
						Hit = GetBoolElement(BoolMI);
					}
					if (!Hit) {
						continue;
					}
					Scoped = true;
				}

				// 适配判据：父问题键命中只是"成为候选"，
				// 是否适配本节点由专属筛选方案（已置 AllowLoad）或 {参数名, 期望值} 判据裁定。
				if (Scoped) {
					unsigned int Judged = 0;
					Element& CandSolInfo = GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Dictionaries,  BEPD_Order),  midI / (PageSize * BEPD_OrderSize)),
						(midI % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize), BEPD_SolutionInformation);
					if (!BsJudgePassWithContext(KeyInfo, NodeTree, &CandSolInfo,
						BsFetchInspireEESActive(), Judged)) {
						continue;
					}
					if (Judged != 0) {
						SvcDiagF("[JUD] pass e=%u judged=%u%c", midI, Judged, 10);
						fflush(stderr);
					}
				}

				Element Result;
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				GetUIntElement(UIntElement) = BMIR_OrderSize;
				UIntNewElementOrderFunction(UIntElement, Result);

				CopyElementFunction(GetEleOrder(Domain,  BMID_DictionariesSuperIndex),
					GetEleOrder(Result,  BMIR_DictionariesSuperIndex));
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Dictionaries,  BEPD_Order),  midI / (PageSize * BEPD_OrderSize)), (midI % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize), BEPD_SuperIndex),
					GetEleOrder(Result,  BMIR_SolutionSuperIndex));
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Dictionaries,  BEPD_Order),  midI / (PageSize * BEPD_OrderSize)), (midI % (PageSize * BEPD_OrderSize)) * BEPD_OrderSize), BEPD_SolutionInformation),
					GetEleOrder(Result,  BMIR_MatchPackage));
				NewBoolElementFunction(EmptyElement, GetEleOrder(Result,  BMIR_KeyScoped));
				GetBoolElement(GetEleOrder(Result,  BMIR_KeyScoped)) = Scoped;

				BootstrapResultOrderPushBack(Result, ResultOrder);
			}
			ReleaseElementFunction(EmptyElement, NodeMI);
			ReleaseElementFunction(EmptyElement, NodeTree);
			ReleaseElementFunction(EmptyElement, BoolMI);
			ReleaseElementFunction(EmptyElement, PairMI);
		}
		else if (SolutionMatchInformationManagerDictionariesTest(Dictionaries, SolutionMatchInformationManagerDictionaries)) {
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element Node;
			GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  BMID_NodeAddress);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  BMID_QuestionFlowMap);
			bool NodeOk = BMIReadNodeGuarded(ParaPair, Node);
			SvcDiagF("[BMI] node-read ok=%d\n", (int)NodeOk); fflush(stderr);

			unsigned int PageSize = 0, End = 0;
			bool SkipSmimdByBranchFilter = false;
			if (NodeOk && !NullElementSetTest(Node, NullElementSet)) {
				std::string NodeKeyStr = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(Node, MapInformation)));
				if (!NodeKeyStr.empty() && BootstrapBranchFilterHasProblem(NodeKeyStr)) {
					// 该问题已由专属筛选方案/BEPD 候选页托管，跳过 SMIMD 同名无门控副本，防止未经筛选的多分支混入 MatchOrder。
					SkipSmimdByBranchFilter = true;
				}
			}
			if (NodeOk && !SkipSmimdByBranchFilter &&
				BMIPageInfoGuarded(Dictionaries, PageSize, End) && PageSize != 0) {
			for (unsigned int midI = 0; midI < End; midI++) {
				if (!BMIEntryValidGuarded(Dictionaries, midI)) {
					continue;
				}
				SvcDiagF("[BMI] e=%u\n", midI); fflush(stderr);

				Element SMIM;
				if (!BMIFetchSMIMGuarded(Dictionaries, midI, PageSize, SMIM)) {
					SvcDiagF("[BMI] fetch-av e=%u\n", midI); fflush(stderr);
					continue;
				}

				if (!BMITestSMIMGuarded(SMIM)) {
					ZeroElementFunction(EmptyElement, SMIM);
					continue;
				}

				Element FirstSMMAO;
				SvcDiagF("[BMI] pfl-pre e=%u\n", midI); fflush(stderr);
				bool Constructed = BMIPFLGuarded(
					GetEleOrder(Node,  MapInformation),
					GetEleOrder(SMIM,  SMIM_FirstLevelInformation),
					GetUIntElement(GetEleOrder(Domain,  BMID_NodeAddress)),
					FirstSMMAO);
				SvcDiagF("[BMI] pfl-post e=%u c=%d\n", midI, (int)Constructed); fflush(stderr);
				if (!Constructed) {
					ZeroElementFunction(EmptyElement, FirstSMMAO);
				}

				if (Constructed) {
					Element SMF;
					NewSolutionMatchFactoryFunction(EmptyElement, SMF);

					SetSolutionMatchFactoryQuestionFlowMapFunction(GetEleOrder(Domain,  BMID_QuestionFlowMap), SMF);
					SetSolutionMatchFactoryMatchInformationFunction(SMIM, SMF);
					SetSolutionMatchFactoryFirstLevelFunction(FirstSMMAO, SMF);

					bool MatchState = false;
					SvcDiagF("[BMI] smfc-pre e=%u\n", midI); fflush(stderr);
					if (BMICallGuarded(ConstructSolutionMatchFactoryResultFunction, EmptyElement, SMF)) {
						SvcDiagF("[BMI] smfc-ok e=%u\n", midI); fflush(stderr);
						Element BoolElement;
						NewBoolElementFunction(EmptyElement, BoolElement);
						if (BMICallGuarded(SolutionMatchFactoryMainFunction, SMF, BoolElement)) {
							MatchState = GetBoolElement(BoolElement);
						}
						SvcDiagF("[BMI] smfm-post e=%u m=%d\n", midI, (int)MatchState); fflush(stderr);
					}
					else {
						SvcDiagF("[BMI] smfc-av e=%u\n", midI); fflush(stderr);
					}

					if (MatchState) {
						Element Result;
						Element UIntElement2;
						NewUIntElementFunction(EmptyElement, UIntElement2);
						GetUIntElement(UIntElement2) = BMIR_OrderSize;
						UIntNewElementOrderFunction(UIntElement2, Result);

						CopyElementFunction(GetEleOrder(Domain,  BMID_DictionariesSuperIndex),
							GetEleOrder(Result,  BMIR_DictionariesSuperIndex));
						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Dictionaries,  SMIMD_Order),  midI / PageSize),  (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex),
							GetEleOrder(Result,  BMIR_SolutionSuperIndex));
						// 保留 SMRP 参数与语境匹配结果包（供 ContextInherit 与 BootstrapSFLoadParameters 消费）；
						// 下游物化 SLM 时会优先从 BSDM 内嵌 SMIM_SolutionManager 提取，兼容沙盒与挂载语境双路径。
						Element& SmfRes = GetEleOrder(SMF,  SMF_Result);
						if (!NullElementSetTest(SmfRes, NullElementSet) &&
							SolutionMatchResultPackageTest(SmfRes, SolutionMatchResultPackage)) {
							GetEleOrder(Result,  BMIR_MatchPackage) &= SmfRes;
						}
						else {
							BsSlmDeepCopy(
								GetEleOrder(GetEleOrder(SMF,  SMF_MatchInformation),  SMIM_SolutionManager),
								GetEleOrder(Result,  BMIR_MatchPackage));
							if (!NullElementSetTest(SmfRes, NullElementSet)) {
								BMICallGuarded(ReleaseSolutionMatchResultPackageFunction,
									EmptyElement, SmfRes);
							}
						}
						// SMIMD 复杂匹配本身就是按父任务图匹配的，天然带键域。
						NewBoolElementFunction(EmptyElement, GetEleOrder(Result,  BMIR_KeyScoped));
						GetBoolElement(GetEleOrder(Result,  BMIR_KeyScoped)) = true;

						BootstrapResultOrderPushBack(Result, ResultOrder);
					}
					else if (!NullElementSetTest(GetEleOrder(SMF,  SMF_Result), NullElementSet)) {
						BMICallGuarded(ReleaseSolutionMatchResultPackageFunction, EmptyElement, GetEleOrder(SMF,  SMF_Result));
					}

					ZeroElementFunction(EmptyElement, GetEleOrder(SMF,  SMF_QuestionFlowMap));
					ZeroElementFunction(EmptyElement, GetEleOrder(SMF,  SMF_MatchInformation));
					ZeroElementFunction(EmptyElement, GetEleOrder(SMF,  SMF_FirstLevel));
					ReleaseElementFunction(EmptyElement, SMF);
				}

				BMICallGuarded(ReleaseSolutionMapMatchAddressOrderFunction, EmptyElement, FirstSMMAO);

				ZeroElementFunction(EmptyElement, SMIM);
			}
			}

			ZeroElementFunction(EmptyElement, Node);
		}

		ZeroElementFunction(EmptyElement, Dictionaries);

		if (NullElementSetTest(ResultOrder, NullElementSet)) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, ResultOrder);
		}

		Range &= ResultOrder;

		return true;
	}

	Map BootstrapMatchInspire(&ElementOrderSet, &ElementOrderSet, BootstrapMatchInspireFunction);

	bool BootstrapSDMLoginoutDictionariesTest(Element& Ele, Set& S)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  BSDMLD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele,  BSDMLD_Parameter)) == 3) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDMLD_Parameter),  BSDMLD_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDMLD_Parameter),  BSDMLD_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele,  BSDMLD_Parameter),  BSDMLD_End), UIntSet)) {
							return true;
						}
					}
				}
			}
		}
		return false;
	}

	Set BootstrapSDMLoginoutDictionaries(EmptyElement, BootstrapSDMLoginoutDictionariesTest);

	bool NewBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  BSDMLD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_End)) = 0;

		return true;
	}

	Map NewBootstrapSDMLoginoutDictionaries(&NullElementSet, &NullElementSet, NewBootstrapSDMLoginoutDictionariesFunction);

	bool LoginBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_End));

		if (End % PageSize == 0 &&
			GetEleOrderSize(GetEleOrder(Range,  BSDMLD_Order)) == End / PageSize) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_ExpandSize));
			
			unsigned int midI;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;

			GetUIntElement(UIntElement) = (End / PageSize) + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  BSDMLD_Order)); midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  BSDMLD_Order),  midI);
			}

			GetUIntElement(UIntElement) = BSDMLD_OrderSize * PageSize;
			for (midI; midI < (End / PageSize) + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BSDMLD_Order));
			GetEleOrder(Range,  BSDMLD_Order) &= NewOrder;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDMLD_Order),  End / PageSize),  (End % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex)
			&= GetEleOrder(Domain,  0);
		GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDMLD_Order),  End / PageSize),  (End % PageSize) * BSDMLD_OrderSize + BSDMLD_Dictionaries)
			&= GetEleOrder(Domain,  1);
		GetEleOrder(GetEleOrder(GetEleOrder(Range,  BSDMLD_Order),  End / PageSize),  (End % PageSize) * BSDMLD_OrderSize + BSDMLD_DictionariesMap)
			&= GetEleOrder(Domain,  2);

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Order),  BSDMLD_End))++;

		return true;
	}

	Map LoginBootstrapSDMLoginoutDictionaries(&ElementOrderSet, &BootstrapSDMLoginoutDictionaries, LoginBootstrapSDMLoginoutDictionariesFunction);

	bool ZeroBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		unsigned int midI;

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  BSDMLD_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Order),  midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BSDMLD_Order));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_End)) = 0;

		return true;
	}

	Map ZeroBootstrapSDMLoginoutDictionaries(&NullElementSet, &BootstrapSDMLoginoutDictionaries, ZeroBootstrapSDMLoginoutDictionariesFunction);

	bool ReleaseBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  BSDMLD_Parameter),  BSDMLD_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  BSDMLD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapSDMLoginoutDictionaries(&NullElementSet, &BootstrapSDMLoginoutDictionaries, ReleaseBootstrapSDMLoginoutDictionariesFunction);

	bool BootstrapSDMLoginoutDictionariesLoginFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Parameter),  BSDMLD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Parameter),  BSDMLD_End));

		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		for (midI = 0; midI < End; midI++) {

			LoginBootstrapSolutionDictionariesManagerFunction(
				GetEleOrder(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Order),  midI / PageSize),  (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex),
					Range
				);

			SortBootstrapSolutionDictionariesManagerFunction(EmptyElement, Range);

			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain,  BSDMLD_Order),  midI / PageSize),  (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex);
			GetEleOrder(ParaPair,  1) |= Range;

			SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Address);

			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) &= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain,  BSDMLD_Order),  midI / PageSize),  (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_Dictionaries);

			SetBootstrapSolutionDictionariesManagerDictionariesFunction(ParaPair, Range);

			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) &= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain,  BSDMLD_Order),  midI / PageSize),  (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_DictionariesMap);

			SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(ParaPair, Range);
		}

		ZeroBootstrapSDMLoginoutDictionariesFunction(EmptyElement, Domain);

		return true;
	}

	Map BootstrapSDMLoginoutDictionariesLogin(&BootstrapSDMLoginoutDictionaries, &BootstrapSolutionDictionariesManager, BootstrapSDMLoginoutDictionariesLoginFunction);

	bool BootstrapSDMLoginoutDictionariesLogoutFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Parameter),  BSDMLD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Parameter),  BSDMLD_End));

		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element Dictionaries;
		Element DictionariesMap;

		for (midI = 0; midI < End; midI++) {

			LogoutBootstrapSolutionDictionariesManagerFunction(
				GetEleOrder(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Order),  midI / PageSize),  (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex),
				Range
			);

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Order),  midI / PageSize),  (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex));
		}

		return true;
	}

	Map BootstrapSDMLoginoutDictionariesLogout(&BootstrapSDMLoginoutDictionaries, &BootstrapSolutionDictionariesManager, BootstrapSDMLoginoutDictionariesLogoutFunction);

	bool BootstrapBranchControlNormalTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;

		GetUIntElement(Range) = BBC_Normal;

		return true;
	}

	Map BootstrapBranchControlNormalTest(&NullElementSet, &UIntSet, BootstrapBranchControlNormalTestFunction);

	bool BootstrapBranchControlLoginTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDMLD_Parameter),  BSDMLD_End)) == 0) {
			return true;
		}

		GetUIntElement(Range) = BBC_Login;

		return true;
	}

	Map BootstrapBranchControlLoginTest(&BootstrapSDMLoginoutDictionaries, &UIntSet, BootstrapBranchControlLoginTestFunction);

	bool BootstrapBranchControlLogoutTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;
		using namespace BootstrapSDMLoginoutDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(Range) != BBC_Normal) {
			return true;
		}

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  0),  BSDMLD_Parameter),  BSDMLD_End)) != 0) {
			GetUIntElement(Range) = BBC_Logout;
		}

		return true;
	}

	Map BootstrapBranchControlLogoutTest(&OrderedPairSet, &UIntSet, BootstrapBranchControlLogoutTestFunction);

	bool BootstrapBranchControlDefragmentTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace BootstrapBranchControl_Code;
		
		if (GetUIntElement(Range) != BBC_Normal) {
			return true;
		}

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDM_Parameter),  BSDM_EmptyNumber)) == 0) {
			return true;
		}

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDM_Parameter),  BSDM_End)) /
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  BSDM_Parameter),  BSDM_EmptyNumber)) < 4) {
			GetUIntElement(Range) = BBC_Defragment;
		}

		return true;
	}

	Map BootstrapBranchControlDefragmentTest(&BootstrapSolutionDictionariesManager, &UIntSet, BootstrapBranchControlDefragmentTestFunction);

	bool BootstrapBranchControlReleaseTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;

		if (GetBoolElement(Domain)) {
			GetUIntElement(Range) = BBC_Release;
		}

		return true;
	}

	Map BootstrapBranchControlReleaseTest(&BoolSet, &UIntSet, BootstrapBranchControlReleaseTestFunction);

	Element BootstrapInspireMapInformation;

	bool InitializeBootstrapInspireMapInformationFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 20;
		ResizeElementFunction(UIntElement, BootstrapInspireMapInformation);

		memcpy_s(BootstrapInspireMapInformation.KeySpace, 20,
			(char*)"BootstrapInspireMap", 20);

		return true;
	}

	Map InitializeBootstrapInspireMapInformation(&NullElementSet, &NullElementSet, InitializeBootstrapInspireMapInformationFunction);

	bool ReleaseBootstrapInspireMapInformationFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, BootstrapInspireMapInformation);

		return true;
	}

	Map ReleaseBootstrapInspireMapInformation(&NullElementSet, &NullElementSet, ReleaseBootstrapInspireMapInformationFunction);

	// Catch-and-match over all pending inspire nodes and all registered BSDM pages.
	// Domain = <QuestionFlowMap|KRSPDZ, BSDM>. Range = order of <NodeAddress,
	// MatchOrder> entries, one per node that produced at least one match.
	// Domain[0] 兼容两种形态：直接问答流图元素；或专用引擎元素
	// （脚本侧只能经 EES 检索信息拿到引擎——内部取其 KRSPDZ_QuestionMap 槽）。
	// `BootstrapMatchInspireFunction` 的 SEH 外壳。
	//
	// 单独成一个函数是硬要求：MSVC 不允许 `__try/__except` 与需要析构的
	// C++ 对象出现在同一函数作用域（C2712），而调用方那个循环里有
	// Element 与 std::string。
	//
	// 捕获到就置空 SubOrder —— 调用方照常 `NullElementSetTest` 跳过这一页，
	// 而不是让这次 AV 掀掉整个捕获扫描。
	__declspec(noinline) static void BsMatchInspireGuarded(
		Element& MatchDomain, Element& SubOrder)
	{
		__try {
			BootstrapMatchInspireFunction(MatchDomain, SubOrder);
		}
		__except ((fprintf(stderr, "[BCIX] guarded code=0x%08X%c",
			(unsigned int)GetExceptionCode(), 10), fflush(stderr)),
			EXCEPTION_EXECUTE_HANDLER) {
			ZeroElementFunction(EmptyElement, SubOrder);
		}
	}

	// 取 SubOrder 第 I 项的视图指针；越界或坏描述符返回 nullptr。
	__declspec(noinline) static Element* BsSubOrderItemView(
		Element& SubOrder, unsigned int I)
	{
		Element* Out = nullptr;
		__try {
			if (I < GetEleOrderSize(SubOrder)) {
				Out = &GetEleOrder(SubOrder,  I);
			}
		}
		__except ((fprintf(stderr, "[BFLX] item=%u code=0x%08X%c",
			I, (unsigned int)GetExceptionCode(), 10), fflush(stderr)),
			EXCEPTION_EXECUTE_HANDLER) {
			Out = nullptr;
		}
		return Out;
	}

	__declspec(noinline) static unsigned int BsSubOrderCountGuarded(
		Element& SubOrder)
	{
		unsigned int N = 0;
		__try {
			N = GetEleOrderSize(SubOrder);
		}
		__except ((fprintf(stderr, "[BFLX] count code=0x%08X%c",
			(unsigned int)GetExceptionCode(), 10), fflush(stderr)),
			EXCEPTION_EXECUTE_HANDLER) {
			N = 0;
		}
		return N;
	}

	// 逐项把 SubOrder 摊平推进 MatchOrder；单次 AV 只丢该项。
	__declspec(noinline) static void BsFlattenSubOrderGuarded(
		Element& SubOrder, Element& MatchOrder)
	{
		unsigned int N = BsSubOrderCountGuarded(SubOrder);
		for (unsigned int midJ = 0; midJ < N; midJ++) {
			Element* Item = BsSubOrderItemView(SubOrder, midJ);
			if (Item != nullptr) {
				BootstrapResultOrderPushBack(*Item, MatchOrder);
			}
		}
	}

	bool BootstrapCatchInspireFunction(Element& Domain, Element& Range)
	{
		fprintf(stderr, "[CT] enter dom=%u%c", (unsigned int)GetEleOrderSize(Domain), 10); fflush(stderr);
		std::lock_guard<std::recursive_mutex> ChainLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace BootstrapMatchInspireDomain_Struct;
		using namespace BootstrapCatchResult_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;

		if (GetEleOrderSize(Domain) < 2 ||
			NullElementSetTest(GetEleOrder(Domain,  0), NullElementSet) ||
			NullElementSetTest(GetEleOrder(Domain,  1), NullElementSet)) {
			return true;
			}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		Element NextAddress;
		NewUIntElementFunction(EmptyElement, NextAddress);

		Element MatchDomain;
		GetUIntElement(UIntElement) = BMID_OrderSize;
		UIntNewElementOrderFunction(UIntElement, MatchDomain);

		// Domain[0] 兼容引擎元素（脚本侧经 EES 只能拿到引擎）——统一解析出问答流图。
		Element* QFMap;
		if (KRSPollingDrivenZeroTest(GetEleOrder(Domain,  0), KRSPollingDrivenZero)) {
			QFMap = &GetEleOrder(GetEleOrder(Domain,  0),  KRSPDZ_QuestionMap);
			BsRememberInspireEES(GetEleOrder(GetEleOrder(Domain,  0),  KRSPDZ_EES));
			BsBranchFilterEnsureAutoLoaded(GetEleOrder(Domain,  0), GetEleOrder(Domain,  1));
		}
		else {
			QFMap = &GetEleOrder(Domain,  0);
		}
		GetEleOrder(MatchDomain,  BMID_QuestionFlowMap) |= *QFMap;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  BSDM_Parameter),  BSDM_End));

		Element CatchOrder;

		// 两条链都要扫：`0x103`(Pending|Inspire) 的占位在 Pending 链上，
		// 而 `0x104`(Untractable|Inspire) 的占位在 **Untractable** 链上。
		// 只扫 Pending 链会让后者永远无人认领 —— 实测子图节点
		// `[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)` 建好了、
		// 状态也对，捕获器却每轮 `[CATCH] skip` 跳过它，第二跳永不成立。
		// Pending 链扫完没拿到项才继续扫 Untractable 链。
		//
		// **三条链都要扫**：`0x105`(Wait|Inspire) 的占位会落到
		// **Tractable** 链（`OrderAddQuestionFlowMap` 的 `default:` 分支）。
		// 实测 `MathUIntAdd` 停在 `0x105`（`[BL] trhead a=0 st=0x105`），
		// 只扫 Pending/Untractable 两条链时完全看不见它。
		for (unsigned int ChainSelCatch = 0; ChainSelCatch < 2; ChainSelCatch++) {
		if (ChainSelCatch == 0) FirstPendingQuestionFlowMapFunction(*QFMap, NodeAddress);
		else FirstUntractableQuestionFlowMapFunction(*QFMap, NodeAddress);
		while (GetUIntElement(NodeAddress) != UINT_MAX) {
			bool TargetNode = false;
			fprintf(stderr, "[CT] ch=%u pending=%u%c", ChainSelCatch,
				GetUIntElement(NodeAddress), 10); fflush(stderr);
			GetEleOrder(ParaPair,  0) |= NodeAddress;
			GetEleOrder(ParaPair,  1) |= *QFMap;
			NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

			// Only posted placeholders (QN_Inspire|0x100) are
			// catchable. Plain-Pending nodes are deployed solution
			// entries awaiting pending-phase expand - catching them
			// rebuilds the same task key endlessly.
			{
				Element PendN;
				bool IsInspire = false;
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= *QFMap;
				try { ReadQuestionFlowMapFunction(ParaPair, PendN); }
				catch (...) { ZeroElementFunction(EmptyElement, PendN); }
				if (!NullElementSetTest(PendN, NullElementSet)) {
					try {
						// ★ 判据按「带 Inspire 位」而不是等号比 0x103。
						//
						// 占位在晋升/派单/结算各相里会换基础态：
						// `0x103`(Pending|Inspire)、`0x104`(Untractable|Inspire)、
						// `0x105`(Wait|Inspire) 都是"等人来替换"的合法形态。
						// 等号比较会漏掉后两者，表现为"子图节点建好了、
						// 状态也对、却永远没人认领"。
						//
						// 实测：`[BKC] nodes key=ParadigmArithStep: 1(ante=0,st=0x104)`
						// —— 子图节点是 0x104，而这里等号只认 0x103，
						// 于是捕获器 `[CATCH] skip a=1 raw=0x2` 一次次跳过它，
						// 第二跳永远不成立。
						//
						// 只有**已结算**（Processed/Success/Zero）的不该再捕获。
						unsigned int RSt = GetUIntElement(GetEleOrder(PendN,  MapActiveState));
						unsigned int Base = RSt & 0x7;
						bool Settled = (Base == QuestionNode_StateCode::QN_Processed) ||
							(Base == QuestionNode_StateCode::QN_Success) ||
							(Base == QuestionNode_StateCode::QN_Zero);
						IsInspire = (RSt & QuestionNode_StateCode::QN_Inspire) != 0 && !Settled;
						// 图内启发占位（如串行链中的多个 Untractable 问题节点）必须等其图内前驱全部完结
						// 且无 0x200u（等待 SolutionReplace 重连子图 P 边界）后才允许被捕获启发，
						// 防止串行中上一部分问题还在启发/执行时，下一部分的 Untractable 问题已被提前捕获展开。
						if (IsInspire &&
							ElementOrderSetTest(GetEleOrder(PendN,  AntecedentQuestionOrder), ElementOrderSet)) {
							Element& AnteOrd = GetEleOrder(PendN,  AntecedentQuestionOrder);
							for (unsigned int AI = 0; AI + 1 < GetEleOrderSize(AnteOrd); AI += 2) {
								Element& AE = GetEleOrder(AnteOrd,  AI);
								if (NullElementSetTest(AE, NullElementSet)) continue;
								Element ANode;
								Element APair;
								NewOrderedPairFunction(EmptyElement, APair);
								GetEleOrder(APair,  0) |= AE;
								GetEleOrder(APair,  1) |= *QFMap;
								try { ReadQuestionFlowMapFunction(APair, ANode); }
								catch (...) { ANode.KeySpace = nullptr; ANode.Size = 0; }
								ZeroElementFunction(EmptyElement, GetEleOrder(APair,  0));
								ZeroElementFunction(EmptyElement, GetEleOrder(APair,  1));
								ReleaseElementFunction(EmptyElement, APair);
								if (ANode.KeySpace == nullptr || NullElementSetTest(ANode, NullElementSet)) {
									ZeroElementFunction(EmptyElement, ANode);
									continue;
								}
								unsigned int RawASt = QuestionNode_StateCode::QN_Zero;
								try { RawASt = GetUIntElement(GetEleOrder(ANode,  MapActiveState)); }
								catch (...) { RawASt = QuestionNode_StateCode::QN_Zero; }
								ZeroElementFunction(EmptyElement, ANode);
								unsigned int ABase = RawASt & 0x7;
								if ((RawASt & 0x200u) != 0 ||
									(ABase != QuestionNode_StateCode::QN_Processed &&
									 ABase != QuestionNode_StateCode::QN_Success &&
									 ABase != QuestionNode_StateCode::QN_Zero)) {
									IsInspire = false;
									break;
								}
							}
						}
					}
					catch (...) { IsInspire = false; }
				}
				ZeroElementFunction(EmptyElement, PendN);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				if (!IsInspire) {
					GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
					continue;
				}
			}

			// Optional Domain[2]: capture only pending nodes whose
			// MapInformation equals the requested key. This prevents
			// probe solutions from matching/consuming infrastructure
			// nodes such as the ServiceLoop self-repost.
			if (GetEleOrderSize(Domain) > 2 &&
				!NullElementSetTest(GetEleOrder(Domain,  2), NullElementSet)) {
				Element PendingNode;
				try {
					ReadQuestionFlowMapFunction(ParaPair, PendingNode);
				}
				catch (Element&) {
					ZeroElementFunction(EmptyElement, PendingNode);
				}
				bool UseNode = false;
				Element BoolTarget;
				NewBoolElementFunction(EmptyElement, BoolTarget);
				if (!NullElementSetTest(PendingNode, NullElementSet)) {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(PendingNode,  MapInformation);
					GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  2);
					ElementEqualFunction(ParaPair, BoolTarget);
					UseNode = GetBoolElement(BoolTarget);
				}
				ZeroElementFunction(EmptyElement, PendingNode);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				ReleaseElementFunction(EmptyElement, BoolTarget);
				if (!UseNode) {
					GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
					continue;
				}
				TargetNode = true;
				SvcDiagF( "[CT] target=%u\n", GetUIntElement(NodeAddress)); fflush(stderr);
			}
			// 两阶段专属筛选门控：若当前待解问题登记了专属筛选解决方案且尚未完成筛选，
			// 则在此投递专属筛选启发任务并暂缓当前问题节点，待筛选方案放行目标分支后再进入匹配构建。
			if (KRSPollingDrivenZeroTest(GetEleOrder(Domain,  0), KRSPollingDrivenZero)) {
				Element GateNode;
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= *QFMap;
				try { ReadQuestionFlowMapFunction(ParaPair, GateNode); }
				catch (...) { ZeroElementFunction(EmptyElement, GateNode); }
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				bool GateReady = true;
				if (!NullElementSetTest(GateNode, NullElementSet)) {
					GateReady = BootstrapBranchFilterGateNode(
						GetEleOrder(Domain,  0),
						GetUIntElement(NodeAddress),
						GetEleOrder(GateNode,  MapInformation));
				}
				ZeroElementFunction(EmptyElement, GateNode);
				// 门控内部若刚向 Pending 链尾投递了专属筛选问题，刷新 NextAddress 以便同轮立即捕获构建该筛选方案。
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= *QFMap;
				try { NextQuestionFlowMapAddressFunction(ParaPair, NextAddress); }
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				if (!GateReady) {
					GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
					continue;
				}
			}
			GetEleOrder(MatchDomain,  BMID_NodeAddress) |= NodeAddress;

			Element MatchOrder;

			for (unsigned int midI = 0; midI < End; midI++) {
				Element Dictionaries;
				Dictionaries |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain,  1),  BSDM_Order),  midI / PageSize),  (midI % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);

				if (NullElementSetTest(Dictionaries, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Dictionaries);
					continue;
				}

				if (!BootstrapEmptyParentDictionariesTest(Dictionaries, BootstrapEmptyParentDictionaries) &&
					!SolutionMatchInformationManagerDictionariesTest(Dictionaries, SolutionMatchInformationManagerDictionaries)) {
					ZeroElementFunction(EmptyElement, Dictionaries);
					continue;
				}

				GetEleOrder(MatchDomain,  BMID_Dictionaries) |= Dictionaries;
				GetEleOrder(MatchDomain,  BMID_DictionariesSuperIndex) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain,  1),  BSDM_Order),  midI / PageSize),  (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);

				Element SubOrder;
				SvcDiagF("[BCI] pre-match mi=%u%c", midI, 10); fflush(stderr);
				// ★ 单页 match 必须自带 SEH 边界。
				//
				// `BootstrapMatchInspireFunction` 内部是大量裸
				// `GetEleOrder` 链，遇到野描述符就抛 `0xC0000005`。
				// `catch (Element&)` 抓不到它——它是 SEH 不是 C++ 异常。
				// 而 `ThreadExecBody` 层的 SEH 一兜住，**整个
				// `BootstrapCatchInspireFunction` 就此终止**，
				// 于是排在后面的链/节点一次都轮不到：
				//
				//   [CT] ch=0 pending=15
				//   [JUD] catch mi=ParadigmArithStep. end=1
				//   [AMD] av=0xC0000005 ... fn=BootstrapCatchInspireFunction
				//   [PDMR] a=1 ok=1 mi=BootstrapCatchInspire
				//
				// 实测把两条链顺序对调，崩溃仍落在第一次迭代内，
				// 说明问题不在"哪条链有毒"，而在"循环体没有边界"。
				// ★ match 会就地改写 `MatchDomain` 里的视图，且崩溃时可能把
				// 半构造状态留在描述符里。收尾清零**必须**基于 match 之前的
				// 快照，否则 `ZeroElementFunction` 会沿已被释放/改写的
				// KeySpace 走一次野解引用。
				//
				// 实测崩溃点：`[BCIX] guarded` 之后紧跟
				// `[GV] av=addr=0000000000000018`——`0x18` 正是空描述符加
				// `Element::KeySpace` 偏移，与"清零时子项已空/已野"吻合。
				Element SnapDict;
				Element SnapSuper;
				SnapDict |= GetEleOrder(MatchDomain,  BMID_Dictionaries);
				SnapSuper |= GetEleOrder(MatchDomain,  BMID_DictionariesSuperIndex);

				// ★ 计数用指纹：`[CT] enter` 只打印一次，但实测 `[JUD] catch`
				// （match 内部）却打印两次——说明同一次捕获器调用里 match 被跑了
				// 不止一遍，而外层 `for (midI < End)` 的 End 明明是 1。
				// 这两者的矛盾必须用计数器钉死，否则会误以为是两轮捕获。
				{
					static unsigned int s_MatchCall = 0;
					s_MatchCall++;
					if (s_MatchCall <= 12) {
						fprintf(stderr, "[CTM] call=%u mi=%u end=%u dsz=%u%c",
							s_MatchCall, midI, End,
							(unsigned)GetEleOrderSize(Domain), 10);
						fflush(stderr);
					}
				}
				BsMatchInspireGuarded(MatchDomain, SubOrder);
				SvcDiagF("[BCI] post-match%c", 10); fflush(stderr);

				ZeroElementFunction(EmptyElement, SnapDict);
				ZeroElementFunction(EmptyElement, SnapSuper);
				ZeroElementFunction(EmptyElement, GetEleOrder(MatchDomain,  BMID_Dictionaries));
				ZeroElementFunction(EmptyElement, GetEleOrder(MatchDomain,  BMID_DictionariesSuperIndex));
				ZeroElementFunction(EmptyElement, Dictionaries);

				if (NullElementSetTest(SubOrder, NullElementSet)) {
					continue;
				}

				BsFlattenSubOrderGuarded(SubOrder, MatchOrder);
				ReleaseElementFunction(EmptyElement, SubOrder);
			}

			if (!NullElementSetTest(MatchOrder, NullElementSet)) {
				Element CatchResult;
				GetUIntElement(UIntElement) = BCR_OrderSize;
				UIntNewElementOrderFunction(UIntElement, CatchResult);

				CopyElementFunction(NodeAddress, GetEleOrder(CatchResult,  BCR_NodeAddress));
				GetEleOrder(CatchResult,  BCR_MatchOrder) &= MatchOrder;

				// MapInformation 深拷贝随项携带——后续轮次不再回读节点
				// （节点可能被引擎回收/替换搬移，回读视图会悬空）。
				Element MIEle;
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= *QFMap;
				try {
					ReadQuestionFlowMapFunction(ParaPair, MIEle);
				}
				catch (Element&) {
					ZeroElementFunction(EmptyElement, MIEle);
				}
				if (!NullElementSetTest(MIEle, NullElementSet)) {
					CopyElementFunction(GetEleOrder(MIEle,  MapInformation),
						GetEleOrder(CatchResult,  BCR_MapInformation));
				}
				ZeroElementFunction(EmptyElement, MIEle);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

				BootstrapResultOrderPushBack(CatchResult, CatchOrder);
			}

			ZeroElementFunction(EmptyElement, GetEleOrder(MatchDomain,  BMID_NodeAddress));

			if (TargetNode) {
				break;
			}
			GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
		}
		// ★ 不能"前一链拿到项就停"。
		//
		// 三条链各自承载不同状态的占位，而一次替换需要的是**这一批**
		// 待处理项：`0x103` 在 Pending、`0x104` 在 Untractable、
		// `0x105` 在 Tractable。实测 `MathUIntAdd` 停在 `0x105`
		// （`[BL] chains tr=0 … pend=0`），若 Pending 链先拿到别的占位
		// 就提前跳出，它永远轮不到，第二跳永不成立。
		// 两条链**都扫完**，但不扩到第三条（Tractable）。
		//
		// 曾经的早退（Pending 链拿到项即 break）会让第二跳永远缺席：
		// 实测 `[CT] ch=` 全程只有 1 行、`ch=1` 从未出现——捕获器在
		// Pending 链遇到父占位 `a=15` 就跳出，而第二跳的
		// `MathUIntAdd` 占位是 `0x104`，在 **Untractable 链**上，
		// 于是每轮只认领第一跳、只建一层，链永远推进不到 UIntAdd。
		//
		// 为什么仍然不扫 Tractable：那条链上是**已派单/在飞**的业务节点，
		// 把它们送进 match 会让 Replace 频繁命中坏槽 —— 实测
		// `[RPLX] seh-stage=2` 从 0 涨到 4721、摘除又撞 AV 1074 次。
		// 两条链扫完是安全的：这里的判据只放行带 Inspire 位的节点。
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(MatchDomain,  BMID_QuestionFlowMap));
		ReleaseElementFunction(EmptyElement, MatchDomain);

		if (NullElementSetTest(CatchOrder, NullElementSet)) {
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, CatchOrder);
		}


		// Range 可能持有 EES 取回的上轮元素——并发的上一轮 BuildKeyed /
		// 分派解法仍持其视图，此处只脱离不释放，由收尾流程统一释放。
		ZeroElementFunction(EmptyElement, Range);
		Range &= CatchOrder;

		return true;
	}

	Map BootstrapCatchInspire(&OrderedPairSet, &ElementOrderSet, BootstrapCatchInspireFunction);

	// ==== 自举构建专用解法字典（Inspire BSDM）提交/装载 ====
	// 协议见 SolutionBootstrap.h 对应声明注释：KRS 基础信息实例上
	// {BootstrapInspireSolution(0x28100) → 字典对象SI} 质性挂接，对象
	// CannedData 槽（提交方 offset+2）存 SMIMD 序列化流；装载为 BSDM 一页
	// （页键=字典对象SI，操作表=SMIMD 6 槽适配表）。

	static const char* FilterSegFolderDynamic(unsigned int Seg);

	bool BootstrapReadInspireDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapReadInspireDictionaries_Struct;
		using namespace BootstrapIntentionalitySuperIndex;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		// 空槽防御：无语境/无基础信息实例即视为未挂接。
		if (NullElementSetTest(GetEleOrder(Domain,  BRID_ContextSuperIndex), NullElementSet) ||
			NullElementSetTest(GetEleOrder(Domain,  BRID_BaseInformationSI), NullElementSet)) {
			SvcDiagF("[BRID] bail L21%c", 10); fflush(stderr);
			return true;
		}

		// 读基础信息实例（视图，用毕 Zero）。
		Element BaseInfoObject;
		GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  BRID_ContextSuperIndex);
		GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  BRID_BaseInformationSI);
		GetEleOrder(ParaOrder,  2) |= GetEleOrder(Domain,  BRID_EES);
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, BaseInfoObject);
		}
		catch (Element&) {
			SvcDiagF("[BRID] bail L33%c", 10); fflush(stderr);
			return true;
		}
		if (NullElementSetTest(BaseInfoObject, NullElementSet)) {
			SvcDiagF("[BRID] bail L36%c", 10); fflush(stderr);
			return true;
		}

		// 先从 BaseInfoObject 的 0x8100 跨库引用符号表中解析 <65595 (Bootstrap_KRS), 288/289> 的本库代理符号
		unsigned int ContextUVal = 0;
		if (SuperIndexToUIntFunction(GetEleOrder(Domain, BRID_ContextSuperIndex), UIntElement)) {
			ContextUVal = GetUIntElement(UIntElement);
		}
		unsigned int InspireQualU = ISIOffset + BootstrapInspireSolution;
		unsigned int BfQualU = ISIOffset + BootstrapInspireBranchFilter;
		{
			Element HookQSI, HookIdx;
			NewUIntElementFunction(EmptyElement, HookIdx);
			GetUIntElement(HookIdx) = UINT_MAX;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::CoreKRSCrossSymbolHook;
			UIntToSuperIndexFunction(UIntElement, HookQSI);
			GetEleOrder(ParaPair, 0) |= HookQSI;
			GetEleOrder(ParaPair, 1) |= BaseInfoObject;
			try { SelectIntentionalityObjectFunction(ParaPair, HookIdx); }
			catch (...) { GetUIntElement(HookIdx) = UINT_MAX; }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetUIntElement(HookIdx) != UINT_MAX) {
				Element SymTabSI, SymTabObj;
				GetEleOrder(ParaPair, 0) |= HookIdx;
				GetEleOrder(ParaPair, 1) |= BaseInfoObject;
				ReadIntentionalityObjectFunction(ParaPair, SymTabSI);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
				GetEleOrder(ParaOrder, 1) |= SymTabSI;
				try { ReadElementEnvironmentSearcherFunction(ParaOrder, SymTabObj); }
				catch (...) { ZeroElementFunction(EmptyElement, SymTabObj); }
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				if (SymTabObj.KeySpace != nullptr &&
					ElementOrderSetTest(SymTabObj, ElementOrderSet) &&
					GetEleOrderSize(SymTabObj) >= 1 &&
					ElementOrderSetTest(GetEleOrder(SymTabObj, 0), ElementOrderSet)) {
					Element& SymPairs = GetEleOrder(SymTabObj, 0);
					for (unsigned int SI = 0; SI < GetEleOrderSize(SymPairs); ++SI) {
						Element& SPr = GetEleOrder(SymPairs, SI);
						if (GetEleOrderSize(SPr) < 2) continue;
						Element& SM = GetEleOrder(SPr, 1);
						if (SM.KeySpace != nullptr && SM.Size >= 10) {
							unsigned int L1 = *(const unsigned int*)SM.KeySpace;
							if (L1 >= 1 && L1 <= 4 && 8u + L1 <= SM.Size) {
								unsigned int L2 = *(const unsigned int*)(SM.KeySpace + 4u + L1);
								if (L2 >= 1 && L2 <= 4 && 8u + L1 + L2 == SM.Size) {
									Element B1, B2;
									GetUIntElement(UIntElement) = L1; ResizeElementFunction(UIntElement, B1);
									memcpy(B1.KeySpace, SM.KeySpace + 4u, L1);
									GetUIntElement(UIntElement) = L2; ResizeElementFunction(UIntElement, B2);
									memcpy(B2.KeySpace, SM.KeySpace + 8u + L1, L2);
									unsigned int KU = 0, OU = 0;
									if (SuperIndexToUIntFunction(B1, UIntElement)) KU = GetUIntElement(UIntElement);
									if (SuperIndexToUIntFunction(B2, UIntElement)) OU = GetUIntElement(UIntElement);
									ReleaseElementFunction(EmptyElement, B2);
									ReleaseElementFunction(EmptyElement, B1);
									if (KU == 65595u &&
										SuperIndexToUIntFunction(GetEleOrder(SPr, 0), UIntElement)) {
										if (OU == BootstrapInspireSolution) InspireQualU = GetUIntElement(UIntElement);
										else if (OU == BootstrapInspireBranchFilter) BfQualU = GetUIntElement(UIntElement);
									}
								}
							}
						}
					}
				}
				ZeroElementFunction(EmptyElement, SymTabObj);
				ZeroElementFunction(EmptyElement, SymTabSI);
			}
			ReleaseElementFunction(EmptyElement, HookQSI);
			ReleaseElementFunction(EmptyElement, HookIdx);
		}

		// 0) 检查"自举构建分支候选与专属筛选方案"质性（289 或跨库代理符号，可选扩展）：
		// 命中时读取对应意向性对象 CannedData 中的分支筛选 TSV 声明并自动建页登记进 BSDM。
		{
			Element BfQualitySI, BfSlotIdx;
			NewUIntElementFunction(EmptyElement, BfSlotIdx);
			GetUIntElement(BfSlotIdx) = UINT_MAX;
			GetUIntElement(UIntElement) = BfQualU;
			UIntToSuperIndexFunction(UIntElement, BfQualitySI);
			GetEleOrder(ParaPair,  0) |= BfQualitySI;
			GetEleOrder(ParaPair,  1) |= BaseInfoObject;
			try { SelectIntentionalityObjectFunction(ParaPair, BfSlotIdx); }
			catch (...) { GetUIntElement(BfSlotIdx) = UINT_MAX; }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
			if (GetUIntElement(BfSlotIdx) != UINT_MAX) {
				Element BfObjSI, BfObj;
				GetEleOrder(ParaPair,  0) |= BfSlotIdx;
				GetEleOrder(ParaPair,  1) |= BaseInfoObject;
				ReadIntentionalityObjectFunction(ParaPair, BfObjSI);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				GetEleOrder(ParaOrder,  1) |= BfObjSI;
				try { ReadElementEnvironmentSearcherFunction(ParaOrder, BfObj); }
				catch (...) { ZeroElementFunction(EmptyElement, BfObj); }
				if (!NullElementSetTest(BfObj, NullElementSet)) {
					Element BfCannedSI, BfCIdx, BfStream;
					NewUIntElementFunction(EmptyElement, BfCIdx);
					GetUIntElement(BfCIdx) = UINT_MAX;
					SuperIndexToUIntFunction(BfObjSI, UIntElement);
					GetUIntElement(UIntElement) = (GetUIntElement(UIntElement) >= 0x10000u
						? (GetUIntElement(UIntElement) & 0xFFFF0000u) : 0u) +
						IntentionalitySuperIndex::CannedData;
					UIntToSuperIndexFunction(UIntElement, BfCannedSI);
					GetEleOrder(ParaPair,  0) |= BfCannedSI;
					GetEleOrder(ParaPair,  1) |= BfObj;
					try { SelectIntentionalityObjectFunction(ParaPair, BfCIdx); }
					catch (...) { GetUIntElement(BfCIdx) = UINT_MAX; }
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					if (GetUIntElement(BfCIdx) != UINT_MAX) {
						GetEleOrder(ParaPair,  0) |= BfCIdx;
						ReadIntentionalityObjectFunction(ParaPair, BfStream);
						if (!NullElementSetTest(BfStream, NullElementSet) &&
							BfStream.KeySpace != nullptr && BfStream.Size > 0) {
							unsigned int Parsed = BootstrapBranchFilterParseAndRegisterText(
								BfStream.KeySpace, BfStream.Size, false, nullptr);
							if (Parsed > 0) {
								unsigned int Pop = BootstrapBranchFilterPopulateBSDM(
									GetEleOrder(Domain,  BRID_InspireDictionaries));
								GetUIntElement(Range) += Pop;
							}
						}
						ZeroElementFunction(EmptyElement, BfStream);
					}
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					ReleaseElementFunction(EmptyElement, BfCannedSI);
					ReleaseElementFunction(EmptyElement, BfCIdx);
					ZeroElementFunction(EmptyElement, BfObj);
				}
				ZeroElementFunction(EmptyElement, BfObjSI);
			}
			ReleaseElementFunction(EmptyElement, BfQualitySI);
			ReleaseElementFunction(EmptyElement, BfSlotIdx);
		}

		// 检查"自举构建用解决方案"质性（本库直读 288，或经对象 4 槽 0x8100 跨库符号表解析 <65595, 288>）。
		Element QualitySuperIndex;
		GetUIntElement(UIntElement) = InspireQualU;
		UIntToSuperIndexFunction(UIntElement, QualitySuperIndex);

		GetEleOrder(ParaPair,  0) |= QualitySuperIndex;
		GetEleOrder(ParaPair,  1) |= BaseInfoObject;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, QualitySuperIndex);
			ZeroElementFunction(EmptyElement, BaseInfoObject);
			SvcDiagF("[BRID] bail L50%c", 10); fflush(stderr);
			return true;
		}

		// 质性质料 = 字典意向性对象超索引。
		Element DictionariesObjectSI;
		GetEleOrder(ParaPair,  0) |= UIntElement;
		GetEleOrder(ParaPair,  1) |= BaseInfoObject;
		ReadIntentionalityObjectFunction(ParaPair, DictionariesObjectSI);
		ZeroElementFunction(EmptyElement, BaseInfoObject);
		ReleaseElementFunction(EmptyElement, QualitySuperIndex);

		// 语境合并文件路径检查：伴生专属调试库（*_Debug_KRS）严禁注入全局生产 BSDM。
		{
			Element MInfo;
			if (ReadKRSMergedFileDictionariesFunction(
				GetEleOrder(Domain, BRID_ContextSuperIndex), MInfo)) {
				Element& FAddr = GetEleOrder(MInfo, 0);
				bool IsDbgStub = (FAddr.KeySpace != nullptr && FAddr.Size > 0 &&
					std::strstr(FAddr.KeySpace, "_Debug_KRS") != nullptr);
				ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 1));
				ReleaseElementFunction(EmptyElement, MInfo);
				if (IsDbgStub) {
					ZeroElementFunction(EmptyElement, DictionariesObjectSI);
					return true;
				}
			}
		}

		// 0基知识库下不同库的局部字典对象 SI 可能同号，故 BSDM 页键按唯一语境号编码。
		unsigned int PageKeyU = (ContextUVal != 0) ? (0x900000u + ContextUVal) : 0u;
		Element PageKeySI;
		if (PageKeyU != 0) {
			GetUIntElement(UIntElement) = PageKeyU;
			UIntToSuperIndexFunction(UIntElement, PageKeySI);
			BsRecordBsdmPageContext(PageKeyU, ContextUVal);
		}
		else {
			CopyElementFunction(DictionariesObjectSI, PageKeySI);
		}

		// 已登录为页 → 跳过（幂等）。
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		GetEleOrder(ParaPair,  0) |= PageKeySI;
		GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  BRID_InspireDictionaries);
		SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Address);
		if (GetUIntElement(Address) != UINT_MAX) {
			ReleaseElementFunction(EmptyElement, PageKeySI);
			ZeroElementFunction(EmptyElement, DictionariesObjectSI);
			ReleaseElementFunction(EmptyElement, Address);
			SvcDiagF("[BRID] bail L70%c", 10); fflush(stderr);
			return true;
		}

		// 读字典意向性对象 → CannedData 槽（提交方 offset+CannedData）。
		Element DictionariesObject;
		GetEleOrder(ParaOrder,  1) |= DictionariesObjectSI;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, DictionariesObject);
		}
		catch (Element&) {
			ReleaseElementFunction(EmptyElement, PageKeySI);
			ZeroElementFunction(EmptyElement, DictionariesObjectSI);
			ReleaseElementFunction(EmptyElement, Address);
			SvcDiagF("[BRID] bail L82%c", 10); fflush(stderr);
			return true;
		}
		if (NullElementSetTest(DictionariesObject, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, PageKeySI);
			ZeroElementFunction(EmptyElement, DictionariesObjectSI);
			ReleaseElementFunction(EmptyElement, Address);
			SvcDiagF("[BRID] bail L87%c", 10); fflush(stderr);
			return true;
		}

		Element CannedSuperIndex;
		SuperIndexToUIntFunction(DictionariesObjectSI, UIntElement);
		unsigned int DictObjU = GetUIntElement(UIntElement);
		GetUIntElement(UIntElement) = (DictObjU >= 0x10000u ? (DictObjU & 0xFFFF0000u) : 0u) +
			IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);

		GetEleOrder(ParaPair,  0) |= CannedSuperIndex;
		GetEleOrder(ParaPair,  1) |= DictionariesObject;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, PageKeySI);
			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
			ZeroElementFunction(EmptyElement, DictionariesObject);
			ZeroElementFunction(EmptyElement, DictionariesObjectSI);
			ReleaseElementFunction(EmptyElement, Address);
			SvcDiagF("[BRID] bail L104%c", 10); fflush(stderr);
			return true;
		}

		Element StreamInformation;
		GetEleOrder(ParaPair,  0) |= UIntElement;
		GetEleOrder(ParaPair,  1) |= DictionariesObject;
		ReadIntentionalityObjectFunction(ParaPair, StreamInformation);

		// CannedData 流 → SMIMD（自举专用单节点父任务字典）。
		Element Dictionaries;
		NewSolutionMatchInformationManagerDictionariesFunction(EmptyElement, Dictionaries);
		InformationToSolutionMatchInformationManagerDictionariesFunction(StreamInformation, Dictionaries);

		ZeroElementFunction(EmptyElement, StreamInformation);
		ZeroElementFunction(EmptyElement, DictionariesObject);
		ReleaseElementFunction(EmptyElement, CannedSuperIndex);

		// 登录为自举专用 BSDM 一页：页键 = 语境限定唯一 PageKeySI。
		LoginBootstrapSolutionDictionariesManagerFunction(PageKeySI,
			GetEleOrder(Domain,  BRID_InspireDictionaries));

		// Login 不回写地址，重新 Select 取页地址。
		GetEleOrder(ParaPair,  0) |= PageKeySI;
		GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  BRID_InspireDictionaries);
		SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Address);
		ReleaseElementFunction(EmptyElement, PageKeySI);
		if (GetUIntElement(Address) == UINT_MAX) {
			ZeroElementFunction(EmptyElement, DictionariesObjectSI);
			ReleaseElementFunction(EmptyElement, Address);
			SvcDiagF("[BRID] bail L132%c", 10); fflush(stderr);
			return false;
		}

		GetEleOrder(ParaPair,  0) |= Address;
		GetEleOrder(ParaPair,  1) &= Dictionaries;
		SetBootstrapSolutionDictionariesManagerDictionariesFunction(ParaPair,
			GetEleOrder(Domain,  BRID_InspireDictionaries));

		Element DictionariesMap;
		GetSMIMDDictionariesMapFunction(EmptyElement, DictionariesMap);
		GetEleOrder(ParaPair,  1) &= DictionariesMap;
		SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(ParaPair,
			GetEleOrder(Domain,  BRID_InspireDictionaries));

		ZeroElementFunction(EmptyElement, DictionariesObjectSI);
		ReleaseElementFunction(EmptyElement, Address);

		GetUIntElement(Range) = 1;

		SvcDiagF("[BRID] bail L151%c", 10); fflush(stderr);
		return true;
	}

	Map BootstrapReadInspireDictionaries(&ElementOrderSet, &UIntSet, BootstrapReadInspireDictionariesFunction);

	static bool BootstrapEnsureInspireContext(Element& EES, Element& InspireDictionaries);

	// BSDM 槽位形状探针：给定 EES 与语境/项超索引，读回该项并打印
	// 页表元素数、参数表地址、End/PageSize/EmptyNumber。
	// 只读不写，用于确认"是谁把字典管理本体打散成空壳"。
	void BootstrapProbeBsdmSlot(Element& EES, unsigned int CtxSI, unsigned int ItemSI,
		const char* Tag)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		Element UIntElement, CtxSIEl, ItemSIEl, ParaOrder, Slot;
		ElementViewGuard GSlot(Slot);
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = CtxSI;
		UIntToSuperIndexFunction(UIntElement, CtxSIEl);
		GetUIntElement(UIntElement) = ItemSI;
		UIntToSuperIndexFunction(UIntElement, ItemSIEl);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		GetEleOrder(ParaOrder,  0) |= CtxSIEl;
		GetEleOrder(ParaOrder,  1) |= ItemSIEl;
		GetEleOrder(ParaOrder,  2) |= EES;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, Slot);
			Element& Prm = GetEleOrder(Slot,  BSDM_Parameter);
			fprintf(stderr, "[BSDMprobe] %s sz=%u ordN=%u ordks=%p prmks=%p end=%u page=%u empty=%u%c",
				Tag, Slot.Size, (unsigned int)GetEleOrderSize(GetEleOrder(Slot,  BSDM_Order)),
				(void*)GetEleOrder(Slot,  BSDM_Order).KeySpace, (void*)Prm.KeySpace,
				(unsigned int)GetUIntElement(GetEleOrder(Prm,  BSDM_End)),
				(unsigned int)GetUIntElement(GetEleOrder(Prm,  BSDM_PageSize)),
				(unsigned int)GetUIntElement(GetEleOrder(Prm,  BSDM_EmptyNumber)), 10);
		}
		catch (...) {
			fprintf(stderr, "[BSDMprobe] %s miss%c", Tag, 10);
		}
		fflush(stderr);
		ZeroElementFunction(EmptyElement, Slot);
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, CtxSIEl);
		ReleaseElementFunction(EmptyElement, ItemSIEl);
		ReleaseElementFunction(EmptyElement, UIntElement);
	}

	// SEH wrapper: isolate per-entry access violations so one damaged
	// library dictionary cannot abort the whole load pass. The wrapper
	// function itself owns no unwinding C++ objects so __try is legal.
	static bool BootstrapReadInspireDictionariesSEH(Element& Domain, Element& Range)
	{
		__try {
			return BootstrapReadInspireDictionariesFunction(Domain, Range);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	static char* gEngBufWatch = nullptr;
	static unsigned int gEngBufW0 = 0;

	// A registered item is only accepted as the dedicated engine when it
	// has the real KRSPDZ shape: a 10-element order whose mandatory slots
	// are order elements plus a non-empty Exit slot. A stale or reused
	// buffer that merely reads as an order must not pass the probe - the
	// ensure then rebuilds and re-registers a fresh engine instead.
	bool BootstrapInspireEngineShapeTest(Element& E)
	{
		using namespace KRSPollingDrivenZero_Struct;
		if (!ElementOrderSetTest(E, ElementOrderSet) ||
			GetEleOrderSize(E) != KRSPDZ_OrderNumber) return false;
		const unsigned int Slots[8] = {
			KRSPDZ_QuestionMap, KRSPDZ_EES, KRSPDZ_PDManager, KRSPDZ_ActiveMap,
			KRSPDZ_UMapSet, KRSPDZ_RecursionOrder, KRSPDZ_SolutionManager,
			KRSPDZ_Map };
		for (unsigned int S = 0; S < 8; S++) {
			if (!ElementOrderSetTest(GetEleOrder(E,  Slots[S]), ElementOrderSet)) {
				fprintf(stderr, "[ENGSHAPE] fail slot=%u sz=%u ks=%p%c", Slots[S],
					GetEleOrder(E,  Slots[S]).Size, (void*)GetEleOrder(E,  Slots[S]).KeySpace, 10);
				fflush(stderr);
				return false;
			}
		}
		Element& X = GetEleOrder(E,  KRSPDZ_Exit);
		return X.KeySpace != nullptr && X.Size > 0;
	}

	bool BootstrapEngWatchPoll(const char* Tag)
	{
		if (gEngBufWatch == nullptr) return 1;
		if (*(unsigned int*)gEngBufWatch == gEngBufW0) return 1;
		fprintf(stderr, "[ENGCORRUPT] %s w0=%08x%c", Tag,
			*(unsigned int*)gEngBufWatch, 10);
		fflush(stderr);
		gEngBufWatch = nullptr;
		gESMWatchedBuf = nullptr;
		return 0;
	}

	void BootstrapEngWatchArm(char* P)
	{
		gEngBufWatch = P;
		gEngBufW0 = (P != nullptr) ? *(unsigned int*)P : 0;
		gESMWatchedBuf = P;
	}

	// 解除监视：ReadElementEnvironmentSearcher 给的是借用视图，Zero 之后
	// 缓冲就还回去了，指针随时可能被同一分配器复用。监视指针留着不清，
	// 后来落在同一地址的对象（BSDM 页表等）一被改写就会被记成
	// ENGCORRUPT/ENGVIEW 假警，ESMWatchAlias 还会把那些对象的构造/析构
	// 当成引擎缓冲别名。视图生命周期一结束就立刻解登记。
	void BootstrapEngWatchDisarm()
	{
		gEngBufWatch = nullptr;
		gEngBufW0 = 0;
		gESMWatchedBuf = nullptr;
	}

	bool BootstrapLoadInspireDictionariesFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace BootstrapLoadInspireDictionaries_Struct;
		using namespace BootstrapReadInspireDictionaries_Struct;
		using namespace CoreKRSDictionaries_Struct;


		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element LoadCount;
		NewUIntElementFunction(EmptyElement, LoadCount);

		// 逐登记项检查：语境槽与基础信息槽均非空才尝试装载；
		// 单项失败（异常/读空）不中断其余项。
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain,  BLID_CoreKRSDictionaries),  CoreKRSD_Parameter),  CoreKRSD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain,  BLID_CoreKRSDictionaries),  CoreKRSD_Parameter),  CoreKRSD_End));

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		// 确保字典管理语境存在并取回 Inspire BSDM 本体视图（幂等）。
		Element InspireDictionaries;
		ElementViewGuard GInspDict(InspireDictionaries);
		SvcDiagF("[PREP-L] s1a ensure-ctx\n"); fflush(stderr);
		BootstrapEnsureInspireContext(GetEleOrder(Domain,  BLID_EES),
			InspireDictionaries);
		SvcDiagF("[PREP-L] s1b ctx-done null=%d\n",
			NullElementSetTest(InspireDictionaries, NullElementSet)?1:0); fflush(stderr);

		Element ReadDomain;
		GetUIntElement(UIntElement) = BRID_OrderSize;
		UIntNewElementOrderFunction(UIntElement, ReadDomain);
		GetEleOrder(ReadDomain,  BRID_EES) |= GetEleOrder(Domain,  BLID_EES);
		// InspireDictionaries 是 EES 里 BSDM 的**借用视图**。BootstrapReadInspire
		// DictionariesFunction 会在它上面做 Login，而 Login 扩容时的做法是
		// "Release(BSDM_Order) 再换新序"——若直接写在视图上，等于原地改写 EES
		// 本体：每登录一个条目页表就被换掉一次，先前取得的视图全部悬垂。
		// 实测症状正是 ordN 在 3/0 之间交替（两个不同代际的页表），
		// 随后 Select 读到空 KeySpace → av=0xC0000005。
		// 因此：写路径一律在独立副本上做，全部日志项处理完再整体写回。
		Element BSDMWork;
		ElementViewGuard GBSDMWork(BSDMWork);
		bool OwnBSDMWork = false;
		{
			using namespace BootstrapSolutionDictionariesManager_Struct;
			unsigned int ExistingPages = 0;
			try {
				if (!NullElementSetTest(InspireDictionaries, NullElementSet) &&
					InspireDictionaries.KeySpace != nullptr &&
					InspireDictionaries.Size >= sizeof(Element) * 2) {
					Element& Prm0 = GetEleOrder(InspireDictionaries, BSDM_Parameter);
					if (Prm0.KeySpace != nullptr && GetEleOrderSize(Prm0) > BSDM_End &&
						GetEleOrder(Prm0, BSDM_End).KeySpace != nullptr &&
						GetEleOrder(Prm0, BSDM_End).Size >= sizeof(unsigned int)) {
						ExistingPages = GetUIntElement(GetEleOrder(Prm0, BSDM_End));
					}
				}
			}
			catch (...) { ExistingPages = 0; }
			// 已有页（ExistingPages > 0，含异构 DictionariesMap 函数指针表或大体积已挂接档案）时
			// 直接浅绑定原地更新，绝不对整棵异构 BSDM 树做递归 DeepCopy（避免 0xC0000005 / 栈溢出）。
			if (ExistingPages == 0 && BsDeepCopyGuarded(InspireDictionaries, BSDMWork)) {
				OwnBSDMWork = true;
			}
			else {
				ZeroElementFunction(EmptyElement, BSDMWork);
				BSDMWork |= InspireDictionaries;
			}
			ZeroElementFunction(EmptyElement, InspireDictionaries);
			InspireDictionaries |= BSDMWork;
		}
		GetEleOrder(ReadDomain,  BRID_InspireDictionaries) |= BSDMWork;

		Element& OrderPages = GetEleOrder(
			GetEleOrder(Domain,  BLID_CoreKRSDictionaries),  CoreKRSD_Order);
		unsigned int PageCount = (OrderPages.KeySpace != nullptr) ? (unsigned int)GetEleOrderSize(OrderPages) : 0u;
		for (unsigned int midI = 0; midI < End; midI++) {
			if (PageSize == 0 || (midI / PageSize) >= PageCount) break;
			Element& Page = GetEleOrder(OrderPages, midI / PageSize);
			unsigned int BaseSlot = (midI % PageSize) * CoreKRSD_OrderSize;
			if (Page.KeySpace == nullptr || BaseSlot + CoreKRSD_OrderSize > GetEleOrderSize(Page)) {
				continue;
			}

			Element& ContextSI = GetEleOrder(Page, BaseSlot + CoreKRSD_Context);
			Element& BaseInfoSI = GetEleOrder(Page, BaseSlot + CoreKRSD_BaseInformation);
			if (NullElementSetTest(ContextSI, NullElementSet) ||
				NullElementSetTest(BaseInfoSI, NullElementSet)) {
				continue;
			}

			GetEleOrder(ReadDomain,  BRID_ContextSuperIndex) |= ContextSI;
			GetEleOrder(ReadDomain,  BRID_BaseInformationSI) |= BaseInfoSI;

			SvcDiagF("[PREP-L] entry=%u ctx-null=%d base-null=%d\n", midI,
				NullElementSetTest(ContextSI, NullElementSet)?1:0,
				NullElementSetTest(BaseInfoSI, NullElementSet)?1:0); fflush(stderr);
			try {
				if (!BootstrapReadInspireDictionariesSEH(ReadDomain, LoadCount)) {
					ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_ContextSuperIndex));
					ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_BaseInformationSI));
					continue;
				}
				if (gEngBufWatch != nullptr && *(unsigned int*)gEngBufWatch != gEngBufW0) {
					fprintf(stderr, "[ENGCORRUPT] after entry=%u w0=%08x%c", midI,
						*(unsigned int*)gEngBufWatch, 10);
					fflush(stderr);
					gEngBufWatch = nullptr;
				}
			}
			catch (Element&) {
				ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_ContextSuperIndex));
				ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_BaseInformationSI));
				continue;
			}
			GetUIntElement(Range) += GetUIntElement(LoadCount);

			ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_ContextSuperIndex));
			ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_BaseInformationSI));
		}

		// 同步扫描全部知识库目录下的 branch_filters.txt 声明并建页挂载进 BSDM。
		BsRememberInspireEES(GetEleOrder(Domain,  BLID_EES));
		if (BootstrapBranchFilterScanAllKRS() > 0) {
			GetUIntElement(Range) += BootstrapBranchFilterPopulateBSDM(BSDMWork);
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_EES));
		ZeroElementFunction(EmptyElement, GetEleOrder(ReadDomain,  BRID_InspireDictionaries));
		ZeroElementFunction(EmptyElement, InspireDictionaries);
		if (OwnBSDMWork && !NullElementSetTest(BSDMWork, NullElementSet)) {
			try { ReleaseElementFunction(EmptyElement, BSDMWork); } catch (...) {}
		}
		ReleaseElementFunction(EmptyElement, ReadDomain);
		ReleaseElementFunction(EmptyElement, LoadCount);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapLoadInspireDictionaries(&ElementOrderSet, &UIntSet, BootstrapLoadInspireDictionariesFunction);

	// 确保自举构建字典管理语境存在并把 Inspire BSDM 注册到固定项（幂等）：
	//   语境已注册 → 直接 Read 取回 BSDM 本体视图；
	//   语境未注册 → 以固定 SI 登记 SuperIndexSubEES 语境，
	//                 新建 BSDM 并 Login+Put 到固定项；
	//   语境在而项未注册 → 补建 BSDM 注册。
	// InspireDictionaries 输出为环境内本体视图——就地修改即生效，
	// 调用方用完 Zero 解绑（不可 Release）。
	static bool BootstrapEnsureInspireContext(Element& EES, Element& InspireDictionaries)
	{
		using namespace EES_Base_Struct;
		using namespace BootstrapInspireContext;
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ContextSuperIndex;
		GetUIntElement(UIntElement) = ContextSI;
		UIntToSuperIndexFunction(UIntElement, ContextSuperIndex);
		Element ItemSuperIndex;
		GetUIntElement(UIntElement) = DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntElement, ItemSuperIndex);

		// 语境存在性：遍历 EES 的 SubEES 序比对语境超索引。
		unsigned int SubEESNumber =
			GetEleOrderSize(GetEleOrder(EES,  EESSubEES));
		unsigned int midI;
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(ParaPair,  0) |= ContextSuperIndex;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(
				EES,  EESSubEES),  midI),  SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				break;
			}
		}
		bool ContextRegistered = (midI != SubEESNumber);

		if (!ContextRegistered) {
			// 建 SuperIndexSubEES 子检索器并以固定语境 SI 直登 EES
			// （不走 ApplySubEESSuperIndex——检索常量必须固定）。
			Element SubEESParameter;
			NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubEESParameter);
			Element SubEESElement;
			NewSuperIndexSubEESFunction(SubEESParameter, SubEESElement);

			Element LoginOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, LoginOrder);
			GetEleOrder(LoginOrder,  SubEESSuperIndex) |= ContextSuperIndex;
			GetEleOrder(LoginOrder,  SubEESEle) &= SubEESElement;
			LoginSuperIndexSubEESMapSetFunction(EmptyElement,
				GetEleOrder(LoginOrder,  SubEESMap));
			LoginSubEESEESFunction(LoginOrder, EES);
			ReleaseElementFunction(EmptyElement, LoginOrder);
		}

		// 项存在性：Read 探测——未注册项经 SubEES OutTest 抛 OrderOut。
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
		GetEleOrder(ParaOrder,  1) |= ItemSuperIndex;
		GetEleOrder(ParaOrder,  2) |= EES;

		// 项存在性不能只看"非空"：一个被清空的 BSDM 外壳（页表 0 项、
		// 参数表 KeySpace 为空）同样"非空"，但它的每一次 Login 都会在
		// 空页表上重建失败，读侧随即 AV。必须校验真实形状，判坏就重建。
		auto BsdmShapeOk = [](Element& D) -> bool {
			using namespace BootstrapSolutionDictionariesManager_Struct;
			if (D.KeySpace == nullptr || D.Size < sizeof(Element) * 2) return false;
			Element& Prm = GetEleOrder(D,  BSDM_Parameter);
			if (Prm.KeySpace == nullptr || GetEleOrderSize(Prm) <= BSDM_EmptyNumber) return false;
			Element& EndE = GetEleOrder(Prm,  BSDM_End);
			Element& PageE = GetEleOrder(Prm,  BSDM_PageSize);
			if (EndE.KeySpace == nullptr || EndE.Size < sizeof(unsigned int) ||
				PageE.KeySpace == nullptr || PageE.Size < sizeof(unsigned int) ||
				GetUIntElement(PageE) == 0) return false;
			unsigned int EndN = GetUIntElement(EndE);
			Element& Ord = GetEleOrder(D,  BSDM_Order);
			// 新建空 BSDM（EndN==0，如 attach=0 预热后尚未登记候选页）Ord.KeySpace 天然为 nullptr，属合法空字典！
			if (EndN > 0 && Ord.KeySpace == nullptr) return false;
			return true;
		};
		bool ItemRegistered = false;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, InspireDictionaries);
			ItemRegistered =
				!NullElementSetTest(InspireDictionaries, NullElementSet) &&
				BsdmShapeOk(InspireDictionaries);
			if (!ItemRegistered && !NullElementSetTest(InspireDictionaries, NullElementSet)) {
				fprintf(stderr, "[BDM] shape-bad sz=%u ordN=%u -> rebuild%c",
					InspireDictionaries.Size,
					(unsigned int)GetEleOrderSize(GetEleOrder(InspireDictionaries,  0)), 10);
				fflush(stderr);
				// 严禁对 0xFF00 调 LogoutElementEnvironmentSearcherFunction！
				// 内核 SuperIndexSubEES 懒删槽设计会让重登录/排序后的二分索引串槽，
				// 导致紧邻的 Engine(SI=2) 被读成 1B 布尔槽（engsz=1）。直接走下方 Put 原地覆写即可。
				ZeroElementFunction(EmptyElement, InspireDictionaries);
			}
		}
		catch (Element&) {
		}

		if (!ItemRegistered) {
			// 新建 BSDM 本体注册到固定项：Login 占位（若槽已存在则忽略异常直接 Put 覆写）
			// → Sort（SIS 表排序使后续二分 Select 生效）→ Put 移交本体 → Read 回视图。
			Element DictionariesManager;
			NewBootstrapSolutionDictionariesManagerFunction(EmptyElement,
				DictionariesManager);

			GetEleOrder(ParaPair,  0) |= ContextSuperIndex;
			GetEleOrder(ParaPair,  1) |= ItemSuperIndex;
			try {
				if (LoginElementEnvironmentSearcherFunction(ParaPair, EES)) {
					SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				}
			}
			catch (...) {}

			GetEleOrder(ParaOrder,  2) &= DictionariesManager;
			PutElementEnvironmentSearcherFunction(ParaOrder, EES);

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
			GetEleOrder(ParaOrder,  2) |= EES;
			ReadElementEnvironmentSearcherFunction(ParaOrder, InspireDictionaries);
		}

		// 专用引擎（KRSPDZSI=2）与绑定特殊图的地址生成器（AddressCreaterSI=3）：
		// 引擎的 KRSPDZ_QuestionMap 即"特殊问答流图"（启发性父问题宿主图），
		// KRSPDZ_SolutionManager 即系统解决方案管理（分派产出的解登录于此，
		// 经引擎 Replace 阶段替换到特殊图）；KRSPDZ_EES 共享全局总元素检索器。
		Element KRSPDZItemSI;
		GetUIntElement(UIntElement) = KRSPDZSI;
		UIntToSuperIndexFunction(UIntElement, KRSPDZItemSI);

		Element Engine;
		bool EngineRegistered = false;
		{
			Element Probe;
			ElementViewGuard GProbe(Probe);
			GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
			GetEleOrder(ParaOrder,  1) |= KRSPDZItemSI;
			GetEleOrder(ParaOrder,  2) |= EES;
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, Probe);
				EngineRegistered = !NullElementSetTest(Probe, NullElementSet)
					&& BootstrapInspireEngineShapeTest(Probe);
				{
					unsigned int PSz = Probe.KeySpace != nullptr ? Probe.Size : 0;
					unsigned int P0 = Probe.KeySpace != nullptr && Probe.Size >= 4
						? *(unsigned int*)Probe.KeySpace : 0;
					fprintf(stderr, "[ENG-PROBE] reg=%d sz=%u w0=%08x%c",
						EngineRegistered ? 1 : 0, PSz, P0, 10);
					BootstrapEngWatchArm(Probe.KeySpace);
					fflush(stderr);
				}
			}
			catch (Element&) {
			}
			ZeroElementFunction(EmptyElement, Probe);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
		}

		if (!EngineRegistered) {
			NewKRSPollingDrivenZeroFunction(EmptyElement, Engine);

			Element ThreadMap;
			ConstructKRSPollingDrivenZeroThreadMapFunction(EmptyElement, ThreadMap);
			SetKRSPollingDrivenZeroThreadMapFunction(ThreadMap, Engine);

			Element QuestionFlowMap;
			NewQuestionFlowMapFunction(EmptyElement, QuestionFlowMap);
			SetKRSPollingDrivenZeroQuestionMapFunction(QuestionFlowMap, Engine);

			SetKRSPollingDrivenZeroUniversalMapSearcherFunction(
				UniversalMapSearcherElement, Engine);

			KRSPollingDrivenZeroConstructRecursionFlowMapFunction(EmptyElement, Engine);

			GetEleOrder(ParaOrder,  0) |= EES;
			ConstructKRSPollingDrivenZeroEESMapFunction(EmptyElement,
				GetEleOrder(ParaOrder,  1));
			SetKRSPollingDrivenZeroEESFunction(ParaOrder, Engine);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));

			// 登录引擎本体。
			GetEleOrder(ParaPair,  0) |= ContextSuperIndex;
			GetEleOrder(ParaPair,  1) |= KRSPDZItemSI;
			try {
				LoginElementEnvironmentSearcherFunction(ParaPair, EES);
				BootstrapProbeBsdmSlot(EES, ContextSI, DictionariesManagerSI, "pre-sort");
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				BootstrapProbeBsdmSlot(EES, ContextSI, DictionariesManagerSI, "post-sort");
			}
			catch (...) {
				// The item slot may already exist with damaged content
				// (failed the shape probe): the Put below overwrites it.
			}

			GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
			GetEleOrder(ParaOrder,  1) |= KRSPDZItemSI;
			Element EnginePut;
			CopyElementFunction(Engine, EnginePut);
			GetEleOrder(ParaOrder,  2) &= EnginePut;
			PutElementEnvironmentSearcherFunction(ParaOrder, EES);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));

			// Arm the free-watch on the actually stored buffer: read the
			// item back so the watch tracks the record's KeySpace exactly.
			GetEleOrder(ParaOrder,  2) |= EES;
			{
				Element EngRB;
				ElementViewGuard GEngRB(EngRB);
				ReadElementEnvironmentSearcherFunction(ParaOrder, EngRB);
				BootstrapEngWatchArm(EngRB.KeySpace);
				fprintf(stderr, "[ENGWATCH] arm buf=%p%c",
					(void*)EngRB.KeySpace, 10);
				fflush(stderr);
				ZeroElementFunction(EmptyElement, EngRB);
				BootstrapEngWatchDisarm();
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));

			// 地址生成器绑定特殊图（专属工厂 AskAddress 向特殊图展开新节点）。
			Element ACMItemSI;
			GetUIntElement(UIntElement) = AddressCreaterSI;
			UIntToSuperIndexFunction(UIntElement, ACMItemSI);

			Element AddressCreater;
			NewAddressCreaterManagerFunction(EmptyElement, AddressCreater);
			SetAddressCreaterManagerMapFunction(
				GetEleOrder(Engine,  KRSPDZ_QuestionMap), AddressCreater);

			GetEleOrder(ParaPair,  0) |= ContextSuperIndex;
			GetEleOrder(ParaPair,  1) |= ACMItemSI;
			try {
				LoginElementEnvironmentSearcherFunction(ParaPair, EES);
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
			}
			catch (...) {
				// existing slot kept: the Put below overwrites it
			}

			GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
			GetEleOrder(ParaOrder,  1) |= ACMItemSI;
			GetEleOrder(ParaOrder,  2) &= AddressCreater;
			PutElementEnvironmentSearcherFunction(ParaOrder, EES);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ReleaseElementFunction(EmptyElement, ACMItemSI);
		}
		else {
			// Engine 已存在时同样校验 0xFF00[AddressCreaterSI=3] 形状并对齐当前 Engine.QuestionMap，防止跨轮被污染后悬空。
			Element EngView, ACMProbe, ACMItemSI;
			GetUIntElement(UIntElement) = AddressCreaterSI;
			UIntToSuperIndexFunction(UIntElement, ACMItemSI);
			GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
			GetEleOrder(ParaOrder,  1) |= KRSPDZItemSI;
			GetEleOrder(ParaOrder,  2) |= EES;
			bool HaveEng = false;
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, EngView);
				HaveEng = !NullElementSetTest(EngView, NullElementSet) && BootstrapInspireEngineShapeTest(EngView);
			}
			catch (...) { HaveEng = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
			if (HaveEng) {
				Element& LiveQFM = GetEleOrder(EngView,  KRSPDZ_QuestionMap);
				bool ACMOk = false;
				GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
				GetEleOrder(ParaOrder,  1) |= ACMItemSI;
				GetEleOrder(ParaOrder,  2) |= EES;
				try {
					ReadElementEnvironmentSearcherFunction(ParaOrder, ACMProbe);
					ACMOk = (ACMProbe.KeySpace != nullptr &&
						ACMProbe.Size == sizeof(Element) &&
						GetEleOrder(ACMProbe,  AddressCreaterManager_Struct::ACM_QuestionFlowMap).KeySpace == LiveQFM.KeySpace &&
						GetEleOrder(ACMProbe,  AddressCreaterManager_Struct::ACM_QuestionFlowMap).Size == LiveQFM.Size);
				}
				catch (...) { ACMOk = false; }
				ZeroElementFunction(EmptyElement, ACMProbe);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
				if (!ACMOk && LiveQFM.KeySpace != nullptr) {
					Element RepairedACM;
					NewAddressCreaterManagerFunction(EmptyElement, RepairedACM);
					SetAddressCreaterManagerMapFunction(LiveQFM, RepairedACM);
					GetEleOrder(ParaPair,  0) |= ContextSuperIndex;
					GetEleOrder(ParaPair,  1) |= ACMItemSI;
					try {
						if (LoginElementEnvironmentSearcherFunction(ParaPair, EES)) {
							SortElementEnvironmentSearcherFunction(EmptyElement, EES);
						}
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					GetEleOrder(ParaOrder,  0) |= ContextSuperIndex;
					GetEleOrder(ParaOrder,  1) |= ACMItemSI;
					GetEleOrder(ParaOrder,  2) &= RepairedACM;
					try { PutElementEnvironmentSearcherFunction(ParaOrder, EES); }
					catch (...) {}
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
				}
			}
			ZeroElementFunction(EmptyElement, EngView);
			ReleaseElementFunction(EmptyElement, ACMItemSI);
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  2));
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, ContextSuperIndex);
		ReleaseElementFunction(EmptyElement, ItemSuperIndex);
		ReleaseElementFunction(EmptyElement, KRSPDZItemSI);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, BoolElement);

		return true;
	}

	bool BootstrapAttachInspireDictionariesFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace BootstrapAttachInspireDictionaries_Struct;
		using namespace BootstrapIntentionalitySuperIndex;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		// 提交方基址 = 字典对象 SI 的段（对象属本库）。
		unsigned int KRSOffset;
		SuperIndexToUIntFunction(GetEleOrder(Domain,  BAID_DictionariesObjectSI), UIntElement);
		KRSOffset = GetUIntElement(UIntElement) & 0xFFFF0000;

		// 1) SMIMD → CannedData 流；构造字典意向性对象并写入语境。
		Element StreamInformation;
		SolutionMatchInformationManagerDictionariesToInformationFunction(
			GetEleOrder(Domain,  BAID_Dictionaries), StreamInformation);

		Element DictionariesObject;
		NewIntentionalityObjectFunction(EmptyElement, DictionariesObject);

		Element CannedSuperIndex;
		GetUIntElement(UIntElement) = KRSOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);
		AddIntentionalityObjectFunction(CannedSuperIndex, DictionariesObject);

		GetEleOrder(ParaPair,  0) |= CannedSuperIndex;
		GetEleOrder(ParaPair,  1) |= DictionariesObject;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);
		GetEleOrder(ParaPair,  0) |= UIntElement;
		GetEleOrder(ParaPair,  1) &= StreamInformation;
		PutIntentionalityObjectFunction(ParaPair, DictionariesObject);
		ReleaseElementFunction(EmptyElement, CannedSuperIndex);

		GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  BAID_ContextSuperIndex);
		GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  BAID_DictionariesObjectSI);
		GetEleOrder(ParaOrder,  2) &= DictionariesObject;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain,  BAID_EES));

		// 2) 基础信息实例挂接质性序偶 {BootstrapInspireSolution → DictObjSI}：
		//    对象移出（Get）→ 加/换序偶 → 写回（Put）。
		Element BaseInfoObject;
		GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  BAID_BaseInformationSI);
		GetEleOrder(ParaOrder,  2) |= GetEleOrder(Domain,  BAID_EES);
		try {
			GetElementEnvironmentSearcherFunction(ParaOrder, BaseInfoObject);
		}
		catch (Element&) {
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return false;
		}

		Element QualitySuperIndex;
		GetUIntElement(UIntElement) = ISIOffset + BootstrapInspireSolution;
		UIntToSuperIndexFunction(UIntElement, QualitySuperIndex);

		GetEleOrder(ParaPair,  0) |= QualitySuperIndex;
		GetEleOrder(ParaPair,  1) |= BaseInfoObject;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			AddIntentionalityObjectFunction(QualitySuperIndex, BaseInfoObject);
			GetEleOrder(ParaPair,  1) |= BaseInfoObject;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);
		}

		Element MaterialCopy;
		CopyElementFunction(GetEleOrder(Domain,  BAID_DictionariesObjectSI), MaterialCopy);
		GetEleOrder(ParaPair,  0) |= UIntElement;
		GetEleOrder(ParaPair,  1) &= MaterialCopy;
		PutIntentionalityObjectFunction(ParaPair, BaseInfoObject);
		ReleaseElementFunction(EmptyElement, QualitySuperIndex);

		GetEleOrder(ParaOrder,  2) &= BaseInfoObject;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain,  BAID_EES));

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapAttachInspireDictionaries(&ElementOrderSet, &NullElementSet, BootstrapAttachInspireDictionariesFunction);

	// SEH wrappers for archive-decode downstream calls: a damaged archive
	// entry must not take the attach pass down with it.
	static bool CalcMIOrderSEH(Element& Domain, Element& Range)
	{
		__try {
			SolutionNodeOrderCalculateMatchInformationOrderFunction(Domain, Range);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			return false;
		}
	}

	// ===== 筛选辅助库一站式 Inspire BSDM 提交：BootstrapAttachInspireSolutions =====
	// Domain = {CoreKRSD, EntrySI, DictObjSI(SI), EES}
	static const char* FilterSegFolder(unsigned int Seg)
	{
		switch (Seg & 0xFFFF0000u) {
		case 0x10000: return "KRS_Base";
		case 0x20000: return "Bootstrap_KRS";
		case 0x70000: return "Constant_KRS";
		case 0x80000: return "Service_KRS";
		case 0x90000: return "Context_KRS";
		case 0xA0000: return "Workshop_KRS";
		case 0xB0000: return "Assist_KRS";
		case 0x250000: return "Filter_KRS";
		case 0x2A0000: return "Math_KRS";
	case 0xC0000: return "Form_KRS";
	case 0xD0000: return "MathInit_KRS";
	case 0xE0000: return "Calc_KRS";
	case 0x340000: return "Calc_Service_KRS";
		}
		return nullptr;
	}

	static std::map<unsigned int, unsigned int> s_BsdmPageCtxMap;
	static std::recursive_mutex s_BsdmPageCtxMtx;

	static void BsRecordBsdmPageContext(unsigned int PageKeyU, unsigned int ContextU)
	{
		if (PageKeyU == 0 || ContextU == 0) return;
		std::lock_guard<std::recursive_mutex> L(s_BsdmPageCtxMtx);
		s_BsdmPageCtxMap[PageKeyU] = ContextU;
	}

	static unsigned int BsLookupBsdmPageContext(unsigned int PageKeyU)
	{
		if (PageKeyU == 0) return 0;
		std::lock_guard<std::recursive_mutex> L(s_BsdmPageCtxMtx);
		auto It = s_BsdmPageCtxMap.find(PageKeyU);
		return (It != s_BsdmPageCtxMap.end()) ? It->second : 0u;
	}

	// 按知识库唯一登记项超索引 ID（anchorUid / EntryU）直接定位文件夹名（0基寻址下不依赖段基址）。
	static std::string BsResolveEntryDirName(Element& CoreKRSD, unsigned int EntryU)
	{
		if (EntryU == 65536u) return "KRS_Base";
		if (!NullElementSetTest(CoreKRSD, NullElementSet) && EntryU != 0) {
			Element U, ESI, Pair, RecView;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = EntryU;
			UIntToSuperIndexFunction(U, ESI);
			NewOrderedPairFunction(EmptyElement, Pair);
			GetEleOrder(Pair, 0) |= ESI;
			GetEleOrder(Pair, 1) |= CoreKRSD;
			try { ReadCoreKRSDictionariesStartupInfoFunction(Pair, RecView); }
			catch (...) { ZeroElementFunction(EmptyElement, RecView); }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			std::string RawFolder;
			if (!NullElementSetTest(RecView, NullElementSet) &&
				RecView.KeySpace != nullptr && RecView.Size > 8 &&
				memcmp(RecView.KeySpace, "KRIR", 4) == 0) {
				unsigned int Fields = *(const unsigned short*)(RecView.KeySpace + 6);
				unsigned int Off = 8;
				for (unsigned int F = 0; F < Fields && Off + 5 <= RecView.Size; ++F) {
					unsigned char Tag = (unsigned char)RecView.KeySpace[Off];
					unsigned int Len = *(const unsigned int*)(RecView.KeySpace + Off + 1);
					Off += 5;
					if (Off + Len > RecView.Size) break;
					if (Tag == 0x02 && Len > 0) {
						RawFolder.assign(RecView.KeySpace + Off, Len);
						break;
					}
					Off += Len;
				}
			}
			ZeroElementFunction(EmptyElement, RecView);
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, ESI);
			ReleaseElementFunction(EmptyElement, U);
			while (!RawFolder.empty() && (RawFolder.back() == '\0' || RawFolder.back() == '\\' || RawFolder.back() == '/')) {
				RawFolder.pop_back();
			}
			if (!RawFolder.empty()) {
				size_t Sl = RawFolder.find_last_of("\\/");
				return (Sl != std::string::npos) ? RawFolder.substr(Sl + 1) : RawFolder;
			}
		}
		// Fallback: query kb_catalog.json by anchorUid
		static std::map<unsigned int, std::string> s_UidDirCache;
		static std::recursive_mutex s_UidDirMtx;
		{
			std::lock_guard<std::recursive_mutex> L(s_UidDirMtx);
			auto It = s_UidDirCache.find(EntryU);
			if (It != s_UidDirCache.end()) return It->second;
			const char* CatPaths[2] = {
				"..\\..\\KRS\\Data\\KB_Registry\\kb_catalog.json",
				"KRS\\Data\\KB_Registry\\kb_catalog.json"
			};
			for (unsigned int R = 0; R < 2; ++R) {
				FILE* Fp = nullptr;
				if (fopen_s(&Fp, CatPaths[R], "rb") == 0 && Fp != nullptr) {
					fseek(Fp, 0, SEEK_END);
					long Sz = ftell(Fp);
					fseek(Fp, 0, SEEK_SET);
					if (Sz > 0) {
						std::string Buf((size_t)Sz, '\0');
						fread(&Buf[0], 1, (size_t)Sz, Fp);
						fclose(Fp);
						size_t Pos = 0;
						while ((Pos = Buf.find("\"kbId\"", Pos)) != std::string::npos) {
							size_t Q1 = Buf.find('"', Pos + 6);
							size_t Q2 = (Q1 != std::string::npos) ? Buf.find('"', Q1 + 1) : std::string::npos;
							size_t UPos = (Q2 != std::string::npos) ? Buf.find("\"anchorUid\"", Q2) : std::string::npos;
							if (Q1 == std::string::npos || Q2 == std::string::npos || UPos == std::string::npos) break;
							std::string Kid = Buf.substr(Q1 + 1, Q2 - Q1 - 1);
							size_t Col = Buf.find(':', UPos + 11);
							if (Col != std::string::npos) {
								unsigned int Uid = (unsigned int)strtoul(Buf.c_str() + Col + 1, nullptr, 10);
								if (Uid != 0 && !Kid.empty()) s_UidDirCache[Uid] = Kid;
							}
							Pos = Q2 + 1;
						}
					}
					else {
						fclose(Fp);
					}
					break;
				}
			}
			auto It2 = s_UidDirCache.find(EntryU);
			if (It2 != s_UidDirCache.end()) return It2->second;
		}
		switch (EntryU) {
		case 65595u: return "Bootstrap_KRS";
		case 65618u: return "Constant_KRS";
		case 65623u: return "Service_KRS";
		case 65628u: return "Context_KRS";
		case 65633u: return "Workshop_KRS";
		case 65638u: return "Assist_KRS";
		case 66050u: return "Filter_KRS";
		case 66055u: return "Math_KRS";
		}
		return std::string();
	}
	static std::map<unsigned int, std::string> s_FilterSegDynCache;
	static std::recursive_mutex s_FilterSegDynMtx;

	void BootstrapInvalidateSegFolderCache(unsigned int Base)
	{
		std::lock_guard<std::recursive_mutex> L(s_FilterSegDynMtx);
		if (Base == 0) {
			s_FilterSegDynCache.clear();
		}
		else {
			s_FilterSegDynCache.erase(Base & 0xFFFF0000u);
		}
	}

	static const char* FilterSegFolderDynamic(unsigned int Seg)
	{
		unsigned int Base = Seg & 0xFFFF0000u;
		const char* Known = FilterSegFolder(Base);
		if (Known != nullptr) return Known;
		std::lock_guard<std::recursive_mutex> L(s_FilterSegDynMtx);
		auto It = s_FilterSegDynCache.find(Base);
		if (It != s_FilterSegDynCache.end() && !It->second.empty()) {
			return It->second.c_str();
		}
		Element U, BaseSI;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Base;
		UIntToSuperIndexFunction(U, BaseSI);
		ReleaseElementFunction(EmptyElement, U);
		std::string RecHdr = "E";
		if (BaseSI.KeySpace != nullptr && BaseSI.Size > 0) {
			RecHdr.append(BaseSI.KeySpace, BaseSI.Size);
		}
		ReleaseElementFunction(EmptyElement, BaseSI);

		const char* Roots[2] = { "..\\..\\KRS\\", "KRS\\" };
		const unsigned int Probes[4] = { Base, Base + 3u, Base + 40u, Base + 41u };
		for (unsigned int R = 0; R < 2; R++) {
			std::string Pat = std::string(Roots[R]) + "*";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pat.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) continue;
			do {
				if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
				std::string DirName(FD.cFileName);
				if (DirName == "." || DirName == ".." || DirName == "Data" ||
					DirName == "Service_Exchange" || DirName == "Service_Exchange_Test") continue;
				std::string DirPath = std::string(Roots[R]) + DirName + "\\";
				for (unsigned int P = 0; P < 4; P++) {
					std::string CandFile = DirPath + std::to_string(Probes[P]) + ".txt";
					FILE* Fp = nullptr;
					if (fopen_s(&Fp, CandFile.c_str(), "rb") == 0 && Fp != nullptr) {
						fclose(Fp);
						FindClose(H);
						s_FilterSegDynCache[Base] = DirName;
						return s_FilterSegDynCache[Base].c_str();
					}
				}
				if (RecHdr.size() > 1) {
					std::string MergedFile = DirPath + "merged.txt";
					FILE* MF = nullptr;
					if (fopen_s(&MF, MergedFile.c_str(), "rb") == 0 && MF != nullptr) {
						char HeadBuf[512];
						size_t Rd = fread(HeadBuf, 1, sizeof(HeadBuf), MF);
						fclose(MF);
						if (Rd >= RecHdr.size()) {
							for (size_t Off = 0; Off + RecHdr.size() <= Rd && Off < 64; Off++) {
								if (memcmp(HeadBuf + Off, RecHdr.data(), RecHdr.size()) == 0) {
									FindClose(H);
									s_FilterSegDynCache[Base] = DirName;
									return s_FilterSegDynCache[Base].c_str();
								}
							}
						}
					}
				}
			} while (FindNextFileA(H, &FD));
			FindClose(H);
		}
		return nullptr;
	}

	static void AttachTrace(const char* Fmt, ...)
	{
		FILE* F = nullptr;
		fopen_s(&F, "svc_attach_trace.log", "a");
		if (F == nullptr) return;
		va_list Args;
		va_start(Args, Fmt);
		vfprintf(F, Fmt, Args);
		va_end(Args);
		fclose(F);
	}

	bool BootstrapAttachInspireSolutionsFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SolutionMatchInformationManagerDictionaries_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionLevelMatchInformationOrder_Struct;
		using namespace QuestionNode_Struct;
		AttachTrace("[FAT] s1 enter\n"); fflush(stderr);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		using namespace KRSPollingDrivenZero_Struct;
		Element& Engine = GetEleOrder(Domain,  0);
		if (NullElementSetTest(Engine, NullElementSet)) {
			AttachTrace("[FAT] s1b Engine null, abort\n"); fflush(stderr);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}
		Element& EES = GetEleOrder(Engine,  KRSPDZ_EES);
		if (NullElementSetTest(EES, NullElementSet)) {
			AttachTrace("[FAT] s1c EES null, abort\n"); fflush(stderr);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}
		AttachTrace("[FAT] s2 engine ok\n"); fflush(stderr);
		Element Ctx0, CoreKRSD, EntrySI, DictObjSI;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, Ctx0);
		Element _8b;
		New8BitElementFunction(EmptyElement, _8b);
		Get8BitElement(_8b) = SubEES_8Bit_Code::Quote_CoreKRSDictionaries;
		{
			Element P3;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, P3);
			GetEleOrder(P3,  0) |= Ctx0;
			GetEleOrder(P3,  1) |= _8b;
			GetEleOrder(P3,  2) |= EES;
			ZeroElementFunction(EmptyElement, CoreKRSD);
			try {
				ReadElementEnvironmentSearcherFunction(P3, CoreKRSD);
			}
			catch (...) { ZeroElementFunction(EmptyElement, CoreKRSD); }
			ReleaseElementFunction(EmptyElement, P3);
		}
		ReleaseElementFunction(EmptyElement, _8b);
		ReleaseElementFunction(EmptyElement, Ctx0);
		if (NullElementSetTest(CoreKRSD, NullElementSet)) {
			AttachTrace("[FAT] s3 CoreKRSD null\n"); fflush(stderr);
		} else {
			AttachTrace("[FAT] s3 CoreKRSD ok\n"); fflush(stderr);
		}
		// 参数化：Domain[1] = 登记项 SI（UInt），Domain[2] = 库段基址（UInt，0基库恒为 0）。
		// 缺省回落 Filter_KRS（66050 / 0）。
		unsigned int EntryU = 66050;
		unsigned int OffU = 0;
		if (GetEleOrderSize(Domain) > 1 &&
			GetEleOrder(Domain,  1).KeySpace != nullptr) {
			EntryU = GetUIntElement(GetEleOrder(Domain,  1));
		}
		if (GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain,  2).KeySpace != nullptr) {
			OffU = GetUIntElement(GetEleOrder(Domain,  2));
		}
		AttachTrace("[FAT] s3d dom=%u e1=%d e2=%d entry=%u off=0x%X\n",
			GetEleOrderSize(Domain),
			GetEleOrderSize(Domain) > 1 && GetEleOrder(Domain,  1).KeySpace != nullptr ? 1 : 0,
			GetEleOrderSize(Domain) > 2 && GetEleOrder(Domain,  2).KeySpace != nullptr ? 1 : 0,
			EntryU, OffU);
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySI);
		// 0基寻址下 BSDM 页键统一使用知识库唯一登记项超索引 EntryU（避免各库局部偏移同号冲突）。
		unsigned int BsdmPageKeyU = (EntryU != 0) ? EntryU : ((OffU & 0xFFFF0000u) + 0x8100u);
		GetUIntElement(UIntElement) = BsdmPageKeyU;
		UIntToSuperIndexFunction(UIntElement, DictObjSI);

		unsigned int LibOffset = (EntryU == 65536u) ? 0x10000u : (OffU & 0xFFFF0000u);
		const bool DirectArchiveAttach = (EntryU == 66055u || OffU == 0x2A0000u);
		std::string DirName = BsResolveEntryDirName(CoreKRSD, EntryU);
		if (DirName.empty() && LibOffset != 0) {
			const char* KnownSeg = FilterSegFolderDynamic(LibOffset);
			if (KnownSeg != nullptr) DirName = KnownSeg;
		}
		const char* SegFolder = DirName.empty() ? nullptr : DirName.c_str();
		if (SegFolder == nullptr || std::strstr(SegFolder, "_Debug_KRS") != nullptr) {
			ZeroElementFunction(EmptyElement, CoreKRSD);
			ReleaseElementFunction(EmptyElement, DictObjSI);
			ReleaseElementFunction(EmptyElement, EntrySI);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}
		std::string Folder = std::string("..\\..\\KRS\\") + DirName + "\\";
		if (GetFileAttributesA(Folder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			std::string AltFolder = std::string("KRS\\") + DirName + "\\";
			if (GetFileAttributesA(AltFolder.c_str()) != INVALID_FILE_ATTRIBUTES) {
				Folder = AltFolder;
			}
		}

		// 登记项 -> 语境/基础信息。
		Element CtxSI, BaseInfoSI;
		ZeroElementFunction(EmptyElement, CtxSI);
		ZeroElementFunction(EmptyElement, BaseInfoSI);
		GetEleOrder(ParaPair,  0) |= EntrySI;
		GetEleOrder(ParaPair,  1) |= CoreKRSD;
		AttachTrace("[FAT] s3e dict end=%u psz=%u ordsz=%u\n",
			GetUIntElement(GetEleOrder(GetEleOrder(CoreKRSD,  CoreKRSDictionaries_Struct::CoreKRSD_Parameter),  CoreKRSDictionaries_Struct::CoreKRSD_End)),
			GetUIntElement(GetEleOrder(GetEleOrder(CoreKRSD,  CoreKRSDictionaries_Struct::CoreKRSD_Parameter),  CoreKRSDictionaries_Struct::CoreKRSD_PageSize)),
			GetEleOrderSize(GetEleOrder(CoreKRSD,  CoreKRSDictionaries_Struct::CoreKRSD_Order))); fflush(stderr);
		try { ReadCoreKRSDictionariesContextFunction(ParaPair, CtxSI); }
		catch (...) { AttachTrace("[FAT] s3e ctx-exc\n"); }
		AttachTrace("[FAT] s3f ctx done null=%d\n",
			NullElementSetTest(CtxSI, NullElementSet) ? 1 : 0); fflush(stderr);
		try { ReadCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI); }
		catch (...) { AttachTrace("[FAT] s3g base-exc\n"); }
		AttachTrace("[FAT] s3h base done null=%d\n",
			NullElementSetTest(BaseInfoSI, NullElementSet) ? 1 : 0); fflush(stderr);
		AttachTrace("[FAT] s4 ctx=%d base=%d\n",
			NullElementSetTest(CtxSI, NullElementSet)?0:1,
			NullElementSetTest(BaseInfoSI, NullElementSet)?0:1); fflush(stderr);
		const bool HaveBSDM = GetEleOrderSize(Domain) > 3 &&
			!NullElementSetTest(GetEleOrder(Domain,  3), NullElementSet);
		if (!DirectArchiveAttach && !HaveBSDM &&
			(NullElementSetTest(CtxSI, NullElementSet) ||
			NullElementSetTest(BaseInfoSI, NullElementSet))) {
			AttachTrace("[FAT] s4d early-return\n"); fflush(stderr);
			ZeroElementFunction(EmptyElement, BaseInfoSI);
			ZeroElementFunction(EmptyElement, CtxSI);
			ZeroElementFunction(EmptyElement, CoreKRSD);
			ReleaseElementFunction(EmptyElement, DictObjSI);
			ReleaseElementFunction(EmptyElement, EntrySI);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		AttachTrace("[FAT] s4e after-if\n"); fflush(stderr);
		// SMIMD 组装：档案槽 offset+40..47 逐一探测。
		AttachTrace("[FAT] s4b pre-smimd folder=%s\n", Folder.c_str()); fflush(stderr);
		Element SMIMD;
		NewSolutionMatchInformationManagerDictionariesFunction(EmptyElement, SMIMD);
		AttachTrace("[FAT] s4c smimd ok\n"); fflush(stderr);
		std::vector<Element> KeepSLM;
		std::vector<unsigned int> KeepArch;
		unsigned int Attached = 0;

		// Math_KRS 档案根为动态分配（非固定 +41..+44）；其余库保留旧槽位。
		// 预检档案根：候选对象必须含 SA_SolutionInformationManager 槽，
		// 避免把伴生对象误送进档案反序列化。
		// merged.txt 兜底：单文件库记录 = E{对象SI}+E{u32对数}+逐序偶
		// E{质性SI}E{质料}，记录体与 <si>.txt 逐字节同构——merged-only
		// 库（Calc/MathInit/Math）的档案根同样须可探测。
		std::vector<char> MergedBuf;
		std::map<std::string, std::pair<size_t, size_t> > MergedRec;
		bool MergedParsed = false;
		auto ParseMergedIndex = [&]() {
			if (MergedParsed) return;
			MergedParsed = true;
			std::string MP = Folder + "merged.txt";
			FILE* MF = nullptr;
			fopen_s(&MF, MP.c_str(), "rb");
			if (MF == nullptr) return;
			fseek(MF, 0, SEEK_END);
			long MSz = ftell(MF);
			fseek(MF, 0, SEEK_SET);
			if (MSz > 0) {
				MergedBuf.resize((size_t)MSz);
				fread(MergedBuf.data(), 1, (size_t)MSz, MF);
			}
			fclose(MF);
			const char* B = MergedBuf.data();
			const size_t N = MergedBuf.size();
			size_t P = 0;
			while (P + 8 <= N) {
				unsigned int SiSize = 0;
				memcpy(&SiSize, B + P, 4);
				if (SiSize == 0 || P + 4 + SiSize + 4 > N) break;
				std::string SiKey(B + P + 4, SiSize);
				P += 4 + SiSize;
				const size_t BodyStart = P;
				unsigned int CntSize = 0;
				memcpy(&CntSize, B + P, 4);
				if (CntSize != 4 || P + 8 > N) break;
				unsigned int PairN = 0;
				memcpy(&PairN, B + P + 4, 4);
				P += 4 + CntSize;
				bool Bad = false;
				for (unsigned int I = 0; I < PairN; I++) {
					unsigned int S1 = 0, S2 = 0;
					if (P + 4 > N) { Bad = true; break; }
					memcpy(&S1, B + P, 4);
					if (P + 4 + S1 > N) { Bad = true; break; }
					P += 4 + S1;
					if (P + 4 > N) { Bad = true; break; }
					memcpy(&S2, B + P, 4);
					if (P + 4 + S2 > N) { Bad = true; break; }
					P += 4 + S2;
				}
				if (Bad) break;
				MergedRec[SiKey] = std::make_pair(BodyStart, P);
			}
		};
		auto ScanSIMQuality = [&](const char* B, size_t N) -> bool {
			Element U, Q;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = LibOffset + SolutionArchive_Struct::SA_SolutionInformationManager;
			UIntToSuperIndexFunction(U, Q);
			ReleaseElementFunction(EmptyElement, U);
			bool Hit = Q.KeySpace != nullptr && Q.Size <= N;
			for (size_t i = 0; Hit && i + Q.Size <= N; i++) {
				if (memcmp(B + i, Q.KeySpace, Q.Size) == 0) { Hit = true; break; }
				if (i + Q.Size == N) Hit = false;
			}
			ReleaseElementFunction(EmptyElement, Q);
			return Hit;
		};
		// ★ 目录预枚举：原实现对 40..1023 每个 slot 都 fopen 一次 <SI>.txt，
		// 984 次**失败的文件打开**在 Windows 上每次 ~12ms，单库就要 ~12s
		// （实测 Calc_KRS 12328ms / MathInit_KRS 4594ms，占 inspire.start
		// 冷路径 84%，把插件 25s 超时吃光 → 前端投递超时）。
		// 改成一次 FindFirstFile 枚举目录，建"存在的 <SI>.txt"集合，之后
		// 命中查询是 O(log n) 的内存查找。缺失项直接跳过，不再碰文件系统
		// （merged.txt 兜底路径保持不变）。
		std::set<unsigned int> ExistingArchSI;
		{
			std::string Pat = Folder + "*.txt";
			WIN32_FIND_DATAA FD;
			HANDLE HF = FindFirstFileA(Pat.c_str(), &FD);
			if (HF != INVALID_HANDLE_VALUE) {
				do {
					if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
					const char* Nm = FD.cFileName;
					unsigned int V = 0;
					bool AllDigit = true;
					size_t L = 0;
					for (; Nm[L] != 0 && Nm[L] != '.'; L++) {
						if (Nm[L] < '0' || Nm[L] > '9') { AllDigit = false; break; }
						if (V > 100000000u) { AllDigit = false; break; }
						V = V * 10u + (unsigned int)(Nm[L] - '0');
					}
					// 只收 "<数字>.txt"：数字后必须紧跟 '.'，且扩展名恰为 txt
					if (AllDigit && L > 0 && strcmp(Nm + L, ".txt") == 0) {
						ExistingArchSI.insert(V);
					}
				} while (FindNextFileA(HF, &FD));
				FindClose(HF);
			}
		}
		auto HasArchiveRoot = [&](unsigned int ArchSI) -> bool {
			std::vector<char> Buf;
			if (ExistingArchSI.find(ArchSI) != ExistingArchSI.end()) {
				std::string Path = Folder + std::to_string(ArchSI) + ".txt";
				FILE* F = nullptr;
				fopen_s(&F, Path.c_str(), "rb");
				if (F != nullptr) {
					fseek(F, 0, SEEK_END);
					long Size = ftell(F);
					fseek(F, 0, SEEK_SET);
					if (Size > 0) {
						Buf.resize((size_t)Size);
						fread(Buf.data(), 1, (size_t)Size, F);
					}
					fclose(F);
				}
			}
			if (!Buf.empty()) {
				return ScanSIMQuality(Buf.data(), Buf.size());
			}
			ParseMergedIndex();
			Element U, SIT;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = ArchSI;
			UIntToSuperIndexFunction(U, SIT);
			ReleaseElementFunction(EmptyElement, U);
			bool Hit = false;
			if (SIT.KeySpace != nullptr) {
				std::map<std::string, std::pair<size_t, size_t> >::const_iterator It =
					MergedRec.find(std::string(SIT.KeySpace, SIT.Size));
				if (It != MergedRec.end()) {
					Hit = ScanSIMQuality(MergedBuf.data() + It->second.first,
						It->second.second - It->second.first);
				}
			}
			ReleaseElementFunction(EmptyElement, SIT);
			return Hit;
		};
		auto MathKeyForMI = [&](Element& MI, Element& Out) -> bool {
			if (MI.KeySpace == nullptr) return false;
			static const char* Names[] = {
				"MathUIntAdd", "MathUIntSub", "MathUIntMul", "MathUIntDiv", "MathUIntMod", "MathUIntPow",
				"MathIntAdd", "MathIntSub", "MathIntMul", "MathIntDiv", "MathIntMod", "MathIntPow",
				"MathDoubleAdd", "MathDoubleSub", "MathDoubleMul", "MathDoubleDiv", "MathDoubleMod", "MathDoublePow"
			};
			for (unsigned int KI = 0; KI < 18; KI++) {
				size_t L = strlen(Names[KI]);
				if (MI.Size >= L && memcmp(MI.KeySpace, Names[KI], L) == 0 &&
					(MI.Size == L || MI.KeySpace[L] == 0)) {
					GetUIntElement(UIntElement) = LibOffset + 16 + KI;
					UIntToSuperIndexFunction(UIntElement, Out);
					return true;
				}
			}
			return false;
		};
		if (!NullElementSetTest(CtxSI, NullElementSet) &&
			SuperIndexToUIntFunction(CtxSI, UIntElement)) {
			BsRecordBsdmPageContext(BsdmPageKeyU, GetUIntElement(UIntElement));
		}
		const bool WideSlotScan = true;
		const unsigned int SlotBegin = 5u;
		const unsigned int SlotEnd = 4095u;
		for (unsigned int Slot = SlotBegin; Slot <= SlotEnd; Slot++) {
			unsigned int ArchSI = LibOffset + Slot;
			if (!HasArchiveRoot(ArchSI)) continue;
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			bool Loaded = false;
			AttachTrace("[FAT] s5 slot=%u arch=%u begin\n", Slot, ArchSI); fflush(stderr);
			try {
				Loaded = SolutionArchiveReadFromFolder(Folder, LibOffset, ArchSI, SLM);
			}
			catch (...) { Loaded = false; }
			AttachTrace("[FAT] s5 slot=%u loaded=%d\n", Slot, Loaded?1:0); fflush(stderr);
			if (!Loaded) {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				continue;
			}

			fprintf(stderr, "[FAT] s5slm slot=%u fend=%u send=%u\n", Slot,
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SLM,  SL_FirstMap),  SLNO_Parameter),  SLNO_End)),
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SLM,  SL_SecoundMap),  SLNO_Parameter),  SLNO_End))); fflush(stderr);
			Element& FirstMap = GetEleOrder(SLM,  SL_FirstMap);
			if (GetUIntElement(GetEleOrder(GetEleOrder(
				FirstMap,  SLNO_Parameter),  SLNO_End)) != 1) {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				continue;
			}

			Element SMIM, SMIO, SMIOCopy, Lvl;
			AttachTrace("[FAT] s5m new-smim slot=%u\n", Slot); fflush(stderr);
			NewSolutionMatchInformationManagerFunction(EmptyElement, SMIM);
			SetSMIMSolutionManagerFunction(SLM, SMIM);
			AttachTrace("[FAT] s5n smim set slot=%u\n", Slot); fflush(stderr);
			// single-node first-map fast path: SMIO = {Order[1]{MIcopy, 1, {0}}, End=1}
			{
				Element ParaN, Node0;
				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, ParaN);
				GetUIntElement(UIntElement) = 0;
				GetEleOrder(ParaN,  0) |= UIntElement;
				GetEleOrder(ParaN,  1) |= FirstMap;
				ReadSolutionLanguageNodeOrderFunction(ParaN, Node0);
				ReleaseElementFunction(EmptyElement, ParaN);
				if (Node0.KeySpace == nullptr ||
					!ElementOrderSetTest(Node0, ElementOrderSet) ||
					GetEleOrderSize(Node0) <= MapInformation) {
					fprintf(stderr, "[FAT] s5b node0 bad slot=%u\n", Slot); fflush(stderr);
					ZeroElementFunction(EmptyElement, Node0);
					ReleaseSolutionMatchInformationManagerFunction(EmptyElement, SMIM);
					ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
					continue;
				}
				Element G, AO;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, G);
				// 直挂只收 Math* 叶子解法；服务型包装（首节点 CopyElement）留给路由脚本。
				if (DirectArchiveAttach) {
					Element LeafKey;
					bool IsMathLeaf = MathKeyForMI(GetEleOrder(Node0,  MapInformation), LeafKey);
					ReleaseElementFunction(EmptyElement, LeafKey);
					if (!IsMathLeaf) {
						ZeroElementFunction(EmptyElement, Node0);
						ReleaseSolutionMatchInformationManagerFunction(EmptyElement, SMIM);
						ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
						continue;
					}
				}
				CopyElementFunction(GetEleOrder(Node0,  MapInformation), GetEleOrder(G,  SMIO_MapInformation));
				NewUIntElementFunction(EmptyElement, GetEleOrder(G,  SMIO_Number));
				GetUIntElement(GetEleOrder(G,  SMIO_Number)) = 1;
				GetUIntElement(UIntElement) = 1;
				UIntNewElementOrderFunction(UIntElement, AO);
				NewUIntElementFunction(EmptyElement, GetEleOrder(AO,  0));
				GetUIntElement(GetEleOrder(AO,  0)) = 0;
				GetEleOrder(G,  SMIO_AddressOrder) &= AO;
				ReleaseElementFunction(EmptyElement, AO);
				ZeroElementFunction(EmptyElement, Node0);
				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, SMIO);
				GetEleOrder(SMIO,  SMIO_Order) &= G;
				ReleaseElementFunction(EmptyElement, G);
				NewUIntElementFunction(EmptyElement, GetEleOrder(SMIO,  SMIO_End));
				GetUIntElement(GetEleOrder(SMIO,  SMIO_End)) = 1;
			}
			fprintf(stderr, "[FAT] s5o smio built slot=%u\n", Slot); fflush(stderr);
						{
				// 直挂父任务为单层图（首层 1 节点无更深匹配层）：
				// LevelInformation 保持 End=0 空层序——递归匹配按
				// Floor>=End 早退命中，不消费伪造的首层副本。
				NewSolutionLevelMatchInformationOrderFunction(EmptyElement, Lvl);
				GetEleOrder(SMIM,  SMIM_LevelInformation) &= Lvl;
			}
fprintf(stderr, "[FAT] s5r lvl-moved slot=%u\n", Slot); fflush(stderr);
			SetSMIMFirstLevelInformationFunction(SMIO, SMIM);
			fprintf(stderr, "[FAT] s5q smim lvl slot=%u\n", Slot); fflush(stderr);

			Element ArchSIEle;
			GetUIntElement(UIntElement) = ArchSI;
			UIntToSuperIndexFunction(UIntElement, ArchSIEle);
			bool PutOk = false;
			try {
				fprintf(stderr, "[FAT] s5c login slot=%u\n", Slot); fflush(stderr);
				LoginSolutionMatchInformationManagerDictionariesFunction(ArchSIEle, SMIMD);
				GetUIntElement(GetEleOrder(GetEleOrder(SMIMD,  SMIMD_Parameter),  SMIMD_End)) += 1;
				fprintf(stderr, "[FAT] s5d select slot=%u\n", Slot); fflush(stderr);
				Element AddrE;
				NewUIntElementFunction(EmptyElement, AddrE);
				GetEleOrder(ParaPair,  0) |= ArchSIEle;
				GetEleOrder(ParaPair,  1) |= SMIMD;
				SelectSolutionMatchInformationManagerDictionariesFunction(ParaPair, AddrE);
				fprintf(stderr, "[FAT] s5e addr=%u slot=%u\n", GetUIntElement(AddrE), Slot); fflush(stderr);
				Element PutDom;
				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, PutDom);
				GetEleOrder(PutDom,  0) &= AddrE;
				// `&=` 只搬描述符：字典条目与本地 `SMIM` 共用同一批缓冲，
				// 作用域结束释放 `SMIM` 后条目悬空（实测 AV 在
				// `ServiceEnginePrepareFunction`，紧随 [FAT] s5f 之后）。
				// 字典条目必须独占持有，故此处深拷贝。
				CopyElementFunction(SMIM, GetEleOrder(PutDom,  1));
				PutSolutionMatchInformationManagerDictionariesFunction(PutDom, SMIMD);
				ReleaseElementFunction(EmptyElement, PutDom);
				fprintf(stderr, "[FAT] s5f put done slot=%u\n", Slot); fflush(stderr);
				PutOk = true;
			}
			catch (...) {
				ReleaseSolutionMatchInformationManagerFunction(EmptyElement, SMIM);
			}
			ReleaseElementFunction(EmptyElement, ArchSIEle);
			if (PutOk) {
				// SMIM[0] 是 SLM 的 |= 视图——必须把 SLM 本体
				// 所有权移交到存活容器（push_back 拷贝的是字节副本，
				// 原 buffer 随局部 SLM 析构释放会让字典内视图悬空）。
				if (GetEleOrderSize(Domain) > 3 &&
					!NullElementSetTest(GetEleOrder(Domain,  3), NullElementSet)) {
					// BSDM 活字典路径：静态 deque 进程寿命+引用稳定
					// （vector 重定位同样会让 SMIM 视图悬空）。
					static std::deque<Element> LiveSLMStore;
					LiveSLMStore.push_back(Element());
					LiveSLMStore.back() &= SLM;
				}
				else {
					KeepSLM.push_back(Element());
					KeepSLM.back() &= SLM;
				}
				Attached++;
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
		}

		// 0基寻址下直接装入内存 BSDM，避免把全局页键 SI(EntryU) 写进本库 0基语境对象槽；
		// 仅在 EntryU==66050（Filter_KRS）时补充 Inspire 语境项 2457857 -> "FilterSelect"（兼容 FilterSelectPost.pi）。
		if (Attached != 0 && EntryU == 66050u) {
			Element CtxFF, KeySI, KeyStream, PostDom, Str;
			GetUIntElement(UIntElement) = 0xFF00u;
			UIntToSuperIndexFunction(UIntElement, CtxFF);
			GetUIntElement(UIntElement) = 2457857u;
			UIntToSuperIndexFunction(UIntElement, KeySI);
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = "FilterSelect";
			StringToStreamFunction(Str, KeyStream);
			ReleaseStringFunction(EmptyElement, Str);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, PostDom);
			GetEleOrder(PostDom, 0) |= CtxFF;
			GetEleOrder(PostDom, 1) |= KeySI;
			GetEleOrder(PostDom, 2) |= KeyStream;
			try { PutElementEnvironmentSearcherFunction(PostDom, EES); }
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 2));
			ReleaseElementFunction(EmptyElement, PostDom);
			ReleaseElementFunction(EmptyElement, KeyStream);
			ReleaseElementFunction(EmptyElement, KeySI);
			ReleaseElementFunction(EmptyElement, CtxFF);
		}
				// Linear page-key scan: BSDM page order can violate the
		// byte-lex invariant Select binary search relies on
		// (mixed insert paths), so locate pages by ElementEqual.
		auto FindBSDMPage = [&](Element& KeySI, Element& B) -> unsigned int {
			using namespace BootstrapSolutionDictionariesManager_Struct;
			unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(
				B,  BSDM_Parameter),  BSDM_PageSize));
			unsigned int E = GetUIntElement(GetEleOrder(GetEleOrder(
				B,  BSDM_Parameter),  BSDM_End));
			Element BP, BB;
			NewOrderedPairFunction(EmptyElement, BP);
			NewBoolElementFunction(EmptyElement, BB);
			unsigned int Hit = UINT_MAX;
			for (unsigned int D = 0; D < E; D++) {
				Element& K = GetEleOrder(GetEleOrder(GetEleOrder(
					B,  BSDM_Order),  D / Pg), 
					(D % Pg) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
				if (NullElementSetTest(K, NullElementSet)) continue;
				GetEleOrder(BP,  0) |= KeySI;
				GetEleOrder(BP,  1) |= K;
				try { ElementEqualFunction(BP, BB); }
				catch (...) { GetBoolElement(BB) = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(BP,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(BP,  1));
				if (GetBoolElement(BB)) { Hit = D; break; }
			}
			ReleaseElementFunction(EmptyElement, BP);
			ReleaseElementFunction(EmptyElement, BB);
			return Hit;
		};
// BSDM direct-login: optional Domain[3] takes the live
		// assembled SMIMD as one page (key = DictObjSI) so catch/
		// construct read it in memory - no base-info reload chain.
		if (Attached != 0 && GetEleOrderSize(Domain) > 3 &&
			!NullElementSetTest(GetEleOrder(Domain,  3), NullElementSet)) {
			using namespace BootstrapSolutionDictionariesManager_Struct;
			Element& LBSDM = GetEleOrder(Domain,  3);
			Element Addr2, SICopy;
			NewUIntElementFunction(EmptyElement, Addr2);
			CopyElementFunction(DictObjSI, SICopy);
			bool Have2 = false;
			try {
				GetUIntElement(Addr2) = FindBSDMPage(SICopy, LBSDM);
				Have2 = GetUIntElement(Addr2) != UINT_MAX;
			}
			catch (...) { Have2 = false; }
			SvcDiagF("[BDL] have=%d%c", Have2?1:0, 10); fflush(stderr);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
			bool PageReady = Have2;
			if (!Have2) {
				bool Ok2 = false;
				try {
					LoginBootstrapSolutionDictionariesManagerFunction(
						SICopy, LBSDM);
					Ok2 = true;
				}
				catch (...) {
					try { Ok2 = FindBSDMPage(SICopy, LBSDM) != UINT_MAX; }
					catch (...) { Ok2 = false; }
				}
				SvcDiagF("[BDL] ok=%d%c", Ok2?1:0, 10); fflush(stderr);
				if (Ok2) {
					try {
						GetUIntElement(Addr2) = FindBSDMPage(SICopy, LBSDM);
					}
					catch (...) { GetUIntElement(Addr2) = UINT_MAX; }
					ZeroElementFunction(EmptyElement,
						GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement,
						GetEleOrder(ParaPair,  1));
					SvcDiagF("[BDL] addr2=%u%c",
						GetUIntElement(Addr2), 10); fflush(stderr);
					PageReady = (GetUIntElement(Addr2) != UINT_MAX);
				}
			}
			if (PageReady && GetUIntElement(Addr2) != UINT_MAX) {
				unsigned int PgSz = GetUIntElement(GetEleOrder(GetEleOrder(
					LBSDM, BSDM_Parameter), BSDM_PageSize));
				unsigned int PIdx = GetUIntElement(Addr2);
				Element& ExistDict = GetEleOrder(GetEleOrder(GetEleOrder(
					LBSDM, BSDM_Order), PIdx / PgSz),
					(PIdx % PgSz) * BSDM_OrderSize + BSDM_Dictionaries);
				if (!Have2 || NullElementSetTest(ExistDict, NullElementSet)) {
					GetEleOrder(ParaPair,  0) |= Addr2;
					GetEleOrder(ParaPair,  1) &= SMIMD;
					// moved-from SMIMD: re-init so the tail release stays safe
					NewSolutionMatchInformationManagerDictionariesFunction(
						EmptyElement, SMIMD);
					try {
						SetBootstrapSolutionDictionariesManagerDictionariesFunction(
							ParaPair, LBSDM);
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement,
						GetEleOrder(ParaPair,  0));
					Element DMap;
					GetSMIMDDictionariesMapFunction(EmptyElement, DMap);
					GetEleOrder(ParaPair,  0) |= Addr2;
					GetEleOrder(ParaPair,  1) &= DMap;
					try {
						SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(
							ParaPair, LBSDM);
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement,
						GetEleOrder(ParaPair,  0));
				}
			}
			ReleaseElementFunction(EmptyElement, Addr2);
			ReleaseElementFunction(EmptyElement, SICopy);
		}

		fprintf(stderr, "[FAT] s8 done\n"); fflush(stderr);

		GetUIntElement(Range) = Attached;

		// Live-bound dict path (Domain[3]=BSDM): SMIMs hold SLM views
		// (|=bind) that must outlive the dict - skip the release.
		if (!(GetEleOrderSize(Domain) > 3 &&
			!NullElementSetTest(GetEleOrder(Domain,  3), NullElementSet))) {
			for (auto& S : KeepSLM) {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, S);
			}
		}
		ReleaseSolutionMatchInformationManagerDictionariesFunction(EmptyElement, SMIMD);
		// CtxSI/BaseInfoSI/CoreKRSD 是 EES 内对象的读取视图，不持有所有权；
		// 释放会摘掉全局结构的材料，二次挂接即访问违例。
		ZeroElementFunction(EmptyElement, BaseInfoSI);
		ZeroElementFunction(EmptyElement, CtxSI);
		ZeroElementFunction(EmptyElement, CoreKRSD);
		ReleaseElementFunction(EmptyElement, DictObjSI);
		ReleaseElementFunction(EmptyElement, EntrySI);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}


	// ===== 筛选调控原语：FilterApplyAllowLoad =====
	// Domain = {BSDM, DictObjSI(SI 页键), Mode(UInt)}
	//   定位 BSDM_Order 中键==DictObjSI 的页，取其活 BEPD 字典逐条目写 AllowLoad：
	//   Mode 0=仅首条放行，1=全部放行，2=全部关闭。Range = UInt 处理条目数。
	//   字典条目初始应 AllowLoad=false（分支候选零命中起步），本原语放行所选。
	bool FilterApplyAllowLoadFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace BootstrapEmptyParentDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		Element& BSDM = GetEleOrder(Domain,  0);
		Element& DictSI = GetEleOrder(Domain,  1);
		unsigned int Mode = GetUIntElement(GetEleOrder(Domain,  2));

		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			BSDM,  BSDM_Parameter),  BSDM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
			BSDM,  BSDM_Parameter),  BSDM_PageSize));

		unsigned int Touched = 0;
		// ===== Mode 3：匹配式筛选（铁律的第二段）=====
		// Domain[3]（可选）= 目标父问题（挂起节点的 MapInformation/签名）。
		// Domain[4]（可选，输出）= 被选中的 SuperIndex（UInt）。
		//
		// 判据：逐条比 KeyInformation——
		//   为空/空元素 = 无条件兜底，放行；
		//   非空 = 必须与目标父问题 ElementEqual（同构）才放行。
		// 只放行**一条**（最早一条命中），其余置 false；多条命中时
		// 打指纹便于回放核对。Mode 0/1/2 的旧语义完全不变。
		Element* MatchTarget = nullptr;
		Element* MatchChosen = nullptr;
		if (Mode == 3 && GetEleOrderSize(Domain) > 3) {
			Element& T = GetEleOrder(Domain,  3);
			if (!NullElementSetTest(T, NullElementSet)) {
				MatchTarget = &T;
				if (GetEleOrderSize(Domain) > 4) {
					Element& C = GetEleOrder(Domain,  4);
					if (!NullElementSetTest(C, NullElementSet)) MatchChosen = &C;
				}
			}
		}
		bool Picked = false;
		unsigned int Hits = 0;
		Element MatchBool;
		NewBoolElementFunction(EmptyElement, MatchBool);

		// ===== Mode 4：符号式筛选（同一页内多候选，按符号放行唯一一条）=====
		// 铁律第二段的"分支控制"形态：一个父方案页里同时登录它的全部候选
		// （CalcIntAdd/Sub/Mul/Div/Mod 一类），投递端只给父问题，符号由
		// 分支控制给出，本原语放行唯一一条，构建段于是只可能建这一条。
		//
		// Domain[3] = 目标父问题（挂起节点 MapInformation）
		// Domain[4]（可选）= 选路符号（分支控制产出的符号键）
		// Domain[5]（可选，输出）= 被选中的 SuperIndex
		// Domain[1] 可以是 BSDM 里的页键（老用法），也可以直接给 BEPD 元素
		// ——后者让分支控制能在字典页登记之前先筛选。
		//
		// 判据（候选条目的 KeyInformation = "它服务的问题键/符号集合"）：
		//   序形态   = 必须同时含目标父问题 与（给出符号时的）符号；
		//   单值形态 = 必须等于目标父问题；给符号时单值候选不参与
		//              （单值无法声明符号，参与即等于无条件放行）；
		//   空       = 兜底候选：仅当没有任何声明候选命中时放行最早一条。
		// 只放行最早一条命中，其余一律置 false（确定性收敛，可回放）。
		if (Mode == 4 && GetEleOrderSize(Domain) > 3 &&
			!NullElementSetTest(GetEleOrder(Domain,  3), NullElementSet)) {
			Element& Parent = GetEleOrder(Domain,  3);
			Element* Symbol = nullptr;
			Element* Chosen = nullptr;
			if (GetEleOrderSize(Domain) > 4 &&
				!NullElementSetTest(GetEleOrder(Domain,  4), NullElementSet)) {
				Symbol = &GetEleOrder(Domain,  4);
			}
			if (GetEleOrderSize(Domain) > 5 &&
				!NullElementSetTest(GetEleOrder(Domain,  5), NullElementSet)) {
				Chosen = &GetEleOrder(Domain,  5);
			}

			auto Same = [&](Element& A, Element& B) -> bool {
				bool R = false;
				GetEleOrder(ParaPair,  0) |= A;
				GetEleOrder(ParaPair,  1) |= B;
				try { ElementEqualFunction(ParaPair, MatchBool); R = GetBoolElement(MatchBool); }
				catch (...) { R = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				if (R) return true;
				// 兼容去尾 NUL 字符串比较：脚本 String 槽通常带尾部 '\0'，而计算产出的流未必带 '\0'。
				if (A.KeySpace != nullptr && B.KeySpace != nullptr &&
					A.Size > 0 && B.Size > 0 && A.Size <= 256 && B.Size <= 256) {
					unsigned int LA = A.Size, LB = B.Size;
					while (LA > 0 && A.KeySpace[LA - 1] == 0) LA--;
					while (LB > 0 && B.KeySpace[LB - 1] == 0) LB--;
					if (LA > 0 && LA == LB && (A.Size != B.Size) &&
						memcmp(A.KeySpace, B.KeySpace, LA) == 0) {
						bool AllPrintable = true;
						for (unsigned int C = 0; C < LA; C++) {
							unsigned char Ch = (unsigned char)A.KeySpace[C];
							if (Ch < 0x20 || Ch >= 0x7F) { AllPrintable = false; break; }
						}
						if (AllPrintable) return true;
					}
				}
				return false;
			};
			// 0=无条件兜底候选，1=声明命中，2=声明不符
			auto Verdict = [&](Element& KI) -> int {
				bool KIEmpty = NullElementSetTest(KI, NullElementSet) ||
					KI.KeySpace == nullptr ||
					(BsIsSafeElementOrder(KI, 256) &&
						GetEleOrderSize(KI) == 0);
				if (KIEmpty) return 0;
				bool HasParent = false;
				bool HasSymbol = (Symbol == nullptr);
				if (BsIsSafeElementOrder(KI, 256)) {
					for (unsigned int K = 0; K < GetEleOrderSize(KI); K++) {
						Element& KE = GetEleOrder(KI,  K);
						if (NullElementSetTest(KE, NullElementSet)) continue;
						if (!HasParent && Same(KE, Parent)) HasParent = true;
						if (!HasSymbol && Same(KE, *Symbol)) HasSymbol = true;
						// 同时兼容 {ProblemKey, {ParamName, ExpectedValue}} 复合判据槽形态
						if (!HasSymbol && BsJudgeIsPair(KE) && Same(GetEleOrder(KE,  1), *Symbol)) {
							HasSymbol = true;
						}
					}
				}
				else {
					HasParent = Same(KI, Parent);
				}
				return (HasParent && HasSymbol) ? 1 : 2;
			};

			Element* BEPD = nullptr;
			unsigned int MatchedPageSI = 0;
			Element& DictRef = GetEleOrder(Domain,  1);
			Element ResolvedPageKey;
			if (!BootstrapEmptyParentDictionariesTest(DictRef,
				BootstrapEmptyParentDictionaries) &&
				DictRef.KeySpace != nullptr && DictRef.Size > 0) {
				std::string ProbRef = BsJudgeTrimNul(BsJudgeBytes(DictRef));
				unsigned int MappedSI = ProbRef.empty() ? 0u : BootstrapBranchFilterPageSIOf(ProbRef);
				if (MappedSI != 0u) {
					GetUIntElement(UIntElement) = MappedSI;
					UIntToSuperIndexFunction(UIntElement, ResolvedPageKey);
					MatchedPageSI = MappedSI;
				}
			}
			Element& LookupPageKey = !NullElementSetTest(ResolvedPageKey, NullElementSet)
				? ResolvedPageKey : DictRef;
			if (BootstrapEmptyParentDictionariesTest(DictRef,
				BootstrapEmptyParentDictionaries)) {
				BEPD = &DictRef;
			}
			else {
				for (unsigned int P = 0; P < PageEnd; P++) {
					Element& Page = GetEleOrder(GetEleOrder(
						BSDM,  BSDM_Order),  P / PageSize);
					Element& PgDict = GetEleOrder(Page, 
						(P % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);
					Element& PgKey = GetEleOrder(Page, 
						(P % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
					if (NullElementSetTest(PgKey, NullElementSet)) continue;
					GetEleOrder(ParaPair,  0) |= PgKey;
					GetEleOrder(ParaPair,  1) |= LookupPageKey;
					ElementEqualFunction(ParaPair, BoolE);
					bool Eq = GetBoolElement(BoolE);
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					if (!Eq) continue;
					if (MatchedPageSI == 0) {
						try {
							Element TmpU;
							NewUIntElementFunction(EmptyElement, TmpU);
							if (SuperIndexToUIntFunction(PgKey, TmpU))
								MatchedPageSI = GetUIntElement(TmpU);
							ReleaseElementFunction(EmptyElement, TmpU);
						}
						catch (...) {}
					}
					if (BootstrapEmptyParentDictionariesTest(PgDict,
						BootstrapEmptyParentDictionaries)) {
						BEPD = &PgDict;
					}
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, ResolvedPageKey);

			if (BEPD != nullptr) {
				unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(
					*BEPD,  BEPD_Parameter),  BEPD_End));
				unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(
					*BEPD,  BEPD_Parameter),  BEPD_PageSize));
				if (EPg == 0) EEnd = 0;
				unsigned int Declared = 0, Fallbacks = 0, Best = UINT_MAX;
				for (unsigned int I = 0; I < EEnd; I++) {
					Element* FlagP = BepdSlot(*BEPD, I, BEPD_AllowLoad);
					Element* KIP = BepdSlot(*BEPD, I, BEPD_KeyInformation);
					if (FlagP == nullptr || NullElementSetTest(*FlagP, NullElementSet) || FlagP->Size == 0) {
						continue;
					}
					int V = (KIP != nullptr) ? Verdict(*KIP) : 0;
					if (V == 1) {
						Declared++;
						if (Best == UINT_MAX) Best = I;
					}
					else if (V == 0) {
						Fallbacks++;
					}
				}
				if (Best == UINT_MAX && Fallbacks > 0) {
					for (unsigned int I = 0; I < EEnd && Best == UINT_MAX; I++) {
						Element* FlagP = BepdSlot(*BEPD, I, BEPD_AllowLoad);
						Element* KIP = BepdSlot(*BEPD, I, BEPD_KeyInformation);
						if (FlagP == nullptr || NullElementSetTest(*FlagP, NullElementSet) || FlagP->Size == 0) {
							continue;
						}
						if (((KIP != nullptr) ? Verdict(*KIP) : 0) == 0) {
							Best = I;
						}
					}
				}
				for (unsigned int I = 0; I < EEnd; I++) {
					Element* FlagP = BepdSlot(*BEPD, I, BEPD_AllowLoad);
					if (FlagP == nullptr || NullElementSetTest(*FlagP, NullElementSet) || FlagP->Size == 0) {
						continue;
					}
					GetBoolElement((*FlagP)) = (I == Best);
				}
				if (Best != UINT_MAX) {
					Touched = 1;
					if (Chosen != nullptr) {
						Element* SELP = BepdSlot(*BEPD, Best, BEPD_SuperIndex);
						if (SELP != nullptr && !NullElementSetTest(*SELP, NullElementSet)) {
							Element& SEL = *SELP;
							// 超索引元素的物理尺寸不保证等于 sizeof(unsigned
							// int)（有序映射/打包形态都可能），统一经
							// SuperIndexToUInt 解，否则选中的 SI 永远写不出去。
							unsigned int SIU = 0;
							bool Got = false;
							try {
								Element UU;
								NewUIntElementFunction(EmptyElement, UU);
								if (SuperIndexToUIntFunction(SEL, UU)) {
									SIU = GetUIntElement(UU);
									Got = true;
								}
								ReleaseElementFunction(EmptyElement, UU);
							}
							catch (...) { Got = false; }
							if (!Got && SEL.Size == sizeof(unsigned int)) {
								SIU = GetUIntElement(SEL);
								Got = true;
							}
							if (Got) GetUIntElement(*Chosen) = SIU;
						}
					}
				}
				if (Declared != 1 || Best == UINT_MAX) {
					// 0 命中=没有候选服务这个父问题/符号；多命中=候选声明不够严；
					// 兜底=靠无条件候选收的尾。三种都要能在回放里看到。
					fprintf(stderr, "[FLT] mode4 hits=%u fallback=%u pick=%d%c",
						Declared, Fallbacks, (Best == UINT_MAX) ? -1 : (int)Best, 10);
					fflush(stderr);
				}
				if (MatchedPageSI != 0) {
					BsBranchNoteFilterApplied(MatchedPageSI, Best != UINT_MAX);
				}
			}
			// Mode 4 已自行处理页与条目：跳过下面的通用页扫描。
			PageEnd = 0;
		}

		Element ResolvedGenericKey;
		unsigned int GenericPageSI = 0;
		if (PageEnd > 0 && DictSI.KeySpace != nullptr && DictSI.Size > 0) {
			std::string ProbRef2 = BsJudgeTrimNul(BsJudgeBytes(DictSI));
			unsigned int Mapped2 = ProbRef2.empty() ? 0u : BootstrapBranchFilterPageSIOf(ProbRef2);
			if (Mapped2 != 0u) {
				GetUIntElement(UIntElement) = Mapped2;
				UIntToSuperIndexFunction(UIntElement, ResolvedGenericKey);
				GenericPageSI = Mapped2;
			}
		}
		Element& LookupDictKey = !NullElementSetTest(ResolvedGenericKey, NullElementSet)
			? ResolvedGenericKey : DictSI;

		for (unsigned int P = 0; P < PageEnd; P++) {
			Element& Page = GetEleOrder(GetEleOrder(
				BSDM,  BSDM_Order),  P / PageSize);
			Element& PgDict = GetEleOrder(Page, 
				(P % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);
			Element& PgKey = GetEleOrder(Page, 
				(P % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
			if (NullElementSetTest(PgKey, NullElementSet)) continue;
			GetEleOrder(ParaPair,  0) |= PgKey;
			GetEleOrder(ParaPair,  1) |= LookupDictKey;
			ElementEqualFunction(ParaPair, BoolE);
			if (!GetBoolElement(BoolE)) continue;
			if (!BootstrapEmptyParentDictionariesTest(PgDict,
				BootstrapEmptyParentDictionaries)) {
				break;
			}
			// BEPD_Order 平铺：End 条目 × {SI, AllowLoad, Info}。
			unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(
				PgDict,  BEPD_Parameter),  BEPD_End));
			unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(
				PgDict,  BEPD_Parameter),  BEPD_PageSize));
			for (unsigned int I = 0; I < EEnd; I++) {
				Element* FlagP = BepdSlot(PgDict, I, BEPD_AllowLoad);
				if (FlagP == nullptr || NullElementSetTest(*FlagP, NullElementSet) ||
					FlagP->Size == 0) {
					continue;
				}
				Element& Flag = *FlagP;
				if (MatchTarget != nullptr) {
					Element* KIP = BepdSlot(PgDict, I, BEPD_KeyInformation);
					bool KIEmpty = (KIP == nullptr) ||
						NullElementSetTest(*KIP, NullElementSet) ||
						KIP->KeySpace == nullptr ||
						(ElementOrderSetTest(*KIP, ElementOrderSet) &&
							GetEleOrderSize(*KIP) == 0);
					bool Same = true;
					if (!KIEmpty) {
						Element& KI = *KIP;
						// KI 非空（序或单值都算非空）：要求与目标同构
						Same = false;
						try {
							GetEleOrder(ParaPair,  0) |= KI;
							GetEleOrder(ParaPair,  1) |= *MatchTarget;
							ElementEqualFunction(ParaPair, MatchBool);
							Same = GetBoolElement(MatchBool);
						}
						catch (...) { Same = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					}
					if (!Same) {
						GetBoolElement(Flag) = false;
						continue;
					}
					Hits++;
					if (Picked) {
						// 多条命中：只留最早一条，其余休眠（确定性收敛）
						GetBoolElement(Flag) = false;
						continue;
					}
					GetBoolElement(Flag) = true;
					Picked = true;
					Touched++;
					if (MatchChosen != nullptr) {
						Element* SELP = BepdSlot(PgDict, I, BEPD_SuperIndex);
						if (SELP != nullptr && !NullElementSetTest(*SELP, NullElementSet)) {
							Element& SEL = *SELP;
							unsigned int SIU = 0;
							bool Got = false;
							try {
								Element UU;
								NewUIntElementFunction(EmptyElement, UU);
								if (SuperIndexToUIntFunction(SEL, UU)) {
									SIU = GetUIntElement(UU);
									Got = true;
								}
								ReleaseElementFunction(EmptyElement, UU);
							}
							catch (...) { Got = false; }
							if (!Got && SEL.Size == sizeof(unsigned int)) {
								SIU = GetUIntElement(SEL);
								Got = true;
							}
							if (Got) GetUIntElement(*MatchChosen) = SIU;
						}
					}
					continue;
				}
				bool On = (Mode == 1) || (Mode == 0 && Touched == 0);
				GetBoolElement(Flag) = On;
				Touched++;
			}
			break;
		}

		if (MatchTarget != nullptr && Hits != 1) {
			// 0 命中=没有任何候选与父问题同构；多命中=判据不够严。
			// 低频指纹，回放核对时靠它定位是哪一批候选出了问题。
			fprintf(stderr, "[FLT] match hits=%u touched=%u%c",
				Hits, Touched, (char)10);
			fflush(stderr);
		}
		if (GenericPageSI != 0) {
			BsBranchNoteFilterApplied(GenericPageSI, Touched > 0 && Mode != 2);
		}
		ReleaseElementFunction(EmptyElement, ResolvedGenericKey);
		GetUIntElement(Range) = Touched;
		ReleaseElementFunction(EmptyElement, MatchBool);
		ReleaseElementFunction(EmptyElement, BoolE);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	enum BsDetachDomSlot : unsigned int {
		BsDetach_Engine = 0,
		BsDetach_EntryU = 1,
		BsDetach_OffU = 2,
		BsDetach_BSDM = 3,
	};

	bool BootstrapDetachInspireSolutionsFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;
		if (!ElementOrderSetTest(Domain, ElementOrderSet) ||
			GetEleOrderSize(Domain) <= BsDetach_EntryU) {
			return true;
		}
		unsigned int EntryU = 0;
		if (GetEleOrder(Domain, BsDetach_EntryU).KeySpace != nullptr &&
			GetEleOrder(Domain, BsDetach_EntryU).Size == sizeof(unsigned int)) {
			EntryU = GetUIntElement(GetEleOrder(Domain, BsDetach_EntryU));
		}
		unsigned int OffU = 0;
		if (GetEleOrderSize(Domain) > BsDetach_OffU &&
			GetEleOrder(Domain, BsDetach_OffU).KeySpace != nullptr &&
			GetEleOrder(Domain, BsDetach_OffU).Size == sizeof(unsigned int)) {
			OffU = GetUIntElement(GetEleOrder(Domain, BsDetach_OffU)) & 0xFFFF0000u;
		}
		if (EntryU == 0 && OffU == 0) return true;

		Element BSDMView;
		ZeroElementFunction(EmptyElement, BSDMView);
		if (GetEleOrderSize(Domain) > BsDetach_BSDM &&
			!NullElementSetTest(GetEleOrder(Domain, BsDetach_BSDM), NullElementSet)) {
			BSDMView |= GetEleOrder(Domain, BsDetach_BSDM);
		}
		else if (!NullElementSetTest(GetEleOrder(Domain, BsDetach_Engine), NullElementSet)) {
			Element& Engine = GetEleOrder(Domain, BsDetach_Engine);
			Element& EES = GetEleOrder(Engine, KRSPDZ_EES);
			if (!NullElementSetTest(EES, NullElementSet)) {
				Element U, CtxSI, MgrSI, P3;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = BootstrapInspireContext::ContextSI;
				UIntToSuperIndexFunction(U, CtxSI);
				GetUIntElement(U) = BootstrapInspireContext::DictionariesManagerSI;
				UIntToSuperIndexFunction(U, MgrSI);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, P3);
				GetEleOrder(P3, 0) |= CtxSI;
				GetEleOrder(P3, 1) |= MgrSI;
				GetEleOrder(P3, 2) |= EES;
				try { ReadElementEnvironmentSearcherFunction(P3, BSDMView); }
				catch (...) { ZeroElementFunction(EmptyElement, BSDMView); }
				ZeroElementFunction(EmptyElement, GetEleOrder(P3, 2));
				ReleaseElementFunction(EmptyElement, P3);
				ReleaseElementFunction(EmptyElement, MgrSI);
				ReleaseElementFunction(EmptyElement, CtxSI);
				ReleaseElementFunction(EmptyElement, U);
			}
		}

		if (NullElementSetTest(BSDMView, NullElementSet) ||
			!ElementOrderSetTest(BSDMView, ElementOrderSet)) {
			ZeroElementFunction(EmptyElement, BSDMView);
			return true;
		}

		Element UIntE, TargetKeySI, BP, BB;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = (EntryU != 0) ? EntryU : (OffU + 0x8100u);
		UIntToSuperIndexFunction(UIntE, TargetKeySI);
		NewOrderedPairFunction(EmptyElement, BP);
		NewBoolElementFunction(EmptyElement, BB);

		unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(BSDMView, BSDM_Parameter), BSDM_PageSize));
		unsigned int E = GetUIntElement(GetEleOrder(GetEleOrder(BSDMView, BSDM_Parameter), BSDM_End));
		unsigned int Detached = 0;
		static std::deque<Element> RetiredBsdmDicts;
		for (unsigned int D = 0; D < E && Pg != 0; D++) {
			Element& Page = GetEleOrder(GetEleOrder(BSDMView, BSDM_Order), D / Pg);
			unsigned int BaseSlot = (D % Pg) * BSDM_OrderSize;
			Element& K = GetEleOrder(Page, BaseSlot + BSDM_DictionariesSuperIndex);
			if (NullElementSetTest(K, NullElementSet)) continue;
			GetEleOrder(BP, 0) |= TargetKeySI;
			GetEleOrder(BP, 1) |= K;
			try { ElementEqualFunction(BP, BB); }
			catch (...) { GetBoolElement(BB) = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(BP, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(BP, 1));
			if (GetBoolElement(BB)) {
				Element& DictSlot = GetEleOrder(Page, BaseSlot + BSDM_Dictionaries);
				if (!NullElementSetTest(DictSlot, NullElementSet)) {
					RetiredBsdmDicts.push_back(Element());
					RetiredBsdmDicts.back() &= DictSlot;
					ZeroElementFunction(EmptyElement, DictSlot);
					Detached++;
				}
			}
		}

		ZeroElementFunction(EmptyElement, BSDMView);
		ReleaseElementFunction(EmptyElement, BB);
		ReleaseElementFunction(EmptyElement, BP);
		ReleaseElementFunction(EmptyElement, TargetKeySI);
		ReleaseElementFunction(EmptyElement, UIntE);
		GetUIntElement(Range) = Detached;
		return true;
	}

	Map FilterApplyAllowLoad(&ElementOrderSet, &UIntSet, FilterApplyAllowLoadFunction);
	Map BootstrapAttachInspireSolutions(&ElementOrderSet, &UIntSet, BootstrapAttachInspireSolutionsFunction);
	Map BootstrapDetachInspireSolutions(&ElementOrderSet, &UIntSet, BootstrapDetachInspireSolutionsFunction);

	// 探测目标超索引挂载于哪个 EES 语境（遍历 SubEES 序，跳过系统 8Bit
	// 子检索器——SI=0 为映射布局非对象检索）。命中输出该语境超索引元素。
	static bool BootstrapProbeContextForSI(Element& TargetSuperIndex, Element& EES,
		Element& ContextSI)
	{
		using namespace EES_Base_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element SelectResult;
		NewUIntElementFunction(EmptyElement, SelectResult);

		unsigned int SubEESNumber = GetEleOrderSize(GetEleOrder(EES,  EESSubEES));
		bool Found = false;

		for (unsigned int midI = 0; midI < SubEESNumber && !Found; midI++) {
			Element& SubEESEntry = GetEleOrder(GetEleOrder(EES,  EESSubEES),  midI);

			if (GetUIntElement(GetEleOrder(SubEESEntry,  SubEESSuperIndex)) == 0) {
				continue;
			}

			Element SearcherEle;
			SearcherEle |= GetEleOrder(SubEESEntry,  SubEESEle);

			GetEleOrder(ParaPair,  0) |= TargetSuperIndex;
			GetEleOrder(ParaPair,  1) |= SearcherEle;
			SelectSuperIndexSubEESFunction(ParaPair, SelectResult);

			ZeroElementFunction(EmptyElement, SearcherEle);

			if (GetUIntElement(SelectResult) != UINT_MAX) {
				CopyElementFunction(GetEleOrder(SubEESEntry,  SubEESSuperIndex), ContextSI);
				Found = true;
			}
		}

		ReleaseElementFunction(EmptyElement, SelectResult);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return Found;
	}

	// 语境参数化解法档案物化：{ContextSI, SolutionSI, EES} → 解释管理器。
	// 槽质性 SI = 解码(SolutionSI) 的段（对象所属知识库偏移）+ 槽码——
	// 与 KRSStartLoadSolution 同构但语境/段均参数化，可装载任意知识库
	// （含自举知识库 0x20000 段）的解法档案。
	static bool BootstrapLoadInspireSolutionSLM(Element& ContextSI, Element& SolutionSI,
		Element& EES, Element& ExplainManager)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		SuperIndexToUIntFunction(SolutionSI, UIntElement);
		unsigned int SolU = GetUIntElement(UIntElement);
		unsigned int KRSOffset = (SolU >= 0x10000u) ? (SolU & 0xFFFF0000u) : 0u;

		Element SuperIndexElement;
		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = KRSOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		Element SolutionIntentionality;
		Element SolutionInformationSI;
		Element SolutionInformationElement;
		Element IntentionalitySI;
		Element IntentionalityElement;
		Element IntentionalityElement1;
		Element StreamElement;

		bool Loaded = false;
		bool Failed = false;

		auto Cleanup = [&]() {
			ZeroElementFunction(EmptyElement, StreamElement);
			ZeroElementFunction(EmptyElement, IntentionalityElement1);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, IntentionalitySI);
			ZeroElementFunction(EmptyElement, SolutionInformationElement);
			ZeroElementFunction(EmptyElement, SolutionInformationSI);
			ZeroElementFunction(EmptyElement, SolutionIntentionality);
			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			ReleaseElementFunction(EmptyElement, CannedDataSuperIndex);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
		};

		try {
			// 解法档案对象。
			GetEleOrder(ParaOrder,  0) |= ContextSI;
			GetEleOrder(ParaOrder,  1) |= SolutionSI;
			GetEleOrder(ParaOrder,  2) |= EES;
			ReadElementEnvironmentSearcherFunction(ParaOrder, SolutionIntentionality);
			if (!IntentionalityObjectSetTest(SolutionIntentionality, IntentionalityObjectSet)) {
				Failed = true;
			}

			if (!Failed) {
				// SolutionInformationManager 槽 → 信息对象 SI。
				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = KRSOffset + IntentionalitySuperIndex::SolutionInformationManager;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
				GetEleOrder(ParaPair,  0) |= SuperIndexElement;
				GetEleOrder(ParaPair,  1) |= SolutionIntentionality;
				SelectIntentionalityObjectFunction(ParaPair, UIntElement);
				if (GetUIntElement(UIntElement) == UINT_MAX) {
					Failed = true;
				}
				else {
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) |= SolutionIntentionality;
					ReadIntentionalityObjectFunction(ParaPair, SolutionInformationSI);
				}
			}
			ZeroElementFunction(EmptyElement, SolutionIntentionality);

			if (!Failed) {
				// 信息对象。
				GetEleOrder(ParaOrder,  0) |= ContextSI;
				GetEleOrder(ParaOrder,  1) |= SolutionInformationSI;
				GetEleOrder(ParaOrder,  2) |= EES;
				ReadElementEnvironmentSearcherFunction(ParaOrder, SolutionInformationElement);
				if (!IntentionalityObjectSetTest(SolutionInformationElement, IntentionalityObjectSet)) {
					Failed = true;
				}
			}
			ZeroElementFunction(EmptyElement, SolutionInformationSI);

			if (!Failed) {
				unsigned int MapSuperIndex[2] = {
					IntentionalitySuperIndex::SBRQAFM,
					IntentionalitySuperIndex::SARQAFM
				};
				unsigned int MapIndex[2] = {
					SL_FirstMap,
					SL_SecoundMap
				};
				unsigned int MISuperIndex[4] = {
					IntentionalitySuperIndex::QAFMSMI,
					IntentionalitySuperIndex::QAFMSNSI,
					IntentionalitySuperIndex::QAFMSILI,
					IntentionalitySuperIndex::QAFMSDI
				};
				Map* MIMap[4] = {
					&DataConstructSolutionLanguageNodeOrderMapInformation,
					&DataConstructSolutionLanguageNodeOrderState,
					&DataConstructSolutionLanguageNodeOrderInsideLink,
					&DataConstructSolutionLanguageNodeOrderDomainParameter
				};
				unsigned int MISuperIndex1[4] = {
					IntentionalitySuperIndex::SRPI,
					IntentionalitySuperIndex::SLIPI,
					IntentionalitySuperIndex::SLOPI,
					IntentionalitySuperIndex::SRCI
				};
				unsigned int MIIndex[4] = {
					SL_MapParameter,
					SL_LoginInformation,
					SL_LogoutInformation,
					SL_MPContext
				};
				Map* MIMap1[4] = {
					&DataConstructSolutionLanguageParameterDictionaries,
					&DataConstructLoginOutInformationDictionaries,
					&DataConstructLoginOutInformationDictionaries,
					&DataConstructSolutionLanguageContextDictionaries
				};

				// SBRQAFM/SARQAFM 两张图的 QAFMS* 四件套物化。
				for (unsigned int midM = 0; midM < 2 && !Failed; midM++) {
					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = KRSOffset + MapSuperIndex[midM];
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
					GetEleOrder(ParaPair,  0) |= SuperIndexElement;
					GetEleOrder(ParaPair,  1) |= SolutionInformationElement;
					SelectIntentionalityObjectFunction(ParaPair, UIntElement);
					if (GetUIntElement(UIntElement) == UINT_MAX) {
						Failed = true;
						break;
					}
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) |= SolutionInformationElement;
					ReadIntentionalityObjectFunction(ParaPair, IntentionalitySI);

					GetEleOrder(ParaOrder,  0) |= ContextSI;
					GetEleOrder(ParaOrder,  1) |= IntentionalitySI;
					GetEleOrder(ParaOrder,  2) |= EES;
					ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);
					if (!IntentionalityObjectSetTest(IntentionalityElement, IntentionalityObjectSet)) {
						Failed = true;
						break;
					}
					ZeroElementFunction(EmptyElement, IntentionalitySI);

					for (unsigned int midI = 0; midI < 4; midI++) {
						ReleaseElementFunction(EmptyElement, SuperIndexElement);
						GetUIntElement(UIntElement) = KRSOffset + MISuperIndex[midI];
						UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
						GetEleOrder(ParaPair,  0) |= SuperIndexElement;
						GetEleOrder(ParaPair,  1) |= IntentionalityElement;
						SelectIntentionalityObjectFunction(ParaPair, UIntElement);
						if (GetUIntElement(UIntElement) == UINT_MAX) {
							Failed = true;
							break;
						}
						GetEleOrder(ParaPair,  0) |= UIntElement;
						GetEleOrder(ParaPair,  1) |= IntentionalityElement;
						ReadIntentionalityObjectFunction(ParaPair, IntentionalitySI);

						GetEleOrder(ParaOrder,  0) |= ContextSI;
						GetEleOrder(ParaOrder,  1) |= IntentionalitySI;
						GetEleOrder(ParaOrder,  2) |= EES;
						ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement1);
						ZeroElementFunction(EmptyElement, IntentionalitySI);
						if (!IntentionalityObjectSetTest(IntentionalityElement1, IntentionalityObjectSet)) {
							Failed = true;
							break;
						}

						ReleaseElementFunction(EmptyElement, SuperIndexElement);
						GetUIntElement(UIntElement) = KRSOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
						GetEleOrder(ParaPair,  0) |= SuperIndexElement;
						GetEleOrder(ParaPair,  1) |= IntentionalityElement1;
						SelectIntentionalityObjectFunction(ParaPair, UIntElement);
						if (GetUIntElement(UIntElement) == UINT_MAX) {
							Failed = true;
							break;
						}
						GetEleOrder(ParaPair,  0) |= UIntElement;
						GetEleOrder(ParaPair,  1) |= IntentionalityElement1;
						ReadIntentionalityObjectFunction(ParaPair, StreamElement);

						MIMap[midI]->MapActive(StreamElement,
							GetEleOrder(ExplainManager,  MapIndex[midM]));
						ZeroElementFunction(EmptyElement, StreamElement);
						ZeroElementFunction(EmptyElement, IntentionalityElement1);
					}
					ZeroElementFunction(EmptyElement, IntentionalityElement);
				}

				// SRPI/SLIPI/SLOPI/SRCI 参数字典物化。
				for (unsigned int midI = 0; midI < 4 && !Failed; midI++) {
					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = KRSOffset + MISuperIndex1[midI];
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
					GetEleOrder(ParaPair,  0) |= SuperIndexElement;
					GetEleOrder(ParaPair,  1) |= SolutionInformationElement;
					SelectIntentionalityObjectFunction(ParaPair, UIntElement);
					if (GetUIntElement(UIntElement) == UINT_MAX) {
						Failed = true;
						break;
					}
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) |= SolutionInformationElement;
					ReadIntentionalityObjectFunction(ParaPair, IntentionalitySI);

					GetEleOrder(ParaOrder,  0) |= ContextSI;
					GetEleOrder(ParaOrder,  1) |= IntentionalitySI;
					GetEleOrder(ParaOrder,  2) |= EES;
					ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement1);
					ZeroElementFunction(EmptyElement, IntentionalitySI);
					if (!IntentionalityObjectSetTest(IntentionalityElement1, IntentionalityObjectSet)) {
						Failed = true;
						break;
					}

					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = KRSOffset + IntentionalitySuperIndex::CannedData;
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
					GetEleOrder(ParaPair,  0) |= SuperIndexElement;
					GetEleOrder(ParaPair,  1) |= IntentionalityElement1;
					SelectIntentionalityObjectFunction(ParaPair, UIntElement);
					if (GetUIntElement(UIntElement) == UINT_MAX) {
						Failed = true;
						break;
					}
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) |= IntentionalityElement1;
					ReadIntentionalityObjectFunction(ParaPair, StreamElement);

					MIMap1[midI]->MapActive(StreamElement,
						GetEleOrder(ExplainManager,  MIIndex[midI]));
					ZeroElementFunction(EmptyElement, StreamElement);
					ZeroElementFunction(EmptyElement, IntentionalityElement1);
				}
				ZeroElementFunction(EmptyElement, SolutionInformationElement);

				if (!Failed) {
					Loaded = true;
				}
			}
		}
		catch (...) {
			Cleanup();
			throw;
		}

		Cleanup();
		return Loaded;
	}

	// 未绑定参数（绑定计数=0）补默认值：BaseInformation → Information
	// （已绑定的保持匹配期值——这就是"专属工厂不做二次加工参数"）。
	static void BootstrapFillUnboundParameterInformation(Element& Dictionaries,
		Element& BindNumber)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationTypeName;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  SLPD_Parameter),  SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  SLPD_Parameter),  SLPD_PageSize));

		for (unsigned int midI = 0; midI < End; midI++) {
			Element& Entry = GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries,  SLPD_Order),  midI / PageSize), 
				(midI % PageSize) * SLPD_OrderSize);

			if (GetUIntElement(GetEleOrder(Entry,  SLPD_BIType)) == Empty_Type) {
				continue;
			}
			if (!NullElementSetTest(BindNumber, NullElementSet) &&
				GetUIntElement(GetEleOrder(BindNumber,  midI)) != 0) {
				continue;
			}
			if (NullElementSetTest(GetEleOrder(Entry,  SLPD_Information), NullElementSet)) {
				CopyElementFunction(GetEleOrder(Entry,  SLPD_BaseInformation),
					GetEleOrder(Entry,  SLPD_Information));
			}
			else {
				// SolutionFactory.cpp:ReadParamBaseInformation 从 SLPD_BaseInformation 取运行期项键；
				// SMRP 匹配期绑定的父槽键落在 SLPD_Information，必须同步回 SLPD_BaseInformation，
				// 并改为 Common_Type 防止子解法退出时 Logout 删除父调用方的共享槽。
				Element& InfoE = GetEleOrder(Entry,  SLPD_Information);
				Element& BaseSlot = GetEleOrder(Entry,  SLPD_BaseInformation);
				if (InfoE.KeySpace != nullptr && InfoE.Size > 0) {
					ReleaseElementFunction(EmptyElement, BaseSlot);
					BaseSlot.Size = InfoE.Size;
					BaseSlot.KeySpace = new char[InfoE.Size];
					memcpy(BaseSlot.KeySpace, InfoE.KeySpace, InfoE.Size);
					Element& StSlot = GetEleOrder(Entry,  SLPD_LoginOutState);
					if (StSlot.KeySpace != nullptr && StSlot.Size >= sizeof(unsigned int)) {
						GetUIntElement(StSlot) = DomainInformationLoginoutTypeName::Common_Type;
					}
				}
			}
		}
	}

	// 上下文字典按参数名映射语境：自举保留参数（引擎/BSDM/ACM/主循环键/
	// 循环解法等）驻留专用语境 0xFF00（与 BSDM/引擎同语境，值即键的参数
	// 传递语义下互不冲突）；系统引用参数（CoreKRSD/EES）驻留系统语境
	// SI(0)。ParameterDictionaries 提供参数名（SLCD 条目与 SLPD 平行）。
	static void BootstrapFillInspireContextDictionaries(Element& ParameterDictionaries,
		Element& Dictionaries)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationTypeName;

		// 全部参数语境统一填 Inspire 固定语境 SI(0xFF00)。
		// 系统语境是 8Bit SubEES（按键首字节索引）——SI 元素首字节恒 0，
		// 不同 SI 键在系统语境不可区分，参数叶子 {语境,键} 必须落在
		// SuperIndexSubEES 语境（全元素比较）。
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element InspireContextSI;
		GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntElement, InspireContextSI);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
			ParameterDictionaries,  SLPD_Parameter),  SLPD_PageSize));
		unsigned int PDEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			ParameterDictionaries,  SLPD_Parameter),  SLPD_End));

		if (PageSize == 0) {
			ReleaseElementFunction(EmptyElement, InspireContextSI);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return;
		}
		Element& PDOrder = GetEleOrder(ParameterDictionaries, SLPD_Order);
		if (PDOrder.KeySpace == nullptr || !ElementOrderSetTest(PDOrder, ElementOrderSet)) {
			ReleaseElementFunction(EmptyElement, InspireContextSI);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return;
		}
		unsigned int PDPages = GetEleOrderSize(PDOrder);

		for (unsigned int midI = 0; midI < PDEnd; midI++) {
			if (midI / PageSize >= PDPages) break;
			Element& Page = GetEleOrder(PDOrder, midI / PageSize);
			unsigned int RowOff = (midI % PageSize) * SLPD_OrderSize;
			if (Page.KeySpace == nullptr || !ElementOrderSetTest(Page, ElementOrderSet) ||
				GetEleOrderSize(Page) <= RowOff) continue;
			Element& Row = GetEleOrder(Page, RowOff);
			if (Row.KeySpace == nullptr || !ElementOrderSetTest(Row, ElementOrderSet) ||
				GetEleOrderSize(Row) <= SLPD_ContextInformation) continue;
			Element& ContextInformation = GetEleOrder(Row, SLPD_ContextInformation);

			if (NullElementSetTest(ContextInformation, NullElementSet)) {
				continue;
			}

			GetEleOrder(ParaPair,  0) |= ContextInformation;
			GetEleOrder(ParaPair,  1) |= Dictionaries;
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				continue;
			}

			// Context-assigned entries (ContextInherit/ContextAssign) are
			// authoritative; this pass only fills entries still unassigned.
			{
				GetEleOrder(ParaOrder,  0) |= UIntElement;
				GetEleOrder(ParaOrder,  1) |= Dictionaries;
				// Read returns a view of the entry SI slot.
				Element CurSI;
				ReadSolutionLanguageContextDictionariesFunction(
					ParaOrder, CurSI);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
				bool Assigned = !NullElementSetTest(CurSI, NullElementSet);
				ZeroElementFunction(EmptyElement, CurSI);
				if (Assigned) {
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
					continue;
				}
			}

			Element Copy;
			CopyElementFunction(InspireContextSI, Copy);
			GetEleOrder(ParaOrder,  1) &= Copy;
			PutSolutionLanguageContextDictionariesFunction(ParaOrder, Dictionaries);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
		}

		ReleaseElementFunction(EmptyElement, InspireContextSI);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);
	}

	// 专属解决方案工厂装配 + 登录系统解决方案管理：
	// {节点地址(可空), 解法SI, 匹配包(SMRP/解释管理器/空), 引擎, 地址生成器}
	// → 物化解释管理器 → 工厂装配（不做二次加工参数）→
	// Solution{RemoveNode={节点地址}(仅匹配路径), AddNode=特殊图新节点}
	// → LoginKRSSolutionManager(引擎槽)。
	static void DeepCopyElement(Element& Src, Element& Dst);
	// 可读性探针：登录/登出键是 SF 语境字典槽的视图，槽被释放后 KeySpace
	// 仍指向旧地址（描述符完好但内存不可读）——深拷贝前必须 VirtualQuery 验证，
	// 否则 DeepCopyElement 在 +0x23 直接 AV（被线程级 SEH 吞掉 → 构建静默失败）。
	static bool BsReadable(const void* P, unsigned long long N)
	{
		if (P == nullptr) return N == 0;
		if (N == 0) return true;
		const char* Cur = (const char*)P;
		unsigned long long Left = N;
		for (int I = 0; I < 64 && Left > 0; I++) {
			MEMORY_BASIC_INFORMATION MBI;
			if (VirtualQuery(Cur, &MBI, sizeof(MBI)) == 0) return false;
			if (MBI.State != MEM_COMMIT) return false;
			if ((MBI.Protect & PAGE_NOACCESS) || (MBI.Protect & PAGE_GUARD)) return false;
			unsigned long long Avail = (unsigned long long)MBI.RegionSize -
				(unsigned long long)(Cur - (const char*)MBI.BaseAddress);
			if (Avail == 0) return false;
			if (Avail >= Left) return true;
			Left -= Avail;
			Cur += Avail;
		}
		return Left == 0;
	}
	// 深拷贝 SEH 壳（函数内含 C++ 对象，不能内联 __try）。
	__declspec(noinline) static bool BsDeepCopyGuarded(Element& Src, Element& Dst)
	{
		__try { return DeepCopyElementFunction(Src, Dst); }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	// SLM 专用深拷贝壳：内部走本文件的 DeepCopyElement（叶子按值复制），
	// 而不是框架的 DeepCopyElementFunction（叶子只 CopyElementFunction，
	// 会让 UInt/Bool 叶子的 KeySpace 与源共享）。共享叶子在源被
	// ZeroElement/Release 之后变成 -1 或悬垂，随后 BootstrapBuildKeyedSolution
	// 的 TailPopElementOrder 取尾节点即 [GV] av=addr=FFFFFFFFFFFFFFFF。
	__declspec(noinline) static bool BsSlmDeepCopy(Element& Src, Element& Dst)
	{
		// 一律走框架的 DeepCopyElementFunction：它比本文件的 DeepCopyElement
		// 多一道 SafeOrderChildrenPlausible(Src) 子指针可解性校验，是防 AV
		// 的关键。本文件那份没有这道校验，遇到坏槽直接 AV —— 被 SEH 捕获后
		// 表现为深拷贝失败（[PQcand] dc=0），候选 SLM 拿不到，
		// post 退回 InspireTaskPost 模板 (0,1)。
		//
		// 叶子"值复制"的需求由 BsSlmRebindLeafBuffers 在拷贝完成后补齐
		// （只对有独立缓冲的叶子重开缓冲，不动结构）。
		__try {
			return DeepCopyElementFunction(Src, Dst);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	// 键控构建的语境项播种：字典/路由/heal 构建的 SLM 不经
	// task.register 的 InitSandboxCommonVars——Common 字面量项
	// （CalcInitIntA 等）缺失会让节点 PD 构造 Get 空项无限重试
	// （ConstantLoginUInt 卡点实证）。按 SLPD Common 参数名=值
	// 幂等播种，判据与 InitSandboxCommonVarsInner 同构。
	static bool BsTreeHasElement(Element& Ele, Element& Aim)
	{
		if (Aim.KeySpace == nullptr || Aim.Size == 0) return false;
		if (Ele.Size == 0) {
			if (!ElementOrderSetTest(Ele, ElementOrderSet) ||
				GetEleOrderSize(Ele) < 2) return false;
			Element& Leaf = GetEleOrder(Ele,  1);
			if (Leaf.KeySpace == nullptr || Leaf.Size == 0) return false;
			if (Leaf.Size == Aim.Size &&
				memcmp(Leaf.KeySpace, Aim.KeySpace, Aim.Size) == 0) return true;
			bool Eq = false;
			try {
				Element Pair2, BoolE;
				NewOrderedPairFunction(EmptyElement, Pair2);
				NewBoolElementFunction(EmptyElement, BoolE);
				GetEleOrder(Pair2,  0) |= Leaf;
				GetEleOrder(Pair2,  1) |= Aim;
				ElementEqualFunction(Pair2, BoolE);
				Eq = GetBoolElement(BoolE);
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair2,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair2,  1));
				ReleaseElementFunction(EmptyElement, Pair2);
				ReleaseElementFunction(EmptyElement, BoolE);
			}
			catch (...) { Eq = false; }
			return Eq;
		}
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			for (unsigned int I = 0; I < GetEleOrderSize(Ele); I++) {
				if (BsTreeHasElement(GetEleOrder(Ele,  I), Aim)) return true;
			}
		}
		return false;
	}

	bool BootstrapInspireSemSeedKeyItem(Element& Eng, Element& KeyEl);

	// SEH 壳：EES 读探针途中撞悬空序页会抛硬件 AV（0xC0000005，
	// catch(...) 捕不到）——按"该项播种失败"收敛，单参数失败不
	// 击穿构建。
	__declspec(noinline) static bool BsSemSeedKeyGuarded(
		Element& Eng, Element& KeyEl)
	{
		__try { return BootstrapInspireSemSeedKeyItem(Eng, KeyEl); }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	// 未构造 Login 运行期变量预登记：按常量规则，Login 变量（如 Result1 String Result1 Login）
	// 的基础信息仅用于生成语境注册键，不应被 SolutionLoginOut 当作常量字面量写入值槽。
	// 若键尚未注册则预先建项并置 {null, null} 空序偶占位（既避免 PD 构造 empty-get，
	// 又在变量转储中呈现为 0B 待构造态，待运行期 NewUIntElement 等原语真正构造与释放）。
	static bool BootstrapSeedUninitLoginKeyItem(Element& Eng, Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr || KeyEl.Size == 0) return false;
		using namespace KRSPollingDrivenZero_Struct;
		Element& EES = GetEleOrder(Eng, KRSPDZ_EES);
		if (NullElementSetTest(EES, NullElementSet) ||
			!ElementOrderSetTest(EES, ElementOrderSet) ||
			GetEleOrderSize(EES) < 2) return false;
		Element CU, CtxSI;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxSI);
		ReleaseElementFunction(EmptyElement, CU);
		Element KeyC;
		DeepCopyElement(KeyEl, KeyC);
		bool Have = false;
		try {
			Element PD0, PU0, PV;
			NewUIntElementFunction(EmptyElement, PU0);
			GetUIntElement(PU0) = 3;
			UIntNewElementOrderFunction(PU0, PD0);
			ReleaseElementFunction(EmptyElement, PU0);
			GetEleOrder(PD0, 0) |= CtxSI;
			GetEleOrder(PD0, 1) |= KeyC;
			GetEleOrder(PD0, 2) |= EES;
			try { Have = ReadElementEnvironmentSearcherFunction(PD0, PV) && PV.KeySpace != nullptr && PV.Size > 0; }
			catch (...) { Have = false; }
			ZeroElementFunction(EmptyElement, PV);
			ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 2));
			ReleaseElementFunction(EmptyElement, PD0);
		}
		catch (...) { Have = false; }
		if (!Have) {
			try {
				Element Pair3;
				NewOrderedPairFunction(EmptyElement, Pair3);
				GetEleOrder(Pair3, 0) |= CtxSI;
				GetEleOrder(Pair3, 1) |= KeyC;
				bool Logged = false;
				try { Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES); }
				catch (...) { Logged = true; }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 1));
				ReleaseElementFunction(EmptyElement, Pair3);
				if (Logged) {
					Element PutDom, PU2, EmptySlot;
					NewUIntElementFunction(EmptyElement, PU2);
					GetUIntElement(PU2) = 3;
					UIntNewElementOrderFunction(PU2, PutDom);
					ReleaseElementFunction(EmptyElement, PU2);
					GetEleOrder(PutDom, 0) |= CtxSI;
					GetEleOrder(PutDom, 1) |= KeyC;
					NewOrderedPairFunction(EmptyElement, EmptySlot);
					GetEleOrder(PutDom, 2) &= EmptySlot;
					PutElementEnvironmentSearcherFunction(PutDom, EES);
					Have = true;
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
					ReleaseElementFunction(EmptyElement, PutDom);
				}
			}
			catch (...) {}
		}
		ReleaseElementFunction(EmptyElement, KeyC);
		ReleaseElementFunction(EmptyElement, CtxSI);
		return Have;
	}

	__declspec(noinline) static bool BsSeedUninitLoginGuarded(
		Element& Eng, Element& KeyEl)
	{
		__try { return BootstrapSeedUninitLoginKeyItem(Eng, KeyEl); }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	static void BootstrapSeedCommonLiteralItems(Element& Eng, Element& SLM)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationLoginoutTypeName;
		using namespace DomainInformationTypeName;
		try {
			if (SLM.KeySpace == nullptr || !ElementOrderSetTest(SLM, ElementOrderSet) ||
				GetEleOrderSize(SLM) <= SL_MapParameter) return;
			Element& MP = GetEleOrder(SLM,  SL_MapParameter);
			if (MP.KeySpace == nullptr || !ElementOrderSetTest(MP, ElementOrderSet) ||
				GetEleOrderSize(MP) <= SLPD_Parameter) return;
			Element& PD = GetEleOrder(MP,  SLPD_Parameter);
			if (PD.KeySpace == nullptr || !ElementOrderSetTest(PD, ElementOrderSet) ||
				GetEleOrderSize(PD) <= SLPD_End) return;
			Element& OrdE = GetEleOrder(MP,  SLPD_Order);
			if (OrdE.KeySpace == nullptr || !ElementOrderSetTest(OrdE, ElementOrderSet)) return;
			if (GetEleOrder(PD, SLPD_End).KeySpace == nullptr ||
				GetEleOrder(PD, SLPD_PageSize).KeySpace == nullptr) return;
			unsigned int End = GetUIntElement(GetEleOrder(PD,  SLPD_End));
			unsigned int Page = GetUIntElement(GetEleOrder(PD,  SLPD_PageSize));
			if (Page == 0 || End == 0) return;
			unsigned int OrdPages = GetEleOrderSize(OrdE);
			for (unsigned int I = 0; I < End; I++) {
				if (I / Page >= OrdPages) break;
				Element& E = GetEleOrder(OrdE,  I / Page);
				unsigned int O = (I % Page) * SLPD_OrderSize;
				if (E.KeySpace == nullptr || !ElementOrderSetTest(E, ElementOrderSet) ||
					GetEleOrderSize(E) <= O) continue;
				Element& Row = GetEleOrder(E,  O);
				if (Row.KeySpace == nullptr || !ElementOrderSetTest(Row, ElementOrderSet) ||
					GetEleOrderSize(Row) <= SLPD_LoginOutState) continue;
				Element& StateE = GetEleOrder(Row,  SLPD_LoginOutState);
				Element& NameE = GetEleOrder(Row,  SLPD_ParameterName);
				Element& BITypeE = GetEleOrder(Row,  SLPD_BIType);
				Element& BaseE = GetEleOrder(Row,  SLPD_BaseInformation);
				{
					char NM[64] = { 0 };
					if (NameE.KeySpace != nullptr && NameE.Size > 0) {
						unsigned int NL = (NameE.Size - 1) < 63 ? (NameE.Size - 1) : 63;
						memcpy(NM, NameE.KeySpace, NL);
					}
					unsigned int ST9 = 0, TY9 = 0;
					if (StateE.KeySpace != nullptr && StateE.Size >= sizeof(unsigned int))
						ST9 = GetUIntElement(StateE);
					if (BITypeE.KeySpace != nullptr && BITypeE.Size >= sizeof(unsigned int))
						TY9 = GetUIntElement(BITypeE);
					SvcDiagF("[SCL] i=%u n=%s st=%u ty=%u bsz=%u\n",
						I, NM, ST9, TY9, BaseE.Size);
					fflush(stderr);
				}
				if (StateE.KeySpace == nullptr ||
					StateE.Size < sizeof(unsigned int)) continue;
				unsigned int RowSt = GetUIntElement(StateE);
				if (NameE.KeySpace == nullptr || NameE.Size == 0) continue;
				if (BaseE.KeySpace == nullptr || BaseE.Size == 0) continue;
				bool IsSI = (BITypeE.KeySpace != nullptr &&
					BITypeE.Size >= sizeof(unsigned int) &&
					GetUIntElement(BITypeE) == SuperIndex_Type);
				if (IsSI) continue;
				if (RowSt == Login_Type) {
					unsigned int RowTy = (BITypeE.KeySpace != nullptr &&
						BITypeE.Size >= sizeof(unsigned int))
						? GetUIntElement(BITypeE) : 999u;
					bool SelfNamedStr = (RowTy == String_Type &&
						NameE.Size == BaseE.Size &&
						memcmp(NameE.KeySpace, BaseE.KeySpace, NameE.Size) == 0);
					if (SelfNamedStr || RowTy == Empty_Type) {
						BsSeedUninitLoginGuarded(Eng, BaseE);
					}
					continue;
				}
				if (RowSt != Common_Type) continue;
				unsigned int KU = 0;
				try {
					Element U;
					NewUIntElementFunction(EmptyElement, U);
					SuperIndexToUIntFunction(BaseE, U);
					KU = GetUIntElement(U);
					ReleaseElementFunction(EmptyElement, U);
				}
				catch (...) { KU = 0; }
				if (KU == BootstrapInspireContext::DictionariesManagerSI ||
					KU == BootstrapInspireContext::KRSPDZSI ||
					KU == BootstrapInspireContext::AddressCreaterSI) continue;
				bool InFM = false;
				try {
					InFM = BsTreeHasElement(GetEleOrder(SLM,  SL_FirstMap), NameE) ||
						BsTreeHasElement(GetEleOrder(SLM,  SL_FirstMap), BaseE);
				}
				catch (...) { InFM = false; }
				{
					char NM2[64] = { 0 };
					if (NameE.KeySpace != nullptr && NameE.Size > 0) {
						unsigned int NL2 = (NameE.Size - 1) < 63 ? (NameE.Size - 1) : 63;
						memcpy(NM2, NameE.KeySpace, NL2);
					}
					SvcDiagF("[SCL] seed-cand n=%s inFM=%d ku=%u\n",
						NM2, (int)InFM, KU);
					fflush(stderr);
				}
				if (InFM) continue;
				BsSemSeedKeyGuarded(Eng, BaseE);
			}
		}
		catch (...) {}
	}
	// 全量兜底：播种整体异常收敛为"不播种"——构建照常进行。
	__declspec(noinline) static void BsSeedCommonLitGuarded(
		Element& Eng, Element& SLM)
	{
		__try { BootstrapSeedCommonLiteralItems(Eng, SLM); }
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	// 路由构建路径（!UseSMRP）父子节点参数继承：
	// 父占位节点（NodeAddress）的 DomainTree/RangeTree 携带调用方已绑定的运行期语境键：
	//   · 图2 部署形态（SolutionFactory 产出）：{ CtxSI(0xFE,0x01), EES_Key }
	//   · 顶层投递 spec 形态（PostInspire 写回）：{ EES_Key, ParamName }
	// 子方案图1（SL_FirstMap）对应节点的参数树叶携带子方案参数名 { *, ParamName }。
	// 逐叶同构对齐后，将子方案 SF_ParameterDictionaries 对应参数行的 SLPD_BaseInformation
	// 与 SLPD_Information 重绑到父节点 EES_Key，并置 Common_Type（由调用方持有生命周期，
	// 避免子方案 Login 重置或 Logout 销毁调用方输出槽）。
	static void BsBindTreeLeavesToParamDict(Element& SpecTree, Element& ActTree,
		Element& ParamDict)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		const bool SpecLeaf = (SpecTree.KeySpace != nullptr && SpecTree.Size == 0 &&
			BsReadable(SpecTree.KeySpace, 2 * sizeof(Element)));
		const bool ActLeaf = (ActTree.KeySpace != nullptr && ActTree.Size == 0 &&
			BsReadable(ActTree.KeySpace, 2 * sizeof(Element)));
		if (SpecLeaf && !ActLeaf && ActTree.KeySpace != nullptr &&
			ElementOrderSetTest(ActTree, ElementOrderSet) && GetEleOrderSize(ActTree) == 1) {
			BsBindTreeLeavesToParamDict(SpecTree, GetEleOrder(ActTree, 0), ParamDict);
			return;
		}
		if (!SpecLeaf && ActLeaf && SpecTree.KeySpace != nullptr &&
			ElementOrderSetTest(SpecTree, ElementOrderSet) && GetEleOrderSize(SpecTree) == 1) {
			BsBindTreeLeavesToParamDict(GetEleOrder(SpecTree, 0), ActTree, ParamDict);
			return;
		}
		if (SpecLeaf && ActLeaf) {
			Element* SL = (Element*)SpecTree.KeySpace;
			Element* AL = (Element*)ActTree.KeySpace;
			Element& ParamName = SL[1];
			if (ParamName.KeySpace == nullptr || ParamName.Size == 0) return;

			Element Pair, IdxE;
			NewOrderedPairFunction(EmptyElement, Pair);
			NewUIntElementFunction(EmptyElement, IdxE);
			GetUIntElement(IdxE) = UINT_MAX;
			GetEleOrder(Pair, 0) |= ParamName;
			GetEleOrder(Pair, 1) |= ParamDict;
			try { SelectSolutionLanguageParameterDictionariesFunction(Pair, IdxE); }
			catch (...) { GetUIntElement(IdxE) = UINT_MAX; }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			ReleaseElementFunction(EmptyElement, Pair);

			unsigned int Idx = GetUIntElement(IdxE);
			ReleaseElementFunction(EmptyElement, IdxE);
			if (Idx == UINT_MAX) return;

			Element& PD = GetEleOrder(ParamDict, SLPD_Parameter);
			unsigned int PageSize = GetUIntElement(GetEleOrder(PD, SLPD_PageSize));
			unsigned int End = GetUIntElement(GetEleOrder(PD, SLPD_End));
			if (PageSize == 0 || Idx >= End) return;
			Element& Page = GetEleOrder(GetEleOrder(ParamDict, SLPD_Order), Idx / PageSize);
			if (Page.KeySpace == nullptr || !ElementOrderSetTest(Page, ElementOrderSet)) return;
			unsigned int RowOff = (Idx % PageSize) * SLPD_OrderSize;
			if (GetEleOrderSize(Page) <= RowOff) return;
			Element& Row = GetEleOrder(Page, RowOff);
			if (Row.KeySpace == nullptr || !ElementOrderSetTest(Row, ElementOrderSet) ||
				GetEleOrderSize(Row) <= SLPD_Information) return;

			Element& BaseSlot = GetEleOrder(Row, SLPD_BaseInformation);
			Element CtxU, Ctx0xFF00;
			NewUIntElementFunction(EmptyElement, CtxU);
			GetUIntElement(CtxU) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(CtxU, Ctx0xFF00);
			ReleaseElementFunction(EmptyElement, CtxU);
			const bool AL0IsCtx0xFF00 = (AL[0].KeySpace != nullptr &&
				Ctx0xFF00.KeySpace != nullptr &&
				AL[0].Size == Ctx0xFF00.Size &&
				memcmp(AL[0].KeySpace, Ctx0xFF00.KeySpace, Ctx0xFF00.Size) == 0);
			const bool RowBaseIsCtx0xFF00 = (BaseSlot.KeySpace != nullptr &&
				Ctx0xFF00.KeySpace != nullptr &&
				BaseSlot.Size == Ctx0xFF00.Size &&
				memcmp(BaseSlot.KeySpace, Ctx0xFF00.KeySpace, Ctx0xFF00.Size) == 0 &&
				AL[1].KeySpace != nullptr &&
				AL[1].Size == ParamName.Size &&
				memcmp(AL[1].KeySpace, ParamName.KeySpace, ParamName.Size) == 0);
			ReleaseElementFunction(EmptyElement, Ctx0xFF00);
			const bool IsDeployedCtxLeaf = (AL0IsCtx0xFF00 && !RowBaseIsCtx0xFF00 &&
				AL[1].KeySpace != nullptr && AL[1].Size > 0);
			Element& BoundKey = IsDeployedCtxLeaf ? AL[1]
				: ((AL[0].KeySpace != nullptr && AL[0].Size > 0) ? AL[0] : AL[1]);
			if (BoundKey.KeySpace == nullptr || BoundKey.Size == 0 ||
				!BsReadable(BoundKey.KeySpace, BoundKey.Size)) return;

			Element& InfoSlot = GetEleOrder(Row, SLPD_Information);
			if (InfoSlot.KeySpace == BaseSlot.KeySpace) {
				ZeroElementFunction(EmptyElement, InfoSlot);
			}
			if (BaseSlot.KeySpace != BoundKey.KeySpace) {
				ReleaseElementFunction(EmptyElement, BaseSlot);
				BaseSlot.Size = BoundKey.Size;
				BaseSlot.KeySpace = new char[BoundKey.Size];
				memcpy(BaseSlot.KeySpace, BoundKey.KeySpace, BoundKey.Size);
			}

			if (InfoSlot.KeySpace != BoundKey.KeySpace) {
				ReleaseElementFunction(EmptyElement, InfoSlot);
				InfoSlot.Size = BoundKey.Size;
				InfoSlot.KeySpace = new char[BoundKey.Size];
				memcpy(InfoSlot.KeySpace, BoundKey.KeySpace, BoundKey.Size);
			}

			Element& StateSlot = GetEleOrder(Row, SLPD_LoginOutState);
			if (StateSlot.KeySpace != nullptr && StateSlot.Size >= sizeof(unsigned int)) {
				GetUIntElement(StateSlot) = DomainInformationLoginoutTypeName::Common_Type;
			}
			if (SvcDiagFOn()) {
				unsigned int KU = (BoundKey.Size == sizeof(unsigned int)) ? *(const unsigned int*)BoundKey.KeySpace : 0xFFFFu;
				fprintf(stderr, "[BIND] p=%.*s idx=%u ctx=%d ksz=%u ku=%u%c",
					(int)(ParamName.Size > 0 ? ParamName.Size - 1 : 0),
					(const char*)ParamName.KeySpace, Idx, IsDeployedCtxLeaf ? 1 : 0,
					(unsigned)BoundKey.Size, KU, 10);
				fflush(stderr);
			}
			return;
		}
		if (!SpecLeaf && !ActLeaf &&
			SpecTree.KeySpace != nullptr && ActTree.KeySpace != nullptr &&
			ElementOrderSetTest(SpecTree, ElementOrderSet) &&
			ElementOrderSetTest(ActTree, ElementOrderSet)) {
			unsigned int SN = GetEleOrderSize(SpecTree);
			unsigned int AN = GetEleOrderSize(ActTree);
			unsigned int N = SN < AN ? SN : AN;
			for (unsigned int I = 0; I < N; I++) {
				BsBindTreeLeavesToParamDict(
					GetEleOrder(SpecTree, I), GetEleOrder(ActTree, I), ParamDict);
			}
		}
	}

	// CopySolutionLanguageParameterDictionaries / ContextDictionaries 的内部叶子与行序默认浅共享源 SLM 缓冲区；
	// Factory 在 BsBindParentNodeParameters 或 ReleaseSolutionFactoryFunction 时原地改写/释放这些叶子，
	// 会把路由表与 BSDM 缓存 SLM 的参数键释放悬空并将 Login 篡改为 Common，导致变量侧栏读到 0B 空槽。
	// 此处让 Factory 独立深拷贝持有全部行与叶子缓冲区，与源 SLM 彻底解耦。
	static void BsOwnParameterDictionariesLeaves(Element& ParamDict)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		if (NullElementSetTest(ParamDict, NullElementSet) ||
			!ElementOrderSetTest(ParamDict, ElementOrderSet) ||
			GetEleOrderSize(ParamDict) <= SLPD_Order) return;
		Element& PD = GetEleOrder(ParamDict, SLPD_Parameter);
		Element& Ord = GetEleOrder(ParamDict, SLPD_Order);
		if (!ElementOrderSetTest(PD, ElementOrderSet) ||
			!ElementOrderSetTest(Ord, ElementOrderSet)) return;
		unsigned int End = GetUIntElement(GetEleOrder(PD, SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(PD, SLPD_PageSize));
		unsigned int Pages = GetEleOrderSize(Ord);
		if (PageSize == 0) return;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		for (unsigned int I = 0; I < End; I++) {
			unsigned int PI = I / PageSize;
			if (PI >= Pages) break;
			Element& Pg = GetEleOrder(Ord, PI);
			unsigned int Off = (I % PageSize) * SLPD_OrderSize;
			if (!ElementOrderSetTest(Pg, ElementOrderSet) || GetEleOrderSize(Pg) <= Off) continue;
			Element& Row = GetEleOrder(Pg, Off);
			if (Row.KeySpace == nullptr || !ElementOrderSetTest(Row, ElementOrderSet) ||
				GetEleOrderSize(Row) < SLPD_OrderSize) continue;
			Element OwnedRow;
			GetUIntElement(U) = GetEleOrderSize(Row);
			UIntNewElementOrderFunction(U, OwnedRow);
			for (unsigned int S = 0; S < GetEleOrderSize(Row); S++) {
				Element& Src = GetEleOrder(Row, S);
				Element& Dst = GetEleOrder(OwnedRow, S);
				if (Src.KeySpace != nullptr && Src.Size > 0 && BsReadable(Src.KeySpace, Src.Size)) {
					Dst.Size = Src.Size;
					Dst.KeySpace = new char[Src.Size];
					memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
				}
			}
			ZeroElementFunction(EmptyElement, Row);
			Row &= OwnedRow;
		}
		ReleaseElementFunction(EmptyElement, U);
	}

	static void BsOwnContextDictionariesLeaves(Element& CtxDict)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;
		if (NullElementSetTest(CtxDict, NullElementSet) ||
			!ElementOrderSetTest(CtxDict, ElementOrderSet) ||
			GetEleOrderSize(CtxDict) <= SLCD_Order) return;
		Element& Ord = GetEleOrder(CtxDict, SLCD_Order);
		if (!ElementOrderSetTest(Ord, ElementOrderSet)) return;
		unsigned int Pages = GetEleOrderSize(Ord);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		for (unsigned int PI = 0; PI < Pages; PI++) {
			Element& Pg = GetEleOrder(Ord, PI);
			if (Pg.KeySpace == nullptr || !ElementOrderSetTest(Pg, ElementOrderSet) ||
				GetEleOrderSize(Pg) == 0) continue;
			Element OwnedPg;
			GetUIntElement(U) = GetEleOrderSize(Pg);
			UIntNewElementOrderFunction(U, OwnedPg);
			for (unsigned int S = 0; S < GetEleOrderSize(Pg); S++) {
				Element& Src = GetEleOrder(Pg, S);
				Element& Dst = GetEleOrder(OwnedPg, S);
				if (Src.KeySpace != nullptr && Src.Size > 0 && BsReadable(Src.KeySpace, Src.Size)) {
					Dst.Size = Src.Size;
					Dst.KeySpace = new char[Src.Size];
					memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
				}
			}
			ZeroElementFunction(EmptyElement, Pg);
			Pg &= OwnedPg;
		}
		ReleaseElementFunction(EmptyElement, U);
	}

	static void BsBindParentNodeParameters(Element& NodeAddress,
		Element& QuestionFlowMap, Element& SLMView, Element& ParamDict)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;
		if (NullElementSetTest(NodeAddress, NullElementSet) ||
			NodeAddress.KeySpace == nullptr || NodeAddress.Size < sizeof(unsigned int))
			return;
		if (NullElementSetTest(QuestionFlowMap, NullElementSet) ||
			QuestionFlowMap.KeySpace == nullptr) return;
		if (SLMView.KeySpace == nullptr || !ElementOrderSetTest(SLMView, ElementOrderSet) ||
			GetEleOrderSize(SLMView) <= SL_FirstMap) return;
		Element& FMap = GetEleOrder(SLMView, SL_FirstMap);
		if (NullElementSetTest(FMap, NullElementSet) || FMap.KeySpace == nullptr) return;

		Element Pair, ParentNode;
		ElementViewGuard GParent(ParentNode);
		NewOrderedPairFunction(EmptyElement, Pair);
		GetEleOrder(Pair, 0) |= NodeAddress;
		GetEleOrder(Pair, 1) |= QuestionFlowMap;
		try { ReadQuestionFlowMapFunction(Pair, ParentNode); }
		catch (...) { ZeroElementFunction(EmptyElement, ParentNode); }
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		if (NullElementSetTest(ParentNode, NullElementSet) || ParentNode.KeySpace == nullptr) {
			ReleaseElementFunction(EmptyElement, Pair);
			return;
		}

		unsigned int FEnd = 0;
		try {
			Element& P1 = GetEleOrder(FMap, SLNO_Parameter);
			if (P1.KeySpace != nullptr && ElementOrderSetTest(P1, ElementOrderSet) &&
				GetEleOrderSize(P1) > SLNO_End &&
				GetEleOrder(P1, SLNO_End).KeySpace != nullptr)
				FEnd = GetUIntElement(GetEleOrder(P1, SLNO_End));
		}
		catch (...) { FEnd = 0; }
		if (FEnd == 0) {
			ReleaseElementFunction(EmptyElement, Pair);
			return;
		}

		Element IdxE, BoolE;
		NewUIntElementFunction(EmptyElement, IdxE);
		NewBoolElementFunction(EmptyElement, BoolE);
		for (unsigned int FI = 0; FI < FEnd; FI++) {
			Element FNode;
			ElementViewGuard GFNode(FNode);
			GetUIntElement(IdxE) = FI;
			GetEleOrder(Pair, 0) |= IdxE;
			GetEleOrder(Pair, 1) |= FMap;
			try { ReadSolutionLanguageNodeOrderFunction(Pair, FNode); }
			catch (...) { ZeroElementFunction(EmptyElement, FNode); }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			if (NullElementSetTest(FNode, NullElementSet) || FNode.KeySpace == nullptr)
				continue;
			bool MatchMI = (FEnd == 1);
			if (!MatchMI) {
				GetEleOrder(Pair, 0) |= GetEleOrder(FNode, MapInformation);
				GetEleOrder(Pair, 1) |= GetEleOrder(ParentNode, MapInformation);
				try {
					ElementEqualFunction(Pair, BoolE);
					MatchMI = GetBoolElement(BoolE);
				}
				catch (...) { MatchMI = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			}
			if (MatchMI) {
				try {
					BsBindTreeLeavesToParamDict(
						GetEleOrder(FNode, DomainTree),
						GetEleOrder(ParentNode, DomainTree), ParamDict);
					BsBindTreeLeavesToParamDict(
						GetEleOrder(FNode, RangeTree),
						GetEleOrder(ParentNode, RangeTree), ParamDict);
				}
				catch (...) {}
				break;
			}
		}
		ReleaseElementFunction(EmptyElement, BoolE);
		ReleaseElementFunction(EmptyElement, IdxE);
		ReleaseElementFunction(EmptyElement, Pair);
	}

	static void BsDeepCopySolutionGuarded(Element& Src, Element& Dst);
	__declspec(noinline) static bool BsDeepCopySlotGuarded(Element& Src, Element& Dst);
	static bool BootstrapBuildInspireSolution(Element& NodeAddress, Element& SolutionSI,
		Element& MatchPackage, Element& Engine, Element& QuestionFlowMap,
		Element& SolutionManager, Element& AddressCreater, Element& EES,
		bool ConstructAP, Element* SolutionOut = nullptr,
		const std::string* WatchKey = nullptr,
		const Element* PageKeySI = nullptr)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace SolutionFactory_Struct;
		using namespace Solution_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionMatchResultPackage_Struct;
		using namespace SolutionMatchParameterPackage_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t0-entry%c", 10); fflush(stderr); }
		bool UseSMRP = SolutionMatchResultPackageTest(MatchPackage, SolutionMatchResultPackage);

		// 1. 解释管理器。
		Element ExplainManager;
		if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t1-newmgr%c", 10); fflush(stderr); }
		NewSolutionLanguageExplainManagerFunction(EmptyElement, ExplainManager);
		Element SLMView;
		bool OwnSLM = false;

		if (!UseSMRP && SolutionLanguageExplainManagerSetTest(MatchPackage, SolutionLanguageExplainManager)) {
			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t2-direct%c", 10); fflush(stderr); }
			SLMView |= MatchPackage;
			if (SvcDiagFOn()) {
				Element& F1 = GetEleOrder(SLMView,  SolutionLanguageExplainManager_Struct::SL_FirstMap);
				Element& S2 = GetEleOrder(SLMView,  SolutionLanguageExplainManager_Struct::SL_SecoundMap);
				Element& P1 = GetEleOrder(F1,  SolutionLanguageNodeOrder_Struct::SLNO_Parameter);
				Element& P2 = GetEleOrder(S2,  SolutionLanguageNodeOrder_Struct::SLNO_Parameter);
				fprintf(stderr, "[BBS] slm-size first=%u second=%u%c",
					(unsigned int)GetUIntElement(GetEleOrder(P1,  SolutionLanguageNodeOrder_Struct::SLNO_End)),
					(unsigned int)GetUIntElement(GetEleOrder(P2,  SolutionLanguageNodeOrder_Struct::SLNO_End)), 10);
				fflush(stderr);
			}
			SvcDiagF("[BBI] slm-direct\n");
		}
		else {
			Element ContextSI;
			SvcDiagF("[BBI] slm-load path smrp=%d\n", (int)UseSMRP);
			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t3-loadpath%c", 10); fflush(stderr); }
			bool LoadedSLM = BsLookupEmbeddedSLMInBSDM(EES, SolutionSI, ExplainManager, PageKeySI);
			if (!LoadedSLM) {
				bool HaveCtx = false;
				if (PageKeySI != nullptr && !NullElementSetTest(const_cast<Element&>(*PageKeySI), NullElementSet) &&
					SuperIndexToUIntFunction(const_cast<Element&>(*PageKeySI), UIntElement)) {
					unsigned int MappedCtx = BsLookupBsdmPageContext(GetUIntElement(UIntElement));
					if (MappedCtx != 0) {
						GetUIntElement(UIntElement) = MappedCtx;
						UIntToSuperIndexFunction(UIntElement, ContextSI);
						HaveCtx = true;
					}
				}
				if (!HaveCtx) {
					HaveCtx = BootstrapProbeContextForSI(SolutionSI, EES, ContextSI);
				}
				LoadedSLM = HaveCtx &&
					BootstrapLoadInspireSolutionSLM(ContextSI, SolutionSI, EES, ExplainManager);
			}
			if (!LoadedSLM) {
				SvcDiagF("[BBI] load-fail\n");
				ReleaseElementFunction(EmptyElement, ContextSI);
				ReleaseElementFunction(EmptyElement, ExplainManager);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t4-loaded%c", 10); fflush(stderr); }
			ReleaseElementFunction(EmptyElement, ContextSI);
			SLMView |= ExplainManager;
			OwnSLM = true;
		}

		if (SvcDiagFOn()) { fprintf(stderr, "[BBS] cap=%d%c", (int)ConstructAP, 10); fflush(stderr); }
		{
			Element& APView = GetEleOrder(SLMView, 
				SolutionLanguageExplainManager_Struct::SL_APNode);
			if (NullElementSetTest(APView, NullElementSet) ||
				!ElementOrderSetTest(APView, ElementOrderSet) ||
				GetEleOrderSize(APView) < 4) {
				Element APU, APOwned;
				NewUIntElementFunction(EmptyElement, APU);
				GetUIntElement(APU) = 4;
				UIntNewElementOrderFunction(APU, APOwned);
				ReleaseElementFunction(EmptyElement, APU);
				APView &= APOwned;
			}
			else {
				Element APOwned;
				DeepCopyElement(APView, APOwned);
				APView &= APOwned;
			}
			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t5-constructap%c", 10); fflush(stderr); }
			SolutionLanguageExplainManagerConstructAPNodeOrderFunction(EmptyElement, SLMView);
		}
		BsSeedCommonLitGuarded(Engine, SLMView);

		if (SvcDiagFOn()) { fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr); }
		bool Built = false;
		try {
			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] t7-factory%c", 10); fflush(stderr); }
			Element Factory;
			NewSolutionFactoryFunction(EmptyElement, Factory);

			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] si%c", 10); fflush(stderr); }
			SetSolutionFactorySolutionInformationFunction(SLMView, Factory);
			if (SvcDiagFOn()) { fprintf(stderr, "[BBS] qfm%c", 10); fflush(stderr); }
			SetSolutionFactoryQuestionFlowMapFunction(QuestionFlowMap, Factory);

			if (UseSMRP) {
				Element& SMPP = GetEleOrder(MatchPackage,  SMRP_ParameterPackage);
				CopySolutionLanguageParameterDictionariesFunction(
					GetEleOrder(SMPP,  SMPP_Dictionaries),
					GetEleOrder(Factory,  SF_ParameterDictionaries));
				BootstrapFillUnboundParameterInformation(
					GetEleOrder(Factory,  SF_ParameterDictionaries),
					GetEleOrder(SMPP,  SMPP_ParameterNumber));
				BsOwnParameterDictionariesLeaves(GetEleOrder(Factory,  SF_ParameterDictionaries));
			}
			else {
				if (SvcDiagFOn()) { fprintf(stderr, "[BBS] parm%c", 10); fflush(stderr); }
				SolutionFactoryCopyParameterInformationFunction(EmptyElement, Factory);
				SolutionLanguageParameterDictionariesNormalInformationFunction(
					EmptyElement, GetEleOrder(Factory,  SF_ParameterDictionaries));
				BsOwnParameterDictionariesLeaves(GetEleOrder(Factory,  SF_ParameterDictionaries));
				BsBindParentNodeParameters(NodeAddress, QuestionFlowMap, SLMView,
					GetEleOrder(Factory,  SF_ParameterDictionaries));
			}

			SvcDiagF("[BBI] params-ok\n"); fflush(stderr);
			// 上下文：SL_MPContext 拷贝 + 按参数名填语境。
			SvcDiagF("[BBI] ctx-copy-pre\n"); fflush(stderr);
			CopySolutionLanguageContextDictionariesFunction(
				GetEleOrder(SLMView,  SL_MPContext),
				GetEleOrder(Factory,  SF_ContextDictionaries));
			BsOwnContextDictionariesLeaves(GetEleOrder(Factory,  SF_ContextDictionaries));
			if (UseSMRP) {
				// Source-1 inherit: SMPP_Context entries assigned during
				// matching carry the parent context; merge into the
				// factory dictionaries (assigned entries only).
				Element& SMPP2 = GetEleOrder(MatchPackage,  SMRP_ParameterPackage);
				Element& SMPCtx = GetEleOrder(SMPP2,  SMPP_Context);
				if (SolutionLanguageContextDictionariesTest(
					SMPCtx, SolutionLanguageContextDictionaries)) {
					using namespace SolutionLanguageContextDictionaries_Struct;
					Element& Par = GetEleOrder(SMPCtx,  SLCD_Parameter);
					unsigned int PgSize = GetUIntElement(GetEleOrder(Par,  SLCD_PageSize));
					unsigned int CEnd = GetUIntElement(GetEleOrder(Par,  SLCD_End));
					Element& COrd = GetEleOrder(SMPCtx,  SLCD_Order);
					Element AddrPair;
					NewOrderedPairFunction(EmptyElement, AddrPair);
					for (unsigned int ci = 0; ci < CEnd; ci++) {
						Element& En = GetEleOrder(GetEleOrder(
							COrd,  ci / PgSize),  (ci % PgSize) * SLCD_OrderSize);
						if (NullElementSetTest(GetEleOrder(En,  SLCD_Information),
							NullElementSet) || NullElementSetTest(
							GetEleOrder(En,  SLCD_SuperIndex), NullElementSet)) {
							continue;
						}
						// Login(info, dict) is idempotent; then Select for
						// the entry index and Put the inherited SI copy.
						LoginSolutionLanguageContextDictionariesFunction(
							GetEleOrder(En,  SLCD_Information),
							GetEleOrder(Factory,  SF_ContextDictionaries));
						GetEleOrder(AddrPair,  0) |= GetEleOrder(En,  SLCD_Information);
						GetEleOrder(AddrPair,  1) |= GetEleOrder(
							Factory,  SF_ContextDictionaries);
						Element IdxEle;
						NewUIntElementFunction(EmptyElement, IdxEle);
						SelectSolutionLanguageContextDictionariesFunction(
							AddrPair, IdxEle);
						ZeroElementFunction(EmptyElement, GetEleOrder(AddrPair,  0));
						if (GetUIntElement(IdxEle) == UINT_MAX) {
							ZeroElementFunction(EmptyElement, GetEleOrder(AddrPair,  1));
							ReleaseElementFunction(EmptyElement, IdxEle);
							continue;
						}
						Element SICopy;
						CopyElementFunction(GetEleOrder(En,  SLCD_SuperIndex), SICopy);
						GetEleOrder(AddrPair,  0) &= IdxEle;
						GetEleOrder(AddrPair,  1) &= SICopy;
						PutSolutionLanguageContextDictionariesFunction(
							AddrPair, GetEleOrder(Factory,  SF_ContextDictionaries));
					}
					ReleaseElementFunction(EmptyElement, AddrPair);
				}
			}
						SvcDiagF("[BBI] fill-ctx-pre\n"); fflush(stderr);
BootstrapFillInspireContextDictionaries(
				GetEleOrder(Factory,  SF_ParameterDictionaries),
				GetEleOrder(Factory,  SF_ContextDictionaries));

			SvcDiagF("[BBI] newsol-pre\n"); fflush(stderr);
			SolutionFactoryNewSolutionFunction(EmptyElement, Factory);
			SvcDiagF("[BBI] set-acm-pre\n"); fflush(stderr);
			Element LocalRepairedACM;
			Element* UseACMPtr = &AddressCreater;
			if (AddressCreater.KeySpace == nullptr ||
				AddressCreater.Size != sizeof(Element) ||
				GetEleOrder(AddressCreater,  AddressCreaterManager_Struct::ACM_QuestionFlowMap).KeySpace != QuestionFlowMap.KeySpace ||
				GetEleOrder(AddressCreater,  AddressCreaterManager_Struct::ACM_QuestionFlowMap).Size != QuestionFlowMap.Size) {
				NewAddressCreaterManagerFunction(EmptyElement, LocalRepairedACM);
				SetAddressCreaterManagerMapFunction(QuestionFlowMap, LocalRepairedACM);
				UseACMPtr = &LocalRepairedACM;
				if (!NullElementSetTest(EES, NullElementSet)) {
					try {
						Element FixU, FixCtxSI, FixACMSI, FixPair, FixPut, StoredACM;
						NewUIntElementFunction(EmptyElement, FixU);
						GetUIntElement(FixU) = BootstrapInspireContext::ContextSI;
						UIntToSuperIndexFunction(FixU, FixCtxSI);
						GetUIntElement(FixU) = BootstrapInspireContext::AddressCreaterSI;
						UIntToSuperIndexFunction(FixU, FixACMSI);
						NewOrderedPairFunction(EmptyElement, FixPair);
						GetEleOrder(FixPair,  0) |= FixCtxSI;
						GetEleOrder(FixPair,  1) |= FixACMSI;
						try {
							if (LoginElementEnvironmentSearcherFunction(FixPair, EES)) {
								SortElementEnvironmentSearcherFunction(EmptyElement, EES);
							}
						}
						catch (...) {}
						ZeroElementFunction(EmptyElement, GetEleOrder(FixPair,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(FixPair,  1));
						ReleaseElementFunction(EmptyElement, FixPair);
						NewAddressCreaterManagerFunction(EmptyElement, StoredACM);
						SetAddressCreaterManagerMapFunction(QuestionFlowMap, StoredACM);
						GetUIntElement(FixU) = 3;
						UIntNewElementOrderFunction(FixU, FixPut);
						GetEleOrder(FixPut,  0) |= FixCtxSI;
						GetEleOrder(FixPut,  1) |= FixACMSI;
						GetEleOrder(FixPut,  2) &= StoredACM;
						try { PutElementEnvironmentSearcherFunction(FixPut, EES); }
						catch (...) {}
						ZeroElementFunction(EmptyElement, GetEleOrder(FixPut,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(FixPut,  1));
						ZeroElementFunction(EmptyElement, GetEleOrder(FixPut,  2));
						ReleaseElementFunction(EmptyElement, FixPut);
						ReleaseElementFunction(EmptyElement, FixCtxSI);
						ReleaseElementFunction(EmptyElement, FixACMSI);
						ReleaseElementFunction(EmptyElement, FixU);
					}
					catch (...) {}
				}
			}
			SetSolutionFactoryAddressManagerFunction(*UseACMPtr, Factory);
			SvcDiagF("[BBI] askaddr-pre\n"); fflush(stderr);
			fprintf(stderr, "[BBS] askaddr%c", 10); fflush(stderr);
			SolutionFactoryAskAddressFunction(EmptyElement, Factory);
			if (UseACMPtr == &LocalRepairedACM) {
				ZeroElementFunction(EmptyElement, GetEleOrder(LocalRepairedACM,  AddressCreaterManager_Struct::ACM_QuestionFlowMap));
				ReleaseElementFunction(EmptyElement, LocalRepairedACM);
			}
			SvcDiagF("[BBI] askaddr-ok\n"); fflush(stderr);
			fprintf(stderr, "[BBS] c2nd%c", 10); fflush(stderr);
			SolutionFactoryConstructSecoundNodeOrderFunction(EmptyElement, Factory);
			SvcDiagF("[BBI] sec-ok\n"); fflush(stderr);
			fprintf(stderr, "[BBS] setinfo%c", 10); fflush(stderr);
			SolutionFactorySetSolutionInformationFunction(EmptyElement, Factory);
			fprintf(stderr, "[BBS] loginout%c", 10); fflush(stderr);
			SolutionFactoryConstructLoginOutFunction(EmptyElement, Factory);

			Element SolutionElement;
			fprintf(stderr, "[BBS] getsol%c", 10); fflush(stderr);
			SolutionFactoryGetSolutionFunction(Factory, SolutionElement);

			// Solution 必须独立持有登录/登出键：ConstructLoginOut 的
			// LoginElement/LogoutElement 键是 SF 参数字典/语境字典的
			// 视图（Read 输出），SF 释放后即悬空——逐元素深拷贝接管。
			{
				using namespace Solution_Struct;
				unsigned int PI;
				unsigned int Slots[2] = { Solution_LoginElement, Solution_LogoutElement };
				bool CopyBad = false;
				for (unsigned int si = 0; si < 2; si++) {
					fprintf(stderr, "[BBS] slot si=%u solks=%d solsz=%u%c", si,
						SolutionElement.KeySpace != nullptr, (unsigned int)SolutionElement.Size, 10);
					fflush(stderr);
					Element& Pairs = GetEleOrder(SolutionElement,  Slots[si]);
					for (PI = 0; PI < GetEleOrderSize(Pairs); PI++) {
						Element Copy;
						Element& SrcPair = GetEleOrder(Pairs,  PI);
						unsigned long long Need = SrcPair.Size ? (unsigned long long)SrcPair.Size
							: (unsigned long long)(2 * sizeof(Element));
						// KeySpace==nullptr 是合法空元素（DeepCopy 会 Zero 目标），
						// 只有"非空但不可读"才是槽被释放后的悬空视图。
						if (SrcPair.KeySpace != nullptr &&
							!BsReadable(SrcPair.KeySpace, Need)) {
							SvcDiagF("[BBD] wild si=%u pi=%u sz=%u ks=%p need=%llu\n", si, PI,
								SrcPair.Size, (void*)SrcPair.KeySpace, Need);
							fflush(stderr);
							CopyBad = true;
							break;
						}
						if (!BsDeepCopyGuarded(SrcPair, Copy)) {
							SvcDiagF("[BBD] av si=%u pi=%u sz=%u ks=%p\n", si, PI,
								SrcPair.Size, (void*)SrcPair.KeySpace);
							fflush(stderr);
							CopyBad = true;
							break;
						}
						ZeroElementFunction(EmptyElement, SrcPair);
						SrcPair &= Copy;
					}
					if (CopyBad) break;
				}
				if (CopyBad) {
					// 登录/登出键源视图悬空：继续 LoginKRSSolutionManager 会安装
					// 半拷贝解法并悬垂，必须整趟放弃（外层 catch 归还信号量）。
					Element ExcElement;
					throw ExcElement;
				}
			}

			// 匹配路径：RemoveNode = {节点地址}（单节点父任务）。
			fprintf(stderr, "[BBI] remnode pk=%d sz=%u first=%u add=%d nodeaddr=%p nsz=%u%c",
				NodeAddress.KeySpace != nullptr, (unsigned int)NodeAddress.Size,
				NodeAddress.Size >= sizeof(unsigned int) ? GetUIntElement(NodeAddress) : 0xDEADu,
				NullElementSetTest(GetEleOrder(SolutionElement,  Solution_AddNode), NullElementSet)
					? -1 : (int)GetEleOrderSize(GetEleOrder(SolutionElement,  Solution_AddNode)),
				(void*)NodeAddress.KeySpace, (unsigned)NodeAddress.Size, 10);
			fflush(stderr);
			if (!NullElementSetTest(NodeAddress, NullElementSet)) {
				GetUIntElement(UIntElement) = 1;
				UIntNewElementOrderFunction(UIntElement,
					GetEleOrder(SolutionElement,  Solution_RemoveNode));
				CopyElementFunction(NodeAddress,
					GetEleOrder(GetEleOrder(SolutionElement,  Solution_RemoveNode),  0));
			}

			// 登录系统解决方案管理（移交所有权）。
			// 移交前先把"本链节点集合"登记给链尾释放跟踪（自举负责释放，
			// 方案脚本不再自带 BootstrapSemRelease）。键由调用方传入：
			// 在这里回读父节点 MI 会走 QFM 读取，在 SEH 壳里一次 AV 就把
			// 整个构建判成失败（实测 builds=0、链停在 pending）。
			if (WatchKey != nullptr && !WatchKey->empty()) {
				try {
					Element& AddN = GetEleOrder(SolutionElement,  Solution_AddNode);
					if (ElementOrderSetTest(AddN, ElementOrderSet) &&
						GetEleOrderSize(AddN) > 0) {
						BootstrapSemWatchChain(*WatchKey, AddN);
					}
				}
				catch (...) {}
			}
			if (SolutionOut != nullptr) {
				*SolutionOut |= SolutionElement;
			}
			// â 必须先深拷贝再登录：LoginKRSSolutionManager 用 `&=` 把
			// Domain **浅拷贝**进管理器，而 SolutionElement 与工厂的
			// SF_Solution 共享同一块缓冲区；紧随其后的
			// ReleaseSolutionFactoryFunction 会把它连同子序一起释放。
			// 结果管理器里留下一份"描述符还在、KeySpace 已释"的空壳：
			// Solution_RemoveNode / Solution_AddNode 读出来是 null，
			// ProcessSlotSafe 的 [RPLX] st= 只看到 rmv=9999，
			// 替换退化成"只加不减"，父占位永不移除、新增节点前驱被写成
			// 4294967295 哨兵，整条子链不执行（实测死等不存在的地址）。
			{
				Element SolOwned;
				// SolutionElement 里的登录/登出键是字典视图，可能已悬空：
				// 直接深拷贝会解引用野 KeySpace（0xC0000005）。逐槽拷贝，
				// 不可读的槽按空元素处理——不能因为一个坏槽毁掉整次构建。
				BsDeepCopySolutionGuarded(SolutionElement, SolOwned);
				fprintf(stderr, "[BBI] owned rmv=%u add=%u sz=%u st=%u%c",
					NullElementSetTest(GetEleOrder(SolOwned,  Solution_RemoveNode), NullElementSet)
						? 0xDEADu : GetEleOrderSize(GetEleOrder(SolOwned,  Solution_RemoveNode)),
					NullElementSetTest(GetEleOrder(SolOwned,  Solution_AddNode), NullElementSet)
						? 0xDEADu : GetEleOrderSize(GetEleOrder(SolOwned,  Solution_AddNode)),
					(unsigned int)SolOwned.Size,
					GetUIntElement(GetEleOrder(SolOwned,  SolutionState)), 10);
				fflush(stderr);
				fprintf(stderr, "[BBS] login-mgr%c", 10); fflush(stderr);
				LoginKRSSolutionManagerFunction(SolOwned, SolutionManager);
			}

			fprintf(stderr, "[BBS] rel-factory%c", 10); fflush(stderr);
			ReleaseSolutionFactoryFunction(EmptyElement, Factory);
			if (!NullElementSetTest(NodeAddress, NullElementSet) &&
				NodeAddress.KeySpace != nullptr && NodeAddress.Size >= sizeof(unsigned int)) {
				BootstrapBranchFilterNotifyNodeBuilt(GetUIntElement(NodeAddress));
			}
			Built = true;
		}
		catch (Element&) {
			Built = false;
			SvcDiagF("[BBI] inner-exc\n"); fflush(stderr);
		}

		ReleaseElementFunction(EmptyElement, UIntElement);
		if (OwnSLM) {
			ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, ExplainManager);
		}
		else {
			ReleaseElementFunction(EmptyElement, ExplainManager);
			ZeroElementFunction(EmptyElement, SLMView);
		}

		return Built;
	}

	bool BootstrapConstructSolutionFunction(Element& Domain, Element& Range)
	{
		if (gBootstrapBuildBlock.load()) {
			if (NullElementSetTest(Range, NullElementSet)) NewUIntElementFunction(EmptyElement, Range);
			GetUIntElement(Range) = 0;
			return true;
		}
	
		using namespace BootstrapConstructSolution_Struct;
		using namespace BootstrapCatchResult_Struct;
		using namespace BootstrapMatchInspireResult_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		Element& Engine = GetEleOrder(Domain,  BCS_KRSPDZ);
		Element& EES = GetEleOrder(Engine,  KRSPDZ_EES);
		Element& QuestionFlowMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
		Element& SolutionManager = GetEleOrder(Engine,  KRSPDZ_SolutionManager);
		Element& AddressCreater = GetEleOrder(Domain,  BCS_AddressCreater);

		Element CatchResult;
		CatchResult |= GetEleOrder(Domain,  BCS_CatchResult);
		// BCR 为空时必须把**上游形状**一起打出来：捕获链在本轮没命中时
		// BCR 保持上一代内容（零命中不覆盖），但 PD 派发时按值绑定槽——
		// 若这里看到 sz=0，说明拿到的根本不是捕获链写的那只槽，而不是
		// "本轮没抓到"。两者在旧读数里完全同形（都只剩 [BKC] bcr n=0）。
		fprintf(stderr, "[BCS] in bcr sz=%u n=%u ks=%p candsz=%u%c",
			CatchResult.Size,
			ElementOrderSetTest(CatchResult, ElementOrderSet) ?
				(unsigned int)GetEleOrderSize(CatchResult) : 0u,
			(void*)CatchResult.KeySpace,
			(unsigned)GetEleOrder(Domain,  BCS_CatchResult).Size, 10);
		fflush(stderr);

		unsigned int BCRCount = GetEleOrderSize(CatchResult);
		// â BCR éå¯è½æç©ºæ§½ï¼ææåçæä½ï¼ï¼ç´æ¥ç¨åºé¿å½å¾ªç¯ä¸ç
		// ä¼æ null é¡¹å½æ"æé¡¹ä½æ åå®¹"èè·³è¿ï¼æåè¿æ¥æ
		// çå®é¡¹è¯¯å¤æç©ºé¡¹ãåææææ¡ç®æ¶ç´§æç´§ååºåï¼åéåã
		{
			unsigned int Valid = 0;
			for (unsigned int ci = 0; ci < BCRCount; ci++)
				if (!NullElementSetTest(GetEleOrder(CatchResult,  ci), NullElementSet)) Valid++;
			fprintf(stderr, "[BKC] bcr n=%u valid=%u%c", BCRCount, Valid, 10);
			fflush(stderr);
		}
		for (unsigned int midI = 0; midI < BCRCount; midI++) {
			Element BCRItem;
			BCRItem |= GetEleOrder(CatchResult,  midI);
			if (NullElementSetTest(BCRItem, NullElementSet)) {
				ZeroElementFunction(EmptyElement, BCRItem);
				continue;
			}

			Element MatchOrder;
			CopyElementFunction(GetEleOrder(BCRItem,  BCR_MatchOrder), MatchOrder);
			unsigned int BMIRCount = GetEleOrderSize(MatchOrder);
			for (unsigned int midJ = 0; midJ < BMIRCount; midJ++) {
				Element BMIR;
				BMIR |= GetEleOrder(MatchOrder,  midJ);
				if (NullElementSetTest(BMIR, NullElementSet)) {
					ZeroElementFunction(EmptyElement, BMIR);
					continue;
				}

				// 构建只吃"按父问题键限定"的候选：空父任务字典里的无键域条目
				// （主循环自举页）对所有挂起节点发散匹配，若允许构建会把业务
				// 节点错建成兜底解法（实测整条链被替换成循环体、flow 变空）。
				bool ScopedBM = true;
				try { ScopedBM = GetBoolElement(GetEleOrder(BMIR,  BMIR_KeyScoped)); }
				catch (...) { ScopedBM = true; }
				if (!ScopedBM) {
					ZeroElementFunction(EmptyElement, BMIR);
					continue;
				}

				fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr);
				bool Built = false;
				// 父问题键（BCR 项携带）：链尾释放按它登记，见 BootstrapSemWatchChain。
				std::string WatchKey;
				try {
					Element& KME = GetEleOrder(BCRItem,  BCR_MapInformation);
					if (KME.KeySpace != nullptr && KME.Size > 0) {
						unsigned int KN = KME.Size;
						while (KN > 0 && KME.KeySpace[KN - 1] == 0) KN--;
						WatchKey.assign(KME.KeySpace, KN);
					}
				}
				catch (...) {}
				try {
					Built = BootstrapBuildInspireSolution(
						GetEleOrder(BCRItem,  BCR_NodeAddress),
						GetEleOrder(BMIR,  BMIR_SolutionSuperIndex),
						GetEleOrder(BMIR,  BMIR_MatchPackage),
						Engine, QuestionFlowMap, SolutionManager, AddressCreater, EES,
						true, nullptr, &WatchKey,
						&GetEleOrder(BMIR, BMIR_DictionariesSuperIndex));
				}
				catch (Element&) {
					Built = false;
				}

				ZeroElementFunction(EmptyElement, BMIR);
				SvcDiagF("[Build] built=%d\n",(int)Built);
				if (Built) {
					GetUIntElement(Range)++;
					break;
				}
			}

			ZeroElementFunction(EmptyElement, MatchOrder);
			ZeroElementFunction(EmptyElement, BCRItem);
		}

		ZeroElementFunction(EmptyElement, CatchResult);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapConstructSolution(&ElementOrderSet, &NullElementSet, BootstrapConstructSolutionFunction);

	// ── 流水线脚本原语（最小完备集，见 MD/09-自举构建流水线-脚本化设计）────────────

	// 按"节点键→解法SLM"对表部署基础设施任务：扫 BCR 每项 → 读节点
	// MapInformation 与键比对 → 命中则以对应 SLM 参数元素为匹配包走
	// BuildInspireSolution（RemoveNode=该项节点）。
	// Domain = {BCR, 键A, SLM_A, 键B, SLM_B, 引擎, ACM}（SLM 槽经叶子 {语境,SI}
	// 已被 PD 解析为语境项元素）；
	// Range = UInt 成功部署数。
	// true deep copy: orders recurse, scalar/stream elements byte-copy.
	// (CopyElementFunction is a shallow KeySpace memcpy -- shared
	// children let ConstructAPNodeOrder mutate the route-table SLM
	// on the first build, producing torn solutions afterwards.)
	static bool BsLooksLikeElementOrder(Element& Src)
	{
		if (Src.KeySpace == nullptr || Src.Size == 0 ||
			(Src.Size % sizeof(Element)) != 0)
			return false;
		if (!BsReadable(Src.KeySpace, Src.Size)) return false;
		unsigned int N = GetEleOrderSize(Src);
		if (N == 0 || N > (1u << 20)) return false;
		for (unsigned int I = 0; I < N; I++) {
			Element& S = GetEleOrder(Src, I);
			if (S.KeySpace == nullptr) {
				if (S.Size != 0) return false;
				continue;
			}
			if (((uintptr_t)S.KeySpace & (sizeof(void*) - 1)) != 0) return false;
			if (S.Size == 0) {
				if (!BsReadable(S.KeySpace, 2 * sizeof(Element))) return false;
			}
			else {
				if (S.Size > (64u << 20) || !BsReadable(S.KeySpace, S.Size)) return false;
			}
		}
		return true;
	}

	static void DeepCopyElement(Element& Src, Element& Dst)
	{
		// 只有真正的 {ctx,key} 叶才走这条：Size==0 且 KeySpace 恰好是两个 Element。
		if (Src.KeySpace != nullptr && Src.Size == 0 &&
			BsReadable(Src.KeySpace, 2 * sizeof(Element))) {
			Dst.Size = 0;
			Dst.KeySpace = new char[2 * sizeof(Element)];
			Element* DP = (Element*)Dst.KeySpace;
			DP[0].Size = 0; DP[0].KeySpace = nullptr;
			DP[1].Size = 0; DP[1].KeySpace = nullptr;
			DeepCopyElement(((Element*)Src.KeySpace)[0], DP[0]);
			DeepCopyElement(((Element*)Src.KeySpace)[1], DP[1]);
			return;
		}
		if (Src.KeySpace == nullptr || (Src.Size > 0 && !BsReadable(Src.KeySpace, Src.Size))) {
			Dst.Size = 0;
			Dst.KeySpace = nullptr;
			return;
		}
		if (ElementOrderSetTest(Src, ElementOrderSet) && BsLooksLikeElementOrder(Src)) {
			Element UIntE;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = GetEleOrderSize(Src);
			UIntNewElementOrderFunction(UIntE, Dst);
			ReleaseElementFunction(EmptyElement, UIntE);
			for (unsigned int midI = 0; midI < GetEleOrderSize(Src); midI++) {
				Element& S = GetEleOrder(Src,  midI);
				DeepCopyElement(S, GetEleOrder(Dst,  midI));
			}
		}
		else {
			if (Src.KeySpace != nullptr && Src.Size > 0) {
				Dst.Size = Src.Size;
				Dst.KeySpace = new char[Src.Size];
				memcpy(Dst.KeySpace, Src.KeySpace, Src.Size);
			}
			else {
				Dst.Size = 0;
				Dst.KeySpace = nullptr;
			}
		}
	}

	static void BsSemLog(const char* Fmt, ...);
	static unsigned int BsDbgQfmEnd(Element& QFM);
	void BootstrapDbgScopeNoteBuild(Element& KeyEl, unsigned int Start, unsigned int End, Element& SLM, Element& QFM,
		const std::vector<unsigned int>& Addrs, unsigned int ReplaceAddr);
	// SolView.Solution_AddNode -> 实际新增节点地址表（视图只读）。
	static void BsDbgCollectAddedAddrs(Element& SolV,
		std::vector<unsigned int>& Out)
	{
		Out.clear();
		if (NullElementSetTest(SolV, NullElementSet)) return;
		try {
			Element& AN = GetEleOrder(SolV,  Solution_Struct::Solution_AddNode);
			if (!ElementOrderSetTest(AN, ElementOrderSet)) return;
			for (unsigned int i = 0; i < GetEleOrderSize(AN); i++) {
				Element& A = GetEleOrder(AN,  i);
				if (A.KeySpace != nullptr && A.Size == sizeof(unsigned int))
					Out.push_back(GetUIntElement(A));
			}
		}
		catch (...) {}
	}
	bool BootstrapInspireSemSeedKeyItem(Element& Eng, Element& KeyEl);
	static std::string BsSemKeyOf(const char* P, unsigned int N);

	// SEH 壳：构建期硬件异常（悬空视图等）会被节点线程外层
	// __except 吞掉并绕过 catch(Element&) 的失败归还——信号量
	// 泄漏后同键挂起节点被 catch-skip busy 永久门控
	// （CalculatorStart 实证：acquire 后 TailPop AV、release 永
	// 不执行）。AV 归一化为 Built=false，走既有"失败归还信号量"
	// 路径。
	// 解法元素的"逐槽安全深拷贝"。
	//
	// SolutionElement 的 LoginElement / LogoutElement 是语境字典的 Read 视图，
	// 字典被改写后这些视图会悬空。DeepCopyElement 会顺着 KeySpace 递归，一次
	// 野指针就把整次构建判成失败（外层只有 [BBI] guarded-fail code=0xC0000005，
	// 表现为 [BKC] built=0、整条链没有入口且不报错）。
	//
	// 策略：外层仍然整体深拷贝；某槽读崩就把它按空元素处理继续——损失一个
	// 可选的登录/登出键，好过整个解法不落地。__try 必须在独立 noinline 函数里
	// （调用方体内有 C++ 异常处理，两者不能共存）。
	__declspec(noinline) static bool BsDeepCopySlotGuarded(Element& Src, Element& Dst)
	{
		__try {
			DeepCopyElement(Src, Dst);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			Dst.KeySpace = nullptr;
			Dst.Size = 0;
			return false;
		}
	}

	__declspec(noinline) static void BsDeepCopySolutionGuarded(Element& Src, Element& Dst)
	{
		using namespace Solution_Struct;
		if (!ElementOrderSetTest(Src, ElementOrderSet)) {
			BsDeepCopySlotGuarded(Src, Dst);
			return;
		}
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = GetEleOrderSize(Src);
		UIntNewElementOrderFunction(U, Dst);
		ReleaseElementFunction(EmptyElement, U);
		unsigned int Bad = 0;
		for (unsigned int I = 0; I < GetEleOrderSize(Src); I++) {
			// Solution_Information is the compiled SLM (SolutionLanguageExplain
			// Manager). Its sub-elements are Read views into the language
			// dictionary, so a deep copy walks dangling KeySpace pointers and
			// dies. It must NOT be deep-copied: the build path re-derives every
			// node/parameter from the .lan/.pi source anyway, and all it needs
			// here is the descriptor. Copying it shallowly is both correct and
			// what keeps the node count intact - treating the failure as
			// "one optional slot lost" silently dropped 3 of 5 nodes.
			if (I == Solution_Struct::Solution_Information) {
				Element& SrcInfo = GetEleOrder(Src,  I);
				if (ElementOrderSetTest(SrcInfo, ElementOrderSet) &&
					GetEleOrderSize(SrcInfo) > SolutionLanguageExplainManager_Struct::SL_APNode) {
					Element InfoU, InfoOwned;
					NewUIntElementFunction(EmptyElement, InfoU);
					GetUIntElement(InfoU) = GetEleOrderSize(SrcInfo);
					UIntNewElementOrderFunction(InfoU, InfoOwned);
					ReleaseElementFunction(EmptyElement, InfoU);
					BsDeepCopySlotGuarded(
						GetEleOrder(SrcInfo,  SolutionLanguageExplainManager_Struct::SL_APNode),
						GetEleOrder(InfoOwned,  SolutionLanguageExplainManager_Struct::SL_APNode));
					GetEleOrder(Dst,  I) &= InfoOwned;
				}
				else {
					GetEleOrder(Dst,  I) |= SrcInfo;
				}
				continue;
			}
			if (!BsDeepCopySlotGuarded(GetEleOrder(Src,  I), GetEleOrder(Dst,  I))) {
				// Which slot died, and what did it look like? Without this the
				// only visible trace is a lower node count, which reads exactly
				// like "the script has fewer nodes than expected".
				Element& BS = GetEleOrder(Src,  I);
				fprintf(stderr, "[BBS] bad-slot i=%u sz=%u ks=%u ord=%u%c", I,
					(unsigned int)BS.Size, (unsigned int)(BS.KeySpace != nullptr),
					(unsigned int)ElementOrderSetTest(BS, ElementOrderSet), 10);
				fflush(stderr);
				Bad++;
			}
		}
		if (Bad > 0) {
			fprintf(stderr, "[BBS] deepcopy-bad slots=%u/%u%c", Bad,
				(unsigned int)GetEleOrderSize(Src), 10);
			fflush(stderr);
		}
	}

	__declspec(noinline) static bool BsBuildInspireGuarded(
		Element& NodeAddr, Element& SLMCopy, Element& Engine,
		Element& QuestionFlowMap, Element& SolutionManager,
		Element& AddressCreater, Element& EES, Element* SolOut)
	{
		__try {
			return BootstrapBuildInspireSolution(NodeAddr, SLMCopy, SLMCopy,
				Engine, QuestionFlowMap, SolutionManager, AddressCreater,
				EES, true, SolOut);
		}
		__except ((fprintf(stderr, "[BBI] guarded-fail code=0x%08X%c",
			(unsigned int)GetExceptionCode(), 10), fflush(stderr)),
			EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	// 可替换占位的状态判据：0x103（Pending|Inspire，投递占位）与
	// 0x104（Untractable|Inspire，图2 声明 Untractable 的图内占位）。
	// 早期只认 0x103，于是第二层起的占位（Untractable）即使被捕获构建，
	// 也永远不会被判定为"已消费"而摘除——同一占位被反复重建，
	// 表现为 ParadigmSyllogismRun / CalcIntInit 要等很多轮才挪一步。
	static inline bool BsIsCapturePlaceholderState(unsigned int Raw)
	{
		unsigned int S = Raw & 0x107u;
		return S == 0x102u || S == 0x103u || S == 0x104u || S == 0x105u;
	}

	// 构建失败预算：同键连续 >=3 次 Built=false（含 SEH 归一化
	// 的 AV）就把挂起占位符按"已消费"打墓碑（0x103->0x101）——
	// 确定性失败键不再无限重试，业务图得以排空收敛。
	static std::map<std::string, unsigned int> BsBuildFailTable;

	__declspec(noinline) static bool BsTombstonePendingGuarded(
		Element& Eng, unsigned int Addr, bool AwaitReplace = true)
	{
		__try {
			using namespace KRSPollingDrivenZero_Struct;
			using namespace QuestionFlowMap_Struct;
			using namespace QuestionNode_Struct;
			Element& QFM = GetEleOrder(Eng,  KRSPDZ_QuestionMap);
			Element& Param = GetEleOrder(QFM,  QFM_Parameter);
			unsigned int End = GetUIntElement(GetEleOrder(Param,  QFM_End));
			unsigned int PS = GetUIntElement(GetEleOrder(Param,  QFM_PageSize));
			if (PS == 0 || Addr >= End) return false;
			Element& Page = GetEleOrder(GetEleOrder(QFM,  QFM_Order),  Addr / PS);
			if (!ElementOrderSetTest(Page, ElementOrderSet) ||
				Addr % PS >= GetEleOrderSize(Page)) return false;
			Element& Node = GetEleOrder(Page,  Addr % PS);
			Element& MS = GetEleOrder(Node,  MapActiveState);
			unsigned int Raw = GetUIntElement(MS);
			if (!BsIsCapturePlaceholderState(Raw)) return false;
			// 0x200u 标记"已登录 SolutionManager、等待 SolutionReplace 重连 PANode->PAdd 并物理摘除"，
			// 阻止同轮先于 SolutionReplace 执行的 BackPush 将 0x101 误判为已完结前驱而提前激活 PANode。
			GetUIntElement(MS) = (Raw & ~0x7u) | 1u | (AwaitReplace ? 0x200u : 0u);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	static void BsBuildFailBump(Element& KeyEl, Element& Eng, unsigned int Addr)
	{
		if (KeyEl.KeySpace == nullptr) return;
		std::string Key = BsSemKeyOf(KeyEl.KeySpace, KeyEl.Size);
		unsigned int& N = BsBuildFailTable[Key];
		N++;
		if (N >= 3 && BsTombstonePendingGuarded(Eng, Addr, false)) {
			BsSemLog("[BFB] tombstone key=%s a=%u n=%u\n",
				Key.c_str(), Addr, N);
			BsBuildFailTable.erase(Key);
		}
	}

	static void BsBuildFailReset(Element& KeyEl)
	{
		if (KeyEl.KeySpace == nullptr) return;
		BsBuildFailTable.erase(BsSemKeyOf(KeyEl.KeySpace, KeyEl.Size));
	}

	// Decode a key element as text for the [BKD] fingerprint. Local to this
	// translation unit: the engine's CalcStreamStr is static over there.
	static std::string BsKeyText(Element& E)
	{
		std::string S;
		if (E.KeySpace != nullptr && E.Size > 0) {
			S.assign(E.KeySpace, E.Size);
			while (!S.empty() && (S.back() == 0 || S.back() == 10 || S.back() == 13)) S.pop_back();
		}
		return S;
	}

	bool BootstrapBuildKeyedSolutionFunction(Element& Domain, Element& Range)
	{
		{
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			if (SvcDiagFOn()) {
				unsigned int DS = GetEleOrderSize(Domain);
				fprintf(stderr, "[BKA] enter domsz=%u%c", DS, 10); fflush(stderr);
				for (unsigned int DI = 0; DI + 1 < DS && DI < 12; DI += 2) {
					Element& KE = GetEleOrder(Domain,  DI);
					Element& SE = GetEleOrder(Domain,  DI + 1);
					unsigned int S = 0;
					try {
						if (ElementOrderSetTest(SE, ElementOrderSet) && GetEleOrderSize(SE) > SL_SecoundMap) {
							Element& S2 = GetEleOrder(SE,  SL_SecoundMap);
							if (ElementOrderSetTest(S2, ElementOrderSet) && GetEleOrderSize(S2) > SLNO_Parameter) {
								Element& P2 = GetEleOrder(S2,  SLNO_Parameter);
								if (ElementOrderSetTest(P2, ElementOrderSet) && GetEleOrderSize(P2) > SLNO_End)
									S = GetUIntElement(GetEleOrder(P2,  SLNO_End));
							}
						}
					}
					catch (...) {}
					fprintf(stderr, "[BKA] i=%u key=\"%s\" kl=%u slmsz=%u mapn=%u%c", DI,
						BsKeyText(KE).c_str(), (unsigned)KE.Size, SE.Size, S, 10);
					fflush(stderr);
				}
			}
		}
		if (gBootstrapBuildBlock.load()) {
			// 维护进行中：不投入新解法（Range 是 UInt，写 0 表示本轮未构建）。
			if (NullElementSetTest(Range, NullElementSet)) NewUIntElementFunction(EmptyElement, Range);
			GetUIntElement(Range) = 0;
			return true;
		}
	
		// ===== 压缩域展开（单元素交付形态）=====
		// `ServiceRouteDomain` 只声明**一个**输出名，因此它交付的是
		// **一个**元素，内部布局为：
		//     [0]            = BCR
		//     [1 .. 1+2N-1]  = {键, SLM} × N
		//     [1+2N]         = Engine
		// 而本算子的 Domain 是展开形态
		//   { BCR, 键1,SLM1, ..., Engine, ACM }
		// 两者都"合法"，按签名取槽就会拿到别的东西——每个槽单独看都
		// 是合法 Element，谁都不报错（qfmsz=0 / aadd=0 / addnode-none
		// 全都源自这里）。
		//
		// 判据：Domain 只有 1 项且它是序且 `[0]` 也是序（BCR）——
		// 展开形态的 `[0]` 是 BCR（短序），但 Domain 自身 >= 5 项，
		// 不会误判。
		bool CompactDomain = false;
		if (SvcDiagFOn()) {
			unsigned int DSz = GetEleOrderSize(Domain);
			if (DSz >= 1 && DSz <= 3 && Domain.KeySpace != nullptr) {
				Element& D0 = GetEleOrder(Domain, 0);
				fprintf(stderr, "[BKC2] domsz=%u d0 sz=%u ord=%d ks=%p n=%u",
					DSz, (unsigned)D0.Size, (int)ElementOrderSetTest(D0, ElementOrderSet),
					(void*)D0.KeySpace,
					ElementOrderSetTest(D0, ElementOrderSet) ? (unsigned)GetEleOrderSize(D0) : 0u);
				if (ElementOrderSetTest(D0, ElementOrderSet) && D0.KeySpace != nullptr &&
					GetEleOrderSize(D0) >= 1) {
					Element& D00 = GetEleOrder(D0, 0);
					fprintf(stderr, " d00 sz=%u ord=%d", (unsigned)D00.Size,
						(int)ElementOrderSetTest(D00, ElementOrderSet));
				}
				fprintf(stderr, "%c", 10);
				fflush(stderr);
			}
		}
		if (GetEleOrderSize(Domain) == 1 &&
			Domain.KeySpace != nullptr &&
			ElementOrderSetTest(GetEleOrder(Domain, 0), ElementOrderSet) &&
			GetEleOrder(Domain, 0).KeySpace != nullptr) {
			// 不要求 `[0]` 仍是序：BCR 在算子内部被深拷贝/回写后会变成
			// 裸描述符（实测 `d00 sz=4 ord=0`），按"必须是序"判会漏掉
			// 每一份真实交付。项数奇数且 >= 3 已足以把"3 项裸描述符"
			// 这类残留排除在外（它同样奇数），因此再加一条：`[0]` 的
			// 尺寸必须与 `[1]`（第一个键）不同且不为 0。
			unsigned int InSz = GetEleOrderSize(GetEleOrder(Domain, 0));
			bool HeadOk = false;
			if (InSz >= 3) {
				Element& D0i = GetEleOrder(GetEleOrder(Domain, 0), 0);
				Element& D1i = GetEleOrder(GetEleOrder(Domain, 0), 1);
				HeadOk = D0i.KeySpace != nullptr && D0i.Size != 0 &&
					D1i.KeySpace != nullptr &&
					(D0i.Size != D1i.Size || ElementOrderSetTest(D0i, ElementOrderSet));
			}
			if (InSz >= 3 && (InSz % 2) == 1 && HeadOk) {
				CompactDomain = true;
			}
		}
		// 旧式三槽 `{BCR, BKDom, Engine}`：`ServiceRouteDomain` 的输出
		// 曾经是三元序，脚本也写三个实参。保留这条通路，避免旧方案
		// 在算子更新后整链失效；判据要求 `[1]` 是序（BKDom）、
		// `[2]` 是带 QuestionMap 的引擎，与展开域的 n=1 形态区分。
		Element OldCompact;
		bool OldCompactDomain = false;
		if (!CompactDomain && GetEleOrderSize(Domain) == 3 &&
			Domain.KeySpace != nullptr &&
			ElementOrderSetTest(GetEleOrder(Domain, 1), ElementOrderSet) &&
			GetEleOrder(Domain, 1).KeySpace != nullptr &&
			GetEleOrder(Domain, 2).KeySpace != nullptr &&
			ElementOrderSetTest(GetEleOrder(Domain, 2), ElementOrderSet) &&
			GetEleOrderSize(GetEleOrder(Domain, 2)) > KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap &&
			GetEleOrder(GetEleOrder(Domain, 2), KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap).KeySpace != nullptr) {
			// 归一成单元素形态：{BCR, 键对…, Engine}
			Element& Bk = GetEleOrder(Domain, 1);
			unsigned int BkN = GetEleOrderSize(Bk);
			Element OU;
			NewUIntElementFunction(EmptyElement, OU);
			GetUIntElement(OU) = 1 + BkN + 1;
			UIntNewElementOrderFunction(OU, OldCompact);
			ReleaseElementFunction(EmptyElement, OU);
			try { DeepCopyElement(GetEleOrder(Domain, 0), GetEleOrder(OldCompact, 0)); }
			catch (...) { GetEleOrder(OldCompact, 0) |= GetEleOrder(Domain, 0); }
			for (unsigned int BI = 0; BI < BkN; BI++) {
				Element& Src = GetEleOrder(Bk, BI);
				if (Src.KeySpace == nullptr) continue;
				try { DeepCopyElement(Src, GetEleOrder(OldCompact, 1 + BI)); }
				catch (...) { GetEleOrder(OldCompact, 1 + BI) |= Src; }
			}
			GetEleOrder(OldCompact, 1 + BkN) |= GetEleOrder(Domain, 2);
			OldCompactDomain = true;
		}
		// 两参域 `{ BKDom, Engine }`：脚本必须写至少两个实参
			// （单实参 `( BKDom )` 会被 `.lan` 的列表解析吞掉，实测该节点
			// 连输入叶都不生成——`[PDT0] node=3 [0] n=0`）。`Engine` 只是
			// 为了让列表非单元素，算子按下面的 2 参分支把 `[0]` 当压缩域。
			if (!CompactDomain && !OldCompactDomain &&
				GetEleOrderSize(Domain) == 2 &&
				Domain.KeySpace != nullptr &&
				ElementOrderSetTest(GetEleOrder(Domain, 0), ElementOrderSet) &&
				GetEleOrder(Domain, 0).KeySpace != nullptr) {
				unsigned int InSz2 = GetEleOrderSize(GetEleOrder(Domain, 0));
				// ★ 项数必须为**偶数**：复合布局是
				//   `1(BCR) + 2N(键对) + 1(Engine) = 2N + 2`。
				// 旧判据写"奇数 >= 3"，于是 `n=34`（N=16）被判掉，
				// 紧凑域永不展开、`PairNumber` 按两参域算而
				// 无符号下溢成 `2147483647`。
				// 布局 `1(BCR) + 2N(键对) + 1(Engine) + 1(ACM) = 2N + 3`，
				// 恒为**奇数且 >= 5**。旧口径（`2N+2` 偶数）对应还没携带
				// ACM 的那一版交付。
				if (InSz2 >= 5 && (InSz2 % 2) == 1) {
					// 形状判据只看"是不是一份复合 BKDom"，不再拿
					// `[0]` 与 `[1]` 的类型去猜：
					//   `[0]` 是 BCR（生产侧写的是 4 字节 UInt，
					//   不是序——`[RTD] out1 bcr=4`），
					//   `[1]` 起是键/SLM 对，末格是 Engine。
					// 旧判据要求 `[0]` 是序、或与 `[1]` 尺寸不同，
					// 于是 `d00 sz=4 / d01 sz=4`（BCR 与首个键同为
					// 4 字节描述）时判不出来，紧凑域不展开，
					// `PairNumber` 按两参域算 → `(2-3)/2` 无符号下溢
					// → `n=2147483647`。形状正确性由展开后的
					// `PairN/RealN` 与后面的域校验兜底。
					Element& D0j = GetEleOrder(GetEleOrder(Domain, 0), 0);
					Element& D1j = GetEleOrder(GetEleOrder(Domain, 0), 1);
					if (D0j.KeySpace != nullptr && D0j.Size != 0 &&
						D1j.KeySpace != nullptr && D1j.Size != 0) {
						CompactDomain = true;
					}
				}
			}
			Element& CompactSource = CompactDomain ? GetEleOrder(Domain, 0) :
			(OldCompactDomain ? OldCompact : Domain);
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BKC3] compact=%d old=%d domsz=%u%c",
				(int)CompactDomain, (int)OldCompactDomain,
				(unsigned)GetEleOrderSize(Domain), 10);
			fflush(stderr);
		}
		// ★ 交付形状校验 + 上抛重试。
		//
		// `BKDom` 是 `Common` 共享槽，按槽键匹配而不建立图内前驱边——
		// 于是派单顺序不保证「生产者已写回」。实测第一轮
		// `[PDG] node=3 k1=BKDom got sz=6`（上一轮自己写回的残留），
		// 而生产者的 `[RTD] out1 n=544` 在此之后才打印，构建段拿到的是
		// 一份形状非法的旧值并且"成功"返回——比崩溃更难查。
		//
		// 合法形状恒为 `1(BCR) + 2N(键对) + 1(Engine) = 2N + 2`（偶数、
		// 且 >= 4）。读到奇数项说明不是本算子能消费的形态，上抛由
		// AllotPD 回退重试（与「语境项被签出时空 Get」同一处理口径）。
		if ((CompactDomain || OldCompactDomain)) {
			unsigned int PkSz0 = GetEleOrderSize(CompactSource);
			bool ShapeOk = PkSz0 >= 5 && (PkSz0 % 2) == 1;
			if (!ShapeOk) {
				fprintf(stderr, "[BKS] bad-shape pksz=%u (expect odd>=5) -> retry%c",
					PkSz0, 10);
				fflush(stderr);
				Element RetryExc;
				throw RetryExc;
			}
		}
		// ===== 把压缩域展开成算子期望的形态 =====
		// 展开后：{ BCR, 键1,SLM1, ..., Engine, ACM }
		// ACM 在压缩域里没有承载位（ServiceRouteDomain 只交付 BCR/
		// 键对/Engine），取空元素顶住——下游 AskAddress 遇空分配器会走
		// "无分配器"分支，而不是把 Engine 当分配器乱写。
		Element ExpandedDomain;
		if (CompactDomain || OldCompactDomain) {
			Element& Pk = CompactSource;
			unsigned int PkSz = GetEleOrderSize(Pk);
			if (SvcDiagFOn()) {
				Element& P0 = GetEleOrder(Pk, 0);
				fprintf(stderr, "[BKC4] pk0 sz=%u ks=%p ord=%d pksz=%u n=%u%c",
					(unsigned)P0.Size, (void*)P0.KeySpace,
					(int)ElementOrderSetTest(P0, ElementOrderSet), PkSz,
					ElementOrderSetTest(P0, ElementOrderSet) ? (unsigned)GetEleOrderSize(P0) : 0u, 10);
				fflush(stderr);
			}
			// 尾部一格是 Engine（若最后一项是序且带 QuestionMap），
			// 否则视为没有 Engine 承载位——按空值处理。
			// 布局 `[0]=BCR, [1..2N]=键对, [2N+1]=Engine, [2N+2]=ACM`。
			// 从**末尾往前**认 Engine：它必须带 QuestionMap 子序。
			auto LooksLikeEng = [&](unsigned int Idx) -> bool {
				if (Idx >= PkSz) return false;
				try {
					Element& C = GetEleOrder(Pk, Idx);
					return C.KeySpace != nullptr &&
						ElementOrderSetTest(C, ElementOrderSet) &&
						GetEleOrderSize(C) > KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap &&
						GetEleOrder(C, KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap).KeySpace != nullptr;
				}
				catch (...) { return false; }
			};
			unsigned int EngAt = 0;
			bool HasEng = false;
			bool HasAcm = false;
			// 先试 `[PkSz-2]`（带 ACM），再试 `[PkSz-1]`（不带 ACM）。
			if (PkSz >= 2 && LooksLikeEng(PkSz - 2)) { EngAt = PkSz - 2; HasEng = true; HasAcm = true; }
			else if (LooksLikeEng(PkSz - 1)) { EngAt = PkSz - 1; HasEng = true; HasAcm = false; }
			unsigned int PairN = HasEng ? (EngAt - 1) / 2 : (PkSz - 1) / 2;
			Element EU, EO;
			NewUIntElementFunction(EmptyElement, EU);
			GetUIntElement(EU) = 1 + PairN * 2 + 2;
			UIntNewElementOrderFunction(EU, EO);
			ReleaseElementFunction(EmptyElement, EU);
			// ExpandedDomain.~Element() 仅释放外层 char[] 缓冲而不析构子槽，
			// 因此子槽全部用浅视图 |=：既避免在全部路由 SLM/ACM 上做危险深拷贝，
			// 也避免子缓冲泄漏；实际选中的那一条 SLM 在构建前会单独 CopyElement。
			GetEleOrder(EO, 0) |= GetEleOrder(Pk, 0);
			for (unsigned int PI = 0; PI < PairN * 2; PI++) {
				Element& Src = GetEleOrder(Pk, 1 + PI);
				if (Src.KeySpace == nullptr) continue;
				GetEleOrder(EO, 1 + PI) |= Src;
			}
			// [1+2n] Engine：两参域 `{BKDom, Engine}` 时优先取 Domain[1] 实时引擎本体
			bool LiveDomEng = false;
			if (CompactDomain && GetEleOrderSize(Domain) == 2) {
				try {
					Element& DE1 = GetEleOrder(Domain, 1);
					LiveDomEng = DE1.KeySpace != nullptr &&
						ElementOrderSetTest(DE1, ElementOrderSet) &&
						GetEleOrderSize(DE1) > KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap &&
						GetEleOrder(DE1, KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap).KeySpace != nullptr;
				}
				catch (...) { LiveDomEng = false; }
			}
			if (LiveDomEng) GetEleOrder(EO, 1 + PairN * 2) |= GetEleOrder(Domain, 1);
			else if (HasEng) GetEleOrder(EO, 1 + PairN * 2) |= GetEleOrder(Pk, EngAt);
			// [Size-1] ACM：浅视图即可（下游立即重绑到实时 QuestionFlowMap）
			if (HasAcm) {
				GetEleOrder(EO, 1 + PairN * 2 + 1) |= GetEleOrder(Pk, EngAt + 1);
			}
			ExpandedDomain &= EO;
			// 读数分层：PairN 是容量，realN 是真正搬过去的组数。
			unsigned int RealN = 0;
			for (unsigned int PI = 0; PI < PairN * 2; PI += 2) {
				if (GetEleOrder(ExpandedDomain, 1 + PI).KeySpace != nullptr) RealN++;
			}
			if (SvcDiagFOn()) {
				fprintf(stderr, "[BKE] expand compact pksz=%u n=%u real=%u eng=%d -> domsz=%u%c",
					PkSz, PairN, RealN, (int)HasEng,
					(unsigned)GetEleOrderSize(ExpandedDomain), 10);
				fflush(stderr);
			}
		}
		// 单序包装域：脚本以单一序元素传整体域
		// （RouteDomain 组装的 {BCR, 键,SLM ×N, Engine, ACM}）时解包一层。
		// 常规多参域恒 >=5 元素且 [0]=BCR 非裸序，不会误判。
		//
		// 必须限深：解包是"若 Domain 只有 1 个元素且它是序、且它 >=5 项，
		// 就再往下解一层"。当 Domain[0] 恰好又是长度 1 的序、其 [0] 仍满足
		// 条件时，这一行会无限自递归——实测栈里同一地址
		// (SolutionBootstrap +0x8E6) 连续出现 6 层，随后在 +0x95A 解引用
		// 越界 KeySpace → [GV] av=addr=FFFFFFFFFFFFFFFF，post 直接返回失败。
		// 解包本意只有"剥一层包装"，因此只允许 1 次。
		static thread_local unsigned int s_UnwrapDepth = 0;
		// 解包条件必须连**子序描述符本身**一起验：`{}`（2 项空序）满足
		// ElementOrderSetTest，但它的子槽全是 nullptr；再加只限 1 层的
		// depth 保护，递归进去形参就指向一份临时对象，返回时已释放——
		// 表现为在构建器内部踩 AV（[AMD] am[1] sz=9，即本轮 Range 的
		// UInt 描述符），读数全指向"构建器坏了"。
		// 压缩域已在上面展开，这里只处理"裸序包装"。
		Element& Unwrap0 = GetEleOrder(Domain,  0);
		if (!CompactDomain && !OldCompactDomain &&
			GetEleOrderSize(Domain) == 1 &&
			ElementOrderSetTest(Unwrap0, ElementOrderSet) &&
			Unwrap0.KeySpace != nullptr &&
			GetEleOrderSize(Unwrap0) >= 5 &&
			s_UnwrapDepth < 1) {
			s_UnwrapDepth++;
			bool R = BootstrapBuildKeyedSolutionFunction(Unwrap0, Range);
			s_UnwrapDepth--;
			return R;
		}
		// 压缩域展开结果由下面的 WorkDomain 接管（后续按展开形态取槽）。
		if (SvcDiagFOn()) { fprintf(stderr, "[BKA] s1 domsz=%u%c", GetEleOrderSize(Domain), 10); fflush(stderr); }
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (SvcDiagFOn()) { fprintf(stderr, "[BKA] s2%c", 10); fflush(stderr); }
		using namespace BootstrapCatchResult_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;


		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		SvcDiagF("[BKA] s3\n"); fflush(stderr);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;
		SvcDiagF("[BKA] s4\n"); fflush(stderr);

		// Domain = {BCR, 键1,SLM1, ..., 键N,SLMN, 引擎, ACM}——键对
		// 覆盖基础设施全部键控解法（循环/分派/构建/收尾A/注销A/收尾B/注销B）。
		// Domain = {BCR, 键,SLM ×N, 引擎, ACM[, APosted[, BPosted]]}——
		// 尾部标志数 = 尺寸-17（完整 19 元素布局）或 0（5 元素最小布局
		// {BCR, 键, SLM, 引擎, ACM}，收尾解法自驱动认领注销键时用）。
		// APosted 为真时跳过 pair1/2（分派/构建）；BPosted 为真时连
		// pair0（循环）也跳过——循环不再繁殖迭代。
		// ===== 形状普查（一次性看清全部槽）=====
		// 只打 Domain 全部槽的 Size/KeySpace/首字节：判断"参数绑定是否错位"
		// 不需要任何猜测——错位的表现是某个槽的尺寸恰好等于**别的**参数的
		// 尺寸，且位置整体偏移。
		if (SvcDiagFOn()) {
			unsigned int DN = GetEleOrderSize(Domain);
			fprintf(stderr, "[DOMX] n=%u dks=%p dsz=%u:", DN, (void*)Domain.KeySpace,
				(unsigned)Domain.Size);
			for (unsigned int DI = 0; DI < DN && DI < 8; DI++) {
				Element& D = GetEleOrder(Domain, DI);
				unsigned int B0 = 0;
				if (D.KeySpace != nullptr && D.Size > 0)
					B0 = (unsigned char)D.KeySpace[0];
				fprintf(stderr, " [%u sz=%u ks=%p b0=%02X]", DI, (unsigned)D.Size,
					(void*)D.KeySpace, B0);
			}
			fputc(10, stderr);
			fflush(stderr);
		}
		// 展开域存在时，后续全部取槽都走它
		Element& WorkDomain = (CompactDomain || OldCompactDomain) ? ExpandedDomain : Domain;
		unsigned int DomainSize = GetEleOrderSize(WorkDomain);

		// Tail Bool elements are the posted-flags (APosted/BPosted/...);
		// the pair count is no longer fixed (context-construct pair
		// inserted between build and cleanup), so count flags by type.
		unsigned int FlagCount = 0;
		while (FlagCount + 3 <= DomainSize &&
			BoolSetTest(GetEleOrder(WorkDomain,  DomainSize - 1 - FlagCount), BoolSet)) {
			FlagCount++;
		}
		SvcDiagF("[BKA] s5 flags=%u\n", FlagCount); fflush(stderr);
		// 域形状守卫：`DomainSize` 必须至少容纳
		// `{ BCR, 1对键值, Engine, ACM }` 五格，否则下面的
		// `DomainSize - 2 - FlagCount - 1` 会发生无符号下溢
		// （实测 `DomainSize=2` → `PairNumber=2147483647`，
		// 后续按 21 亿组取键 → 越界读，组数完全失真）。
		// 这里把"压缩域没命中 + 域太小"当成可重试状态上抛，
		// 由 AllotPD 回退为 Tractable 留到下一轮——那时
		// 生产者（ServiceRouteDomain）已把 `BKDom` 写回 EES。
		if (DomainSize < 2 + FlagCount + 1 + 2) {
			fprintf(stderr, "[BKS] domain-too-small domsz=%u flags=%u compact=%d old=%d -> retry%c",
				DomainSize, FlagCount, (int)CompactDomain, (int)OldCompactDomain, 10);
			fflush(stderr);
			Element RetryExc;
			throw RetryExc;
		}
		unsigned int PairNumber = (DomainSize - 2 - FlagCount - 1) / 2;
		// 入口检查：按展开域的取法列出每组键
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BKP] n=%u:", PairNumber);
			for (unsigned int mk = 0; mk < PairNumber && mk < 4; mk++) {
				Element& KE = GetEleOrder(WorkDomain, 1 + mk * 2);
				fprintf(stderr, " [%u sz=%u ", mk, (unsigned)KE.Size);
				if (KE.KeySpace != nullptr) {
					for (unsigned int kc = 0; kc < KE.Size && kc < 24; kc++) {
						unsigned char ch = (unsigned char)KE.KeySpace[kc];
						fputc((ch >= 32 && ch < 127) ? (int)ch : (int)'?', stderr);
					}
				}
				fputc(']', stderr);
			}
			fputc(10, stderr); fflush(stderr);
		}
		bool CleanupStarted = FlagCount >= 1 &&
			!NullElementSetTest(GetEleOrder(WorkDomain,  DomainSize - FlagCount), NullElementSet) &&
			GetBoolElement(GetEleOrder(WorkDomain,  DomainSize - FlagCount));
		bool CleanupFinal = FlagCount >= 2 &&
			!NullElementSetTest(GetEleOrder(WorkDomain,  DomainSize - FlagCount + 1), NullElementSet) &&
			GetBoolElement(GetEleOrder(WorkDomain,  DomainSize - FlagCount + 1));
		// Engine 槽必须**先验形状再取子项**：域少一项（或键对与
		// DomainSize 不同步）时 `DomainSize-2-FlagCount` 会落到键/BCR 上，
		// 对那个元素取 KRSPDZ_QuestionMap 就是野偏移，直接 AV——而且崩在
		// 这里时 [BKA] s1 之后一条读数都没有，只能看到 [AMD]。
		if (DomainSize < 3 || DomainSize < 2 + FlagCount) {
			fprintf(stderr, "[BKA] reject-shape domsz=%u flags=%u%c",
				DomainSize, FlagCount, 10);
			fflush(stderr);
			return true;
		}
		// ★ 域结构在这里是**两种**：
		//   A) {BCR, 键,SLM ×N, Engine, ACM}      —— 完整构建域（N>=1）
		//   B) {BCR, BKDom, Engine}               —— 只有"压缩后的 BKDom"，无 ACM
		// 旧代码无条件按 A 取 `DomainSize-2-FlagCount` 当 Engine、
		// `DomainSize-1-FlagCount` 当 ACM，于是 B 形态下 Engine 取到 BKDom、
		// ACM 取到 Engine —— 两者都是合法序，形状测试全过，只是**语义全错**：
		// `GetEleOrder(BKDom, KRSPDZ_QuestionMap)` 拿到的是路由表的第 0 项，
		// 表现为 qfmsz=0、地址分配器 rebind newok=0、一个节点都建不出来。
		// 判据：Engine 是 KRSPDZ，BKDom 不是——用它区分 A/B 而不是靠长度猜。
		// 判据不能用 KRSPollingDrivenZeroTest：它只判"是不是序"
		// （`ElementOrderSetTest(Ele) → return true`），BKDom/SLM 这些
		// 合法序**全部**会通过 —— 实测 A(1)=1 B(2)=1，判别永远不生效，
		// Engine 于是恒取到 Domain[DomainSize-2]，B 形态下就是 BKDom。
		// 真正的判据是"这一槽里有 QuestionMap 这个子序"：
		// 只有引擎有 KRSPDZ_QuestionMap，BKDom/SLM 没有。
		auto LooksLikeEngine = [&](unsigned int Idx) -> bool {
			if (Idx >= DomainSize) return false;
			Element& C = GetEleOrder(WorkDomain, Idx);
			if (!ElementOrderSetTest(C, ElementOrderSet) || C.KeySpace == nullptr ||
				GetEleOrderSize(C) <= KRSPDZ_QuestionMap) return false;
			Element& Q = GetEleOrder(C, KRSPDZ_QuestionMap);
			return ElementOrderSetTest(Q, ElementOrderSet) && Q.KeySpace != nullptr &&
				GetEleOrderSize(Q) >= 3;
		};
		unsigned int EngIdx = DomainSize - 2 - FlagCount;
		{
			bool A = LooksLikeEngine(EngIdx);
			bool B = LooksLikeEngine(DomainSize - 1);
			if (SvcDiagFOn()) {
				fprintf(stderr, "[DOMG] domsz=%u flags=%u A(%u)=%d B(%u)=%d%c",
					DomainSize, FlagCount, EngIdx, (int)A, DomainSize - 1, (int)B, 10);
				fflush(stderr);
			}
			if (!A && B) EngIdx = DomainSize - 1;   // B 形态：Engine 在最后一槽
		}
		Element& Engine = GetEleOrder(WorkDomain,  EngIdx);
		if (Engine.KeySpace == nullptr ||
			GetEleOrderSize(Engine) <= KRSPDZ_SolutionManager ||
			!KRSPollingDrivenZeroTest(Engine, KRSPollingDrivenZero)) {
			fprintf(stderr, "[BKA] reject-engine domsz=%u flags=%u engsz=%u engks=%p%c",
				DomainSize, FlagCount, (unsigned)GetEleOrderSize(Engine),
				(void*)Engine.KeySpace, 10);
			fflush(stderr);
			return true;
		}
		// B 形态没有 ACM 槽：用 EmptyElement（合法的空元素）顶住，
		// 下游 AskAddress 会在 `AddressCreater.KeySpace == nullptr` 处
		// 走"无分配器"分支，而不是拿 Engine 当分配器乱写。
		Element& QuestionFlowMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
		Element& SolutionManager = GetEleOrder(Engine,  KRSPDZ_SolutionManager);
		Element& EES = GetEleOrder(Engine,  KRSPDZ_EES);
		Element& AddressCreater = (EngIdx == DomainSize - 1)
			? EmptyElement : GetEleOrder(WorkDomain,  DomainSize - 1 - FlagCount);
		Element& CatchResult = GetEleOrder(WorkDomain,  0);
		// The address allocator is bound once, at inspire.start, to the QFM that
		// existed then. On a re-armed engine that stored QFM can be a different
		// object from the live one, so ExpandQuestionFlowMap bumps the wrong map:
		// the requested addresses never land in QuestionFlowMap and
		// SolutionReplace drops every new node on its Addr >= QFEnd guard, leaving
		// the built solution with an undeployed graph (nodes=[a,a)).
		// Rebind before each build so allocation and replacement share one map.
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BKW] acmks=%p acmsz=%u acmn=%u%c",
				(void*)AddressCreater.KeySpace, (unsigned)AddressCreater.Size,
				(unsigned)GetEleOrderSize(AddressCreater), 10);
			fflush(stderr);
		}
		try {
			using namespace AddressCreaterManager_Struct;
			// 压缩域不携带 ACM（只有 BCR/BKDom/Engine 三项），
			// 此处 AddressCreater 是 EmptyElement。对空元素取
			// ACM_QuestionFlowMap 就是野偏移（实测 [AMD] AV）。
			// 无分配器时跳过重绑：下游 AskAddress 会走“无分配器”分支。
			if (AddressCreater.KeySpace == nullptr ||
				!ElementOrderSetTest(AddressCreater, ElementOrderSet) ||
				GetEleOrderSize(AddressCreater) <= ACM_QuestionFlowMap) {
				throw 0;
			}
			Element& ACMQ = GetEleOrder(AddressCreater,  ACM_QuestionFlowMap);
			// 形状不对时必须重绑：地址分配器若仍指向旧的 QFM 对象，扩展会把
			// 页加到另一个地图上，再用那些地址去 NewQuestionNode 就是 AV
			// （实证 0xC0000005 @ BootstrapBuildKeyedSolution+0xE86 ->
			//  NewQuestionNode+0x165，表现为 [BKC] built=0 且不报错）。
			bool SameObj = ElementOrderSetTest(ACMQ, ElementOrderSet) &&
				ElementOrderSetTest(QuestionFlowMap, ElementOrderSet) &&
				ACMQ.KeySpace == QuestionFlowMap.KeySpace;
			if (!SameObj) {
				SvcDiagF("[ACM] rebind old=%p new=%p oldok=%d newok=%d%c",
					(void*)ACMQ.KeySpace, (void*)QuestionFlowMap.KeySpace,
					(int)ElementOrderSetTest(ACMQ, ElementOrderSet),
					(int)ElementOrderSetTest(QuestionFlowMap, ElementOrderSet), 10);
				fflush(stderr);
				ZeroElementFunction(EmptyElement, ACMQ);
				CopyElementFunction(QuestionFlowMap, ACMQ);
			}
		}
		catch (...) {}
		SvcDiagF("[BKA] s6 engsz=%u qfmsz=%u slmsz=%u eesz=%u crsz=%u\n",
			GetEleOrderSize(Engine), GetEleOrderSize(QuestionFlowMap),
			GetEleOrderSize(SolutionManager), GetEleOrderSize(EES),
			GetEleOrderSize(CatchResult)); fflush(stderr);

		// 两趟：先构建其余键控解法，最后构建下一轮循环（键对 0）——
		// 下一轮循环一经登记即可能并发运行并重写 BCR。
		unsigned int BCRCount = GetEleOrderSize(CatchResult);
		if (SvcDiagFOn()) {
			fprintf(stderr, "[BK] enter domsz=%u flags=%u pairs=%u bcr=%u crks=%p crsz=%u%c",
				DomainSize, FlagCount, PairNumber, BCRCount,
				(void*)CatchResult.KeySpace, (unsigned)CatchResult.Size, 10);
			fflush(stderr);
		}
		SvcDiagF("[BK] dmn ks=%p sz=%u\n", (void*)Domain.KeySpace, Domain.Size);
		fflush(stderr);
		fflush(stderr);
		for (unsigned int Pass = 0; Pass < 2; Pass++)
		for (unsigned int midI = 0; midI < BCRCount; midI++) {
			Element& Item = GetEleOrder(CatchResult,  midI);
			if (NullElementSetTest(Item, NullElementSet)) {
				SvcDiagF("[BK] it=%u null-item\n", midI); fflush(stderr);
				continue;
			}
			{
				Element& mi = GetEleOrder(Item,  BCR_MapInformation);
			}

			Element Node;
			CopyElementFunction( GetEleOrder(Item,  BCR_NodeAddress), GetEleOrder(ParaPair,  0));
			GetEleOrder(ParaPair,  1) |= QuestionFlowMap;
			try {
				ReadQuestionFlowMapFunction(ParaPair, Node);
			}
			catch (Element&) {
				SvcDiagF("[BK] it=%u read-throw\n", midI); fflush(stderr);
				ZeroElementFunction(EmptyElement, Node);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				continue;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

			// 捕获与执行之间节点可能已被引擎并发移除——失配条目跳过。
			if (NullElementSetTest(Node, NullElementSet)) {
				SvcDiagF("[BK] it=%u null-node a=%u\n", midI, GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress))); fflush(stderr);
				continue;
			}
			// 已开工黑名单（consume-once）：同一实例只允许启动一次构造。
			// 匹配通过的占位即使还在图里（reap 尚未生效，或本轮 Pass1 又扫到）
			// 也不得重复选用——否则堆出多份相同子图、彼此互为前驱，谁也落不定。
			{
				unsigned int BkA = GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress));
				if (BootstrapIsConstructing(BkA)) {
					static std::set<unsigned int> BkSeen;
					if (BkSeen.size() < 128 && BkSeen.insert(BkA).second) {
						fprintf(stderr, "[BKB] skip-built a=%u\n", BkA);
						fflush(stderr);
					}
					ZeroElementFunction(EmptyElement, Node);
					continue;
				}
			}
			// BCR 项里的 MI 是捕获时写入的浅绑定视图，捕获链并发轮次下会被
			// 后续挂起覆写（滞后一拍），直接按它匹配会构建出上一个挂起的
			// 解法（例如 MathUIntInit 挂起被建成 CalcCompute 实例）。与实时
			// 节点 MI 比对，不一致即放弃本项，交给下面的实时挂起链自愈段。
			// BCR 项的 MI 是捕获时写入的浅绑定视图，捕获链并发轮次下会被
			// 后续挂起覆写（滞后一拍）。下面匹配/字典查找一律改用实时节点
			// 的 MI，避免按陈旧 MI 构建出上一个挂起的解法（MathUIntInit
			// 挂起被建成 CalcCompute 实例）。
			SvcDiagF("[BK] item=%u addr=%u pairs=%u\n",
				midI,
				GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)),
				PairNumber);
			fflush(stderr);
			bool MatchedAny = false;

			for (unsigned int midK = 0; midK < PairNumber; midK++) {
				if ((midK == 0) != (Pass == 1)) {
					continue;
				}
				// 收尾已启动 → 分派/构建键不再构建；收尾B 已抛出 →
				// 循环再入键也不再构建。
				if (CleanupStarted && midK >= 1 && midK <= 3) {
					continue;
				}
				if (CleanupFinal && midK == 0) {
					continue;
				}
				SvcDiagF("[BK] it=%u cmp k=%u pre mi=%u/%p dk=%u/%p\n", midI, midK,
					GetEleOrderSize(GetEleOrder(Node,  MapInformation)),
					(void*)GetEleOrder(Node,  MapInformation).KeySpace,
					GetEleOrderSize(GetEleOrder(WorkDomain,  1 + midK * 2)),
					(void*)GetEleOrder(WorkDomain,  1 + midK * 2).KeySpace); fflush(stderr);
				if (SvcDiagFOn()) {
					fprintf(stderr, "[BKT] it=%u k=%u pre nk=%d dk=%d%c", midI, midK,
						GetEleOrder(Node,  MapInformation).KeySpace != nullptr,
						GetEleOrder(WorkDomain,  1 + midK * 2).KeySpace != nullptr, 10);
					fflush(stderr);
				}
				CopyElementFunction( GetEleOrder(Node,  MapInformation), GetEleOrder(ParaPair,  0));
				if (SvcDiagFOn()) {
					fprintf(stderr, "[BKT] it=%u k=%u copied%c", midI, midK, 10); fflush(stderr);
				}
				SvcDiagF("[BK] it=%u cmp k=%u copied\n", midI, midK);
				GetEleOrder(ParaPair,  1) |= GetEleOrder(WorkDomain,  1 + midK * 2);
				SvcDiagF("[BK] it=%u cmp k=%u eq\n", midI, midK);
				ElementEqualFunction(ParaPair, BoolElement);
				SvcDiagF("[BK] it=%u cmp k=%u eqdone\n", midI, midK);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				SvcDiagF("[BK] it=%u cmp k=%u zdone\n", midI, midK);

				if (!GetBoolElement(BoolElement)) {
					if (SvcDiagFOn()) {
						std::string NK, DK;
						try { NK = BsKeyText(GetEleOrder(Node,  MapInformation)); } catch (...) {}
						try { DK = BsKeyText(GetEleOrder(WorkDomain,  1 + midK * 2)); } catch (...) {}
						fprintf(stderr, "[BKD] nomatch it=%u k=%u node=%s domain=%s%c",
							midI, midK, NK.c_str(), DK.c_str(), 10);
						fflush(stderr);
					}
					continue;
				}
				MatchedAny = true;
				if (SvcDiagFOn()) {
					std::string MK;
					try { MK = BsKeyText(GetEleOrder(Node,  MapInformation)); } catch (...) {}
					fprintf(stderr, "[BKD] matched it=%u k=%u key=%s%c",
						midI, midK, MK.c_str(), 10);
					fflush(stderr);
				}

				
				// 解法槽参数经叶子 {语境,键} 已被 PD 解析为 SLM 元素本体。
				Element& SLM = GetEleOrder(WorkDomain,  2 + midK * 2);
				if (SvcDiagFOn()) {
					fprintf(stderr, "[BKY] k=%u dn=%u slmks=%p slmsz=%u%c",
						midK, (unsigned)GetEleOrderSize(Domain),
						(void*)SLM.KeySpace, (unsigned)SLM.Size, 10);
					fflush(stderr);
				}
				{
					// 逐段指纹：SLM 从 Domain 取出时的形状。若这里已是
					// first=0 second=1，说明截断发生在"进工厂之前"，
					// 与工厂/深拷贝无关。
					using namespace SolutionLanguageExplainManager_Struct;
					using namespace SolutionLanguageNodeOrder_Struct;
					unsigned int SF = 0, SS = 0;
					try {
						// 只有**至少 3 项**的 SLM 才可能是 SLM：2 项的 {} 是
						// 合法空序，其子槽是 nullptr，读 SLNO_End 即 AV。
						if (SLM.KeySpace != nullptr &&
							ElementOrderSetTest(SLM, ElementOrderSet) && GetEleOrderSize(SLM) >= 3 &&
							GetEleOrderSize(SLM) > SL_SecoundMap) {
							Element& F2 = GetEleOrder(SLM,  SL_FirstMap);
							if (F2.KeySpace != nullptr &&
								ElementOrderSetTest(F2, ElementOrderSet) && GetEleOrderSize(F2) > SLNO_Parameter) {
								Element& PF = GetEleOrder(F2,  SLNO_Parameter);
								if (PF.KeySpace != nullptr &&
									ElementOrderSetTest(PF, ElementOrderSet) && GetEleOrderSize(PF) > SLNO_End &&
									GetEleOrder(PF, SLNO_End).KeySpace != nullptr &&
									GetEleOrder(PF, SLNO_End).Size >= sizeof(unsigned int))
									SF = GetUIntElement(GetEleOrder(PF,  SLNO_End));
							}
							Element& S3 = GetEleOrder(SLM,  SL_SecoundMap);
							if (S3.KeySpace != nullptr &&
								ElementOrderSetTest(S3, ElementOrderSet) && GetEleOrderSize(S3) > SLNO_Parameter) {
								Element& PS = GetEleOrder(S3,  SLNO_Parameter);
								if (PS.KeySpace != nullptr &&
									ElementOrderSetTest(PS, ElementOrderSet) && GetEleOrderSize(PS) > SLNO_End &&
									GetEleOrder(PS, SLNO_End).KeySpace != nullptr &&
									GetEleOrder(PS, SLNO_End).Size >= sizeof(unsigned int))
									SS = GetUIntElement(GetEleOrder(PS,  SLNO_End));
							}
						}
					}
					catch (...) {}
					fprintf(stderr, "[BKS] dom-slm first=%u second=%u sz=%u%c", SF, SS, SLM.Size, 10);
					fflush(stderr);
				}

				SvcDiagF("[BK] item=%u key=%u slmTest=%d\n",
					midI, midK,
					(int)SolutionLanguageExplainManagerSetTest(SLM, SolutionLanguageExplainManager));
				fflush(stderr);

				if (SolutionLanguageExplainManagerSetTest(SLM, SolutionLanguageExplainManager)) {
					// 在飞门控：同任务键已有活跃链则本轮跳过——不结算不
					// 摘除，挂起节点待链尾 BootstrapSemRelease 置闲后由
					// 后轮捕获再抛出。原子试取即"抛链置忙"决定点。
					if (BootstrapInspireSemGateOn() &&
						!BootstrapInspireSemAcquireEl(
							GetEleOrder(Node,  MapInformation))) {
						BsSemLog( "[SEM] bk-skip busy it=%u\n", midI);
						fflush(stderr);
						break;
					}

					// 先认领（节点迁出 Pending 链）再构建——认领失败说明
					// 已被其他轮次认领，跳过以免重复替换同一节点。
					bool Claimed = false;
					{
						Element SettleDomain;
						GetUIntElement(UIntElement) = 3;
						UIntNewElementOrderFunction(UIntElement, SettleDomain);
						GetBoolElement(BoolElement) = false;
						GetEleOrder(SettleDomain,  0) |= Engine;
						GetEleOrder(SettleDomain,  1) |= BoolElement;
						GetEleOrder(SettleDomain,  2) |= GetEleOrder(Item,  BCR_NodeAddress);
						Element SettleRange;
						BootstrapSettleCatchItemFunction(SettleDomain, SettleRange);
						Claimed = GetBoolElement(SettleRange);
						ReleaseElementFunction(EmptyElement, SettleRange);
						ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain,  1));
						ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain,  2));
						ReleaseElementFunction(EmptyElement, SettleDomain);
					}
					fprintf(stderr, "[BKC5] item=%u a=%u claimed=%d%c", midI,
						GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)), (int)Claimed, 10);
					fflush(stderr);
					if (!Claimed) {
						// already-claimed stale item: skip it, do NOT break --
						// break dropped this request's own key further down
						// the catch list and starved every later call.
						BootstrapInspireSemReleaseEl(
							GetEleOrder(Node,  MapInformation));
						continue;
					}
					if (BootstrapHealBuiltHit(Engine,
						GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)), Node)) {
						BootstrapInspireSemReleaseEl(
							GetEleOrder(Node,  MapInformation));
						SvcDiagF("[BK] item=%u already-built a=%u\n", midI,
							GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
						fflush(stderr);
						break;
					}
					// ConstructAPNodeOrder 就地改写 SLM 的 A/P 序——若直传
					// 路由表 SLM（Domain 引用），首次构建后即被改造，第二次
					// 重复构建会产残缺解法（SolutionState 等槽越界 SEH）。
					// 深拷贝传入，路由表 SLM 保持原样可复用。
					// Shallow top copy only: ConstructAPNodeOrder rewrites
					// just the SL_APNode sub-order, which BBI swaps for an
					// owned deep copy. Full DeepCopy walks heterogeneous
					// slots (KRS refs/leaf pairs) and AVs on route SLMs.
					Element SLMCopy;
					CopyElementFunction(SLM, SLMCopy);
					// 开工登记（黑名单）：匹配已通过、即将用解决方案管理构造解法。
					// 必须在调用前落账——构造期间可能耗时/抛异常/SEH，事后登记
					// 会留下"构造过但没记账"的窗口，下轮再选中就堆第二份子图。
					BootstrapMarkConstructing(GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
					fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr);
					bool Built = false;
					unsigned int ScopeE0 = BsDbgQfmEnd(QuestionFlowMap);
					Element SolV1;
					// 进构建器前的形状闸 + 常开指纹：空 Engine/SolutionManager/
					// 地址分配器/BCR 都会让构建器在内部解引用崩掉，而外层只能
					// 看到 [AMD] AV，读数全指向"构建器坏了"。这里先判形状，
					// 缺一即拒绝并如实报出缺的是哪一项。
					{
						bool EngOk = ElementOrderSetTest(Engine, ElementOrderSet) &&
							Engine.KeySpace != nullptr &&
							GetEleOrderSize(Engine) > KRSPDZ_SolutionManager;
						bool QfmOk = ElementOrderSetTest(QuestionFlowMap, ElementOrderSet) &&
							QuestionFlowMap.KeySpace != nullptr;
						bool SmOk = ElementOrderSetTest(SolutionManager, ElementOrderSet) &&
							SolutionManager.KeySpace != nullptr;
						bool AcmOk = ElementOrderSetTest(AddressCreater, ElementOrderSet) &&
							AddressCreater.KeySpace != nullptr;
						fprintf(stderr,
							"[BKG] pre a=%u eng=%d(%u) qfm=%d(%u) sm=%d(%u) acm=%d(%u) bcr=%u slm=%u%c",
							GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)),
							(int)EngOk, (unsigned)GetEleOrderSize(Engine),
							(int)QfmOk, (unsigned)GetEleOrderSize(QuestionFlowMap),
							(int)SmOk, (unsigned)GetEleOrderSize(SolutionManager),
							(int)AcmOk, (unsigned)GetEleOrderSize(AddressCreater),
							(unsigned)GetEleOrder(Range, 0).Size,
							(unsigned)SLMCopy.Size, 10);
						fflush(stderr);
						// ACM 不参与形状闸：压缩域（`ServiceRouteDomain` 交付的
						// BKDom）本来就不携带地址分配器，构建器对空分配器
						// 有专门分支（`AddressCreater.KeySpace == nullptr` 时跳过
						// 重绑、下游 AskAddress 走"无分配器"路径）。把它当必需项
						// 会让每一份压缩域都被 `[BKG] skip-shape a=8` 挡掉：
						// 匹配成功、认领成功、构建一次都不发生。
						if (!EngOk || !QfmOk || !SmOk) {
							BootstrapInspireSemReleaseEl(
								GetEleOrder(Node,  MapInformation));
							fprintf(stderr, "[BKG] skip-shape a=%u%c",
								GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)), 10);
							fflush(stderr);
							continue;
						}
					}
					Built = BsBuildInspireGuarded(
						GetEleOrder(Item,  BCR_NodeAddress), SLMCopy,
						Engine, QuestionFlowMap, SolutionManager, AddressCreater, EES,
						&SolV1);
					std::vector<unsigned int> Added1;
					if (Built) {
						BsDbgCollectAddedAddrs(SolV1, Added1);
						unsigned int ParentA1 = GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress));
						BootstrapBranchFilterNotifyNodeBuilt(ParentA1);
						for (unsigned int AA1 : Added1) {
							if (AA1 != ParentA1) {
								BootstrapBuiltBlacklistForget(AA1);
								BootstrapHealBuiltForget(AA1);
							}
						}
						// 地址收集失败 = 解法"建了但一个节点都没落地"，
						// 这是后继全部 TraUntractable 的最隐蔽来源（构建返回
						// 成功、占位被消费、子图却空）。两种情况必须分辨：
						//   addnode-none  —— Solution_AddNode 为空（工厂没建出节点）
						//   dead-early    —— 节点**建了**但不在 Tractable 链上：
						//                    静态 .lan 工作节点本该 Tractable，
						//                    被写成/归一成别的状态就永远不派单，
						//                    下游全部 [SCN] ante-wait 卡住。
						std::string Ks2;
						try {
							Element& MIE2 = GetEleOrder(Node,  QuestionNode_Struct::MapInformation);
							if (MIE2.KeySpace != nullptr && MIE2.Size > 0) {
								unsigned int KL2 = MIE2.Size;
								while (KL2 > 0 && MIE2.KeySpace[KL2 - 1] == 0) KL2--;
								Ks2.assign(MIE2.KeySpace, KL2);
							}
						}
						catch (...) {}
						if (Added1.empty()) {
							fprintf(stderr, "[BKC] addnode-none key=%s solks=%d solsz=%u%c",
								Ks2.c_str(), SolV1.KeySpace != nullptr,
								(unsigned int)SolV1.Size, 10);
							fflush(stderr);
						}
						else {
							unsigned int Dead = 0, Cnt = 0;
							for (unsigned int AA : Added1) {
								try {
									Element P3, A3, N3;
									NewOrderedPairFunction(EmptyElement, P3);
									NewUIntElementFunction(EmptyElement, A3);
									GetUIntElement(A3) = AA;
									GetEleOrder(P3,  0) |= A3;
									GetEleOrder(P3,  1) |= QuestionFlowMap;
									ReadQuestionFlowMapFunction(P3, N3);
									if (!NullElementSetTest(N3, NullElementSet)) {
										Cnt++;
										unsigned int ST = GetUIntElement(
											GetEleOrder(N3,  QuestionNode_Struct::MapActiveState));
										// 0x2 = Tractable（可执行）；0x100 位是启发占位，
										// 它们本就该停在不可执行链上，不计入。
										// 只有 0x2(Tractable) 是"已进执行链"；0x104/0x103 是设计上的
										// 启发占位（Untractable|Inspire / Pending|Inspire），
										// 它们本就停在不可执行链等前驱或等替换，不算死。
										unsigned int SK = ST & 0x107;
										if (SK != 0x002 && SK != 0x003 && SK != 0x004) Dead++;
									}
									ZeroElementFunction(EmptyElement, N3);
									ZeroElementFunction(EmptyElement, GetEleOrder(P3,  0));
									ZeroElementFunction(EmptyElement, GetEleOrder(P3,  1));
								}
								catch (...) {}
							}
							if (Cnt > 0 && Dead == Cnt) {
								fprintf(stderr, "[BKC] dead-early key=%s nodes=%u%c",
									Ks2.c_str(), Cnt, 10);
								fflush(stderr);
							}
							// 逐节点前驱指纹：子图节点"建了却没人接"时，唯一能
							// 分辨的是每个节点实例化后的 AntecedentQuestionOrder
							// 到底有没有值。空 = 该节点在图2 里没有图内前驱，
							// 也未被 SolutionReplace 接到父图 —— 永远不进执行链。
							{
								fprintf(stderr, "[BKC] nodes key=%s:", Ks2.c_str());
								for (unsigned int AA : Added1) {
									try {
										Element P3, A3, N3;
										NewOrderedPairFunction(EmptyElement, P3);
										NewUIntElementFunction(EmptyElement, A3);
										GetUIntElement(A3) = AA;
										GetEleOrder(P3,  0) |= A3;
										GetEleOrder(P3,  1) |= QuestionFlowMap;
										ReadQuestionFlowMapFunction(P3, N3);
										unsigned int AnteN = 0, St9 = 0xFFFF;
										if (!NullElementSetTest(N3, NullElementSet)) {
											AnteN = GetEleOrderSize(GetEleOrder(N3, 
												QuestionNode_Struct::AntecedentQuestionOrder));
											St9 = GetUIntElement(GetEleOrder(N3, 
												QuestionNode_Struct::MapActiveState));
										}
										fprintf(stderr, " %u(ante=%u,st=0x%X)", AA, AnteN, St9);
										// AntecedentQuestionOrder is an order of
										// {parameter slot, value} pairs. Printing each
										// value's shape is what separates "the value
										// did not arrive" from "the value arrived as
										// the parameter-order element itself" - the
										// latter is a 16-byte {Size, KeySpace} order
										// where a 4-byte UInt was expected.
										fprintf(stderr, "[BKCP] a=%u", AA);
										if (!NullElementSetTest(N3, NullElementSet)) {
											Element& DT = GetEleOrder(N3, 
												QuestionNode_Struct::DomainTree);
											Element& RT = GetEleOrder(N3, 
												QuestionNode_Struct::RangeTree);
											Element& PO = GetEleOrder(N3, 
												QuestionNode_Struct::PostQuestionOrder);
											fprintf(stderr, " po(sz=%u ord=%d n=%u)", PO.Size,
												ElementOrderSetTest(PO, ElementOrderSet) ? 1 : 0,
												GetEleOrderSize(PO));
											fprintf(stderr, " dt(sz=%u ord=%d n=%u) rt(sz=%u ord=%d n=%u)",
												DT.Size, ElementOrderSetTest(DT, ElementOrderSet) ? 1 : 0,
												GetEleOrderSize(DT),
												RT.Size, ElementOrderSetTest(RT, ElementOrderSet) ? 1 : 0,
												GetEleOrderSize(RT));
										}
										if (!NullElementSetTest(N3, NullElementSet)) {
											Element& AO2 = GetEleOrder(N3, 
												QuestionNode_Struct::AntecedentQuestionOrder);
											fprintf(stderr, " aonull=%d aoord=%d aosz=%u:",
												NullElementSetTest(AO2, NullElementSet) ? 1 : 0,
												ElementOrderSetTest(AO2, ElementOrderSet) ? 1 : 0,
												GetEleOrderSize(AO2));
											for (unsigned int AV = 0;
												AV < GetEleOrderSize(AO2); AV++) {
												Element& VE = GetEleOrder(AO2,  AV);
												unsigned int VV = (VE.KeySpace != nullptr &&
													VE.Size == 4) ? GetUIntElement(VE) : 0xFFFFFFFFu;
												fprintf(stderr, " [%u sz=%u ord=%d u=%u]",
													AV, VE.Size,
													ElementOrderSetTest(VE, ElementOrderSet) ? 1 : 0,
													VV);
											}
										}
										fputc(10, stderr);
										fflush(stderr);
										ZeroElementFunction(EmptyElement, N3);
										ZeroElementFunction(EmptyElement, GetEleOrder(P3,  0));
										ZeroElementFunction(EmptyElement, GetEleOrder(P3,  1));
									}
									catch (...) {}
								}
								fputc(10, stderr); fflush(stderr);
							}
						}
					}
					// 常开指纹：Built 为真但 Added 为空 = "解法登记成功却没建出
					// 任何节点"。此时占位被消费（0x103→已处理）、子图却没有落地，
					// 后继全部 TraUntractable，业务图既不排空也不推进——表现为
					// sandbox.step 卡在派单等待、allotBusy 长期不复位。
					// 这是最容易被误判成"链卡住"的不一致态，必须显式留痕。
					{
						unsigned int FMapEnd = 0, SMapEnd = 0;
						try {
							using namespace SolutionLanguageExplainManager_Struct;
							using namespace SolutionLanguageNodeOrder_Struct;
							Element& FM = GetEleOrder(SLM,  SL_FirstMap);
							Element& SM = GetEleOrder(SLM,  SL_SecoundMap);
							FMapEnd = GetUIntElement(GetEleOrder(GetEleOrder(FM,  SLNO_Parameter),  SLNO_End));
							SMapEnd = GetUIntElement(GetEleOrder(GetEleOrder(SM,  SLNO_Parameter),  SLNO_End));
						}
						catch (...) {}
						if (Built && Added1.empty()) {
							std::string Ks;
							try {
								Element& MIE = GetEleOrder(Node,  QuestionNode_Struct::MapInformation);
								if (MIE.KeySpace != nullptr && MIE.Size > 0) {
									unsigned int KL = MIE.Size;
									while (KL > 0 && MIE.KeySpace[KL - 1] == 0) KL--;
									Ks.assign(MIE.KeySpace, KL);
								}
							}
							catch (...) {}
							fprintf(stderr, "[BKE] empty-build key=%s fend=%u send=%u q0=%u q1=%u%c",
								Ks.c_str(), FMapEnd, SMapEnd, ScopeE0,
								BsDbgQfmEnd(QuestionFlowMap), 10);
							fflush(stderr);
						}
					}
					ZeroElementFunction(EmptyElement, SolV1);
					if (Built) {
						BootstrapDbgScopeNoteBuild(
							GetEleOrder(Node,  MapInformation), ScopeE0,
							BsDbgQfmEnd(QuestionFlowMap), SLM, QuestionFlowMap, Added1,
							GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
					}
					// 构建成功：解法经 SLMView 共享 SLMCopy 子树——所有权移交，
					// 只摘视图引用；失败才整体释放。
					SvcDiagF("[BK] item=%u built=%d\n", midI, (int)Built);
					fflush(stderr);
					// 占位消费指纹：构建前后 anchor 节点的状态字。若构建后
					// 它仍是 0x103（Pending|Inspire），说明"建了子链但没消费
					// 占位"，下一轮会再次捕获同一个占位——链看起来在推进，
					// 实际是同一层无限重建（QFM_End 缓慢增长、节点泄漏）。
					// 这三个值是"摘除判据"，作用域必须覆盖到下面的 reap 块。
					unsigned int BcA = GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress));
					unsigned int StNow = 0xFFFFFFFFu;
					bool BcAlive = false;
					{
						try {
							Element P2, A2, N2;
							NewOrderedPairFunction(EmptyElement, P2);
							NewUIntElementFunction(EmptyElement, A2);
							GetUIntElement(A2) = BcA;
							GetEleOrder(P2,  0) |= A2;
							GetEleOrder(P2,  1) |= QuestionFlowMap;
							try {
								ReadQuestionFlowMapFunction(P2, N2);
								BcAlive = !NullElementSetTest(N2, NullElementSet);
								if (BcAlive)
									StNow = GetUIntElement(GetEleOrder(N2,  QuestionNode_Struct::MapActiveState));
							}
							catch (...) {}
							ZeroElementFunction(EmptyElement, N2);
							ZeroElementFunction(EmptyElement, GetEleOrder(P2,  0));
							ZeroElementFunction(EmptyElement, GetEleOrder(P2,  1));
							ReleaseElementFunction(EmptyElement, P2);
							ReleaseElementFunction(EmptyElement, A2);
						}
						catch (...) {}
						fprintf(stderr, "[BKC] a=%u built=%d alive=%d st=0x%X added=%u%c",
							BcA, (int)Built, (int)BcAlive, StNow,
							(unsigned int)Added1.size(), 10);
						fflush(stderr);
					}
					if (Built) {
						ZeroElementFunction(EmptyElement, SLMCopy);
					}
					else {
						ReleaseElementFunction(EmptyElement, SLMCopy);
						// 构建未成即未抛链——信号量退回。
						BootstrapInspireSemReleaseEl(
							GetEleOrder(Node,  MapInformation));
						BsBuildFailBump(GetEleOrder(Node,  MapInformation),
							Engine, GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
					}
					if (Built && !Added1.empty()) {
						BsDiagStageSet(1);
						// 链尾释放登记（自举负责）：本链新增节点全部落定即释放该键。
						try {
							Element& KME3 = GetEleOrder(Node, 
								QuestionNode_Struct::MapInformation);
							if (KME3.KeySpace != nullptr && KME3.Size > 0) {
								unsigned int KN3 = KME3.Size;
								while (KN3 > 0 && KME3.KeySpace[KN3 - 1] == 0) KN3--;
								BootstrapSemWatchChain(
									std::string(KME3.KeySpace, KN3), Added1);
							}
						}
						catch (...) {}
						BsDiagStageSet(2);
					}
					if (Built) BsBuildFailReset(GetEleOrder(Node,  MapInformation));
					BsDiagStageSet(3);
					// 摘除放在所有"读 Node 副本"的代码之后：
					// RemoveQuestionFlowMapNode 会释放该槽位的存储，副本里
					// 指向它的 KeySpace 随之悬空，再读就是一次 AV（实测：
					// [BKF] reap ok=1 之后紧跟 [AMD] av=0xC0000005）。
					// 因此先把副本里还要用到的值取干净，摘除之后一律只用
					// 标量（地址/哈希），不再解引用 Node 的任何子元素。
					unsigned int ReapAddr = GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress));
					unsigned long long ReapFp = BootstrapNodeFingerprint(Node);
					if (Built) {
						BootstrapHealBuiltNoteFp(ReapAddr, ReapFp);
						BsDiagStageSet(4);
						// 这里已不再写 Node 副本（下面 reap 会摘除槽位，副本
						// 的 KeySpace 随之悬空）。节点状态由写回路径自行落定，
						// 副本上的状态位没有语义作用——原实现写它只是为了
						// 让后续 heal 判据看到"已构建"，现已改用指纹。
						BsDiagStageSet(5);
						GetUIntElement(Range)++;
						if (midK == 1 && FlagCount >= 3 &&
							!NullElementSetTest(GetEleOrder(WorkDomain,  DomainSize - FlagCount + 2), NullElementSet)) {
							GetBoolElement(GetEleOrder(WorkDomain,  DomainSize - FlagCount + 2)) = true;
						}
						if (midK == 2 && FlagCount >= 4 &&
							!NullElementSetTest(GetEleOrder(WorkDomain,  DomainSize - FlagCount + 3), NullElementSet)) {
							GetBoolElement(GetEleOrder(WorkDomain,  DomainSize - FlagCount + 3)) = true;
						}
						// 占位墓碑化（非提前物理删除）：SolutionReplace 尚未在引擎替换阶段运行，
						// 若此处提前调用 RemoveQuestionFlowMapNodeFunction 物理清空 BcA，
						// SolutionReplace 将读到空 PRemoveNode/ARemoveNode（ap-skip bad=1），
						// 导致父图中依赖该占位的下游后继节点（PANode）无法重连到替换子图尾节点而提前抢跑。
						// 用 BsTombstonePendingGuarded 将状态置为 0x101（清掉 0x003/0x004 捕获态防重入），
						// 保留节点的前驱/后置链接供 SolutionReplace 完成重连后再由 SafeRemoveQFMNode 安全摘除。
						if (Built && BcAlive && BsIsCapturePlaceholderState(StNow)) {
							bool ROk = BsTombstonePendingGuarded(Engine, BcA);
							fprintf(stderr, "[BKF] tombstone a=%u ok=%d%c", BcA,
								(int)ROk, 10);
							fflush(stderr);
						}
						BsDiagStageSet(6);
					}
				}
				break;
			}
			if (!MatchedAny && Pass == 0) {
				// Decisive fingerprint: the dictionary fallback below can resolve a
				// STALE archived solution for the same key name and build the wrong
				// graph, so a silent route-match miss here is expensive. Print the
				// live node MI and every route name verbatim (bytes + size) to show
				// exactly why ElementEqual rejected them.
				if (SvcDiagFOn()) {
					char MB[640]; unsigned int MP = 0;
					Element& MIE = GetEleOrder(Node,  MapInformation);
					MP += (unsigned int)sprintf_s(MB + MP, sizeof(MB) - MP,
						"[BK] nomatch a=%u misz=%u mi=",
						GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)), MIE.Size);
					if (MIE.KeySpace != nullptr) {
						for (unsigned int mc = 0; mc < MIE.Size && MP < sizeof(MB) - 48; mc++) {
							unsigned char ch = (unsigned char)MIE.KeySpace[mc];
							if (ch >= 32 && ch < 127) MB[MP++] = (char)ch;
							else MP += (unsigned int)sprintf_s(MB + MP, sizeof(MB) - MP, "\\x%02X", ch);
						}
					}
					MP += (unsigned int)sprintf_s(MB + MP, sizeof(MB) - MP, " keys=");
					for (unsigned int mk = 0; mk < PairNumber && MP < sizeof(MB) - 48; mk++) {
						Element& KE = GetEleOrder(WorkDomain,  1 + mk * 2);
						unsigned int KL = KE.Size;
						MP += (unsigned int)sprintf_s(MB + MP, sizeof(MB) - MP, "[%u/%u:", mk, KL);
						if (KE.KeySpace != nullptr) {
							for (unsigned int kc = 0; kc < KL && MP < sizeof(MB) - 48; kc++) {
								unsigned char ch = (unsigned char)KE.KeySpace[kc];
								if (ch >= 32 && ch < 127) MB[MP++] = (char)ch;
								else MP += (unsigned int)sprintf_s(MB + MP, sizeof(MB) - MP, "\\x%02X", ch);
							}
						}
						MP += (unsigned int)sprintf_s(MB + MP, sizeof(MB) - MP, "] ");
					}
					MB[MP++] = 10; MB[MP] = 0;
					fputs(MB, stderr); fflush(stderr);
				}
				SvcDiagF("[BK] item=%u no-key-match\n", midI);

				fflush(stderr);
				// Unified-dispatch fallback: a pending keyed by a BSDM
				// dictionary key resolves its SLM from the SMIM -
				// no route-table entry needed.
				Element DSLM;
				bool DHit = false;
				try {
					DHit = SvcBSDMFindSLM(Engine,
						GetEleOrder(Node,  MapInformation), DSLM);
				}
				catch (...) { DHit = false; }
				SvcDiagF("[BK] item=%u dictslm=%d\n", midI, (int)DHit);
				fflush(stderr);
				if (DHit) {
					// 在飞门控（字典键路径）：busy 即跳过且不认领——
					// 挂起节点保留，待链尾释放后再捕获。
					bool SemHeld = !BootstrapInspireSemGateOn() ||
						BootstrapInspireSemAcquireEl(
							GetEleOrder(Node,  MapInformation));
					if (!SemHeld) {
						BsSemLog( "[SEM] bk-dict-skip busy it=%u\n", midI);
						fflush(stderr);
					}

					bool Claimed = false;
					if (SemHeld) {
					{
						Element SettleDomain;
						GetUIntElement(UIntElement) = 3;
						UIntNewElementOrderFunction(UIntElement, SettleDomain);
						GetBoolElement(BoolElement) = false;
						GetEleOrder(SettleDomain,  0) |= Engine;
						GetEleOrder(SettleDomain,  1) |= BoolElement;
						GetEleOrder(SettleDomain,  2) |= GetEleOrder(Item,  BCR_NodeAddress);
						Element SettleRange;
						try {
							BootstrapSettleCatchItemFunction(SettleDomain, SettleRange);
							Claimed = GetBoolElement(SettleRange);
						}
						catch (...) {}
						ReleaseElementFunction(EmptyElement, SettleRange);
						ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain,  1));
						ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain,  2));
						ReleaseElementFunction(EmptyElement, SettleDomain);
						SvcDiagF("[BK] item=%u dclaimed=%d\n", midI, (int)Claimed);
						fflush(stderr);
					}
					if (Claimed && BootstrapHealBuiltHit(Engine,
						GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)), Node)) {
						BootstrapInspireSemReleaseEl(
							GetEleOrder(Node,  MapInformation));
						SvcDiagF("[BK] item=%u already-built a=%u\n", midI,
							GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
						fflush(stderr);
					}
					else if (Claimed) {
						Element SLMCopy;
						CopyElementFunction(DSLM, SLMCopy);
						// 开工登记（黑名单）：见 Pass0 处说明——构造前落账。
						BootstrapMarkConstructing(GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
						fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr);
						bool Built = false;
						unsigned int ScopeE1 = BsDbgQfmEnd(QuestionFlowMap);
						Element SolV2;
						Built = BsBuildInspireGuarded(
							GetEleOrder(Item,  BCR_NodeAddress), SLMCopy,
							Engine, QuestionFlowMap, SolutionManager, AddressCreater, EES,
							&SolV2);
						SvcDiagF("[BK] item=%u dbuilt=%d\n", midI, (int)Built);
						fflush(stderr);
						std::vector<unsigned int> Added2;
						if (Built) {
							BsDbgCollectAddedAddrs(SolV2, Added2);
							unsigned int ParentA2 = GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress));
							BootstrapBranchFilterNotifyNodeBuilt(ParentA2);
							for (unsigned int AA2 : Added2) {
								if (AA2 != ParentA2) {
									BootstrapBuiltBlacklistForget(AA2);
									BootstrapHealBuiltForget(AA2);
								}
							}
						}
						ZeroElementFunction(EmptyElement, SolV2);
						if (Built) {
							BootstrapDbgScopeNoteBuild(
								GetEleOrder(Node,  MapInformation), ScopeE1,
								BsDbgQfmEnd(QuestionFlowMap), DSLM, QuestionFlowMap, Added2,
								GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
						}
						if (Built && !Added2.empty()) {
							try {
								Element& KME2 = GetEleOrder(Node,  QuestionNode_Struct::MapInformation);
								if (KME2.KeySpace != nullptr && KME2.Size > 0) {
									unsigned int KN2 = KME2.Size;
									while (KN2 > 0 && KME2.KeySpace[KN2 - 1] == 0) KN2--;
									BootstrapSemWatchChain(std::string(KME2.KeySpace, KN2), Added2);
								}
							}
							catch (...) {}
						}
						if (Built) {
							unsigned int BcA2 = GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress));
							BootstrapHealBuiltNote(BcA2, Node);
							try {
								BsTombstonePendingGuarded(Engine, BcA2);
							}
							catch (...) {}
							ZeroElementFunction(EmptyElement, SLMCopy);
							GetUIntElement(Range)++;
						}
						else {
							ReleaseElementFunction(EmptyElement, SLMCopy);
							BootstrapInspireSemReleaseEl(
								GetEleOrder(Node,  MapInformation));
							BsBuildFailBump(GetEleOrder(Node,  MapInformation),
								Engine, GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
						}
						if (Built) BsBuildFailReset(GetEleOrder(Node,  MapInformation));
					}
					else if (SemHeld) {
						// 认领失败未抛链——退回试探取得的信号量。
						BootstrapInspireSemReleaseEl(
							GetEleOrder(Node,  MapInformation));
					}
				}
				}
				ZeroElementFunction(EmptyElement, DSLM);
			}

			// Read 返回视图——清零而非释放。
			ZeroElementFunction(EmptyElement, Node);
		}

		// Stale-CatchResult self-heal: when no item built (context-item
		// snapshot froze BCR mid-flight), rescan the live pending chain
		// and dict-build each keyed pending directly.
		// 无条件跑：BCR 项可能是陈旧快照（构建读到的 MI 滞后一拍），
		// 靠实时挂起链 + Settle 认领（幂等）保证正确项被构建。
		{
			Element SAddr, SNext, SNode, SPair, SSLM;
			std::set<unsigned int> Alive;
					ZeroElementFunction(EmptyElement, SAddr);
			NewUIntElementFunction(EmptyElement, SAddr);
			NewUIntElementFunction(EmptyElement, SNext);
			NewOrderedPairFunction(EmptyElement, SPair);
			Element SCurU;
			NewUIntElementFunction(EmptyElement, SCurU);
			try {
				// 环判：挂起链长不可能超过 QFM_End——自越扫描时
				// Next 自指/成环会使 while 永不退出，全程持 QFM 锁
				// （[WD] allot=1 stage=16 mi=BootstrapBuildKeyedSolution 实证）。
				unsigned int SCap = 0x400000u, SIter = 0;
				try {
					SCap = GetUIntElement(GetEleOrder(GetEleOrder(QuestionFlowMap, 
						QuestionFlowMap_Struct::QFM_Parameter), 
						QuestionFlowMap_Struct::QFM_End)) + 64u;
					if (SCap > 0x400000u) SCap = 0x400000u;
				}
				catch (...) {}
				FirstPendingQuestionFlowMapFunction(QuestionFlowMap, SAddr);
				while (GetUIntElement(SAddr) != UINT_MAX) {
					if (++SIter > SCap) {
						fprintf(stderr, "[CYC] heal-scan a=%u cap=%u" "%c",
							GetUIntElement(SAddr), SCap, 10);
						fflush(stderr);
						break;
					}
					// SPair[0] |= SAddr 是移动（掏空 SAddr）——地址必须先取出，
					// 否则后续去重/构建全用 0（heal-skip a=0 会把新挂起误判已构建）。
					unsigned int CurAddr = GetUIntElement(SAddr);
					Alive.insert(CurAddr);
					GetEleOrder(SPair,  0) |= SAddr;
					GetEleOrder(SPair,  1) |= QuestionFlowMap;
					NextQuestionFlowMapAddressFunction(SPair, SNext);
					ZeroElementFunction(EmptyElement, SNode);
					try { ReadQuestionFlowMapFunction(SPair, SNode); }
					catch (...) { ZeroElementFunction(EmptyElement, SNode); }
					ZeroElementFunction(EmptyElement, GetEleOrder(SPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(SPair,  1));
					if (!NullElementSetTest(SNode, NullElementSet)) {
						bool DH2 = false;
						bool IsInspire = false;
						try {
							IsInspire = (GetUIntElement(GetEleOrder(SNode,  MapActiveState)) & 0x107) == 0x103;
						}
						catch (...) { IsInspire = false; }
						if (IsInspire) try {
							if (BootstrapBranchFilterGateNode(Engine, CurAddr,
								GetEleOrder(SNode,  MapInformation), nullptr, nullptr)) {
								DH2 = SvcBSDMFindSLM(Engine,
									GetEleOrder(SNode,  MapInformation), SSLM);
							}
						}
						catch (...) { DH2 = false; }
						// 图内启发节点前驱门控（与 DbgCatchScanCore 同义）：
						// 前驱未落定的启发节点不构建——防提前抛链
						// 读到共享项的 Login 初值键叶。投递占位符无前驱直接放行。
						if (DH2 && ElementOrderSetTest(
							GetEleOrder(SNode,  AntecedentQuestionOrder), ElementOrderSet)) {
							Element& HAnte = GetEleOrder(SNode,  AntecedentQuestionOrder);
							for (unsigned int HA = 0; HA + 1 < GetEleOrderSize(HAnte); HA += 2) {
								Element& HAE = GetEleOrder(HAnte,  HA);
								if (NullElementSetTest(HAE, NullElementSet)) {
									continue;
								}
								Element HNode;
								ZeroElementFunction(EmptyElement, HNode);
								GetEleOrder(SPair,  0) |= HAE;
								GetEleOrder(SPair,  1) |= QuestionFlowMap;
								try { ReadQuestionFlowMapFunction(SPair, HNode); }
								catch (...) { ZeroElementFunction(EmptyElement, HNode); }
								ZeroElementFunction(EmptyElement, GetEleOrder(SPair,  0));
								ZeroElementFunction(EmptyElement, GetEleOrder(SPair,  1));
								if (NullElementSetTest(HNode, NullElementSet)) {
									continue;
								}
								unsigned int HSt = 0;
								try {
									HSt = GetUIntElement(GetEleOrder(HNode,  MapActiveState)) & 0x7;
								}
								catch (...) { HSt = 0; }
								ZeroElementFunction(EmptyElement, HNode);
								// 与 DbgCatchScanCore 同口径：只有 Untractable(4)
								// 与 TraUntractable(7) 才算"前驱未产出"。Ask 型
								// 首节点在 Tractable/Pending/Wait 间摆动且永不
								// 落定，把它算作未满足会把后续占位全部冻死。
								if (HSt != 4 && HSt != 7) {
									continue;
								}
								DH2 = false;
								break;
							}
						}
						if (DH2 && BootstrapHealBuiltHit(Engine, CurAddr,
							SNode, true)) {
							SvcDiagF("[BK] heal-skip a=%u\n", CurAddr);
							fflush(stderr);
							DH2 = false;
						}
						if (DH2) {
							// 在飞门控（自愈直扫路径）同上。
							bool SemHeld2 = !BootstrapInspireSemGateOn() ||
								BootstrapInspireSemAcquireEl(
									GetEleOrder(SNode,  MapInformation));
							SvcDiagF("[BK] heal-scan a=%u sem=%d\n",
								CurAddr, (int)SemHeld2);
							fflush(stderr);

							bool Cl2 = false;
							bool Built2 = false;
							if (SemHeld2) {
							Element SettleDomain2;
							GetUIntElement(UIntElement) = 3;
							UIntNewElementOrderFunction(UIntElement, SettleDomain2);
							GetBoolElement(BoolElement) = false;
							GetEleOrder(SettleDomain2,  0) |= Engine;
							GetEleOrder(SettleDomain2,  1) |= BoolElement;
							GetUIntElement(SCurU) = CurAddr;
							GetEleOrder(SettleDomain2,  2) |= SCurU;
							Element SettleRange2;
							try {
								BootstrapSettleCatchItemFunction(SettleDomain2, SettleRange2);
								Cl2 = GetBoolElement(SettleRange2);
							}
							catch (...) {}
							ReleaseElementFunction(EmptyElement, SettleRange2);
							ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain2,  0));
							ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain2,  1));
							ZeroElementFunction(EmptyElement, GetEleOrder(SettleDomain2,  2));
							ReleaseElementFunction(EmptyElement, SettleDomain2);
							if (Cl2) {
								ZeroElementFunction(EmptyElement, SCurU);
								NewUIntElementFunction(EmptyElement, SCurU);
								GetUIntElement(SCurU) = CurAddr;
								Element SLMCopy2;
								CopyElementFunction(SSLM, SLMCopy2);
								unsigned int ScopeE2 = BsDbgQfmEnd(QuestionFlowMap);
								Element SolV3;
								Built2 = BsBuildInspireGuarded(
									SCurU, SLMCopy2,
									Engine, QuestionFlowMap, SolutionManager, AddressCreater, EES,
									&SolV3);
								std::vector<unsigned int> Added3;
								if (Built2) {
									BsDbgCollectAddedAddrs(SolV3, Added3);
									BootstrapBranchFilterNotifyNodeBuilt(CurAddr);
									for (unsigned int AA3 : Added3) {
										if (AA3 != CurAddr) {
											BootstrapBuiltBlacklistForget(AA3);
											BootstrapHealBuiltForget(AA3);
										}
									}
								}
								ZeroElementFunction(EmptyElement, SolV3);
								if (Built2) {
									BootstrapDbgScopeNoteBuild(
										GetEleOrder(SNode,  MapInformation), ScopeE2,
										BsDbgQfmEnd(QuestionFlowMap), SSLM, QuestionFlowMap, Added3,
										CurAddr);
								}
								SvcDiagF("[BK] heal-built a=%u ok=%d\n",
									CurAddr, (int)Built2);
								fflush(stderr);
								if (Built2 && !Added3.empty()) {
									try {
										Element& KME4 = GetEleOrder(SNode,  QuestionNode_Struct::MapInformation);
										if (KME4.KeySpace != nullptr && KME4.Size > 0) {
											unsigned int KN4 = KME4.Size;
											while (KN4 > 0 && KME4.KeySpace[KN4 - 1] == 0) KN4--;
											BootstrapSemWatchChain(std::string(KME4.KeySpace, KN4), Added3);
										}
									}
									catch (...) {}
								}
								if (Built2) {
									BootstrapHealBuiltNote(CurAddr, SNode);
									try {
										BsTombstonePendingGuarded(Engine, CurAddr);
									}
									catch (...) {}
									ZeroElementFunction(EmptyElement, SLMCopy2);
									GetUIntElement(Range)++;
								}
								else {
									ReleaseElementFunction(EmptyElement, SLMCopy2);
								}
							}
							}
							if (SemHeld2 && !Built2) {
								BootstrapInspireSemReleaseEl(
									GetEleOrder(SNode,  MapInformation));
								BsBuildFailBump(GetEleOrder(SNode,  MapInformation),
									Engine, CurAddr);
							}
							if (Built2) BsBuildFailReset(GetEleOrder(SNode,  MapInformation));
						}
						ZeroElementFunction(EmptyElement, SSLM);
					}
					ZeroElementFunction(EmptyElement, SNode);
					// 自指接锚：Next 指回自身即成环，直接结束扫描。
					if (GetUIntElement(SNext) == CurAddr) {
						fprintf(stderr, "[CYC] heal-self a=%u" "%c", CurAddr, 10);
						fflush(stderr);
						break;
					}
					NewUIntElementFunction(EmptyElement, SAddr);
					GetUIntElement(SAddr) = GetUIntElement(SNext);
				}
			}
			catch (...) {}
			BootstrapHealBuiltPrune(Alive);
			ZeroElementFunction(EmptyElement, SNode);
			ReleaseElementFunction(EmptyElement, SAddr);
			ReleaseElementFunction(EmptyElement, SNext);
			ReleaseElementFunction(EmptyElement, SPair);
			ReleaseElementFunction(EmptyElement, SCurU);
		}

		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapBuildKeyedSolution(&ElementOrderSet, &UIntSet, BootstrapBuildKeyedSolutionFunction);

	// 选首个"非跳过键"BCR 项：读每项节点 MapInformation 与跳过键序
	// （Domain[1]，跳过键的元素序）逐元 ElementEqual，均不等者入选——
	// 跳过集覆盖基础设施键（分派/构建/收尾/注销），防收尾节点被
	// 分派流程误选为启发性工作项。
	// Domain = {BCR, 跳过键序, 引擎}；Range = {Item副本, Bool}。
	bool BootstrapSelectCatchItemFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace BootstrapCatchResult_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;


		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, Range);
		}
		else {
			ZeroElementFunction(EmptyElement, GetEleOrder(Range,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Range,  1));
		}
		if (NullElementSetTest(GetEleOrder(Range,  1), NullElementSet)) {
			NewBoolElementFunction(EmptyElement, GetEleOrder(Range,  1));
		}
		GetBoolElement(GetEleOrder(Range,  1)) = false;

		Element& QuestionFlowMap = GetEleOrder(GetEleOrder(Domain,  2),  KRSPDZ_QuestionMap);
		Element& CatchResult = GetEleOrder(Domain,  0);
		Element& SkipOrder = GetEleOrder(Domain,  1);

		unsigned int BCRCount = GetEleOrderSize(CatchResult);
		for (unsigned int midI = 0; midI < BCRCount; midI++) {
			Element& Item = GetEleOrder(CatchResult,  midI);
			if (NullElementSetTest(Item, NullElementSet)) {
				continue;
			}

			Element Node;
			GetEleOrder(ParaPair,  0) |= GetEleOrder(Item,  BCR_NodeAddress);
			GetEleOrder(ParaPair,  1) |= QuestionFlowMap;
			try {
				ReadQuestionFlowMapFunction(ParaPair, Node);
			}
			catch (Element&) {
				ZeroElementFunction(EmptyElement, Node);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				continue;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

			// 节点可能已被并发移除。
			if (NullElementSetTest(Node, NullElementSet)) {
				continue;
			}

			bool Skip = false;
			unsigned int SkipCount = GetEleOrderSize(SkipOrder);
			for (unsigned int midK = 0; midK < SkipCount; midK++) {
				GetEleOrder(ParaPair,  0) |= GetEleOrder(Item,  BCR_MapInformation);
				GetEleOrder(ParaPair,  1) |= GetEleOrder(SkipOrder,  midK);
				ElementEqualFunction(ParaPair, BoolElement);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				if (GetBoolElement(BoolElement)) {
					Skip = true;
					break;
				}
			}
			// Read 返回视图——清零而非释放。
			ZeroElementFunction(EmptyElement, Node);

			if (Skip) {
				continue;
			}

			CopyElementFunction(Item, GetEleOrder(Range,  0));
			GetBoolElement(GetEleOrder(Range,  1)) = true;
			break;
		}

		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map BootstrapSelectCatchItem(&ElementOrderSet, &ElementOrderSet, BootstrapSelectCatchItemFunction);

	// 构造准备：从 BCR 项取出{NodeAddr 副本, 匹配包副本, 物化 SLM}并判定
	// 可否替换——选首个 SMRP 包 BMIR，否则首个 SLM 包 BMIR；
	// SLM 物化（SLM 直用副本 / ProbeContext+LoadSLM）成功才可替换。
	// Domain = {Item, 引擎}（EES 取引擎槽）；
	// Range = {NodeAddr, Package, SLM, Bool 可替换}。
	bool BootstrapPrepareConstructItemFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapCatchResult_Struct;
		using namespace BootstrapMatchInspireResult_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			GetUIntElement(UIntElement) = 5;
			UIntNewElementOrderFunction(UIntElement, Range);
		}
		else {
			for (unsigned int midI = 0; midI < 5 && midI < GetEleOrderSize(Range); midI++) {
				if (!NullElementSetTest(GetEleOrder(Range,  midI), NullElementSet)) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  midI));
				}
			}
		}
		if (NullElementSetTest(GetEleOrder(Range,  4), NullElementSet)) {
			NewBoolElementFunction(EmptyElement, GetEleOrder(Range,  4));
		}
		GetBoolElement(GetEleOrder(Range,  4)) = false;

		Element& Item = GetEleOrder(Domain,  0);
		Element& EES = GetEleOrder(GetEleOrder(Domain,  1),  KRSPDZ_EES);

		if (NullElementSetTest(Item, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		Element& MatchOrder = GetEleOrder(Item,  BCR_MatchOrder);

		// 判定：SMRP 包（SMIMD 复杂匹配）优先，SLM 包（BEPD 直给）兜底。
		Element* BMIR = nullptr;
		unsigned int BMIRCount = GetEleOrderSize(MatchOrder);
		for (unsigned int midJ = 0; midJ < BMIRCount && BMIR == nullptr; midJ++) {
			Element& One = GetEleOrder(MatchOrder,  midJ);
			if (!NullElementSetTest(One, NullElementSet) &&
				SolutionMatchResultPackageTest(GetEleOrder(One,  BMIR_MatchPackage), SolutionMatchResultPackage)) {
				BMIR = &One;
			}
		}
		if (BMIR == nullptr) {
			for (unsigned int midJ = 0; midJ < BMIRCount && BMIR == nullptr; midJ++) {
				Element& One = GetEleOrder(MatchOrder,  midJ);
				if (!NullElementSetTest(One, NullElementSet) &&
					SolutionLanguageExplainManagerSetTest(GetEleOrder(One,  BMIR_MatchPackage), SolutionLanguageExplainManager)) {
					BMIR = &One;
				}
			}
		}
		if (BMIR == nullptr) {
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		Element& Package = GetEleOrder(*BMIR,  BMIR_MatchPackage);
		Element& SolutionSI = GetEleOrder(*BMIR,  BMIR_SolutionSuperIndex);

		// 筛选可回放指纹：构建段只吃筛选段的产出，因此"这一节点有几个候选、
		// 最终挑了哪一条"必须能在日志里对上。候选数==1 是常态（键控投递
		// 经字典唯一命中），不打印；0 或多于 1 才是需要解释的形态。
		if (BMIRCount != 1) {
			unsigned int PickSI = 0;
			try {
				Element UU;
				NewUIntElementFunction(EmptyElement, UU);
				if (SuperIndexToUIntFunction(SolutionSI, UU)) {
					PickSI = GetUIntElement(UU);
				}
				ReleaseElementFunction(EmptyElement, UU);
			}
			catch (...) {}
			fprintf(stderr, "[SEG] pick n=%u si=%u%c", BMIRCount, PickSI, 10);
			fflush(stderr);
		}

		// 物化 SLM：SLM 包深拷贝自持；SMRP 包优先从 BSDM 内嵌 SMIM_SolutionManager 提取，未命中走语境探测+档案装载。
		Element SLM;
		if (SolutionLanguageExplainManagerSetTest(Package, SolutionLanguageExplainManager)) {
			if (!BsSlmDeepCopy(Package, SLM)) {
				CopyElementFunction(Package, SLM);
			}
		}
		else {
			Element ContextSI;
			Element& MatchPageKeySI = GetEleOrder(*BMIR, BMIR_DictionariesSuperIndex);
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			bool Loaded = BsLookupEmbeddedSLMInBSDM(EES, SolutionSI, SLM, &MatchPageKeySI);
			if (!Loaded) {
				try {
					bool HaveCtx = false;
					if (!NullElementSetTest(MatchPageKeySI, NullElementSet) &&
						SuperIndexToUIntFunction(MatchPageKeySI, UIntElement)) {
						unsigned int MappedCtx = BsLookupBsdmPageContext(GetUIntElement(UIntElement));
						if (MappedCtx != 0) {
							GetUIntElement(UIntElement) = MappedCtx;
							UIntToSuperIndexFunction(UIntElement, ContextSI);
							HaveCtx = true;
						}
					}
					if (!HaveCtx) {
						HaveCtx = BootstrapProbeContextForSI(SolutionSI, EES, ContextSI);
					}
					Loaded = HaveCtx &&
						BootstrapLoadInspireSolutionSLM(ContextSI, SolutionSI, EES, SLM);
				}
				catch (Element&) {
					Loaded = false;
				}
			}
			if (!Loaded) {
				fprintf(stderr, "[BBS] t4-loaded%c", 10); fflush(stderr);
				ReleaseElementFunction(EmptyElement, ContextSI);
				ReleaseElementFunction(EmptyElement, SLM);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return true;
			}
			fprintf(stderr, "[BBS] t4-loaded%c", 10); fflush(stderr);
			ReleaseElementFunction(EmptyElement, ContextSI);
		}
		BsSeedCommonLitGuarded(GetEleOrder(Domain,  1), SLM);
		if (!SolutionMatchResultPackageTest(Package, SolutionMatchResultPackage)) {
			BsBindParentNodeParameters(GetEleOrder(Item,  BCR_NodeAddress),
				GetEleOrder(GetEleOrder(Domain,  1),  KRSPDZ_QuestionMap),
				SLM, GetEleOrder(SLM,  SolutionLanguageExplainManager_Struct::SL_MapParameter));
		}
		if (!NullElementSetTest(GetEleOrder(Item,  BCR_NodeAddress), NullElementSet) &&
			GetEleOrder(Item,  BCR_NodeAddress).KeySpace != nullptr &&
			GetEleOrder(Item,  BCR_NodeAddress).Size >= sizeof(unsigned int)) {
			BootstrapBranchFilterNotifyNodeBuilt(GetUIntElement(GetEleOrder(Item,  BCR_NodeAddress)));
		}

		CopyElementFunction(GetEleOrder(Item,  BCR_NodeAddress), GetEleOrder(Range,  0));
		if (SolutionMatchResultPackageTest(Package, SolutionMatchResultPackage)) {
			CopyElementFunction(Package, GetEleOrder(Range,  1));
		}
		// CurCtxDict: SLM declared context entries copy — the context
		// construct heuristic assigns them (inherit/default/policy).
		// Copy writes into an existing SLCD; allocate Range[3] first.
		NewSolutionLanguageContextDictionariesFunction(
			EmptyElement, GetEleOrder(Range,  3));
		CopySolutionLanguageContextDictionariesFunction(GetEleOrder(
			SLM,  SolutionLanguageExplainManager_Struct::SL_MPContext),
			GetEleOrder(Range,  3));
		GetEleOrder(Range,  2) &= SLM;
		GetBoolElement(GetEleOrder(Range,  4)) = true;

		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	Map BootstrapPrepareConstructItem(&ElementOrderSet, &ElementOrderSet, BootstrapPrepareConstructItemFunction);

	// 参数字典装载 + 二次加工（替代 BuildInspireSolution 内的两条分支）：
	// Domain = {匹配包(可空 SMRP)}；Range = 工厂元素（就地改 SF_ParameterDictionaries）。
	bool BootstrapSFLoadParametersFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionFactory_Struct;
		using namespace SolutionMatchResultPackage_Struct;
		using namespace SolutionMatchParameterPackage_Struct;

		if (SolutionMatchResultPackageTest(Domain, SolutionMatchResultPackage)) {
			Element& SMPP = GetEleOrder(Domain,  SMRP_ParameterPackage);
			CopySolutionLanguageParameterDictionariesFunction(
				GetEleOrder(SMPP,  SMPP_Dictionaries),
				GetEleOrder(Range,  SF_ParameterDictionaries));
			BootstrapFillUnboundParameterInformation(
				GetEleOrder(Range,  SF_ParameterDictionaries),
				GetEleOrder(SMPP,  SMPP_ParameterNumber));
		}
		else {
			SolutionFactoryCopyParameterInformationFunction(EmptyElement, Range);
			SolutionLanguageParameterDictionariesNormalInformationFunction(
				EmptyElement, GetEleOrder(Range,  SF_ParameterDictionaries));
		}

		return true;
	}

	Map BootstrapSFLoadParameters(&NullElementSet, &SolutionFactory, BootstrapSFLoadParametersFunction);

	// 语境字典装载：SL_MPContext 拷贝 + 全参数填 Inspire 语境 SI(0xFF00)。
	// Domain = {SLM}；Range = 工厂元素（就地改 SF_ContextDictionaries）。
	bool BootstrapFillInspireContextFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionFactory_Struct;
		using namespace SolutionLanguageExplainManager_Struct;

		// Domain {SLM, CtxDict}: copy the context-construct output
		// dictionary directly; legacy Domain={SLM} uses SL_MPContext.
		Element* Source = nullptr;
		// Domain is either the SLM element itself (legacy callers)
		// or a pair {SLM, CtxDict}; test the SLM set first — an
		// SLM is itself a multi-slot order so size>=2 alone is
		// not a valid pair discriminator.
		if (SolutionLanguageExplainManagerSetTest(
			Domain, SolutionLanguageExplainManager)) {
			Source = &GetEleOrder(Domain,  SL_MPContext);
		}
		else if (GetEleOrderSize(Domain) >= 2 &&
			SolutionLanguageContextDictionariesTest(
				GetEleOrder(Domain,  1), SolutionLanguageContextDictionaries)) {
			Source = &GetEleOrder(Domain,  1);
		}
		else {
			Source = &GetEleOrder(GetEleOrder(Domain,  0),  SL_MPContext);
		}
		CopySolutionLanguageContextDictionariesFunction(
			*Source, GetEleOrder(Range,  SF_ContextDictionaries));
		BootstrapFillInspireContextDictionaries(
			GetEleOrder(Range,  SF_ParameterDictionaries),
			GetEleOrder(Range,  SF_ContextDictionaries));

		return true;
	}

	Map BootstrapFillInspireContext(&NullElementSet, &SolutionFactory, BootstrapFillInspireContextFunction);

	// 解法登录/登出键接管：ConstructLoginOut 产出的键元素是 SF 内部
	// 字典的视图，SF 释放后悬空——逐元素深拷贝为解法自持。
	// Domain 空；Range = 解法元素。
	bool BootstrapAdoptSolutionKeysFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;

		unsigned int Slots[2] = { Solution_LoginElement, Solution_LogoutElement };
		for (unsigned int si = 0; si < 2; si++) {
			Element& Pairs = GetEleOrder(Range,  Slots[si]);
			for (unsigned int PI = 0; PI < GetEleOrderSize(Pairs); PI++) {
				Element Copy;
				CopyElementFunction(GetEleOrder(Pairs,  PI), Copy);
				ZeroElementFunction(EmptyElement, GetEleOrder(Pairs,  PI));
				GetEleOrder(Pairs,  PI) &= Copy;
			}
		}

		return true;
	}

	Map BootstrapAdoptSolutionKeys(&NullElementSet, &SolutionSet, BootstrapAdoptSolutionKeysFunction);

	bool BootstrapPostInspireQuestionFunction(Element& Domain, Element& Range);

	// 条件挂起（脚本分支原语）：Bool 为真时向特殊问答流图挂起一个
	// MapInformation=Key 的挂起节点（与 PostInspireQuestion 同构）。
	// Domain = {引擎, Bool, Key}；Range = UInt 新地址（未挂起为 UINT_MAX）。
	bool BootstrapPostIfFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = UINT_MAX;

		SvcDiagF("[PIF] dom=%zu b0=%d b1null=%d b1=%u ksz=%u\n",
			GetEleOrderSize(Domain),
			(int)!NullElementSetTest(GetEleOrder(Domain,  0), NullElementSet),
			(int)NullElementSetTest(GetEleOrder(Domain,  1), NullElementSet),
			GetEleOrderSize(Domain) > 1 && !NullElementSetTest(GetEleOrder(Domain,  1), NullElementSet)
				? (unsigned int)GetBoolElement(GetEleOrder(Domain,  1)) : 999u,
			GetEleOrderSize(Domain) > 2 ? GetEleOrder(Domain,  2).Size : 0u);
		fflush(stderr);
		if (GetEleOrderSize(Domain) < 3 ||
			NullElementSetTest(GetEleOrder(Domain,  1), NullElementSet) ||
			NullElementSetTest(GetEleOrder(Domain,  0), NullElementSet) ||
			!GetBoolElement(GetEleOrder(Domain,  1))) {
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
		GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  2);
		BootstrapPostInspireQuestionFunction(ParaPair, Range);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map BootstrapPostIf(&ElementOrderSet, &UIntSet, BootstrapPostIfFunction);

	// 编译方案脚本为 SLM（.lan 图 + .pi 参数 + 登录/登出字典）。
	static bool BootstrapCompilePlanSLM(const char* LanPath, const char* PiPath, Element& SLM)
	{
		Element Address, FstreamElement, StringElement;
		NewFstreamFunction(EmptyElement, FstreamElement);
		NewStringFunction(EmptyElement, StringElement);

		bool Ok = false;
		try {
			GetStringElement(StringElement) = LanPath;
			StringToStreamFunction(StringElement, Address);
			OpenFstreamFunction(Address, FstreamElement);
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
			CloseFstreamFunction(EmptyElement, FstreamElement);
			ReleaseElementFunction(EmptyElement, Address);

			GetStringElement(StringElement) = PiPath;
			StringToStreamFunction(StringElement, Address);
			OpenFstreamFunction(Address, FstreamElement);
			FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
			CloseFstreamFunction(EmptyElement, FstreamElement);
			ReleaseElementFunction(EmptyElement, Address);
			Ok = true;
		}
		catch (...) {
			Ok = false;
		}
		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);
		if (Ok) {
			SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(
				EmptyElement, SLM);
		}
		return Ok;
	}

	// 启发性父任务占位映射：InspireTaskPost 海报方案单节点的名义映射——
	// 节点以 Pending|Inspire 入图后被捕获-替换消费，此映射不执行动作。
	bool BootstrapInspireTaskFunction(Element& Domain, Element& Range)
	{
		return true;
	}
	Map BootstrapInspireTask(&NullElementSet, &NullElementSet, BootstrapInspireTaskFunction);

	// 向特殊问答流图登录一个启发性父任务节点：规范链路为"解释海报
	// 方案（InspireTaskPost，前置图空、后置图单 Pending 节点=父任务本体）
	// → 实例化入内核（SolutionManager）→ 调 Replace 拼入图"——节点经
	// AddNode+OrderAdd 以 Pending|Inspire 态入 Pending 链，等捕获-替换。
	// Domain = {KRSPDZ, MapInformation}；Range 为预建 UInt——新节点地址。
	// 递归注册参数树叶名：叶子 = Size==0 且 KeySpace 非空的序偶
	// {绑定值, 名流}——名流逐个 Login 进参数字典（重复名幂等）。
	static void BootstrapRegSpecParamNames(Element& Tree, Element& Dict)
	{
		if (NullElementSetTest(Tree, NullElementSet) ||
			Tree.KeySpace == nullptr) return;
		if (Tree.Size == 0) {
			Element& Nm = GetEleOrder(Tree,  1);
			if (Nm.KeySpace != nullptr && Nm.Size > 0) {
				Element Cp;
				CopyElementFunction(Nm, Cp);
				try {
					LoginSolutionLanguageParameterDictionariesFunction(Cp, Dict);
				}
				catch (...) {}
				ReleaseElementFunction(EmptyElement, Cp);
			}
			return;
		}
		for (unsigned int RI = 0; RI < GetEleOrderSize(Tree); RI++)
			BootstrapRegSpecParamNames(GetEleOrder(Tree,  RI), Dict);
	}

	static void BsDbgScopeNotePost(Element& KeyEl, unsigned int Addr);

	// 帧数上限门控计数表：键 → 已投递次数。文件级（可在
	// inspire.start 时清空），否则同 daemon 内重跑同键方案会被上轮
	// 计数立刻拦停。
	static std::map<std::string, unsigned int> BsPostGateCount;
	void BootstrapPostGateReset()
	{
		std::lock_guard<std::recursive_mutex> Lock(QuestionFlowMapMutex);
		BsPostGateCount.clear();
	}
	bool BootstrapPostInspireQuestionFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> ChainLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;


		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element& Engine = GetEleOrder(Domain,  0);
		Element& QFMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);

		// 同 MapInformation 的挂起节点去重：扫 Pending 链，已有同键
		// 节点则直接返回其地址——防止多轮重复 post 导致同键解法
		// 并发部署互踩共享工作槽。
		// Optional Domain[2]=UInt!=0: skip the same-key dedupe so debug
		// sandboxes can post duplicate pending parents intentionally.
		bool AllowDup = GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain,  2).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain,  2)) != 0;

		// ===== 帧数上限门控（退出条件）=====
		// Domain[3] = MaxFrames（UInt，0/缺省 = 不限）。按任务键计数，
		// 第 MaxFrames 次投递成功后停止再投，链自然收敛。
		//
		// 为什么必须在引擎里做：.lan 没有算术，脚本无法自己累加帧号；
		// 而「无条件抛链」会让自投递帧循环无限增长（实测 r0=3 → r9=6，
		// 单键同键去重只能限流不能限次）。把次数记在引擎侧，
		// 脚本只需写死一个上限即可表达「跑 N 帧就退出」。
		unsigned int MaxFrames = GetEleOrderSize(Domain) > 3 &&
			GetEleOrder(Domain,  3).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain,  3)) : 0;
		if (MaxFrames != 0) {
			std::string GateKey;
			{
				Element& KN = GetEleOrder(Domain,  1);
				if (KN.KeySpace != nullptr && KN.Size > 0) {
					GateKey.assign(KN.KeySpace, KN.Size);
					while (!GateKey.empty() && GateKey.back() == '\0') GateKey.pop_back();
				}
			}
			unsigned int& N = BsPostGateCount[GateKey];
			if (N >= MaxFrames) {
				// 无条件指纹：这是「跑满 N 帧后主动停投」的唯一证据，
				// 不放在 QA_DIAG 下——排障时常需要确认链是"被门控停住"
				// 而不是"卡死/漏投"。
				fprintf(stderr, "[PQG] gate-stop key=%s n=%u max=%u\n",
					GateKey.c_str(), N, MaxFrames);
				fflush(stderr);
				if (NullElementSetTest(Range, NullElementSet)) {
					NewUIntElementFunction(EmptyElement, Range);
				}
				GetUIntElement(Range) = UINT_MAX;
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
				ReleaseElementFunction(EmptyElement, ParaPair);
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return true;
			}
			N++;
		}
		if (!AllowDup) {
			std::lock_guard<std::recursive_mutex> DupLock(QuestionFlowMapMutex);
			Element AddrScan;
			NewUIntElementFunction(EmptyElement, AddrScan);
			Element NextScan;
			NewUIntElementFunction(EmptyElement, NextScan);
			Element BoolScan;
			NewBoolElementFunction(EmptyElement, BoolScan);
			Element PairScan;
			NewOrderedPairFunction(EmptyElement, PairScan);
			FirstPendingQuestionFlowMapFunction(QFMap, AddrScan);
			while (GetUIntElement(AddrScan) != UINT_MAX) {
				GetEleOrder(PairScan,  0) |= AddrScan;
				GetEleOrder(PairScan,  1) |= QFMap;
				NextQuestionFlowMapAddressFunction(PairScan, NextScan);
				Element NodeScan;
				ReadQuestionFlowMapFunction(PairScan, NodeScan);
				if (!NullElementSetTest(NodeScan, NullElementSet)) {
					// Dedup only against posted placeholders: a deployed
					// solution node in plain Pending state must not
					// swallow a fresh post of the same key.
					bool IsInspire = false;
					try {
						IsInspire = (GetUIntElement(GetEleOrder(NodeScan,  MapActiveState)) & 0x107) == 0x103;
					}
					catch (...) { IsInspire = false; }
					if (!IsInspire) {
						ZeroElementFunction(EmptyElement, NodeScan);
						ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  1));
						GetUIntElement(AddrScan) = GetUIntElement(NextScan);
						continue;
					}
					GetEleOrder(PairScan,  0) |= GetEleOrder(NodeScan,  MapInformation);
					GetEleOrder(PairScan,  1) |= GetEleOrder(Domain,  1);
					ElementEqualFunction(PairScan, BoolScan);
					ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  0));
					if (GetBoolElement(BoolScan)) {
						// 同键占位命中：不再复用旧挂起——其绑定语境属于上一次投递，
						// 陈旧占位会让子链吃到上一代参数（实证：11+22 被构建成
						// 21+9=30）。摘除后落到新建路径，保证占位绑定是本次投递的；
						// 摘除失败回落旧行为（返回既有地址），语义不破。
						bool RmvOk = false;
						try {
							RmvOk = RemoveQuestionFlowMapNodeFunction(AddrScan, QFMap);
						}
						catch (...) { RmvOk = false; }
						SvcDiagF("[PQ] dedup-stale rmv=%d\n", (int)RmvOk);
						if (!RmvOk) {
							if (NullElementSetTest(Range, NullElementSet)) {
								NewUIntElementFunction(EmptyElement, Range);
							}
							GetUIntElement(Range) = GetUIntElement(AddrScan);
							BsDbgScopeNotePost(GetEleOrder(Domain,  1), GetUIntElement(Range));
							ZeroElementFunction(EmptyElement, NodeScan);
							ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  1));
							ReleaseElementFunction(EmptyElement, AddrScan);
							ReleaseElementFunction(EmptyElement, NextScan);
							ReleaseElementFunction(EmptyElement, BoolScan);
							ReleaseElementFunction(EmptyElement, PairScan);
							return true;
						}
						// 摘除成功：清扫描侧引用后跳出，落到新建路径。
						ZeroElementFunction(EmptyElement, NodeScan);
						ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  1));
						break;
					}
				}
				ZeroElementFunction(EmptyElement, NodeScan);
				ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PairScan,  1));
				GetUIntElement(AddrScan) = GetUIntElement(NextScan);
			}
			ReleaseElementFunction(EmptyElement, AddrScan);
			ReleaseElementFunction(EmptyElement, NextScan);
			ReleaseElementFunction(EmptyElement, BoolScan);
			ReleaseElementFunction(EmptyElement, PairScan);
		}

		// ===== 键→专属海报方案注册表 =====
		// 每固定父任务键对应所属知识库中归档的一份专属海报方案
		// （前置图空、后置图单 Pending 节点=父任务本体）；命中经
		// SolutionArchiveReadFromFolder 物化并缓存，档案缺失回落
		// 同名 .lan 懒编译，注册表未命中走通用 InspireTaskPost。
		static const struct { unsigned int KeySI; const char* KeyText;
			const char* LibFolder; unsigned int LibOffset; unsigned int PosterSI;
			const char* PlanName; }
			PosterTable[] = {
			{ 164099, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 226u, "LoopPost" },
			{ 164100, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 227u, "HeuristicAPost" },
			{ 164101, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 228u, "HeuristicBPost" },
			{ 164102, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 229u, "ContextConstructPost" },
			{ 164103, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 230u, "ConstructPost" },
			{ 164125, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 231u, "CleanupAPost" },
			{ 164126, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 232u, "LogoutAPost" },
			{ 164127, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 233u, "CleanupBPost" },
			{ 164128, nullptr, "..\\..\\KRS\\Bootstrap_KRS\\", 0u, 234u, "LogoutBPost" },
			{ 164104, nullptr, "..\\..\\KRS\\Context_KRS\\",   0u,   7u, "BuildPost" },
			{ 164140, nullptr, "..\\..\\KRS\\Service_KRS\\",   0u, 149u, "SvcLoopPost" },
			{ 0,      "assist.task", "..\\..\\KRS\\Assist_KRS\\", 0u, 34u, "AssistTaskPost" },
		};
		static std::map<unsigned int, Element> PosterSLMCache;

		Element* ChosenSLM = nullptr;
		{
			Element BoolHit;
			NewBoolElementFunction(EmptyElement, BoolHit);
			for (unsigned int midR = 0; midR < sizeof(PosterTable) / sizeof(PosterTable[0])
				&& !ChosenSLM; midR++) {
				bool Matched = false;
				if (PosterTable[midR].KeySI != 0) {
					GetUIntElement(UIntElement) = PosterTable[midR].KeySI;
					Element KeyEle;
					UIntToSuperIndexFunction(UIntElement, KeyEle);
					GetEleOrder(ParaPair,  0) |= KeyEle;
					GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
					ElementEqualFunction(ParaPair, BoolHit);
					Matched = GetBoolElement(BoolHit);
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					ReleaseElementFunction(EmptyElement, KeyEle);
				}
				else {
					Element StrEle, StreamEle;
					NewStringFunction(EmptyElement, StrEle);
					GetStringElement(StrEle) = PosterTable[midR].KeyText;
					StringToStreamFunction(StrEle, StreamEle);
					ReleaseStringFunction(EmptyElement, StrEle);
					GetEleOrder(ParaPair,  0) |= StreamEle;
					GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
					ElementEqualFunction(ParaPair, BoolHit);
					Matched = GetBoolElement(BoolHit);
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					ReleaseElementFunction(EmptyElement, StreamEle);
				}
				if (!Matched) {
					continue;
				}

				std::lock_guard<std::recursive_mutex> CacheLock(PosterSLMMutex);
				std::map<unsigned int, Element>::iterator CacheIt =
					PosterSLMCache.find(midR);
				if (CacheIt != PosterSLMCache.end()) {
					ChosenSLM = &CacheIt->second;
					continue;
				}

				Element TrySLM;
				NewSolutionLanguageExplainManagerFunction(EmptyElement, TrySLM);
				bool Loaded = false;
				try {
					Loaded = SolutionArchiveReadFromFolder(
						PosterTable[midR].LibFolder, PosterTable[midR].LibOffset,
						PosterTable[midR].PosterSI, TrySLM);
				}
				catch (...) {
					Loaded = false;
				}
				if (!Loaded) {
					ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, TrySLM);
					const char* Roots[2] = {
						"..\\..\\KRS\\Data\\KRS_Solution\\",
						"KRS\\Data\\KRS_Solution\\" };
					for (unsigned int midP = 0; midP < 2 && !Loaded; midP++) {
						std::string LanPath = std::string(Roots[midP]) +
							PosterTable[midR].PlanName + ".lan";
						std::string PiPath = std::string(Roots[midP]) +
							PosterTable[midR].PlanName + ".pi";
						Element TmpSLM;
						if (BootstrapCompilePlanSLM(LanPath.c_str(), PiPath.c_str(), TmpSLM)) {
							TrySLM &= TmpSLM;
							Loaded = true;
						}
						else {
							ReleaseElementFunction(EmptyElement, TmpSLM);
						}
					}
				}
				if (Loaded) {
					ChosenSLM = &PosterSLMCache[midR];
					*ChosenSLM &= TrySLM;
				}
				else {
					ReleaseElementFunction(EmptyElement, TrySLM);
				}
			}
			ReleaseElementFunction(EmptyElement, BoolHit);
		}

		// ===== 候选优先（三段式的第二/三段）=====
		// 投递键不是固定海报键时，**不得**径直回落到 InspireTaskPost 通用
		// 模板——那个模板前置图为空、后置图只有一个占位节点（形状 0/1），
		// 目标方案的图2 永远不会被构建（实测工厂读数恒为 (0,1)，
		// 而同一键物化出的 SLM 是 (1,5)）。
		//
		// 正确路径：Service_Base 在 post 时已把该键登记为 BEPD 候选
		// （AllowLoad=false 休眠，KeyInformation=本键名）。这里按"本键"
		// 从候选字典挑出**被放行的唯一一条**，用它的 SLM 作为 ChosenSLM；
		// 候选里没有该键时才回落海报模板。
		//
		// 判据可回放：同一父问题 + 同一批候选 → 每次都选同一条
		// （BootstrapBranchCandidateSelect 取序号最小的命中）。
		Element CandidateSLM;
		ElementViewGuard GCandidateSLM(CandidateSLM);
		static const unsigned int PostCandidatePageSI = 164162;
		if (ChosenSLM == nullptr) {
			Element CtxSI, BSDMSI, FetchOrder, BSDM;
			ElementViewGuard GBSDM(BSDM);
			GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(UIntElement, CtxSI);
			GetUIntElement(UIntElement) = BootstrapInspireContext::DictionariesManagerSI;
			UIntToSuperIndexFunction(UIntElement, BSDMSI);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, FetchOrder);
			GetEleOrder(FetchOrder,  0) |= CtxSI;
			GetEleOrder(FetchOrder,  1) |= BSDMSI;
			GetEleOrder(FetchOrder,  2) |= GetEleOrder(Engine,  KRSPDZ_EES);
			bool HaveBsdm = false;
			try {
				ReadElementEnvironmentSearcherFunction(FetchOrder, BSDM);
				HaveBsdm = !NullElementSetTest(BSDM, NullElementSet);
			}
			catch (...) { HaveBsdm = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(FetchOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(FetchOrder,  1));
			ZeroElementFunction(EmptyElement, GetEleOrder(FetchOrder,  2));
			ReleaseElementFunction(EmptyElement, FetchOrder);
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, BSDMSI);

			if (HaveBsdm) {
				Element PageKey, PageSIEl, Addr;
				GetUIntElement(UIntElement) = PostCandidatePageSI;
				UIntToSuperIndexFunction(UIntElement, PageKey);
				// 页键 → 页地址（未登记则 UINT_MAX，退化为"无候选"）。
				GetEleOrder(ParaPair,  0) |= PageKey;
				GetEleOrder(ParaPair,  1) |= BSDM;
				NewUIntElementFunction(EmptyElement, Addr);
				GetUIntElement(Addr) = UINT_MAX;
				try { SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Addr); }
				catch (...) { GetUIntElement(Addr) = UINT_MAX; }
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

				if (GetUIntElement(Addr) != UINT_MAX) {
					Element Page, SelIdx;
					NewUIntElementFunction(EmptyElement, SelIdx);
					GetUIntElement(SelIdx) = UINT_MAX;
					// Read 的 Domain 是 {Address, BSDM} 两项
					Element PgDomain;
					GetUIntElement(UIntElement) = 2;
					UIntNewElementOrderFunction(UIntElement, PgDomain);
					GetEleOrder(PgDomain,  0) |= Addr;
					GetEleOrder(PgDomain,  1) |= BSDM;
					try {
						ReadBootstrapSolutionDictionariesManagerDictionariesFunction(
							PgDomain, Page);
						// 筛选：Domain = {BEPD, 问题键}，内部按 KeyInformation
						// 与 AllowLoad 挑唯一一条；此时 Page 就是 BEPD。
						Element PickDomain;
						GetUIntElement(UIntElement) = 2;
						UIntNewElementOrderFunction(UIntElement, PickDomain);
						GetEleOrder(PickDomain,  0) |= Page;
						GetEleOrder(PickDomain,  1) |= GetEleOrder(Domain,  1);
						BootstrapBranchCandidateSelectFunction(PickDomain, SelIdx);
						ZeroElementFunction(EmptyElement, GetEleOrder(PickDomain,  0));
						ZeroElementFunction(EmptyElement, GetEleOrder(PickDomain,  1));
						ReleaseElementFunction(EmptyElement, PickDomain);
					}
					catch (...) { GetUIntElement(SelIdx) = UINT_MAX; }
					ZeroElementFunction(EmptyElement, GetEleOrder(PgDomain,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PgDomain,  1));
					ReleaseElementFunction(EmptyElement, PgDomain);

					fprintf(stderr, "[PQcand] page=%u sel=%u%c",
						GetUIntElement(Addr), GetUIntElement(SelIdx), 10); fflush(stderr);

					if (GetUIntElement(SelIdx) != UINT_MAX &&
						!NullElementSetTest(Page, NullElementSet)) {
						unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(
							Page,  BootstrapEmptyParentDictionaries_Struct::BEPD_Parameter), 
							BootstrapEmptyParentDictionaries_Struct::BEPD_PageSize));
						unsigned int I2 = GetUIntElement(SelIdx);
						Element* SolSlotP = (EPg != 0)
							? BepdSlot(Page, I2, BootstrapEmptyParentDictionaries_Struct::BEPD_SolutionInformation)
							: nullptr;
						if (SolSlotP != nullptr) {
							Element& SolSlot = *SolSlotP;
							if (!NullElementSetTest(SolSlot, NullElementSet)) {
								// SLM 是 {FirstMap, SecoundMap, MapParameter...}
								// 的异构树，必须走带 SEH 的深拷贝：裸
								// DeepCopyElement 会在某些分支留下哨兵
								// KeySpace(-1)，随后 BootstrapBuildKeyedSolution
								// 里的 TailPopElementOrder 解引用即
								// [GV] av=addr=FFFFFFFFFFFFFFFF。
								bool DcOk = BsSlmDeepCopy(SolSlot, CandidateSLM);
								bool IsPosterTemplate = false;
								if (DcOk && !NullElementSetTest(CandidateSLM, NullElementSet)) {
									using namespace SolutionLanguageExplainManager_Struct;
									using namespace SolutionLanguageNodeOrder_Struct;
									Element& F1 = GetEleOrder(CandidateSLM,  SL_FirstMap);
									Element& S2 = GetEleOrder(CandidateSLM,  SL_SecoundMap);
									unsigned int FEnd1 = (!NullElementSetTest(F1, NullElementSet) &&
										F1.KeySpace != nullptr &&
										GetEleOrder(F1, SLNO_Parameter).KeySpace != nullptr)
										? (unsigned int)GetUIntElement(GetEleOrder(GetEleOrder(F1,  SLNO_Parameter),  SLNO_End))
										: 0u;
									unsigned int SEnd2 = (!NullElementSetTest(S2, NullElementSet) &&
										S2.KeySpace != nullptr &&
										GetEleOrder(S2, SLNO_Parameter).KeySpace != nullptr)
										? (unsigned int)GetUIntElement(GetEleOrder(GetEleOrder(S2,  SLNO_Parameter),  SLNO_End))
										: 0u;
									IsPosterTemplate = (FEnd1 == 0u && SEnd2 == 1u);
									if (SvcDiagFOn()) {
										fprintf(stderr, "[PQcand] dc=%d slotks=%p slotsz=%u first=%u second=%u poster=%d%c",
											(int)DcOk, (void*)SolSlot.KeySpace, SolSlot.Size,
											FEnd1, SEnd2, (int)IsPosterTemplate, 10);
										fflush(stderr);
									}
								}
								if (!DcOk || !IsPosterTemplate) {
									ZeroElementFunction(EmptyElement, CandidateSLM);
								}
								if (IsPosterTemplate && !NullElementSetTest(CandidateSLM, NullElementSet)) {
									ChosenSLM = &CandidateSLM;
								}
							}
						}
					}
					ZeroElementFunction(EmptyElement, Page);
					ReleaseElementFunction(EmptyElement, SelIdx);
				}
				ReleaseElementFunction(EmptyElement, Addr);
				ReleaseElementFunction(EmptyElement, PageKey);
			}
		}

		// ===== 规范抛出链：海报方案实例化 + 同步 Replace =====
		// 1) 懒编译海报方案 SLM（进程级缓存，寿命同静态检索集）。
		static Element PostSLM;

		static bool PostSLMTried = false;
		static bool PostSLMReady = false;
		if (ChosenSLM == nullptr && !PostSLMReady) {
			std::lock_guard<std::recursive_mutex> PrepareLock(PostSLMPrepareMutex);
			if (!PostSLMTried) {
				PostSLMTried = true;
				const char* PlanPaths[2] = {
					"..\\..\\KRS\\Data\\KRS_Solution\\InspireTaskPost",
					"KRS\\Data\\KRS_Solution\\InspireTaskPost" };
				for (unsigned int midP = 0; midP < 2 && !PostSLMReady; midP++) {
					std::string LanPath = std::string(PlanPaths[midP]) + ".lan";
					std::string PiPath = std::string(PlanPaths[midP]) + ".pi";
					Element TrySLM;
					if (BootstrapCompilePlanSLM(LanPath.c_str(), PiPath.c_str(), TrySLM)) {
						PostSLM &= TrySLM;
						PostSLMReady = true;
					}
					else {
						ReleaseElementFunction(EmptyElement, TrySLM);
					}
				}
			}
		}
		if (ChosenSLM == nullptr && PostSLMReady) {
			ChosenSLM = &PostSLM;
		}
		if (ChosenSLM == nullptr) {
			fprintf(stderr, "[PostInspire] InspireTaskPost SLM compile failed\n");
			fflush(stderr);
			if (NullElementSetTest(Range, NullElementSet)) {
				NewUIntElementFunction(EmptyElement, Range);
			}
			GetUIntElement(Range) = UINT_MAX;
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// 2) 深拷贝模板并补丁后图唯一节点：MI=任务键、
		//    状态=Pending|Inspire（启发占位：跳过展开、待 Replace 消费）。
		Element SLMCopy;
		DeepCopyElement(*ChosenSLM, SLMCopy);
		{
			Element NodeIndex;
			NewUIntElementFunction(EmptyElement, NodeIndex);
			Element SLMNode;
			GetEleOrder(ParaOrder,  0) |= NodeIndex;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(SLMCopy, 
				SolutionLanguageExplainManager_Struct::SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, SLMNode);
			if (!NullElementSetTest(SLMNode, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(SLMNode,  MapInformation));
				CopyElementFunction(GetEleOrder(Domain,  1),
					GetEleOrder(SLMNode,  MapInformation));
				GetUIntElement(GetEleOrder(SLMNode,  MapActiveState)) =
					QN_Pending | QN_Inspire;
			}
			ZeroElementFunction(EmptyElement, SLMNode);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ReleaseElementFunction(EmptyElement, NodeIndex);
		}

		// 3) 经引擎 EES 取 0xFF00 语境 ACM（专属地址生成器）。
		Element ACM;
		{
			Element CtxSI, ACMSI, EESPara;
			GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(UIntElement, CtxSI);
			GetUIntElement(UIntElement) = BootstrapInspireContext::AddressCreaterSI;
			UIntToSuperIndexFunction(UIntElement, ACMSI);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, EESPara);
			GetEleOrder(EESPara,  0) |= CtxSI;
			GetEleOrder(EESPara,  1) |= ACMSI;
			GetEleOrder(EESPara,  2) |= GetEleOrder(Engine,  KRSPDZ_EES);
			try {
				ReadElementEnvironmentSearcherFunction(EESPara, ACM);
			}
			catch (...) {
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  1));
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  2));
			if (ACM.KeySpace == nullptr ||
				ACM.Size != sizeof(Element) ||
				GetEleOrder(ACM,  AddressCreaterManager_Struct::ACM_QuestionFlowMap).KeySpace != QFMap.KeySpace ||
				GetEleOrder(ACM,  AddressCreaterManager_Struct::ACM_QuestionFlowMap).Size != QFMap.Size) {
				ZeroElementFunction(EmptyElement, ACM);
				Element StoredACM, FixPair;
				NewAddressCreaterManagerFunction(EmptyElement, StoredACM);
				SetAddressCreaterManagerMapFunction(QFMap, StoredACM);
				NewOrderedPairFunction(EmptyElement, FixPair);
				GetEleOrder(FixPair,  0) |= CtxSI;
				GetEleOrder(FixPair,  1) |= ACMSI;
				try {
					if (LoginElementEnvironmentSearcherFunction(FixPair, GetEleOrder(Engine,  KRSPDZ_EES))) {
						SortElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Engine,  KRSPDZ_EES));
					}
				}
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(FixPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(FixPair,  1));
				ReleaseElementFunction(EmptyElement, FixPair);
				GetEleOrder(EESPara,  0) |= CtxSI;
				GetEleOrder(EESPara,  1) |= ACMSI;
				GetEleOrder(EESPara,  2) &= StoredACM;
				try {
					PutElementEnvironmentSearcherFunction(EESPara, GetEleOrder(Engine,  KRSPDZ_EES));
				}
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  1));
				ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  2));
				GetEleOrder(EESPara,  0) |= CtxSI;
				GetEleOrder(EESPara,  1) |= ACMSI;
				GetEleOrder(EESPara,  2) |= GetEleOrder(Engine,  KRSPDZ_EES);
				try {
					ReadElementEnvironmentSearcherFunction(EESPara, ACM);
				}
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  1));
				ZeroElementFunction(EmptyElement, GetEleOrder(EESPara,  2));
			}
			ReleaseElementFunction(EmptyElement, EESPara);
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, ACMSI);
		}

		// 4) 实例化海报方案入内核。
		// ★ RemoveNode 必须是**本次投递落到的那个占位节点地址**，不能是空：
		// 海报方案是"抛一个问题"的模板，它替换掉的正是它自己刚建出来的
		// 那个挂起占位。RemoveNode 为空时替换退化成"只加不减"——新节点
		// 申请到的地址（8）与占位同址，占位既没被摘除、也没被改写成子图，
		// 下一轮捕获又把它认领一次，链原地打转。
		Element EmptyNodeAddress, EmptySI, SolView;
		if (!NullElementSetTest(Range, NullElementSet) &&
			Range.KeySpace != nullptr && Range.Size >= sizeof(unsigned int) &&
			GetUIntElement(Range) != UINT_MAX) {
			unsigned int RVal = GetUIntElement(Range);
			Element RAddr;
			NewUIntElementFunction(EmptyElement, RAddr);
			GetUIntElement(RAddr) = RVal;
			EmptyNodeAddress &= RAddr;
			if (SvcDiagFOn()) {
				fprintf(stderr, "[PQR] remove-placeholder addr=%u%c", RVal, 10);
				fflush(stderr);
			}
			{
				extern void PdZMarkConsumed(unsigned int Addr);
				try { PdZMarkConsumed(RVal); } catch (...) {}
			}
		}
		fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr);
		bool Built = false;
		SvcDiagF("[PQ] acm=%d\n", (int)!NullElementSetTest(ACM, NullElementSet));
		fflush(stderr);
		if (!NullElementSetTest(ACM, NullElementSet)) {
			try {
				Built = BootstrapBuildInspireSolution(EmptyNodeAddress, EmptySI,
					SLMCopy, Engine, QFMap,
					GetEleOrder(Engine,  KRSPDZ_SolutionManager), ACM,
					GetEleOrder(Engine,  KRSPDZ_EES), false, &SolView);
			}
			catch (...) {
				Built = false;
				SvcDiagF("[PQ] build-exc\n"); fflush(stderr);
			}
		}
		SvcDiagF("[PQ] built=%d solview=%d\n", (int)Built,
			(int)!NullElementSetTest(SolView, NullElementSet)); fflush(stderr);
		ReleaseElementFunction(EmptyElement, SLMCopy);
		// ACM 是 EES Read 借出的视图（语境持有本体）——只脱离不释放，
		// 否则语境 ACM 本体被释放，后续构建全部拿到悬空映射。
		ZeroElementFunction(EmptyElement, ACM);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = UINT_MAX;

		if (Built && !NullElementSetTest(SolView, NullElementSet)) {
			// 5) 调 Replace：仅对本实例做窄化拼入（LoginOut 空 +
			//    状态置位 + OrderAdd 入 Pending 链）——不在节点线程内
			//    跑全量管理器 pass（重入会扰动 Active 迭代）。
			try {
				SolutionReplaceKRSPollingDrivenFunction(SolView, Engine);
			}
			catch (...) {
			}
			if (!NullElementSetTest(GetEleOrder(SolView,  Solution_Struct::Solution_AddNode),
					NullElementSet) &&
				GetEleOrderSize(GetEleOrder(SolView,  Solution_Struct::Solution_AddNode)) > 0) {
				GetUIntElement(Range) = GetUIntElement(GetEleOrder(
					GetEleOrder(SolView,  Solution_Struct::Solution_AddNode),  0));
				BootstrapHealBuiltForget(GetUIntElement(Range));
				// 纯新投递（EmptyNodeAddress 为空，无被替换旧占位）向 ACM 领到了已回收地址时，
				// 新落地的 0x103 启发占位必须从开工黑名单解封，否则内部投递的筛选任务或子任务（如 CalcPostKeyedIf / FilterKey）
				// 复用旧占位地址后会被 BootstrapIsConstructing 永久跳过。
				if (NullElementSetTest(EmptyNodeAddress, NullElementSet)) {
					BootstrapBuiltBlacklistForget(GetUIntElement(Range));
				}
				BsDbgScopeNotePost(GetEleOrder(Domain,  1), GetUIntElement(Range));
			}
			// spec 参数树写回：工厂将叶转成部署形态 {语境SI,信息}，
			// 而 SMF 深匹配要求挂起节点保持 spec 形态 {绑定,名}——
			// 部署后就地改回 Domain[3] 模板，深匹配方可按名命中。
			if (GetUIntElement(Range) != UINT_MAX &&
				GetEleOrderSize(Domain) > 3 &&
				ElementOrderSetTest(GetEleOrder(Domain,  3), ElementOrderSet) &&
				GetEleOrderSize(GetEleOrder(Domain,  3)) >= 2) {
				Element& TSpec = GetEleOrder(Domain,  3);
				Element WNode;
				GetEleOrder(ParaPair,  0) |= Range;
				GetEleOrder(ParaPair,  1) |= QFMap;
				SvcDiagF("[PQ] wb-pre addr=%u\n", GetUIntElement(Range)); fflush(stderr);
				try {
					GetQuestionFlowMapFunction(ParaPair, WNode);
					if (!NullElementSetTest(WNode, NullElementSet)) {
						ReleaseElementFunction(EmptyElement,
							GetEleOrder(WNode,  DomainTree));
						DeepCopyElement(GetEleOrder(TSpec,  0),
							GetEleOrder(WNode,  DomainTree));
						ReleaseElementFunction(EmptyElement,
							GetEleOrder(WNode,  RangeTree));
						DeepCopyElement(GetEleOrder(TSpec,  1),
							GetEleOrder(WNode,  RangeTree));
						GetEleOrder(ParaPair,  0) |= Range;
						GetEleOrder(ParaPair,  1) &= WNode;
						PutQuestionFlowMapFunction(ParaPair, QFMap);
						SvcDiagF("[PQ] wb-done\n"); fflush(stderr);
					}
				}
				catch (...) {
					SvcDiagF("[PQ] wb-exc\n"); fflush(stderr);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				ZeroElementFunction(EmptyElement, WNode);
			}
		}
		ZeroElementFunction(EmptyElement, SolView);
		ReleaseElementFunction(EmptyElement, EmptyNodeAddress);
		ReleaseElementFunction(EmptyElement, EmptySI);

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapPostInspireQuestion(&OrderedPairSet, &UIntSet, BootstrapPostInspireQuestionFunction);

	// BsSplicePosterPlaceholder：把投递占位节点接入"投递者→后继"之间。
	// poster 的 PostQuestionOrder 移交占位，后继 ante 槽 {poster} 改写为
	// {占位}——SolutionReplace 摘除占位时按既有 PA 重接把后继 ante 指向
	// 子图 P 边界节点，父图后继从而等待子图全解（递归生效）。仅处理
	// ante 恰为 {poster} 单前驱的后继（混合前驱后继跳接会触发 Replace
	// 的 PA 全移除校验异常，故跳过保留原语义）。占位 Post 非空时不
	// 重复接边。
	void BsSplicePosterPlaceholder(Element& Engine,
		unsigned int PosterAddr, unsigned int PendAddr)
	{
		if (PosterAddr == UINT_MAX || PendAddr == UINT_MAX ||
			PosterAddr == PendAddr) {
			return;
		}
		std::lock_guard<std::recursive_mutex> Lock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;

		Element& QFMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Poster, Pend;
		unsigned int SuccA[64], SuccSlot[64];
		unsigned int SuccN = 0;
		try {
			GetUIntElement(UIntElement) = PosterAddr;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= QFMap;
			GetQuestionFlowMapFunction(ParaPair, Poster);
			GetUIntElement(UIntElement) = PendAddr;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetQuestionFlowMapFunction(ParaPair, Pend);
			if (!NullElementSetTest(Poster, NullElementSet) &&
				!NullElementSetTest(Pend, NullElementSet) &&
				Pend.KeySpace != nullptr && Poster.KeySpace != nullptr &&
				GetEleOrderSize(Pend) > MapActiveState &&
				GetEleOrderSize(Poster) > MapActiveState &&
				(GetEleOrder(Pend,  PostQuestionOrder).KeySpace == nullptr ||
				GetEleOrderSize(GetEleOrder(Pend,  PostQuestionOrder)) == 0)) {
				Element& PstPost = GetEleOrder(Poster,  PostQuestionOrder);
				unsigned int PairN =
					ElementOrderSetTest(PstPost, ElementOrderSet) &&
					PstPost.KeySpace != nullptr ? GetEleOrderSize(PstPost) / 2 : 0;
				for (unsigned int midK = 0; midK < PairN && SuccN < 64; midK++) {
					Element& SAddr = GetEleOrder(PstPost,  midK * 2);
					Element& SSlot = GetEleOrder(PstPost,  midK * 2 + 1);
					// archive objects may carry KeySpace=null empty slots; bare
					// GetUIntElement AVs (0xC0000005) - skip bad pairs.
					if (SAddr.KeySpace == nullptr || SAddr.Size < sizeof(unsigned int) ||
						SSlot.KeySpace == nullptr || SSlot.Size < sizeof(unsigned int)) {
					    continue;
					}
					GetUIntElement(UIntElement) = GetUIntElement(SAddr);
					unsigned int Succ = GetUIntElement(UIntElement);
					unsigned int Slot = GetUIntElement(SSlot);
					Element SuccNode;
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetQuestionFlowMapFunction(ParaPair, SuccNode);
					if (NullElementSetTest(SuccNode, NullElementSet) ||
						SuccNode.KeySpace == nullptr ||
						GetEleOrderSize(SuccNode) <= AntecedentQuestionOrder) {
						ZeroElementFunction(EmptyElement, SuccNode);
						continue;
					}
					Element& SAnte = GetEleOrder(SuccNode,  AntecedentQuestionOrder);
					bool SAnteOk = ElementOrderSetTest(SAnte, ElementOrderSet) &&
						SAnte.KeySpace != nullptr;
					Element& SA0 = SAnteOk &&
						GetEleOrderSize(SAnte) > 0 ? GetEleOrder(SAnte,  0) : SuccNode;
					Element& SA1 = SAnteOk &&
						GetEleOrderSize(SAnte) > 1 ? GetEleOrder(SAnte,  1) : SuccNode;
					bool Single = SAnteOk &&
						SA0.KeySpace != nullptr && SA0.Size >= sizeof(unsigned int) &&
						GetEleOrderSize(SAnte) == 2 &&
						GetUIntElement(SA0) == PosterAddr;
					if (Single) {
						// 后继唯一前驱就是投递者：改指占位，并登记 pair 索引。
						if (SA1.KeySpace == nullptr || SA1.Size < sizeof(unsigned int)) {
							ZeroElementFunction(EmptyElement, SuccNode);
							continue;
						}
						GetUIntElement(SA0) = PendAddr;
						GetUIntElement(SA1) = SuccN;
						SuccA[SuccN] = Succ;
						SuccSlot[SuccN] = Slot;
						SuccN++;
						GetUIntElement(UIntElement) = Succ;
						GetEleOrder(ParaPair,  0) |= UIntElement;
						GetEleOrder(ParaPair,  1) &= SuccNode;
						PutQuestionFlowMapFunction(ParaPair, QFMap);
						ZeroElementFunction(EmptyElement, SuccNode);
						GetEleOrder(ParaPair,  1) |= QFMap;
					}
					else {
						ZeroElementFunction(EmptyElement, SuccNode);
					}
				}
				if (SuccN) {
					GetUIntElement(UIntElement) = SuccN * 2;
					UIntNewElementOrderFunction(UIntElement,
						GetEleOrder(Pend,  PostQuestionOrder));
					Element& PendPost = GetEleOrder(Pend,  PostQuestionOrder);
					if (PendPost.KeySpace == nullptr ||
						GetEleOrderSize(PendPost) < SuccN * 2) {
						SvcDiagF("[SPL] pendpost-bad p=%u pend=%u\n",
							PosterAddr, PendAddr); fflush(stderr);
					} else
					for (unsigned int midK = 0; midK < SuccN; midK++) {
						NewUIntElementFunction(EmptyElement,
							GetEleOrder(PendPost,  midK * 2));
						GetUIntElement(GetEleOrder(PendPost,  midK * 2)) = SuccA[midK];
						NewUIntElementFunction(EmptyElement,
							GetEleOrder(PendPost,  midK * 2 + 1));
						GetUIntElement(GetEleOrder(PendPost,  midK * 2 + 1)) = SuccSlot[midK];
					}
					// poster 不再直接门控后继（防其回收时提前释放 ante 槽）。
					GetUIntElement(UIntElement) = 0;
					UIntNewElementOrderFunction(UIntElement, PstPost);
					GetUIntElement(UIntElement) = PosterAddr;
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) &= Poster;
					PutQuestionFlowMapFunction(ParaPair, QFMap);
					GetUIntElement(UIntElement) = PendAddr;
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) &= Pend;
					PutQuestionFlowMapFunction(ParaPair, QFMap);
					SvcDiagF("[SPL] poster=%u pend=%u n=%u\n",
						PosterAddr, PendAddr, SuccN); fflush(stderr);
				}
			} else {
				SvcDiagF("[SPL] skip p=%u pend=%u pn=%d pd=%d psz=%u dsz=%u pfull=%d\n",
					PosterAddr, PendAddr,
					(int)!NullElementSetTest(Poster, NullElementSet),
					(int)!NullElementSetTest(Pend, NullElementSet),
					(unsigned)GetEleOrderSize(Poster),
					(unsigned)GetEleOrderSize(Pend),
					(int)(GetEleOrderSize(Pend) > PostQuestionOrder &&
						GetEleOrder(Pend,  PostQuestionOrder).KeySpace != nullptr &&
						GetEleOrderSize(GetEleOrder(Pend,  PostQuestionOrder)) != 0));
				fflush(stderr);
			}

		}
		catch (...) {
			SvcDiagF("[SPL] exc p=%u pend=%u\n", PosterAddr, PendAddr);
			fflush(stderr);
		}
		ZeroElementFunction(EmptyElement, Poster);
		ZeroElementFunction(EmptyElement, Pend);
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);
	}

	// SEH 壳：归档节点数据可能携带悬空/坏 KeySpace（merged 归档读出的
	// 空槽类问题），C++ catch 捕不到 0xC0000005——splice 在节点线程
	// 内执行，无壳 AV 会打死线程导致链路停摆（CalcPostKeyedTaskFn
	// [AMD] 指纹）。函数无 C++ 对象故可内嵌 __try。
	static void* gSplEA = nullptr;
	__declspec(noinline) bool BsSplicePosterPlaceholderGuarded(
		Element& Engine, unsigned int PosterAddr, unsigned int PendAddr)
	{
		__try {
			BsSplicePosterPlaceholder(Engine, PosterAddr, PendAddr);
			return true;
		}
		__except (gSplEA = (GetExceptionInformation() &&
				GetExceptionInformation()->ExceptionRecord) ?
				GetExceptionInformation()->ExceptionRecord->ExceptionAddress :
				nullptr, EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[SPL] seh p=%u pend=%u code=0x%08X ea=%p\n",
				PosterAddr, PendAddr, (unsigned int)GetExceptionCode(), gSplEA);
			fflush(stderr);
			return false;
		}
	}

	// 主循环再入门：特殊问答流图上仍存在"非主循环键"的挂起节点
	// （未处理的启发性父问题）时，以给定 MapInformation 登录再入节点；
	// 无则不再登录——图排空后专用引擎自然 PDZ_End 终止。
	// Domain = {KRSPDZ, LoopNodeInformation[, SkipOrder]}——可选
	// Domain[2] 为额外跳过键序（收尾/注销键不计入启发性工作）。
	bool BootstrapInspireRearmFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element& Engine = GetEleOrder(Domain,  0);
		Element& QFMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		Element NextAddress;
		NewUIntElementFunction(EmptyElement, NextAddress);

		bool HasHeuristic = false;

		// 两条链都要扫：`Wait(0x5)` 的占位会落在 **Tractable** 链
		// （`OrderAddQuestionFlowMap` 的 `default:` 分支），
		// 只扫 Pending 链时 `MathUIntAdd` 这类节点完全看不见，
		// `Rearm` 于是判定"无启发性工作"、不再入，主循环就此停住。
		for (unsigned int ChainSel9 = 0; ChainSel9 < 2 && !HasHeuristic; ChainSel9++) {
		if (ChainSel9 == 0) FirstPendingQuestionFlowMapFunction(QFMap, NodeAddress);
		else FirstTractableQuestionFlowMapFunction(QFMap, NodeAddress);
		while (GetUIntElement(NodeAddress) != UINT_MAX) {
			GetEleOrder(ParaPair,  0) |= NodeAddress;
			GetEleOrder(ParaPair,  1) |= QFMap;
			NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

			Element PendingNode;
			GetEleOrder(ParaPair,  0) |= NodeAddress;
			GetEleOrder(ParaPair,  1) |= QFMap;
			ReadQuestionFlowMapFunction(ParaPair, PendingNode);

			// Only posted placeholders (QN_Inspire|0x100) count as
			// heuristic work. Plain-Pending deployed nodes are
			// handled by the pending-phase expand, not rearm.
			if (!NullElementSetTest(PendingNode, NullElementSet)) {
				bool IsInspire = false;
				try {
					// 除了投递占位（0x103），还要认**纯 Pending/Wait 的方案名占位**：
					// 图2 首节点被工厂保留为 Pending（无 Inspire 位），
					// 被派单一次就变 Wait(0x5)，PD 构造必然失败并长期滞留。
					// 它们同样是"待处理的启发性父问题"，必须让 Rearm 看到，
					// 否则主循环在它们身上永远不再迭代——`MathUIntAdd`
					// 停在 `st=0x5`、MI 仍是方案名，就是这种情况
					//（`[BL] trhead a=0 st=0x5 mi=MathUIntAdd` 反复出现）。
					{
						unsigned int PSt = GetUIntElement(GetEleOrder(PendingNode,  MapActiveState));
						IsInspire = (PSt & 0x107) == 0x103;
						if (!IsInspire) {
							unsigned int PBase = PSt & 0x7u;
							if (PBase == QuestionNode_StateCode::QN_Pending ||
								PBase == QuestionNode_StateCode::QN_Wait) {
								// 只认"MI 能在路由表里解析出方案名"的节点，
								// 避免把普通工作节点也算成启发性工作（会无限再入）。
								// 判据只用 MI 的**形态**（大写字母开头的标识符），
								// 不去查路由表：路由表在 Service_Base，
								// 跨模块调用要额外的导出符号，而这里只判"像不像方案名"
								// 就够——普通工作节点（`UIntAdd` 这种算子）同样是大写标识符，
								// 但它们被派单后是 Success，不会停在 Pending/Wait，
								// 所以不会误判成"永远再入"。
								try {
									Element& MIe = GetEleOrder(PendingNode, MapInformation);
									if (MIe.KeySpace != nullptr && MIe.Size > 1) {
										unsigned char C0 = (unsigned char)MIe.KeySpace[0];
										if (C0 >= 'A' && C0 <= 'Z') {
											bool Ident = true;
											for (unsigned int mc = 0; mc < MIe.Size; mc++) {
												unsigned char ch = (unsigned char)MIe.KeySpace[mc];
												if (ch == 0 || ch == 10) break;
												if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
													(ch >= '0' && ch <= '9') || ch == '_')) { Ident = false; break; }
											}
											if (Ident) IsInspire = true;
										}
									}
								}
								catch (...) {}
							}
						}
					}
				}
				catch (...) { IsInspire = false; }
				if (!IsInspire) {
					ZeroElementFunction(EmptyElement, PendingNode);
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
					continue;
				}
			}

			// 与主循环键不同 → 是待处理的启发性父问题。
			GetEleOrder(ParaPair,  0) |= GetEleOrder(PendingNode,  MapInformation);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

			bool IsSelf = GetBoolElement(BoolElement);
			// 可选跳过集：收尾/注销等基础设施键不计入启发性工作。
			if (!IsSelf && GetEleOrderSize(Domain) > 2 &&
				!NullElementSetTest(GetEleOrder(Domain,  2), NullElementSet)) {
				Element& SkipOrder = GetEleOrder(Domain,  2);
				unsigned int SkipCount = GetEleOrderSize(SkipOrder);
				for (unsigned int midK = 0; midK < SkipCount; midK++) {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(PendingNode,  MapInformation);
					GetEleOrder(ParaPair,  1) |= GetEleOrder(SkipOrder,  midK);
					ElementEqualFunction(ParaPair, BoolElement);
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
					if (GetBoolElement(BoolElement)) {
						IsSelf = true;
						break;
					}
				}
			}

			if (!NullElementSetTest(PendingNode, NullElementSet) &&
				PendingNode.Size >= (QuestionNode_Struct::MapActiveState + 1) * sizeof(Element)) {
				static unsigned int s_R9 = 0;
				if (s_R9 < 30) {
					s_R9++;
					char T9[32] = { 0 };
					try {
						Element& M9 = GetEleOrder(PendingNode, MapInformation);
						if (M9.KeySpace != nullptr && M9.Size > 0) {
							unsigned int L9 = M9.Size - 1 < 31 ? M9.Size - 1 : 31;
							memcpy(T9, M9.KeySpace, L9);
						}
					}
					catch (...) {}
					unsigned int S9 = 0;
					try { S9 = GetUIntElement(GetEleOrder(PendingNode, MapActiveState)); } catch (...) {}
					fprintf(stderr, "[RARM] ch=%u a=%u st=0x%X self=%d mi=%s%c",
						ChainSel9, GetUIntElement(NodeAddress), S9, (int)IsSelf, T9, 10);
					fflush(stderr);
				}
			}
			ZeroElementFunction(EmptyElement, PendingNode);

			if (!IsSelf) {
				HasHeuristic = true;
				break;
			}

			GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
		}

		}
		ReleaseElementFunction(EmptyElement, NextAddress);
		ReleaseElementFunction(EmptyElement, NodeAddress);
		ReleaseElementFunction(EmptyElement, BoolElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;
		if (HasHeuristic) {
			// 以主循环键登录再入节点（下一次捕获-分派迭代展开）。
			Element PostDomain;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, PostDomain);
			GetEleOrder(PostDomain,  0) |= Engine;
			GetEleOrder(PostDomain,  1) |= GetEleOrder(Domain,  1);

			Element PostRange;
			NewUIntElementFunction(EmptyElement, PostRange);
			GetUIntElement(PostRange) = UINT_MAX;
			BootstrapPostInspireQuestionFunction(PostDomain, PostRange);
			ReleaseElementFunction(EmptyElement, PostRange);
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDomain,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDomain,  1));
			ReleaseElementFunction(EmptyElement, PostDomain);

			GetBoolElement(Range) = true;
		}

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapInspireRearm(&OrderedPairSet, &BoolSet, BootstrapInspireRearmFunction);

	// 收尾状态机（逐层退出第一层）：特殊问答流图排空（无启发性挂起、
	// 无在飞处理——Tractable 链上仅本节点）后按标志推进两级收尾：
	//   ① !APosted → 置 APosted 并抛"收尾A"键控节点（释放工作参数）；
	//   ② !BPosted → 置 BPosted 并抛"收尾B"键控节点（释放字典流程参数）。
	// 每级收尾解法尾部自行抛"注销"键控节点（其 .pi Logout 参数在部署时
	// 统一摘除语境键）；注销B 节点置引擎 Exit 标志 → PDZ_End。
	// 存在启发性工作/在飞处理时仅抛再入节点继续循环。
	// Domain = {引擎, 循环键, 收尾A键, 收尾B键, 自身键, APosted, ADone,
	//           BPosted, BDone}（后四者为 Bool 语境项，就地写）；Range=Bool。
	// 判定节点 MapInformation 是否为基础设施名：Domain[1..4] 四个键或
	// 引擎常驻机件映射名（Replace/RecyclePD/AllotPD/PushBack/Recycle——
	// 此类节点是零轮询机自身组件，常驻图内，不计入启发性工作）。
	static bool BootstrapIsInfraMapName(
		Element& NodeMI, Element& Domain, Element& ParaPair, Element& BoolElement)
	{
		using namespace KRSPDZ_MS_Parameter;
		for (unsigned int midK = 1; midK <= 4 && midK < GetEleOrderSize(Domain); midK++) {
			GetEleOrder(ParaPair,  0) |= NodeMI;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  midK);
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
			if (GetBoolElement(BoolElement)) {
				return true;
			}
		}
		for (unsigned int midK = 0; midK < KRSPDZ_MS_MapNumber; midK++) {
			GetEleOrder(ParaPair,  0) |= NodeMI;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(KRSPollingDrivenZero_MapSearcher,  midK);
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
			if (GetBoolElement(BoolElement)) {
				return true;
			}
		}
		// 基础设施 map 名（自管理图的节点类型）：主循环三件套、
		// 收尾/注销图节点原语——它们的执行进度由 WindDown 状态机
		// 与解法链自身驱动，不计入启发性工作。
		static const char* InfraMapNames[] = {
			"KRSPollingDrivenZeroReplace", "KRSPollingDrivenZeroRecyclePD",
			"KRSPollingDrivenZeroAllotPD", "KRSPollingDrivenZeroPushBack",
			"KRSPollingDrivenZeroRecycle",
			"BootstrapInspireWindDown", "BootstrapCatchInspire",
			"BootstrapBuildKeyedSolution", "BootstrapWaitInspireDrain",
			"BootstrapPostInspireQuestion", "BootstrapSetBool",
			"BootstrapClearBool", "BootstrapSetEngineExit",
			"BootstrapReleaseByType", "ReleaseElement",
			"BootstrapInspireRearm", "NewBoolElement",
			"ReleaseSolutionLanguageExplainManager", "ReleaseSolutionFactory" };
		Element NameStr;
		NewStringFunction(EmptyElement, NameStr);
		Element NameEle;
		for (unsigned int midK = 0; midK < sizeof(InfraMapNames) / sizeof(InfraMapNames[0]); midK++) {
			GetStringElement(NameStr) = InfraMapNames[midK];
			StringToStreamFunction(NameStr, NameEle);
			GetEleOrder(ParaPair,  0) |= NodeMI;
			GetEleOrder(ParaPair,  1) |= NameEle;
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
			ReleaseElementFunction(EmptyElement, NameEle);
			if (GetBoolElement(BoolElement)) {
				ReleaseStringFunction(EmptyElement, NameStr);
				return true;
			}
		}
		ReleaseStringFunction(EmptyElement, NameStr);

		// Domain[9] 存在时视为基础设施键序（分派/构建/收尾/注销全键集）——
		// 已抛出但尚未认领的键控节点不计入启发性工作。
		if (GetEleOrderSize(Domain) > 9 &&
			!NullElementSetTest(GetEleOrder(Domain,  9), NullElementSet)) {
			Element& SkipOrder = GetEleOrder(Domain,  9);
			for (unsigned int midK = 0; midK < GetEleOrderSize(SkipOrder); midK++) {
				GetEleOrder(ParaPair,  0) |= NodeMI;
				GetEleOrder(ParaPair,  1) |= GetEleOrder(SkipOrder,  midK);
				ElementEqualFunction(ParaPair, BoolElement);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				if (GetBoolElement(BoolElement)) {
					return true;
				}
			}
		}
		return false;
	}

	bool BootstrapInspireWindDownFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);

		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;


		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;

		Element& Engine = GetEleOrder(Domain,  0);
		Element& QFMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
		Element& LoopKey = GetEleOrder(Domain,  1);
		Element& SelfKey = GetEleOrder(Domain,  4);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		Element NextAddress;
		NewUIntElementFunction(EmptyElement, NextAddress);

		bool HasWork = false;
		Element& APosted = GetEleOrder(Domain,  5);
		Element& BPosted = GetEleOrder(Domain,  7);
		// 静默期（APosted 已置）：业务节点已被 AllotPD 静默栅阻断，
		// 滞留链上的业务节点视为已弃置，不再计入工作——否则收尾
		// 状态机会被永不派发的残留节点卡在 postidx=1。
		bool QuiescePhase = !NullElementSetTest(APosted, NullElementSet) &&
			GetBoolElement(APosted);

		// 挂起链：存在与循环键不同的挂起节点 → 仍有启发性工作。
		FirstPendingQuestionFlowMapFunction(QFMap, NodeAddress);
		while (GetUIntElement(NodeAddress) != UINT_MAX) {
			GetEleOrder(ParaPair,  0) |= NodeAddress;
			GetEleOrder(ParaPair,  1) |= QFMap;
			NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

			Element PendingNode;
			GetEleOrder(ParaPair,  0) |= NodeAddress;
			GetEleOrder(ParaPair,  1) |= QFMap;
			ReadQuestionFlowMapFunction(ParaPair, PendingNode);

			bool IsLoop = false;
			bool Settled = false;
			if (!NullElementSetTest(PendingNode, NullElementSet)) {
				IsLoop = BootstrapIsInfraMapName(
					GetEleOrder(PendingNode,  MapInformation),
					Domain, ParaPair, BoolElement);
				// Consumed placeholders keep their chain slot until
				// SolutionReplace physically removes them -- a settled
				// node (Processed/Success) is not outstanding work.
				try {
					unsigned int StW = GetUIntElement(
						GetEleOrder(PendingNode,  MapActiveState)) & 0x7;
					Settled = (StW == QuestionNode_StateCode::QN_Processed ||
						StW == QuestionNode_StateCode::QN_Success);
				}
				catch (...) { Settled = false; }
			}
			{
				Element& PDMI = GetEleOrder(PendingNode,  MapInformation);
				if (!NullElementSetTest(PendingNode, NullElementSet) &&
					!NullElementSetTest(PDMI, NullElementSet)) {
				}
			}
			ZeroElementFunction(EmptyElement, PendingNode);

			if (!IsLoop && !Settled && !QuiescePhase) {
				Element MIEle;
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= QFMap;
				ReadQuestionFlowMapFunction(ParaPair, MIEle);
				ZeroElementFunction(EmptyElement, MIEle);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				HasWork = true;
				break;
			}
			GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
		}

		// 可处理链：除本节点（自身键）外仍有节点 → 在飞处理未排空。
		// 本节点执行时自身以 QN_Wait 挂在 Tractable 链上。
		//
		// ★ 带 Inspire 位的节点是**等人的占位**，不是"在飞的工作"。
		// 漏掉这一条会让收尾状态机永远停在 HasWork=true：占位被
		// pend-promote 搬到 Tractable 链后一直待在那里（捕获器不扫这条
		// 链、AllotPD 又按 ALOI 跳过它），WindDown 每轮把它数成工作，
		// 于是 APosted/BPosted 永不置位、循环永不收尾也不推进——
		// 实测 WindDown 的 10 个参数每轮读数完全相同（APosted/BPosted
		// 恒 00），`[ASQ] same=1008` 空转、`[STALL] node=0
		// mi=BootstrapInspireWindDown` 长期滞留。
		if (!HasWork) {
			FirstTractableQuestionFlowMapFunction(QFMap, NodeAddress);
			while (GetUIntElement(NodeAddress) != UINT_MAX) {
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= QFMap;
				NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

				Element TractableNode;
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= QFMap;
				ReadQuestionFlowMapFunction(ParaPair, TractableNode);

				bool IsSelf = false;
				if (!NullElementSetTest(TractableNode, NullElementSet)) {
					IsSelf = BootstrapIsInfraMapName(
						GetEleOrder(TractableNode,  MapInformation),
						Domain, ParaPair, BoolElement);
					// 占位（带 Inspire 位、未结算）不计工作。
					if (!IsSelf) {
						try {
							unsigned int StT = GetUIntElement(
								GetEleOrder(TractableNode,  MapActiveState));
							bool Settled = (StT & 0x7u) == QuestionNode_StateCode::QN_Processed
								|| (StT & 0x7u) == QuestionNode_StateCode::QN_Success
								|| (StT & 0x7u) == QuestionNode_StateCode::QN_Zero;
							if ((StT & QuestionNode_StateCode::QN_Inspire) != 0 && !Settled) {
								IsSelf = true;
							}
						}
						catch (...) {}
					}
				}
				ZeroElementFunction(EmptyElement, TractableNode);

				if (!IsSelf && !QuiescePhase) {
					HasWork = true;
					break;
				}
				GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
			}
		}

		// 不可解链：部署图的 TraUntractable 节点（待激活的解法阶段）
		// 是尚未完成的工作——分派/构建/收尾图执行途中必滞留此类
		// 节点；QN_Untractable 为已结算的终结节点，不算工作。
		if (!HasWork) {
			FirstUntractableQuestionFlowMapFunction(QFMap, NodeAddress);
			while (GetUIntElement(NodeAddress) != UINT_MAX) {
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= QFMap;
				NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

				Element UntractableNode;
				GetEleOrder(ParaPair,  0) |= NodeAddress;
				GetEleOrder(ParaPair,  1) |= QFMap;
				ReadQuestionFlowMapFunction(ParaPair, UntractableNode);

				if (!NullElementSetTest(UntractableNode, NullElementSet) &&
					(GetUIntElement(GetEleOrder(UntractableNode,  MapActiveState)) & 0x7)
						== QuestionNode_StateCode::QN_TraUntractable &&
					!QuiescePhase &&
					!BootstrapIsInfraMapName(
						GetEleOrder(UntractableNode,  MapInformation),
						Domain, ParaPair, BoolElement)) {
					HasWork = true;
					ZeroElementFunction(EmptyElement, UntractableNode);
					break;
				}
				ZeroElementFunction(EmptyElement, UntractableNode);
				GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
			}
		}

		// 解决方案管理器中尚待替换的解法 → 替换未生效，仍有工作。
		if (!HasWork) {
			using namespace KRSSolutionManager_Struct;
			using namespace Solution_Struct;
			Element& SolMgr = GetEleOrder(Engine,  KRSPDZ_SolutionManager);
			unsigned int SolEnd = GetUIntElement(GetEleOrder(GetEleOrder(SolMgr,  KRSSolutionParameter),  KRSSolutionOrderEnd));
			for (unsigned int midS = 0; midS < SolEnd && !HasWork; midS++) {
				Element Sol;
				GetUIntElement(UIntElement) = midS;
				GetEleOrder(ParaPair,  0) |= UIntElement;
				GetEleOrder(ParaPair,  1) |= SolMgr;
				ReadKRSSolutionManagerFunction(ParaPair, Sol);
				if (!NullElementSetTest(Sol, NullElementSet) &&
					GetUIntElement(GetEleOrder(Sol,  SolutionState)) == SolutionStateCode::Solution_Pending &&
					!QuiescePhase) {
					HasWork = true;
				}
				ZeroElementFunction(EmptyElement, Sol);
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
		}

		ReleaseElementFunction(EmptyElement, NextAddress);
		ReleaseElementFunction(EmptyElement, NodeAddress);

		// 在飞执行：PD 派发节点执行期间不在任何链上——仅本节点在飞
		// 才算无工作；其余在飞执行一律视为未排空。
		if (!HasWork && QuestionFlowExecInFlight(Engine) > 1) {
			HasWork = true;
		}


		// 推进状态机——每步先就地置标志再抛键控节点，崩溃重启亦不
		// 重投；每步附挂一个循环再入节点保证下轮捕获覆盖新节点。
		unsigned int PostKeyIndex = UINT_MAX;
		if (HasWork) {
			PostKeyIndex = 1;
		}
		else if (!GetBoolElement(APosted)) {
			GetBoolElement(APosted) = true;
			// 静默栅生效点：此后 AllotPD 不再派发业务节点，
			// 在飞者由排空门收敛后方可释放共享项。
			QuestionFlowQuiesceSet(Engine);
			PostKeyIndex = 2;
		}
		else if (!GetBoolElement(BPosted)) {
			GetBoolElement(BPosted) = true;
			PostKeyIndex = 3;
		}


		// 附投循环再入节点作"存活信标"：挂起链一旦瞬时空，回收通路
		// 即置 PDZ_End。但收尾B 抛出后不再繁殖迭代——收尾B 解法在
		// 排空门后独占释放共享项，其尾部自带捕获-认领驱动注销B。
		unsigned int PostKeys[2];
		unsigned int PostCount = 0;
		if (PostKeyIndex != UINT_MAX && PostKeyIndex != 1) {
			PostKeys[PostCount++] = PostKeyIndex;
		}
		if (!GetBoolElement(BPosted)) {
			PostKeys[PostCount++] = 1;
		}
		for (unsigned int midK = 0; midK < PostCount; midK++) {
			Element PostDomain;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, PostDomain);
			GetEleOrder(PostDomain,  0) |= Engine;
			GetEleOrder(PostDomain,  1) |= GetEleOrder(Domain,  PostKeys[midK]);

			Element PostRange;
			NewUIntElementFunction(EmptyElement, PostRange);
			GetUIntElement(PostRange) = UINT_MAX;
			try {
				BootstrapPostInspireQuestionFunction(PostDomain, PostRange);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, PostRange);
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDomain,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDomain,  1));
			ReleaseElementFunction(EmptyElement, PostDomain);
		}
		GetBoolElement(Range) = true;

		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapInspireWindDown(&ElementOrderSet, &BoolSet, BootstrapInspireWindDownFunction);

	// 排空门：自旋等待本引擎在飞执行数降至阈值（自身+机件瞬时余量），
	// 供收尾解法在释放共享项前排空所有并发迭代。
	// Domain = {KRSPDZ}；Range 未用。
	// Hosts (ServiceEngine sandbox) register a QFM-yield primitive so
	// the drain wait releases the innermost map lock between polls;
	// null falls back to a plain sleep (non-sandbox callers). A bare
	// 1ms sleep here held QFM up to 60s per dispatch and wedged the
	// whole daemon (step pump + request loop both park on QFM).
	static bool (*gBootstrapWaitYieldFn)(void) = nullptr;
	void BootstrapWaitYieldHookSet(bool (*Fn)(void))
	{
		gBootstrapWaitYieldFn = Fn;
	}
	bool BootstrapWaitInspireDrainFunction(Element& Domain, Element& Range)
	{
		Element& Engine = GetEleOrder(Domain,  0);
		unsigned int Stable = 0;
		for (unsigned int midI = 0; midI < 6000; midI++) {
			unsigned int InFlight = QuestionFlowExecInFlight(Engine);
			if (InFlight <= 3) {
				if (++Stable >= 5) {
					break;
				}
			}
			else {
				Stable = 0;
			}
			if (gBootstrapWaitYieldFn != nullptr) {
				if (gBootstrapWaitYieldFn()) break;
			}
			else {
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
		}
		return true;
	}

	Map BootstrapWaitInspireDrain(&ElementOrderSet, &NullElementSet, BootstrapWaitInspireDrainFunction);

	// 置引擎退出标志：收尾末级由注销B解决方案节点调用，
	// 下一轮 RecursionMain 检出后逐层退出。
	// Domain = KRSPDZ（引擎元素）；Range 未用。
	bool BootstrapSetEngineExitFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		if (NullElementSetTest(GetEleOrder(Domain,  KRSPDZ_Exit), NullElementSet)) {
			NewBoolElementFunction(EmptyElement, GetEleOrder(Domain,  KRSPDZ_Exit));
		}
		GetBoolElement(GetEleOrder(Domain,  KRSPDZ_Exit)) = true;

		return true;
	}

	Map BootstrapSetEngineExit(&NullElementSet, &NullElementSet, BootstrapSetEngineExitFunction);

	// 置 Bool 元素为真——收尾解法以此置完成标志（ADone/BDone）。
	// Domain 为 Bool 元素（叶子就地写）；Range 未用。
	bool BootstrapSetBoolFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Domain, NullElementSet)) {
			return false;
		}
		GetBoolElement(Domain) = true;
		return true;
	}

	Map BootstrapSetBool(&NullElementSet, &NullElementSet, BootstrapSetBoolFunction);

	// 置 Bool 元素为假——busy 信号量复位（dispatch/build 解法尾节点用，
	// 与 BuildKeyed 的锁内 CAS 检查配对保证共享工作槽解法实例串行）。
	bool BootstrapClearBoolFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Domain, NullElementSet)) {
			return false;
		}
		GetBoolElement(Domain) = false;
		return true;
	}



	// ===== 调试作用域：任务键集合 + 构建记录（节点区间/参数名）=====
	static std::set<std::string> BsDbgScopeKeys;
	static std::vector<BootstrapDbgScopeBuildRec> BsDbgScopeBuilds;
	static std::vector<BootstrapDbgScopePostRec> BsDbgScopePosts;
	static std::recursive_mutex BsDbgScopeMutex;

	static std::string BsDbgScopeKeyOf(Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr || KeyEl.Size == 0) return std::string();
		std::string Key(KeyEl.KeySpace, KeyEl.Size);
		while (!Key.empty() && Key.back() == '\0') Key.pop_back();
		return Key;
	}

	void BootstrapDbgScopeReset()
	{
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		BsDbgScopeKeys.clear();
		BsDbgScopeBuilds.clear();
		BsDbgScopePosts.clear();
	}

	// 投递登记：PostInspireQuestion 每成功挂入一个 Pending 父节点记一行。
	// 同 {键,地址} 去重（dedupe 早退路径会重复命中既有节点）。
	static void BsDbgScopeNotePost(Element& KeyEl, unsigned int Addr)
	{
		std::string Key = BsDbgScopeKeyOf(KeyEl);
		if (Key.empty() || Addr == UINT_MAX) return;
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		for (auto& P : BsDbgScopePosts) {
			if (P.Key == Key && P.Addr == Addr) return;
		}
		if (BsDbgScopePosts.size() > 256) {
			BsDbgScopePosts.erase(BsDbgScopePosts.begin(),
				BsDbgScopePosts.begin() + (BsDbgScopePosts.size() - 256));
		}
		BsDbgScopePosts.push_back({ Key, Addr, GetTickCount() });
		fflush(stderr);
	}
	// Keyed registration: caller supplies the task key and poster directly.
	void BsDbgScopeNoteKeyedPost(const std::string& Key,
		unsigned int Addr, unsigned int Poster)
	{
		if (Key.empty() || Addr == UINT_MAX) return;
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		for (auto& P : BsDbgScopePosts) {
			if (P.Key == Key && P.Addr == Addr) { P.Poster = Poster; return; }
		}
		if (BsDbgScopePosts.size() > 256) {
			BsDbgScopePosts.erase(BsDbgScopePosts.begin(),
				BsDbgScopePosts.begin() + (BsDbgScopePosts.size() - 256));
		}
		BsDbgScopePosts.push_back({ Key, Addr, GetTickCount(), Poster });
	}
	void BsDbgScopePostSetPoster(unsigned int Addr, unsigned int Poster)
	{
		if (Addr == UINT_MAX || Poster == UINT_MAX || Poster == 0) return;
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		for (auto& P : BsDbgScopePosts) {
			if (P.Addr == Addr) { P.Poster = Poster; return; }
		}
	}

	void BootstrapDbgScopeAddKeyEl(Element& KeyEl)
	{
		std::string Key = BsDbgScopeKeyOf(KeyEl);
		if (Key.empty()) return;
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		BsDbgScopeKeys.insert(Key);
	}

	// SLM 参数名表（用于 vars 过滤）：遍历 SL_MapParameter 的行。
	static void BsDbgScopeCollectParams(Element& SLM, std::vector<std::string>& Out)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		try {
			Element& MP = GetEleOrder(SLM,  SL_MapParameter);
			Element& PD = GetEleOrder(MP,  SLPD_Parameter);
			if (!ElementOrderSetTest(GetEleOrder(MP,  SLPD_Order), ElementOrderSet)) return;
			unsigned int End = GetUIntElement(GetEleOrder(PD,  SLPD_End));
			unsigned int Page = GetUIntElement(GetEleOrder(PD,  SLPD_PageSize));
			if (Page == 0 || End == 0) return;
			unsigned int OrdPages = GetEleOrderSize(GetEleOrder(MP,  SLPD_Order));
			for (unsigned int I = 0; I < End; I++) {
				if (I / Page >= OrdPages) break;
				Element& E = GetEleOrder(GetEleOrder(MP,  SLPD_Order),  I / Page);
				unsigned int O = (I % Page) * SLPD_OrderSize;
				if (!ElementOrderSetTest(E, ElementOrderSet) || GetEleOrderSize(E) <= O) continue;
				Element& Row = GetEleOrder(E,  O);
				if (!ElementOrderSetTest(Row, ElementOrderSet) ||
					GetEleOrderSize(Row) <= SLPD_ParameterName) continue;
				Element& NameE = GetEleOrder(Row,  SLPD_ParameterName);
				if (NameE.KeySpace == nullptr || NameE.Size == 0) continue;
				std::string Nm(NameE.KeySpace, NameE.Size);
				while (!Nm.empty() && Nm.back() == '\0') Nm.pop_back();
				if (!Nm.empty()) Out.push_back(Nm);
			}
		}
		catch (...) {}
	}


	// SLM 参数绑定行（用于 vars 显示）：{参数名, 项键深拷贝}。
	// 项键 = SLPD_BaseInformation——沙盒编译 SLM 的 Information 槽恒空，
	// 绑定键在 BaseInformation（与 InitSandboxCommonVars 项键同族）。
	__declspec(noinline) static bool BsDbgScopeVarKeyGuarded(
		Element& KeyE, Element& Dst)
	{
		__try {
			if (KeyE.KeySpace == nullptr || KeyE.Size == 0 ||
				NullElementSetTest(KeyE, NullElementSet)) return false;
			DeepCopyElement(KeyE, Dst);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	static void BsDbgScopeCollectVarRows(Element& SLM,
		std::vector<BootstrapDbgScopeVarRow>& Out)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		try {
			Element& MP = GetEleOrder(SLM,  SL_MapParameter);
			Element& PD = GetEleOrder(MP,  SLPD_Parameter);
			if (!ElementOrderSetTest(GetEleOrder(MP,  SLPD_Order), ElementOrderSet)) return;
			unsigned int PEnd = GetUIntElement(GetEleOrder(PD,  SLPD_End));
			unsigned int Page = GetUIntElement(GetEleOrder(PD,  SLPD_PageSize));
			if (Page == 0 || PEnd == 0) return;
			unsigned int OrdPages = GetEleOrderSize(GetEleOrder(MP,  SLPD_Order));
			for (unsigned int I = 0; I < PEnd; I++) {
				if (I / Page >= OrdPages) break;
				Element& E = GetEleOrder(GetEleOrder(MP,  SLPD_Order),  I / Page);
				unsigned int O = (I % Page) * SLPD_OrderSize;
				if (!ElementOrderSetTest(E, ElementOrderSet) || GetEleOrderSize(E) <= O) continue;
				Element& Row = GetEleOrder(E,  O);
				if (!ElementOrderSetTest(Row, ElementOrderSet) ||
					GetEleOrderSize(Row) <= SLPD_LoginOutState) continue;
				Element& BITypeE = GetEleOrder(Row,  SLPD_BIType);
				if (BITypeE.KeySpace != nullptr && BITypeE.Size >= sizeof(unsigned int) &&
					GetUIntElement(BITypeE) == DomainInformationTypeName::Empty_Type) continue;
				Element& NameE = GetEleOrder(Row,  SLPD_ParameterName);
				if (NameE.KeySpace == nullptr || NameE.Size == 0) continue;
				BootstrapDbgScopeVarRow R;
				R.Name.assign(NameE.KeySpace, NameE.Size);
				while (!R.Name.empty() && R.Name.back() == '\0') R.Name.pop_back();
				if (R.Name.empty() || R.Name == "EmptyElement") continue;
				Element& StateE = GetEleOrder(Row,  SLPD_LoginOutState);
				if (StateE.KeySpace != nullptr && StateE.Size >= sizeof(unsigned int)) {
					R.Mode = GetUIntElement(StateE);
				}
				Element& KeyE = GetEleOrder(Row,  SLPD_BaseInformation);
				Element* KeyP = new Element();
				if (BsDbgScopeVarKeyGuarded(KeyE, *KeyP)) {
					R.Key = std::shared_ptr<Element>(KeyP,
						[](Element* Pe) { if (Pe != nullptr) {
							ReleaseElementFunction(EmptyElement, *Pe); delete Pe; } });
				}
				else {
					delete KeyP;
				}
				Out.push_back(R);
			}
		}
		catch (...) {}
	}

	// 构建时全图骨架快照：把 [Start,End) 区间的节点（MI/前驱）记入
	// 构建记录——渲染以快照为骨架，实时状态另查，回收节点标 done，
	// 链不再随节点回收"缺块"。机件节点不快照（与渲染侧 InfraMI 同表）。
	static bool BsDbgScopeInfraMI(const std::string& MI)
	{
		return MI.compare(0, 19, "KRSPollingDrivenZero") == 0 ||
			MI == "DbgCatchKeyedPending" || MI == "ServiceRouteDomain" ||
			MI == "BootstrapBuildKeyedSolution" || MI == "BootstrapInspireRearm" ||
			MI == "BootstrapPostInspireQuestion" || MI == "BootstrapInspireWindDown" ||
			MI == "BootstrapWaitInspireDrain" || MI == "BootstrapCatchInspire" ||
			MI == "DbgInspireLoop";
	}

	static void BsDbgScopeSnapOne(Element& Order, unsigned int PageSize,
		unsigned int PageCount, unsigned int A,
		std::vector<BootstrapDbgScopeNodeSnap>& Out)
	{
		using namespace QuestionNode_Struct;
		unsigned int PI = A / PageSize, Slot = A % PageSize;
		if (PI >= PageCount) return;
		Element& Page = GetEleOrder(Order,  PI);
		if (!ElementOrderSetTest(Page, ElementOrderSet) ||
			Slot >= GetEleOrderSize(Page)) return;
		Element& Node = GetEleOrder(Page,  Slot);
		if (NullElementSetTest(Node, NullElementSet) ||
			!ElementOrderSetTest(Node, ElementOrderSet) ||
			GetEleOrderSize(Node) <= SuperIndex) return;
		BootstrapDbgScopeNodeSnap S;
		S.Addr = A;
		Element& M = GetEleOrder(Node,  MapInformation);
		if (M.KeySpace != nullptr && M.Size > 0) {
			S.MI.assign(M.KeySpace, M.Size);
			while (!S.MI.empty() && S.MI.back() == 0) S.MI.pop_back();
		}
		if (!S.MI.empty() && BsDbgScopeInfraMI(S.MI)) return;
		Element& SE2 = GetEleOrder(Node,  MapActiveState);
		if (SE2.KeySpace != nullptr && SE2.Size == sizeof(unsigned int)) {
			S.Flags = GetUIntElement(SE2);
		}
		Element& AnteOrd = GetEleOrder(Node,  AntecedentQuestionOrder);
		if (ElementOrderSetTest(AnteOrd, ElementOrderSet)) {
			unsigned int ASize = GetEleOrderSize(AnteOrd);
			for (unsigned int k = 0; k + 1 < ASize; k += 2) {
				Element& T = GetEleOrder(AnteOrd,  k);
				if (T.KeySpace == nullptr ||
					T.Size != sizeof(unsigned int)) continue;
				S.Ante.push_back(GetUIntElement(T));
			}
		}
		Out.push_back(S);
	}
	// Addrs 非空：按真实新增节点表拍快照（解法复用槽位时 QFM 高水位不涨，
	// [Start,End) 区间扫描会漏掉全部复用节点）。
	static void BsDbgScopeSnapNodes(Element& QFM, unsigned int Start,
		unsigned int End, const std::vector<unsigned int>* Addrs,
		std::vector<BootstrapDbgScopeNodeSnap>& Out)
	{
		using namespace QuestionFlowMap_Struct;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		try {
			Element& Prm = GetEleOrder(QFM,  QFM_Parameter);
			if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
				GetEleOrderSize(Prm) <= QFM_End) return;
			unsigned int PageSize = GetUIntElement(GetEleOrder(Prm,  QFM_PageSize));
			unsigned int QEnd = GetUIntElement(GetEleOrder(Prm,  QFM_End));
			Element& Order = GetEleOrder(QFM,  QFM_Order);
			unsigned int PageCount = GetEleOrderSize(Order);
			if (PageSize == 0 || PageCount == 0) return;
			if (Addrs != nullptr) {
				for (auto A : *Addrs) {
					BsDbgScopeSnapOne(Order, PageSize, PageCount, A, Out);
				}
				return;
			}
			if (End > QEnd) End = QEnd;
			for (unsigned int A = Start; A < End; A++) {
				BsDbgScopeSnapOne(Order, PageSize, PageCount, A, Out);
			}
		}
		catch (...) {}
	}
	// SEH守卫包装：采集器 AV 时记诊断并排空遗留 QFM 锁深度，
	// 不外溢击穿 BK 调用方（__try 不能落在带析构对象的函数内）。
	__declspec(noinline) static void BsDbgScopeCollectVarRowsGuarded(
		Element& SLM, std::vector<BootstrapDbgScopeVarRow>& Out)
	{
		__try { BsDbgScopeCollectVarRows(SLM, Out); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			BsSemLog("[SCOPE] varrows AV\n");
		}
	}

	__declspec(noinline) static void BsDbgScopeSnapNodesGuarded(
		Element& QFM, unsigned int Start, unsigned int End,
		const std::vector<unsigned int>* Addrs,
		std::vector<BootstrapDbgScopeNodeSnap>& Out)
	{
		__try { BsDbgScopeSnapNodes(QFM, Start, End, Addrs, Out); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			QuestionFlowMapDrainSelf();
			BsSemLog("[SCOPE] snapnodes AV\n");
		}
	}

	void BootstrapDbgScopeNoteBuild(Element& KeyEl, unsigned int Start,
		unsigned int End, Element& SLM, Element& QFM,
		const std::vector<unsigned int>& Addrs, unsigned int ReplaceAddr)
	{
		std::string Key = BsDbgScopeKeyOf(KeyEl);
		if (Key.empty() || (End <= Start && Addrs.empty())) return;
		BootstrapDbgScopeBuildRec Rec;
		Rec.Key = Key;
		Rec.Start = Start;
		Rec.End = End;
		Rec.ReplaceAddr = ReplaceAddr;
		BsDbgScopeCollectParams(SLM, Rec.Params);
		BsDbgScopeCollectVarRowsGuarded(SLM, Rec.Vars);
		BsDbgScopeSnapNodesGuarded(QFM, Start, End,
			Addrs.empty() ? nullptr : &Addrs, Rec.Nodes);
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		// ��¼�ⶥ���ڵ��λ�Ḵ�ã��¾�������������޹ؽڵ㡪��ֻ�������������
		if (BsDbgScopeBuilds.size() > 128) {
			BsDbgScopeBuilds.erase(BsDbgScopeBuilds.begin(),
				BsDbgScopeBuilds.begin() + (BsDbgScopeBuilds.size() - 128));
		}
		BsDbgScopeBuilds.push_back(Rec);
		BsSemLog("[SCOPE] build key=%s nodes=[%u,%u) params=%u snap=%u vars=%u\n",
			Key.c_str(), Start, End, (unsigned int)Rec.Params.size(),
			(unsigned int)Rec.Nodes.size(), (unsigned int)Rec.Vars.size());
	}

	void BootstrapDbgScopeSnapshot(std::vector<std::string>& Keys,
		std::vector<BootstrapDbgScopeBuildRec>& Builds,
		std::vector<BootstrapDbgScopePostRec>& Posts)
	{
		std::lock_guard<std::recursive_mutex> Lock(BsDbgScopeMutex);
		Keys.assign(BsDbgScopeKeys.begin(), BsDbgScopeKeys.end());
		Builds = BsDbgScopeBuilds;
		Posts = BsDbgScopePosts;
	}

	// QFMap 当前节点数（构建前后取值 → 新增节点区间）。
	static unsigned int BsDbgQfmEnd(Element& QFM)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		try {
			return GetUIntElement(GetEleOrder(
				GetEleOrder(QFM,  QFM_Parameter),  QFM_End));
		}
		catch (...) { return 0; }
	}

	// 信号量：按名静态计数，初值 0。TryAcquire 时计数 < 阈值
	// 则 +1 并返回真；否则返回假。Release 时计数 -1（下限 0）。
	// 用于 ServiceInspireLoop 自抛节流：抛出 +1，子任务组首节点 -1。
	// 在飞抑制扩展：同一任务键只允许一条活跃链——启发筛选节点
	// 命中后 Busy 检测跳过；自举构建认领前原子 Acquire（抛链置忙）；
	// 解法链尾 BootstrapSemRelease 复位（执行毕置闲，允许下一条）。
	// 键 = 挂起节点 MapInformation 任务键名（尾部 \0 归一化）。
	// Tick 看门狗：超过 BsSemWatchdogMs 未释放视为陈旧自动清零
	// （链夭折不锁死，回执长等待 60s 内有充分余量）。
	struct BsSemEnt { int Count; unsigned long long Tick; };
	static std::map<std::string, BsSemEnt> BsSemTable;
	static std::recursive_mutex BsSemMutex;
	// Stale-sem timeout. 180s is right for production (long form waits), but a
	// debug case finishes in tens of seconds, so a leaked Count never ages
	// out within a run and the key stays busy forever. QA_SEM_WATCHDOG_MS
	// lets the sandbox shorten it without affecting production defaults.
	static unsigned long long BsSemWatchdog()
	{
		static unsigned long long Ms = 0;
		if (Ms == 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_SEM_WATCHDOG_MS");
			unsigned long long V = (E != nullptr) ? _strtoui64(E, nullptr, 10) : 0;
			if (E) free(E);
			Ms = (V > 0) ? V : 180000ull;
		}
		return Ms;
	}
	static bool gInspireSemGate = false;

	void BootstrapInspireSemGateSet(bool On) { gInspireSemGate = On; }
	bool BootstrapInspireSemGateOn() { return gInspireSemGate; }

	// [SEM] diag mirror: stderr + svc_engine_crash.log append - web-spawned
	// daemon drops stderr (stdio:'ignore'); file mirror keeps it visible.
	static void BsSemLog(const char* Fmt, ...)
	{
		va_list A;
		va_start(A, Fmt); vfprintf(stderr, Fmt, A); va_end(A);
		fflush(stderr);
		FILE* F = nullptr;
		if (fopen_s(&F, "svc_engine_crash.log", "a") == 0 && F != nullptr) {
			va_start(A, Fmt); vfprintf(F, Fmt, A); va_end(A);
			fclose(F);
		}
	}

	void BootstrapSemWatchClear();   // 定义在后面（链尾释放跟踪表）
	void BootstrapInspireSemResetAll()
	{
		{
			std::lock_guard<std::recursive_mutex> Lock(BsSemMutex);
			BsSemTable.clear();
		}
		// 重臂即新的一代：上一代残留的"待释放链"记录一并作废，
		// 否则旧键会在新图里被扫到"节点都不存在"而立刻释放（无害但误导日志）。
		BootstrapSemWatchClear();
	}

	// 看门狗聚合救援：节点线程可达的静态互斥量——持锁线程死亡
	// （节点 AV/FATAL）或 SEH 跳过展开致 _Count 中毒时，SRW 永占使
	// teardown/捕获/构建/海报全链永久阻塞（分发器冻结实证：
	// 请求文件滞留 requests/ 未被认领）。期七同款
	// RecursiveMutexRescue* 按 MSVC recursive_mutex 布局直接认领复位。
	void BootstrapWatchdogRescue()
	{
		bool R = RecursiveMutexRescuePoisoned(BsSemMutex);
		R |= RecursiveMutexRescueOrphan(BsSemMutex);
		if (R) BsSemLog("[WDR] bssem\n");
		R = RecursiveMutexRescuePoisoned(BsDbgScopeMutex);
		R |= RecursiveMutexRescueOrphan(BsDbgScopeMutex);
		if (R) BsSemLog("[WDR] bsdscope\n");
		R = RecursiveMutexRescuePoisoned(HealBuiltMutex());
		R |= RecursiveMutexRescueOrphan(HealBuiltMutex());
		if (R) BsSemLog("[WDR] healbuilt\n");
		R = RecursiveMutexRescuePoisoned(PosterSLMMutex);
		R |= RecursiveMutexRescueOrphan(PosterSLMMutex);
		if (R) BsSemLog("[WDR] posterslm\n");
		R = RecursiveMutexRescuePoisoned(PostSLMPrepareMutex);
		R |= RecursiveMutexRescueOrphan(PostSLMPrepareMutex);
		if (R) BsSemLog("[WDR] postprepare\n");
	}

	// 键归一化：剥离尾部 \0——脚本键名流与挂起节点 MapInformation
	// 的 NUL 填充差异不致错键。
	static std::string BsSemKeyOf(const char* P, unsigned int N)
	{
		if (P == nullptr) return std::string();
		while (N > 0 && P[N - 1] == 0) N--;
		return std::string(P, N);
	}

	// 看门狗复位（持锁调用）：busy 超龄即清零，返回是否发生复位。
	static bool BsSemStaleReset(BsSemEnt& E)
	{
		if (E.Count > 0 &&
			(unsigned long long)(GetTickCount64() - E.Tick) > BsSemWatchdog()) {
			E.Count = 0;
			return true;
		}
		return false;
	}

	bool BootstrapInspireSemBusyEl(Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr) return false;
		std::lock_guard<std::recursive_mutex> Lock(BsSemMutex);
		std::string Key = BsSemKeyOf(KeyEl.KeySpace, KeyEl.Size);
		auto It = BsSemTable.find(Key);
		if (It == BsSemTable.end()) return false;
		if (BsSemStaleReset(It->second)) {
			BsSemLog( "[SEM] stale-reset key=%s\n", Key.c_str());
			fflush(stderr);
			return false;
		}
		return It->second.Count > 0;
	}

	// 原子试取：busy 返回假（挂起节点保留待后轮），否则置忙。
	bool BootstrapInspireSemAcquireEl(Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr) return false;
		std::lock_guard<std::recursive_mutex> Lock(BsSemMutex);
		std::string Key = BsSemKeyOf(KeyEl.KeySpace, KeyEl.Size);
		BsSemEnt& E = BsSemTable[Key];
		if (BsSemStaleReset(E))
			BsSemLog( "[SEM] stale-reset key=%s\n", Key.c_str());
		if (E.Count > 0) return false;
		E.Count = 1;
		E.Tick = GetTickCount64();
		BsSemLog( "[SEM] acquire key=%s\n", Key.c_str());
		fflush(stderr);
		return true;
	}

	// ── 链尾释放：由自举统一负责（脚本不再写 BootstrapSemRelease）──────────
	// 构建成功时登记"这条链包含哪些节点地址"，引擎每轮泵尾扫描：全部落定即
	// 释放该键的信号量。原来这段收尾写在各方案图2 末尾（103 个文件重复一遍
	// 同样的四行），既把生命周期耦合进脚本，又要求每个方案声明 SemK/SemRel
	// 两个参数；迭代出的方案很容易漏写，漏了就一直 busy 到看门狗（180s）。
	struct BsRelEnt { std::vector<unsigned int> Nodes; unsigned long long Tick; };
	static std::map<std::string, BsRelEnt> BsRelTable;
	static std::recursive_mutex BsRelMutex;

	void BootstrapSemWatchClear()
	{
		std::lock_guard<std::recursive_mutex> L(BsRelMutex);
		BsRelTable.clear();
	}

	// AddNodes：本次构建部署的节点地址序（Solution_AddNode）。空则忽略。
	void BootstrapSemWatchChain(const std::string& Key,
		const std::vector<unsigned int>& Nodes)
	{
		if (Key.empty() || Nodes.empty()) return;
		std::lock_guard<std::recursive_mutex> L(BsRelMutex);
		BsRelEnt& E = BsRelTable[Key];
		E.Nodes = Nodes;
		E.Tick = GetTickCount64();
		fprintf(stderr, "[REL] watch key=%s nodes=%u tbl=%u%c",
			Key.c_str(), (unsigned int)E.Nodes.size(),
			(unsigned int)BsRelTable.size(), 10);
		fflush(stderr);
	}

	void BootstrapSemWatchChain(const std::string& Key, Element& AddNodes)
	{
		if (Key.empty()) return;
		std::lock_guard<std::recursive_mutex> L(BsRelMutex);
		BsRelEnt& E = BsRelTable[Key];
		E.Nodes.clear();
		E.Tick = GetTickCount64();
		unsigned int N = ElementOrderSetTest(AddNodes, ElementOrderSet)
			? GetEleOrderSize(AddNodes) : 0;
		for (unsigned int I = 0; I < N; I++) {
			Element& A = GetEleOrder(AddNodes,  I);
			if (A.KeySpace != nullptr && A.Size >= sizeof(unsigned int))
				E.Nodes.push_back(GetUIntElement(A));
		}
		if (E.Nodes.empty()) BsRelTable.erase(Key);
		fprintf(stderr, "[REL] watch key=%s nodes=%u tbl=%u%c",
			Key.c_str(), (unsigned int)E.Nodes.size(),
			(unsigned int)BsRelTable.size(), 10);
		fflush(stderr);
	}

	// 泵尾扫描：一次遍历判定所有在册链是否已全部落定，落定即 Release。
	// 终态口径：Zero(0)/Processed(1)/Success(6)，或节点已被移除（读不到）。
	// 原生算子判定（链尾释放用）：KRS_Solution 下**没有**同名 .lan 的是宿主
	// 原生算子；有的就是方案占位（占位不会进终态，判定里要忽略）。
	static bool BsSemIsNativeOp(const std::string& Name)
	{
		static std::map<std::string, int> Cache;
		auto It = Cache.find(Name);
		if (It != Cache.end()) return It->second != 0;
		std::string P = std::string("..") + "\..\KRS\Data\KRS_Solution\\"
			+ Name + ".lan";
		FILE* F = nullptr;
		bool IsSol = (fopen_s(&F, P.c_str(), "rb") == 0 && F != nullptr);
		if (F != nullptr) fclose(F);
		Cache[Name] = IsSol ? 0 : 1;
		return !IsSol;
	}

	__declspec(noinline) static void BsSemSweepCore(Element& Engine)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		std::vector<std::string> Done;
		// ★ ABBA 死锁修复（锁序统一为 QFM → BsRelMutex）：
		// 原实现在 **持 BsRelMutex** 的情况下遍历 BsRelTable 并逐个
		// ReadQuestionFlowMapFunction 读图；而派单线程的路径正好相反——
		//   AllotPD 持 QFM → BootstrapBuildKeyedSolution → BootstrapSemWatchChain 取 BsRelMutex
		// 两条路径获取顺序相反，一旦并发就互相等死：
		//   [STALL-RAW] qfm=<allotTid>/1 allot=201(allot-enter) stg=17/4/1
		//   （派单线程持 QFM、卡在 SemWatchChain；泵线程持 BsRelMutex、卡在读图）
		// 修法：**先把每个在册键的节点状态快照到局部表**（只做一次遍历，
		// 期间持 QFM 保证读图安全），彻底释放 QFM 后再拿 BsRelMutex 处理
		// BsRelTable。这样任何时刻都只有"先 QFM 后 Rel"一种顺序。
		// 顺带修掉原实现"不持 QFM 读图"的未定义行为。
		std::vector<std::pair<std::string, bool>> Snap;   // 键 → 是否全部落定
		{
			std::lock_guard<std::recursive_mutex> Q(QuestionFlowMapMutex);
			std::vector<std::string> Keys;
			{
				std::lock_guard<std::recursive_mutex> L(BsRelMutex);
				if (BsRelTable.empty()) return;
				for (auto& Kv : BsRelTable) Keys.push_back(Kv.first);
			}
			Element& QFM = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return;
			Element Pair, Node, AU;
			NewOrderedPairFunction(EmptyElement, Pair);
			NewUIntElementFunction(EmptyElement, AU);
			unsigned int QEnd = 0, QPg = 0;
			try {
				Element& Param = GetEleOrder(QFM,  QFM_Parameter);
				QEnd = GetUIntElement(GetEleOrder(Param,  QFM_End));
				QPg = GetUIntElement(GetEleOrder(Param,  QFM_PageSize));
			}
			catch (...) { return; }
			for (auto& Key : Keys) {
				std::vector<unsigned int> Nodes;
				{
					std::lock_guard<std::recursive_mutex> L(BsRelMutex);
					auto It = BsRelTable.find(Key);
					if (It == BsRelTable.end()) continue;   // 期间已被释放
					Nodes = It->second.Nodes;
				}
				bool AllDone = true;
				for (unsigned int A : Nodes) {
					// 越界地址不读：链节点被回收/页收缩后，读已释放地址会撞硬件看门狗段。
					if (A >= QEnd || QPg == 0) continue;
					GetUIntElement(AU) = A;
					GetEleOrder(Pair,  0) |= AU;
					GetEleOrder(Pair,  1) |= QFM;
					ZeroElementFunction(EmptyElement, Node);
					try { ReadQuestionFlowMapFunction(Pair, Node); }
					catch (...) { ZeroElementFunction(EmptyElement, Node); }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  1));
					if (NullElementSetTest(Node, NullElementSet)) {
						ZeroElementFunction(EmptyElement, Node);
						continue;   // 节点已移除：该节点不再拖住链
					}
					unsigned int St = 0xFFFF;
					try {
						Element& SE = GetEleOrder(Node,  MapActiveState);
						if (SE.KeySpace != nullptr && SE.Size >= sizeof(unsigned int))
							St = GetUIntElement(SE) & 0x7;
					}
					catch (...) { St = 0xFFFF; }
					// 占位节点（MI 不是宿主原生算子）永远停在 Untractable/Pending，
					// 不会进入终态；把它算进"未完成"会让该键的信号量永不释放。
					// 注意：必须在 ZeroElementFunction(Node) 之前读取 MapInformation，
					// 否则 Node.KeySpace 已置空，GetEleOrder(Node, MapInformation) 必在 0x28 处 AV。
					bool SkipNonNative = false;
					if (Node.KeySpace != nullptr &&
						ElementOrderSetTest(Node, ElementOrderSet) &&
						GetEleOrderSize(Node) > QuestionNode_Struct::MapInformation) {
						Element& MI3 = GetEleOrder(Node,
							QuestionNode_Struct::MapInformation);
						if (MI3.KeySpace != nullptr && MI3.Size > 0) {
							std::string Mn(MI3.KeySpace, MI3.Size);
							while (!Mn.empty() && Mn.back() == 0) Mn.pop_back();
							if (Mn == "BootstrapSemRelease" || Mn.empty() || !BsSemIsNativeOp(Mn)) {
								SkipNonNative = true;
							}
						}
					}
					ZeroElementFunction(EmptyElement, Node);
					if (SkipNonNative) continue;
					// 终态：Zero/Processed/Success。
					// 惰性态（Untractable/TraUntractable）：本链里"上游没产出、
					// 永远轮不到执行"的下游节点就是这种状态——把它算成"未完成"
					// 会让该键永不释放（实测 CaseView 键一直被 acquire，后续
					// 投递全被 `bk-skip busy` 挡掉，链看起来“走到某处就不动了”）。
					// 只有活跃态（Tractable/Pending/Wait）才算"还在飞"。
					if (St == QuestionNode_StateCode::QN_Zero ||
						St == QuestionNode_StateCode::QN_Processed ||
						St == QuestionNode_StateCode::QN_Success ||
						St == QuestionNode_StateCode::QN_Untractable ||
						St == QuestionNode_StateCode::QN_TraUntractable) continue;
					AllDone = false;
					break;
				}
				Snap.push_back(std::make_pair(Key, AllDone));
			}
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, AU);
		}
		// 到这里 QFM 已彻底释放，才碰 BsRelTable（锁序恒为 QFM → Rel）。
		{
			std::lock_guard<std::recursive_mutex> L(BsRelMutex);
			for (auto& SK : Snap) {
				if (!SK.second) continue;
				if (BsRelTable.erase(SK.first) != 0) Done.push_back(SK.first);
			}
		}
		for (auto& K : Done) {
			Element KeyEl;
			unsigned int N = (unsigned int)K.size() + 1;
			char* Buf = new char[N];
			memcpy(Buf, K.data(), K.size());
			Buf[K.size()] = 0;
			KeyEl.Size = N;
			KeyEl.KeySpace = Buf;
			BootstrapInspireSemReleaseEl(KeyEl);
			ReleaseElementFunction(EmptyElement, KeyEl);
			BsSemLog("[SEM] chain-done release key=%s\n", K.c_str());
			fflush(stderr);
		}
	}

	// SEH 壳：链节点地址在替换/回收后可能已失效，读取会撞硬件 AV
	//（catch(...) 捕不到，会直接把 sandbox.step 判成失败）。归一化为
	// "本轮跳过"，下一轮再看。
	// ★ 必须按"进入时深度"补解锁：BsSemSweepCore 内部有 QFM 的
	// std::lock_guard，而 SEH 不展开 C++ 栈——__except 一旦命中，那个
	// lock_guard 的析构就被跳过，QFM 层数永久 +1。泵每轮都调本函数，
	// 于是逐轮泄漏：qfm=<pump>/8 → 派单线程在 AllotPD 入口永久排队
	// （[STALL-RAW] allot=201 allotBusy=1，现场 [QPH] from=17 to=20 0->1）。
	// 与 SandboxPhaseSafe / PDZPhaseSafe 同构：只解到 EntryDepth，
	// 全解会把调用者自己的层一起解掉，其 lock_guard 随后 unlock
	// 又让 _Count 变负、SRW 永占。
	void BootstrapSemSweepReleases(Element& Engine)
	{
		unsigned int EntryDepth = QuestionFlowMapHoldDepth();
		__try { BsSemSweepCore(Engine); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			unsigned int Now = QuestionFlowMapHoldDepth();
			while (Now > EntryDepth) {
				QuestionFlowMapMutex.unlock();
				Now--;
			}
		}
	}

	// 信号量键项播种：SemK 为 Common 参数，PD 构造时按【键值】（=任务键字节）
	// 在 0xFF00 语境取项；项不存在则构造抛异常 -> 重试耗尽 -> 僵尸 Wait，
	// 释放节点永不执行。此处幂等确保该项存在（键=值=任务键字节，常量语义）。
	bool BootstrapInspireSemSeedKeyItem(Element& Eng, Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr) return false;
		using namespace KRSPollingDrivenZero_Struct;
		Element& EES = GetEleOrder(Eng,  KRSPDZ_EES);
		if (NullElementSetTest(EES, NullElementSet)) return false;
		// â EES æ¬ä½å¿é¡»æ¯ç»æå®æ´çåºãå®çé¡µæ§½å½¢ç¶ä¸å¯¹æ¶ï¼
		// EnvironmentSearcher ä¼æ Element* è§£å¼ç©ºåºåï¼å¨ 0x28
		// ï¼= SL_MapParameter ç¬¬ 5 æ§½çåç§»ï¼ä¸è¸© AVï¼åè¢«
		// BsBuildInspireGuarded åæ ââ å¤è§åªæ¯ "[BKC] built=0"ï¼æ´æ¡é¾
		// æ²¡æå¥å£ä¹ä¸æ¥éã
		if (!ElementOrderSetTest(EES, ElementOrderSet) ||
			GetEleOrderSize(EES) < 2) return false;
		Element CU, CtxSI;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxSI);
		ReleaseElementFunction(EmptyElement, CU);
		Element KeyC;
		DeepCopyElement(KeyEl, KeyC);
		// 已存在（Read 探测）则直接返回。
		bool Have = false;
		try {
			Element PD0, PU0, PV;
			NewUIntElementFunction(EmptyElement, PU0);
			GetUIntElement(PU0) = 3;
			UIntNewElementOrderFunction(PU0, PD0);
			ReleaseElementFunction(EmptyElement, PU0);
			GetEleOrder(PD0,  0) |= CtxSI;
			GetEleOrder(PD0,  1) |= KeyC;
			GetEleOrder(PD0,  2) |= EES;
			try { Have = ReadElementEnvironmentSearcherFunction(PD0, PV) && PV.KeySpace != nullptr; }
			catch (...) { Have = false; }
			ZeroElementFunction(EmptyElement, PV);
			ZeroElementFunction(EmptyElement, GetEleOrder(PD0,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PD0,  1));
			ZeroElementFunction(EmptyElement, GetEleOrder(PD0,  2));
			ReleaseElementFunction(EmptyElement, PD0);
		}
		catch (...) { Have = false; }
		if (!Have) {
			try {
				Element Pair3;
				NewOrderedPairFunction(EmptyElement, Pair3);
				DeepCopyElement(KeyEl, KeyC);
				GetEleOrder(Pair3,  0) |= CtxSI;
				GetEleOrder(Pair3,  1) |= KeyC;
				bool Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				if (!Logged) {
					using namespace EES_Base_Struct;
					Element UIntEl, SubPrm, SubEle, LoginOrd;
					NewUIntElementFunction(EmptyElement, UIntEl);
					NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubPrm);
					NewSuperIndexSubEESFunction(SubPrm, SubEle);
					GetUIntElement(UIntEl) = 3;
					UIntNewElementOrderFunction(UIntEl, LoginOrd);
					GetEleOrder(LoginOrd,  SubEESSuperIndex) |= CtxSI;
					GetEleOrder(LoginOrd,  SubEESEle) &= SubEle;
					LoginSuperIndexSubEESMapSetFunction(EmptyElement,
						GetEleOrder(LoginOrd,  SubEESMap));
					LoginSubEESEESFunction(LoginOrd, EES);
					ZeroElementFunction(EmptyElement,
						GetEleOrder(LoginOrd,  SubEESSuperIndex));
					ReleaseElementFunction(EmptyElement, LoginOrd);
					ReleaseElementFunction(EmptyElement, UIntEl);
					Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				}
				if (Logged) {
					Element PutDom, PU2, ValC;
					NewUIntElementFunction(EmptyElement, PU2);
					GetUIntElement(PU2) = 3;
					UIntNewElementOrderFunction(PU2, PutDom);
					ReleaseElementFunction(EmptyElement, PU2);
					DeepCopyElement(KeyEl, KeyC);
					GetEleOrder(PutDom,  0) |= CtxSI;
					GetEleOrder(PutDom,  1) |= KeyC;
					DeepCopyElement(KeyEl, ValC);
					GetEleOrder(PutDom,  2) &= ValC;
					PutElementEnvironmentSearcherFunction(PutDom, EES);
					Have = true;
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom,  0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom,  1));
					ReleaseElementFunction(EmptyElement, PutDom);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3,  1));
				ReleaseElementFunction(EmptyElement, Pair3);
			}
			catch (...) { Have = false; }
		}
		ReleaseElementFunction(EmptyElement, CtxSI);
		if (!Have) {
			BsSemLog("[SEM] seed-miss key=%u" "\n", KeyC.Size);
		}
		ZeroElementFunction(EmptyElement, KeyC);
		return Have;
	}

	void BootstrapInspireSemReleaseEl(Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr) return;
		std::lock_guard<std::recursive_mutex> Lock(BsSemMutex);
		std::string Key = BsSemKeyOf(KeyEl.KeySpace, KeyEl.Size);
		auto It = BsSemTable.find(Key);
		if (It == BsSemTable.end() || It->second.Count <= 0) return;
		It->second.Count--;
		It->second.Tick = GetTickCount64();
		BsSemLog( "[SEM] release key=%s\n", Key.c_str());
		fflush(stderr);
	}

	bool BootstrapSemTryAcquireFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> Lock(BsSemMutex);
		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;
		if (GetEleOrderSize(Domain) < 3 ||
			GetEleOrder(Domain,  1).KeySpace == nullptr ||
			GetEleOrder(Domain,  2).KeySpace == nullptr) return true;
		Element& Nm = GetEleOrder(Domain,  1);
		std::string Key = BsSemKeyOf(Nm.KeySpace, Nm.Size);
		unsigned int Th = GetUIntElement(GetEleOrder(Domain,  2));
		BsSemEnt& E = BsSemTable[Key];
		if (BsSemStaleReset(E))
			BsSemLog( "[SEM] stale-reset key=%s\n", Key.c_str());
		if (E.Count < (int)Th) {
			E.Count++;
			E.Tick = GetTickCount64();
			GetBoolElement(Range) = true;
		}
		return true;
	}

	Map BootstrapSemTryAcquire(&ElementOrderSet, &BoolSet, BootstrapSemTryAcquireFunction);

	bool BootstrapSemReleaseFunction(Element& Domain, Element& Range)
	{
		{
			unsigned int DSz = GetEleOrderSize(Domain);
			void* K1 = DSz >= 2 ? (void*)GetEleOrder(Domain,  1).KeySpace : (void*)0;
			unsigned int S1 = DSz >= 2 ? GetEleOrder(Domain,  1).Size : 0u;
			BsSemLog( "[SEM] release-node dom=%u k1=%p sz=%u\n", DSz, K1, S1);
		}
		fflush(stderr);
		if (GetEleOrderSize(Domain) >= 2 &&
			GetEleOrder(Domain,  1).KeySpace != nullptr) {
			BootstrapInspireSemReleaseEl(GetEleOrder(Domain,  1));
		}
		return true;
	}

	Map BootstrapSemRelease(&ElementOrderSet, &NullElementSet, BootstrapSemReleaseFunction);
	Map BootstrapClearBool(&NullElementSet, &NullElementSet, BootstrapClearBoolFunction);

	// 按类型释放参数元素：收尾解法以此释放语境内积累的工作元素。
	// 已知复合类型走对应 Release*（SLM/SF/Solution/SMRP）；一般元素序
	// 递归释放子元素后释放自身；平铺元素直接 ReleaseElement。
	// 注意：视图（|=）元素不可传入——只释放拥有权元素。
	// Domain 为待释放元素本体；Range 未用。
	bool BootstrapReleaseByTypeFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Domain, NullElementSet)) {
			return true;
		}

		if (SolutionLanguageExplainManagerSetTest(Domain, SolutionLanguageExplainManager)) {
			ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, Domain);
		}
		else if (SolutionFactoryTest(Domain, SolutionFactory)) {
			ReleaseSolutionFactoryFunction(EmptyElement, Domain);
		}
		else if (SolutionSetTest(Domain, SolutionSet)) {
			ReleaseSolutionFunction(EmptyElement, Domain);
		}
		else if (SolutionMatchResultPackageTest(Domain, SolutionMatchResultPackage)) {
			ReleaseSolutionMatchResultPackageFunction(EmptyElement, Domain);
		}
		else if (ElementOrderSetTest(Domain, ElementOrderSet) ||
			OrderedPairTest(Domain, OrderedPairSet)) {
			unsigned int OrderSize = GetEleOrderSize(Domain);
			for (unsigned int midI = 0; midI < OrderSize; midI++) {
				BootstrapReleaseByTypeFunction(GetEleOrder(Domain,  midI), Range);
			}
			ReleaseElementFunction(EmptyElement, Domain);
		}
		else {
			ReleaseElementFunction(EmptyElement, Domain);
		}

		return true;
	}

	Map BootstrapReleaseByType(&NullElementSet, &NullElementSet, BootstrapReleaseByTypeFunction);

	// 结算分派条目：所选 BCR 项不可替换（Buildable 为假）时，把对应
	// 挂起节点从 Pending 链摘除、置 QN_Untractable 并挂到 Untractable
	// 链尾——使不可处理的启发性节点不再阻塞图排空与收尾推进。
	// Domain = {引擎, Buildable(Bool), NodeAddr(UInt)}；Range 未用。
	bool BootstrapSettleCatchItemFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> ChainLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;

		// Range = Bool：本次是否完成认领（节点由 Pending 迁出）。
		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;

		// Buildable 叶缺失/为空 → 视为可跳过，不结算。
		// Buildable 无论真假均结算：其构建已由 PostIf 抛出的节点承接，
		// 父问题继续滞留挂起链只会被重复捕获、重复分派。
		if (NullElementSetTest(GetEleOrder(Domain,  1), NullElementSet)) {
			return true;
		}
		Element& NodeAddrEle = GetEleOrder(Domain,  2);
		if (NullElementSetTest(NodeAddrEle, NullElementSet)) {
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element& Engine = GetEleOrder(Domain,  0);
		Element& QFMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
		Element& FEAddress = GetEleOrder(QFMap,  QFM_FEAddress);

		unsigned int NodeAddress = GetUIntElement(NodeAddrEle);
		if (NodeAddress == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// Get 移交节点所有权，改链后写回。
		Element Node;
		GetEleOrder(ParaOrder,  0) |= NodeAddrEle;
		GetEleOrder(ParaOrder,  1) |= QFMap;
		try {
			GetQuestionFlowMapFunction(ParaOrder, Node);
		}
		catch (Element&) {
			// 节点已被并发移除——放弃结算。
			ZeroElementFunction(EmptyElement, Node);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}
		if (NullElementSetTest(Node, NullElementSet)) {
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// 已不在可捕获链（已被认领/替换）→ 写回原样，放弃。
		// 可认领的两类：挂起链上的投递占位（0x103）与不可执行链上的
		// 图内可替换占位（0x104）。只认 Pending 时，第二层起的占位
		// 全部认领失败（[BK] item=0 claimed=0 逐轮重复、链停在那一层）。
		{
			unsigned int StNow = GetUIntElement(GetEleOrder(Node,  MapActiveState));
			// Tractable|Inspire（0x102）同样可认领：占位被 BackPush 晋升后
			// 落在可执行链上，捕获扫描（期三链全扫）已经能看见它，认领
			// 若仍只认 0x103/0x104 就会 `[BKC5] item=0 a=8 claimed=0`
			// 每轮重复——匹配明明成功，构建一次都不发生。
			bool Claimable = ((StNow & 0x7) == QN_Pending) ||
				((StNow & 0x107) == 0x104) ||
				((StNow & 0x107) == 0x102) ||
				((StNow & 0x107) == 0x105);
			if (!Claimable) {
				GetEleOrder(ParaOrder,  0) |= NodeAddrEle;
				GetEleOrder(ParaOrder,  1) &= Node;
				PutQuestionFlowMapFunction(ParaOrder, QFMap);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return true;
			}
		}

		// heuristic parent invariant: settle does NOT modify the node at
		// all -- no unlink, no migration, no state change. The node stays
		// Pending on the pending chain until SolutionReplace removes it
		// via the solution RemoveNode field (consumption completes there).
		GetEleOrder(ParaOrder,  0) |= NodeAddrEle;
		GetEleOrder(ParaOrder,  1) &= Node;
		PutQuestionFlowMapFunction(ParaOrder, QFMap);

		GetBoolElement(Range) = true;

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder,  1));
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapSettleCatchItem(&ElementOrderSet, &NullElementSet, BootstrapSettleCatchItemFunction);

	// 初始化用：不经捕获匹配，直接以解法档案超索引物化解释管理器并装配登录
	// （RemoveNode 留空——纯部署，供初始化脚本生成主循环首体）。
	// Domain = {SolutionSI, KRSPDZ, AddressCreater}；Range 为预建 UInt。
	bool BootstrapConstructInspireSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapConstructInspireSolution_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		Element& SolutionSI = GetEleOrder(Domain,  BCIS_SolutionSI);
		Element& Engine = GetEleOrder(Domain,  BCIS_KRSPDZ);
		Element& EES = GetEleOrder(Engine,  KRSPDZ_EES);
		Element& QuestionFlowMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
		Element& SolutionManager = GetEleOrder(Engine,  KRSPDZ_SolutionManager);
		Element& AddressCreater = GetEleOrder(Domain,  BCIS_AddressCreater);

		Element EmptyNodeAddress;
		Element EmptyPackage;

		fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr);
		bool Built = false;
		try {
			Built = BootstrapBuildInspireSolution(EmptyNodeAddress, SolutionSI,
				EmptyPackage, Engine, QuestionFlowMap, SolutionManager,
				AddressCreater, EES, false);
		}
		catch (Element&) {
			Built = false;
		}

		if (Built) {
			GetUIntElement(Range) = 1;
		}

		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapConstructInspireSolution(&ElementOrderSet, &UIntSet, BootstrapConstructInspireSolutionFunction);

	// 驱动专用引擎递归主循环直到 PDZ_End（特殊问答流图排空后自然终止）。
	// Domain = {KRSPDZ}。
	bool BootstrapDriveInspireEngineFunction(Element& Domain, Element& Range)
	{
		try {
			KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, GetEleOrder(Domain,  0));
		}
		catch (...) {
			throw;
		}
		return true;
	}

	Map BootstrapDriveInspireEngine(&OrderedPairSet, &NullElementSet, BootstrapDriveInspireEngineFunction);

	// 初始化用变体：匹配包直接是内存中的解释管理器（脚本编译产物），
	// 不走档案物化——供初始化脚本部署主循环首体。
	// Domain = {解释管理器, KRSPDZ, AddressCreater}；Range 预建/空 UInt。
	bool BootstrapConstructInspireSLMSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		Element& Engine = GetEleOrder(Domain,  1);
		Element& EES = GetEleOrder(Engine,  KRSPDZ_EES);
		Element& QuestionFlowMap = GetEleOrder(Engine,  KRSPDZ_QuestionMap);
		Element& SolutionManager = GetEleOrder(Engine,  KRSPDZ_SolutionManager);

		Element EmptyNodeAddress;
		Element EmptySI;

		fprintf(stderr, "[BBS] pre-factory%c", 10); fflush(stderr);
		bool Built = false;
		try {
			Built = BootstrapBuildInspireSolution(EmptyNodeAddress, EmptySI,
				GetEleOrder(Domain,  0), Engine, QuestionFlowMap, SolutionManager,
				GetEleOrder(Domain,  2), EES, false);
		}
		catch (Element&) {
			Built = false;
		}

		if (Built) {
			GetUIntElement(Range) = 1;
		}

		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map BootstrapConstructInspireSLMSolution(&ElementOrderSet, &UIntSet, BootstrapConstructInspireSLMSolutionFunction);

	// ==== 脚本名 → Map 私有检索集（绕过 ESMLib 编译期名称序）====
	// 编排 Map 名称未进 ESM_Lib_NameOrder（扁平表整体移位不可行）。
	// KRSPDZ 私有映射检索器（KRSPDZ_PMapSet + 私有选择 Map）在
	// ConstructMap 链最前端命中——平铺序 {名称流, Map元素}×N。

	// 私有选择 Map：Domain={MapInformation, PMapSet}，Range=命中的 Map 元素视图。
	bool BootstrapScriptMapSelectFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element& PMapSet = GetEleOrder(Domain,  1);
		{
			Element& Mi = GetEleOrder(Domain,  0);
			Element& N0 = GetEleOrder(PMapSet,  0);
		}
		for (unsigned int midI = 0; midI + 1 < GetEleOrderSize(PMapSet); midI += 2) {
			GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(PMapSet,  midI);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Range |= GetEleOrder(PMapSet,  midI + 1);
				break;
			}
		}

		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map BootstrapScriptMapSelect(&OrderedPairSet, &NullElementSet, BootstrapScriptMapSelectFunction);

	// 编排名 → Map 指针登记表（进程级单例，引擎生命周期内常驻）。
	static struct {
		const char* Name;
		Map* MapPointer;
	} BootstrapScriptMapTable[] = {
		{ "BootstrapLoadInspireDictionaries", &BootstrapLoadInspireDictionaries },
		{ "BootstrapReadInspireDictionaries", &BootstrapReadInspireDictionaries },
		{ "BootstrapAttachInspireDictionaries", &BootstrapAttachInspireDictionaries },
		{ "BootstrapCatchInspire", &BootstrapCatchInspire },
		{ "BootstrapMatchInspire", &BootstrapMatchInspire },
		{ "BootstrapConstructSolution", &BootstrapConstructSolution },
		{ "BootstrapPostInspireQuestion", &BootstrapPostInspireQuestion },
		{ "BootstrapInspireTask", &BootstrapInspireTask },
		{ "BootstrapInspireRearm", &BootstrapInspireRearm },
		{ "BootstrapConstructInspireSolution", &BootstrapConstructInspireSolution },
		{ "BootstrapConstructInspireSLMSolution", &BootstrapConstructInspireSLMSolution },
		{ "BootstrapDriveInspireEngine", &BootstrapDriveInspireEngine },
		{ "BootstrapBuildKeyedSolution", &BootstrapBuildKeyedSolution },
		{ "BootstrapSelectCatchItem", &BootstrapSelectCatchItem },
		{ "BootstrapPrepareConstructItem", &BootstrapPrepareConstructItem },
		{ "BootstrapSFLoadParameters", &BootstrapSFLoadParameters },
		{ "BootstrapFillInspireContext", &BootstrapFillInspireContext },
		{ "BootstrapAdoptSolutionKeys", &BootstrapAdoptSolutionKeys },
		{ "BootstrapPostIf", &BootstrapPostIf },
		{ "SetBootstrapEmptyParentAllowLoad", &SetBootstrapEmptyParentAllowLoad },
		{ "GetBEPDDictionariesMap", &GetBEPDDictionariesMap },
		{ "GetSMIMDDictionariesMap", &GetSMIMDDictionariesMap },
	{ "BootstrapAttachInspireSolutions", &BootstrapAttachInspireSolutions },
	{ "FilterApplyAllowLoad", &FilterApplyAllowLoad },
	{ "BootstrapBranchCandidateSelect", &BootstrapBranchCandidateSelect },
		{ "BootstrapInspireWindDown", &BootstrapInspireWindDown },
		{ "BootstrapWaitInspireDrain", &BootstrapWaitInspireDrain },
		{ "BootstrapSetEngineExit", &BootstrapSetEngineExit },
		{ "BootstrapSetBool", &BootstrapSetBool },
		{ "BootstrapClearBool", &BootstrapClearBool },
		{ "BootstrapReleaseByType", &BootstrapReleaseByType },
		{ "BootstrapSettleCatchItem", &BootstrapSettleCatchItem },
	};

	Element BootstrapScriptPMapSet;

	// 在指定引擎上安装私有映射检索集（幂等——槽非空跳过）。
	bool BootstrapInstallScriptMapSetFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		// 惰性构建平铺 {名称流, Map元素} 序。
		if (NullElementSetTest(BootstrapScriptPMapSet, NullElementSet)) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			unsigned int Count = sizeof(BootstrapScriptMapTable) / sizeof(BootstrapScriptMapTable[0]);
			GetUIntElement(UIntElement) = Count * 2;
			UIntNewElementOrderFunction(UIntElement, BootstrapScriptPMapSet);

			for (unsigned int midI = 0; midI < Count; midI++) {
				Element StringEle;
				NewStringFunction(EmptyElement, StringEle);
				GetStringElement(StringEle) = BootstrapScriptMapTable[midI].Name;
				StringToStreamFunction(StringEle, GetEleOrder(BootstrapScriptPMapSet,  midI * 2));
				ReleaseStringFunction(EmptyElement, StringEle);

				GetEleOrder(BootstrapScriptPMapSet,  midI * 2 + 1).KeySpace = (char*)BootstrapScriptMapTable[midI].MapPointer;
				GetEleOrder(BootstrapScriptPMapSet,  midI * 2 + 1).Size = sizeof(Map);
			}

			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// PMapSetMap：槽 KRSPDZ_PMapSet_Select(0) = 私有选择 Map 元素。
		Element PMapSetMap;
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 1;
			UIntNewElementOrderFunction(UIntElement, PMapSetMap);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}
		GetEleOrder(PMapSetMap,  KRSPDZ_PMapSet_Select).KeySpace = (char*)&BootstrapScriptMapSelect;
		GetEleOrder(PMapSetMap,  KRSPDZ_PMapSet_Select).Size = sizeof(Map);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetEleOrder(ParaPair,  0) |= BootstrapScriptPMapSet;
		GetEleOrder(ParaPair,  1) &= PMapSetMap;
		SetKRSPollingDrivenZeroPrivateMapSearcherFunction(ParaPair, Range);

		ReleaseElementFunction(EmptyElement, ParaPair);

		return true;
	}

	Map BootstrapInstallScriptMapSet(&NullElementSet, &KRSPollingDrivenZero, BootstrapInstallScriptMapSetFunction);

	// ==== 知识库多分支候选与问题专属筛选解决方案注册/门控实现 ====
	namespace {
		struct BsBranchProblemRecord {
			std::string ProblemKey;
			std::string FilterKey;
			unsigned int PageSI = 0;
			unsigned int FilterApplyEpoch = 0;
			bool LastApplyPicked = false;
			std::vector<BootstrapBranchCandidateSpec> Candidates;
		};

		enum BsBranchGateState : unsigned int {
			BsGate_None = 0,
			BsGate_InFlight = 1,
			BsGate_Ready = 2,
		};

		struct BsBranchNodeGateRec {
			BsBranchGateState State = BsGate_None;
			std::string ProblemKey;
			std::string FilterKey;
			unsigned int PageSI = 0;
			unsigned int FilterPostAddr = UINT_MAX;
			unsigned int StartEpoch = 0;
			unsigned int WaitTicks = 0;
		};

		static std::recursive_mutex gBsBranchMtx;
		static std::map<std::string, BsBranchProblemRecord> gBsBranchProblems;
		static std::map<unsigned int, std::string> gBsPageToProblem;
		static std::map<unsigned int, BsBranchNodeGateRec> gBsNodeGates;
		static unsigned int gBsNextBranchPageSlot = 0;
		static bool gBsBranchScannedDisk = false;
		static Element gBsActiveEESView;

		static std::string BsTrimWs(const std::string& S)
		{
			size_t B = 0, E = S.size();
			while (B < E && (S[B] == ' ' || S[B] == '\t' || S[B] == '\r' || S[B] == '\n' || S[B] == '\0')) B++;
			while (E > B && (S[E - 1] == ' ' || S[E - 1] == '\t' || S[E - 1] == '\r' || S[E - 1] == '\n' || S[E - 1] == '\0')) E--;
			return S.substr(B, E - B);
		}
	}

	static void BsRememberInspireEES(Element& EES)
	{
		if (NullElementSetTest(EES, NullElementSet) || EES.KeySpace == nullptr) return;
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		gBsActiveEESView |= EES;
	}

	static Element* BsFetchInspireEESActive()
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		if (NullElementSetTest(gBsActiveEESView, NullElementSet) ||
			gBsActiveEESView.KeySpace == nullptr) return nullptr;
		return &gBsActiveEESView;
	}

	static bool BsLookupEmbeddedSLMInBSDM(Element& EES, Element& SolutionSI, Element& OutSLM,
		const Element* PageKeySI)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace SolutionMatchInformationManagerDictionaries_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		if (NullElementSetTest(EES, NullElementSet) ||
			NullElementSetTest(SolutionSI, NullElementSet)) return false;

		Element UIntE, CtxSI, ItemSI, ParaOrd, BSDM, Pair, BoolE;
		ElementViewGuard GBSDM(BSDM);
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntE, CtxSI);
		GetUIntElement(UIntE) = BootstrapInspireContext::DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntE, ItemSI);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, ParaOrd);
		ReleaseElementFunction(EmptyElement, UIntE);
		GetEleOrder(ParaOrd, 0) |= CtxSI;
		GetEleOrder(ParaOrd, 1) |= ItemSI;
		GetEleOrder(ParaOrd, 2) |= EES;
		bool Have = false;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrd, BSDM);
			Have = !NullElementSetTest(BSDM, NullElementSet) && BSDM.KeySpace != nullptr;
		}
		catch (...) { Have = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrd, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrd, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrd, 2));
		ReleaseElementFunction(EmptyElement, ParaOrd);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, ItemSI);
		if (!Have) return false;

		NewOrderedPairFunction(EmptyElement, Pair);
		NewBoolElementFunction(EmptyElement, BoolE);
		bool Found = false;
		const bool HavePageFilter = (PageKeySI != nullptr && !NullElementSetTest(const_cast<Element&>(*PageKeySI), NullElementSet));
		try {
			unsigned int PgSize = GetUIntElement(GetEleOrder(GetEleOrder(BSDM, BSDM_Parameter), BSDM_PageSize));
			unsigned int DEnd = GetUIntElement(GetEleOrder(GetEleOrder(BSDM, BSDM_Parameter), BSDM_End));
			for (unsigned int Pass = 0; Pass < (HavePageFilter ? 2u : 1u) && !Found; ++Pass) {
				for (unsigned int D = 0; PgSize != 0 && D < DEnd && !Found; D++) {
					if (HavePageFilter && Pass == 0) {
						Element& PageK = GetEleOrder(GetEleOrder(GetEleOrder(
							BSDM, BSDM_Order), D / PgSize),
							(D % PgSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
						if (NullElementSetTest(PageK, NullElementSet)) continue;
						GetEleOrder(Pair, 0) |= PageK;
						GetEleOrder(Pair, 1) |= const_cast<Element&>(*PageKeySI);
						ElementEqualFunction(Pair, BoolE);
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
						if (!GetBoolElement(BoolE)) continue;
					}
					Element& Dict = GetEleOrder(GetEleOrder(GetEleOrder(
						BSDM, BSDM_Order), D / PgSize),
						(D % PgSize) * BSDM_OrderSize + BSDM_Dictionaries);
					if (NullElementSetTest(Dict, NullElementSet)) continue;
					if (!SolutionMatchInformationManagerDictionariesTest(
						Dict, SolutionMatchInformationManagerDictionaries)) continue;
					unsigned int sPg = GetUIntElement(GetEleOrder(GetEleOrder(Dict, SMIMD_Parameter), SMIMD_PageSize));
					unsigned int sEnd = GetUIntElement(GetEleOrder(GetEleOrder(Dict, SMIMD_Parameter), SMIMD_End));
					for (unsigned int E = 0; sPg != 0 && E < sEnd && !Found; E++) {
						Element& RowSI = GetEleOrder(GetEleOrder(GetEleOrder(
							Dict, SMIMD_Order), E / sPg),
							(E % sPg) * SMIMD_OrderSize + SMIMD_SuperIndex);
						if (NullElementSetTest(RowSI, NullElementSet)) continue;
						GetEleOrder(Pair, 0) |= RowSI;
						GetEleOrder(Pair, 1) |= SolutionSI;
						ElementEqualFunction(Pair, BoolE);
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
						if (!GetBoolElement(BoolE)) continue;
						Element& SMIM = GetEleOrder(GetEleOrder(GetEleOrder(
							Dict, SMIMD_Order), E / sPg),
							(E % sPg) * SMIMD_OrderSize + SMIMD_Manager);
						if (!SolutionMatchInformationManagerTest(SMIM, SolutionMatchInformationManager)) continue;
						Element& Emb = GetEleOrder(SMIM, SMIM_SolutionManager);
						if (SolutionLanguageExplainManagerSetTest(Emb, SolutionLanguageExplainManager)) {
							ReleaseElementFunction(EmptyElement, OutSLM);
							Found = BsSlmDeepCopy(Emb, OutSLM);
						}
					}
				}
			}
		}
		catch (...) { Found = false; }
		ZeroElementFunction(EmptyElement, BSDM);
		ReleaseElementFunction(EmptyElement, BoolE);
		ReleaseElementFunction(EmptyElement, Pair);
		return Found;
	}

	static void BsBranchNoteFilterApplied(unsigned int PageSI, bool HasPicked)
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		auto ItP = gBsPageToProblem.find(PageSI);
		if (ItP == gBsPageToProblem.end()) return;
		auto It = gBsBranchProblems.find(ItP->second);
		if (It == gBsBranchProblems.end()) return;
		It->second.FilterApplyEpoch++;
		It->second.LastApplyPicked = HasPicked;
	}

	unsigned int BootstrapBranchFilterRegisterSpec(const BootstrapBranchCandidateSpec& Spec)
	{
		std::string Prob = BsTrimWs(Spec.ProblemKey);
		std::string Cand = BsTrimWs(Spec.CandidateStem);
		if (Prob.empty() || (Cand.empty() && Spec.ArchiveSI == 0)) return 0;
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		BsBranchProblemRecord& Rec = gBsBranchProblems[Prob];
		if (Rec.ProblemKey.empty()) {
			Rec.ProblemKey = Prob;
			Rec.PageSI = 0x28400u + (gBsNextBranchPageSlot++);
			gBsPageToProblem[Rec.PageSI] = Prob;
		}
		std::string Flt = BsTrimWs(Spec.FilterKey);
		if (!Flt.empty() && Flt != "-") {
			Rec.FilterKey = Flt;
		}
		BootstrapBranchCandidateSpec Clean = Spec;
		Clean.ProblemKey = Prob;
		Clean.FilterKey = (Flt == "-") ? std::string() : Flt;
		Clean.CandidateStem = Cand;
		Clean.ParamName = BsTrimWs(Spec.ParamName);
		Clean.SymbolValue = BsTrimWs(Spec.SymbolValue);
		Clean.NextKey = BsTrimWs(Spec.NextKey);

		bool Updated = false;
		for (size_t I = 0; I < Rec.Candidates.size(); I++) {
			if (Rec.Candidates[I].CandidateStem == Clean.CandidateStem &&
				Rec.Candidates[I].ArchiveSI == Clean.ArchiveSI &&
				Rec.Candidates[I].SymbolValue == Clean.SymbolValue &&
				Rec.Candidates[I].ParamName == Clean.ParamName) {
				Rec.Candidates[I] = Clean;
				Updated = true;
				break;
			}
		}
		if (!Updated) {
			Rec.Candidates.push_back(Clean);
		}
		return Rec.PageSI;
	}

	void BootstrapBranchFilterClearRuntimeOnly()
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		for (auto It = gBsBranchProblems.begin(); It != gBsBranchProblems.end(); ) {
			auto& Vec = It->second.Candidates;
			Vec.erase(std::remove_if(Vec.begin(), Vec.end(),
				[](const BootstrapBranchCandidateSpec& S) { return S.RuntimeOnly; }), Vec.end());
			if (Vec.empty()) {
				gBsPageToProblem.erase(It->second.PageSI);
				It = gBsBranchProblems.erase(It);
			}
			else {
				++It;
			}
		}
		gBsNodeGates.clear();
	}

	unsigned int BootstrapBranchFilterParseAndRegisterText(const char* Text, unsigned int Len,
		bool RuntimeOnly, std::vector<BootstrapBranchCandidateSpec>* OutParsed)
	{
		if (Text == nullptr || Len == 0) return 0;
		std::string Buf(Text, Len);
		unsigned int Count = 0;
		size_t Pos = 0;
		while (Pos < Buf.size()) {
			size_t Eol = Buf.find('\n', Pos);
			std::string Line = (Eol == std::string::npos) ? Buf.substr(Pos) : Buf.substr(Pos, Eol - Pos);
			Pos = (Eol == std::string::npos) ? Buf.size() : (Eol + 1);
			// UTF-8 BOM strip
			if (Line.size() >= 3 && (unsigned char)Line[0] == 0xEF &&
				(unsigned char)Line[1] == 0xBB && (unsigned char)Line[2] == 0xBF) {
				Line.erase(0, 3);
			}
			size_t Hash = Line.find('#');
			if (Hash != std::string::npos) Line.erase(Hash);
			Line = BsTrimWs(Line);
			if (Line.empty()) continue;

			std::vector<std::string> Cols;
			size_t Start = 0;
			while (Start <= Line.size()) {
				size_t Tab = Line.find('\t', Start);
				if (Tab == std::string::npos) {
					Cols.push_back(BsTrimWs(Line.substr(Start)));
					break;
				}
				Cols.push_back(BsTrimWs(Line.substr(Start, Tab - Start)));
				Start = Tab + 1;
			}
			if (Cols.size() < 3) continue;
			BootstrapBranchCandidateSpec Spec;
			Spec.ProblemKey = Cols[0];
			Spec.FilterKey = (Cols[1] == "-") ? std::string() : Cols[1];
			Spec.CandidateStem = Cols[2];
			Spec.RuntimeOnly = RuntimeOnly;
			if (Cols.size() == 4) {
				Spec.SymbolValue = (Cols[3] == "-") ? std::string() : Cols[3];
			}
			else if (Cols.size() >= 5) {
				if (Cols[3] == "-" || Cols[3].empty()) {
					Spec.ParamName.clear();
					Spec.SymbolValue = (Cols[4] == "-") ? std::string() : Cols[4];
				}
				else {
					Spec.ParamName = Cols[3];
					Spec.SymbolValue = (Cols[4] == "-") ? std::string() : Cols[4];
				}
				if (Cols.size() >= 6 && Cols[5] != "-") {
					Spec.NextKey = Cols[5];
				}
			}
			if (BootstrapBranchFilterRegisterSpec(Spec) != 0) {
				if (OutParsed != nullptr) OutParsed->push_back(Spec);
				Count++;
			}
		}
		return Count;
	}

	unsigned int BootstrapBranchFilterScanSingleKRS(const char* DirName,
		std::vector<BootstrapBranchCandidateSpec>* OutSpecs)
	{
		if (DirName == nullptr || DirName[0] == '\0') return 0;
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		const char* Roots[2] = { "..\\..\\KRS\\", "KRS\\" };
		for (unsigned int R = 0; R < 2; R++) {
			std::string ManifestPath = std::string(Roots[R]) + DirName + "\\branch_filters.txt";
			FILE* Fp = nullptr;
			if (fopen_s(&Fp, ManifestPath.c_str(), "rb") == 0 && Fp != nullptr) {
				fseek(Fp, 0, SEEK_END);
				long Sz = ftell(Fp);
				fseek(Fp, 0, SEEK_SET);
				if (Sz > 0 && Sz < (4 * 1024 * 1024)) {
					std::string Content((size_t)Sz, '\0');
					size_t Rd = fread(&Content[0], 1, (size_t)Sz, Fp);
					fclose(Fp);
					return BootstrapBranchFilterParseAndRegisterText(
						Content.data(), (unsigned int)Rd, false, OutSpecs);
				}
				fclose(Fp);
			}
		}
		return 0;
	}

	unsigned int BootstrapBranchFilterScanAllKRS(
		std::vector<BootstrapBranchCandidateSpec>* OutSpecs)
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		const char* Roots[2] = { "..\\..\\KRS\\", "KRS\\" };
		std::set<std::string> SeenLibs;
		unsigned int Total = 0;
		for (unsigned int R = 0; R < 2; R++) {
			std::string Pat = std::string(Roots[R]) + "*";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pat.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) continue;
			do {
				if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
				std::string DirName(FD.cFileName);
				if (DirName == "." || DirName == ".." || DirName == "Data" ||
					DirName == "Service_Exchange" || DirName == "Service_Exchange_Test") continue;
				if (!SeenLibs.insert(DirName).second) continue;
				std::string ManifestPath = std::string(Roots[R]) + DirName + "\\branch_filters.txt";
				FILE* Fp = nullptr;
				if (fopen_s(&Fp, ManifestPath.c_str(), "rb") == 0 && Fp != nullptr) {
					fseek(Fp, 0, SEEK_END);
					long Sz = ftell(Fp);
					fseek(Fp, 0, SEEK_SET);
					if (Sz > 0 && Sz < (4 * 1024 * 1024)) {
						std::string Content((size_t)Sz, '\0');
						size_t Rd = fread(&Content[0], 1, (size_t)Sz, Fp);
						fclose(Fp);
						Total += BootstrapBranchFilterParseAndRegisterText(
							Content.data(), (unsigned int)Rd, false, OutSpecs);
					}
					else {
						fclose(Fp);
					}
				}
			} while (FindNextFileA(H, &FD));
			FindClose(H);
			if (!SeenLibs.empty()) break;
		}
		gBsBranchScannedDisk = true;
		return Total;
	}

	static bool BsDefaultBranchCompileSLM(const BootstrapBranchCandidateSpec& Spec,
		void*, Element& OutSLM)
	{
		if (Spec.ArchiveSI != 0) {
			unsigned int Off = Spec.ArchiveSI & 0xFFFF0000u;
			const char* SegDir = FilterSegFolderDynamic(Off);
			if (SegDir != nullptr) {
				const char* Roots[2] = { "..\\..\\KRS\\", "KRS\\" };
				for (unsigned int R = 0; R < 2; R++) {
					NewSolutionLanguageExplainManagerFunction(EmptyElement, OutSLM);
					bool Ok = false;
					try {
						Ok = SolutionArchiveReadFromFolder(
							std::string(Roots[R]) + SegDir + "\\", Off, Spec.ArchiveSI, OutSLM);
					}
					catch (...) { Ok = false; }
					if (Ok) return true;
					ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, OutSLM);
				}
			}
		}
		if (Spec.CandidateStem.empty()) return false;
		const char* BaseDirs[] = {
			"..\\..\\KRS\\Data\\KRS_Solution\\",
			"..\\..\\KRS\\Data\\KRS_Solution\\cases\\",
			"KRS\\Data\\KRS_Solution\\",
			"KRS\\Data\\KRS_Solution\\cases\\",
		};
		for (unsigned int I = 0; I < sizeof(BaseDirs) / sizeof(BaseDirs[0]); I++) {
			std::string Base = std::string(BaseDirs[I]) + Spec.CandidateStem;
			std::string Lan = Base + ".lan";
			std::string Pi = Base + ".pi";
			FILE* LF = nullptr; fopen_s(&LF, Lan.c_str(), "rb");
			FILE* PF = nullptr; fopen_s(&PF, Pi.c_str(), "rb");
			bool Have = (LF != nullptr && PF != nullptr);
			if (LF) fclose(LF);
			if (PF) fclose(PF);
			if (Have && BootstrapCompilePlanSLM(Lan.c_str(), Pi.c_str(), OutSLM)) {
				return true;
			}
		}
		// 扫描各知识库 solutions/ 与 examples/ 子目录，支持新知识库自带 solutions/<Stem>.lan/.pi
		const char* KrsRoots[2] = { "..\\..\\KRS\\", "KRS\\" };
		for (unsigned int R = 0; R < 2; R++) {
			std::string Pat = std::string(KrsRoots[R]) + "*";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pat.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) continue;
			do {
				if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
				std::string D(FD.cFileName);
				if (D == "." || D == "..") continue;
				const char* Subs[2] = { "\\solutions\\", "\\examples\\" };
				for (unsigned int S = 0; S < 2; S++) {
					std::string Base = std::string(KrsRoots[R]) + D + Subs[S] + Spec.CandidateStem;
					std::string Lan = Base + ".lan";
					std::string Pi = Base + ".pi";
					FILE* LF = nullptr; fopen_s(&LF, Lan.c_str(), "rb");
					FILE* PF = nullptr; fopen_s(&PF, Pi.c_str(), "rb");
					bool Have = (LF != nullptr && PF != nullptr);
					if (LF) fclose(LF);
					if (PF) fclose(PF);
					if (Have && BootstrapCompilePlanSLM(Lan.c_str(), Pi.c_str(), OutSLM)) {
						FindClose(H);
						return true;
					}
				}
			} while (FindNextFileA(H, &FD));
			FindClose(H);
		}
		return false;
	}

	unsigned int BootstrapBranchFilterPopulateBSDM(Element& BSDM,
		BootstrapBranchSlmLoaderFn Loader, void* UserCtx)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace BootstrapEmptyParentDictionaries_Struct;
		if (NullElementSetTest(BSDM, NullElementSet) || BSDM.KeySpace == nullptr) return 0;

		std::vector<BsBranchProblemRecord> Snapshot;
		{
			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			for (auto& Kv : gBsBranchProblems) {
				Snapshot.push_back(Kv.second);
			}
		}
		if (Snapshot.empty()) return 0;

		BootstrapBranchSlmLoaderFn UseLoader = (Loader != nullptr) ? Loader : BsDefaultBranchCompileSLM;
		Element UIntE, ParaPair;
		NewUIntElementFunction(EmptyElement, UIntE);
		NewOrderedPairFunction(EmptyElement, ParaPair);
		unsigned int TotalLogged = 0;

		for (size_t PI = 0; PI < Snapshot.size(); PI++) {
			const BsBranchProblemRecord& Rec = Snapshot[PI];
			if (Rec.Candidates.empty() || Rec.PageSI == 0) continue;

			Element CandDict;
			NewBootstrapEmptyParentDictionariesFunction(EmptyElement, CandDict);
			unsigned int ProbLogged = 0;

			for (size_t CI = 0; CI < Rec.Candidates.size(); CI++) {
				const BootstrapBranchCandidateSpec& Spec = Rec.Candidates[CI];
				Element CandSLM;
				bool Loaded = false;
				try { Loaded = UseLoader(Spec, UserCtx, CandSLM); }
				catch (...) { Loaded = false; }
				if (!Loaded || NullElementSetTest(CandSLM, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, CandSLM);
					continue;
				}

				Element KI, ProbE, StrE;
				NewStringFunction(EmptyElement, StrE);
				GetStringElement(StrE) = Spec.ProblemKey;
				StringToStreamFunction(StrE, ProbE);
				if (!Spec.ParamName.empty() && !Spec.SymbolValue.empty()) {
					// { 父问题键, { 参数名, 期望值 } }
					Element PairKV, ParamE, ValE;
					GetUIntElement(UIntE) = 2;
					UIntNewElementOrderFunction(UIntE, KI);
					NewOrderedPairFunction(EmptyElement, PairKV);
					GetStringElement(StrE) = Spec.ParamName;
					StringToStreamFunction(StrE, ParamE);
					GetStringElement(StrE) = Spec.SymbolValue;
					StringToStreamFunction(StrE, ValE);
					GetEleOrder(PairKV, 0) &= ParamE;
					GetEleOrder(PairKV, 1) &= ValE;
					GetEleOrder(KI, 0) &= ProbE;
					GetEleOrder(KI, 1) &= PairKV;
				}
				else if (!Spec.SymbolValue.empty()) {
					// { 父问题键, 分支选路符号 }
					Element SymE;
					GetUIntElement(UIntE) = 2;
					UIntNewElementOrderFunction(UIntE, KI);
					GetStringElement(StrE) = Spec.SymbolValue;
					StringToStreamFunction(StrE, SymE);
					GetEleOrder(KI, 0) &= ProbE;
					GetEleOrder(KI, 1) &= SymE;
				}
				else {
					// 单候选或无符号兜底：单值父问题键
					KI &= ProbE;
				}
				ReleaseStringFunction(EmptyElement, StrE);

				Element Entry, EntrySI;
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, Entry);
				unsigned int CandEntrySIU = Rec.PageSI * 16u + (unsigned int)CI + 1u;
				GetUIntElement(UIntE) = CandEntrySIU;
				UIntToSuperIndexFunction(UIntE, EntrySI);
				GetEleOrder(Entry, 0) |= EntrySI;
				// SLM 通过 &= 直接移交所有权给 BEPD 行，严禁浅拷贝后 Release(CandSLM)；
				// KeyInformation 在 LoginBootstrapEmptyParentDictionaries 内部已执行 DeepCopy。
				GetEleOrder(Entry, 1) &= CandSLM;
				GetEleOrder(Entry, 2) |= KI;
				bool LoggedOk = false;
				try { LoggedOk = LoginBepdGuarded(Entry, CandDict); }
				catch (...) { LoggedOk = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(Entry, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Entry, 2));
				ReleaseElementFunction(EmptyElement, Entry);
				ReleaseElementFunction(EmptyElement, EntrySI);
				if (!Spec.ParamName.empty() && !Spec.SymbolValue.empty()) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(KI, 1), 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(KI, 1), 1));
					ReleaseElementFunction(EmptyElement, GetEleOrder(KI, 1));
					ReleaseElementFunction(EmptyElement, GetEleOrder(KI, 0));
				}
				else if (!Spec.SymbolValue.empty()) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(KI, 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(KI, 1));
				}
				ReleaseElementFunction(EmptyElement, KI);
				if (!NullElementSetTest(CandSLM, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, CandSLM);
				}
				if (LoggedOk) ProbLogged++;
			}

			if (ProbLogged == 0) {
				ReleaseBootstrapEmptyParentDictionariesFunction(EmptyElement, CandDict);
				continue;
			}

			// 单候选且无专属筛选方案、无判据参数时直接置 AllowLoad=true；
			// 多候选或绑定了专属筛选方案时保持初始 AllowLoad=false（筛选阶段放行唯一命中）。
			const bool SingleDirect = (Rec.Candidates.size() == 1) &&
				Rec.FilterKey.empty() && Rec.Candidates[0].ParamName.empty();
			unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(CandDict, BEPD_Parameter), BEPD_PageSize));
			unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(CandDict, BEPD_Parameter), BEPD_End));
			for (unsigned int EI = 0; EPg != 0 && EI < EEnd; EI++) {
				Element* FlagP = BepdEntrySlot(CandDict, EI, BEPD_AllowLoad);
				if (FlagP != nullptr && !NullElementSetTest(*FlagP, NullElementSet) && FlagP->Size > 0) {
					GetBoolElement((*FlagP)) = SingleDirect;
				}
			}

			// 登录或原地更新该问题专属的 BSDM 页（PageKey = Rec.PageSI）
			Element PageSIEl, PageAddr;
			GetUIntElement(UIntE) = Rec.PageSI;
			UIntToSuperIndexFunction(UIntE, PageSIEl);
			NewUIntElementFunction(EmptyElement, PageAddr);
			GetUIntElement(PageAddr) = UINT_MAX;
			GetEleOrder(ParaPair, 0) |= PageSIEl;
			GetEleOrder(ParaPair, 1) |= BSDM;
			try { SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, PageAddr); }
			catch (...) { GetUIntElement(PageAddr) = UINT_MAX; }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetUIntElement(PageAddr) == UINT_MAX) {
				LoginBootstrapSolutionDictionariesManagerFunction(PageSIEl, BSDM);
				GetEleOrder(ParaPair, 0) |= PageSIEl;
				GetEleOrder(ParaPair, 1) |= BSDM;
				try { SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, PageAddr); }
				catch (...) { GetUIntElement(PageAddr) = UINT_MAX; }
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			}
			if (GetUIntElement(PageAddr) != UINT_MAX) {
				static std::deque<Element> s_RetiredBranchDicts;
				{
					Element GetDom, OldDict;
					GetUIntElement(UIntE) = 2;
					UIntNewElementOrderFunction(UIntE, GetDom);
					GetEleOrder(GetDom, 0) |= PageAddr;
					GetEleOrder(GetDom, 1) |= BSDM;
					try { GetBootstrapSolutionDictionariesManagerDictionariesFunction(GetDom, OldDict); }
					catch (...) { ZeroElementFunction(EmptyElement, OldDict); }
					ZeroElementFunction(EmptyElement, GetEleOrder(GetDom, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(GetDom, 1));
					ReleaseElementFunction(EmptyElement, GetDom);
					if (!NullElementSetTest(OldDict, NullElementSet)) {
						s_RetiredBranchDicts.emplace_back();
						s_RetiredBranchDicts.back() &= OldDict;
					}
				}
				Element SetDom, DictMap;
				GetUIntElement(UIntE) = 2;
				UIntNewElementOrderFunction(UIntE, SetDom);
				GetEleOrder(SetDom, 0) |= PageAddr;
				GetEleOrder(SetDom, 1) &= CandDict;
				SetBsdmDictionariesGuarded(SetDom, BSDM);
				GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
				GetEleOrder(SetDom, 1) &= DictMap;
				SetBsdmDictionariesMapGuarded(SetDom, BSDM);
				ZeroElementFunction(EmptyElement, GetEleOrder(SetDom, 0));
				ReleaseElementFunction(EmptyElement, SetDom);
				TotalLogged += ProbLogged;
			}
			else {
				ReleaseBootstrapEmptyParentDictionariesFunction(EmptyElement, CandDict);
			}
			ReleaseElementFunction(EmptyElement, PageAddr);
			ReleaseElementFunction(EmptyElement, PageSIEl);
		}

		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntE);
		return TotalLogged;
	}

	static void BsBranchFilterEnsureAutoLoaded(Element& Engine, Element& BSDM)
	{
		bool NeedScan = false;
		{
			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			NeedScan = !gBsBranchScannedDisk;
		}
		if (NeedScan) {
			if (BootstrapBranchFilterScanAllKRS() > 0 &&
				!NullElementSetTest(BSDM, NullElementSet)) {
				BootstrapBranchFilterPopulateBSDM(BSDM);
			}
		}
		(void)Engine;
	}

	bool BootstrapBranchFilterHasProblem(const std::string& ProblemKey)
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		return gBsBranchProblems.find(BsTrimWs(ProblemKey)) != gBsBranchProblems.end();
	}

	unsigned int BootstrapBranchFilterPageSIOf(const std::string& ProblemKey)
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		auto It = gBsBranchProblems.find(BsTrimWs(ProblemKey));
		return (It != gBsBranchProblems.end()) ? It->second.PageSI : 0u;
	}

	std::string BootstrapBranchFilterKeyOf(const std::string& ProblemKey)
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		auto It = gBsBranchProblems.find(BsTrimWs(ProblemKey));
		return (It != gBsBranchProblems.end()) ? It->second.FilterKey : std::string();
	}

	void BootstrapBranchFilterCollectProblemSpecs(const std::string& ProblemKey,
		std::vector<BootstrapBranchCandidateSpec>& OutSpecs)
	{
		OutSpecs.clear();
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		auto It = gBsBranchProblems.find(BsTrimWs(ProblemKey));
		if (It != gBsBranchProblems.end()) {
			OutSpecs = It->second.Candidates;
		}
	}

	void BootstrapBranchFilterResetGates()
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		gBsNodeGates.clear();
	}

	void BootstrapBranchFilterNotifyNodeBuilt(unsigned int NodeAddr)
	{
		std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
		gBsNodeGates.erase(NodeAddr);
	}

	static Element* BsFindBranchPageBEPD(Element& Engine, unsigned int PageSI, Element& OutBSDMHolder)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;
		Element& EES = GetEleOrder(Engine, KRSPDZ_EES);
		if (NullElementSetTest(EES, NullElementSet)) return nullptr;

		Element UIntE, CtxSI, ItemSI, ParaOrd, Pair, BoolE, PageKeyEl;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntE, CtxSI);
		GetUIntElement(UIntE) = BootstrapInspireContext::DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntE, ItemSI);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, ParaOrd);
		GetEleOrder(ParaOrd, 0) |= CtxSI;
		GetEleOrder(ParaOrd, 1) |= ItemSI;
		GetEleOrder(ParaOrd, 2) |= EES;
		bool Ok = false;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrd, OutBSDMHolder);
			Ok = !NullElementSetTest(OutBSDMHolder, NullElementSet) && OutBSDMHolder.KeySpace != nullptr;
		}
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrd, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrd, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrd, 2));
		ReleaseElementFunction(EmptyElement, ParaOrd);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, ItemSI);
		if (!Ok) {
			ReleaseElementFunction(EmptyElement, UIntE);
			return nullptr;
		}

		GetUIntElement(UIntE) = PageSI;
		UIntToSuperIndexFunction(UIntE, PageKeyEl);
		ReleaseElementFunction(EmptyElement, UIntE);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewBoolElementFunction(EmptyElement, BoolE);
		Element* FoundBEPD = nullptr;
		try {
			unsigned int PgSize = GetUIntElement(GetEleOrder(GetEleOrder(OutBSDMHolder, BSDM_Parameter), BSDM_PageSize));
			unsigned int PEnd = GetUIntElement(GetEleOrder(GetEleOrder(OutBSDMHolder, BSDM_Parameter), BSDM_End));
			for (unsigned int P = 0; PgSize != 0 && P < PEnd; P++) {
				Element& PgKey = GetEleOrder(GetEleOrder(GetEleOrder(
					OutBSDMHolder, BSDM_Order), P / PgSize),
					(P % PgSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
				if (NullElementSetTest(PgKey, NullElementSet)) continue;
				GetEleOrder(Pair, 0) |= PgKey;
				GetEleOrder(Pair, 1) |= PageKeyEl;
				ElementEqualFunction(Pair, BoolE);
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (!GetBoolElement(BoolE)) continue;
				Element& PgDict = GetEleOrder(GetEleOrder(GetEleOrder(
					OutBSDMHolder, BSDM_Order), P / PgSize),
					(P % PgSize) * BSDM_OrderSize + BSDM_Dictionaries);
				if (BootstrapEmptyParentDictionariesTest(PgDict, BootstrapEmptyParentDictionaries)) {
					FoundBEPD = &PgDict;
				}
				break;
			}
		}
		catch (...) { FoundBEPD = nullptr; }
		ReleaseElementFunction(EmptyElement, BoolE);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, PageKeyEl);
		return FoundBEPD;
	}

	// 按静态判据（或首条回退）在指定问题的 BEPD 页上设置唯一 AllowLoad=true 候选。
	static bool BsApplyStaticJudgeOrFirstOnPage(Element& Engine, unsigned int NodeAddr, unsigned int PageSI)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace BootstrapEmptyParentDictionaries_Struct;
		using namespace QuestionNode_Struct;
		Element BSDMView;
		ElementViewGuard GBSDM(BSDMView);
		Element* BEPD = BsFindBranchPageBEPD(Engine, PageSI, BSDMView);
		if (BEPD == nullptr) return false;

		Element& QFMap = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		Element& EES = GetEleOrder(Engine, KRSPDZ_EES);
		Element AddrEl, Pair, Node, NodeTree;
		NewUIntElementFunction(EmptyElement, AddrEl);
		GetUIntElement(AddrEl) = NodeAddr;
		NewOrderedPairFunction(EmptyElement, Pair);
		GetEleOrder(Pair, 0) |= AddrEl;
		GetEleOrder(Pair, 1) |= QFMap;
		try { ReadQuestionFlowMapFunction(Pair, Node); }
		catch (...) { ZeroElementFunction(EmptyElement, Node); }
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		if (!NullElementSetTest(Node, NullElementSet)) {
			try {
				if (!BsDeepCopyGuarded(GetEleOrder(Node, DomainTree), NodeTree))
					ZeroElementFunction(EmptyElement, NodeTree);
			}
			catch (...) { ZeroElementFunction(EmptyElement, NodeTree); }
		}
		ZeroElementFunction(EmptyElement, Node);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, AddrEl);

		unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(*BEPD, BEPD_Parameter), BEPD_PageSize));
		unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(*BEPD, BEPD_Parameter), BEPD_End));
		unsigned int Picked = UINT_MAX;
		unsigned int FirstValid = UINT_MAX;
		for (unsigned int I = 0; EPg != 0 && I < EEnd; I++) {
			Element* FlagP = BepdEntrySlot(*BEPD, I, BEPD_AllowLoad);
			Element* KIP = BepdEntrySlot(*BEPD, I, BEPD_KeyInformation);
			Element* SolP = BepdEntrySlot(*BEPD, I, BEPD_SolutionInformation);
			if (FlagP == nullptr || NullElementSetTest(*FlagP, NullElementSet) || FlagP->Size == 0) continue;
			if (FirstValid == UINT_MAX) FirstValid = I;
			if (Picked == UINT_MAX && KIP != nullptr && !NullElementSetTest(*KIP, NullElementSet)) {
				// 静态回退求值：直接比对 {Param, Value} 而不短路 FilterKey
				bool Pass = true;
				if (BsIsSafeElementOrder(*KIP, 256)) {
					unsigned int KN = GetEleOrderSize(*KIP);
					for (unsigned int K = 1; K < KN; K++) {
						Element& KE = GetEleOrder(*KIP, K);
						if (!BsJudgeIsPair(KE)) continue;
						std::string PName = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(KE, 0)));
						std::string PWant = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(KE, 1)));
						if (PName.empty()) continue;
						std::string PHave;
						if (!BsJudgeParameterValueWithContext(NodeTree, PName, SolP, &EES, PHave) ||
							BsJudgeTrimNul(PHave) != PWant) {
							Pass = false;
							break;
						}
					}
				}
				if (Pass) Picked = I;
			}
		}
		if (Picked == UINT_MAX) Picked = FirstValid;
		for (unsigned int I = 0; EPg != 0 && I < EEnd; I++) {
			Element* FlagP = BepdEntrySlot(*BEPD, I, BEPD_AllowLoad);
			if (FlagP == nullptr || NullElementSetTest(*FlagP, NullElementSet) || FlagP->Size == 0) continue;
			GetBoolElement((*FlagP)) = (I == Picked);
		}
		ReleaseElementFunction(EmptyElement, NodeTree);
		ZeroElementFunction(EmptyElement, BSDMView);
		return Picked != UINT_MAX;
	}

	static void BsResetBranchPageAllowLoad(Element& Engine, unsigned int PageSI, bool Val)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		Element BSDMView;
		ElementViewGuard GBSDM(BSDMView);
		Element* BEPD = BsFindBranchPageBEPD(Engine, PageSI, BSDMView);
		if (BEPD == nullptr) return;
		unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(*BEPD, BEPD_Parameter), BEPD_PageSize));
		unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(*BEPD, BEPD_Parameter), BEPD_End));
		for (unsigned int I = 0; EPg != 0 && I < EEnd; I++) {
			Element* FlagP = BepdEntrySlot(*BEPD, I, BEPD_AllowLoad);
			if (FlagP != nullptr && !NullElementSetTest(*FlagP, NullElementSet) && FlagP->Size > 0) {
				GetBoolElement((*FlagP)) = Val;
			}
		}
		ZeroElementFunction(EmptyElement, BSDMView);
	}

	static bool BsPageHasAnyAllowed(Element& Engine, unsigned int PageSI)
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		Element BSDMView;
		ElementViewGuard GBSDM(BSDMView);
		Element* BEPD = BsFindBranchPageBEPD(Engine, PageSI, BSDMView);
		if (BEPD == nullptr) return false;
		unsigned int EPg = GetUIntElement(GetEleOrder(GetEleOrder(*BEPD, BEPD_Parameter), BEPD_PageSize));
		unsigned int EEnd = GetUIntElement(GetEleOrder(GetEleOrder(*BEPD, BEPD_Parameter), BEPD_End));
		bool Any = false;
		for (unsigned int I = 0; EPg != 0 && I < EEnd; I++) {
			Element* FlagP = BepdEntrySlot(*BEPD, I, BEPD_AllowLoad);
			if (FlagP != nullptr && !NullElementSetTest(*FlagP, NullElementSet) &&
				FlagP->Size > 0 && GetBoolElement((*FlagP))) {
				Any = true;
				break;
			}
		}
		ZeroElementFunction(EmptyElement, BSDMView);
		return Any;
	}

	static bool BsIsFilterChainStillActive(Element& Engine, const std::string& FilterKey, unsigned int FilterPostAddr)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		Element& QFMap = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		// 1) 若投递出的筛选启发占位节点本身仍在图上且处于 Inspire 未替换状态，说明筛选方案尚未构建替换
		if (FilterPostAddr != UINT_MAX) {
			Element AddrE, Pair, FNode;
			NewUIntElementFunction(EmptyElement, AddrE);
			GetUIntElement(AddrE) = FilterPostAddr;
			NewOrderedPairFunction(EmptyElement, Pair);
			GetEleOrder(Pair, 0) |= AddrE;
			GetEleOrder(Pair, 1) |= QFMap;
			try { ReadQuestionFlowMapFunction(Pair, FNode); }
			catch (...) { ZeroElementFunction(EmptyElement, FNode); }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			bool StillPlaceholder = false;
			if (!NullElementSetTest(FNode, NullElementSet)) {
				try {
					std::string CurMI = BsJudgeTrimNul(BsJudgeBytes(GetEleOrder(FNode, MapInformation)));
					unsigned int St = GetUIntElement(GetEleOrder(FNode, MapActiveState));
					unsigned int Base = St & 0x7u;
					if (CurMI == FilterKey &&
						Base != QuestionNode_StateCode::QN_Processed &&
						Base != QuestionNode_StateCode::QN_Success &&
						Base != QuestionNode_StateCode::QN_Zero) {
						StillPlaceholder = true;
					}
				}
				catch (...) {}
			}
			ZeroElementFunction(EmptyElement, FNode);
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, AddrE);
			if (StillPlaceholder) return true;
		}
		// 2) 检查信号量在飞表（沙盒门控开启时，构建后至全节点落定前信号量保持 busy）
		{
			Element KeyEl;
			KeyEl.KeySpace = const_cast<char*>(FilterKey.c_str());
			KeyEl.Size = (unsigned int)FilterKey.size() + 1;
			BootstrapSemSweepReleases(Engine);
			if (BootstrapInspireSemGateOn() && BootstrapInspireSemBusyEl(KeyEl)) {
				KeyEl.KeySpace = nullptr;
				KeyEl.Size = 0;
				return true;
			}
			KeyEl.KeySpace = nullptr;
			KeyEl.Size = 0;
		}
		// 3) 检查调试构建记录中最近一次 FilterKey 构建出的全部节点是否均已进入终态
		std::vector<std::string> ScopeKeys;
		std::vector<BootstrapDbgScopeBuildRec> Builds;
		std::vector<BootstrapDbgScopePostRec> Posts;
		BootstrapDbgScopeSnapshot(ScopeKeys, Builds, Posts);
		for (int BI = (int)Builds.size() - 1; BI >= 0; BI--) {
			if (Builds[BI].Key != FilterKey) continue;
			Element AddrE, Pair;
			NewUIntElementFunction(EmptyElement, AddrE);
			NewOrderedPairFunction(EmptyElement, Pair);
			bool AnyRunning = false;
			for (size_t NI = 0; NI < Builds[BI].Nodes.size(); NI++) {
				GetUIntElement(AddrE) = Builds[BI].Nodes[NI].Addr;
				GetEleOrder(Pair, 0) |= AddrE;
				GetEleOrder(Pair, 1) |= QFMap;
				Element N;
				try { ReadQuestionFlowMapFunction(Pair, N); }
				catch (...) { ZeroElementFunction(EmptyElement, N); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (NullElementSetTest(N, NullElementSet)) continue;
				unsigned int St = 0;
				try { St = GetUIntElement(GetEleOrder(N, MapActiveState)) & 0x7u; }
				catch (...) { St = 0; }
				ZeroElementFunction(EmptyElement, N);
				if (St == QuestionNode_StateCode::QN_Pending ||
					St == QuestionNode_StateCode::QN_Tractable ||
					St == QuestionNode_StateCode::QN_Wait) {
					AnyRunning = true;
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, AddrE);
			return AnyRunning;
		}
		return false;
	}

	// 当处于筛选等待期的父问题节点已被 PushBack 晋升为 Tractable|Inspire（0x102）或被 AllotPD 摘为 Wait|Inspire（0x105）时，
	// 将其安全迁回 Pending 链（0x103 = QN_Pending|QN_Inspire），防止筛选方案执行轮次中 AllotPD 将父问题节点当作普通原语摘出脱链。
	static void BsParkGatedNodeOnPendingChain(Element& Engine, unsigned int NodeAddr)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		Element& QFMap = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		if (NullElementSetTest(QFMap, NullElementSet)) return;

		Element AddrE, UIntE, Pair, TurnNode, Neighbor;
		NewUIntElementFunction(EmptyElement, AddrE);
		NewUIntElementFunction(EmptyElement, UIntE);
		NewOrderedPairFunction(EmptyElement, Pair);
		GetUIntElement(AddrE) = NodeAddr;
		GetEleOrder(Pair, 0) |= AddrE;
		GetEleOrder(Pair, 1) |= QFMap;
		try { ReadQuestionFlowMapFunction(Pair, TurnNode); }
		catch (...) { ZeroElementFunction(EmptyElement, TurnNode); }
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		if (NullElementSetTest(TurnNode, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, UIntE);
			ReleaseElementFunction(EmptyElement, AddrE);
			return;
		}
		unsigned int St = GetUIntElement(GetEleOrder(TurnNode, MapActiveState));
		unsigned int K = St & 0x107u;
		if (K == 0x102u || K == 0x105u) {
			Element& FE = GetEleOrder(QFMap, QFM_FEAddress);
			if (K == 0x102u) {
				unsigned int LastA = GetUIntElement(GetEleOrder(TurnNode, LastAddress));
				unsigned int NextA = GetUIntElement(GetEleOrder(TurnNode, NextAddress));
				if (LastA != UINT_MAX) {
					GetUIntElement(UIntE) = LastA;
					GetEleOrder(Pair, 0) |= UIntE;
					GetEleOrder(Pair, 1) |= QFMap;
					try {
						ReadQuestionFlowMapFunction(Pair, Neighbor);
						if (!NullElementSetTest(Neighbor, NullElementSet))
							GetUIntElement(GetEleOrder(Neighbor, NextAddress)) = NextA;
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement, Neighbor);
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				}
				else if (GetUIntElement(GetEleOrder(FE, QFM_TractableF)) == NodeAddr) {
					GetUIntElement(GetEleOrder(FE, QFM_TractableF)) = NextA;
				}
				if (NextA != UINT_MAX) {
					GetUIntElement(UIntE) = NextA;
					GetEleOrder(Pair, 0) |= UIntE;
					GetEleOrder(Pair, 1) |= QFMap;
					try {
						ReadQuestionFlowMapFunction(Pair, Neighbor);
						if (!NullElementSetTest(Neighbor, NullElementSet))
							GetUIntElement(GetEleOrder(Neighbor, LastAddress)) = LastA;
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement, Neighbor);
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				}
				else if (GetUIntElement(GetEleOrder(FE, QFM_TractableE)) == NodeAddr) {
					GetUIntElement(GetEleOrder(FE, QFM_TractableE)) = LastA;
				}
			}
			unsigned int PendTail = GetUIntElement(GetEleOrder(FE, QFM_PendingE));
			if (PendTail == UINT_MAX) {
				GetUIntElement(GetEleOrder(FE, QFM_PendingF)) = NodeAddr;
				GetUIntElement(GetEleOrder(FE, QFM_PendingE)) = NodeAddr;
				GetUIntElement(GetEleOrder(TurnNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(TurnNode, NextAddress)) = UINT_MAX;
			}
			else if (PendTail != NodeAddr) {
				GetUIntElement(UIntE) = PendTail;
				GetEleOrder(Pair, 0) |= UIntE;
				GetEleOrder(Pair, 1) |= QFMap;
				try {
					ReadQuestionFlowMapFunction(Pair, Neighbor);
					if (!NullElementSetTest(Neighbor, NullElementSet))
						GetUIntElement(GetEleOrder(Neighbor, NextAddress)) = NodeAddr;
				}
				catch (...) {}
				ZeroElementFunction(EmptyElement, Neighbor);
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				GetUIntElement(GetEleOrder(TurnNode, LastAddress)) = PendTail;
				GetUIntElement(GetEleOrder(TurnNode, NextAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(FE, QFM_PendingE)) = NodeAddr;
			}
			GetUIntElement(GetEleOrder(TurnNode, MapActiveState)) = (St & ~0x7u) | QN_Pending;
		}
		ZeroElementFunction(EmptyElement, TurnNode);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, UIntE);
		ReleaseElementFunction(EmptyElement, AddrE);
	}

	bool BootstrapBranchFilterGateNode(Element& Engine, unsigned int NodeAddr,
		Element& NodeMI, BootstrapBranchEnsureRouteFn EnsureRouteFn, void* UserCtx)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		if (NullElementSetTest(NodeMI, NullElementSet) ||
			NodeMI.KeySpace == nullptr || NodeMI.Size == 0) return true;
		std::string ProbKey = BsJudgeTrimNul(BsJudgeBytes(NodeMI));
		if (ProbKey.empty()) return true;

		BsRememberInspireEES(GetEleOrder(Engine, KRSPDZ_EES));

		BsBranchProblemRecord ProbRec;
		BsBranchNodeGateRec GateRec;
		bool HasProb = false;
		bool HasGate = false;
		{
			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			auto ItP = gBsBranchProblems.find(ProbKey);
			if (ItP != gBsBranchProblems.end()) {
				ProbRec = ItP->second;
				HasProb = true;
			}
			auto ItG = gBsNodeGates.find(NodeAddr);
			if (ItG != gBsNodeGates.end()) {
				GateRec = ItG->second;
				HasGate = true;
			}
		}
		if (!HasProb) return true;

		if (HasGate && GateRec.ProblemKey != ProbKey) {
			HasGate = false;
		}
		// 已完成筛选：放行当前问题节点进入构建
		if (HasGate && GateRec.State == BsGate_Ready) {
			return true;
		}

		// 无专属筛选方案（仅静态判据或单候选）：当场在 BEPD 页上完成静态判据/首条放行并直通构建
		if (ProbRec.FilterKey.empty() || ProbRec.FilterKey == "-") {
			BsApplyStaticJudgeOrFirstOnPage(Engine, NodeAddr, ProbRec.PageSI);
			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			BsBranchNodeGateRec& G = gBsNodeGates[NodeAddr];
			G.State = BsGate_Ready;
			G.ProblemKey = ProbKey;
			G.PageSI = ProbRec.PageSI;
			return true;
		}

		// 首次遇到该挂起问题实例：复位该问题 BEPD 页全部 AllowLoad=false，并向流图投递专属筛选启发任务
		if (!HasGate) {
			BsResetBranchPageAllowLoad(Engine, ProbRec.PageSI, false);
			if (EnsureRouteFn != nullptr) {
				try { EnsureRouteFn(ProbRec.FilterKey, UserCtx); }
				catch (...) {}
			}
			for (size_t CI = 0; CI < ProbRec.Candidates.size(); CI++) {
				if (EnsureRouteFn != nullptr && !ProbRec.Candidates[CI].NextKey.empty()) {
					try { EnsureRouteFn(ProbRec.Candidates[CI].NextKey, UserCtx); }
					catch (...) {}
				}
			}

			Element UIntE, StrE, KeyStream, PostDom, PostOut;
			NewUIntElementFunction(EmptyElement, UIntE);
			NewStringFunction(EmptyElement, StrE);
			GetStringElement(StrE) = ProbRec.FilterKey;
			StringToStreamFunction(StrE, KeyStream);
			ReleaseStringFunction(EmptyElement, StrE);

			BootstrapDbgScopeAddKeyEl(KeyStream);

			GetUIntElement(UIntE) = 3;
			UIntNewElementOrderFunction(UIntE, PostDom);
			GetEleOrder(PostDom, 0) |= Engine;
			GetEleOrder(PostDom, 1) |= KeyStream;
			NewUIntElementFunction(EmptyElement, GetEleOrder(PostDom, 2));
			GetUIntElement(GetEleOrder(PostDom, 2)) = 1u; // AllowDup=1
			NewUIntElementFunction(EmptyElement, PostOut);
			GetUIntElement(PostOut) = UINT_MAX;
			BootstrapPostInspireQuestionFunction(PostDom, PostOut);
			unsigned int FAddr = GetUIntElement(PostOut);
			ReleaseElementFunction(EmptyElement, PostOut);
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 1));
			ReleaseElementFunction(EmptyElement, PostDom);
			ReleaseElementFunction(EmptyElement, KeyStream);
			ReleaseElementFunction(EmptyElement, UIntE);

			// 将父问题节点的 DomainTree 深拷贝给刚投递的专属筛选占位节点，
			// 使专属筛选方案通过标准 BsBindParentNodeParameters 直接继承调用方的实时位置参数绑定。
			if (FAddr != UINT_MAX) {
				Element& QFMap = GetEleOrder(Engine, KRSPDZ_QuestionMap);
				Element PAddrE, FAddrE, Pair, PNode, FNode, CopiedTree;
				NewUIntElementFunction(EmptyElement, PAddrE);
				GetUIntElement(PAddrE) = NodeAddr;
				NewUIntElementFunction(EmptyElement, FAddrE);
				GetUIntElement(FAddrE) = FAddr;
				NewOrderedPairFunction(EmptyElement, Pair);
				GetEleOrder(Pair, 0) |= PAddrE;
				GetEleOrder(Pair, 1) |= QFMap;
				try { ReadQuestionFlowMapFunction(Pair, PNode); }
				catch (...) { ZeroElementFunction(EmptyElement, PNode); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				bool CopyOk = false;
				if (!NullElementSetTest(PNode, NullElementSet) &&
					!NullElementSetTest(GetEleOrder(PNode, DomainTree), NullElementSet)) {
					CopyOk = BsDeepCopyGuarded(GetEleOrder(PNode, DomainTree), CopiedTree);
				}
				ZeroElementFunction(EmptyElement, PNode);
				if (CopyOk && !NullElementSetTest(CopiedTree, NullElementSet)) {
					GetEleOrder(Pair, 0) |= FAddrE;
					GetEleOrder(Pair, 1) |= QFMap;
					try { GetQuestionFlowMapFunction(Pair, FNode); }
					catch (...) { ZeroElementFunction(EmptyElement, FNode); }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					if (!NullElementSetTest(FNode, NullElementSet)) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(FNode, DomainTree));
						GetEleOrder(FNode, DomainTree) &= CopiedTree;
						GetEleOrder(Pair, 0) |= FAddrE;
						GetEleOrder(Pair, 1) &= FNode;
						PutQuestionFlowMapFunction(Pair, QFMap);
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					}
					else {
						ReleaseElementFunction(EmptyElement, CopiedTree);
					}
				}
				else {
					ReleaseElementFunction(EmptyElement, CopiedTree);
				}
				ReleaseElementFunction(EmptyElement, Pair);
				ReleaseElementFunction(EmptyElement, FAddrE);
				ReleaseElementFunction(EmptyElement, PAddrE);
			}

			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			BsBranchNodeGateRec& G = gBsNodeGates[NodeAddr];
			G.State = (FAddr != UINT_MAX) ? BsGate_InFlight : BsGate_Ready;
			G.ProblemKey = ProbKey;
			G.FilterKey = ProbRec.FilterKey;
			G.PageSI = ProbRec.PageSI;
			G.FilterPostAddr = FAddr;
			G.StartEpoch = ProbRec.FilterApplyEpoch;
			G.WaitTicks = 0;
			if (FAddr == UINT_MAX) {
				BsApplyStaticJudgeOrFirstOnPage(Engine, NodeAddr, ProbRec.PageSI);
				return true;
			}
			BsParkGatedNodeOnPendingChain(Engine, NodeAddr);
			return false;
		}

		// InFlight：检查专属筛选解决方案是否已执行完毕
		bool EpochAdvanced = (ProbRec.FilterApplyEpoch > GateRec.StartEpoch);
		bool StillActive = BsIsFilterChainStillActive(Engine, GateRec.FilterKey, GateRec.FilterPostAddr);
		if ((EpochAdvanced && !StillActive) || (!StillActive && GateRec.WaitTicks >= 1) || GateRec.WaitTicks >= 128) {
			if (!BsPageHasAnyAllowed(Engine, ProbRec.PageSI)) {
				// 兜底保护（遵循 §3.18 收敛义务）：若筛选方案未放行任何候选，回落静态判据/首条候选，防止挂起链死锁
				BsApplyStaticJudgeOrFirstOnPage(Engine, NodeAddr, ProbRec.PageSI);
			}
			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			auto ItG = gBsNodeGates.find(NodeAddr);
			if (ItG != gBsNodeGates.end()) {
				ItG->second.State = BsGate_Ready;
			}
			return true;
		}

		{
			std::lock_guard<std::recursive_mutex> L(gBsBranchMtx);
			auto ItG = gBsNodeGates.find(NodeAddr);
			if (ItG != gBsNodeGates.end()) {
				ItG->second.WaitTicks++;
			}
		}
		BsParkGatedNodeOnPendingChain(Engine, NodeAddr);
		return false;
	}

	namespace IntentionalityCreater {
		bool FstreamReadInformationStructInformationFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element UIntFstream;
			NewFstreamFunction(EmptyElement, UIntFstream);

			Element UIntOrder;

			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element UIntNumber;
			NewUIntElementFunction(EmptyElement, UIntNumber);

			OpenFstreamFunction(Domain, UIntFstream);

			WinFileGetUIntFunction(UIntFstream, UIntElement);
			unsigned int OrderSize = GetUIntElement(UIntElement);
			UIntNewElementOrderFunction(UIntElement, UIntOrder);
			GetUIntElement(UIntNumber) = 1;

			GetEleOrder(ParaOrder,  0) |= UIntFstream;
			GetEleOrder(ParaOrder,  1) |= UIntElement;
			GetEleOrder(ParaOrder,  2) |= UIntNumber;
			RecursionFstreamGetInformationStructFunction(ParaOrder, UIntOrder);

			GetUIntElement(UIntElement) = GetUIntElement(UIntNumber) * sizeof(unsigned int);
			ResizeElementFunction(UIntElement, Range);

			GetEleOrder(ParaOrder,  0) |= UIntOrder;
			GetUIntElement(UIntElement) = 0;
			GetEleOrder(ParaOrder,  1) |= UIntElement;

			RecursionPutInformationStructStreamFunction(ParaOrder, Range);

			return true;
		}

		Map FstreamReadInformationStructInformation(&StreamSet, &NullElementSet, FstreamReadInformationStructInformationFunction);

		bool FstreamReadInformationSubEESInformationFunction(Element& Domain, Element& Range)
		{
			unsigned int OrderSize, midI;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element SubEESFstream;
			NewFstreamFunction(EmptyElement, SubEESFstream);

			OpenFstreamFunction(Domain, SubEESFstream);

			WinFileGetUIntFunction(SubEESFstream, UIntElement);
			OrderSize = GetUIntElement(UIntElement);

			GetUIntElement(UIntElement) = sizeof(unsigned int) * GetUIntElement(UIntElement);
			ResizeElementFunction(UIntElement, Range);

			for (midI = 0; midI < OrderSize; midI++) {
				WinFileGetUIntFunction(SubEESFstream, UIntElement);
				*((unsigned int*)Range.KeySpace + midI) = GetUIntElement(UIntElement);
			}

			CloseFstreamFunction(EmptyElement, SubEESFstream);
			ReleaseFstreamFunction(EmptyElement, SubEESFstream);

			return false;
		}

		Map FstreamReadInformationSubEESInformation(&StreamSet, &NullElementSet, FstreamReadInformationSubEESInformationFunction);

		bool BootstrapFstreamReadInformationInformationFunction(Element& Domain, Element& Range)
		{

			unsigned int OrderSize, midI, Offset;
			unsigned int Size;

			Element InformationFstream;
			NewFstreamFunction(EmptyElement, InformationFstream);

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			OpenFstreamFunction(Domain, InformationFstream);

			WinFileGetUIntFunction(InformationFstream, UIntElement);
			OrderSize = GetUIntElement(UIntElement);

			Element InformationOrder;
			UIntNewElementOrderFunction(UIntElement, InformationOrder);

			Size = 0;
			for (midI = 0; midI < OrderSize; midI++) {
				WinFileGetUIntFunction(InformationFstream, UIntElement);

				switch (GetUIntElement(UIntElement)) {
				case 1:
					WinFileGetUIntFunction(InformationFstream, UIntElement);
					New8BitElementFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
					Get8BitElement(GetEleOrder(InformationOrder,  midI)) = (unsigned char)GetUIntElement(UIntElement);

					Size += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;
					break;
				case 2:
					Element StringElement;
					NewStringFunction(EmptyElement, StringElement);
					WinFileGetStringFunction(InformationFstream, StringElement);
					StringToStreamFunction(StringElement, GetEleOrder(InformationOrder,  midI));

					Size += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;

					ReleaseStringFunction(EmptyElement, StringElement);
					break;
				}
			}

			GetUIntElement(UIntElement) = Size;
			ResizeElementFunction(UIntElement, Range);

			Offset = 0;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(ParaPair,  0) |= GetEleOrder(InformationOrder,  midI);
				GetUIntElement(UIntElement) = Offset;
				GetEleOrder(ParaPair,  1) |= UIntElement;
				StreamPutElementFunction(ParaPair, Range);

				Offset += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;
				ReleaseElementFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
			}

			CloseFstreamFunction(EmptyElement, InformationFstream);
			ReleaseFstreamFunction(EmptyElement, InformationFstream);
			return true;
		}

		Map BootstrapFstreamReadInformationInformation(&StreamSet, &NullElementSet, BootstrapFstreamReadInformationInformationFunction);

		bool CreateIntentionality_SBIIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element SuperIndexElement;
			Element StreamElement;

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;

			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityObject);

			/*
			{
				unsigned int midI;
				Element InformationOrder;

				GetUIntElement(UIntElement) = 6;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				for (midI = 0; midI < 6; midI++) {
					NewOrderedPairFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
					
					GetUIntElement(UIntElement) = ISIOffset + CannedData;
					UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  midI),  1));
				}

				GetUIntElement(UIntElement) = ISIOffset + SBIAOI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  0),  0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  1),  0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNSI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  2),  0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNII;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  3),  0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNILI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  4),  0));
				GetUIntElement(UIntElement) = ISIOffset + SBIILI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder,  5),  0));

				IntentionalityAscenderOrderToStreamFunction(InformationOrder, StreamElement);

				ReleaseIntentionalityAscenderOrderFunction(EmptyElement, InformationOrder);
			}
			*/

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIIAOI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIIAOIFunction);

		bool CreateIntentionality_BootstrapInspireSolutionFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + BootstrapInspireSolution;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			// {ShowStream(段内 ShowStream 质性) → 名称流}
			Element ShowSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + ShowStream;
			UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);
			AddIntentionalityObjectFunction(ShowSuperIndex, IntentionalityObject);

			Element StreamElement;
			StringToStreamFunction(Range, StreamElement);

			GetEleOrder(ParaPair,  0) |= ShowSuperIndex;
			GetEleOrder(ParaPair,  1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaPair, IntentionalityObject);

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			ReleaseElementFunction(EmptyElement, ShowSuperIndex);
			ReleaseElementFunction(EmptyElement, Address);
			ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

			return true;
		}

		Map CreateIntentionality_BootstrapInspireSolution(&NullElementSet, &StringSet, CreateIntentionality_BootstrapInspireSolutionFunction);

		bool CreateIntentionality_SBCNMIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element SuperIndexElement;
			Element StreamElement;

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			{
				unsigned int AimSize = sizeof(unsigned int);

				unsigned int OrderSize, Offset = 0;

				Element MapName;

				Element MapSuperIndexOrder;
				
				Element MapNameAddress;
				GetUIntElement(UIntElement) = 46;
				ResizeElementFunction(UIntElement, MapNameAddress);
				memcpy_s(MapNameAddress.KeySpace, 46,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapName.txt", 46);

				Element MapNameFstream;
				NewFstreamFunction(EmptyElement, MapNameFstream);

				Element midString;

				OpenFstreamFunction(MapNameAddress, MapNameFstream);

				WinFileGetUIntFunction(MapNameFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				UIntNewElementOrderFunction(UIntElement, MapSuperIndexOrder);

				unsigned int midI;
				for(midI = 0;midI < OrderSize;midI++){
					NewStringFunction(EmptyElement, midString);
					WinFileGetStringFunction(MapNameFstream, midString);
					const char* CharTest = GetStringElement(midString).c_str();
					StringToStreamFunction(midString, MapName);

					ElementNameToSuperIndexRQFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder,  midI));
					AimSize += GetEleOrder(MapSuperIndexOrder,  midI).Size + sizeof(unsigned int);

					ReleaseElementFunction(EmptyElement, MapName);
					ReleaseStringFunction(EmptyElement, midString);
				}

				CloseFstreamFunction(EmptyElement, MapNameFstream);
				ReleaseFstreamFunction(EmptyElement, MapNameFstream);

				GetUIntElement(UIntElement) = AimSize;
				ResizeElementFunction(UIntElement, StreamElement);

				*((unsigned int*)(StreamElement.KeySpace + Offset)) = OrderSize;
				Offset = sizeof(unsigned int);

				for (midI = 0; midI < OrderSize; midI++) {
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair,  0) = GetEleOrder(MapSuperIndexOrder,  midI);
					GetEleOrder(ParaPair,  1) = UIntElement;
					StreamPutElementFunction(ParaPair, StreamElement);
					Offset += sizeof(unsigned int) + GetEleOrder(MapSuperIndexOrder,  midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder,  midI));
				}
				ReleaseElementFunction(EmptyElement, MapSuperIndexOrder);
			}

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityObject);

			GetEleOrder(ParaPair,  0) |= SuperIndexElement;
			GetEleOrder(ParaPair,  1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaPair, IntentionalityObject);

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNMI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNMIFunction);

		bool CreateIntentionality_SBCNSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;
			using namespace QuestionNode_StateCode;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				GetUIntElement(UIntElement) = sizeof(unsigned int) * 12;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				unsigned int Offset;
				unsigned int* UIntOrder = (unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace;

				Offset = 0;
				UIntOrder[Offset] = QN_Tractable;
				for (Offset = 1; Offset < 12; Offset++) {
					UIntOrder[Offset] = QN_TraUntractable;
				}
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNSIFunction);

		bool CreateIntentionality_SBCNIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBCNISI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBCNISEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBCNIII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNII(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNIIFunction);

		bool CreateIntentionality_SBCNILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element NameAddress;
				GetUIntElement(UIntElement) = 49;
				ResizeElementFunction(UIntElement, NameAddress);
				memcpy_s(NameAddress.KeySpace, 49,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapNodeInLink.txt", 49);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(NameAddress, UIntFstream);

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				unsigned int OrderSize = GetUIntElement(UIntElement) << 1;
				GetUIntElement(UIntElement) = OrderSize;
				unsigned int UIntNumber = 1;

				unsigned int UIntLength;

				Element UIntOrder;
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				unsigned int midI, midJ;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(UIntFstream, UIntElement);
					UIntNumber++;
					
					GetUIntElement(UIntElement) = GetUIntElement(UIntElement) << 1;
					UIntLength = GetUIntElement(UIntElement);
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(UIntOrder,  midI));

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder,  midI)); midJ++) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
						WinFileGetUIntFunction(UIntFstream, GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
						UIntNumber++;
					}
				}

				GetUIntElement(UIntElement) = UIntNumber * sizeof(unsigned int);

				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				UIntNumber = 0;
				*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + UIntNumber) = OrderSize >> 1;
				UIntNumber++;

				for (midI = 0; midI < OrderSize; midI++) {
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + UIntNumber)
						= GetEleOrderSize(GetEleOrder(UIntOrder,  midI)) >> 1;
					UIntNumber++;

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder,  midI)); midJ++) {
						*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + UIntNumber)
							= GetUIntElement(GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
						UIntNumber++;

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
					}
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder,  midI));
				}
				ReleaseElementFunction(EmptyElement, UIntOrder);

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNILIFunction);

		bool CreateIntentionality_SBILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILIFunction);

		bool CreateIntentionality_SBIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIAOI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIAOIFunction);

		bool RecursionFstreamGetInformationStructFunction(Element& Domain, Element& Range)
		{
			WinFileGetUIntFunction(GetEleOrder(Domain,  0), GetEleOrder(Domain,  1));
			GetUIntElement(GetEleOrder(Domain,  2))++;

			if (GetUIntElement(GetEleOrder(Domain,  1)) == 0) {
				return true;
			}
			else {
				unsigned int midI, OrderSize = GetUIntElement(GetEleOrder(Domain,  1));
				UIntNewElementOrderFunction(GetEleOrder(Domain,  1), Range);
				for (midI = 0; midI < OrderSize; midI++) {
					RecursionFstreamGetInformationStructFunction(Domain, GetEleOrder(Range,  midI));
				}
			}

			return true;
		}

		Map RecursionFstreamGetInformationStruct(&ElementOrderSet, &NullElementSet, RecursionFstreamGetInformationStructFunction);

		bool RecursionPutInformationStructStreamFunction(Element& Domain, Element& Range)
		{
			if (GetEleOrderSize(GetEleOrder(Domain,  0)) == 0) {
				*((unsigned int*)Range.KeySpace + GetUIntElement(GetEleOrder(Domain,  1))) = 0;
				GetUIntElement(GetEleOrder(Domain,  1))++;
			}
			else {
				unsigned int midI;

				*((unsigned int*)Range.KeySpace + GetUIntElement(GetEleOrder(Domain,  1))) = GetEleOrderSize(GetEleOrder(Domain,  0));
				GetUIntElement(GetEleOrder(Domain,  1))++;

				Element* EleOrder = &GetEleOrder(Domain,  0);

				for (midI = 0; midI < GetEleOrderSize(*EleOrder); midI++) {
					GetEleOrder(Domain,  0) |= GetEleOrder(*EleOrder,  midI);
					RecursionPutInformationStructStreamFunction(Domain, Range);
				}

				ReleaseElementFunction(EmptyElement, GetEleOrder(Domain,  0));
			}

			return true;
		}

		Map RecursionPutInformationStructStream(&ElementOrderSet, &StreamSet, RecursionPutInformationStructStreamFunction);

		bool CreateIntentionality_SBCNISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 59;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 59,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapInformationStruct.txt", 59);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNISIFunction);

		bool CreateIntentionality_SBCNISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element SubEESAddress;
				GetUIntElement(UIntElement) = 65;
				ResizeElementFunction(UIntElement, SubEESAddress);
				memcpy_s(SubEESAddress.KeySpace, 65,
					(char*)"..\\Txt..\\SolutionBootstrap\\BootstrapMapInformationSuperIndex.txt", 65);

				FstreamReadInformationSubEESInformationFunction(SubEESAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNISEESIFunction);

		bool CreateIntentionality_SBCNIIIFunction(Element& Doamin, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNIII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 52;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 52,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapInformation.txt", 52);

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNIIIFunction);

		bool CreateIntentionality_SBILSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 60;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 60,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapLoginInformationStruct.txt", 60);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);
				OpenFstreamFunction(UIntAddress, UIntFstream);

				Element UIntOrder;

				Element ParaOrder;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);

				Element UIntNumber;
				NewUIntElementFunction(EmptyElement, UIntNumber);

				GetEleOrder(ParaOrder,  0) |= UIntFstream;
				GetUIntElement(UIntElement) = 0;
				GetEleOrder(ParaOrder,  1) |= UIntElement;
				GetEleOrder(ParaOrder,  2) |= UIntNumber;
				RecursionFstreamGetInformationStructFunction(ParaOrder, UIntOrder);

				GetUIntElement(UIntElement) = GetUIntElement(UIntNumber) * sizeof(unsigned int);
				unsigned int UIntTest = GetUIntElement(UIntElement);
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				GetEleOrder(ParaOrder,  0) |= UIntOrder;
				GetUIntElement(UIntElement) = 0;
				GetEleOrder(ParaOrder,  1) |= UIntElement;
				RecursionPutInformationStructStreamFunction(ParaOrder, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILSIFunction);

		bool CreateIntentionality_SBILSEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILSEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				unsigned int midI, OrderSize;

				Element UIntAddress;
				GetUIntElement(UIntElement) = 63;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 63,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapLoginInformationSuperIndex.txt", 63);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(UIntAddress, UIntFstream);

				Element UIntOrder;

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				for (midI = 0; midI < OrderSize; midI++) {
					NewUIntElementFunction(EmptyElement, GetEleOrder(UIntOrder,  midI));
					WinFileGetUIntFunction(UIntFstream, GetEleOrder(UIntOrder,  midI));
				}

				GetUIntElement(UIntElement) = sizeof(unsigned int) * OrderSize;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				for (midI = 0; midI < OrderSize; midI++){
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + midI) = GetUIntElement(GetEleOrder(UIntOrder,  midI));
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder,  midI));
				}

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILSEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILSEESIFunction);

		bool CreateIntentionality_SBILIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				unsigned int midI, OrderSize, Offset;

				Element StringAddress;
				GetUIntElement(UIntElement) = 54;
				ResizeElementFunction(UIntElement, StringAddress);
				memcpy_s(StringAddress.KeySpace, 54,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapLoginInformation.txt", 54);

				Element StringFstream;
				NewFstreamFunction(EmptyElement, StringFstream);

				OpenFstreamFunction(StringAddress, StringFstream);

				WinFileGetUIntFunction(StringFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				Element StreamOrder;
				UIntNewElementOrderFunction(UIntElement, StreamOrder);

				Element String;

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					NewStringFunction(EmptyElement, String);
					WinFileGetStringFunction(StringFstream, String);

					StringToStreamFunction(String, GetEleOrder(StreamOrder,  midI));
					Offset += sizeof(unsigned int) + GetEleOrder(StreamOrder,  midI).Size;

					ReleaseStringFunction(EmptyElement, String);
				}

				GetUIntElement(UIntElement) = Offset;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(StreamOrder,  midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair,  1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

					Offset += sizeof(unsigned int) + GetEleOrder(StreamOrder,  midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder,  midI));
				}

				CloseFstreamFunction(EmptyElement, StringFstream);
				ReleaseFstreamFunction(EmptyElement, StringFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILII(&NullElementSet, &NullElementSet, CreateIntentionality_SBILIIFunction);

		bool CreateIntentionality_SBICNMIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNMI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element InfAddress;

				GetUIntElement(UIntElement) = 61;
				ResizeElementFunction(UIntElement, InfAddress);
				memcpy_s(InfAddress.KeySpace, 61,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeMapInformation.txt", 61);

				Element InfFstream;
				NewFstreamFunction(EmptyElement, InfFstream);

				OpenFstreamFunction(InfAddress, InfFstream);

				Element midString;
				NewStringFunction(EmptyElement, midString);

				Element AimOrder;

				WinFileGetUIntFunction(InfFstream, UIntElement);
				UIntNewElementOrderFunction(UIntElement, AimOrder);

				unsigned int midI, StreamSize = 0;
				for (midI = 0; midI < GetEleOrderSize(AimOrder); midI++) {
					WinFileGetStringFunction(InfFstream, midString);
					StringToStreamFunction(midString, GetEleOrder(AimOrder,  midI));

					StreamSize += GetEleOrder(AimOrder,  midI).Size + sizeof(unsigned int);
				}

				GetUIntElement(UIntElement) = StreamSize;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				unsigned int Offset = 0;
				for (midI = 0; midI < GetEleOrderSize(AimOrder); midI++) {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(AimOrder,  midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair,  1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

					Offset += sizeof(unsigned int) + GetEleOrder(AimOrder,  midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(AimOrder,  midI));
				}
				ReleaseElementFunction(EmptyElement, AimOrder);

				ReleaseStringFunction(EmptyElement, midString);

				CloseFstreamFunction(EmptyElement, InfFstream);
				ReleaseFstreamFunction(EmptyElement, InfFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNMI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNMIFunction);

		bool CreateIntentionality_SBICNSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				
				GetUIntElement(UIntElement) = 55;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 55,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeMapState.txt", 55);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(UIntAddress, UIntFstream);

				Element AimOrder;

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				UIntNewElementOrderFunction(UIntElement, AimOrder);

				GetUIntElement(UIntElement) = GetEleOrderSize(AimOrder) * sizeof(unsigned int);
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				Element State;
				NewUIntElementFunction(EmptyElement, State);

				unsigned int midI;
				for (midI = 0; midI < GetEleOrderSize(AimOrder); midI++) {
					WinFileGetUIntFunction(UIntFstream, State);
					*(((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace) + midI) = GetUIntElement(State);
				}

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNSIFunction);

		bool CreateIntentionality_SBICNIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNII(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNIIFunction);

		bool CreateIntentionality_SBICNILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;

				GetUIntElement(UIntElement) = 54;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 54,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeNodeInLink.txt", 54);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(UIntAddress, UIntFstream);

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				unsigned int OrderSize = GetUIntElement(UIntElement) << 1;
				GetUIntElement(UIntElement) = OrderSize;
				unsigned int UIntNumber = 1;

				unsigned int UIntLength;

				Element UIntOrder;
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				unsigned int midI, midJ;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(UIntFstream, UIntElement);
					UIntNumber++;

					GetUIntElement(UIntElement) = GetUIntElement(UIntElement) << 1;
					UIntLength = GetUIntElement(UIntElement);
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(UIntOrder,  midI));

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder,  midI)); midJ++) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
						WinFileGetUIntFunction(UIntFstream, GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
						UIntNumber++;
					}
				}

				GetUIntElement(UIntElement) = UIntNumber * sizeof(unsigned int);

				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				UIntNumber = 0;
				*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + UIntNumber) = OrderSize >> 1;
				UIntNumber++;

				for (midI = 0; midI < OrderSize; midI++) {
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + UIntNumber)
						= GetEleOrderSize(GetEleOrder(UIntOrder,  midI)) >> 1;
					UIntNumber++;

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder,  midI)); midJ++) {
						*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1).KeySpace + UIntNumber)
							= GetUIntElement(GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
						UIntNumber++;

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder,  midI),  midJ));
					}
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder,  midI));
				}
				ReleaseElementFunction(EmptyElement, UIntOrder);

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNILIFunction);

		bool CreateIntentionality_SBICNISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 61;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 61,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeInformationStruct.txt", 61);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNISIFunction);

		bool CreateIntentionality_SBICNISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 65;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 65,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeInformationSuperIndex.txt", 65);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNISEESIFunction);

		bool CreateIntentionality_SBICNIIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 66;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 66,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeInformationInformation.txt", 66);

				unsigned int OrderSize, midI, Offset;
				unsigned int Size;

				Element InformationFstream;
				NewFstreamFunction(EmptyElement, InformationFstream);

				OpenFstreamFunction(InformationAddress, InformationFstream);

				WinFileGetUIntFunction(InformationFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				Element InformationOrder;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				Size = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(InformationFstream, UIntElement);

					switch (GetUIntElement(UIntElement)) {
					case 1:
						WinFileGetUIntFunction(InformationFstream, UIntElement);
						New8BitElementFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
						Get8BitElement(GetEleOrder(InformationOrder,  midI)) = (unsigned char)GetUIntElement(UIntElement);

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;
						break;
					case 2:
						Element StringElement;
						NewStringFunction(EmptyElement, StringElement);
						WinFileGetStringFunction(InformationFstream, StringElement);
						StringToStreamFunction(StringElement, GetEleOrder(InformationOrder,  midI));

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;

						ReleaseStringFunction(EmptyElement, StringElement);
						break;
					}
				}

				GetUIntElement(UIntElement) = Size;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(InformationOrder,  midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair,  1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

					Offset += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;
					ReleaseElementFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
				}

				CloseFstreamFunction(EmptyElement, InformationFstream);
				ReleaseFstreamFunction(EmptyElement, InformationFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBICNIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNIIIFunction);

		bool CreateIntentionality_SBIILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBIILSI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBIILSEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);
			
			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBIILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILIFunction);

		bool CreateIntentionality_SBIILSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 65;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 65,
					(char*)"..\\Txt\\SolutionBootstrap\\BoostrapInitializeLoginInformationStruct.txt", 65);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIILSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILSIFunction);

		bool CreateIntentionality_SBIILSEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILSEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 70;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 70,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeLoginInformationSuperIndex.txt", 70);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIILSEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILSEESIFunction);

		bool CreateIntentionality_SBIILIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 71;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 71,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeLoginInformationInformation.txt", 71);

				unsigned int OrderSize, midI, Offset;
				unsigned int Size;

				Element InformationFstream;
				NewFstreamFunction(EmptyElement, InformationFstream);

				OpenFstreamFunction(InformationAddress, InformationFstream);

				WinFileGetUIntFunction(InformationFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				Element InformationOrder;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				Size = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(InformationFstream, UIntElement);

					switch (GetUIntElement(UIntElement)) {
					case 1:
						WinFileGetUIntFunction(InformationFstream, UIntElement);
						New8BitElementFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
						Get8BitElement(GetEleOrder(InformationOrder,  midI)) = (unsigned char)GetUIntElement(UIntElement);

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;
						break;
					case 2:
						Element StringElement;
						NewStringFunction(EmptyElement, StringElement);
						WinFileGetStringFunction(InformationFstream, StringElement);
						StringToStreamFunction(StringElement, GetEleOrder(InformationOrder,  midI));

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;

						ReleaseStringFunction(EmptyElement, StringElement);
						break;
					}
				}

				GetUIntElement(UIntElement) = Size;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					GetEleOrder(ParaPair,  0) |= GetEleOrder(InformationOrder,  midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair,  1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

					Offset += sizeof(unsigned int) + GetEleOrder(InformationOrder,  midI).Size;
					ReleaseElementFunction(EmptyElement, GetEleOrder(InformationOrder,  midI));
				}

				CloseFstreamFunction(EmptyElement, InformationFstream);
				ReleaseFstreamFunction(EmptyElement, InformationFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBIILII(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILIIFunction);

		bool CreateIntentionality_SBRIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBRISI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBRISEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBRIII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRIFunction);

		bool CreateIntentionality_SBRISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 58;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 58,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseInformationStruct.txt", 58);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRISIFunction);

		bool CreateIntentionality_SBRISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 62;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 62,
					(char*)"..\\Txt\\SolutionmBootstrap\\BootstrapReleaseInformationSuperIndex.txt", 62);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRISEESIFunction);

		bool CreateIntentionality_SBRIIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRIII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 62;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 62,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseInformationInformation.txt", 62);

				BootstrapFstreamReadInformationInformationFunction(InformationAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBRIIIFunction);

		bool CreateIntentionality_SBRLIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBRLISI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBRLISEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  2),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  0));
			GetUIntElement(UIntElement) = ISIOffset + SBRLIII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  3),  1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRLI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLIFunction);

		bool CreateIntentionality_SBRLISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 62;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 62,
					(char*)"..\\Txt\\SolutionBoostrap\\BootstrapReleaseLogoutInformationStruct.txt", 62);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRLISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLISIFunction);

		bool CreateIntentionality_SBRLISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 66;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 66,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseLogoutInformationSuperIndex.txt", 66);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRLISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLISEESIFunction);

		bool CreateIntentionality_SBRLIIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject,  0),  1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject,  1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 67;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 67,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseLogoutInformationInformation.txt", 67);

				BootstrapFstreamReadInformationInformationFunction(InformationAddress, GetEleOrder(GetEleOrder(IntentionalityObject,  1),  1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBRLIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLIIIFunction);

		bool CreateBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element SuperIndexElement;

			Element DictionariesSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + BootstrapSIID;
			UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

			Element FstreamAddress;
			IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

			Element DictionariesFstream;
			NewFstreamFunction(EmptyElement, DictionariesFstream);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaOrder,  0) |= FstreamAddress;
			GetEleOrder(ParaOrder,  1) |= UIntElement;
			OpenFstreamByParaFunction(ParaOrder, DictionariesFstream);

			Element Dictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Dictionaries,  ISID_Order));

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dictionaries,  ISID_Order),  0));
			GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries,  ISID_Order),  0)) = 1;

			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries,  ISID_Order),  1));

			GetUIntElement(UIntElement) = ISIOffset + BootstrapSIID;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries,  ISID_Order),  2));

			SetIntentionalitySuperIndexDictionariesSuperIndexFunction(DictionariesSuperIndex, Dictionaries);

			Element DictionariesObject;
			NewIntentionalityObjectFunction(EmptyElement, DictionariesObject);

			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
			AddIntentionalityObjectFunction(SuperIndexElement, DictionariesObject);

			Element StreamElement;
			IntentionalitySuperIndexDictionariesToInformationFunction(Dictionaries, StreamElement);

			GetEleOrder(ParaOrder,  0) |= SuperIndexElement;
			GetEleOrder(ParaOrder,  1) |= DictionariesObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaOrder, DictionariesObject);

			FstreamWriteIntentionalityObjectFunction(DictionariesObject, DictionariesFstream);

			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
			ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);
			ZeroElementFunction(EmptyElement, StreamElement);

			CloseFstreamFunction(EmptyElement, DictionariesFstream);
			ReleaseFstreamFunction(EmptyElement, DictionariesFstream);
			ReleaseElementFunction(EmptyElement, FstreamAddress);

			return true;
		}

		Map CreateBootstrapIntentionalitySuperIndexDictionaries(&NullElementSet, &NullElementSet, CreateBootstrapIntentionalitySuperIndexDictionariesFunction);

		bool OpenBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element DictionariesSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + BootstrapSIID;
			UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

			Element FstreamAddress;
			IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			OpenFstreamFunction(FstreamAddress, Fstream);

			Element DictionariesObject;
			FstreamReadIntentionalityObjectFunction(Fstream, DictionariesObject);

			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);

			Element CannedDataSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

			GetEleOrder(ParaOrder,  0) |= CannedDataSuperIndex;
			GetEleOrder(ParaOrder,  1) |= DictionariesObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			Element DictionariesInformation;
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= DictionariesObject;
			ReadIntentionalityObjectFunction(ParaOrder, DictionariesInformation);

			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Range);
			InformationToIntentionalitySuperIndexDictionariesFunction(DictionariesInformation, Range);

			ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);
			ZeroElementFunction(EmptyElement, DictionariesInformation);

			return true;
		}

		Map OpenBootstrapIntentionalitySuperIndexDictionaries(&NullElementSet, &IntentionalitySuperIndexDictionaries, OpenBootstrapIntentionalitySuperIndexDictionariesFunction);
	}

	namespace IntentionalityKnowledge_Test {
		bool CreateSolutionBootstrapKnowledgeFunction(Element& Domain, Element& Range)
		{
			using namespace IntentionalityCreater;

			InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
			InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);

			CreateIntentionality_SBIIAOIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNMIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIAOIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILSEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNMIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILSEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLIIIFunction(EmptyElement, EmptyElement);

			// "自举构建用解决方案"质性类型对象（高区保留码，
			// 名称流经 Range 传入；空则写默认中文名）。
			Element NameString;
			if (NullElementSetTest(Range, NullElementSet)) {
				NewStringFunction(EmptyElement, NameString);
				GetStringElement(NameString) = "自举构建用解决方案";
			}
			else {
				NameString |= Range;
			}
			CreateIntentionality_BootstrapInspireSolutionFunction(EmptyElement, NameString);
			ZeroElementFunction(EmptyElement, NameString);

			CreateBootstrapIntentionalitySuperIndexDictionariesFunction(EmptyElement, EmptyElement);

			ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);
			ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);

			return true;
		}

		Map CreateSolutionBootstrapKnowledge(&NullElementSet, &NullElementSet, CreateSolutionBootstrapKnowledgeFunction);
	}

	namespace Code_Test {
		bool SolutionBootstrapBaseTestFunction(Element& Domain, Element& Range)
		{
			return SolutionMatchBaseTestFunction(Domain, Range);
		}

		Map SolutionBootstrapBaseTest(&NullElementSet, &NullElementSet, SolutionBootstrapBaseTestFunction);
	}
}
