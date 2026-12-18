#include"Service.h"
#include"KBLifecycle_Base.h"
#include <set>
#include <map>
#include <deque>
#include <atomic>
#include <algorithm>
#include <fstream>

#include"Solution/h.cpp/All_Solution.h"
#include"Bootstrap_Base/h.cpp/All_Bootstrap_Base.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Bootstrap_Base/h.cpp/BootstrapIntentionalitySuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"Language/h.cpp/All_Language.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"

#include<Windows.h>
#include<string>
#include<thread>
#include<atomic>
#include<vector>
#include<cstdarg>
#include<exception>
#include<iostream>

// Workshop_Base.dll exports
namespace Q_A { __declspec(dllimport) extern Map WorkshopDebugOutput; }

namespace Q_A {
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

	// 性能指纹专用开关：QA_PERF=1 或 QA_DIAG=1。
	// 与 SvcDiagOn 分开是因为 QA_DIAG 会让每个相位都 fprintf（实测单步从
	// 200ms 涨到 23s，步进会超时），而"量单步各阶段耗时"只需要 [STEPT]/[SCAN]
	// 这两行——单独开它就能在接受的成本内量真账。
	static bool SvcDiagOn();
	static bool SvcPerfOn()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_PERF");
			On = (E != nullptr && E[0] != '0') ? 1 : 0;
			free(E);
			if (!On) On = SvcDiagOn() ? 1 : 0;
		}
		return On != 0;
	}

	// same switch exposed for bare fprintf/fputs sites (the crash.log
	// mirror writes must be gated too - scan functions run every round).
	static bool SvcDiagOn()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t EL = 0;
			_dupenv_s(&E, &EL, "QA_DIAG");
			On = (E != nullptr && E[0] != '0') ? 1 : 0;
			if (E) free(E);
		}
		return On != 0;
	}

	// [SEM] diag mirror: stderr + svc_engine_crash.log append (web-spawned
	// daemon drops stderr via stdio:'ignore').
		static void SvcSemLog(const char* Fmt, ...);
	// 信号量键项播种：SemK 为 Common 参数，PD 构造按【键值】（=任务键字节）
	// 在 0xFF00 语境取项；项缺失时释放节点构造抛异常（重试耗尽 -> 僵尸
	// Wait，信号量永不释放）。此处幂等确保项存在：键=值=任务键字节。
	static void SeedInspireSemKeyItem(Element& Env, Element& KeyEl)
	{
		using namespace EES_Base_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr || KeyEl.Size == 0) return;
		Element& EES = GetEleOrder(Env, 0);
		if (NullElementSetTest(EES, NullElementSet)) return;
		Element CU, CtxSI;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = 0xFF00;
		UIntToSuperIndexFunction(CU, CtxSI);
		ReleaseElementFunction(EmptyElement, CU);
		bool Have = false;
		try {
			Element PD0, PU0, PV, KC0;
			NewUIntElementFunction(EmptyElement, PU0);
			GetUIntElement(PU0) = 3;
			UIntNewElementOrderFunction(PU0, PD0);
			ReleaseElementFunction(EmptyElement, PU0);
			DeepCopyElementFunction(KeyEl, KC0);
			GetEleOrder(PD0, 0) |= CtxSI;
			GetEleOrder(PD0, 1) |= KC0;
			GetEleOrder(PD0, 2) |= EES;
			try { Have = ReadElementEnvironmentSearcherFunction(PD0, PV) &&
				PV.KeySpace != nullptr && PV.Size > 0; }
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
				Element Pair3, KC1;
				NewOrderedPairFunction(EmptyElement, Pair3);
				DeepCopyElementFunction(KeyEl, KC1);
				GetEleOrder(Pair3, 0) |= CtxSI;
				GetEleOrder(Pair3, 1) |= KC1;
				bool Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				if (!Logged) {
					Element UIntEl, SubPrm, SubEle, LoginOrd;
					NewUIntElementFunction(EmptyElement, UIntEl);
					NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubPrm);
					NewSuperIndexSubEESFunction(SubPrm, SubEle);
					GetUIntElement(UIntEl) = 3;
					UIntNewElementOrderFunction(UIntEl, LoginOrd);
					GetEleOrder(LoginOrd, SubEESSuperIndex) |= CtxSI;
					GetEleOrder(LoginOrd, SubEESEle) &= SubEle;
					LoginSuperIndexSubEESMapSetFunction(EmptyElement,
						GetEleOrder(LoginOrd, SubEESMap));
					LoginSubEESEESFunction(LoginOrd, EES);
					ZeroElementFunction(EmptyElement,
						GetEleOrder(LoginOrd, SubEESSuperIndex));
					ReleaseElementFunction(EmptyElement, LoginOrd);
					ReleaseElementFunction(EmptyElement, UIntEl);
					Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				}
				if (true) {
					Element PutDom, PU2, KC2, ValC;
					NewUIntElementFunction(EmptyElement, PU2);
					GetUIntElement(PU2) = 3;
					UIntNewElementOrderFunction(PU2, PutDom);
					ReleaseElementFunction(EmptyElement, PU2);
					DeepCopyElementFunction(KeyEl, KC2);
					GetEleOrder(PutDom, 0) |= CtxSI;
					GetEleOrder(PutDom, 1) |= KC2;
					DeepCopyElementFunction(KeyEl, ValC);
					GetEleOrder(PutDom, 2) &= ValC;
					PutElementEnvironmentSearcherFunction(PutDom, EES);
					Have = true;
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
					ReleaseElementFunction(EmptyElement, PutDom);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 1));
				ReleaseElementFunction(EmptyElement, Pair3);
			}
			catch (...) { Have = false; }
		}
		ReleaseElementFunction(EmptyElement, CtxSI);
		if (!Have) {
			SvcSemLog("[SEM] seed-miss sz=%u" "\n", KeyEl.Size);
		}
	}


	// SemRel<Key> 槽播种：.pi 里 `SemRel<Key> String SemRel<Key> Unlimited Login`
	// 是链尾 BootstrapSemRelease 的【Range 槽】。Login 型在沙盒没有登录阶段
	// 物化，而 PD 构造对 Domain/Range 叶子一律 Get-first——空项直接抛异常，
	// 节点回退 Tractable 后每轮重试（[PDM] construct-throw-element 实证 203
	// 次/单次任务），业务图永不排空， finished 永不闩停。
	// 按【名字=值】幂等播种同名占位项即可：该槽是纯输出槽，
	// 释放语义实际走 Domain 的 SemK<Key>，占位值不参与判定。
	static void SeedInspireSemRelItem(Element& Env, Element& KeyEl)
	{
		if (NullElementSetTest(KeyEl, NullElementSet) ||
			KeyEl.KeySpace == nullptr || KeyEl.Size == 0) return;
		try {
			std::string Key(KeyEl.KeySpace, KeyEl.Size);
			while (!Key.empty() && Key.back() == 0) Key.pop_back();
			if (Key.empty()) return;
			Element RelStr, RelStream;
			NewStringFunction(EmptyElement, RelStr);
			GetStringElement(RelStr) = "SemRel" + Key;
			StringToStreamFunction(RelStr, RelStream);
			SeedInspireSemKeyItem(Env, RelStream);
			ReleaseElementFunction(EmptyElement, RelStream);
			ReleaseElementFunction(EmptyElement, RelStr);
		}
		catch (...) {}
	}

	static void SvcSemLog(const char* Fmt, ...)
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
	bool SvcEngineDrivenFlag();
	bool ServiceSandboxChainFlowFunction(Element& Domain, Element& Range);

	namespace ServiceEngine {

		using namespace SolutionLanguageExplainManager_Struct;

		// Compile .lan/.pi into an SLM (same sequence as the Q_A_Start loader).
		inline bool CompileSolutionSLM(const char* LanPath, const char* PiPath, Element& SLM)
		{
			Element Address, FstreamElement;
			NewFstreamFunction(EmptyElement, FstreamElement);

			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);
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
			if (SvcDiagOn()) {
				fprintf(stderr, "[MAT] step=pi begin%c", 10);
				fflush(stderr);
			}
			FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
			if (SvcDiagOn()) {
				fprintf(stderr, "[MAT] step=pi done%c", 10);
				fflush(stderr);
			}
			CloseFstreamFunction(EmptyElement, FstreamElement);
			ReleaseElementFunction(EmptyElement, Address);

			ReleaseStringFunction(EmptyElement, StringElement);
			ReleaseFstreamFunction(EmptyElement, FstreamElement);

			// 编译期三段里任意一段抛错，外面只看到 Element{Size=0}，无法分辨。
			// 这里按步骤留指纹：先打"走到登录字典"，再打"登录字典完成"，
			// 中间缺失即定位到该段。
			if (SvcDiagOn()) {
				fprintf(stderr, "[MAT] step=logindict begin%c", 10);
				fflush(stderr);
			}
			SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, SLM);
			if (SvcDiagOn()) {
				fprintf(stderr, "[MAT] step=logindict done%c", 10);
				fflush(stderr);
			}
			return true;
		}
	}

	// Redirect every context referenced by the SLM parameter dictionaries to the
	// bootstrap inspire context (SI=0xFF00). This is what makes .pi bindings like
	// "Engine SuperIndex 2" resolve inside the dedicated inspire context instead of
	// the kernel context. Mirrors BootstrapFillInspireContextDictionaries.
	static void FillInspireContextDictionaries(Element& ParameterDictionaries,
		Element& Dictionaries)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;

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
			ParameterDictionaries, SLPD_Parameter), SLPD_PageSize));
		unsigned int PDEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			ParameterDictionaries, SLPD_Parameter), SLPD_End));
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
			GetEleOrder(ParaPair, 0) |= ContextInformation;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				continue;
			}
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			Element Copy;
			CopyElementFunction(InspireContextSI, Copy);
			GetEleOrder(ParaOrder, 1) &= Copy;
			PutSolutionLanguageContextDictionariesFunction(ParaOrder, Dictionaries);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
		}

		ReleaseElementFunction(EmptyElement, InspireContextSI);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);
	}

		template<typename F> static void DbgDictEach(Element& BSDM, F&& Fn);
	static bool DbgFetchBSDM(Element& Env, Element& BSDM);
	extern Element* SvcUiDataEnvP;
	bool SvcAutoRegisterRouteKey(Element& Env, const std::string& Nm);
	static std::set<std::string>& SvcAutoRouteSubScannedSet();
	static std::set<std::string>& SvcAutoRouteBranchScannedSet();
	void SvcRetireDbgRouteKey(Element& Env, const std::string& K);
	bool SvcSandboxPopulateBranchFilters(Element& Env);
	static bool MaterializeSandboxSLM(unsigned int ArchiveSI,
		const std::string& Name, Element& SLM);
	// libEntry/libOffset 默认 Math 库（66055 / 0），
	// 保持原有调用行为不变；归档场景可传入目标库参数。
	static bool SvcArchiveAttachBlock(Element& Env,
		unsigned int libEntry = 66055, unsigned int libOffset = 0);
static bool DbgCatchScanGuarded(Element& Engine, Element& Routes,
		Element& CatchOrder, bool& Ok);

	// Debug-loop pending catch: unlike BootstrapCatchInspire (which first
	// requires a BSDM solution match), DbgRoutes itself is authoritative here.
	// Scan the Pending chain and emit BCR items only for nodes whose
	// MapInformation equals a registered route name.
	static bool DbgCatchKeyedPendingFunction(Element& Domain, Element& Range)
	{
		if (SvcDiagOn()) {
			fprintf(stderr, "[CATCHE] domsz=%u%c", (unsigned)GetEleOrderSize(Domain), 10);
			fflush(stderr);
		}
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace BootstrapCatchResult_Struct;

		if (SvcDiagOn()) {
			unsigned int DomSzP = GetEleOrderSize(Domain);
			int EngOkP = DomSzP > 0 &&
				KRSPollingDrivenZeroTest(GetEleOrder(Domain, 0), KRSPollingDrivenZero) ? 1 : 0;
			FILE* EF = nullptr; fopen_s(&EF, "svc_engine_crash.log", "a");
			if (EF) { fprintf(EF, "[SCN] entry domsz=%u eng-ok=%d%c", DomSzP, EngOkP, 10); fclose(EF); }
			SvcDiagF("[SCN] entry domsz=%u eng-ok=%d%c", DomSzP, EngOkP, 10);
		{ Element& RT_ = GetEleOrder(Domain, 1); fprintf(stderr, "[SCN2] domsz=%u r1ks=%p r1sz=%zu r1n=%u ordtest=%d%c", (unsigned)GetEleOrderSize(Domain), (void*)RT_.KeySpace, RT_.Size, (unsigned)GetEleOrderSize(RT_), (int)ElementOrderSetTest(RT_, ElementOrderSet), 10); fflush(stderr); }
			fflush(stderr);
		}
		// KRSPollingDrivenZeroTest 只看 Size%%sizeof(Element)，空元素（Size=0）也能通过。
		// 此前因此把一个 KeySpace 为空的 Engine 放行，
		// 随后 GetEleOrder(Engine, KRSPDZ_QuestionMap) 就是 nullptr+偏移，
		// 整段扫描被 SEH 接住，捕获链因此恒为空。
		if (GetEleOrderSize(Domain) < 2 ||
		    GetEleOrder(Domain, 0).KeySpace == nullptr ||
		    !KRSPollingDrivenZeroTest(GetEleOrder(Domain, 0), KRSPollingDrivenZero)) {
			// 早退原因常开指纹：捕获链停摆时最容易被忽略的一种是
			// "传进来的 Engine 引用已不合法"（语境项被改写/释放），
			// 此时函数立刻返回空表，下游 SRD/BK 只看到 bcr-in sz=0。
			fprintf(stderr, "[CATCH] bad-domain domsz=%u eng-ok=%d engsz=%zu engks=%p rtssz=%zu rtsks=%p%c",
				GetEleOrderSize(Domain),
				(int)(GetEleOrderSize(Domain) > 0 &&
					KRSPollingDrivenZeroTest(GetEleOrder(Domain, 0), KRSPollingDrivenZero)),
				GetEleOrderSize(Domain) > 0 ? GetEleOrder(Domain, 0).Size : 0u,
				GetEleOrderSize(Domain) > 0 ? (void*)GetEleOrder(Domain, 0).KeySpace : nullptr,
				GetEleOrderSize(Domain) > 1 ? GetEleOrder(Domain, 1).Size : 0u,
				GetEleOrderSize(Domain) > 1 ? (void*)GetEleOrder(Domain, 1).KeySpace : nullptr,
				10);
			fflush(stderr);
			Element EmptyU;
			NewUIntElementFunction(EmptyElement, EmptyU);
			GetUIntElement(EmptyU) = 0;
			UIntNewElementOrderFunction(EmptyU, Range);
			ReleaseElementFunction(EmptyElement, EmptyU);
			return true;
		}
		Element& Engine = GetEleOrder(Domain, 0);
		Element& Routes = GetEleOrder(Domain, 1);
		Element CatchOrder;
		bool ScanOk = false;
		unsigned long long TCatch0 = GetTickCount64();
		DbgCatchScanGuarded(Engine, Routes, CatchOrder, ScanOk);
		if (SvcDiagOn()) {
			unsigned long long TCatchMs = GetTickCount64() - TCatch0;
			if (TCatchMs >= 3ull) {
				unsigned int RN2 = ElementOrderSetTest(Routes, ElementOrderSet) ?
					GetEleOrderSize(Routes) : 0;
				fprintf(stderr, "[CATCHT] scan=%llums routes=%u items=%u%c", TCatchMs, RN2,
					ElementOrderSetTest(CatchOrder, ElementOrderSet) ?
						GetEleOrderSize(CatchOrder) : 0, 10);
				fflush(stderr);
			}
		}
		if (SvcDiagOn()) {
			fprintf(stderr, "[CATCH] reached gen=%u%c",
				ElementOrderSetTest(CatchOrder, ElementOrderSet) ?
					(unsigned int)GetEleOrderSize(CatchOrder) : 0u, 10);
			fflush(stderr);
		}
		if (NullElementSetTest(CatchOrder, NullElementSet)) {
			// A 0-size order is physically a null element here
			// (KeySpace=null) - writing it back bricks the BCR
			// mailbox (every later Get throws). Emit a pair of
			// null children instead: valid order, null items
			// are skipped by BK/SRD item tests.
			NewOrderedPairFunction(EmptyElement, CatchOrder);
		}
		if (SvcDiagOn()) {
			// 逐项描述符：区分扫描产出即坏与上下文传递坏。
			try {
				unsigned int IZN = ElementOrderSetTest(CatchOrder, ElementOrderSet) ?
					GetEleOrderSize(CatchOrder) : 0;
				for (unsigned int IZI = 0; IZI < IZN; IZI++) {
					Element& IZE = GetEleOrder(CatchOrder, IZI);
					fprintf(stderr, "[BCR] item i=%u ks=%p sz=%u\n", IZI,
						(void*)IZE.KeySpace, (unsigned)IZE.Size);
				}
				fflush(stderr);
			}
			catch (...) {}
			fprintf(stderr, "[BCR] catch-range itemsz=%zu scanok=%d\n",
				ElementOrderSetTest(CatchOrder, ElementOrderSet) ?
					GetEleOrderSize(CatchOrder) : 0xFFFFFFFFu, (int)ScanOk);
			fflush(stderr);
		}
		// 零命中不覆盖：本代扫描没找到任何可捕获占位时保留上一代写入的
		// BCR 内容。否则"两个 null 垫底"的空结果会把刚命中、尚未被 BK
		// 消费的项抹掉——实测表现是 [BCR] pending=N 与 [RTD] bcr-in sz=2
		// 交替出现、BK 永远看不到命中项，链在占位处静止（Query 命中后
		// 一直不建子链）。重复消费是安全的：BK 认领（SettleCatchItem）
		// 失败即跳过，不会重复替换同一节点。
		bool AnyHit = false;
		if (ElementOrderSetTest(CatchOrder, ElementOrderSet)) {
			for (unsigned int HI = 2; HI < GetEleOrderSize(CatchOrder); HI++) {
				if (!NullElementSetTest(GetEleOrder(CatchOrder, HI), NullElementSet)) {
					AnyHit = true;
					break;
				}
			}
		}
		if (SvcDiagOn()) {
			fprintf(stderr, "[CATCH] anyhit=%d rks=%p rsz=%u gen=%u%c", AnyHit?1:0,
				(void*)Range.KeySpace, Range.Size,
				ElementOrderSetTest(CatchOrder, ElementOrderSet) ?
					(unsigned int)GetEleOrderSize(CatchOrder) : 0u, 10);
			fflush(stderr);
		}
		if (AnyHit) {
			// 交付形状必须"稳定"：下游（BootstrapConstructSolution /
			// ServiceRouteDomain / BootstrapBuildKeyedSolution）在派单时
			// 按值绑定 BCR 槽——BCR 每轮 move 一个新 KeySpace 的话，它们
			// 读到的是上一轮的旧表：pack=2 而 [RTD] bcr-in sz=1、
			// BK 的 item addr 指着已被消费的旧节点（[BK] it=0 null-node a=23），
			// 于是新占位永远建不出来，链看起来"卡在某个占位一动不动"。
			// 这里给 BCR 槽一个固定容量的 KeySpace（首次分配后不再变），
			// 每轮就地写槽位，下游拿到的指针长期有效且内容实时。
			const unsigned int BcrCap = 8;
			if (Range.KeySpace == nullptr || Range.Size < BcrCap * sizeof(Element)) {
				Element CapU;
				NewUIntElementFunction(EmptyElement, CapU);
				GetUIntElement(CapU) = BcrCap;
				ZeroElementFunction(EmptyElement, Range);
				UIntNewElementOrderFunction(CapU, Range);
				ReleaseElementFunction(EmptyElement, CapU);
			}
			for (unsigned int CI = 0; CI < BcrCap; CI++) {
				ZeroElementFunction(EmptyElement, GetEleOrder(Range, CI));
			}
			unsigned int PW = 0;
			for (unsigned int HN = 0; HN < GetEleOrderSize(CatchOrder) && PW < BcrCap; HN++) {
				Element& HS = GetEleOrder(CatchOrder, HN);
				if (NullElementSetTest(HS, NullElementSet)) continue;
				GetEleOrder(Range, PW++) &= HS;   // move：项的所有权搬进固定槽
			}
			ZeroElementFunction(EmptyElement, CatchOrder);
			if (SvcDiagOn()) {
				fprintf(stderr, "[BCR] pack hits=%u out=%u ks=%p%c", PW,
					ElementOrderSetTest(Range, ElementOrderSet) ?
						GetEleOrderSize(Range) : 0,
					(void*)Range.KeySpace, 10);
				fflush(stderr);
			}
		}
		else if (Range.KeySpace == nullptr) {
			// 首次且零命中：给下游一个形状合法、容量固定的空捕获表。
			Element CapU;
			NewUIntElementFunction(EmptyElement, CapU);
			GetUIntElement(CapU) = 8;
			UIntNewElementOrderFunction(CapU, Range);
			ReleaseElementFunction(EmptyElement, CapU);
			for (unsigned int CI = 0; CI < GetEleOrderSize(Range); CI++) {
				ZeroElementFunction(EmptyElement, GetEleOrder(Range, CI));
			}
			ZeroElementFunction(EmptyElement, CatchOrder);
		}
		else {
			// 保留前先校验：anchor 必须仍在挂起链上且仍是可替换占位状态
			// 才算"待消费的有效捕获"。陈旧项（节点已被替换/移除，例如捕获
			// 链自己的首节点 a=0 以 0x103 残留在挂起链）保留下来只会让 BK
			// 每轮重试一个死项（[BK] nomatch a=0 mi=DbgCatchKeyedPending
			// 实证：每轮刷屏且拖慢每一步）。校验不过即清空整份旧表——
			// 但**保持 KeySpace 不变**（换指针会让下游重新落后一轮）。
			bool Keep = false;
			try {
				using namespace KRSPollingDrivenZero_Struct;
				using namespace QuestionFlowMap_Struct;
				using namespace QuestionNode_Struct;
				using namespace BootstrapCatchResult_Struct;
				// 表里只剩有效项，所以从第 0 项开始校验；
				// 旧的 ">2 / 从 2 起" 口径会让压缩后的单表永远判成陈旧而丢弃。
				if (ElementOrderSetTest(Range, ElementOrderSet) &&
					GetEleOrderSize(Range) >= 1) {
					Element& RQ = GetEleOrder(Engine, KRSPDZ_QuestionMap);
					Element P3, N3;
					NewOrderedPairFunction(EmptyElement, P3);
					for (unsigned int RI = 0; RI < GetEleOrderSize(Range); RI++) {
						Element& It3 = GetEleOrder(Range, RI);
						if (NullElementSetTest(It3, NullElementSet)) continue;
						GetEleOrder(P3, 0) |= GetEleOrder(It3, BCR_NodeAddress);
						GetEleOrder(P3, 1) |= RQ;
						ZeroElementFunction(EmptyElement, N3);
						bool Got3 = false;
						try { ReadQuestionFlowMapFunction(P3, N3); Got3 = true; }
						catch (...) { Got3 = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(P3, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(P3, 1));
						if (Got3 && !NullElementSetTest(N3, NullElementSet)) {
							unsigned int S3 = 0;
							try {
								S3 = GetUIntElement(GetEleOrder(N3, MapActiveState));
							}
							catch (...) { S3 = 0; }
							// 判据同上：按 Inspire 位 + 未结算，而不是
							// 固定状态码。占位此刻可能停在 0x102/0x105
							// 等基础态上，等号比较会把**刚命中**的项判成
							// "陈旧"并清空整份表——下游于是永远看到
							// 空 BCR，而捕获链明明已经命中了。
							unsigned int B3 = S3 & 0x7u;
							bool Set3 = (B3 == 1u) || (B3 == 6u) || (B3 == 0u);
							if ((S3 & 0x100u) != 0 && !Set3) Keep = true;
						}
						ZeroElementFunction(EmptyElement, N3);
						if (Keep) break;
					}
					ZeroElementFunction(EmptyElement, P3);
				}
			}
			catch (...) { Keep = false; }
			if (!Keep && Range.KeySpace != nullptr) {
				for (unsigned int CI = 0; CI < GetEleOrderSize(Range); CI++) {
					ZeroElementFunction(EmptyElement, GetEleOrder(Range, CI));
				}
			}
			ZeroElementFunction(EmptyElement, CatchOrder);
		}
		return true;
	}

	// Scan inner body kept object-clean: an AV here (e.g. a pending node
	// freed by a concurrent replace) is reported to the guarded wrapper
	// as ScanOk=false instead of crashing the node thread.
	// Forward decl: defined near the Map helpers further down; used by the catch-scan diagnostics above it.
	static std::string CalcStreamStr(Element& E);

	// "两路都未命中"的累计计数（诊断用）：出现即表示有占位既不在路由表、
	// 也不在当前 BSDM 字典里。attach=0 的会话里这通常意味着档案字典没挂，
	// Math 原生算子（UIntLE 等）因而查不到——包内实测链会停在某一层
	// （[PRE] miss key=UIntLE → [CATCH] nomatch a=16）。
	static unsigned int gDbgCatchNomatchCount = 0;

	static bool DbgCatchScanCore(Element& Engine, Element& Routes,
		Element& CatchOrder)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace BootstrapCatchResult_Struct;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& QFMap = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		Element Addr, Next, Pair, Node, BoolE, Item, ItemN;
		NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;
		NewUIntElementFunction(EmptyElement, Next);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewBoolElementFunction(EmptyElement, BoolE);
		NewUIntElementFunction(EmptyElement, ItemN);
		if (SvcDiagOn()) {
			unsigned int RN = ElementOrderSetTest(Routes, ElementOrderSet) ?
				GetEleOrderSize(Routes) : 0;
			char RB[256]; unsigned int RP = 0;
			RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP, "[SCN] routes n=%u:", RN);
			for (unsigned int R = 0; R < RN && RP < sizeof(RB) - 30; R++) {
				Element& RE = GetEleOrder(Routes, R);
				if (ElementOrderSetTest(RE, ElementOrderSet) &&
					GetEleOrderSize(RE) > 0) {
					Element& NM = GetEleOrder(RE, 0);
					RB[RP++] = 32;
					if (NM.KeySpace != nullptr)
						for (unsigned int bi = 0; bi < NM.Size && bi < 24 && RP < sizeof(RB) - 2; bi++)
							RB[RP++] = (NM.KeySpace[bi] >= 32 && NM.KeySpace[bi] < 127) ?
								NM.KeySpace[bi] : '?';
				}
			}
			RB[RP++] = 10; RB[RP] = 0;
			FILE* RF = nullptr; fopen_s(&RF, "svc_engine_crash.log", "a");
			if (RF) { fputs(RB, RF); fclose(RF); }
			fputs(RB, stderr); fflush(stderr);
		}
		// CatchOrder 必须在扫描前就有有效键空间：空序在本框架里物理上等于
		// null 元素（KeySpace=null），对 null 序 Push 会静默丢弃——首次扫描
		// 捕获到的 BCR 项全部丢失，BK 只能看到兜底的两个 null 项
		// （[BCR] push a=N ordks=0 + [BK] it=0/1 null-item 实证）。
		// 用一对 null 子元素垫底：BK/SRD 的项测试会跳过它们。
		if (NullElementSetTest(CatchOrder, NullElementSet)) {
			NewOrderedPairFunction(EmptyElement, CatchOrder);
		}
		// 三条链都要扫：帖子（Pending|Inspire = 0x103）落在挂起链，
		// 图2 里声明 Untractable 的可替换占位落在**不可执行链**上
		// （0x104 = Untractable|Inspire），而被 BackPush 晋升过的占位
		// 会变成 **Tractable|Inspire（0x102）落到可执行链**上。
		//
		// 只扫前两条链时，晋升过的占位永远不被捕获：实测
		// `[BL] trhead a=8 st=0x102 mi=ParadigmArithStep` 就是这种形态，
		// 捕获器只看到 `[CATCH] anyhit=0 rsz=4`，整条构建链停在这里。
		// 第三条链的扫描条件是"必须带 Inspire 位"，普通业务 Tractable
		// 节点由下面的 `IsInspire` 判定挡掉，不会误捕。
		bool NeedRescanPending = false;
		std::set<unsigned int> SeenWalkAddrs;
		for (unsigned int ChainPass = 0; ChainPass < 4; ChainPass++) {
			if (ChainPass == 3 && !NeedRescanPending) break;
			unsigned int ChainSel = (ChainPass == 3) ? 0u : ChainPass;
			if (ChainSel == 0) FirstPendingQuestionFlowMapFunction(QFMap, Addr);
			else if (ChainSel == 1) FirstUntractableQuestionFlowMapFunction(QFMap, Addr);
			else FirstTractableQuestionFlowMapFunction(QFMap, Addr);
			unsigned int ChainWalk = 0;
		while (GetUIntElement(Addr) != UINT_MAX) {
			if (ChainWalk++ > 8192) break;
			GetEleOrder(Pair, 0) |= Addr;
			GetEleOrder(Pair, 1) |= QFMap;
			NextQuestionFlowMapAddressFunction(Pair, Next);
			if (!SeenWalkAddrs.insert(GetUIntElement(Addr)).second) {
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				GetUIntElement(Addr) = GetUIntElement(Next);
				continue;
			}
			ZeroElementFunction(EmptyElement, Node);
			// ★ 读失败时 **绝不能** 再 ZeroElementFunction(Node)：
			// ReadQuestionFlowMapFunction 抛出的正是 Q_A::Element 异常对象，
			// 它按返回值语义把异常临时对象绑到 Node 上，此刻 Node 持有的
			// 是一块由异常机制掌管的缓冲。再 Zero 一次 = 二次释放，
			// 随即整条 daemon 在扫描里踩到 0xFFFFFFFFFFFFFFFF 并退出
			// （实证 [MF] bad-free kind=DOUBLE-FREE(ours) n=12，
			// 栈 DbgCatchScanCore+0x9E5 连 4 帧，[GV] av=addr=FFFFFFFFFFFFFFFF）。
			// 正确做法：指针悬空就把 Node 描述符整体抹成 null（不释放），
			// 让后面所有 NullElementSetTest / GetEleOrder 走空元素分支。
			try { ReadQuestionFlowMapFunction(Pair, Node); }
			catch (...) { Node.KeySpace = nullptr; Node.Size = 0; }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			// 读失败（Node 已抹成 null）若继续往下走，命中判定会走
			// "EmptyElementSetTest 出真" 的捕获路径，把一条读不到的地址
			// 当占位抛出去；宁可跳过这一项，下一轮再读。
			if (Node.KeySpace == nullptr) {
				ZeroElementFunction(EmptyElement, Node);
				GetUIntElement(Addr) = GetUIntElement(Next);
				continue;
			}
			if (SvcDiagOn()) {
				char PB[96]; unsigned int PP = 0;
				PP += (unsigned int)sprintf_s(PB + PP, sizeof(PB) - PP, "[SCN] %s=%u mi=",
					ChainSel == 0 ? "pend" : "untra", GetUIntElement(Addr));
				if (!NullElementSetTest(Node, NullElementSet)) {
					Element& MIE = GetEleOrder(Node, MapInformation);
					if (MIE.KeySpace != nullptr)
						for (unsigned int bi = 0; bi < MIE.Size && bi < 32 && PP < sizeof(PB) - 2; bi++)
							PB[PP++] = (MIE.KeySpace[bi] >= 32 && MIE.KeySpace[bi] < 127) ?
								MIE.KeySpace[bi] : '?';
				}
				PB[PP++] = 10; PB[PP] = 0;
				FILE* NF = nullptr; fopen_s(&NF, "svc_engine_crash.log", "a");
				if (NF) { fputs(PB, NF); fclose(NF); }
				fputs(PB, stderr); fflush(stderr);
			}
			bool Hit = false;
			// Only consume posted placeholders (QN_Inspire|0x100).
			// Deployed solution nodes in plain Pending state (graph-1
			// entry / chain re-entry) belong to the pending-phase
			// expand path - catching them rebuilds the same task key
			// in an endless capture-replace loop.
			if (!NullElementSetTest(Node, NullElementSet)) {
				bool IsInspire = false;
				try {
					unsigned int RSt = GetUIntElement(GetEleOrder(Node, MapActiveState));
					unsigned int K = RSt & 0x107;
					// 判据按「带 Inspire 位」而不是固定几个状态码：占位会在
					// 晋升/派单/结算各相里换基础态（0x102 Tractable|Inspire、
					// 0x105 Wait|Inspire …），等号比较会漏掉它们，
					// 表现为"节点执行了、成功了，替换链却什么都不发生"。
					// Inspire 本身就表示"等人来替换"；只有已结算
					// (Processed/Success/Zero) 的才不该再捕获——那些走下面
					// 的 reap 分支。
					unsigned int Base = RSt & 0x7;
					bool Settled = (Base == QN_Processed) || (Base == QN_Success) ||
						(Base == QN_Zero);
					IsInspire = (K & QN_Inspire) != 0 && !Settled;
					// 纯 Pending 的**方案名占位**也要捕获。
					// 图2 首节点被工厂保留为 Pending（不加 Inspire 位），
					// 它是"等人来替换成子方案"的占位，但 `IsInspire`
					// 判据只认 0x100 位，于是它被 AllotPD 当普通工作节点
					// 派单、PD 构造必然失败（域里没有那个算子），
					// 每轮 `[PDMX] seh code=0xE06D7363` / `0xC0000005`，
					// 节点停在 `st=0x5` 且 MI 仍是方案名
					// （实测 `[BL] trhead a=0 st=0x5 mi=MathUIntAdd`）。
					// 判据：基础态是 Pending 且 MI 能在路由表里解析出方案。
					// `Pending` 与 `Wait` 两态都要认：占位被 AllotPD 派单一次
					// 就会变成 `Wait`（本意是等 PD 构造），构造失败后停在
					// `0x5`，此后再也回不到 Pending。若只认 Pending，
					// 它就永远既不被捕获、也构造不出来
					// （实测 `[BL] trhead a=0 st=0x5 mi=MathUIntAdd`
					//  在整场运行里重复几十次，MI 始终是方案名）。
					if (!IsInspire && !Settled &&
						((K & 0x7) == QN_Pending || (K & 0x7) == QN_Wait)) {
						try {
							std::string MIs = CalcStreamStr(GetEleOrder(Node, MapInformation));
							while (!MIs.empty() && (MIs.back() == 0 || MIs.back() == 10))
								MIs.pop_back();
							extern bool SvcAutoRouteKeyKnown(const std::string&);
							if (!MIs.empty() && SvcAutoRouteKeyKnown(MIs)) IsInspire = true;
						}
						catch (...) {}
					}
				}
				catch (...) { IsInspire = false; }
				if (!IsInspire) {
					// Always-on low-volume: a posted key that sits on the pending
					// chain in a NON-inspire state is the "delivered but never
					// captured" case -- print it once per address so the loss is
					// attributable instead of silent.
					{
						static std::set<unsigned int> SkipSeen;
						unsigned int SA = GetUIntElement(Addr);
						if (SkipSeen.size() < 256 && SkipSeen.insert(SA).second) {
							std::string SK;
							unsigned int SR = 0;
							try { SK = CalcStreamStr(GetEleOrder(Node, MapInformation)); } catch (...) {}
							try { SR = GetUIntElement(GetEleOrder(Node, MapActiveState)); } catch (...) {}
							// `raw` 必须是**未加工**的状态值：0x100 位是
							// Inspire，削掉它（例如 `& 0x7`）会让所有投递占位
							// 与"已部署的普通 Pending 节点"同形，
							// "[CATCH] skip raw=0x2" 这类读数就再也分不清
							// "没抛出去" 与 "抛了但被归一化"。
							fprintf(stderr, "[CATCH] skip a=%u raw=0x%X chain=%u k=0x%X key=%s%c",
								SA, SR, ChainSel, SR & 0x107, SK.c_str(), 10);
							fflush(stderr);
						}
					}
					// Reap leaked placeholders: raw 0x101 is
					// Processed|Inspire -- the post WAS consumed but RemoveNode
					// never unlinked it, so it sits on the pending chain forever
					// occupying a slot and confusing later slot-ownership checks.
					// Detach it here (the scan holds the QFM lock); plain Pending
					// (0x102/0x2) entries are deployed graph-1 entry nodes and
					// must stay untouched.
					bool Reap = false;
					try {
						unsigned int RR = GetUIntElement(
							GetEleOrder(Node, MapActiveState));
						Reap = ((RR & 0x107) == 0x101);
					}
					catch (...) { Reap = false; }
					if (Reap) {
						unsigned int RA = GetUIntElement(Addr);
						try {
							Element RU;
							NewUIntElementFunction(EmptyElement, RU);
							GetUIntElement(RU) = RA;
							bool ROk = RemoveQuestionFlowMapNodeFunction(RU, QFMap);
							fprintf(stderr, "[CATCH] reap a=%u ok=%d", RA, (int)ROk);
							fputc(10, stderr); fflush(stderr);
							ReleaseElementFunction(EmptyElement, RU);
						}
						catch (...) {}
					}
					ZeroElementFunction(EmptyElement, Node);
					GetUIntElement(Addr) = GetUIntElement(Next);
					continue;
				}
			}
			// 图内启发节点前驱门控：带 AntecedentQuestionOrder 的启发节点须等图内前驱全部落定
			// （Processed/Success/Zero/死槽）才可捕获——前驱 CopyElement 尚未把共享项写入时提前抛出，
			// 子链读到的是 Login 初值键叶（SI 引用叶传播）。投递占位符无前驱，直接放行。
			if (!NullElementSetTest(Node, NullElementSet) &&
				ElementOrderSetTest(GetEleOrder(Node, AntecedentQuestionOrder), ElementOrderSet)) {
				Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
				bool AnteDone = true;
				for (unsigned int AI = 0; AI + 1 < GetEleOrderSize(AnteOrd); AI += 2) {
					Element& AE = GetEleOrder(AnteOrd, AI);
					if (NullElementSetTest(AE, NullElementSet)) {
						continue;
					}
					extern bool PdZIsConsumed(unsigned int Addr);
					if (AE.KeySpace != nullptr && AE.Size == sizeof(unsigned int) &&
						PdZIsConsumed(GetUIntElement(AE))) {
						continue;
					}
					Element ANode;
					ZeroElementFunction(EmptyElement, ANode);
					GetEleOrder(Pair, 0) |= AE;
					GetEleOrder(Pair, 1) |= QFMap;
					try { ReadQuestionFlowMapFunction(Pair, ANode); }
					catch (...) { ZeroElementFunction(EmptyElement, ANode); }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					if (NullElementSetTest(ANode, NullElementSet)) {
						continue;
					}
					unsigned int RawASt = 0;
					try {
						RawASt = GetUIntElement(GetEleOrder(ANode, MapActiveState));
					}
					catch (...) { RawASt = QN_Zero; }
					unsigned int ASt = RawASt & 0x7;
					ZeroElementFunction(EmptyElement, ANode);
					// 0x200u 表示前驱虽已打上 0x101 墓碑，但尚未经 SolutionReplace 将本节点前驱重连到子图 P 边界，不能提前放行后继启发。
					if ((RawASt & 0x200u) != 0 ||
						(ASt != QN_Processed && ASt != QN_Success && ASt != QN_Zero)) {
						// 常开指纹：被哪个前驱挡住、该前驱处于什么状态。
						// 没有这一条，"占位不动"只能靠猜（捕获命中与门控
						// 早退都不打日志，两者外观完全一样）。
						{
							char BMB[40] = { 0 }, AMB[40] = { 0 };
							try {
								Element& BM = GetEleOrder(Node, MapInformation);
								if (BM.KeySpace != nullptr && BM.Size > 0)
									memcpy(BMB, BM.KeySpace, BM.Size < 39 ? BM.Size : 39);
							} catch (...) {}
							try {
								GetEleOrder(Pair, 0) |= AE;
								GetEleOrder(Pair, 1) |= QFMap;
								Element AN3;
								ZeroElementFunction(EmptyElement, AN3);
								try { ReadQuestionFlowMapFunction(Pair, AN3); } catch (...) {}
								ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
								ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
								Element& AM = GetEleOrder(AN3, MapInformation);
								if (AM.KeySpace != nullptr && AM.Size > 0)
									memcpy(AMB, AM.KeySpace, AM.Size < 39 ? AM.Size : 39);
								ZeroElementFunction(EmptyElement, AN3);
							} catch (...) {}
							// 限流：每个地址只打一次（否则每轮刷屏，日志几十 MB）。
							static std::set<unsigned int> AnteWaitSeen;
							if (AnteWaitSeen.size() < 512 &&
								AnteWaitSeen.insert(GetUIntElement(Addr)).second) {
								unsigned int BlkRaw = ASt;
								try { BlkRaw = GetUIntElement(GetEleOrder(Node, MapActiveState)); } catch (...) {}
								fprintf(stderr, "[SCN] ante-wait a=%u(%s) blk=%u(%s) bst=0x%X%c",
									GetUIntElement(Addr), BMB, GetUIntElement(AE), AMB,
									(unsigned int)(BlkRaw), 10);
							}
						}
						fflush(stderr);
						AnteDone = false;
						break;
					}
				}
				if (!AnteDone) {
					SvcDiagF("[SCN] ante-wait a=%u\n", GetUIntElement(Addr));
					fflush(stderr);
					ZeroElementFunction(EmptyElement, Node);
					GetUIntElement(Addr) = GetUIntElement(Next);
					continue;
				}
			}
			if (!NullElementSetTest(Node, NullElementSet) &&
				ElementOrderSetTest(Routes, ElementOrderSet)) {
				Element& MI = GetEleOrder(Node, MapInformation);
				unsigned int RN = GetEleOrderSize(Routes);
				for (unsigned int R = 1; R < RN && !Hit; R++) {
					Element& RE = GetEleOrder(Routes, R);
					if (!ElementOrderSetTest(RE, ElementOrderSet) ||
						GetEleOrderSize(RE) < 1) continue;
					// â å¿é¡»å Zero å |= ：Pair æ¯æ¬å½æ°å±äº«çä¸´æ¶åç´ ï¼
					// ä¸ä¸æ¬¡å¾ªç¯çæ®çå¼ä¼è®© |= å¨å·²éç©ºçå­æ§½ä¸ç´æ¥
					// è¦åå¤±è´¥ï¼äºæ¯æ¯å¯¹çä¸¤è¾¹è·ä¸æ¯æ¬æ¬¡ç MI / RE[0]ã
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					GetEleOrder(Pair, 0) |= MI;
					GetEleOrder(Pair, 1) |= GetEleOrder(RE, 0);
					try { ElementEqualFunction(Pair, BoolE); } catch (...) { GetBoolElement(BoolE) = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					Hit = GetBoolElement(BoolE);
					SvcDiagF("[SCN] cmp r=%u misz=%u rsz=%u hit=%d%c",
						R, MI.Size, GetEleOrder(RE, 0).Size, Hit ? 1 : 0, 10);
					fflush(stderr);
				}
			}
			if (!Hit && !NullElementSetTest(Node, NullElementSet)) {
				// dict-key fallback: BSDM dictionary keys are also
				// catchable (unified dispatch, no registration).
				// 注意：此处处于 DbgCatchKeyedPending（PollingDriven 已签出 DbgRoutes）执行期内，
				// 严禁在回调内调用 SvcAutoRegisterRouteKey 写 EES 的 DbgRoutes（PD 结束回写旧副本会覆盖新路由并造成 gDbgRoutesEl 与 EES 失步）；
				// 专属筛选方案与候选下游路由统一由泵循环外层的 SandboxPrefetchRoutes 在派单前预热写入。
				Element& MID = GetEleOrder(Node, MapInformation);
				unsigned int PendingBeforeGate = UINT_MAX;
				try {
					PendingBeforeGate = GetUIntElement(GetEleOrder(
						GetEleOrder(QFMap, QuestionFlowMap_Struct::QFM_FEAddress),
						QuestionFlowMap_Struct::QFM_PendingF));
				}
				catch (...) { PendingBeforeGate = UINT_MAX; }
				bool GateReady = true;
				try {
					GateReady = BootstrapBranchFilterGateNode(
						Engine, GetUIntElement(Addr), MID, nullptr, nullptr);
				}
				catch (...) { GateReady = true; }
				// 若门控刚向 Pending 链尾投递了专属筛选启发节点：
				// 1) 当前就在 Pending 链（ChainSel==0）时刷新 Next 同趟捕获；
				// 2) 当前在 Untractable/Tractable 链（ChainSel>0）且 PendingF 刚从空变为非空时记录补扫标志。
				{
					Element& QFMNow = GetEleOrder(Engine, KRSPDZ_QuestionMap);
					if (ChainSel == 0) {
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
						GetEleOrder(Pair, 0) |= Addr;
						GetEleOrder(Pair, 1) |= QFMNow;
						try { NextQuestionFlowMapAddressFunction(Pair, Next); }
						catch (...) {}
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					}
					try {
						unsigned int PendingAfterGate = GetUIntElement(GetEleOrder(
							GetEleOrder(QFMNow, QuestionFlowMap_Struct::QFM_FEAddress),
							QuestionFlowMap_Struct::QFM_PendingF));
						if (ChainSel > 0 && (PendingAfterGate != PendingBeforeGate || !GateReady) && PendingAfterGate != UINT_MAX) {
							NeedRescanPending = true;
						}
					}
					catch (...) {}
				}
				if (!GateReady) {
					ZeroElementFunction(EmptyElement, Node);
					GetUIntElement(Addr) = GetUIntElement(Next);
					continue;
				}
				Element Env2, U2, BSDM2;
				NewUIntElementFunction(EmptyElement, U2);
				GetUIntElement(U2) = 1;
				UIntNewElementOrderFunction(U2, Env2);
				ReleaseElementFunction(EmptyElement, U2);
				GetEleOrder(Env2, 0) |= GetEleOrder(Engine, KRSPDZ_EES);
				bool BOk = false;
				try { BOk = DbgFetchBSDM(Env2, BSDM2); }
				catch (...) { BOk = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(Env2, 0));
				ReleaseElementFunction(EmptyElement, Env2);
				if (BOk) {
					try {
						DbgDictEach(BSDM2, [&](Element& DSI, Element& SolSI,
							Element& KeyEl, Element& SMIM) -> bool {
							GetEleOrder(Pair, 0) |= MID;
							GetEleOrder(Pair, 1) |= KeyEl;
							try { ElementEqualFunction(Pair, BoolE); }
							catch (...) { GetBoolElement(BoolE) = false; }
							ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
							ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
							if (GetBoolElement(BoolE)) { Hit = true; return false; }
							return true;
						});
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement, BSDM2);
				}
			}
						// 信号量键项播种（Common SemK 叶子按键值取项；缺失会让释放节点
			// 构造失败 -> 僵尸 Wait -> 永不释放）。命中即幂等确保项存在。
			if (Hit && BootstrapInspireSemGateOn()) {
			try {
			Element SeedEnv, SU;
			NewUIntElementFunction(EmptyElement, SU);
			GetUIntElement(SU) = 1;
			UIntNewElementOrderFunction(SU, SeedEnv);
			ReleaseElementFunction(EmptyElement, SU);
			GetEleOrder(SeedEnv, 0) |= GetEleOrder(Engine, KRSPDZ_EES);
			SeedInspireSemKeyItem(SeedEnv, GetEleOrder(Node, MapInformation));
			SeedInspireSemRelItem(SeedEnv, GetEleOrder(Node, MapInformation));
			ZeroElementFunction(EmptyElement, GetEleOrder(SeedEnv, 0));
			ReleaseElementFunction(EmptyElement, SeedEnv);
			}
			catch (...) {}
			}
			// 在飞门控：同任务键已有活跃链时不再抛新链——挂起占位
			// 保留在 Pending 链，待链尾 BootstrapSemRelease 置闲后
			// 后轮再被捕获抛出（同键任务串行化）。
			if (Hit && BootstrapInspireSemGateOn() &&
				BootstrapInspireSemBusyEl(GetEleOrder(Node, MapInformation))) {
				SvcSemLog( "[SEM] catch-skip busy a=%u\n",
					GetUIntElement(Addr));
				fflush(stderr);
				Hit = false;
			}
			// 两路都未命中的启发占位：路由表没有、字典也没有。这是"链在占位
			// 处静止"最常见的静默原因（既不 skip 也不 push），必须留一条指纹，
			// 否则只能靠外部猜。每地址只打一次。
			if (!Hit && !NullElementSetTest(Node, NullElementSet)) {
				static std::set<unsigned int> NoMatchSeen;
				unsigned int NMA = GetUIntElement(Addr);
				if (NoMatchSeen.size() < 512 && NoMatchSeen.insert(NMA).second) {
					std::string NK;
					try { NK = CalcStreamStr(GetEleOrder(Node, MapInformation)); }
					catch (...) {}
					unsigned int NRS = ElementOrderSetTest(Routes, ElementOrderSet)
						? GetEleOrderSize(Routes) : 0;
					Element& NMIE = GetEleOrder(Node, MapInformation);
					fprintf(stderr, " MIB=");
					if (NMIE.KeySpace != nullptr)
						for (unsigned int bi3 = 0; bi3 < NMIE.Size && bi3 < 32; bi3++)
							fprintf(stderr, "%02X", (unsigned char)NMIE.KeySpace[bi3]);
					fputc(10, stderr);
					fprintf(stderr, "[CATCH] nomatch a=%u key=%s misz=%u MIB=",
						NMA, NK.c_str(), (unsigned int)NMIE.Size);
					if (NMIE.KeySpace != nullptr)
						for (unsigned int bi3 = 0; bi3 < NMIE.Size && bi3 < 32; bi3++)
							fprintf(stderr, "%02X", (unsigned char)NMIE.KeySpace[bi3]);
					// ç´æ¥å¨è·¯ç±è¡¨éæ¾ç®æ  keyï¼æ¾å°äºä½ ElementEqual ä»ä¸ç­ï¼
					// åæ ¹æ¬æ²¡æè¿ä¸ª keyï¼æ¯ä¸¤ç§å®å¨ä¸åçéã
					{
						int FoundAt = -1;
						if (ElementOrderSetTest(Routes, ElementOrderSet)) {
							unsigned int RN3 = GetEleOrderSize(Routes);
							for (unsigned int R4 = 0; R4 < RN3; R4++) {
								Element& RE4 = GetEleOrder(Routes, R4);
								if (!ElementOrderSetTest(RE4, ElementOrderSet) || GetEleOrderSize(RE4) < 1) continue;
								Element& R4E = GetEleOrder(RE4, 0);
								if (R4E.KeySpace == nullptr || R4E.Size != NMIE.Size) continue;
								bool Eq = true;
								for (unsigned int bx = 0; bx < R4E.Size && bx < 32; bx++)
									if (R4E.KeySpace[bx] != NMIE.KeySpace[bx]) { Eq = false; break; }
								if (Eq) { FoundAt = (int)R4; break; }
							}
						}
						fprintf(stderr, " foundAt=%d", FoundAt);
						if (FoundAt >= 0) {
							Element& FE = GetEleOrder(GetEleOrder(Routes, FoundAt), 0);
							fprintf(stderr, " fsz=%u fks=%d msz=%u",
								(unsigned int)FE.Size, FE.KeySpace != nullptr,
								(unsigned int)NMIE.Size);
							bool Eq2 = true;
							if (FE.Size != NMIE.Size) Eq2 = false;
							else for (unsigned int bx2 = 0; bx2 < FE.Size; bx2++)
								if (FE.KeySpace[bx2] != NMIE.KeySpace[bx2]) { Eq2 = false; break; }
							fprintf(stderr, " eq=%d", (int)Eq2);
						}

					}

					// 路由表实况：routes 数字异常（如 4096）说明 Routes 元素本身
					// 已不可信，必须把每个条目名打出来才能判断是"缺条目"还是"表坏了"。
					if (ElementOrderSetTest(Routes, ElementOrderSet)) {
						unsigned int MV = GetEleOrderSize(Routes);
						if (MV > 64) MV = 64;
						fprintf(stderr, " [RT] n=%u", MV);
						for (unsigned int R2 = 0; R2 < MV; R2++) {
							Element& RE2 = GetEleOrder(Routes, R2);
							if (!ElementOrderSetTest(RE2, ElementOrderSet) || GetEleOrderSize(RE2) < 1) {
								fprintf(stderr, " [%u:bad]", R2);
								continue;
							}
							std::string R2N;
							try { R2N = CalcStreamStr(GetEleOrder(RE2, 0)); } catch (...) {}
							fprintf(stderr, " [%u(%u):", R2, (unsigned int)GetEleOrder(RE2, 0).Size);
							Element& R2E = GetEleOrder(RE2, 0);
							if (R2E.KeySpace != nullptr)
								for (unsigned int bi2 = 0; bi2 < R2E.Size && bi2 < 24; bi2++) {
									unsigned char c2 = (unsigned char)R2E.KeySpace[bi2];
									fprintf(stderr, "%02X", c2);
								}
							fprintf(stderr, "]");
						}
					}
					fputc(10, stderr); fflush(stderr);
					gDbgCatchNomatchCount++;
				}
			}
			if (Hit) {
				unsigned int PendAddr = GetUIntElement(Addr);
				GetUIntElement(ItemN) = BCR_OrderSize;
				// Item 是未初始化的栈局元素：不先清零就交给
				// UIntNewElementOrderFunction 会按残留描述符去释放/分配，
				// 同一 daemon 第二轮栈残留即产出空 BCR 项（[BCR] item ks=0 sz=0 实证）。
				ZeroElementFunction(EmptyElement, Item);
				UIntNewElementOrderFunction(ItemN, Item);
				// 深拷贝承接，不能浅绑定 Addr：
				// 浅绑定后循环尾重新 NewUIntElement(Addr) 会释放该 keyspace，
				// 推入的 BCR 项变悬空描述符；同一 daemon 第二轮
				// 堆状态不同即退化成空项（[BK] it=0 null-item 实证）。
				CopyElementFunction(Addr, GetEleOrder(Item, BCR_NodeAddress));
				CopyElementFunction(GetEleOrder(Node, MapInformation),
					GetEleOrder(Item, BCR_MapInformation));
				// [BCR] catch-item fingerprint: pending addr + matched MI
				// (printable bytes only).
				if (SvcDiagOn()) {
					Element& MIE = GetEleOrder(Item, BCR_MapInformation);
					char BB[96]; unsigned int BP = 0;
					BP += (unsigned int)sprintf_s(BB + BP, sizeof(BB) - BP, "[BCR] pending=%u mi=", PendAddr);
					if (MIE.KeySpace != nullptr)
						for (unsigned int bi = 0; bi < MIE.Size && bi < 32 && BP < sizeof(BB) - 2; bi++)
							BB[BP++] = (MIE.KeySpace[bi] >= 32 && MIE.KeySpace[bi] < 127) ?
								MIE.KeySpace[bi] : '?';
					BB[BP++] = 10; BB[BP] = 0;
					FILE* BF = nullptr; fopen_s(&BF, "svc_engine_crash.log", "a");
					if (BF) { fputs(BB, BF); fclose(BF); }
					fputs(BB, stderr); fflush(stderr);
					fprintf(stderr, "[BCR] push a=%u ordks=%p\n", PendAddr,
						(void*)CatchOrder.KeySpace); fflush(stderr);
				}
				PushElementOrderFunction(Item, CatchOrder);
			}
			ZeroElementFunction(EmptyElement, Node);
			GetUIntElement(Addr) = GetUIntElement(Next);
		}
		}   // ChainSel: 0 = Pending 链, 1 = Untractable 链
		// Scan summary: dump the pending chain head/tail plus every entry the
		// scan actually walked. The decisive question for a lost post is
		// "was the placeholder ON the chain at all" -- if it is absent here
		// the fault is chain linkage (OrderAdd/PendingF/PendingE), not the
		// matcher, and no amount of route/dict work will help.
		static int ChainDiag = -1;
		if (ChainDiag < 0) {
			char* CE = nullptr; size_t CL = 0;
			_dupenv_s(&CE, &CL, "QA_DIAG_CHAIN");
			ChainDiag = (CE != nullptr) ? 1 : 0;
			if (CE) free(CE);
		}
		if (ChainDiag) {
			std::string WD;
			try {
				using namespace QuestionFlowMap_Struct;
				Element& SFM = GetEleOrder(Engine, KRSPDZ_QuestionMap);
				Element& SFE = GetEleOrder(SFM, QFM_FEAddress);
				unsigned int SF2 = GetUIntElement(GetEleOrder(SFE, QFM_PendingF));
				unsigned int SE2 = GetUIntElement(GetEleOrder(SFE, QFM_PendingE));
				WD += "F="; WD += std::to_string(SF2);
				WD += " E="; WD += std::to_string(SE2);
				WD += " |";
				// walk independently of the main scan (fresh cursors)
				Element WA, WN, WP, WND;
				NewUIntElementFunction(EmptyElement, WA);
				NewUIntElementFunction(EmptyElement, WN);
				NewOrderedPairFunction(EmptyElement, WP);
				FirstPendingQuestionFlowMapFunction(SFM, WA);
				unsigned int WCap = 4096, WIt = 0;
				while (GetUIntElement(WA) != UINT_MAX && WIt++ < WCap) {
					GetEleOrder(WP, 0) |= WA;
					GetEleOrder(WP, 1) |= SFM;
					NextQuestionFlowMapAddressFunction(WP, WN);
					ZeroElementFunction(EmptyElement, WND);
					try { ReadQuestionFlowMapFunction(WP, WND); } catch (...) { ZeroElementFunction(EmptyElement, WND); }
					WD += " ";
					WD += std::to_string(GetUIntElement(WA));
					WD += ":";
					if (!NullElementSetTest(WND, NullElementSet)) {
						unsigned int WS = 0;
						try { WS = GetUIntElement(GetEleOrder(WND, MapActiveState)); } catch (...) { WS = 0; }
						WD += std::to_string(WS & 0x107);
						WD += "/";
						try { WD += CalcStreamStr(GetEleOrder(WND, MapInformation)); } catch (...) {}
					}
					else WD += "null";
					ZeroElementFunction(EmptyElement, WND);
					ZeroElementFunction(EmptyElement, GetEleOrder(WP, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(WP, 1));
					GetUIntElement(WA) = GetUIntElement(WN);
				}
				ReleaseElementFunction(EmptyElement, WA);
				ReleaseElementFunction(EmptyElement, WN);
				ReleaseElementFunction(EmptyElement, WP);
			}
			catch (...) {}
			static std::string LastWD;
			if (WD != LastWD) {
				LastWD = WD;
				fprintf(stderr, "[CHAIN]%s", WD.c_str());
				fputc(10, stderr); fflush(stderr);
			}
		}
		if (NullElementSetTest(CatchOrder, NullElementSet)) {
			GetUIntElement(ItemN) = 0;
			UIntNewElementOrderFunction(ItemN, CatchOrder);
		}
		ReleaseElementFunction(EmptyElement, Addr);
		ReleaseElementFunction(EmptyElement, Next);
		ReleaseElementFunction(EmptyElement, ItemN);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, BoolE);
		return true;
	}

	__declspec(noinline) static bool DbgCatchScanGuarded(
		Element& Engine, Element& Routes, Element& CatchOrder, bool& Ok)
	{
		__try {
			Ok = DbgCatchScanCore(Engine, Routes, CatchOrder);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			QuestionFlowMapDrainSelf();
			Ok = false;
			return false;
		}
	}

	Map DbgCatchKeyedPending(&OrderedPairSet, &ElementOrderSet, DbgCatchKeyedPendingFunction);

	// Deploy an SLM solution onto the given engine using the same chain as the
	// standard startup (KRSStartExecuteSolution): SolutionFactory -> solution
	// element -> LoginKRSSolutionManager. Returns true when the solution landed
	// in the engine solution manager.
	
	extern Q_A::Map ServiceFormSubmit;
	extern Q_A::Map ServiceFormReceipt;
	extern Q_A::Map ServiceUIntStr;
	extern Q_A::Map ServiceFieldSeq;
	extern Q_A::Map KBOpFindLibrary;
	extern Q_A::Map KBOpFindObject;
	extern Q_A::Map KBOpFetch;

	static std::string CalcStreamStr(Element& E)
	{
		if (E.KeySpace == nullptr || E.Size == 0) return std::string();
		unsigned int N = E.Size;
		if (N > 0 && E.KeySpace[N - 1] == 0) N--;
		return std::string(E.KeySpace, N);
	}

	extern Q_A::Map CalcParseExpr;
	extern Q_A::Map CalcPostKeyedTask;
	extern Q_A::Map CalcPostKeyedIf;
	extern Q_A::Map UIntFromStream;
	extern Q_A::Map IntFromStream;
	extern Q_A::Map DoubleFromStream;
	extern Q_A::Map CalcUIntStr;
	extern Q_A::Map CalcIntStr;
	extern Q_A::Map IntIsZero;
	extern Q_A::Map CalcWaitItem;
	extern Q_A::Map ConstantLoginUInt;

// Service map table for the dedicated engine private map searcher.
	// Includes every map the ServiceInspireLoop.lan nodes reference, plus the
	// bootstrap maps used by the loop (post/catch/build).
static void DbgMakeBytesE(const char* Data, unsigned int Size, Element& Out);

// daemon 启动后把真实 Environment 挂到这里，供脚本取数原语使用。
// 为什么不能用脚本传进来的 Engine：那是引擎对象，不含 Environment 的子项，
// 取不到 → 原语抛异常 → 节点无限重试（状态停在 tractable）。
Element* SvcUiDataEnvP = nullptr;
// daemon 用 MakeKbDomain 建好的 {Manager,Dictionaries,CoreCtx,EES}，直接复用
Element* SvcUiDataKbDomainP = nullptr;

// ===== 脚本取数原语 UiDataFetch =====
//
// 目的：页面脚本要显示真实数据（库列表 / 库内对象），而内核取数原语
// （ServiceKBaseList / ServiceKBaseObjects）的 Range 是「序偶数组」，
// 脚本侧输出槽只有 UInt/Bool/String，接不住也不会遍历。
//
// 这层薄封装只做两件事：
//   1. 组装 KB 域并按 op 选调内核原语；
//   2. 把结果摊平成每行一条的文本（列之间一个制表符），直接喂 ImGuiText。
//
// 为什么是 DSV 而不是通用反射：脚本槽位类型只有三种，复杂结构必须序列化，
// DSV 是最小且够用的形态，与前端 kernel-adapter 的 ToDsv 同口径。

// 从「序偶表包」取字段。包的结构是 TLV：
//   整体 = Order{ 字段包 xN }，每个字段包 = Order{ type, content }
//   type=3 时 content 是裸流（字符串），type=2 时是 UInt
// **不能直接拿字段包的 [0] 当键名**——它是类型码。
static unsigned int SvcTlvType(const Element& Pkg)
{
	if (Pkg.KeySpace == nullptr || Pkg.Size != 2 * sizeof(Element)) return UINT_MAX;
	const Element& T = GetEleOrder(Pkg, 0);
	if (T.KeySpace == nullptr || T.Size != 4) return UINT_MAX;
	return GetUIntElement(const_cast<Element&>(T));
}

static const Element* SvcTlvContent(const Element& Pkg)
{
	if (Pkg.KeySpace == nullptr || Pkg.Size != 2 * sizeof(Element)) return nullptr;
	return &GetEleOrder(const_cast<Element&>(Pkg), 1);
}

// 序偶表：Order{ Order{keyTlv, valTlv} xN }
static const Element* SvcPairFind(const Element& Table, const char* Key)
{
	if (Table.KeySpace == nullptr) return nullptr;
	unsigned int N = GetEleOrderSize(const_cast<Element&>(Table));
	for (unsigned int I = 0; I < N; I++) {
		Element& KVraw = GetEleOrder(const_cast<Element&>(Table), I);
		if (KVraw.KeySpace == nullptr) continue;
		// SvcPackPair 把序偶整体再包一层 TLV{4, Order}，必须先解开
		const Element* KVu = &KVraw;
		if (SvcTlvType(KVraw) == 4) {
			const Element* Kc = SvcTlvContent(KVraw);
			if (Kc == nullptr) continue;
			KVu = Kc;
		}
		Element& KV = *const_cast<Element*>(KVu);
		if (GetEleOrderSize(KV) < 2) continue;
		Element& KP = GetEleOrder(KV, 0);
		if (SvcTlvType(KP) != 3) continue;
		const Element* KC = SvcTlvContent(KP);
		if (KC == nullptr || KC->KeySpace == nullptr || KC->Size == 0) continue;
		std::string KS(KC->KeySpace,
			KC->Size - (KC->KeySpace[KC->Size - 1] == '\0' ? 1 : 0));
		if (KS != Key) continue;
		return &GetEleOrder(KV, 1);
	}
	return nullptr;
}

static std::string SvcObjStrOf(const Element& Obj, const char* Key)
{
	const Element* V = SvcPairFind(Obj, Key);
	if (V == nullptr) return "";
	const Element* C = SvcTlvContent(*V);
	if (C == nullptr || C->KeySpace == nullptr || C->Size == 0) return "";
	return std::string(C->KeySpace, C->Size - (C->KeySpace[C->Size - 1] == '\0' ? 1 : 0));
}

static unsigned int SvcObjUIntOf(const Element& Obj, const char* Key, unsigned int Def)
{
	const Element* V = SvcPairFind(Obj, Key);
	if (V == nullptr) return Def;
	// 不限定 type==2：si 字段落的是 SuperIndex（type=2 的是纯 UInt）。
	// 两者内容都是 4 字节，按裸 uint 读即可；限定类型会把 si 全读成 0。
	const Element* C = SvcTlvContent(*V);
	if (C == nullptr || C->KeySpace == nullptr || C->Size < 4) {
		// 兜底：极少数槽会把值再包一层 TLV，解一次再读
		if (C != nullptr && SvcTlvType(*C) == 2) {
			const Element* C2 = SvcTlvContent(*C);
			if (C2 != nullptr && C2->KeySpace != nullptr && C2->Size >= 4)
				return *(const unsigned int*)C2->KeySpace;
		}
		return Def;
	}
	return *(const unsigned int*)C->KeySpace;
}

static bool UiDataFetchFunction(Element& Domain, Element& Range)
{
	unsigned int OpSel = 0, CtxU = 0, Limit = 64;
	// OpSel 也接受 String（"kbase.list" / "kbase.objects"）：
	// .pi 里同值的 UInt 字面量会**共享同一块存储**，`OpSel UInt 0` 会被同文件
	// 里别的 `UInt 0` 串掉（实测三页都变成了 objects）。String 用不同字面量
	// 就不会撞。
	for (unsigned int I = 1; I <= 3 && I < GetEleOrderSize(Domain); I++) {
		Element& A = GetEleOrder(Domain, I);
		if (A.KeySpace == nullptr) continue;
		if (I == 1 && A.Size != sizeof(unsigned int)) {
			std::string S(A.KeySpace, A.Size - (A.KeySpace[A.Size - 1] == 0 ? 1 : 0));
			if (S == "kbase.objects") OpSel = 1;
			else if (S == "kbase.list") OpSel = 0;
			continue;
		}
		if (A.Size != sizeof(unsigned int)) continue;
		unsigned int V = GetUIntElement(A);
		if (I == 1) OpSel = V;
		else if (I == 2) CtxU = V;
		else Limit = V;
	}

	// KB 域 {Manager, Dictionaries, CoreCtx, EES}：与宿主 MakeKbDomain 同构，
	// 索引取自 Environment（EES=0 / CoreKRSSuperIndex=2 / CoreKRSDictionaries=6 /
	// CoreKRSManager=7）。
	Element KbDom, U;
	ZeroElementFunction(EmptyElement, KbDom);
	if (SvcUiDataKbDomainP != nullptr) {
		// 视图即可：内核原语只读不释放
		KbDom |= *SvcUiDataKbDomainP;
	}
	else {
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = 4;
	UIntNewElementOrderFunction(U, KbDom);
	ReleaseElementFunction(EmptyElement, U);
	// Environment 必须用 daemon 持有的那个：脚本传进来的是引擎对象（Engine），
	// 从它取 Environment 的子项取不到 → 原语抛异常 → 节点无限重试（tractable）。
	Element* EnvP = SvcUiDataEnvP;
	if (EnvP == nullptr && GetEleOrderSize(Domain) > 0 &&
		!NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
		EnvP = &GetEleOrder(Domain, 0);
	}
	if (EnvP != nullptr) {
		Element& Env = *EnvP;
		GetEleOrder(KbDom, 0) |= GetEleOrder(Env, 7);	// CoreKRSManager
		GetEleOrder(KbDom, 1) |= GetEleOrder(Env, 6);	// CoreKRSDictionaries
		GetEleOrder(KbDom, 2) |= GetEleOrder(Env, 2);	// CoreKRSSuperIndex
		GetEleOrder(KbDom, 3) |= GetEleOrder(Env, 0);	// EES
	}
	}	// else（自己组装）

	Element Out;
	ZeroElementFunction(EmptyElement, Out);
	bool Ok = false;
	std::string Text;

	if (OpSel == 0) {
		try {
			Element& Dom2 = (SvcUiDataKbDomainP != nullptr) ? *SvcUiDataKbDomainP : KbDom;
			Ok = ServiceKBaseListFunction(Dom2, Out);
		} catch (...) { Ok = false; }
		if (Ok && Out.KeySpace != nullptr) {
			Text = "id\tname\tobjects\n";
			// SvcArrPkg 把数组包成 TLV{4, Order}，所以**先解一层**才是条目序列。
			const Element* Top = &Out;
			if (SvcTlvType(Out) == 4) {
				const Element* C0 = SvcTlvContent(Out);
				if (C0 != nullptr) Top = C0;
			}
			Element& TopE = *const_cast<Element*>(Top);
			unsigned int N = GetEleOrderSize(TopE);
			for (unsigned int I = 0; I < N && I < Limit; I++) {
				Element& It = GetEleOrder(TopE, I);
				if (It.KeySpace == nullptr) continue;
				// 条目本身可能是 TLV 包（type=4）：先解包再取字段，
				// 否则把类型码当键名，字段全空。
				const Element* Real = &It;
				if (SvcTlvType(It) == 4) {
					const Element* C = SvcTlvContent(It);
					if (C == nullptr) continue;
					Real = C;
				}
				Text += std::to_string(SvcObjUIntOf(*Real, "id", 0));
				Text += '\t';
				Text += SvcObjStrOf(*Real, "name");
				Text += '\t';
				Text += std::to_string(SvcObjUIntOf(*Real, "objects", 0));
				Text += '\n';
			}
		}
	}
	else if (OpSel == 1 && CtxU != 0) {
		Element ObDom;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, ObDom);
		ReleaseElementFunction(EmptyElement, U);
		{
			Element C;
			NewUIntElementFunction(EmptyElement, C);
			GetUIntElement(C) = CtxU;
			GetEleOrder(ObDom, 0) &= C;
		}
		GetEleOrder(ObDom, 1) |= GetEleOrder(KbDom, 3);
		try { Ok = ServiceKBaseObjectsFunction(ObDom, Out); } catch (...) { Ok = false; }
		ReleaseElementFunction(EmptyElement, GetEleOrder(ObDom, 0));
		ReleaseElementFunction(EmptyElement, ObDom);
		if (Ok && Out.KeySpace != nullptr) {
			Text = "si\tname\n";
			const Element* TopS = &Out;
			if (SvcTlvType(Out) == 4) {
				const Element* C0S = SvcTlvContent(Out);
				if (C0S != nullptr) TopS = C0S;
			}
			Element& TopSE = *const_cast<Element*>(TopS);
			unsigned int N = GetEleOrderSize(TopSE);
			for (unsigned int I = 0; I < N && I < Limit; I++) {
				Element& It = GetEleOrder(TopSE, I);
				const Element* R2 = &It;
				if (SvcTlvType(It) == 4) {
					const Element* C2 = SvcTlvContent(It);
					if (C2 == nullptr) continue;
					R2 = C2;
				}
				if (It.KeySpace == nullptr) continue;
				Text += std::to_string(SvcObjUIntOf(*R2, "si", 0));
				Text += '\t';
				Text += SvcObjStrOf(*R2, "name");
				Text += '\n';
			}
		}
	}
	if (Text.empty()) Text = "no-data";
	ZeroElementFunction(EmptyElement, Out);
	// KbDom 可能是 daemon 那个域的**视图**（|= 浅绑定），只能清不能释放——
	// 释放会摘掉全局材料，二次调用即 0xC0000005（本仓反复踩过）。
	ZeroElementFunction(EmptyElement, KbDom);

	// Range 直接给裸字节流：脚本的 String 变量存的就是裸流
	// （Solution_Language 用 StringToStreamFunction 收），包成 Order 读不出。
	DbgMakeBytesE(Text.c_str(), (unsigned int)Text.size() + 1, Range);
	return Ok;
}

	bool SvcSandboxWriteVarUInt(Element& EnvOrEng, const std::string& Name, unsigned int Val);
	Element* SvcMaintainEngineRef();

	struct SvcDbgSimCfgItem {
		bool HasOut = false;
		bool IsBool = false;
		unsigned int OutVal = 1;
		std::map<std::string, unsigned int> SideSets;
	};
	struct SvcDbgSimTraceRec {
		std::string DomainLib;
		std::string TaskKey;
		unsigned int Calls = 0;
		unsigned int LastOut = 0;
		unsigned int ArgCount = 0;
	};
	static std::mutex gDbgSimMtx;
	static std::map<std::string, SvcDbgSimCfgItem> gDbgSimConfig;
	static std::vector<SvcDbgSimTraceRec> gDbgSimTrace;
	static std::map<std::string, unsigned int> gSandboxPendingNamedArgs;

	void SvcDbgSimReset()
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		gDbgSimTrace.clear();
		extern void SvcDemoTraceReset();
		SvcDemoTraceReset();
	}
	void SvcDbgSimConfigClear()
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		gDbgSimConfig.clear();
	}
	void SvcDbgSimConfigSet(const std::string& TaskKey, bool HasOut,
		bool IsBool, unsigned int OutVal,
		const std::map<std::string, unsigned int>& SideSets)
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		SvcDbgSimCfgItem& C = gDbgSimConfig[TaskKey];
		C.HasOut = HasOut;
		C.IsBool = IsBool;
		C.OutVal = OutVal;
		C.SideSets = SideSets;
	}
	unsigned int SvcDbgSimGetCount(const std::string& TaskKey, std::string* OutDomainLib)
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		for (size_t I = 0; I < gDbgSimTrace.size(); I++) {
			if (gDbgSimTrace[I].TaskKey == TaskKey) {
				if (OutDomainLib != nullptr) *OutDomainLib = gDbgSimTrace[I].DomainLib;
				return gDbgSimTrace[I].Calls;
			}
		}
		return 0;
	}
	void SvcDbgSimSnapshotTrace(std::vector<std::string>& Domains,
		std::vector<std::string>& Keys,
		std::vector<unsigned int>& Calls,
		std::vector<unsigned int>& LastOuts,
		std::vector<unsigned int>& ArgCounts)
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		Domains.clear(); Keys.clear(); Calls.clear(); LastOuts.clear(); ArgCounts.clear();
		for (size_t I = 0; I < gDbgSimTrace.size(); I++) {
			Domains.push_back(gDbgSimTrace[I].DomainLib);
			Keys.push_back(gDbgSimTrace[I].TaskKey);
			Calls.push_back(gDbgSimTrace[I].Calls);
			LastOuts.push_back(gDbgSimTrace[I].LastOut);
			ArgCounts.push_back(gDbgSimTrace[I].ArgCount);
		}
	}
	void SvcDbgSetNamedArgs(const std::vector<std::pair<std::string, unsigned int> >& Named)
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		gSandboxPendingNamedArgs.clear();
		for (size_t I = 0; I < Named.size(); I++) {
			gSandboxPendingNamedArgs[Named[I].first] = Named[I].second;
		}
	}
	void SvcDbgClearNamedArgs()
	{
		std::lock_guard<std::mutex> L(gDbgSimMtx);
		gSandboxPendingNamedArgs.clear();
	}

	static bool SvcDebugSimExecute(const char* DomainLibTag, Element& Domain, Element& Range)
	{
		std::string TaskKey = DomainLibTag ? DomainLibTag : "DebugSim";
		unsigned int ArgCnt = 0;
		const Element* DefaultOutEl = nullptr;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && Domain.KeySpace != nullptr) {
			ArgCnt = GetEleOrderSize(Domain);
			auto TryReadKey = [](Element& E, std::string& OutKey) -> bool {
				if (E.KeySpace == nullptr || E.Size == 0 || E.Size > 128) return false;
				std::string Cand = CalcStreamStr(E);
				if (Cand.empty()) return false;
				for (size_t C = 0; C < Cand.size(); C++) {
					unsigned char Ch = (unsigned char)Cand[C];
					if (Ch < 32 || Ch >= 127) return false;
				}
				OutKey = Cand;
				return true;
			};
			unsigned int DefIdx = 1;
			if (ArgCnt >= 1 && TryReadKey(GetEleOrder(Domain, 0), TaskKey)) {
				DefIdx = 1;
			}
			else if (ArgCnt >= 2 && TryReadKey(GetEleOrder(Domain, 1), TaskKey)) {
				DefIdx = 2;
			}
			if (ArgCnt > DefIdx) {
				Element& DefE = GetEleOrder(Domain, DefIdx);
				if (!NullElementSetTest(DefE, NullElementSet) && DefE.KeySpace != nullptr && DefE.Size > 0) {
					DefaultOutEl = &DefE;
				}
			}
		}
		else if (Domain.KeySpace != nullptr && Domain.Size > 0) {
			ArgCnt = 1;
			std::string Cand = CalcStreamStr(Domain);
			bool Printable = !Cand.empty();
			for (size_t C = 0; C < Cand.size(); C++) {
				unsigned char Ch = (unsigned char)Cand[C];
				if (Ch < 32 || Ch >= 127) { Printable = false; break; }
			}
			if (Printable) TaskKey = Cand;
		}

		bool HasCfgOut = false;
		bool CfgIsBool = false;
		unsigned int CfgOutVal = 1;
		std::map<std::string, unsigned int> SideSets;
		{
			std::lock_guard<std::mutex> L(gDbgSimMtx);
			auto It = gDbgSimConfig.find(TaskKey);
			if (It != gDbgSimConfig.end()) {
				HasCfgOut = It->second.HasOut;
				CfgIsBool = It->second.IsBool;
				CfgOutVal = It->second.OutVal;
				SideSets = It->second.SideSets;
			}
		}

		if (!SideSets.empty()) {
			Element* EngP = SvcMaintainEngineRef();
			if (EngP != nullptr) {
				for (auto It = SideSets.begin(); It != SideSets.end(); ++It) {
					try { SvcSandboxWriteVarUInt(*EngP, It->first, It->second); }
					catch (...) {}
				}
			}
		}

		unsigned int RecordedOut = 1;
		bool DstWasBool = (!NullElementSetTest(Range, NullElementSet) &&
			Range.Size == sizeof(bool));
		if (!NullElementSetTest(Range, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, Range);
		}
		if (HasCfgOut) {
			RecordedOut = CfgOutVal;
			if (CfgIsBool || DstWasBool) {
				NewBoolElementFunction(EmptyElement, Range);
				GetBoolElement(Range) = (CfgOutVal != 0);
			}
			else {
				NewUIntElementFunction(EmptyElement, Range);
				GetUIntElement(Range) = CfgOutVal;
			}
		}
		else if (DefaultOutEl != nullptr) {
			Element& DefRef = *const_cast<Element*>(DefaultOutEl);
			if (DefRef.Size == sizeof(bool) && BoolSetTest(DefRef, BoolSet)) {
				bool BV = GetBoolElement(DefRef);
				NewBoolElementFunction(EmptyElement, Range);
				GetBoolElement(Range) = BV;
				RecordedOut = BV ? 1u : 0u;
			}
			else if (DefaultOutEl->Size == sizeof(unsigned int)) {
				unsigned int UV = 0;
				memcpy(&UV, DefaultOutEl->KeySpace, sizeof(unsigned int));
				if (DstWasBool) {
					NewBoolElementFunction(EmptyElement, Range);
					GetBoolElement(Range) = (UV != 0);
					RecordedOut = UV != 0 ? 1u : 0u;
				}
				else {
					NewUIntElementFunction(EmptyElement, Range);
					GetUIntElement(Range) = UV;
					RecordedOut = UV;
				}
			}
			else {
				DbgMakeBytesE(DefaultOutEl->KeySpace, DefaultOutEl->Size, Range);
				RecordedOut = 0;
				unsigned int CopyN = DefaultOutEl->Size < sizeof(unsigned int)
					? DefaultOutEl->Size : (unsigned int)sizeof(unsigned int);
				if (CopyN > 0) memcpy(&RecordedOut, DefaultOutEl->KeySpace, CopyN);
			}
		}
		else {
			NewUIntElementFunction(EmptyElement, Range);
			GetUIntElement(Range) = 1u;
			RecordedOut = 1u;
		}

		{
			std::lock_guard<std::mutex> L(gDbgSimMtx);
			bool Found = false;
			for (size_t I = 0; I < gDbgSimTrace.size(); I++) {
				if (gDbgSimTrace[I].TaskKey == TaskKey &&
					gDbgSimTrace[I].DomainLib == (DomainLibTag ? DomainLibTag : "")) {
					gDbgSimTrace[I].Calls++;
					gDbgSimTrace[I].LastOut = RecordedOut;
					gDbgSimTrace[I].ArgCount = ArgCnt;
					Found = true;
					break;
				}
			}
			if (!Found) {
				SvcDbgSimTraceRec R;
				R.DomainLib = DomainLibTag ? DomainLibTag : "";
				R.TaskKey = TaskKey;
				R.Calls = 1;
				R.LastOut = RecordedOut;
				R.ArgCount = ArgCnt;
				gDbgSimTrace.push_back(R);
			}
		}
		if (SvcDiagOn()) {
			fprintf(stderr, "[DBGSIM] lib=%s key=%s cfg=%d out=%u rsz=%u%c",
				DomainLibTag ? DomainLibTag : "", TaskKey.c_str(), HasCfgOut ? 1 : 0,
				RecordedOut, (unsigned)Range.Size, 10);
			fflush(stderr);
		}
		return true;
	}

	static bool CalcDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Calc_Debug_KRS", D, R); }
	static bool MathDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Math_Debug_KRS", D, R); }
	static bool LogicDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("LogicSyllogism_Debug_KRS", D, R); }
	static bool ParadigmDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Paradigm_Debug_KRS", D, R); }
	static bool SubAgentDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("SubAgent_Debug_KRS", D, R); }
	static bool ImGuiDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("ImGui_Debug_KRS", D, R); }
	static bool MonitorDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Monitor_Debug_KRS", D, R); }
	static bool UiFrameDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("UiFrame_Debug_KRS", D, R); }
	static bool ContextDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Context_Debug_KRS", D, R); }
	static bool FilterDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Filter_Debug_KRS", D, R); }
	static bool AssistDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Assist_Debug_KRS", D, R); }
	static bool WorkshopDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Workshop_Debug_KRS", D, R); }
	static bool ServiceDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Service_Debug_KRS", D, R); }
	static bool ZeroPollingDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("ZeroPolling_Debug_KRS", D, R); }
	static bool QfmDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("QuestionFlowMaintain_Debug_KRS", D, R); }
	static bool ConstantDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("Constant_Debug_KRS", D, R); }
	static bool CategoryDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("CategoryService_Debug_KRS", D, R); }
	static bool KBEntryDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBEntry_Debug_KRS", D, R); }
	static bool KBLoadFlowDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBLoadFlow_Debug_KRS", D, R); }
	static bool KBDependDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBDepend_Debug_KRS", D, R); }
	static bool KBCommDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBComm_Debug_KRS", D, R); }
	static bool KBSyncDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBSync_Debug_KRS", D, R); }
	static bool KBVersionDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBVersion_Debug_KRS", D, R); }
	static bool KBPublishDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBPublish_Debug_KRS", D, R); }
	static bool KBUnloadFlowDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("KBUnloadFlow_Debug_KRS", D, R); }
	static bool MapOverviewDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("MapOverview_Debug_KRS", D, R); }
	static bool SolutionOverviewDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("SolutionOverview_Debug_KRS", D, R); }
	static bool DebugSuiteDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("DebugSuite_Debug_KRS", D, R); }
	static bool DemoCaseDebugSimFunction(Element& D, Element& R) { return SvcDebugSimExecute("DemoCase_Debug_KRS", D, R); }

	bool SvcSandboxReadVarUInt(Element& EnvOrEng, const std::string& Name, int NameIdx, unsigned int& Out);
	unsigned int SvcGetCurrentSandboxStepCount();

	struct SvcDemoStepRec {
		unsigned int StepIndex = 0;
		std::string DemoId;
		std::string DemoTitle;
		std::string StepKey;
		std::string ProblemKey;
		std::string ArgsSummary;
		std::string Phase; // "thrown" | "solved"
		unsigned int RoundThrown = 0;
		unsigned int RoundSolved = 0;
		bool Ok = false;
		std::string ResultSummary;
		std::map<std::string, unsigned int> StubBaseCounts;
	};
	static std::mutex gDemoTraceMtx;
	static std::string gDemoActiveId;
	static std::string gDemoActiveTitle;
	static unsigned int gDemoTotalSteps = 0;
	static unsigned int gDemoSessionSeq = 0;
	static bool gDemoSessionFinished = false;
	static std::vector<SvcDemoStepRec> gDemoSteps;

	void SvcDemoTraceReset()
	{
		std::lock_guard<std::mutex> L(gDemoTraceMtx);
		gDemoActiveId.clear();
		gDemoActiveTitle.clear();
		gDemoTotalSteps = 0;
		gDemoSessionFinished = false;
		gDemoSteps.clear();
	}

	void SvcDemoTraceSnapshot(
		std::string& OutDemoId,
		std::string& OutDemoTitle,
		unsigned int& OutTotalSteps,
		bool& OutFinished,
		std::vector<unsigned int>& OutIdxs,
		std::vector<std::string>& OutStepKeys,
		std::vector<std::string>& OutProblems,
		std::vector<std::string>& OutArgs,
		std::vector<std::string>& OutPhases,
		std::vector<unsigned int>& OutRThrown,
		std::vector<unsigned int>& OutRSolved,
		std::vector<bool>& OutOks,
		std::vector<std::string>& OutResults)
	{
		std::lock_guard<std::mutex> L(gDemoTraceMtx);
		OutDemoId = gDemoActiveId;
		OutDemoTitle = gDemoActiveTitle;
		OutTotalSteps = gDemoTotalSteps;
		OutFinished = gDemoSessionFinished;
		OutIdxs.clear(); OutStepKeys.clear(); OutProblems.clear();
		OutArgs.clear(); OutPhases.clear(); OutRThrown.clear();
		OutRSolved.clear(); OutOks.clear(); OutResults.clear();
		for (size_t I = 0; I < gDemoSteps.size(); I++) {
			const SvcDemoStepRec& S = gDemoSteps[I];
			OutIdxs.push_back(S.StepIndex);
			OutStepKeys.push_back(S.StepKey);
			OutProblems.push_back(S.ProblemKey);
			OutArgs.push_back(S.ArgsSummary);
			OutPhases.push_back(S.Phase);
			OutRThrown.push_back(S.RoundThrown);
			OutRSolved.push_back(S.RoundSolved);
			OutOks.push_back(S.Ok);
			OutResults.push_back(S.ResultSummary);
		}
	}

	static unsigned int SvcReadElemAsUInt(Element& E, bool* OutValid = nullptr)
	{
		if (OutValid) *OutValid = false;
		if (NullElementSetTest(E, NullElementSet) || E.KeySpace == nullptr || E.Size == 0) return 0;
		if (E.Size == sizeof(bool) && BoolSetTest(E, BoolSet)) {
			if (OutValid) *OutValid = true;
			return GetBoolElement(E) ? 1u : 0u;
		}
		if (E.Size == sizeof(unsigned int)) {
			const unsigned char* B = (const unsigned char*)E.KeySpace;
			bool Asc3 = (B[0] >= '0' && B[0] <= '9') &&
				(B[1] >= '0' && B[1] <= '9') &&
				(B[2] >= '0' && B[2] <= '9') && B[3] == 0;
			if (!Asc3) {
				if (OutValid) *OutValid = true;
				return GetUIntElement(E);
			}
		}
		if (E.Size == 2 * sizeof(Element)) {
			const unsigned char* B = (const unsigned char*)E.KeySpace;
			bool TailZero = true;
			for (size_t Z = sizeof(unsigned int); Z < E.Size; Z++) {
				if (B[Z] != 0) { TailZero = false; break; }
			}
			if (TailZero) {
				if (OutValid) *OutValid = true;
				return *(const unsigned int*)E.KeySpace;
			}
		}
		std::string S = CalcStreamStr(E);
		if (!S.empty()) {
			if (S == "true" || S == "True") { if (OutValid) *OutValid = true; return 1u; }
			if (S == "false" || S == "False") { if (OutValid) *OutValid = true; return 0u; }
			char* EndP = nullptr;
			unsigned long V = strtoul(S.c_str(), &EndP, 10);
			if (EndP != S.c_str() && *EndP == '\0') {
				if (OutValid) *OutValid = true;
				return (unsigned int)V;
			}
		}
		return 0;
	}

	static std::vector<std::string> SvcSplitChar(const std::string& S, char Sep)
	{
		std::vector<std::string> Out;
		size_t Start = 0;
		while (Start <= S.size()) {
			size_t P = S.find(Sep, Start);
			if (P == std::string::npos) {
				if (Start < S.size()) Out.push_back(S.substr(Start));
				break;
			}
			if (P > Start) Out.push_back(S.substr(Start, P - Start));
			Start = P + 1;
		}
		return Out;
	}

	bool DemoStageBeginFunction(Element& Domain, Element& Range)
	{
		std::string DemoId = "demo";
		std::string Title = "DemoCase";
		unsigned int Total = 1;
		if (ElementOrderSetTest(Domain, ElementOrderSet)) {
			unsigned int N = GetEleOrderSize(Domain);
			if (N > 0) DemoId = CalcStreamStr(GetEleOrder(Domain, 0));
			if (N > 1) Title = CalcStreamStr(GetEleOrder(Domain, 1));
			if (N > 2) Total = SvcReadElemAsUInt(GetEleOrder(Domain, 2));
		}
		else {
			DemoId = CalcStreamStr(Domain);
		}
		unsigned int Seq = 1;
		{
			std::lock_guard<std::mutex> L(gDemoTraceMtx);
			gDemoSessionSeq++;
			Seq = gDemoSessionSeq;
			gDemoActiveId = DemoId;
			gDemoActiveTitle = Title;
			gDemoTotalSteps = Total;
			gDemoSessionFinished = false;
			gDemoSteps.clear();
		}
		if (!NullElementSetTest(Range, NullElementSet)) ReleaseElementFunction(EmptyElement, Range);
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = Seq;
		return true;
	}

	bool SvcSandboxWriteVarSISlot(Element& EnvOrEng, unsigned int ItemUInt, bool IsStr,
		unsigned int ValU, const std::string& ValS);

	static bool SvcMatchWantPipeSpec(const std::string& WantSpec, unsigned int GotV)
	{
		size_t Start = 0;
		while (Start <= WantSpec.size()) {
			size_t P = WantSpec.find('|', Start);
			std::string Tok = (P == std::string::npos) ? WantSpec.substr(Start) : WantSpec.substr(Start, P - Start);
			if (!Tok.empty()) {
				unsigned int WV = 0;
				if (Tok == "true" || Tok == "True") WV = 1u;
				else if (Tok == "false" || Tok == "False") WV = 0u;
				else WV = (unsigned int)strtoul(Tok.c_str(), nullptr, 10);
				if (GotV == WV) return true;
			}
			if (P == std::string::npos) break;
			Start = P + 1;
		}
		return false;
	}

	bool DemoThrowPrepareFunction(Element& Domain, Element& Range)
	{
		std::string DemoId, StepKey, ProblemKey, SpecStr;
		if (ElementOrderSetTest(Domain, ElementOrderSet)) {
			unsigned int N = GetEleOrderSize(Domain);
			if (N > 0) DemoId = CalcStreamStr(GetEleOrder(Domain, 0));
			if (N > 1) StepKey = CalcStreamStr(GetEleOrder(Domain, 1));
			if (N > 2) ProblemKey = CalcStreamStr(GetEleOrder(Domain, 2));
			if (N > 3) SpecStr = CalcStreamStr(GetEleOrder(Domain, 3));
		}

		std::string ArgsDisp;
		std::map<std::string, unsigned int> BaseCounts;
		Element* EngP = SvcMaintainEngineRef();

		if (!SpecStr.empty() && SpecStr != "none") {
			std::vector<std::string> Clauses = SvcSplitChar(SpecStr, ';');
			for (size_t CI = 0; CI < Clauses.size(); CI++) {
				const std::string& Cl = Clauses[CI];
				if (Cl.compare(0, 5, "args:") == 0 || Cl.compare(0, 5, "disp:") == 0) {
					bool OnlyDisp = (Cl.compare(0, 5, "disp:") == 0);
					std::vector<std::string> Pairs = SvcSplitChar(Cl.substr(5), ',');
					for (size_t PI = 0; PI < Pairs.size(); PI++) {
						size_t Eq = Pairs[PI].find('=');
						if (Eq == std::string::npos || Eq == 0) continue;
						std::string K = Pairs[PI].substr(0, Eq);
						std::string VStr = Pairs[PI].substr(Eq + 1);
						if (OnlyDisp) {
							if (!ArgsDisp.empty()) ArgsDisp += ", ";
							ArgsDisp += K + "=" + VStr;
							continue;
						}
						unsigned int V = 0;
						if (VStr == "true" || VStr == "True") V = 1u;
						else if (VStr == "false" || VStr == "False") V = 0u;
						else V = (unsigned int)strtoul(VStr.c_str(), nullptr, 10);
						if (EngP != nullptr) {
							try { SvcSandboxWriteVarUInt(*EngP, K, V); } catch (...) {}
						}
						// Only display clean logical param names (not S1_... internal mirror slots)
						if (!(K.size() > 3 && K[0] == 'S' && K[1] >= '1' && K[1] <= '9' && (K[2] == '_' || (K[2] >= '0' && K[2] <= '9' && K[3] == '_')))) {
							if (!ArgsDisp.empty()) ArgsDisp += ", ";
							ArgsDisp += K + "=" + VStr;
						}
					}
				}
				else if (Cl.compare(0, 7, "siuint:") == 0) {
					std::vector<std::string> Pairs = SvcSplitChar(Cl.substr(7), ',');
					for (size_t PI = 0; PI < Pairs.size(); PI++) {
						size_t Eq = Pairs[PI].find('=');
						if (Eq == std::string::npos || Eq == 0) continue;
						unsigned int SIU = (unsigned int)strtoul(Pairs[PI].substr(0, Eq).c_str(), nullptr, 10);
						unsigned int V = (unsigned int)strtoul(Pairs[PI].substr(Eq + 1).c_str(), nullptr, 10);
						if (EngP != nullptr && SIU != 0) {
							try { SvcSandboxWriteVarSISlot(*EngP, SIU, false, V, std::string()); } catch (...) {}
						}
					}
				}
				else if (Cl.compare(0, 6, "sistr:") == 0) {
					std::vector<std::string> Pairs = SvcSplitChar(Cl.substr(6), ',');
					for (size_t PI = 0; PI < Pairs.size(); PI++) {
						size_t Eq = Pairs[PI].find('=');
						if (Eq == std::string::npos || Eq == 0) continue;
						unsigned int SIU = (unsigned int)strtoul(Pairs[PI].substr(0, Eq).c_str(), nullptr, 10);
						std::string VS = Pairs[PI].substr(Eq + 1);
						if (EngP != nullptr && SIU != 0) {
							try { SvcSandboxWriteVarSISlot(*EngP, SIU, true, 0u, VS); } catch (...) {}
						}
					}
				}
				else if (Cl.compare(0, 6, "stubs:") == 0) {
					std::vector<std::string> Pairs = SvcSplitChar(Cl.substr(6), ',');
					for (size_t PI = 0; PI < Pairs.size(); PI++) {
						std::string Item = Pairs[PI];
						size_t Eq = Item.find('=');
						std::string ChildKey = (Eq == std::string::npos) ? Item : Item.substr(0, Eq);
						std::string Rest = (Eq == std::string::npos) ? std::string() : Item.substr(Eq + 1);
						if (ChildKey.empty()) continue;
						BaseCounts[ChildKey] = SvcDbgSimGetCount(ChildKey, nullptr);
						size_t At = Rest.find('@');
						if (At != std::string::npos && At + 1 < Rest.size()) {
							std::string OutS = Rest.substr(At + 1);
							bool IsB = (OutS == "true" || OutS == "false" || OutS == "True" || OutS == "False");
							unsigned int OV = IsB
								? ((OutS == "true" || OutS == "True") ? 1u : 0u)
								: (unsigned int)strtoul(OutS.c_str(), nullptr, 10);
							std::map<std::string, unsigned int> EmptySide;
							SvcDbgSimConfigSet(ChildKey, true, IsB, OV, EmptySide);
						}
						else {
							std::map<std::string, unsigned int> EmptySide;
							SvcDbgSimConfigSet(ChildKey, false, false, 1u, EmptySide);
						}
					}
				}
			}
		}

		unsigned int StepIdx = 1;
		unsigned int CurRnd = SvcGetCurrentSandboxStepCount() + 1u;
		{
			std::lock_guard<std::mutex> L(gDemoTraceMtx);
			if (gDemoActiveId.empty() && !DemoId.empty()) gDemoActiveId = DemoId;
			bool Updated = false;
			for (size_t I = 0; I < gDemoSteps.size(); I++) {
				if (gDemoSteps[I].StepKey == StepKey) {
					gDemoSteps[I].ProblemKey = ProblemKey;
					gDemoSteps[I].ArgsSummary = ArgsDisp;
					gDemoSteps[I].Phase = "thrown";
					gDemoSteps[I].RoundThrown = CurRnd;
					gDemoSteps[I].StubBaseCounts = BaseCounts;
					StepIdx = gDemoSteps[I].StepIndex;
					Updated = true;
					break;
				}
			}
			if (!Updated) {
				SvcDemoStepRec R;
				R.StepIndex = (unsigned int)gDemoSteps.size() + 1u;
				R.DemoId = DemoId;
				R.DemoTitle = gDemoActiveTitle;
				R.StepKey = StepKey;
				R.ProblemKey = ProblemKey;
				R.ArgsSummary = ArgsDisp;
				R.Phase = "thrown";
				R.RoundThrown = CurRnd;
				R.StubBaseCounts = BaseCounts;
				StepIdx = R.StepIndex;
				gDemoSteps.push_back(R);
			}
		}

		if (!NullElementSetTest(Range, NullElementSet)) ReleaseElementFunction(EmptyElement, Range);
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = StepIdx;
		return true;
	}

	bool DemoSolveVerifyFunction(Element& Domain, Element& Range)
	{
		std::string DemoId, StepKey, VerifyStr;
		bool HasObs = false;
		unsigned int ObsVal = 0;
		if (ElementOrderSetTest(Domain, ElementOrderSet)) {
			unsigned int N = GetEleOrderSize(Domain);
			if (N > 0) DemoId = CalcStreamStr(GetEleOrder(Domain, 0));
			if (N > 1) StepKey = CalcStreamStr(GetEleOrder(Domain, 1));
			if (N > 2) ObsVal = SvcReadElemAsUInt(GetEleOrder(Domain, 2), &HasObs);
			if (N > 3) VerifyStr = CalcStreamStr(GetEleOrder(Domain, 3));
		}

		std::map<std::string, unsigned int> BaseCounts;
		{
			std::lock_guard<std::mutex> L(gDemoTraceMtx);
			for (size_t I = 0; I < gDemoSteps.size(); I++) {
				if (gDemoSteps[I].StepKey == StepKey) {
					BaseCounts = gDemoSteps[I].StubBaseCounts;
					break;
				}
			}
		}

		bool AllOk = true;
		std::string ResSummary;
		Element* EngP = SvcMaintainEngineRef();

		if (!VerifyStr.empty() && VerifyStr != "none") {
			std::vector<std::string> Clauses = SvcSplitChar(VerifyStr, ';');
			for (size_t CI = 0; CI < Clauses.size(); CI++) {
				const std::string& Cl = Clauses[CI];
				if (Cl.compare(0, 4, "out:") == 0) {
					std::string Body = Cl.substr(4);
					size_t Eq = Body.find('=');
					std::string OutLbl = (Eq == std::string::npos) ? std::string("out") : Body.substr(0, Eq);
					std::string WantS = (Eq == std::string::npos) ? Body : Body.substr(Eq + 1);
					unsigned int GotV = ObsVal;
					bool GotOk = HasObs;
					if (!GotOk && EngP != nullptr && Eq != std::string::npos) {
						GotOk = SvcSandboxReadVarUInt(*EngP, OutLbl, -1, GotV);
					}
					bool Match = GotOk && SvcMatchWantPipeSpec(WantS, GotV);
					if (!Match) AllOk = false;
					if (!ResSummary.empty()) ResSummary += ", ";
					ResSummary += OutLbl + "=" + (GotOk ? std::to_string(GotV) : std::string("?"));
				}
				else if (Cl.compare(0, 6, "slots:") == 0) {
					std::vector<std::string> Pairs = SvcSplitChar(Cl.substr(6), ',');
					for (size_t PI = 0; PI < Pairs.size(); PI++) {
						size_t Eq = Pairs[PI].find('=');
						if (Eq == std::string::npos || Eq == 0) continue;
						std::string K = Pairs[PI].substr(0, Eq);
						std::string WantS = Pairs[PI].substr(Eq + 1);
						unsigned int GotV = 0;
						bool GotOk = false;
						if (EngP != nullptr) {
							try { GotOk = SvcSandboxReadVarUInt(*EngP, K, -1, GotV); } catch (...) { GotOk = false; }
						}
						if (!GotOk && HasObs) {
							GotV = ObsVal;
							GotOk = true;
						}
						bool Match = GotOk && SvcMatchWantPipeSpec(WantS, GotV);
						if (!Match) AllOk = false;
						if (!ResSummary.empty()) ResSummary += ", ";
						ResSummary += K + "=" + (GotOk ? std::to_string(GotV) : std::string("?"));
					}
				}
				else if (Cl.compare(0, 6, "stubs:") == 0) {
					std::vector<std::string> Pairs = SvcSplitChar(Cl.substr(6), ',');
					for (size_t PI = 0; PI < Pairs.size(); PI++) {
						size_t Eq = Pairs[PI].find('=');
						std::string SK = (Eq == std::string::npos) ? Pairs[PI] : Pairs[PI].substr(0, Eq);
						unsigned int MinC = (Eq == std::string::npos) ? 1u : (unsigned int)strtoul(Pairs[PI].substr(Eq + 1).c_str(), nullptr, 10);
						if (SK.empty()) continue;
						unsigned int CurC = SvcDbgSimGetCount(SK, nullptr);
						unsigned int BaseC = 0;
						auto ItB = BaseCounts.find(SK);
						if (ItB != BaseCounts.end()) BaseC = ItB->second;
						unsigned int Delta = (CurC >= BaseC) ? (CurC - BaseC) : CurC;
						if (Delta < MinC) AllOk = false;
						if (!ResSummary.empty()) ResSummary += ", ";
						ResSummary += SK + "x" + std::to_string(Delta);
					}
				}
			}
		}
		else if (HasObs) {
			ResSummary = "out=" + std::to_string(ObsVal);
		}
		else {
			ResSummary = "converged";
		}

		unsigned int CurRnd = SvcGetCurrentSandboxStepCount() + 1u;
		{
			std::lock_guard<std::mutex> L(gDemoTraceMtx);
			for (size_t I = 0; I < gDemoSteps.size(); I++) {
				if (gDemoSteps[I].StepKey == StepKey) {
					gDemoSteps[I].Phase = "solved";
					gDemoSteps[I].RoundSolved = CurRnd;
					gDemoSteps[I].Ok = AllOk;
					gDemoSteps[I].ResultSummary = ResSummary;
					break;
				}
			}
		}

		if (!NullElementSetTest(Range, NullElementSet)) ReleaseElementFunction(EmptyElement, Range);
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = AllOk ? 1u : 0u;
		return true;
	}

	bool DemoStageFinalizeFunction(Element& Domain, Element& Range)
	{
		unsigned int ExpectedTotal = 0;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && GetEleOrderSize(Domain) > 1) {
			ExpectedTotal = SvcReadElemAsUInt(GetEleOrder(Domain, 1));
		}
		unsigned int PassedSteps = 0;
		{
			std::lock_guard<std::mutex> L(gDemoTraceMtx);
			if (ExpectedTotal > 0) gDemoTotalSteps = ExpectedTotal;
			for (size_t I = 0; I < gDemoSteps.size(); I++) {
				if (gDemoSteps[I].Phase == "solved" && gDemoSteps[I].Ok) {
					PassedSteps++;
				}
			}
			gDemoSessionFinished = true;
		}
		if (!NullElementSetTest(Range, NullElementSet)) ReleaseElementFunction(EmptyElement, Range);
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = PassedSteps;
		return true;
	}

	bool DemoCaseCatalogQueryFunction(Element& Domain, Element& Range)
	{
		std::string Filter;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && GetEleOrderSize(Domain) > 0) {
			Filter = CalcStreamStr(GetEleOrder(Domain, 0));
		}
		else {
			Filter = CalcStreamStr(Domain);
		}
		unsigned int DemoKbCnt = 0;
		unsigned int DemoSolCnt = 0;
		const char* Roots[2] = { "..\\..\\KRS\\", "KRS\\" };
		for (unsigned int R = 0; R < 2; R++) {
			std::string Pat = std::string(Roots[R]) + "*_Demo_KRS";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pat.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) continue;
			do {
				if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
				std::string DirName(FD.cFileName);
				if (!Filter.empty() && Filter != "ALL" && Filter != "*" && DirName.find(Filter) == std::string::npos) {
					continue;
				}
				DemoKbCnt++;
				std::string SolPat = std::string(Roots[R]) + DirName + "\\solutions\\*.lan";
				WIN32_FIND_DATAA SFD;
				HANDLE SH = FindFirstFileA(SolPat.c_str(), &SFD);
				if (SH != INVALID_HANDLE_VALUE) {
					do {
						if ((SFD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) DemoSolCnt++;
					} while (FindNextFileA(SH, &SFD));
					FindClose(SH);
				}
			} while (FindNextFileA(H, &FD));
			FindClose(H);
			if (DemoKbCnt > 0) break;
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		GetUIntElement(U) = DemoKbCnt > 0 ? 1u : 0u;
		CopyElementFunction(U, GetEleOrder(Range, 0));
		GetUIntElement(U) = DemoKbCnt;
		CopyElementFunction(U, GetEleOrder(Range, 1));
		GetUIntElement(U) = DemoSolCnt;
		CopyElementFunction(U, GetEleOrder(Range, 2));
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	enum SvcCategorySlotIndex : unsigned int {
		CatSlot_0 = 0,
		CatSlot_1 = 1,
		CatSlot_2 = 2,
		CatSlot_3 = 3,
		CatSlot_4 = 4,
		CatSlot_5 = 5,
		CatSlot_6 = 6,
	};

	static void SvcCatExtractTargetArg(Element& Arg, unsigned int& OutEntry, std::string& OutQuery)
	{
		OutEntry = 0;
		OutQuery.clear();
		if (Arg.KeySpace == nullptr || Arg.Size == 0) return;
		if (Arg.Size == sizeof(unsigned int)) {
			const unsigned char* B = (const unsigned char*)Arg.KeySpace;
			unsigned int V = GetUIntElement(Arg);
			bool Printable3 = (B[0] >= 0x20 && B[0] < 0x7F) &&
				(B[1] >= 0x20 && B[1] < 0x7F) &&
				(B[2] >= 0x20 && B[2] < 0x7F) && B[3] == 0;
			if (!Printable3 && (V == 2u || (V >= 0x10000u && V <= 0xFFFFFFu))) {
				OutEntry = V;
				return;
			}
		}
		OutQuery = CalcStreamStr(Arg);
		if (!OutQuery.empty()) {
			bool AllDigits = true;
			for (size_t I = 0; I < OutQuery.size(); I++) {
				if (OutQuery[I] < '0' || OutQuery[I] > '9') { AllDigits = false; break; }
			}
			if (AllDigits) {
				unsigned int Parsed = (unsigned int)strtoul(OutQuery.c_str(), nullptr, 10);
				if (Parsed == 2u || Parsed >= 0x10000u) OutEntry = Parsed;
			}
		}
	}

	bool CategoryProbeFunction(Element& Domain, Element& Range)
	{
		unsigned int TargetEntry = 0;
		std::string TargetQuery;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && GetEleOrderSize(Domain) > CatSlot_0) {
			SvcCatExtractTargetArg(GetEleOrder(Domain, CatSlot_0), TargetEntry, TargetQuery);
		}
		else {
			SvcCatExtractTargetArg(Domain, TargetEntry, TargetQuery);
		}

		SvcCategoryKbState St;
		bool Ok = SvcCategoryProbeImpl(TargetEntry, TargetQuery, St);
		std::string ProfileJson = std::string("{\"entry\":") + std::to_string(St.Entry) +
			",\"context\":" + std::to_string(St.Context) +
			",\"dir\":\"" + St.Dir + "\"" +
			",\"objects\":" + std::to_string(St.ObjCount) +
			",\"solutions\":" + std::to_string(St.SolCount) +
			",\"categorySI\":" + std::to_string(St.CategorySI) +
			",\"domain\":\"" + St.DomainTag + "\"}";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 7;
		UIntNewElementOrderFunction(U, Range);
		GetUIntElement(U) = Ok ? 1u : 0u;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_0));
		GetUIntElement(U) = St.Entry;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_1));
		GetUIntElement(U) = St.Context;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_2));
		GetUIntElement(U) = St.ObjCount;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_3));
		GetUIntElement(U) = St.SolCount;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_4));
		GetUIntElement(U) = St.CategorySI != 0 ? 1u : 0u;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_5));
		ReleaseElementFunction(EmptyElement, U);
		DbgMakeBytesE(ProfileJson.c_str(), (unsigned int)ProfileJson.size() + 1,
			GetEleOrder(Range, CatSlot_6));
		return true;
	}

	bool CategoryBoundaryCheckFunction(Element& Domain, Element& Range)
	{
		unsigned int TargetEntry = 0;
		std::string TargetQuery, QuerySym;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && GetEleOrderSize(Domain) > CatSlot_1) {
			SvcCatExtractTargetArg(GetEleOrder(Domain, CatSlot_0), TargetEntry, TargetQuery);
			QuerySym = CalcStreamStr(GetEleOrder(Domain, CatSlot_1));
		}
		SvcCategoryCheckResult Res;
		SvcCategoryCheckImpl(TargetEntry, TargetQuery, QuerySym, Res);
		if (Res.Reason.empty()) Res.Reason = "bad_params";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		GetUIntElement(U) = Res.Verdict;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_0));
		GetUIntElement(U) = Res.OwnerEntry;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_1));
		GetUIntElement(U) = Res.DelegateEntry;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_2));
		ReleaseElementFunction(EmptyElement, U);
		DbgMakeBytesE(Res.Reason.c_str(), (unsigned int)Res.Reason.size() + 1,
			GetEleOrder(Range, CatSlot_3));
		return true;
	}

	bool CategorySyncFunction(Element& Domain, Element& Range)
	{
		unsigned int TargetEntry = 0;
		std::string TargetQuery, DomainTag, ScopeJson, ServicesJson, BoundaryJson;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && GetEleOrderSize(Domain) > CatSlot_4) {
			SvcCatExtractTargetArg(GetEleOrder(Domain, CatSlot_0), TargetEntry, TargetQuery);
			DomainTag = CalcStreamStr(GetEleOrder(Domain, CatSlot_1));
			ScopeJson = CalcStreamStr(GetEleOrder(Domain, CatSlot_2));
			ServicesJson = CalcStreamStr(GetEleOrder(Domain, CatSlot_3));
			BoundaryJson = CalcStreamStr(GetEleOrder(Domain, CatSlot_4));
		}
		if (TargetEntry == 0 && !TargetQuery.empty()) {
			SvcCategoryKbState Tmp;
			if (SvcCategoryProbeImpl(0, TargetQuery, Tmp)) TargetEntry = Tmp.Entry;
		}
		SvcCategorySyncResult Res;
		SvcCategorySyncImpl(TargetEntry, DomainTag, ScopeJson, ServicesJson,
			BoundaryJson, "", false, Res);

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		GetUIntElement(U) = Res.Ok;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_0));
		GetUIntElement(U) = Res.CategorySI;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_1));
		GetUIntElement(U) = Res.Verified;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_2));
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	bool CategoryAuditFunction(Element& Domain, Element& Range)
	{
		unsigned int TargetEntry = 0;
		std::string TargetQuery;
		if (ElementOrderSetTest(Domain, ElementOrderSet) && GetEleOrderSize(Domain) > CatSlot_0) {
			SvcCatExtractTargetArg(GetEleOrder(Domain, CatSlot_0), TargetEntry, TargetQuery);
		}
		else {
			SvcCatExtractTargetArg(Domain, TargetEntry, TargetQuery);
		}
		SvcCategoryAuditResult Res;
		SvcCategoryAuditImpl(TargetEntry, TargetQuery, Res);
		if (Res.Summary.empty()) Res.Summary = "audit_unavailable";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		GetUIntElement(U) = Res.Ok;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_0));
		GetUIntElement(U) = Res.CategorySI;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_1));
		GetUIntElement(U) = Res.DriftCode;
		CopyElementFunction(U, GetEleOrder(Range, CatSlot_2));
		ReleaseElementFunction(EmptyElement, U);
		DbgMakeBytesE(Res.Summary.c_str(), (unsigned int)Res.Summary.size() + 1,
			GetEleOrder(Range, CatSlot_3));
		return true;
	}

} // namespace Q_A

// 必须以 extern "C" 导出：UMSO 按未修饰名解析原语靠 DLL 导出符号（与 ServiceKBaseList 等同写法）。
extern "C" {
	__declspec(dllexport) Q_A::Map UiDataFetch(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiDataFetchFunction);
	__declspec(dllexport) Q_A::Map CalcDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::CalcDebugSimFunction);
	__declspec(dllexport) Q_A::Map MathDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::MathDebugSimFunction);
	__declspec(dllexport) Q_A::Map LogicDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::LogicDebugSimFunction);
	__declspec(dllexport) Q_A::Map ParadigmDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::ParadigmDebugSimFunction);
	__declspec(dllexport) Q_A::Map SubAgentDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::SubAgentDebugSimFunction);
	__declspec(dllexport) Q_A::Map ImGuiDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::ImGuiDebugSimFunction);
	__declspec(dllexport) Q_A::Map MonitorDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::MonitorDebugSimFunction);
	__declspec(dllexport) Q_A::Map UiFrameDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::UiFrameDebugSimFunction);
	__declspec(dllexport) Q_A::Map ContextDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::ContextDebugSimFunction);
	__declspec(dllexport) Q_A::Map FilterDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::FilterDebugSimFunction);
	__declspec(dllexport) Q_A::Map AssistDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::AssistDebugSimFunction);
	__declspec(dllexport) Q_A::Map WorkshopDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::WorkshopDebugSimFunction);
	__declspec(dllexport) Q_A::Map ServiceDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::ServiceDebugSimFunction);
	__declspec(dllexport) Q_A::Map ZeroPollingDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::ZeroPollingDebugSimFunction);
	__declspec(dllexport) Q_A::Map QfmDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::QfmDebugSimFunction);
	__declspec(dllexport) Q_A::Map ConstantDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::ConstantDebugSimFunction);
	__declspec(dllexport) Q_A::Map CategoryDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::CategoryDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBEntryDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBEntryDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBLoadFlowDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBLoadFlowDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBDependDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBDependDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBCommDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBCommDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBSyncDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBSyncDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBVersionDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBVersionDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBPublishDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBPublishDebugSimFunction);
	__declspec(dllexport) Q_A::Map KBUnloadFlowDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBUnloadFlowDebugSimFunction);
	__declspec(dllexport) Q_A::Map MapOverviewDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::MapOverviewDebugSimFunction);
	__declspec(dllexport) Q_A::Map SolutionOverviewDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::SolutionOverviewDebugSimFunction);
	__declspec(dllexport) Q_A::Map DebugSuiteDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::DebugSuiteDebugSimFunction);
	__declspec(dllexport) Q_A::Map DemoCaseDebugSim(
		&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::DemoCaseDebugSimFunction);
	__declspec(dllexport) Q_A::Map DemoStageBegin(
		&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::DemoStageBeginFunction);
	__declspec(dllexport) Q_A::Map DemoThrowPrepare(
		&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::DemoThrowPrepareFunction);
	__declspec(dllexport) Q_A::Map DemoSolveVerify(
		&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::DemoSolveVerifyFunction);
	__declspec(dllexport) Q_A::Map DemoStageFinalize(
		&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::DemoStageFinalizeFunction);
	__declspec(dllexport) Q_A::Map DemoCaseCatalogQuery(
		&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::DemoCaseCatalogQueryFunction);
	__declspec(dllexport) Q_A::Map CategoryProbe(
		&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::CategoryProbeFunction);
	__declspec(dllexport) Q_A::Map CategoryBoundaryCheck(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::CategoryBoundaryCheckFunction);
	__declspec(dllexport) Q_A::Map CategorySync(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::CategorySyncFunction);
	__declspec(dllexport) Q_A::Map CategoryAudit(
		&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::CategoryAuditFunction);
}

namespace Q_A {
	// 维护原语在表之后定义，这里先声明（表里要用到它的 Map 对象）。
	extern Map ServiceQuestionFlowMaintain;

	static struct { const char* Name; Map* Ptr; } SvcPMapTable[] = {
		{ "ServicePack", &ServicePack },
		{ "ServiceEncode", &ServiceEncode },
		{ "ServiceDecode", &ServiceDecode },
		{ "ServiceRequestNext", &ServiceRequestNext },
		{ "ServiceRespond", &ServiceRespond },
		{ "ServiceField", &ServiceField },
		{ "ServiceOrderItem", &ServiceOrderItem },
		{ "ServiceOrderItemKeep", &ServiceOrderItemKeep },
		{ "ServiceFieldEq", &ServiceFieldEq },
		{ "ServiceResponseMake", &ServiceResponseMake },
		{ "ServiceOr", &ServiceOr },
		{ "ServiceNot", &ServiceNot },
		{ "ServiceAnd", &ServiceAnd },
		{ "ServiceKBaseList", &ServiceKBaseList },
		// Knowledge-base access for scripts. SvcPMapTable is the table the
		// node resolver actually reads; registering a Map only in the other
		// dictionaries makes the node spin to done without ever running.
		{ "KBOpFindLibrary", &KBOpFindLibrary },
		{ "KBOpFindObject", &KBOpFindObject },
		{ "KBOpFetch", &KBOpFetch },
		{ "UiDataFetch", &UiDataFetch },
		{ "ServiceKBaseObjects", &ServiceKBaseObjects },
		{ "ServiceKBaseObject", &ServiceKBaseObject },
		{ "ServiceInspectContexts", &ServiceInspectContexts },
		{ "ServiceInspectQFlow", &ServiceInspectQFlow },
		{ "ServiceInspectQFlowGuarded", &ServiceInspectQFlowGuarded },
		{ "ServiceInspectMachine", &ServiceInspectMachine },
		{ "ServiceRouteLoad", &ServiceRouteLoad },
		{ "ServiceRouteFilter", &ServiceRouteFilter },
		{ "ServiceRouteMatch", &ServiceRouteMatch },
		{ "ServiceRouteDomain", &ServiceRouteDomain },
		{ "ServiceGateBusy", &ServiceGateBusy },
		{ "ServiceGateMark", &ServiceGateMark },
		{ "BootstrapPostInspireQuestion", &BootstrapPostInspireQuestion },
		{ "BootstrapInspireTask", &BootstrapInspireTask },
		{ "BootstrapPostIf", &BootstrapPostIf },
		{ "BootstrapWaitInspireDrain", &BootstrapWaitInspireDrain },
		{ "BootstrapSetBool", &BootstrapSetBool },
		{ "BootstrapClearBool", &BootstrapClearBool },
		{ "BootstrapSemTryAcquire", &BootstrapSemTryAcquire },
		{ "BootstrapSemRelease", &BootstrapSemRelease },
		{ "BootstrapCatchInspire", &BootstrapCatchInspire },
		{ "BootstrapConstructSolution", &BootstrapConstructSolution },
		{ "DbgCatchKeyedPending", &DbgCatchKeyedPending },
		{ "BootstrapBuildKeyedSolution", &BootstrapBuildKeyedSolution },
		{ "BootstrapSetEngineExit", &BootstrapSetEngineExit },
		{ "BootstrapAttachInspireSolutions", &BootstrapAttachInspireSolutions },
		{ "BootstrapDetachInspireSolutions", &BootstrapDetachInspireSolutions },
		{ "FilterApplyAllowLoad", &FilterApplyAllowLoad },
		// E_S_M core maps
		{ "CopyElement", &CopyElement },
		{ "NewOrderedPair", &NewOrderedPair },
		{ "PutPairFirstElement", &PutPairFirstElement },
		{ "PutPairSecoundElement", &PutPairSecoundElement },
		{ "CopyElementOrder", &CopyElementOrder },
		// Math primitives
		{ "UIntAdd", &UIntAdd }, { "UIntSub", &UIntSub }, { "UIntMul", &UIntMul },
		{ "UIntDiv", &UIntDiv }, { "UIntMod", &UIntMod }, { "UIntPow", &UIntPow },
		{ "TwoIntAdd", &TwoIntAdd }, { "TwoIntSub", &TwoIntSub }, { "TwoIntMul", &TwoIntMul },
		{ "TwoIntDiv", &TwoIntDiv }, { "IntMod", &IntMod }, { "IntPow", &IntPow },
		{ "DoubleAdd", &DoubleAdd }, { "DoubleSub", &DoubleSub },
		{ "DoubleMul", &DoubleMul }, { "DoubleDiv", &DoubleDiv },

		{ "ServiceFormSubmit", &ServiceFormSubmit },
		{ "ServiceUIntStr", &ServiceUIntStr },
		{ "ServiceFieldSeq", &ServiceFieldSeq },
		{ "ServiceQuestionFlowMaintain", &ServiceQuestionFlowMaintain },
		{ "ServiceFormReceipt", &ServiceFormReceipt },
		{ "CalcParseExpr", &CalcParseExpr },
		{ "CalcPostKeyedTask", &CalcPostKeyedTask },
		{ "CalcPostKeyedIf", &CalcPostKeyedIf },
		{ "UIntFromStream", &UIntFromStream },
		{ "IntFromStream", &IntFromStream },
		{ "DoubleFromStream", &DoubleFromStream },
		{ "CalcUIntStr", &CalcUIntStr },
		{ "CalcIntStr", &CalcIntStr },
		{ "IntIsZero", &IntIsZero },
		{ "CalcWaitItem", &CalcWaitItem },
		{ "ConstantLoginUInt", &ConstantLoginUInt },
		// Dedicated *_Debug_KRS simulation primitives (for subgraph replacement)
		{ "CalcDebugSim", &CalcDebugSim },
		{ "MathDebugSim", &MathDebugSim },
		{ "LogicDebugSim", &LogicDebugSim },
		{ "ParadigmDebugSim", &ParadigmDebugSim },
		{ "SubAgentDebugSim", &SubAgentDebugSim },
		{ "ImGuiDebugSim", &ImGuiDebugSim },
		{ "MonitorDebugSim", &MonitorDebugSim },
		{ "UiFrameDebugSim", &UiFrameDebugSim },
		{ "ContextDebugSim", &ContextDebugSim },
		{ "FilterDebugSim", &FilterDebugSim },
		{ "AssistDebugSim", &AssistDebugSim },
		{ "WorkshopDebugSim", &WorkshopDebugSim },
		{ "ServiceDebugSim", &ServiceDebugSim },
		{ "ZeroPollingDebugSim", &ZeroPollingDebugSim },
		{ "QfmDebugSim", &QfmDebugSim },
		{ "ConstantDebugSim", &ConstantDebugSim },
		{ "CategoryDebugSim", &CategoryDebugSim },
		{ "KBEntryDebugSim", &KBEntryDebugSim },
		{ "KBLoadFlowDebugSim", &KBLoadFlowDebugSim },
		{ "KBDependDebugSim", &KBDependDebugSim },
		{ "KBCommDebugSim", &KBCommDebugSim },
		{ "KBSyncDebugSim", &KBSyncDebugSim },
		{ "KBVersionDebugSim", &KBVersionDebugSim },
		{ "KBPublishDebugSim", &KBPublishDebugSim },
		{ "KBUnloadFlowDebugSim", &KBUnloadFlowDebugSim },
		// CategoryService_KRS primitives
		{ "CategoryProbe", &CategoryProbe },
		{ "CategoryBoundaryCheck", &CategoryBoundaryCheck },
		{ "CategorySync", &CategorySync },
		{ "CategoryAudit", &CategoryAudit },
		// KBEntry_KRS primitives
		{ "KBEntryReloadCatalog", &KBEntryReloadCatalog },
		{ "KBEntryQueryRecord", &KBEntryQueryRecord },
		{ "KBEntryUpsertState", &KBEntryUpsertState },
		{ "KBEntryTryLock", &KBEntryTryLock },
		{ "KBEntryUnlock", &KBEntryUnlock },
		{ "KBEntryAllocContext", &KBEntryAllocContext },
		{ "KBEntryLoadIntentionality", &KBEntryLoadIntentionality },
		{ "KBEntryLoadPluginDll", &KBEntryLoadPluginDll },
		{ "KBEntryRegisterSolutions", &KBEntryRegisterSolutions },
		{ "KBEntryUnregisterSolutions", &KBEntryUnregisterSolutions },
		{ "KBEntryUnloadPluginDll", &KBEntryUnloadPluginDll },
		{ "KBEntryReleaseContext", &KBEntryReleaseContext },
		// KBLoadFlow_KRS primitives
		{ "KBLoadFlowEvalCandidate", &KBLoadFlowEvalCandidate },
		{ "KBTargetSpecifyResolve", &KBTargetSpecifyResolve },
		{ "KBLifecycleQueuePush", &KBLifecycleQueuePush },
		{ "KBLifecycleQueuePoll", &KBLifecycleQueuePoll },
		// KBDepend_KRS primitives
		{ "KBDependBuildTopoPlan", &KBDependBuildTopoPlan },
		{ "KBDependPlanNext", &KBDependPlanNext },
		{ "KBDependCheckReverseRefs", &KBDependCheckReverseRefs },
		{ "KBDependReleasePlan", &KBDependReleasePlan },
		{ "KBDependDrainMidPrereqs", &KBDependDrainMidPrereqs },
		// KBComm_KRS primitives
		{ "KBCommPackVerify", &KBCommPackVerify },
		{ "KBGitPing", &KBGitPing },
		{ "KBGitTransferRoster", &KBGitTransferRoster },
		{ "KBGitTransferSingleKB", &KBGitTransferSingleKB },
		{ "KBServerPing", &KBServerPing },
		{ "KBServerTransferRoster", &KBServerTransferRoster },
		{ "KBServerTransferSingleKB", &KBServerTransferSingleKB },
		// KBSync_KRS primitives
		{ "KBSyncEvalPrimaryRoute", &KBSyncEvalPrimaryRoute },
		{ "KBSyncEvalInvertedRoute", &KBSyncEvalInvertedRoute },
		{ "KBSyncAtomicCommitKB", &KBSyncAtomicCommitKB },
		{ "KBSyncCommitRoster", &KBSyncCommitRoster },
		// KBVersion_KRS primitives
		{ "KBVersionCompareTarget", &KBVersionCompareTarget },
		{ "KBVersionNextInstalled", &KBVersionNextInstalled },
		{ "KBVersionSyncLocalStamp", &KBVersionSyncLocalStamp },
		// KBPublish_KRS primitives
		{ "KBPublishValidateLocal", &KBPublishValidateLocal },
		{ "KBPublishAllocOrBumpAnchor", &KBPublishAllocOrBumpAnchor },
		{ "KBPublishExportToRegistry", &KBPublishExportToRegistry },
		// KBUnloadFlow_KRS primitives
		{ "KBUnloadFlowEvalCandidate", &KBUnloadFlowEvalCandidate },
		{ "KBUnloadFirstDependent", &KBUnloadFirstDependent },
		{ "KBUnloadDrainRemainingDeps", &KBUnloadDrainRemainingDeps },
		// MapOverview_Debug_KRS & SolutionOverview_Debug_KRS simulation primitives (real primitives load from MapOverview_Base.dll & SolutionOverview_Base.dll)
		{ "MapOverviewDebugSim", &MapOverviewDebugSim },
		{ "SolutionOverviewDebugSim", &SolutionOverviewDebugSim },
		{ "DebugSuiteDebugSim", &DebugSuiteDebugSim },
		{ "DemoCaseDebugSim", &DemoCaseDebugSim },
		// DemoCase_KRS minimal complete primitives
		{ "DemoStageBegin", &DemoStageBegin },
		{ "DemoThrowPrepare", &DemoThrowPrepare },
		{ "DemoSolveVerify", &DemoSolveVerify },
		{ "DemoStageFinalize", &DemoStageFinalize },
		{ "DemoCaseCatalogQuery", &DemoCaseCatalogQuery },
	};

	// ── 问答流图维护原语（QuestionFlowMaintain 知识库的落地算子）──────────
	// 一条语句内完成三件事，避免"禁用后推"跨越语句边界导致主流程再也推不动：
	//   1) 悬停后推（gPDZPushBackSuspend）+ 阻断自举构建（gBootstrapBuildBlock）
	//      —— 压实时地址会变，任何按地址追写链指针/新建节点的流程都会踩空；
	//   2) 持 QuestionFlowMapMutex 做 Defragment（回收已完成节点、缩小 End）；
	//   3) 解除 1) 的两道闸门，把问答流图还给主流程。
	// 轮询机的分配/执行不使用问答流图地址（它们传节点引用），因此不需要停；
	// 唯一会被地址影响的是"后推"与"构建"，正好是这里悬停的两项。
	// Domain = {} 或 {Engine}；Range = Order{ did:UInt, endBefore:UInt,
	//   endAfter:UInt, reclaimed:UInt, lazy:UInt }
	bool ServiceQuestionFlowMaintainFunction(Element& Domain, Element& Range)
	{
		extern std::atomic<bool> gPDZPushBackSuspend;
		extern std::atomic<bool> gBootstrapBuildBlock;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;

		extern Element* SvcMaintainEngineRef();   // 见文件后部：返回沙盒驻留引擎
		Element* Eng = SvcMaintainEngineRef();
		if (Eng == nullptr && GetEleOrderSize(Domain) > 0) {
			Element& D0 = GetEleOrder(Domain, 0);
			if (!NullElementSetTest(D0, NullElementSet)) Eng = &D0;
		}
		unsigned int EndB = 0, EndA = 0, Lazy = 0, Reclaimed = 0;
		bool Did = false;

		gPDZPushBackSuspend.store(true);
		gBootstrapBuildBlock.store(true);
		try {
			if (Eng != nullptr) {
				Element& QFM = GetEleOrder(*Eng, KRSPDZ_QuestionMap);
				if (!NullElementSetTest(QFM, NullElementSet) &&
					QFM.KeySpace != nullptr && QFM.Size == 3 * sizeof(Element)) {
					Element& Prm = GetEleOrder(QFM, QFM_Parameter);
					try { EndB = GetUIntElement(GetEleOrder(Prm, QFM_End)); } catch (...) {}
					try { Lazy = GetUIntElement(GetEleOrder(Prm, QFM_LazyNumber)); } catch (...) {}
					if (Lazy > EndB) {
						try { GetUIntElement(GetEleOrder(Prm, QFM_LazyNumber)) = 0; } catch (...) {}
						Lazy = 0;
					}
					bool InDemoSession = false;
					{
						std::lock_guard<std::mutex> DL(gDemoTraceMtx);
						InDemoSession = (!gDemoActiveId.empty() && !gDemoSessionFinished);
					}
					if (!InDemoSession) {
						Element NullDom;
						try { DefragmentQuestionFlowMapFunction(NullDom, QFM); }
						catch (...) {}
					}
					try { EndA = GetUIntElement(GetEleOrder(Prm, QFM_End)); } catch (...) {}
					Reclaimed = (EndB > EndA) ? (EndB - EndA) : 0;
					Did = (EndA != 0 && EndA < EndB);
				}
			}
		}
		catch (...) {}
		gBootstrapBuildBlock.store(false);
		gPDZPushBackSuspend.store(false);

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 5;
		UIntNewElementOrderFunction(U, Range);
		GetUIntElement(U) = Did ? 1u : 0u;
		CopyElementFunction(U, GetEleOrder(Range, 0));
		GetUIntElement(U) = EndB;
		CopyElementFunction(U, GetEleOrder(Range, 1));
		GetUIntElement(U) = EndA;
		CopyElementFunction(U, GetEleOrder(Range, 2));
		GetUIntElement(U) = Reclaimed;
		CopyElementFunction(U, GetEleOrder(Range, 3));
		GetUIntElement(U) = Lazy;
		CopyElementFunction(U, GetEleOrder(Range, 4));
		ReleaseElementFunction(EmptyElement, U);
		if (SvcDiagOn()) {
			fprintf(stderr, "[QFM] maintain did=%d end=%u->%u reclaimed=%u lazy=%u%c",
				(int)Did, EndB, EndA, Reclaimed, Lazy, 10);
			fflush(stderr);
		}
		return true;
	}

	Map ServiceQuestionFlowMaintain(&NullElementSet, &ElementOrderSet,
		ServiceQuestionFlowMaintainFunction);

	static Map* SvcUmsFwdLookup(Element& Domain, Element& ParaPair, Element& BoolElement);

	// Flat name->Map lookup over SvcPMapTable and SvcUmsFwdTable (engine-slot independent).
	bool ServicePrivateMapFindFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		unsigned int Count = sizeof(SvcPMapTable) / sizeof(SvcPMapTable[0]);
		bool Hit = false;
		for (unsigned int midI = 0; midI < Count; midI++) {
			Element NameEle;
			NameEle.Size = (unsigned int)strlen(SvcPMapTable[midI].Name) + 1;
			NameEle.KeySpace = (char*)SvcPMapTable[midI].Name;
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= NameEle;
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetBoolElement(BoolElement)) {
				Range.KeySpace = (char*)SvcPMapTable[midI].Ptr;
				Range.Size = sizeof(Map);
				Hit = true;
				break;
			}
		}
		if (!Hit) {
			Map* FwdP = SvcUmsFwdLookup(Domain, ParaPair, BoolElement);
			if (FwdP != nullptr) {
				Range.KeySpace = (char*)FwdP;
				Range.Size = sizeof(Map);
			}
		}
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		return true;
	}

	// Install the service private map set onto the engine (single shot).
	static bool SvcHeapChk(const char* Tag)
	{
		int R = HeapValidate(GetProcessHeap(), 0, nullptr);
		SvcDiagF("[HV] %s ok=%d%c", Tag, R, 10);
		fflush(stderr);
		return R != 0;
	}

// ===== 同模块转发 Map（脚本调用插件原语的唯一安全通道）=====
// 引擎私有表若直接持有 ImGuiCore_Base.dll 的 Map*，
// 释放时走发起模块的堆，触发 [MF] bad-free kind=FOREIGN 崩溃。
// 转发 Map 定义在本模块，堆归属正确；内部经 SvcUMSCall 按名去 UMSO 找真 Map。
bool SvcUMSCallPublic(const char* Name, Element& Dom, Element& Out);

static bool SvcUmsFwd_ImGuiInit(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInit", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInit(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInit);

static void SvcEnsureLocalBoolRange(Element& R)
{
	if (R.KeySpace == nullptr || R.Size != sizeof(bool)) {
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		NewBoolElementFunction(EmptyElement, R);
		GetBoolElement(R) = false;
	}
}

static bool SvcUmsFwd_ImGuiDestroy(Element& D, Element& R)
{
try { SvcEnsureLocalBoolRange(R); return SvcUMSCallPublic("ImGuiDestroy", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDestroy(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDestroy);

static bool SvcUmsFwd_ImGuiIsValid(Element& D, Element& R)
{
try { SvcEnsureLocalBoolRange(R); return SvcUMSCallPublic("ImGuiIsValid", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiIsValid(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiIsValid);

static bool SvcUmsFwd_ImGuiNewFrame(Element& D, Element& R)
{
try { SvcEnsureLocalBoolRange(R); return SvcUMSCallPublic("ImGuiNewFrame", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiNewFrame(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiNewFrame);

static bool SvcUmsFwd_ImGuiRender(Element& D, Element& R)
{
try { SvcEnsureLocalBoolRange(R); return SvcUMSCallPublic("ImGuiRender", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiRender(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiRender);

static bool SvcUmsFwd_ImGuiBegin(Element& D, Element& R)
{
try { SvcEnsureLocalBoolRange(R); return SvcUMSCallPublic("ImGuiBegin", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiBegin(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiBegin);

static bool SvcUmsFwd_ImGuiEnd(Element& D, Element& R)
{
try { SvcEnsureLocalBoolRange(R); return SvcUMSCallPublic("ImGuiEnd", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiEnd(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiEnd);

static bool SvcUmsFwd_ImGuiSetNextSize(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSetNextSize", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSetNextSize(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSetNextSize);

static bool SvcUmsFwd_ImGuiText(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiText", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiText(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiText);

static bool SvcUmsFwd_ImGuiTextFmt(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTextFmt", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTextFmt(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTextFmt);

static bool SvcUmsFwd_ImGuiButton(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiButton", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiButton(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiButton);

static bool SvcUmsFwd_ImGuiInputText(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInputText", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInputText(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInputText);

static bool SvcUmsFwd_ImGuiCheckbox(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiCheckbox", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiCheckbox(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiCheckbox);

static bool SvcUmsFwd_ImGuiSliderInt(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSliderInt", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSliderInt(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSliderInt);

static bool SvcUmsFwd_ImGuiSliderFloat(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSliderFloat", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSliderFloat(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSliderFloat);

static bool SvcUmsFwd_ImGuiSeparator(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSeparator", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSeparator(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSeparator);

static bool SvcUmsFwd_ImGuiSameLine(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSameLine", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSameLine(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSameLine);

static bool SvcUmsFwd_ImGuiIndent(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiIndent", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiIndent(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiIndent);

static bool SvcUmsFwd_ImGuiTree(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTree", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTree(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTree);

static bool SvcUmsFwd_ImGuiTreePop(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTreePop", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTreePop(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTreePop);

static bool SvcUmsFwd_ImGuiFrameStats(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiFrameStats", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiFrameStats(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiFrameStats);

static bool SvcUmsFwd_ImGuiTable(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTable", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTable(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTable);

static bool SvcUmsFwd_ImGuiEndTable(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiEndTable", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiEndTable(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiEndTable);

static bool SvcUmsFwd_ImGuiTableNextRow(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTableNextRow", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTableNextRow(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTableNextRow);

static bool SvcUmsFwd_ImGuiTableNextCol(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTableNextCol", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTableNextCol(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTableNextCol);

static bool SvcUmsFwd_ImGuiBeginTabBar(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiBeginTabBar", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiBeginTabBar(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiBeginTabBar);

static bool SvcUmsFwd_ImGuiEndTabBar(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiEndTabBar", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiEndTabBar(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiEndTabBar);

static bool SvcUmsFwd_ImGuiBeginTabItem(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiBeginTabItem", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiBeginTabItem(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiBeginTabItem);

static bool SvcUmsFwd_ImGuiEndTabItem(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiEndTabItem", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiEndTabItem(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiEndTabItem);

static bool SvcUmsFwd_ImGuiSplitter(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSplitter", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSplitter(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSplitter);

static bool SvcUmsFwd_ImGuiBeginChild(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiBeginChild", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiBeginChild(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiBeginChild);

static bool SvcUmsFwd_ImGuiEndChild(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiEndChild", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiEndChild(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiEndChild);

static bool SvcUmsFwd_ImGuiItemRect(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiItemRect", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiItemRect(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiItemRect);

static bool SvcUmsFwd_ImGuiSetStyleColor(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSetStyleColor", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSetStyleColor(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSetStyleColor);

static bool SvcUmsFwd_ImGuiSetStyleVar(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSetStyleVar", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSetStyleVar(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSetStyleVar);

static bool SvcUmsFwd_ImGuiTextSized(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTextSized", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTextSized(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTextSized);

static bool SvcUmsFwd_ImGuiTextWrapped(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiTextWrapped", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiTextWrapped(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiTextWrapped);

static bool SvcUmsFwd_ImGuiSelectable(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSelectable", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSelectable(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSelectable);

static bool SvcUmsFwd_ImGuiDummy(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiDummy", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDummy(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDummy);

static bool SvcUmsFwd_ImGuiSeparatorText(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiSeparatorText", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiSeparatorText(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiSeparatorText);

static bool SvcUmsFwd_ImGuiInputTextMultiline(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInputTextMultiline", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInputTextMultiline(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInputTextMultiline);

static bool SvcUmsFwd_ImGuiDrawLayer(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiDrawLayer", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDrawLayer(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDrawLayer);

static bool SvcUmsFwd_ImGuiDrawLine(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiDrawLine", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDrawLine(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDrawLine);

static bool SvcUmsFwd_ImGuiDrawCircle(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiDrawCircle", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDrawCircle(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDrawCircle);

static bool SvcUmsFwd_ImGuiDrawText(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiDrawText", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDrawText(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDrawText);

static bool SvcUmsFwd_ImGuiDrawTriangle(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiDrawTriangle", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiDrawTriangle(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiDrawTriangle);

static bool SvcUmsFwd_ImGuiCanvasInput(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiCanvasInput", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiCanvasInput(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiCanvasInput);

static bool SvcUmsFwd_ImGuiInjectMouse(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInjectMouse", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInjectMouse(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInjectMouse);

static bool SvcUmsFwd_ImGuiInjectChar(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInjectChar", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInjectChar(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInjectChar);

static bool SvcUmsFwd_ImGuiInjectClick(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInjectClick", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInjectClick(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInjectClick);

static bool SvcUmsFwd_ImGuiInjectRelease(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInjectRelease", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInjectRelease(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInjectRelease);

static bool SvcUmsFwd_ImGuiInjectWheel(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiInjectWheel", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiInjectWheel(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInjectWheel);

static bool SvcUmsFwd_ImGuiWidgetVersion(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiWidgetVersion", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiWidgetVersion(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiWidgetVersion);

static bool SvcUmsFwd_WidgetEncodeCmd(Element& D, Element& R)
{
try { return SvcUMSCallPublic("WidgetEncodeCmd", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_WidgetEncodeCmd(&NullElementSet, &NullElementSet, SvcUmsFwd_WidgetEncodeCmd);

static bool SvcUmsFwd_WidgetDecodeCmd(Element& D, Element& R)
{
try { return SvcUMSCallPublic("WidgetDecodeCmd", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_WidgetDecodeCmd(&NullElementSet, &NullElementSet, SvcUmsFwd_WidgetDecodeCmd);

static bool SvcUmsFwd_ImGuiThemeVersion(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ImGuiThemeVersion", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ImGuiThemeVersion(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiThemeVersion);

static bool SvcUmsFwd_ThemeBuildPreset(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ThemeBuildPreset", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ThemeBuildPreset(&NullElementSet, &NullElementSet, SvcUmsFwd_ThemeBuildPreset);

static bool SvcUmsFwd_ThemeLookupColor(Element& D, Element& R)
{
try { return SvcUMSCallPublic("ThemeLookupColor", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_ThemeLookupColor(&NullElementSet, &NullElementSet, SvcUmsFwd_ThemeLookupColor);

static bool SvcUmsFwd_UiRenderBegin(Element& D, Element& R)
{
try { return SvcUMSCallPublic("UiRenderBegin", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_UiRenderBegin(&NullElementSet, &NullElementSet, SvcUmsFwd_UiRenderBegin);

static bool SvcUmsFwd_UiRenderEnd(Element& D, Element& R)
{
try { return SvcUMSCallPublic("UiRenderEnd", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_UiRenderEnd(&NullElementSet, &NullElementSet, SvcUmsFwd_UiRenderEnd);

static bool SvcUmsFwd_UiRenderTree(Element& D, Element& R)
{
try { return SvcUMSCallPublic("UiRenderTree", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_UiRenderTree(&NullElementSet, &NullElementSet, SvcUmsFwd_UiRenderTree);

static bool SvcUmsFwd_UiRenderCommandCount(Element& D, Element& R)
{
try { return SvcUMSCallPublic("UiRenderCommandCount", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_UiRenderCommandCount(&NullElementSet, &NullElementSet, SvcUmsFwd_UiRenderCommandCount);

static bool SvcUmsFwd_UiRenderLastError(Element& D, Element& R)
{
try { return SvcUMSCallPublic("UiRenderLastError", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_UiRenderLastError(&NullElementSet, &NullElementSet, SvcUmsFwd_UiRenderLastError);

static bool SvcUmsFwd_SubAgentRegister(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentRegister", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentRegister(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentRegister);

static bool SvcUmsFwd_SubAgentUnregister(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentUnregister", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentUnregister(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentUnregister);

static bool SvcUmsFwd_SubAgentStart(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentStart", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentStart(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentStart);

static bool SvcUmsFwd_SubAgentStop(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentStop", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentStop(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentStop);

static bool SvcUmsFwd_SubAgentPost(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentPost", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentPost(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentPost);

static bool SvcUmsFwd_SubAgentTake(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentTake", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentTake(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentTake);

static bool SvcUmsFwd_SubAgentHeartbeat(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentHeartbeat", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentHeartbeat(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentHeartbeat);

static bool SvcUmsFwd_SubAgentList(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentList", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentList(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentList);

static bool SvcUmsFwd_SubAgentBroadcast(Element& D, Element& R)
{
try { return SvcUMSCallPublic("SubAgentBroadcast", D, R); } catch (...) { return false; }
}
static Map SvcUmsFwdMap_SubAgentBroadcast(&NullElementSet, &NullElementSet, SvcUmsFwd_SubAgentBroadcast);

#define QA_SVC_UMS_FWD_DEF(Name) \
static bool SvcUmsFwd_##Name(Element& D, Element& R) \
{ \
	try { return SvcUMSCallPublic(#Name, D, R); } catch (...) { return false; } \
} \
static Map SvcUmsFwdMap_##Name(&NullElementSet, &NullElementSet, SvcUmsFwd_##Name);

// Constant_Base
QA_SVC_UMS_FWD_DEF(ConstantLoginString)
QA_SVC_UMS_FWD_DEF(ConstantLoginSuperIndex)
QA_SVC_UMS_FWD_DEF(ConstantLoginBool)
QA_SVC_UMS_FWD_DEF(ConstantLoginEmpty)
QA_SVC_UMS_FWD_DEF(ConstantLogin8Bit)
// Context_Base
QA_SVC_UMS_FWD_DEF(ContextApply)
QA_SVC_UMS_FWD_DEF(ContextEnsure)
QA_SVC_UMS_FWD_DEF(ContextLogout)
QA_SVC_UMS_FWD_DEF(ContextSelect)
QA_SVC_UMS_FWD_DEF(ContextAssign)
QA_SVC_UMS_FWD_DEF(ContextAssignUnset)
QA_SVC_UMS_FWD_DEF(ContextInherit)
QA_SVC_UMS_FWD_DEF(ContextNew)
// ImGuiCore_Base missing exports
QA_SVC_UMS_FWD_DEF(ImGuiCoreVersion)
QA_SVC_UMS_FWD_DEF(ImGuiTextColored)
// Monitor_Base (all 11 exports unified under same-module forwarding)
QA_SVC_UMS_FWD_DEF(MonitorVersion)
QA_SVC_UMS_FWD_DEF(MonitorAttachProvider)
QA_SVC_UMS_FWD_DEF(MonitorSample)
QA_SVC_UMS_FWD_DEF(MonitorEvaluate)
QA_SVC_UMS_FWD_DEF(MonitorReport)
QA_SVC_UMS_FWD_DEF(MonitorSetPlan)
QA_SVC_UMS_FWD_DEF(MonitorGetPlan)
QA_SVC_UMS_FWD_DEF(MonitorSetSelect)
QA_SVC_UMS_FWD_DEF(MonitorGetSelect)
QA_SVC_UMS_FWD_DEF(MonitorStatus)
QA_SVC_UMS_FWD_DEF(MonitorReset)
// SubAgent_Base missing exports
QA_SVC_UMS_FWD_DEF(SubAgentVersion)
QA_SVC_UMS_FWD_DEF(SubAgentAttachHost)
// UiFrame_Base
QA_SVC_UMS_FWD_DEF(UiFrameVersion)
QA_SVC_UMS_FWD_DEF(UiFrameFromSpec)
QA_SVC_UMS_FWD_DEF(UiFrameFromTable)
QA_SVC_UMS_FWD_DEF(UiFrameValidate)
QA_SVC_UMS_FWD_DEF(UiFrameFlatten)
QA_SVC_UMS_FWD_DEF(UiFrameFind)
QA_SVC_UMS_FWD_DEF(UiFrameInspire)
QA_SVC_UMS_FWD_DEF(UiFrameIde)
// UiRender_Base missing exports
QA_SVC_UMS_FWD_DEF(UiRenderVersion)
QA_SVC_UMS_FWD_DEF(UiRenderCommands)
QA_SVC_UMS_FWD_DEF(UiRenderStatus)
QA_SVC_UMS_FWD_DEF(UiRenderClearCmds)
QA_SVC_UMS_FWD_DEF(UiRenderItemRect)
// Workshop_Base (all 13 exports unified under same-module forwarding)
QA_SVC_UMS_FWD_DEF(WorkshopVersion)
QA_SVC_UMS_FWD_DEF(WorkshopGuard)
QA_SVC_UMS_FWD_DEF(WorkshopKRSCreate)
QA_SVC_UMS_FWD_DEF(WorkshopObjectLogin)
QA_SVC_UMS_FWD_DEF(WorkshopObjectPut)
QA_SVC_UMS_FWD_DEF(WorkshopObjectLogout)
QA_SVC_UMS_FWD_DEF(WorkshopPersist)
QA_SVC_UMS_FWD_DEF(WorkshopISMDrop)
QA_SVC_UMS_FWD_DEF(WorkshopSolutionCompile)
QA_SVC_UMS_FWD_DEF(WorkshopSolutionArchive)
QA_SVC_UMS_FWD_DEF(WorkshopRouteRegister)
QA_SVC_UMS_FWD_DEF(WorkshopDebugOutput)
QA_SVC_UMS_FWD_DEF(WorkshopDebugTail)
// ZeroPollingRun_Base
QA_SVC_UMS_FWD_DEF(ZeroPollingVersion)
QA_SVC_UMS_FWD_DEF(ZeroPollingAttachHost)
QA_SVC_UMS_FWD_DEF(SubZpdCreate)
QA_SVC_UMS_FWD_DEF(SubZpdDestroy)
QA_SVC_UMS_FWD_DEF(SubZpdIsValid)
QA_SVC_UMS_FWD_DEF(SubZpdMountKRS)
QA_SVC_UMS_FWD_DEF(SubZpdShareContext)
QA_SVC_UMS_FWD_DEF(SubZpdPrivateMap)
QA_SVC_UMS_FWD_DEF(SubZpdStart)
QA_SVC_UMS_FWD_DEF(SubZpdStop)
QA_SVC_UMS_FWD_DEF(SubZpdStep)
QA_SVC_UMS_FWD_DEF(SubZpdStatus)
QA_SVC_UMS_FWD_DEF(SubZpdMetric)
QA_SVC_UMS_FWD_DEF(SubZpdList)
QA_SVC_UMS_FWD_DEF(SubZpdListContexts)
// Assist KB UMS op
QA_SVC_UMS_FWD_DEF(AssistKBOpCall)
// MapOverview_Base.dll (dynamically localized & loaded via MapOverview_KRS)
QA_SVC_UMS_FWD_DEF(MapSearcherEnum)
QA_SVC_UMS_FWD_DEF(MapOverviewQuery)
QA_SVC_UMS_FWD_DEF(MapOverviewSync)
QA_SVC_UMS_FWD_DEF(MapOverviewAudit)
// SolutionOverview_Base.dll (dynamically localized & loaded via SolutionOverview_KRS)
QA_SVC_UMS_FWD_DEF(SolutionCatalogEnum)
QA_SVC_UMS_FWD_DEF(SolutionOverviewQuery)
QA_SVC_UMS_FWD_DEF(SolutionOverviewSync)
QA_SVC_UMS_FWD_DEF(SolutionOverviewAudit)

#undef QA_SVC_UMS_FWD_DEF

struct SvcUmsFwdEntry { const char* Name; Map* Ptr; };
static SvcUmsFwdEntry SvcUmsFwdTable[] = {
{ "ImGuiInit", &SvcUmsFwdMap_ImGuiInit },
{ "ImGuiDestroy", &SvcUmsFwdMap_ImGuiDestroy },
{ "ImGuiIsValid", &SvcUmsFwdMap_ImGuiIsValid },
{ "ImGuiNewFrame", &SvcUmsFwdMap_ImGuiNewFrame },
{ "ImGuiRender", &SvcUmsFwdMap_ImGuiRender },
{ "ImGuiBegin", &SvcUmsFwdMap_ImGuiBegin },
{ "ImGuiEnd", &SvcUmsFwdMap_ImGuiEnd },
{ "ImGuiSetNextSize", &SvcUmsFwdMap_ImGuiSetNextSize },
{ "ImGuiText", &SvcUmsFwdMap_ImGuiText },
{ "ImGuiTextFmt", &SvcUmsFwdMap_ImGuiTextFmt },
{ "ImGuiButton", &SvcUmsFwdMap_ImGuiButton },
{ "ImGuiInputText", &SvcUmsFwdMap_ImGuiInputText },
{ "ImGuiCheckbox", &SvcUmsFwdMap_ImGuiCheckbox },
{ "ImGuiSliderInt", &SvcUmsFwdMap_ImGuiSliderInt },
{ "ImGuiSliderFloat", &SvcUmsFwdMap_ImGuiSliderFloat },
{ "ImGuiSeparator", &SvcUmsFwdMap_ImGuiSeparator },
{ "ImGuiSameLine", &SvcUmsFwdMap_ImGuiSameLine },
{ "ImGuiIndent", &SvcUmsFwdMap_ImGuiIndent },
{ "ImGuiTree", &SvcUmsFwdMap_ImGuiTree },
{ "ImGuiTreePop", &SvcUmsFwdMap_ImGuiTreePop },
{ "ImGuiFrameStats", &SvcUmsFwdMap_ImGuiFrameStats },
{ "ImGuiTable", &SvcUmsFwdMap_ImGuiTable },
{ "ImGuiEndTable", &SvcUmsFwdMap_ImGuiEndTable },
{ "ImGuiTableNextRow", &SvcUmsFwdMap_ImGuiTableNextRow },
{ "ImGuiTableNextCol", &SvcUmsFwdMap_ImGuiTableNextCol },
{ "ImGuiBeginTabBar", &SvcUmsFwdMap_ImGuiBeginTabBar },
{ "ImGuiEndTabBar", &SvcUmsFwdMap_ImGuiEndTabBar },
{ "ImGuiBeginTabItem", &SvcUmsFwdMap_ImGuiBeginTabItem },
{ "ImGuiEndTabItem", &SvcUmsFwdMap_ImGuiEndTabItem },
{ "ImGuiSplitter", &SvcUmsFwdMap_ImGuiSplitter },
{ "ImGuiBeginChild", &SvcUmsFwdMap_ImGuiBeginChild },
{ "ImGuiEndChild", &SvcUmsFwdMap_ImGuiEndChild },
{ "ImGuiItemRect", &SvcUmsFwdMap_ImGuiItemRect },
{ "ImGuiSetStyleColor", &SvcUmsFwdMap_ImGuiSetStyleColor },
{ "ImGuiSetStyleVar", &SvcUmsFwdMap_ImGuiSetStyleVar },
{ "ImGuiTextSized", &SvcUmsFwdMap_ImGuiTextSized },
{ "ImGuiTextWrapped", &SvcUmsFwdMap_ImGuiTextWrapped },
{ "ImGuiSelectable", &SvcUmsFwdMap_ImGuiSelectable },
{ "ImGuiDummy", &SvcUmsFwdMap_ImGuiDummy },
{ "ImGuiSeparatorText", &SvcUmsFwdMap_ImGuiSeparatorText },
{ "ImGuiInputTextMultiline", &SvcUmsFwdMap_ImGuiInputTextMultiline },
{ "ImGuiDrawLayer", &SvcUmsFwdMap_ImGuiDrawLayer },
{ "ImGuiDrawLine", &SvcUmsFwdMap_ImGuiDrawLine },
{ "ImGuiDrawCircle", &SvcUmsFwdMap_ImGuiDrawCircle },
{ "ImGuiDrawText", &SvcUmsFwdMap_ImGuiDrawText },
{ "ImGuiDrawTriangle", &SvcUmsFwdMap_ImGuiDrawTriangle },
{ "ImGuiCanvasInput", &SvcUmsFwdMap_ImGuiCanvasInput },
{ "ImGuiInjectMouse", &SvcUmsFwdMap_ImGuiInjectMouse },
{ "ImGuiInjectChar", &SvcUmsFwdMap_ImGuiInjectChar },
{ "ImGuiInjectClick", &SvcUmsFwdMap_ImGuiInjectClick },
{ "ImGuiInjectRelease", &SvcUmsFwdMap_ImGuiInjectRelease },
{ "ImGuiInjectWheel", &SvcUmsFwdMap_ImGuiInjectWheel },
{ "ImGuiCoreVersion", &SvcUmsFwdMap_ImGuiCoreVersion },
{ "ImGuiTextColored", &SvcUmsFwdMap_ImGuiTextColored },
{ "ImGuiWidgetVersion", &SvcUmsFwdMap_ImGuiWidgetVersion },
{ "WidgetEncodeCmd", &SvcUmsFwdMap_WidgetEncodeCmd },
{ "WidgetDecodeCmd", &SvcUmsFwdMap_WidgetDecodeCmd },
{ "ImGuiThemeVersion", &SvcUmsFwdMap_ImGuiThemeVersion },
{ "ThemeBuildPreset", &SvcUmsFwdMap_ThemeBuildPreset },
{ "ThemeLookupColor", &SvcUmsFwdMap_ThemeLookupColor },
{ "UiRenderBegin", &SvcUmsFwdMap_UiRenderBegin },
{ "UiRenderEnd", &SvcUmsFwdMap_UiRenderEnd },
{ "UiRenderTree", &SvcUmsFwdMap_UiRenderTree },
{ "UiRenderCommandCount", &SvcUmsFwdMap_UiRenderCommandCount },
{ "UiRenderLastError", &SvcUmsFwdMap_UiRenderLastError },
{ "UiRenderVersion", &SvcUmsFwdMap_UiRenderVersion },
{ "UiRenderCommands", &SvcUmsFwdMap_UiRenderCommands },
{ "UiRenderStatus", &SvcUmsFwdMap_UiRenderStatus },
{ "UiRenderClearCmds", &SvcUmsFwdMap_UiRenderClearCmds },
{ "UiRenderItemRect", &SvcUmsFwdMap_UiRenderItemRect },
{ "UiFrameVersion", &SvcUmsFwdMap_UiFrameVersion },
{ "UiFrameFromSpec", &SvcUmsFwdMap_UiFrameFromSpec },
{ "UiFrameFromTable", &SvcUmsFwdMap_UiFrameFromTable },
{ "UiFrameValidate", &SvcUmsFwdMap_UiFrameValidate },
{ "UiFrameFlatten", &SvcUmsFwdMap_UiFrameFlatten },
{ "UiFrameFind", &SvcUmsFwdMap_UiFrameFind },
{ "UiFrameInspire", &SvcUmsFwdMap_UiFrameInspire },
{ "UiFrameIde", &SvcUmsFwdMap_UiFrameIde },
{ "SubAgentVersion", &SvcUmsFwdMap_SubAgentVersion },
{ "SubAgentAttachHost", &SvcUmsFwdMap_SubAgentAttachHost },
{ "SubAgentRegister", &SvcUmsFwdMap_SubAgentRegister },
{ "SubAgentUnregister", &SvcUmsFwdMap_SubAgentUnregister },
{ "SubAgentStart", &SvcUmsFwdMap_SubAgentStart },
{ "SubAgentStop", &SvcUmsFwdMap_SubAgentStop },
{ "SubAgentPost", &SvcUmsFwdMap_SubAgentPost },
{ "SubAgentTake", &SvcUmsFwdMap_SubAgentTake },
{ "SubAgentHeartbeat", &SvcUmsFwdMap_SubAgentHeartbeat },
{ "SubAgentList", &SvcUmsFwdMap_SubAgentList },
{ "SubAgentBroadcast", &SvcUmsFwdMap_SubAgentBroadcast },
{ "ConstantLoginString", &SvcUmsFwdMap_ConstantLoginString },
{ "ConstantLoginSuperIndex", &SvcUmsFwdMap_ConstantLoginSuperIndex },
{ "ConstantLoginBool", &SvcUmsFwdMap_ConstantLoginBool },
{ "ConstantLoginEmpty", &SvcUmsFwdMap_ConstantLoginEmpty },
{ "ConstantLogin8Bit", &SvcUmsFwdMap_ConstantLogin8Bit },
{ "ContextApply", &SvcUmsFwdMap_ContextApply },
{ "ContextEnsure", &SvcUmsFwdMap_ContextEnsure },
{ "ContextLogout", &SvcUmsFwdMap_ContextLogout },
{ "ContextSelect", &SvcUmsFwdMap_ContextSelect },
{ "ContextAssign", &SvcUmsFwdMap_ContextAssign },
{ "ContextAssignUnset", &SvcUmsFwdMap_ContextAssignUnset },
{ "ContextInherit", &SvcUmsFwdMap_ContextInherit },
{ "ContextNew", &SvcUmsFwdMap_ContextNew },
{ "MonitorVersion", &SvcUmsFwdMap_MonitorVersion },
{ "MonitorAttachProvider", &SvcUmsFwdMap_MonitorAttachProvider },
{ "MonitorSample", &SvcUmsFwdMap_MonitorSample },
{ "MonitorEvaluate", &SvcUmsFwdMap_MonitorEvaluate },
{ "MonitorReport", &SvcUmsFwdMap_MonitorReport },
{ "MonitorSetPlan", &SvcUmsFwdMap_MonitorSetPlan },
{ "MonitorGetPlan", &SvcUmsFwdMap_MonitorGetPlan },
{ "MonitorSetSelect", &SvcUmsFwdMap_MonitorSetSelect },
{ "MonitorGetSelect", &SvcUmsFwdMap_MonitorGetSelect },
{ "MonitorStatus", &SvcUmsFwdMap_MonitorStatus },
{ "MonitorReset", &SvcUmsFwdMap_MonitorReset },
{ "WorkshopVersion", &SvcUmsFwdMap_WorkshopVersion },
{ "WorkshopGuard", &SvcUmsFwdMap_WorkshopGuard },
{ "WorkshopKRSCreate", &SvcUmsFwdMap_WorkshopKRSCreate },
{ "WorkshopObjectLogin", &SvcUmsFwdMap_WorkshopObjectLogin },
{ "WorkshopObjectPut", &SvcUmsFwdMap_WorkshopObjectPut },
{ "WorkshopObjectLogout", &SvcUmsFwdMap_WorkshopObjectLogout },
{ "WorkshopPersist", &SvcUmsFwdMap_WorkshopPersist },
{ "WorkshopISMDrop", &SvcUmsFwdMap_WorkshopISMDrop },
{ "WorkshopSolutionCompile", &SvcUmsFwdMap_WorkshopSolutionCompile },
{ "WorkshopSolutionArchive", &SvcUmsFwdMap_WorkshopSolutionArchive },
{ "WorkshopRouteRegister", &SvcUmsFwdMap_WorkshopRouteRegister },
{ "WorkshopDebugOutput", &SvcUmsFwdMap_WorkshopDebugOutput },
{ "WorkshopDebugTail", &SvcUmsFwdMap_WorkshopDebugTail },
{ "ZeroPollingVersion", &SvcUmsFwdMap_ZeroPollingVersion },
{ "ZeroPollingAttachHost", &SvcUmsFwdMap_ZeroPollingAttachHost },
{ "SubZpdCreate", &SvcUmsFwdMap_SubZpdCreate },
{ "SubZpdDestroy", &SvcUmsFwdMap_SubZpdDestroy },
{ "SubZpdIsValid", &SvcUmsFwdMap_SubZpdIsValid },
{ "SubZpdMountKRS", &SvcUmsFwdMap_SubZpdMountKRS },
{ "SubZpdShareContext", &SvcUmsFwdMap_SubZpdShareContext },
{ "SubZpdPrivateMap", &SvcUmsFwdMap_SubZpdPrivateMap },
{ "SubZpdStart", &SvcUmsFwdMap_SubZpdStart },
{ "SubZpdStop", &SvcUmsFwdMap_SubZpdStop },
{ "SubZpdStep", &SvcUmsFwdMap_SubZpdStep },
{ "SubZpdStatus", &SvcUmsFwdMap_SubZpdStatus },
{ "SubZpdMetric", &SvcUmsFwdMap_SubZpdMetric },
{ "SubZpdList", &SvcUmsFwdMap_SubZpdList },
{ "SubZpdListContexts", &SvcUmsFwdMap_SubZpdListContexts },
{ "AssistKBOpCall", &SvcUmsFwdMap_AssistKBOpCall },
{ "MapSearcherEnum", &SvcUmsFwdMap_MapSearcherEnum },
{ "MapOverviewQuery", &SvcUmsFwdMap_MapOverviewQuery },
{ "MapOverviewSync", &SvcUmsFwdMap_MapOverviewSync },
{ "MapOverviewAudit", &SvcUmsFwdMap_MapOverviewAudit },
{ "SolutionCatalogEnum", &SvcUmsFwdMap_SolutionCatalogEnum },
{ "SolutionOverviewQuery", &SvcUmsFwdMap_SolutionOverviewQuery },
{ "SolutionOverviewSync", &SvcUmsFwdMap_SolutionOverviewSync },
{ "SolutionOverviewAudit", &SvcUmsFwdMap_SolutionOverviewAudit },
};

	static Map* SvcUmsFwdLookup(Element& Domain, Element& ParaPair, Element& BoolElement)
	{
		unsigned int FwdCount = sizeof(SvcUmsFwdTable) / sizeof(SvcUmsFwdTable[0]);
		for (unsigned int fI = 0; fI < FwdCount; fI++) {
			Element NameEle;
			NameEle.Size = (unsigned int)strlen(SvcUmsFwdTable[fI].Name) + 1;
			NameEle.KeySpace = (char*)SvcUmsFwdTable[fI].Name;
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= NameEle;
			ElementEqualFunction(ParaPair, BoolElement);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			if (GetBoolElement(BoolElement)) {
				return SvcUmsFwdTable[fI].Ptr;
			}
		}
		return nullptr;
	}

	void SvcEnumAllPrivateAndFwdMaps(std::vector<SvcRegisteredMapEntry>& Out)
	{
		Out.clear();
		unsigned int Count = sizeof(SvcPMapTable) / sizeof(SvcPMapTable[0]);
		unsigned int Fwd = sizeof(SvcUmsFwdTable) / sizeof(SvcUmsFwdTable[0]);
		Out.reserve(Count + Fwd);
		for (unsigned int I = 0; I < Count; ++I) {
			SvcRegisteredMapEntry E;
			E.Name = SvcPMapTable[I].Name;
			E.Ptr = SvcPMapTable[I].Ptr;
			E.IsFwd = false;
			Out.push_back(E);
		}
		for (unsigned int I = 0; I < Fwd; ++I) {
			SvcRegisteredMapEntry E;
			E.Name = SvcUmsFwdTable[I].Name;
			E.Ptr = SvcUmsFwdTable[I].Ptr;
			E.IsFwd = true;
			Out.push_back(E);
		}
	}

	static bool InstallSvcPMapSet(Element& Engine)
	{
		SvcHeapChk("install-entry");
		SvcDiagF("[IST] i0 engine=%p sz=%u%c", (void*)Engine.KeySpace, Engine.Size, 10); fflush(stderr);
		using namespace KRSPollingDrivenZero_Struct;
		unsigned int Count = sizeof(SvcPMapTable) / sizeof(SvcPMapTable[0]);
		unsigned int Fwd = sizeof(SvcUmsFwdTable) / sizeof(SvcUmsFwdTable[0]);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = (Count + Fwd) * 2;
		Element PMapSet;
		SvcHeapChk("i1-prealloc");
		UIntNewElementOrderFunction(UIntElement, PMapSet);
		SvcHeapChk("i2-alloc");
		ReleaseElementFunction(EmptyElement, UIntElement);

		for (unsigned int midI = 0; midI < Count; midI++) {
			if ((midI % 8) == 0) { SvcDiagF("[IST] i3 it=%u%c", midI, 10); fflush(stderr); }
			Element StringEle;
			NewStringFunction(EmptyElement, StringEle);
			GetStringElement(StringEle) = SvcPMapTable[midI].Name;
			StringToStreamFunction(StringEle, GetEleOrder(PMapSet, midI * 2));
			ReleaseStringFunction(EmptyElement, StringEle);
			GetEleOrder(PMapSet, midI * 2 + 1).KeySpace = (char*)SvcPMapTable[midI].Ptr;
			GetEleOrder(PMapSet, midI * 2 + 1).Size = sizeof(Map);
		}

		SvcDiagF("[IST] i4 fill-done%c", 10); fflush(stderr);
		Element PMapSetMap, UIntE2;
		NewUIntElementFunction(EmptyElement, UIntE2);
		GetUIntElement(UIntE2) = 1;
		UIntNewElementOrderFunction(UIntE2, PMapSetMap);
		ReleaseElementFunction(EmptyElement, UIntE2);
		SvcDiagF("[IST] i5 pre-extra%c", 10); fflush(stderr);
		{
			unsigned int Slot = Count;
			// ===== 转发 Map 登记（同模块，堆归属正确）=====
			// 全部跨 DLL 插件原语均统一经 SvcUmsFwdTable 同模块转发，禁止直接塞入外模块 Map*。
			for (unsigned int fI = 0; fI < Fwd; fI++) {
				Element FName;
				NewStringFunction(EmptyElement, FName);
				GetStringElement(FName) = SvcUmsFwdTable[fI].Name;
				StringToStreamFunction(FName, GetEleOrder(PMapSet, Slot * 2));
				ReleaseStringFunction(EmptyElement, FName);
				GetEleOrder(PMapSet, Slot * 2 + 1).KeySpace = (char*)SvcUmsFwdTable[fI].Ptr;
				GetEleOrder(PMapSet, Slot * 2 + 1).Size = sizeof(Map);
				Slot++;
			}
		}


		GetEleOrder(PMapSetMap, KRSPDZ_PMapSet_Select).KeySpace = (char*)&BootstrapScriptMapSelect;
		GetEleOrder(PMapSetMap, KRSPDZ_PMapSet_Select).Size = sizeof(Map);

		SvcDiagF("[IST] i6 extra-done%c", 10); fflush(stderr);
		SvcHeapChk("install-mid");
		SvcDiagF("[IST] i7 pre-zerowrite%c", 10); fflush(stderr);
		{
			Element& M8 = GetEleOrder(Engine, KRSPDZ_Map);
			Element& P5 = GetEleOrder(Engine, KRSPDZ_PMapSet);
			SvcDiagF("[IST] i7a m8=%p m8sz=%u p5=%p p5sz=%u%c",
				(void*)M8.KeySpace, M8.Size, (void*)P5.KeySpace, P5.Size, 10);
			fflush(stderr);
			char TB[129];
			unsigned int TN = Engine.Size < 128 ? Engine.Size : 128;
			for (unsigned int TI = 0; TI < TN; TI++) {
				unsigned char C = (unsigned char)Engine.KeySpace[TI];
				TB[TI] = (C >= 32 && C < 127) ? (char)C : (char)46;
			}
			TB[TN] = 0;
			SvcDiagF("[IST] i7b raw=%s%c", TB, 10); fflush(stderr);
			char WB[65];
			for (unsigned int TI = 0; TI < TN / 2 && TI < 64; TI++) {
				unsigned short WC = ((unsigned short*)Engine.KeySpace)[TI];
				WB[TI] = (WC >= 32 && WC < 127) ? (char)WC : (char)46;
			}
			WB[TN / 2 > 64 ? 64 : TN / 2] = 0;
			SvcDiagF("[IST] i7c wcs=%s%c", WB, 10); fflush(stderr);
		}
		// Force-write the searcher slots. The dedicated engine builds its own
		// PMapSet during factory deploy, so the Set helper (which requires an
		// empty slot) cannot be used here; detach any stale slot first.
		ZeroElementFunction(EmptyElement, GetEleOrder(Engine, KRSPDZ_PMapSet));
		ZeroElementFunction(EmptyElement,
			GetEleOrder(GetEleOrder(Engine, KRSPDZ_Map), KRSPDZ_PMapSet_Map));
		SvcDiagF("[IST] i8 zero-done%c", 10); fflush(stderr);
		GetEleOrder(Engine, KRSPDZ_PMapSet) &= PMapSet;
		GetEleOrder(GetEleOrder(Engine, KRSPDZ_Map), KRSPDZ_PMapSet_Map) &= PMapSetMap;
		SvcHeapChk("install-exit");
		SvcDiagF("[IST] i9 done%c", 10); fflush(stderr);
		return true;
	}

	// 递归深拷贝（�? SolutionBootstrap.cpp:DeepCopyElement）：
	// CopyElementFunction �?拷顶层缓冲，复合元素的子槽仍共享�? KeySpace—�??
	// 工厂/字典释放后子槽悬空�?�登�?/登出�?须按此接管独立持有�??
	// 源缓冲可读性探针（纯 POD，无 C++ 对象展开，可与 __try 同帧）。
	//
	// 深拷是唯一会把"描述符指向的缓冲"整体读一遍的地方，因此悬空/越界的
	// 源会在这里 AV。AV 栈全部落在 DeepCopyElement 内（实测 addr=3/4/6/7/8/9，
	// 全是小整数 = 空指针加偏移），而形状判据（Size%16、KeySpace==null）
	// 拦不住"指针非空但缓冲已失效"这一类。探一次首尾字节即可判定：
	// 可读才递归，不可读就按字节保形拷贝，让上层看到"取不到值"而不是崩溃。
	static bool DcReadable(const void* P, unsigned long long N)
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

	static bool DcLooksLikeElementOrder(Element& Src)
	{
		if (Src.KeySpace == nullptr || Src.Size == 0 ||
			(Src.Size % sizeof(Element)) != 0)
			return false;
		if (!DcReadable(Src.KeySpace, Src.Size)) return false;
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
				if (!DcReadable(S.KeySpace, 2 * sizeof(Element))) return false;
			}
			else {
				if (S.Size > (64u << 20) || !DcReadable(S.KeySpace, S.Size)) return false;
			}
		}
		return true;
	}

	static void DeepCopyElement(Element& Src, Element& Dst)
	{
		if (Src.KeySpace != nullptr && Src.Size == 0 &&
			DcReadable(Src.KeySpace, 2 * sizeof(Element))) {
			Dst.Size = 0;
			Dst.KeySpace = new char[2 * sizeof(Element)];
			Element* DP = (Element*)Dst.KeySpace;
			DP[0].Size = 0; DP[0].KeySpace = nullptr;
			DP[1].Size = 0; DP[1].KeySpace = nullptr;
			DeepCopyElement(((Element*)Src.KeySpace)[0], DP[0]);
			DeepCopyElement(((Element*)Src.KeySpace)[1], DP[1]);
			return;
		}
		if (Src.KeySpace == nullptr || (Src.Size != 0 && !DcReadable(Src.KeySpace, Src.Size))) {
			Dst.Size = 0;
			Dst.KeySpace = nullptr;
			return;
		}
		if (ElementOrderSetTest(Src, ElementOrderSet) && DcLooksLikeElementOrder(Src)) {
			Element UIntE;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = GetEleOrderSize(Src);
			UIntNewElementOrderFunction(UIntE, Dst);
			ReleaseElementFunction(EmptyElement, UIntE);
			for (unsigned int midI = 0; midI < GetEleOrderSize(Src); midI++) {
				DeepCopyElement(GetEleOrder(Src, midI), GetEleOrder(Dst, midI));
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

	// ===== 沙盒变量�?�?（调试面板变量侧栏的数据源） =====
	// DeployLoopSolution 部署时捕�? {参数�?, �?境SI, 项键} 绑定�?
	// 运�?�结束后按绑定经 EES 读回�?境项元素，转�? KeySpace 原�?�字�?/
	// 大小/地址。绑定缓存于 gSandboxVarBind，sandbox.vars �?重�?�取值�??

	static Element* gSandboxVarBind = nullptr;	// {name�?,ctxSI,项键}×N
	static std::recursive_mutex gSandboxVarBindMtx;
	static std::string gSandboxVarBindTag;		// �?近成�? run 的方案名（绑定来源标识）

	// Exported for KBOp_Base: the sandbox variable-binding table is the only
	// place that records "this solution parameter's value came from object X".
	// KBOp needs it to resolve the solution's own library; reading it out of
	// the engine EES is impossible because library contexts are not registered
	// as SubEESs there.
	Element* ServiceSandboxVarBindElement()
	{
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		return gSandboxVarBind;
	}


	// 步进引擎拆解（定义在 sandbox.load/step 区，run 入口前置调用）�??
	static std::atomic<bool> gDbgLoopDeployQueued{ false };
	static void SandboxResetStepRoundState();

	static void TeardownSandboxStepEngine();

	// 捕获：SL_LoginInformation 参数名序 �? Solution_LoginElement
	// {�?境SI,项键} 对按序�?�齐 �? VarBind = {{name�?,ctxSI,项键}×N}（深拷贝�?
	// 工厂/SLM 释放后仍有效）�?�须在登录键深拷贝接管之后调用�??
	static void CaptureVarBindings(Element& Factory, Element& SolutionElement,
		Element& VarBind)
	{
		using namespace SolutionFactory_Struct;
		using namespace Solution_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace LoginOutInformationDictionaries_Struct;

		Element& LI = GetEleOrder(GetEleOrder(Factory,
			SF_SolutionInformation), SL_LoginInformation);
		Element& LE = GetEleOrder(SolutionElement, Solution_LoginElement);
		if (!ElementOrderSetTest(LI, ElementOrderSet) ||
			!ElementOrderSetTest(LE, ElementOrderSet)) return;
		unsigned int N = GetUIntElement(GetEleOrder(LI, LIOID_Number));
		unsigned int Pairs = GetEleOrderSize(LE) / 2;
		if (N > Pairs) N = Pairs;

		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = N;
		UIntNewElementOrderFunction(UIntE, VarBind);
		ReleaseElementFunction(EmptyElement, UIntE);

		for (unsigned int I = 0; I < N; I++) {
			Element Rec;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = 3;
			UIntNewElementOrderFunction(UIntE, Rec);
			ReleaseElementFunction(EmptyElement, UIntE);
			DeepCopyElement(GetEleOrder(GetEleOrder(LI, LIOID_Order), I),
				GetEleOrder(Rec, 0));
			DeepCopyElement(GetEleOrder(LE, I * 2), GetEleOrder(Rec, 1));
			DeepCopyElement(GetEleOrder(LE, I * 2 + 1), GetEleOrder(Rec, 2));
			GetEleOrder(VarBind, I) &= Rec;
			ReleaseElementFunction(EmptyElement, Rec);
		}
	}

	// 按绑定转储变量：Out = {{name�?,ctxU,siU,sizeU,addrHi,addrLo,data流}×N}�?
	// 读不到的项（�?境项�?�?/已登出）照出记录、size=0 data 空�??
	static void DumpSandboxVars(Element& Env, Element& VarBind, Element& Out,
		const std::set<std::string>* NameFilter = nullptr)
	{
		unsigned int N = ElementOrderSetTest(VarBind, ElementOrderSet) ?
			GetEleOrderSize(VarBind) : 0;
		const bool UseFilter = (NameFilter != nullptr && !NameFilter->empty());
		std::vector<unsigned int> Keep;
		Keep.reserve(N);
		for (unsigned int I = 0; I < N; I++) {
			Element& Rec = GetEleOrder(VarBind, I);
			if (!ElementOrderSetTest(Rec, ElementOrderSet) ||
				GetEleOrderSize(Rec) < 3) continue;
			std::string RowName;
			Element& NE = GetEleOrder(Rec, 0);
			if (NE.KeySpace != nullptr && NE.Size > 0) {
				RowName.assign(NE.KeySpace, NE.Size);
				while (!RowName.empty() && RowName.back() == '\0') RowName.pop_back();
			}
			if (RowName == "EmptyElement") continue;
			if (UseFilter) {
				if (RowName.empty() || !NameFilter->count(RowName)) continue;
			}
			Keep.push_back(I);
		}
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = (unsigned int)Keep.size();
		UIntNewElementOrderFunction(UIntE, Out);
		Element Para3, VarEle;
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, Para3);
		GetEleOrder(Para3, 2) |= GetEleOrder(Env, Environment::EES);
		Element SIEle;
		NewUIntElementFunction(EmptyElement, SIEle);

		for (unsigned int KI = 0; KI < (unsigned int)Keep.size(); KI++) {
			Element& Rec = GetEleOrder(VarBind, Keep[KI]);
			Element& R = GetEleOrder(Out, KI);
			GetUIntElement(UIntE) = 8;
			UIntNewElementOrderFunction(UIntE, R);

			CopyElementFunction(GetEleOrder(Rec, 0), GetEleOrder(R, 0));

			unsigned int CtxU = 0, SiU = 0, Sz = 0;
			unsigned int ModeU = (GetEleOrderSize(Rec) >= 4 &&
				GetEleOrder(Rec, 3).KeySpace != nullptr &&
				GetEleOrder(Rec, 3).Size >= sizeof(unsigned int))
				? GetUIntElement(GetEleOrder(Rec, 3)) : 2u;
			unsigned long long Adr = 0;
			std::string Data;
			if (SuperIndexSetTest(GetEleOrder(Rec, 1), SuperIndexSet)) {
				SuperIndexToUIntFunction(GetEleOrder(Rec, 1), SIEle);
				CtxU = GetUIntElement(SIEle);
			}
			if (SuperIndexSetTest(GetEleOrder(Rec, 2), SuperIndexSet)) {
				SuperIndexToUIntFunction(GetEleOrder(Rec, 2), SIEle);
				SiU = GetUIntElement(SIEle);
			}

			GetEleOrder(Para3, 0) |= GetEleOrder(Rec, 1);
			GetEleOrder(Para3, 1) |= GetEleOrder(Rec, 2);
			try {
				if (ReadElementEnvironmentSearcherFunction(Para3, VarEle) &&
					VarEle.KeySpace != nullptr && VarEle.Size > 0) {
					// 空序对占位（Login 槽未初始化）→ 面板显示为空
					if (ElementOrderSetTest(VarEle, ElementOrderSet) &&
						GetEleOrderSize(VarEle) == 2 &&
						NullElementSetTest(GetEleOrder(VarEle, 0), NullElementSet) &&
						NullElementSetTest(GetEleOrder(VarEle, 1), NullElementSet)) {
						Sz = 0; Adr = 0; Data.clear();
					}
					else {
						Sz = VarEle.Size;
						Adr = (unsigned long long)(uintptr_t)VarEle.KeySpace;
						Data.assign(VarEle.KeySpace, VarEle.Size);
					}
				}
			}
			catch (Element&) {}
			catch (...) {}
			ZeroElementFunction(EmptyElement, VarEle);	// 借用视图，不释放
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 1));

			GetUIntElement(SIEle) = CtxU;
			CopyElementFunction(SIEle, GetEleOrder(R, 1));
			GetUIntElement(SIEle) = SiU;
			CopyElementFunction(SIEle, GetEleOrder(R, 2));
			GetUIntElement(SIEle) = Sz;
			CopyElementFunction(SIEle, GetEleOrder(R, 3));
			GetUIntElement(SIEle) = (unsigned int)(Adr >> 32);
			CopyElementFunction(SIEle, GetEleOrder(R, 4));
			GetUIntElement(SIEle) = (unsigned int)(Adr & 0xFFFFFFFFu);
			CopyElementFunction(SIEle, GetEleOrder(R, 5));
			GetUIntElement(SIEle) = (unsigned int)Data.size();
			ResizeElementFunction(SIEle, GetEleOrder(R, 6));
			if (!Data.empty()) {
				memcpy_s(GetEleOrder(R, 6).KeySpace, GetEleOrder(R, 6).Size,
					Data.data(), Data.size());
			}
			GetUIntElement(SIEle) = ModeU;
			CopyElementFunction(SIEle, GetEleOrder(R, 7));
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 2));
		ReleaseElementFunction(EmptyElement, Para3);
		ReleaseElementFunction(EmptyElement, SIEle);
		ReleaseElementFunction(EmptyElement, UIntE);
	}

	// SEH probe wrapper: __try/__except cannot live in a function with C++
	// object unwinding, so the login call is isolated here (no C++ locals).
	// 诊断块也必须只做 POD 操作：SvcDiagF 带 std::string/析构，一旦与 __try
	// 共存就会触发 C2712（"在要求对象展开的函数中不能使用 __try"）。
	__declspec(noinline) static bool SlmLoginGuarded(Element& SolutionElement,
		Element& SLM)
	{
		__try {
			LoginKRSSolutionManagerFunction(SolutionElement, SLM);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[IST] s5l login-seh code=0x%08X%c",
				(unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
			FILE* LF = nullptr; fopen_s(&LF, "svc_engine_crash.log", "a");
			if (LF) {
				fprintf(LF, "[IST] s5l login-seh code=0x%08X\n",
					(unsigned int)GetExceptionCode());
				fclose(LF);
			}
			return false;
		}
		return true;
	}

	static bool DeployLoopSolution(Element& Env, Element& Engine, Element& ACM,
		Element& SLM, Element* VarBind = nullptr)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace SolutionFactory_Struct;
		using namespace Solution_Struct;
		using namespace SolutionLanguageExplainManager_Struct;

		bool Ok = false;
		try {
			Element Factory;
			NewSolutionFactoryFunction(EmptyElement, Factory);
			SetSolutionFactorySolutionInformationFunction(SLM, Factory);
			SetSolutionFactoryQuestionFlowMapFunction(
				GetEleOrder(Engine, KRSPDZ_QuestionMap), Factory);
			SvcDiagF("[IST] s5b maps %c", 10); fflush(stderr);

			SolutionFactoryCopyParameterInformationFunction(EmptyElement, Factory);
			CopySolutionLanguageParameterDictionariesFunction(
				GetEleOrder(SLM, SL_MapParameter),
				GetEleOrder(Factory, SF_ParameterDictionaries));
			SolutionLanguageParameterDictionariesNormalInformationFunction(
				EmptyElement, GetEleOrder(Factory, SF_ParameterDictionaries));
			CopySolutionLanguageContextDictionariesFunction(
				GetEleOrder(SLM, SL_MPContext),
				GetEleOrder(Factory, SF_ContextDictionaries));
			FillInspireContextDictionaries(
				GetEleOrder(Factory, SF_ParameterDictionaries),
				GetEleOrder(Factory, SF_ContextDictionaries));
			SvcDiagF("[IST] s5c pre-newsol %c", 10); fflush(stderr);
			SolutionFactoryNewSolutionFunction(EmptyElement, Factory);
			SvcDiagF("[IST] s5d newsol-done %c", 10); fflush(stderr);

			SetSolutionFactoryAddressManagerFunction(ACM, Factory);
			SvcDiagF("[IST] s5e pre-ask %c", 10); fflush(stderr);

			SvcDiagF("[IST] s5f ask-done %c", 10); fflush(stderr);
			SolutionFactoryAskAddressFunction(EmptyElement, Factory);

			SvcDiagF("[IST] s5g pre-nodes %c", 10); fflush(stderr);
			SolutionFactoryConstructSecoundNodeOrderFunction(EmptyElement, Factory);
			SvcDiagF("[IST] s5h nodes-done %c", 10); fflush(stderr);

			SolutionFactorySetSolutionInformationFunction(EmptyElement, Factory);
			SvcDiagF("[IST] s5i pre-loginout %c", 10); fflush(stderr);
			SolutionFactoryConstructLoginOutFunction(EmptyElement, Factory);
			SvcDiagF("[IST] s5j loginout-done %c", 10); fflush(stderr);

			Element SolutionElement;
			SolutionFactoryGetSolutionFunction(Factory, SolutionElement);

			// Solution 必须�?立持有登�?/登出�?：ConstructLoginOut �?
			// LoginElement/LogoutElement �?�? SF 参数字典/�?境字典的
			// 视图（Read 输出），SF 释放后即�?空�?��?��?�元素深拷贝接�??
			// （仿 BootstrapConstructInspireSolution 接�?��?�）�?
			{
				using namespace Solution_Struct;
				unsigned int Slots[2] = { Solution_LoginElement, Solution_LogoutElement };
				for (unsigned int si = 0; si < 2; si++) {
					Element& Pairs = GetEleOrder(SolutionElement, Slots[si]);
					for (unsigned int PI = 0; PI < GetEleOrderSize(Pairs); PI++) {
						Element Copy;
						DeepCopyElement(GetEleOrder(Pairs, PI), Copy);
						ZeroElementFunction(EmptyElement, GetEleOrder(Pairs, PI));
						GetEleOrder(Pairs, PI) &= Copy;
					}
				}
			}

			// 沙盒变量绑定捕获（调用方要变量侧栏数�?时非空）�?
			// 登录�?已深拷贝接�?�，名字取自 SL_LoginInformation�?
			if (VarBind != nullptr) {
				try { CaptureVarBindings(Factory, SolutionElement, *VarBind); }
				catch (...) {}
			}

			// [DEPL] capture fingerprint BEFORE login: LoginKRSSolutionManager
			// consumes SolutionElement via &=, leaving it empty afterwards.
			unsigned int DepN = 0, DepFirst = 0, DepLast = 0;
			{
				Element& AN = GetEleOrder(SolutionElement, Solution_AddNode);
				if (ElementOrderSetTest(AN, ElementOrderSet) && GetEleOrderSize(AN) > 0) {
					DepN = GetEleOrderSize(AN);
					DepFirst = GetUIntElement(GetEleOrder(AN, 0));
					DepLast = GetUIntElement(GetEleOrder(AN, DepN - 1));
				}
			}
			{
				// 槽追加与 Replace �?遍历并发—�?�纳入�?�理器锁�?
			SvcDiagF("[IST] s5k pre-slm-login %c", 10); fflush(stderr);
				extern std::recursive_mutex SolutionManagerMutex;
				std::lock_guard<std::recursive_mutex> SLMLock(SolutionManagerMutex);
				if (!SlmLoginGuarded(SolutionElement,
					GetEleOrder(Engine, KRSPDZ_SolutionManager))) {
					throw Element();
				}
				// LoginKRSSolutionManager 已通过 &= 接管 SolutionElement（与 SF_Solution 共缓冲），
				// 必须将 SF_Solution 置空后再释放 Factory，否则 ReleaseSolutionFactory 会释放已入队的 Solution！
				ZeroElementFunction(EmptyElement, GetEleOrder(Factory, SF_Solution));
				SvcDiagF("[IST] s5l login-ret%c", 10); fflush(stderr);
			}
			// [DEPL] deploy fingerprint: record AddNode address range so
			// [PDL] unbound-leaf hits can be attributed to a deploy path.
			if (DepN > 0) {
				FILE* DF = nullptr; fopen_s(&DF, "svc_engine_crash.log", "a");
				if (DF) {
					fprintf(DF, "[DEPL] factory-deploy n=%u first=%u last=%u;",
						DepN, DepFirst, DepLast);
					fputc(10, DF);
					fclose(DF);
				}
			}
			Ok = true;
			ZeroElementFunction(EmptyElement, SolutionElement);
			// 解绑借用自调用方的 SLM / QuestionFlowMap / AddressCreaterManager 视图，
			// 防止 ReleaseSolutionFactory 误释放调用方仍需用于变量播种与路由深拷贝的 SLM！
			ZeroElementFunction(EmptyElement, GetEleOrder(Factory, SF_SolutionInformation));
			ZeroElementFunction(EmptyElement, GetEleOrder(Factory, SF_QuestionFlowMap));
			ZeroElementFunction(EmptyElement, GetEleOrder(Factory, SF_AddressCreater));
			ReleaseSolutionFactoryFunction(EmptyElement, Factory);
		}
		catch (Element&) {
			SvcDiagF("[IST] s5x catch-element%c", 10); fflush(stderr);
			Ok = false;
		}
		catch (...) {
			SvcDiagF("[IST] s5x catch-other%c", 10); fflush(stderr);
			Ok = false;
		}
		return Ok;
	}

	// Domain = {Environment, out dedicated engine (optional)}; Range = UInt result.
	//   0 = failed; 1 = engine assembled and the service loop solution deployed
	//   (the host should then run RecursionMain on the returned engine).
	// Semantics: ensure the 0xFF00 bootstrap context system (context + BSDM +
	// dedicated engine + ACM), compile ServiceInspireLoop and deploy it onto the
	// dedicated engine question-flow map. Request claiming is controlled by the
	// op filter of ServiceRequestNext in the script, so ops not covered by the
	// script are left to the host dispatcher.
	// 引擎�?认�?? op 名单（ServiceRouteLoad 实际装入 SvcRoutes 的条�?名，
	// �? Infra 合成�?—�?��?��?�只见�?�求 op）�?��?�主 deny 名单同源取用�?
	// 单源防双轨漂移；RouteLoad �?更新时同步刷新�??
	std::string gSvcRouteOps;

	// 候选页登记（定义在文件后段），前置声明供引擎装配期调用。
	static void SandboxRegisterCandidatePage(Element& BSDM);

	// 前置声明：按需登记路由键（定义在文件后段；候选登记用它在引擎装配期
	// 把下一级启发任务的键先登记好）。
	// 信号量种子项的 SEH 壳。
//
// 为什么必须独立成函数：EES 的页槽形状不对时，EnvironmentSearcher 会按
// Element* 语义解引空基址，在 addr=0x28 上抛 AV；而 SvcAutoRegisterRouteKey
// 体内有 C++ 异常处理，__try 不能与它共存（C2712/C2713）。把可能 AV 的
// 两次播种单独关进这个 noinline 壳，单次失败只损失一个信号量项，不会把
// register 整条吞掉（症状是 [BKC] built=0、整条链没有入口且不报错）。
__declspec(noinline) static void SvcSeedSemGuarded(Element& Env, Element& KeyEl)
{
	__try {
		SeedInspireSemKeyItem(Env, KeyEl);
		SeedInspireSemRelItem(Env, KeyEl);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		fprintf(stderr, "[AUTO] semseed-av%c", 10);
		fflush(stderr);
	}
}

__declspec(noinline) bool SvcAutoRegisterRouteKey(Element& Env, const std::string& Nm);
	__declspec(noinline) static bool SvcDeepCopyElementGuarded(Element& Src, Element& Dst);
	__declspec(noinline) bool SvcRegisterPostKeyAsCandidate(Element& Env,
		const std::string& Nm, unsigned int& CandidateAddress);
	__declspec(noinline) static void InitSandboxCommonVarsGuarded(Element& Env, Element& SLM);
	__declspec(noinline) static void SeedSandboxLoginVarsGuarded(Element& Env, Element& SLM);

	bool ServiceEnginePrepareFunction(Element& Domain, Element& Range)
	{
		using namespace EES_Base_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace BootstrapInspireContext;

		fprintf(stderr, "[PREP] enter domks=%p domsz=%u rngks=%p%c",
			(void*)Domain.KeySpace, Domain.Size, (void*)Range.KeySpace, 10); fflush(stderr);
		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		fprintf(stderr, "[PREP] s0 domsz=%u%c", GetEleOrderSize(Domain), 10); fflush(stderr);
		Element& Env = GetEleOrder(Domain, 0);
		fprintf(stderr, "[PREP] s0a envks=%p envsz=%u%c", (void*)Env.KeySpace, Env.Size, 10); fflush(stderr);
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element& CoreKRSD = GetEleOrder(Env, Environment::CoreKRSDictionaries);
		fprintf(stderr, "[PREP] s0b eesks=%p eessz=%u ckks=%p%c",
			(void*)EES.KeySpace, EES.Size, (void*)CoreKRSD.KeySpace, 10); fflush(stderr);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		// 1) Bootstrap context system (idempotent ensure).
		{
			Element LoadDomain;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, LoadDomain);
			GetEleOrder(LoadDomain, 0) |= CoreKRSD;
			GetEleOrder(LoadDomain, 1) |= EES;
			Element Count;
			NewUIntElementFunction(EmptyElement, Count);
			try {
				BootstrapLoadInspireDictionariesFunction(LoadDomain, Count);
			}
			catch (...) {
			}
			ReleaseElementFunction(EmptyElement, Count);
			ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
			ReleaseElementFunction(EmptyElement, LoadDomain);
		}

		fprintf(stderr, "[PREP] s%d\n", 1); fflush(stderr);
		// 2) Fetch dedicated engine / BSDM / ACM from the 0xFF00 context.
		// These are borrowed views of the EES records: guard them so an
		// exception unwind zeroes the views instead of freeing the buffers.
		Element Engine, BSDM, ACM;
		ElementViewGuard GEngine(Engine), GBSDM(BSDM), GACM(ACM);
		{
			Element CtxSI, EngineSI, BSDMSI, ACMSI;
			GetUIntElement(UIntElement) = ContextSI;
			UIntToSuperIndexFunction(UIntElement, CtxSI);
			GetUIntElement(UIntElement) = KRSPDZSI;
			UIntToSuperIndexFunction(UIntElement, EngineSI);
			GetUIntElement(UIntElement) = DictionariesManagerSI;
			UIntToSuperIndexFunction(UIntElement, BSDMSI);
			GetUIntElement(UIntElement) = AddressCreaterSI;
			UIntToSuperIndexFunction(UIntElement, ACMSI);

			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 2) |= EES;

			GetEleOrder(ParaOrder, 1) |= EngineSI;
			ReadElementEnvironmentSearcherFunction(ParaOrder, Engine);
			GetEleOrder(ParaOrder, 1) |= BSDMSI;
			ReadElementEnvironmentSearcherFunction(ParaOrder, BSDM);
			GetEleOrder(ParaOrder, 1) |= ACMSI;
			ReadElementEnvironmentSearcherFunction(ParaOrder, ACM);

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, EngineSI);
			ReleaseElementFunction(EmptyElement, BSDMSI);
			ReleaseElementFunction(EmptyElement, ACMSI);
		}

		fprintf(stderr, "[PREP] s%d\n", 2); fflush(stderr);
		bool Ready = KRSPollingDrivenZeroTest(Engine, KRSPollingDrivenZero);
		if (!Ready) {
			ZeroElementFunction(EmptyElement, Engine);
			ZeroElementFunction(EmptyElement, BSDM);
			ZeroElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// 2.5) Register the service items into the 0xFF00 inspire context:
		//      key elements (pending-node MapInformation) at 164140-164144 and
		//      the per-op solution SLMs at 164150-164154. .pi leaves
		//      "{0xFF00, SI}" resolve these items at node execution time.
		//      Item protocol mirrors Q_A_Start PutInspireItem: probe Read ->
		//      missing items get Login + Sort, then Put the value.
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);
		Element ItemSI, EESPara, ParaPair, StreamValue;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, EESPara);
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntElement, ItemSI);
		GetEleOrder(EESPara, 0) |= ItemSI;   // context SI (fixed slot 0)
		GetEleOrder(EESPara, 2) |= EES;      // EES (fixed slot 2)

		auto PutSvcItem = [&](unsigned int ItemUInt, Element& Value, bool Move) {
			Element SlotSI;
			GetUIntElement(UIntElement) = ItemUInt;
			UIntToSuperIndexFunction(UIntElement, SlotSI);
			Element Probe;
			bool Exists = false;
			GetEleOrder(EESPara, 1) |= SlotSI;
			try {
				ReadElementEnvironmentSearcherFunction(EESPara, Probe);
				Exists = !NullElementSetTest(Probe, NullElementSet);
				ZeroElementFunction(EmptyElement, Probe);
			}
			catch (...) {
			}
			if (!Exists) {
				GetEleOrder(ParaPair, 0) |= ItemSI;
				GetEleOrder(ParaPair, 1) |= SlotSI;
				LoginElementEnvironmentSearcherFunction(ParaPair, EES);
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			}
			GetEleOrder(EESPara, 1) |= SlotSI;
			if (Move) {
				GetEleOrder(EESPara, 2) &= Value;
			}
			else {
				Element Keep;
				CopyElementFunction(Value, Keep);
				GetEleOrder(EESPara, 2) &= Keep;
			}
			GetEleOrder(EESPara, 0) |= ItemSI;
			PutElementEnvironmentSearcherFunction(EESPara, EES);
			GetEleOrder(EESPara, 2) |= EES;
			ReleaseElementFunction(EmptyElement, SlotSI);
		};

		// 字�?�串�?�? Put：Login 缺失�? + �? Value 放进�?控槽（�?�所有权移交）�??
		auto PutSvcKeyedItem = [&](const char* KeyStr, Element& Value) {
			Element KeyEl, KeyStream;
			NewStringFunction(EmptyElement, KeyEl);
			GetStringElement(KeyEl) = KeyStr;
			StringToStreamFunction(KeyEl, KeyStream);
			GetEleOrder(EESPara, 1) |= KeyStream;
			GetEleOrder(EESPara, 2) &= Value;
			GetEleOrder(EESPara, 0) |= ItemSI;
			PutElementEnvironmentSearcherFunction(EESPara, EES);
			GetEleOrder(EESPara, 2) |= EES;
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
			ReleaseElementFunction(EmptyElement, KeyEl);
			ReleaseElementFunction(EmptyElement, KeyStream);
		};

		fprintf(stderr, "[PREP] s%d\n", 3); fflush(stderr);
		const char* SvcKeyNames[7] = {
			"ServiceLoop", "ServicePing", "ServiceEcho",
			"ServiceDefault", "ServiceShutdown", "ServiceInspectQFlow",
			"ServiceInspectMachine" };
		for (unsigned int midK = 0; midK < 7; midK++) {
			GetStringElement(StringElement) = SvcKeyNames[midK];
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164140 + midK, StreamValue, true);
		}

		// 2.6) 自举语境项移植：正式编排 `BootstrapInspireLoop` /
		//      `BootstrapInspireBuild` 依赖 `Q_A_Start` 在**内核启动**
		//      时注入的一整组项（主循环键、ConstructKey、SkipOrder、
		//      收尾标志、解法串行信号量）。沙盒 `--sandbox` 路径原本
		//      一块空白，于是调试壳只能跑一轮、两跳以上的链不收敛。
		//      这里把那段初始化搬过来，语义与 `Startup.cpp` 的
		//      `PutInspireItem` 一致（探 Read → 缺则 Login + Sort → Put）。
		//
		//      为什么用 `PutSvcItem`：它与 `PutInspireItem` 的项协议相同，
		//      且 `Move=true` 走 `&=` 移交拥有值、`false` 走 `|=` 视图注册，
		//      与自举侧用法一一对应。值里凡是要被后续持有的一律先
		//      `CopyElementFunction` 深拷贝——语境项会活过本函数。
		{
			// 主循环键：SI 项须持独立缓冲（语境项活过全局元素析构）。
			//
			// `BootstrapInspireMapInformation` 是 `Bootstrap_Base` 的全局元素，
			// 由 `InitializeBootstrapInspireMapInformationFunction` 填成
			// 20 字节的 "BootstrapInspireMap"。`Q_A_Start` 会调它，
			// **沙盒路径从不调**——于是这个全局是空元素，
			// 直接拷贝注入得到一个 Size=0 的项。
			//
			// 后果很隐蔽：整链的 `BootstrapBuildKeyedSolution` 参数树第 1 项
			// 就是 `LoopKey`(164099)，取值时 `EESGetMap.MapActive` 对空项
			// 抛 `0xE06D7363`，`cst=14` 中断，节点按 2 参数签名退化执行，
			// 第二跳永远不成立（`[PDG] node=2` 只打印到 i=0 就断）。
			{
				// 走官方初始化函数，避免重复实现其字节格式。
				Element InitD, InitR;
				NewUIntElementFunction(EmptyElement, InitR);
				try { InitializeBootstrapInspireMapInformationFunction(InitD, InitR); }
				catch (...) {}
				ReleaseElementFunction(EmptyElement, InitR);
				fprintf(stderr, "[BOOTSEED] loopkey sz=%u%c",
					(unsigned)BootstrapInspireMapInformation.Size, 10);
				fflush(stderr);
			}
			{
				Element LoopKeyCopy;
				CopyElementFunction(BootstrapInspireMapInformation, LoopKeyCopy);
				PutSvcItem(164099, LoopKeyCopy, true);
				ReleaseElementFunction(EmptyElement, LoopKeyCopy);
			}
			// 流水线任务键与启发键。
			static const struct { unsigned int Item; const char* Key; } BootKeys[] = {
				{ 164100, "HeuristicA" },
				{ 164101, "HeuristicB" },
				{ 164102, "BootstrapContextConstruct" },
				{ 164103, "BootstrapConstructTask" },
				{ 164104, "BootstrapConstructBuild" },
				{ 164125, "BootstrapInspireCleanupA" },
				{ 164126, "BootstrapInspireLogoutA" },
				{ 164127, "BootstrapInspireCleanupB" },
				{ 164128, "BootstrapInspireLogoutB" },
				{ 164130, "BootstrapInspireWindDown" },
			};
			for (unsigned int midK = 0;
				midK < sizeof(BootKeys) / sizeof(BootKeys[0]); midK++) {
				GetStringElement(StringElement) = BootKeys[midK].Key;
				StringToStreamFunction(StringElement, StreamValue);
				PutSvcItem(BootKeys[midK].Item, StreamValue, true);
			}
			// ContextConstructAssign 的 AssignUnset 回落项。
			{
				Element DefSI;
				GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
				UIntToSuperIndexFunction(UIntElement, DefSI);
				PutSvcItem(164108, DefSI, true);
				ReleaseElementFunction(EmptyElement, DefSI);
			}
			// UInt 常量槽（Zero / RemoveNode 下标 / SolutionManager 槽）。
			{
				Element ConstUInt, ConstCopy;
				NewUIntElementFunction(EmptyElement, ConstUInt);
				static const unsigned int ConstVals[3] = { 0u, 1u, 7u };
				for (unsigned int midK = 0; midK < 3; midK++) {
					GetUIntElement(ConstUInt) = ConstVals[midK];
					CopyElementFunction(ConstUInt, ConstCopy);
					PutSvcItem(164114 + midK, ConstCopy, true);
				}
				ReleaseElementFunction(EmptyElement, ConstUInt);
			}
			// 跳过键序：分派选单 + Build 再入共用，覆盖全部基础设施键。
			{
				Element SkipOrder;
				GetUIntElement(UIntElement) = 7;
				UIntNewElementOrderFunction(UIntElement, SkipOrder);
				static const char* SkipNames[7] = {
					"BootstrapConstructTask", "BootstrapConstructBuild",
					"BootstrapContextConstruct",
					"BootstrapInspireCleanupA", "BootstrapInspireLogoutA",
					"BootstrapInspireCleanupB", "BootstrapInspireLogoutB" };
				for (unsigned int midK = 0; midK < 7; midK++) {
					GetStringElement(StringElement) = SkipNames[midK];
					StringToStreamFunction(StringElement, StreamValue);
					GetEleOrder(SkipOrder, midK) &= StreamValue;
				}
				PutSvcItem(164129, SkipOrder, true);
				ReleaseElementFunction(EmptyElement, SkipOrder);
			}
			// 收尾状态标志 + 解法串行信号量（Bool，初值假）。
			{
				Element FlagBool;
				NewBoolElementFunction(EmptyElement, FlagBool);
				for (unsigned int midK = 0; midK < 6; midK++) {
					Element FlagCopy;
					CopyElementFunction(FlagBool, FlagCopy);
					// 164117..164120 为 APosted/ADone/BPosted/BDone，
					// 164131/164132 为分派/构建串行信号量。
					PutSvcItem(midK < 4 ? 164117 + midK : 164127 + midK, FlagCopy, true);
				}
				ReleaseElementFunction(EmptyElement, FlagBool);
			}
			// 7 个流水线解法 SLM（分派/构造/收尾A/注销A/收尾B/注销B +
			// ContextConstructAssign）与主循环 SLM。正式编排靠它们做
			// "构建完成后自己抛下一段"的键控替换：
			//   BootstrapInspireLoop 图2 里 BootstrapBuildKeyedSolution
			//   按 ConstructKey/DispatchSLMSI… 这些语境项查 SLM 部署。
			// 缺了它们，链只能跑第一跳（本函数早期版本正是如此）。
			// 档案 SI 与 `Startup.cpp` 一一对应；读不到就跳过该项，
			// 不让单项失败打死整个沙盒启动。
			static const struct { const char* Name; const char* Folder; unsigned int SI; unsigned int Item; } PipePlans[] = {
				{ "ContextConstructAssign",     "..\\..\\KRS\\Context_KRS\\",    6, 164105 },
				{ "BootstrapInspireDispatch",   "..\\..\\KRS\\Bootstrap_KRS\\", 12, 164106 },
				{ "BootstrapInspireBuild",      "..\\..\\KRS\\Bootstrap_KRS\\", 13, 164107 },
				{ "BootstrapInspireCleanupA",   "..\\..\\KRS\\Bootstrap_KRS\\", 14, 164121 },
				{ "BootstrapInspireLogoutA",    "..\\..\\KRS\\Bootstrap_KRS\\", 15, 164122 },
				{ "BootstrapInspireCleanupB",   "..\\..\\KRS\\Bootstrap_KRS\\", 16, 164123 },
				{ "BootstrapInspireLogoutB",    "..\\..\\KRS\\Bootstrap_KRS\\", 17, 164124 },
				{ "BootstrapInspireLoop",       "..\\..\\KRS\\Bootstrap_KRS\\", 10, 164098 },
				{ "BootstrapInspireInitialize", "..\\..\\KRS\\Bootstrap_KRS\\", 11, 164113 },
			};
			for (unsigned int midK = 0;
				midK < sizeof(PipePlans) / sizeof(PipePlans[0]); midK++) {
				bool Loaded = false;
				Element PipeSLM;
				NewSolutionLanguageExplainManagerFunction(EmptyElement, PipeSLM);
				try {
					Loaded = SolutionArchiveReadFromFolder(
						PipePlans[midK].Folder, 0u, PipePlans[midK].SI, PipeSLM);
				}
				catch (...) { Loaded = false; }
				if (Loaded) {
					PutSvcItem(PipePlans[midK].Item, PipeSLM, true);
				}
				else {
					fprintf(stderr, "[BOOTSEED] slm-miss name=%s si=%u%c",
						PipePlans[midK].Name, PipePlans[midK].SI, 10);
					fflush(stderr);
					ZeroElementFunction(EmptyElement, PipeSLM);
				}
			}
			fprintf(stderr, "[BOOTSEED] done%c", 10);
			fflush(stderr);
		}

		// String-keyed shared slot items ("SvcNext", "BCR", ...). The .pi marks
		// them Common: the item must exist in the inspire context before the
		// first occupy/put, and must NOT be re-logged on re-activation of the
		// self-loop solution (SubEESLogin throws ExcESMLoginDuplicate).
		auto LoginSvcStringKey = [&](const char* KeyStr) {
			Element KeyEl, KeyStream;
			NewStringFunction(EmptyElement, KeyEl);
			GetStringElement(KeyEl) = KeyStr;
			StringToStreamFunction(KeyEl, KeyStream);
			Element Probe;
			bool Exists = false;
			GetEleOrder(EESPara, 1) |= KeyStream;
			try {
				ReadElementEnvironmentSearcherFunction(EESPara, Probe);
				Exists = !NullElementSetTest(Probe, NullElementSet);
				ZeroElementFunction(EmptyElement, Probe);
			}
			catch (...) {
			}
			if (!Exists) {
				GetEleOrder(ParaPair, 0) |= ItemSI;
				GetEleOrder(ParaPair, 1) |= KeyStream;
				try {
					LoginElementEnvironmentSearcherFunction(ParaPair, EES);
					SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				}
				catch (...) {
					// duplicate login is benign: the slot already exists
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			}
			// Empty item -> seed name-as-value. Leaf checkout is Get-first:
			// an empty context item throws during PD construction, so a
			// Range slot (SemRel/SvcNext/BCR/...) that starts empty can
			// never be first-written and the chain stalls in Wait. Chain
			// order guarantees the producer overwrites the placeholder
			// before any consumer constructs; real-valued slots
			// (SvcRoutes/WriteBusy/assist.task) are re-Put afterwards.
			{
				bool HasVal = false;
				try {
					Element PR;
					HasVal = ReadElementEnvironmentSearcherFunction(EESPara, PR) &&
						PR.KeySpace != nullptr;
					ZeroElementFunction(EmptyElement, PR);
				}
				catch (...) {
				}
				if (!HasVal) {
					Element SeedVal;
					CopyElementFunction(KeyStream, SeedVal);
					GetEleOrder(EESPara, 2) &= SeedVal;
					GetEleOrder(EESPara, 0) |= ItemSI;
					try { PutElementEnvironmentSearcherFunction(EESPara, EES); }
					catch (...) {}
					GetEleOrder(EESPara, 2) |= EES;
					ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 0));
				}
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
			ReleaseElementFunction(EmptyElement, KeyEl);
			ReleaseElementFunction(EmptyElement, KeyStream);
		};

		fprintf(stderr, "[PREP] s%d\n", 4); fflush(stderr);
		const char* SvcSlotKeys[] = {
			"LoopSem", "SemRel", "SemOk",
			"SvcNext", "SvcFound", "SvcPackage",
			"IsPing", "IsEcho", "IsShutdown", "OrA", "OrB", "OrC", "Known", "Unknown",
			"NeedDefault", "P1S", "P2S", "P3S", "P4S", "P5S",
			"IsQFlow", "PQ1S", "IsMach", "PQ2S",
			"BCR", "Produced", "SvcOp", "SvcParams", "EESEle",
			"PayPkg", "RespOrder", "Done", "Exited",
			"SvcRoutes", "RouteKey", "BKDom", "WriteBusy", "SvcOpFilter", "GateMark" };
		for (unsigned int midK = 0; midK < sizeof(SvcSlotKeys) / sizeof(const char*); midK++) {
			LoginSvcStringKey(SvcSlotKeys[midK]);
		}

		// assist.post 二级任务�?：responder �? TaskConst 叶子按名�?
		// {�?�?, "assist.task"}—�?�须有名�?项，否则 Occupy miss 抛异常�??
		fprintf(stderr, "[PREP] s%d\n", 5); fflush(stderr);
		LoginSvcStringKey("assist.task");
		{
			Element TKStr, TKVal;
			NewStringFunction(EmptyElement, TKStr);
			GetStringElement(TKStr) = "assist.task";
			StringToStreamFunction(TKStr, TKVal);
			PutSvcKeyedItem("assist.task", TKVal);
			ReleaseElementFunction(EmptyElement, TKStr);
		}

		// 信号量键 LoopSem：Common 入参�?�?=�?名即值�?��?�空槽会�?
		// SemTryAcquire 读不�? KeySpace 而提前返�? false，循�?�?重投
		// �?�?（PostIf SemOk 恒假）�??
		{
			Element LKStr, LKVal;
			NewStringFunction(EmptyElement, LKStr);
			GetStringElement(LKStr) = "LoopSem";
			StringToStreamFunction(LKStr, LKVal);
			PutSvcKeyedItem("LoopSem", LKVal);
			ReleaseElementFunction(EmptyElement, LKStr);
		}

		// AssistPost 旧档案以 ServiceField 提取请求字�?��?��?�字段名常量
		// �?�?"�?=�?�?"装填（task/TaskName/TaskKey �?族）�?
		{
			const char* FieldKeys[] = { "task", "TaskName", "TaskKey" };
			for (unsigned int midK = 0; midK < 3; midK++) {
				LoginSvcStringKey(FieldKeys[midK]);
				Element FKStr, FKVal;
				NewStringFunction(EmptyElement, FKStr);
				GetStringElement(FKStr) = FieldKeys[midK];
				StringToStreamFunction(FKStr, FKVal);
				PutSvcKeyedItem(FieldKeys[midK], FKVal);
				ReleaseElementFunction(EmptyElement, FKStr);
			}
		}


		// Assist 系脚�?（AssistPost/AssistEcho/AssistRegister/Unregister�?
		// �? String 参数�?槽：Unlimited �?境下叶子按名 Occupy—�?�先于部�?
		// 物化，未登录即抛。与 SvcSlotKeys 重�?��?�由 Login 容错吸收�?
		{
			fprintf(stderr, "[PREP] s%d\n", 7); fflush(stderr);
		const char* AssistSlotKeys[] = {
				"PkgCopy", "PostedS", "CtxKey", "SiKey", "DatKey",
				"CtxEl", "SiEl", "DatEl", "CtxSI", "SiSI",
				"context", "si", "data" };
			for (unsigned int midK = 0; midK < sizeof(AssistSlotKeys) / sizeof(const char*); midK++) {
				LoginSvcStringKey(AssistSlotKeys[midK]);
			}
		}


		// �?由表装填：ServiceRouteLoad 生成 {�?,SLM,标志} 序写�? SvcRoutes
		// 槽（�?合成 ServiceLoop/ServiceDefault 固定�?项）；WriteBusy �?初�??
		// false。工坊追加路由条�?后重�? RouteLoad 即热更新�?
		{
			Element RD, Routes;
			GetUIntElement(UIntElement) = 1;
			UIntNewElementOrderFunction(UIntElement, RD);
			GetEleOrder(RD, 0) |= EES;
			ZeroElementFunction(EmptyElement, Routes);
			try {
		fprintf(stderr, "[PREP] s%d\n", 8); fflush(stderr);
				ServiceRouteLoadFunction(RD, Routes);
			}
			catch (...) {
			}
			if (ElementOrderSetTest(Routes, ElementOrderSet) &&
				GetEleOrderSize(Routes) > 0) {
				fprintf(stderr, "service routes loaded: %u entries\n",
					(unsigned int)GetEleOrderSize(Routes));
				gSvcRouteOps.clear();
				for (unsigned int midR = 0; midR < GetEleOrderSize(Routes); midR++) {
					Element& RtE = GetEleOrder(Routes, midR);
					if (!ElementOrderSetTest(RtE, ElementOrderSet) ||
						GetEleOrderSize(RtE) < 1) continue;
					Element& RtN = GetEleOrder(RtE, 0);
					if (RtN.KeySpace == nullptr || RtN.Size == 0) continue;
					std::string RtOp(RtN.KeySpace, RtN.Size);
					while (!RtOp.empty() && RtOp.back() == '\0') RtOp.pop_back();
					if (RtOp.empty()) continue;
					if (!gSvcRouteOps.empty()) gSvcRouteOps += ',';
					gSvcRouteOps += RtOp;
				}
				PutSvcKeyedItem("SvcRoutes", Routes);
			}
			else {
				fprintf(stderr, "service routes: load failed\n");
			}
			ReleaseElementFunction(EmptyElement, RD);
			Element WBusy;
			NewBoolElementFunction(EmptyElement, WBusy);
			GetBoolElement(WBusy) = false;
			PutSvcKeyedItem("WriteBusy", WBusy);
		}

		// 方�?? SLM 加载：优先从知识库超索引字典�? Solution Archive 读取
		// （ServiceKRSData 生成�? 7 �?方�?��?�象组，档�?? SI = ISIOffset+40+i），
		// 读不到时回落 .lan/.pi 文件编译�?
		fprintf(stderr, "[PREP] s%d\n", 9); fflush(stderr);
		constexpr unsigned int SvcISIOffset = 0;
		constexpr unsigned int SvcArchiveBase = 40;
		Element& SvcEES = EES;
		// SLM 节点数（archive �?返完整�?�校验：节点�? 0 视为加载失败）�??
		auto PlanNodeCount = [&](Element& SLM) -> unsigned int {
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			try {
				// 引擎实际执�?�后图（SL_SecoundMap）�?��?�SolutionFactory 读�?�图�?
				Element& FM = GetEleOrder(SLM, SL_SecoundMap);
				if (!ElementOrderSetTest(FM, ElementOrderSet) ||
					GetEleOrderSize(FM) <= SLNO_Parameter) {
					return 0;
				}
				Element& Prm = GetEleOrder(FM, SLNO_Parameter);
				if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
					GetEleOrderSize(Prm) <= SLNO_End) {
					return 0;
				}
				return GetUIntElement(GetEleOrder(Prm, SLNO_End));
			}
			catch (...) {
				return 0;
			}
		};

		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			// 1) 知识库档案�?�道（EES �?�? �? 库文件夹直�?�），双�? 16 对象结构�?
			//    用独立临�? SLM，成功（后图节点完整）才�?移给输出�?
			{
				Element Tmp;
				NewSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
				// 直�?�库文件夹（内核 CoreKRSResolveKRSFile 同构）；EES �?�?
				// 通道暂不用�?��?�挂载物化不完整且�?�后索引重排会使视图失效�?
				bool Ok = false;
				{
					try {
						Ok = SolutionArchiveReadFromFolder("..\\..\\KRS\\Service_KRS\\",
							SvcISIOffset, SvcArchiveBase + PlanIndex, Tmp) &&
							PlanNodeCount(Tmp) > 0;
					}
					catch (...) {
						Ok = false;
					}
				}
				if (Ok) {
					SLM &= Tmp;	// �?有权�?移（Tmp 不释放）
					return true;
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
			}

			// 2) 回落 .lan/.pi 文件编译�?
			std::string LanPath = "..\\..\\KRS\\Data\\KRS_Solution\\";
			std::string PiPath = LanPath;
			LanPath += Name; LanPath += ".lan";
			PiPath += Name; PiPath += ".pi";
			bool Ok = false;
			try {
				Ok = ServiceEngine::CompileSolutionSLM(
					LanPath.c_str(), PiPath.c_str(), SLM);
			}
			catch (...) {
				Ok = false;
			}
			return Ok;
		};

		// SI-keyed constant items referenced by .pi "SuperIndex <SI>" leaves.
		{
			Element ValU, ValB;
			NewUIntElementFunction(EmptyElement, ValU);
			NewBoolElementFunction(EmptyElement, ValB);

			GetStringElement(StringElement) = "..\\..\\KRS\\Service_Exchange";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164170, StreamValue, true);
			GetUIntElement(ValU) = 1000;   PutSvcItem(164171, ValU, false);
			GetStringElement(StringElement) =
				"service.ping,service.echo,service.shutdown,"
				"service.inspect.qflow,service.inspect.machine";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164172, StreamValue, true);
			GetUIntElement(ValU) = 0;      PutSvcItem(164173, ValU, false);
			GetUIntElement(ValU) = 1;      PutSvcItem(164174, ValU, false);
			GetStringElement(StringElement) = "op";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164175, StreamValue, true);
			GetStringElement(StringElement) = "service.ping";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164176, StreamValue, true);
			GetStringElement(StringElement) = "service.echo";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164177, StreamValue, true);
			GetStringElement(StringElement) = "service.shutdown";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164178, StreamValue, true);
			GetBoolElement(ValB) = true;   PutSvcItem(164179, ValB, false);
			GetUIntElement(ValU) = 3;      PutSvcItem(164180, ValU, false);
			GetUIntElement(ValU) = 4;      PutSvcItem(164181, ValU, false);
			GetStringElement(StringElement) = "unknown_op";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164182, StreamValue, true);
			GetBoolElement(ValB) = false;  PutSvcItem(164183, ValB, false);
			GetStringElement(StringElement) = "pong";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164184, StreamValue, true);
			GetStringElement(StringElement) = "bye";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164185, StreamValue, true);
			GetStringElement(StringElement) = "params";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164186, StreamValue, true);
			GetStringElement(StringElement) = "service.inspect.qflow";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164187, StreamValue, true);
			GetStringElement(StringElement) = "service.inspect.machine";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164188, StreamValue, true);
			GetStringElement(StringElement) = "str";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164189, StreamValue, true);
			GetStringElement(StringElement) = "uint";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164190, StreamValue, true);
			GetStringElement(StringElement) = "bool";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164191, StreamValue, true);
			GetStringElement(StringElement) = "si";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164192, StreamValue, true);
			GetStringElement(StringElement) = "dbg-demo";
			StringToStreamFunction(StringElement, StreamValue);
			PutSvcItem(164193, StreamValue, true);
			GetUIntElement(ValU) = 2;      PutSvcItem(164194, ValU, false);
			GetUIntElement(ValU) = 300000; PutSvcItem(164195, ValU, false);
			GetUIntElement(ValU) = 60000;  PutSvcItem(164196, ValU, false);
			{
				Element SIE;
				GetUIntElement(ValU) = 65280;
				UIntToSuperIndexFunction(ValU, SIE);
				PutSvcItem(65280, SIE, false);
				ReleaseElementFunction(EmptyElement, SIE);
			}

			ReleaseElementFunction(EmptyElement, ValU);
			ReleaseElementFunction(EmptyElement, ValB);
		}

		// Compile the keyed sub-solutions and move each SLM body into the
		// inspire context (Startup convention: direct move; CopyElement is a
		// shallow copy whose child views dangle after the source releases).
		{
			const char* SubNames[6] = {
				"ServicePing", "ServiceEcho", "ServiceDefault", "ServiceShutdown",
				"ServiceInspectQFlow", "ServiceInspectMachine" };
			for (unsigned int midK = 0; midK < 6; midK++) {
				Element SubSLM;
				bool SubOk = LoadPlanSLM(SubNames[midK], midK + 1, SubSLM);
				if (SubOk) {
					PutSvcItem(164151 + midK, SubSLM, true);
				}
				else {
					ReleaseElementFunction(EmptyElement, SubSLM);
				}
			}
		}


		// 3) Compile the service loop solution and deploy it onto the engine.
		Element LoopSLM;
		fprintf(stderr, "[PREP] s%d\n", 10); fflush(stderr);
		bool Compiled = LoadPlanSLM("ServiceInspireLoop", 0, LoopSLM);
		fprintf(stderr, "[PREP] s10 compiled=%d%c", (int)Compiled, 10); fflush(stderr);


		// 3.5) Register the loop SLM and the catch-all BEPD page so the posted
		//      keys land in BCR and BuildKeyedSolution can rebuild the loop.
		bool Registered = false;
		if (Compiled) {
			try {
				Element SLMCopy;
				CopyElementFunction(LoopSLM, SLMCopy);
				PutSvcItem(164150, SLMCopy, true);

				fprintf(stderr, "[P10c] before LoopDict%c", 10); fflush(stderr);
				Element LoopDictionaries;
				NewBootstrapEmptyParentDictionariesFunction(
					EmptyElement, LoopDictionaries);
				Element Entry;
				GetUIntElement(UIntElement) = 2;
				UIntNewElementOrderFunction(UIntElement, Entry);
				Element EntrySI;
				GetUIntElement(UIntElement) = 164160;
				UIntToSuperIndexFunction(UIntElement, EntrySI);
				GetEleOrder(Entry, 0) |= EntrySI;
				CopyElementFunction(LoopSLM, SLMCopy);
				GetEleOrder(Entry, 1) &= SLMCopy;
				// 先把循环方案的 Common 常量播种进语境（DbgRoutes / BCR / DictBuilt 等）。
				//
				// .pi 里这些是 `Common` 行，值落在语境项里，脚本按参数名取值。
				// 此前这里只做了 `Login`（把 SLM 写进候选字典），从未做常量
				// 播种，于是 `DbgRoutes` 在语境里根本不存在：
				// `[RTD] bcr-in sz=0` → `[RT] valid=0` → `[BKC] bcr n=0`
				// → `BootstrapBuildKeyedSolution` 永远停在 pending。
				// 播种必须早于 Login：Login 会把 End 推进并在其下标写行。
				try { InitSandboxCommonVarsGuarded(Env, LoopSLM); }
				catch (...) {
					fprintf(stderr, "[P10s] seed-abort%c", 10); fflush(stderr);
				}
				fprintf(stderr, "[P10d] before loop login%c", 10); fflush(stderr);
				LoginBootstrapEmptyParentDictionariesFunction(
					Entry, LoopDictionaries);
				// BEPD login defaults AllowLoad=false -- without an explicit
				// allow, CatchInspire matches nothing, BCR stays empty, and
				// the self-repost/request pendings are never consumed.
				{
					Element EnableDom;
					NewOrderedPairFunction(EmptyElement, EnableDom);
					NewUIntElementFunction(EmptyElement,
						GetEleOrder(EnableDom, 0));
					GetUIntElement(GetEleOrder(EnableDom, 0)) = 0;
					NewBoolElementFunction(EmptyElement,
						GetEleOrder(EnableDom, 1));
					GetBoolElement(GetEleOrder(EnableDom, 1)) = true;
					SetBootstrapEmptyParentAllowLoadFunction(
						EnableDom, LoopDictionaries);
					ReleaseElementFunction(EmptyElement, EnableDom);
				}
				ReleaseElementFunction(EmptyElement, EntrySI);
				ReleaseElementFunction(EmptyElement, Entry);

				Element PageSI, PageAddress;
				NewUIntElementFunction(EmptyElement, PageAddress);
				GetUIntElement(UIntElement) = 164161;
				UIntToSuperIndexFunction(UIntElement, PageSI);
				GetEleOrder(ParaPair, 0) |= PageSI;
				GetEleOrder(ParaPair, 1) |= BSDM;
				SelectBootstrapSolutionDictionariesManagerFunction(
					ParaPair, PageAddress);
				if (GetUIntElement(PageAddress) == UINT_MAX) {
					LoginBootstrapSolutionDictionariesManagerFunction(
						PageSI, BSDM);
					SelectBootstrapSolutionDictionariesManagerFunction(
						ParaPair, PageAddress);
				}
				if (GetUIntElement(PageAddress) != UINT_MAX) {
					GetEleOrder(ParaPair, 0) |= PageAddress;
					GetEleOrder(ParaPair, 1) &= LoopDictionaries;
					SetBootstrapSolutionDictionariesManagerDictionariesFunction(
						ParaPair, BSDM);
					Element DictMap;
					GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
					{
						// DictMap 是"6 个 Map 原始字节"的序：每槽 Size=sizeof(Map)，
						// 缓冲里是 {Set*,Set*,MapFunction}。它只是搬运载体，
						// 不该被 DeepCopyElement 当 Element 递归；这里把每槽形状打出来。
						fprintf(stderr, "[MAPD] dmks=%p dmsz=%u dmn=%u sizeofMap=%u%c",
							(void*)DictMap.KeySpace, DictMap.Size,
							(unsigned int)GetEleOrderSize(DictMap), (unsigned int)sizeof(Map), 10);
						for (unsigned int MI = 0; MI < GetEleOrderSize(DictMap) && MI < 6; MI++) {
							Element& ME = GetEleOrder(DictMap, MI);
							fprintf(stderr, "[MAPD]  s%u ks=%p sz=%u ordtest=%d%c",
								MI, (void*)ME.KeySpace, ME.Size,
								(int)ElementOrderSetTest(ME, ElementOrderSet), 10);
						}
						fflush(stderr);
					}
					GetEleOrder(ParaPair, 1) &= DictMap;
					SetBsdmDictionariesMapGuarded(
						ParaPair, BSDM);
					Registered = true;
				}
				else {
					ReleaseElementFunction(EmptyElement, LoopDictionaries);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
				ReleaseElementFunction(EmptyElement, PageAddress);
				ReleaseElementFunction(EmptyElement, PageSI);
			}
			catch (...) {
				Registered = false;
			}
		}

		// 3.6) 分支候选页：同一个父问题（启发任务）的多个可选方案。
		//
		// 候选条目的键域 = {父问题键, {参数名, 期望值}}：
		//   ① 父问题键让条目"成为该问题的候选"（匹配的第一步）；
		//   ② 判据让匹配阶段按父任务节点的**实际参数**把不适配的候选筛掉。
		// 于是"选哪一个方案"发生在自举流程的匹配里，投递端只给问题键与参数，
		// 不认识任何方案名。下一级启发任务的键同时登记，静态占位符晋升后
		// 才可能有解法可建。
		{
			// 候选页基础设施登记（兼容 164162 空候选页）：
			try { SandboxRegisterCandidatePage(BSDM); }
			catch (...) { fprintf(stderr, "[CAND] page-register-abort%c", 10); fflush(stderr); }

			// 动态扫描全部知识库目录下的 branch_filters.txt（不再硬编码 BranchCandidateRow 表）：
			// 为每个多分支问题建立独立 BEPD 候选页并绑定其专属筛选解决方案键。
			unsigned int CandLogged = 0;
			try {
				BootstrapBranchFilterScanAllKRS(nullptr);
				CandLogged = SvcSandboxPopulateBranchFilters(Env);
			}
			catch (...) {
				fprintf(stderr, "[CAND] register-abort%c", 10); fflush(stderr);
			}
			fprintf(stderr, "[CAND] branch candidates logged=%u next-routes=registered%c",
				CandLogged, 10);
			fflush(stderr);
		}

		fprintf(stderr, "[PREP] s%d\n", 11); fflush(stderr);
		bool Deployed = false;
		if (Compiled) {
			Deployed = DeployLoopSolution(Env, Engine, ACM, LoopSLM);
		}
		fprintf(stderr, "service engine: loop %s, items %s\n",
			Deployed ? "deployed" : "deploy-failed",
			Registered ? "registered" : "register-failed");
		InstallSvcPMapSet(Engine);

		// 4) Hand the dedicated engine back to the host (Domain[1], optional).
		//    Borrow-view only: the engine body lives in the 0xFF00 context;
		//    a deep copy would detach it from the deployed QuestionMap.
		if (GetEleOrderSize(Domain) > 1) {
			GetEleOrder(Domain, 1) |= Engine;
		}

		GetUIntElement(Range) = Deployed ? 1u : 0u;

		ReleaseElementFunction(EmptyElement, StreamValue);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EESPara);
		ReleaseElementFunction(EmptyElement, ItemSI);
		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseElementFunction(EmptyElement, LoopSLM);
		ZeroElementFunction(EmptyElement, Engine);
		ZeroElementFunction(EmptyElement, BSDM);
		ZeroElementFunction(EmptyElement, ACM);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	// 候选页登记（164162）：把"空候选字典"挂进 BSDM 的候选页。
	//
	// 位置很重要：必须在 `RealCalc` 分支候选的 `try` **之外**执行。
	// 那段 `try` 里任一 `LoadPlanSLM` 失败都会让整段被跳过，候选页于是
	// 从未建立，`CANDREG` 按超索引查必然落空 —— 表现就是 `post` 建不出链、
	// 自举构建停在 `BootstrapBuildKeyedSolution`。
	static void SandboxRegisterCandidatePage(Element& BSDM)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace BootstrapEmptyParentDictionaries_Struct;

		Element CandPageDict, UIntElement;
		Element PageSI, PageAddress, ParaOrder2;
		NewBootstrapEmptyParentDictionariesFunction(EmptyElement, CandPageDict);
		NewUIntElementFunction(EmptyElement, UIntElement);
		NewUIntElementFunction(EmptyElement, PageAddress);

		GetUIntElement(UIntElement) = 164162;
		UIntToSuperIndexFunction(UIntElement, PageSI);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder2);

		GetEleOrder(ParaOrder2, 0) |= PageSI;
		GetEleOrder(ParaOrder2, 1) |= BSDM;

		SelectBootstrapSolutionDictionariesManagerFunction(ParaOrder2, PageAddress);
		if (GetUIntElement(PageAddress) == UINT_MAX) {
			try { LoginBootstrapSolutionDictionariesManagerFunction(PageSI, BSDM); }
			catch (...) { fprintf(stderr, "[CAND] page login-throw%c", 10); fflush(stderr); }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 1));
			GetEleOrder(ParaOrder2, 0) |= PageSI;
			GetEleOrder(ParaOrder2, 1) |= BSDM;
			SelectBootstrapSolutionDictionariesManagerFunction(ParaOrder2, PageAddress);
		}

		if (GetUIntElement(PageAddress) != UINT_MAX) {
			Element DictMove;
			// ★ 必须**深拷贝**，不能 `&=`。
			//
			// `&=` 只搬描述符：`CandPageDict` 的页缓冲所有权交给了 BSDM 的
			// 候选页，但本函数末尾仍会 `ReleaseElementFunction(CandPageDict)`
			// —— 同一块页缓冲被释放两次。第二次释放后候选页里的页条目
			// 指向已回收内存：描述符看着完好，`pgsz` 却从 1024 变成 0
			//（实测 [BRs] 页号相同、指针变了、页内槽数为 0），
			// `CANDREG` 于是永远查不到候选页，`post` 建不出链。
			//
			// 这份字典是"引擎自带的基础设施"，必须由 BSDM 页面**独占持有**。
			CopyElementFunction(CandPageDict, DictMove);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 1));
			GetEleOrder(ParaOrder2, 0) |= PageAddress;
			GetEleOrder(ParaOrder2, 1) &= DictMove;
			SetBootstrapSolutionDictionariesManagerDictionariesFunction(ParaOrder2, BSDM);

			Element DictMap;
			GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 1));
			GetEleOrder(ParaOrder2, 0) |= PageAddress;
			GetEleOrder(ParaOrder2, 1) &= DictMap;
			SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(ParaOrder2, BSDM);
			fprintf(stderr, "[CAND] page si=164162 registered addr=%u%c",
				GetUIntElement(PageAddress), 10); fflush(stderr);
		}
		else {
			fprintf(stderr, "[CAND] page si=164162 NOT registered%c", 10); fflush(stderr);
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder2, 1));
		ReleaseElementFunction(EmptyElement, PageAddress);
		ReleaseElementFunction(EmptyElement, PageSI);
		ReleaseElementFunction(EmptyElement, ParaOrder2);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, CandPageDict);
	}

	// ===== 进程级沙盒（--sandbox daemon）：�?立临时引擎�?�配 + 方�?�试�? =====

	// 装配�?立临时引擎（�? BootstrapEnsureInspireContext 引擎段：NewKRSPDZ +
	// ThreadMap + QuestionFlowMap + UMS + RecursionFlowMap + EESMap + ACM �?
	// 流图）�?�引擎本体不登录�?境�?��?�由调用方持有并移交驱动线程�?
	static bool SandboxAssembleEngine(Element& Env, Element& Engine, Element& ACM)
	{
		using namespace KRSPollingDrivenZero_Struct;
		try {
			NewKRSPollingDrivenZeroFunction(EmptyElement, Engine);

			Element ThreadMap;
			ConstructKRSPollingDrivenZeroThreadMapFunction(EmptyElement, ThreadMap);
			SetKRSPollingDrivenZeroThreadMapFunction(ThreadMap, Engine);

			Element QuestionFlowMap;
			NewQuestionFlowMapFunction(EmptyElement, QuestionFlowMap);
			SetKRSPollingDrivenZeroQuestionMapFunction(QuestionFlowMap, Engine);

			SetKRSPollingDrivenZeroUniversalMapSearcherFunction(
				UniversalMapSearcherElement, Engine);

			KRSPollingDrivenZeroConstructRecursionFlowMapFunction(
				EmptyElement, Engine);

			Element UIntE, ParaOrder;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = 3;
			UIntNewElementOrderFunction(UIntE, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntE);
			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Env, Environment::EES);
			ConstructKRSPollingDrivenZeroEESMapFunction(EmptyElement,
				GetEleOrder(ParaOrder, 1));
			SetKRSPollingDrivenZeroEESFunction(ParaOrder, Engine);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			ReleaseElementFunction(EmptyElement, ParaOrder);

			NewAddressCreaterManagerFunction(EmptyElement, ACM);
			SetAddressCreaterManagerMapFunction(
				GetEleOrder(Engine, KRSPDZ_QuestionMap), ACM);

			InstallSvcPMapSet(Engine);
			return true;
		}
		catch (...) {
			return false;
		}
	}

	// 段基�? �? 库文件夹（档案直读�?�道）�??
	static const char* SandboxSegFolder(unsigned int Seg)
	{
		switch (Seg) {
		case 0x10000: return "KRS_Base";
		case 0x20000: return "Bootstrap_KRS";
		case 0x70000: return "Constant_KRS";
		case 0x80000: return "Service_KRS";
		case 0x90000: return "Context_KRS";
		case 0xA0000: return "Workshop_KRS";
		case 0xB0000: return "Assist_KRS";
		case 0x250000: return "Filter_KRS";
		case 0xC0000: return "Form_KRS";
		case 0xD0000: return "MathInit_KRS";
		case 0xE0000: return "Calc_KRS";
		}
		return nullptr;
	}

	// 按磁盘反查库目录：上面的 SandboxSegFolder 是硬编码段表，
	// 新建库（如 Monitor_KRS 0x3B0000）不在表里，导致归档到新库的
	// 方案无法被沙盐物化（MaterializeSandboxSLM 返回 false → register 失败）。
	// 这里直接扫 KRS\*\<SI>.txt，拿到含该归档 SI 的库目录名。
	static const char* SandboxSegFolderByFile(unsigned int ArchiveSI)
	{
		static char Buf[260];
		WIN32_FIND_DATAA FD;
		HANDLE H = FindFirstFileA("..\\..\\KRS\\*", &FD);
		if (H == INVALID_HANDLE_VALUE) return nullptr;
		std::string Want = std::to_string(ArchiveSI) + ".txt";
		do {
			if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
			std::string N2(FD.cFileName);
			if (N2 == "." || N2 == "..") continue;
			std::string F = "..\\..\\KRS\\" + N2 + "\\" + Want;
			FILE* Fp = nullptr;
			if (fopen_s(&Fp, F.c_str(), "rb") == 0 && Fp != nullptr) {
				fclose(Fp);
				sprintf_s(Buf, sizeof(Buf), "%s", N2.c_str());
				FindClose(H);
				return Buf;
			}
		} while (FindNextFileA(H, &FD));
		FindClose(H);
		return nullptr;
	}

	bool ServiceSandboxRunFunction(Element& Domain, Element& Range)
	{
		std::cout << "[RUN] ServiceSandboxRunFunction entered" << std::endl;
		// 每�?�运行尝试先重置绑定缓存：物�?/部署失败�?�?
		// 不再残留上一�?方�?�的变量绑定（sandbox.vars 数据源）�?
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr) { delete gSandboxVarBind; gSandboxVarBind = nullptr; }
			gSandboxVarBindTag.clear();
		}
		TeardownSandboxStepEngine();
		using namespace KRSPollingDrivenZero_Struct;
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 5;
		UIntNewElementOrderFunction(UIntE, Range);
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);
		GetBoolElement(BoolE) = false;
		GetEleOrder(Range, 2) &= BoolE;
		ReleaseElementFunction(EmptyElement, BoolE);
		GetUIntElement(UIntE) = 0;
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 3));
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 4));

		unsigned int ArchiveSI = GetEleOrderSize(Domain) > 1 &&
			GetEleOrder(Domain, 1).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain, 1)) : 0;
		std::string Name;
		if (GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).KeySpace != nullptr &&
			GetEleOrder(Domain, 2).Size > 0) {
			Name.assign(GetEleOrder(Domain, 2).KeySpace,
				GetEleOrder(Domain, 2).Size - 1);
		}
		unsigned int Rounds = GetEleOrderSize(Domain) > 3 &&
			GetEleOrder(Domain, 3).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain, 3)) != 0
			? GetUIntElement(GetEleOrder(Domain, 3)) : 40;
		unsigned int TimeoutMs = GetEleOrderSize(Domain) > 4 &&
			GetEleOrder(Domain, 4).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain, 4)) != 0
			? GetUIntElement(GetEleOrder(Domain, 4)) : 15000;

		// 1) 物化 SLM（档�? SI �? KRS_Solution 脚本名）
		Element SLM;
		bool Loaded = false;
		if (ArchiveSI != 0) {
			unsigned int AOff = (ArchiveSI >= 0x10000u) ? (ArchiveSI & 0xFFFF0000u) : 0u;
			// 支持 Name 带 "KBId\Plan" 或 "KBId" 提示定位 0 基知识库目录
			std::string HintFolder;
			if (AOff == 0 && !Name.empty()) {
				size_t Sl = Name.find_first_of("\\/");
				std::string Cand = (Sl != std::string::npos) ? Name.substr(0, Sl) : Name;
				if (Cand.size() > 4 && Cand.substr(Cand.size() - 4) == "_KRS") {
					HintFolder = Cand;
				}
			}
			const char* Folder = !HintFolder.empty() ? HintFolder.c_str() :
				(AOff != 0 ? SandboxSegFolder(AOff) : nullptr);
			if (Folder == nullptr && AOff != 0) Folder = SandboxSegFolderByFile(ArchiveSI);
			if (Folder != nullptr) {
				NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				try {
					Loaded = SolutionArchiveReadFromFolder(
						std::string("..\\..\\KRS\\") + Folder + "\\",
						AOff, ArchiveSI, SLM);
				}
				catch (...) { Loaded = false; }
				if (!Loaded) {
					ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				}
			}
			else if (AOff == 0) {
				// 0基 ArchiveSI 扫描 KRS\*\merged.txt 定位唯一或首个可读档案
				WIN32_FIND_DATAA FD;
				HANDLE H = FindFirstFileA("..\\..\\KRS\\*_KRS", &FD);
				if (H != INVALID_HANDLE_VALUE) {
					do {
						if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
						std::string N2(FD.cFileName);
						NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
						try {
							Loaded = SolutionArchiveReadFromFolder(
								"..\\..\\KRS\\" + N2 + "\\", 0u, ArchiveSI, SLM);
						}
						catch (...) { Loaded = false; }
						if (Loaded) break;
						ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
					} while (FindNextFileA(H, &FD));
					FindClose(H);
				}
			}
		}
		else if (!Name.empty()) {
			auto ProbePairRun = [](const std::string& Base, std::string& OutLan, std::string& OutPi) -> bool {
				std::string L = Base + ".lan";
				std::string P = Base + ".pi";
				FILE* LF = nullptr; fopen_s(&LF, L.c_str(), "rb");
				FILE* PF = nullptr; fopen_s(&PF, P.c_str(), "rb");
				bool Ok = (LF != nullptr && PF != nullptr);
				if (LF) fclose(LF);
				if (PF) fclose(PF);
				if (Ok) { OutLan = L; OutPi = P; }
				return Ok;
			};
			std::string Lan = "..\\..\\KRS\\Data\\KRS_Solution\\" + Name + ".lan";
			std::string Pi = "..\\..\\KRS\\Data\\KRS_Solution\\" + Name + ".pi";
			bool BothOk = ProbePairRun("..\\..\\KRS\\Data\\KRS_Solution\\" + Name, Lan, Pi);
			if (!BothOk) BothOk = ProbePairRun("..\\..\\KRS\\Data\\KRS_Solution\\cases\\" + Name, Lan, Pi);
			if (!BothOk) BothOk = ProbePairRun("..\\..\\KRS\\ImGui_KRS\\examples\\" + Name, Lan, Pi);
			if (BothOk) {
				try {
					Loaded = ServiceEngine::CompileSolutionSLM(
						Lan.c_str(), Pi.c_str(), SLM);
				}
				catch (...) { Loaded = false; }
			}
		}
		if (!Loaded) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
			GetUIntElement(GetEleOrder(Range, 0)) = 3;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
			ReleaseElementFunction(EmptyElement, SLM);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}

		// 2) 装配 + 部署
		Element& Env = GetEleOrder(Domain, 0);
		Element Engine, ACM, VarBind;
		bool Deployed = false;
		try {
			Deployed = SandboxAssembleEngine(Env, Engine, ACM) &&
				DeployLoopSolution(Env, Engine, ACM, SLM, &VarBind);
		}
		catch (...) { Deployed = false; }
		ReleaseElementFunction(EmptyElement, SLM);
		if (!Deployed) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
			GetUIntElement(GetEleOrder(Range, 0)) = 0;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
			ReleaseElementFunction(EmptyElement, Engine);
			ReleaseElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, VarBind);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}

		// 变量绑定入库（sandbox.vars 数据源；�?回合�?尾再按�?�转�?）�??
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr) { delete gSandboxVarBind; gSandboxVarBind = nullptr; }
			if (ElementOrderSetTest(VarBind, ElementOrderSet)) {
				gSandboxVarBind = new Element();
				*gSandboxVarBind &= VarBind;
				gSandboxVarBindTag = !Name.empty() ? Name
					: ("archive:" + std::to_string(ArchiveSI));
			}
		}

		// 3) 堆移�? + 驱动线程。Done 为驱动完成标志：宿主�? Done/超时决定
		//    引擎归�?�（线程已�??→�?�主 ReleaseKRSPDZ；线程未�?→引擎留堆移�?
		//    线程�?然终结后由进程回收�?��?�沙盒进程级隔�?�接受�?�限制）�?
		Element* HeapEngine = new Element();
		*HeapEngine &= Engine;
		Element* HeapACM = new Element();
		*HeapACM &= ACM;
		std::atomic<bool>* Done = new std::atomic<bool>(false);
		std::thread([HeapEngine, Done]() {
			try {
				KRSPollingDrivenZeroRecursionMainFunction(
					EmptyElement, *HeapEngine);
			}
			catch (...) {}
			Done->store(true);
		}).detach();

		// 4) 按轮采集�?答流图快照（inspect �?�? QFM 锁）
		std::vector<Element> Snaps;
		unsigned int Ticks = 0;
		bool Finished = false;
		unsigned int IdleRounds = 0;
		unsigned long long T0 = GetTickCount64();
		while (Ticks < Rounds && GetTickCount64() - T0 < TimeoutMs &&
			!Done->load()) {
			Sleep(200);
			Ticks++;
			Element Snap;
			try {
				Element IDom, IU;
				NewUIntElementFunction(EmptyElement, IU);
				GetUIntElement(IU) = 1;
				UIntNewElementOrderFunction(IU, IDom);
				ReleaseElementFunction(EmptyElement, IU);
				GetEleOrder(IDom, 0) |= *HeapEngine;
				ServiceInspectQFlowGuardedFunction(IDom, Snap);
				ZeroElementFunction(EmptyElement, GetEleOrder(IDom, 0));
				ReleaseElementFunction(EmptyElement, IDom);
			}
			catch (...) {
				GetUIntElement(UIntE) = 0;
				UIntNewElementOrderFunction(UIntE, Snap);
			}
			Element Pair, TickE;
			GetUIntElement(UIntE) = 2;
			UIntNewElementOrderFunction(UIntE, Pair);
			NewUIntElementFunction(EmptyElement, TickE);
			GetUIntElement(TickE) = Ticks;
			GetEleOrder(Pair, 0) &= TickE;
			GetEleOrder(Pair, 1) &= Snap;
			Snaps.push_back(Pair);

			unsigned int InFlight = 0;
			try { InFlight = QuestionFlowExecInFlight(*HeapEngine); }
			catch (...) { InFlight = 0; }
			bool Ex = false;
			if (GetEleOrderSize(*HeapEngine) > KRSPDZ_Exit) {
				Element& ExE = GetEleOrder(*HeapEngine, KRSPDZ_Exit);
				Ex = ExE.KeySpace != nullptr && ExE.Size > 0 &&
					ExE.KeySpace[0] != 0;
			}
			if (Ex) { Finished = true; break; }
			if (InFlight == 0 && Ticks >= 3) {
				if (++IdleRounds >= 3) { Finished = true; break; }
			}
			else { IdleRounds = 0; }
		}
		if (Done->load()) Finished = true;
		bool TimedOut = !Finished;

		// 5) 引擎归�?�：等驱动线程最�? 0.5s �?出后释放；未�?则留堆�??
		//    仅在超时（真实卡死）时促�?—�?��?�常 Finished �?径下引擎
		//    �?能仍有尾部节点待派发，置 Exit 会截�?在�?�工作�??
		for (int W = 0; W < 25 && !Done->load(); W++) Sleep(20);
		if (Done->load()) {
			// ä¸»å¾ªç¯éåºâ èç¹çº¿ç¨å½é¶ï¼detached æ å°ä»å¯è½ææ§ QFM
			// æè¿°ç¬¦è· Expandââåç­å¨é£è®¡æ°æç©ºåæå­å¨ï¼å¦åæ»ç
			// çº¿ç¨å¯¹é domks åå¤åéï¼[EXP] çåæ¥æºä¹ä¸ï¼ã
			for (int W = 0; W < 100; W++) {
				unsigned int InF = 0;
				try { InF = QuestionFlowExecInFlight(*HeapEngine); }
				catch (...) { InF = 0; }
				if (InF == 0) break;
				Sleep(10);
			}
			try {
				ReleaseKRSPollingDrivenZeroFunction(EmptyElement, *HeapEngine);
			}
			catch (...) {}
			delete HeapEngine;
			delete HeapACM;
			delete Done;
		}
		else {
			// 留堆移交（含 Done—�?�线程�??出时仍会写它，提�? delete
			// �? use-after-free）�?��?�超时引擎置 Exit 促�??，�?�常收敛
			// 引擎继续跑到 PDZ_End �?行�??出；元素由进程回收�??
			if (TimedOut) {
				try {
					if (GetEleOrderSize(*HeapEngine) > KRSPDZ_Exit &&
						GetEleOrder(*HeapEngine, KRSPDZ_Exit).KeySpace != nullptr &&
						GetEleOrder(*HeapEngine, KRSPDZ_Exit).Size > 0) {
						GetEleOrder(*HeapEngine, KRSPDZ_Exit).KeySpace[0] = 1;
					}
				}
				catch (...) {}
			}
		}

		// 6) �? Range
		Element CodeE, TicksE, ToE;
		NewUIntElementFunction(EmptyElement, CodeE);
		NewUIntElementFunction(EmptyElement, TicksE);
		NewBoolElementFunction(EmptyElement, ToE);
		GetUIntElement(CodeE) = TimedOut ? 2u : 1u;
		GetUIntElement(TicksE) = Ticks;
		GetBoolElement(ToE) = TimedOut;
		GetEleOrder(Range, 0) &= CodeE;
		GetEleOrder(Range, 1) &= TicksE;
		GetEleOrder(Range, 2) &= ToE;
		Element TraceOrder;
		GetUIntElement(UIntE) = (unsigned int)Snaps.size();
		UIntNewElementOrderFunction(UIntE, TraceOrder);
		for (unsigned int I = 0; I < Snaps.size(); I++) {
			GetEleOrder(TraceOrder, I) &= Snaps[I];
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 3));
		GetEleOrder(Range, 3) &= TraceOrder;

		// 7) 变量�?�?：部署期捕获�? {�?,�?境SI,项键} 绑定按现值�?�回�?
		//    �?境项存�?�主 EES—�?�引擎释放与否均�?读�??
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr) {
				Element VarsOut;
				try { DumpSandboxVars(Env, *gSandboxVarBind, VarsOut); }
				catch (...) {}
				if (ElementOrderSetTest(VarsOut, ElementOrderSet)) {
					ZeroElementFunction(EmptyElement, GetEleOrder(Range, 4));
					GetEleOrder(Range, 4) &= VarsOut;
				}
				else {
					ReleaseElementFunction(EmptyElement, VarsOut);
				}
			}
		}
		ReleaseElementFunction(EmptyElement, VarBind);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// sandbox.vars：按�?近一�? sandbox.run 捕获的绑定重�?�?境项现�?��??
	// Domain = {Environment}；Range = 变量记录序（无绑定时空序）�??
	static std::set<std::string> gDbgScopeVarNames;
	// 作用域合并变量绑定：存活链构建的 SLM 参数行 → {名,0xFF00语境SI,项键}×N；
	// 非空时优先于 gSandboxVarBind——对齐脚本调试工序（解法全参数绑定），
	// 而非只含投递 spec 接口参数。每次快照按存活链重建。
	static Element* gDbgScopeVarBind = nullptr;
	bool ServiceSandboxVarsFunction(Element& Domain, Element& Range)
	{
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 0;
		UIntNewElementOrderFunction(UIntE, Range);
		ReleaseElementFunction(EmptyElement, UIntE);
		if (GetEleOrderSize(Domain) < 1) return true;
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		Element* Bind = (gDbgScopeVarBind != nullptr &&
			ElementOrderSetTest(*gDbgScopeVarBind, ElementOrderSet) &&
			GetEleOrderSize(*gDbgScopeVarBind) > 0)
			? gDbgScopeVarBind : gSandboxVarBind;
		if (Bind == nullptr) return true;
		Element VarsOut;
		try {
			const std::set<std::string>* NF = gDbgScopeVarNames.empty()
				? nullptr : &gDbgScopeVarNames;
			DumpSandboxVars(GetEleOrder(Domain, 0), *Bind, VarsOut, NF);
		}
		catch (...) {}
		if (ElementOrderSetTest(VarsOut, ElementOrderSet)) {
			if (SvcDiagOn()) {
				fprintf(stderr, "[VARDUMP] outN=%u ok=1%c", GetEleOrderSize(VarsOut), 10);
				fflush(stderr);
			}
			ReleaseElementFunction(EmptyElement, Range);
			Range &= VarsOut;
		}
		else {
			if (SvcDiagOn()) {
				fprintf(stderr, "[VARDUMP] outN=0 ok=0%c", 10);
				fflush(stderr);
			}
			ReleaseElementFunction(EmptyElement, VarsOut);
		}
		return true;
	}

	// �?近成�? sandbox.run 的方案名/档�?�标识（无绑定时为空串）�?
	std::string ServiceSandboxVarTagFunction()
	{
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		return gSandboxVarBindTag;
	}

	// 按名字读一个语境项的 UInt 值（案例调试断言用）。
	//
	// 为什么不复用 `sandbox.vars`：那条管道的载荷在 `SvcVarsArr` 里
	// 每项 `GetEleOrderSize(R)==0`，全被 `<7` 挡掉，线上变成 `vars: []`。
	// 案例断言只需要 {名字 → UInt}，直接按绑定读 EES 更短。
	//
	// **输出槽常常没有名字**：绑定的名字取自 spec 叶子描述符的 `LP[1]`，
	// 而输出槽（`.pi` 里写成 Login 的那个）在 RangeTree 里是裸槽位——
	// 实测 `OperandA`/`OperandB` 有名、`OperandResult` 无名，
	// 所以按名查找对它必然失败。因此分两趟：
	//   第一趟按名字精确匹配；
	//   第二趟（仅在按名失败时）取**第 NameIdx 个还没被按名认领的无名项**。
	// `NameIdx` 由调用方按"期望表里的次序"给出，与绑定里参数的插入次序一致
	// （`DbgSeedSandboxTaskVars` 先灌 Domain 叶、再灌 Range 叶，各自保序）。
	bool SvcSandboxReadVarUInt(Element& EnvOrEng, const std::string& Name,
		int NameIdx, unsigned int& Out)
	{
		Out = 0;
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		// 对齐标准 §1：调用方（如 ServiceDaemon.cpp sandbox.dbg.case）传入的是
		// Environment（10 槽，Environment::EES = 0），而步进引擎是 KRSPDZ
		// （6 槽，KRSPDZ_EES = 1）。先做集合谓词校验定位真正的 EES 槽。
		Element* EESP = nullptr;
		if (ElementOrderSetTest(EnvOrEng, ElementOrderSet)) {
			if (GetEleOrderSize(EnvOrEng) > Environment::EES &&
				ElementEnvironmentSearcherTest(
					GetEleOrder(EnvOrEng, Environment::EES),
					ElementEnvironmentSearcher)) {
				EESP = &GetEleOrder(EnvOrEng, Environment::EES);
			}
			else if (GetEleOrderSize(EnvOrEng) >
				KRSPollingDrivenZero_Struct::KRSPDZ_EES &&
				ElementEnvironmentSearcherTest(
					GetEleOrder(EnvOrEng, KRSPollingDrivenZero_Struct::KRSPDZ_EES),
					ElementEnvironmentSearcher)) {
				EESP = &GetEleOrder(EnvOrEng,
					KRSPollingDrivenZero_Struct::KRSPDZ_EES);
			}
		}
		if (EESP == nullptr) return false;

		auto ReadAt = [&](Element& Rec) -> bool {
			Element& Ctx = GetEleOrder(Rec, 1);
			Element& Key = GetEleOrder(Rec, 2);
			if (!SuperIndexSetTest(Ctx, SuperIndexSet) ||
				Key.KeySpace == nullptr || Key.Size == 0) return false;
			// 保护 0xFF00 保留机件项（1=BSDM, 2=Engine, 3=ACM）：防止未命名叶位次回退误读机件本体（如 'BSDM' 魔数）
			if (Key.Size == 1 && (unsigned char)Key.KeySpace[0] >= 1u &&
				(unsigned char)Key.KeySpace[0] <= 3u) return false;
			Element Para, Val;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, Para);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Para, 0) |= Ctx;
			GetEleOrder(Para, 1) |= Key;
			GetEleOrder(Para, 2) |= *EESP;
			bool Ok = false;
			try {
				if (ReadElementEnvironmentSearcherFunction(Para, Val) &&
					Val.KeySpace != nullptr && Val.Size > 0) {
					// 空序对占位（Login 槽尚未由算子写出结果）不算已就绪值
					bool IsEmptyPair = ElementOrderSetTest(Val, ElementOrderSet) &&
						GetEleOrderSize(Val) == 2 &&
						NullElementSetTest(GetEleOrder(Val, 0), NullElementSet) &&
						NullElementSetTest(GetEleOrder(Val, 1), NullElementSet);
					if (!IsEmptyPair) {
						if (Val.Size == sizeof(unsigned int)) {
							memcpy(&Out, Val.KeySpace, sizeof(unsigned int));
							if (Out == 0xDEADBEEFu) {
								Ok = false;
							}
							else if ((Out & 0xFFFFFF00u) == 0xDEADBE00u && (Out & 0xFFu) <= 1u) {
								Out = (Out & 0xFFu);
								Ok = true;
							}
							else {
								Ok = true;
							}
						}
						else if (Val.Size == sizeof(bool)) {
							unsigned char B = *(const unsigned char*)Val.KeySpace;
							if (B != 0x7Fu) {
								Out = B != 0 ? 1u : 0u;
								Ok = true;
							}
						}
					}
				}
			}
			catch (...) { Ok = false; }
			if (SvcDiagOn()) {
				unsigned int CU = 0;
				Element T;
				NewUIntElementFunction(EmptyElement, T);
				if (SuperIndexToUIntFunction(Ctx, T)) CU = GetUIntElement(T);
				fprintf(stderr, "[READAT] ctx=%u domsz=%u rawok=%d vsz=%u%c",
					CU, (unsigned)GetEleOrderSize(EnvOrEng), Ok ? 1 : 0,
					(unsigned)Val.Size, 10);
				fflush(stderr);
				ReleaseElementFunction(EmptyElement, T);
			}
			ZeroElementFunction(EmptyElement, Val);
			ZeroElementFunction(EmptyElement, GetEleOrder(Para, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Para, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Para, 2));
			ReleaseElementFunction(EmptyElement, Para);
			return Ok;
		};

		auto FindByName = [&](Element* B) -> bool {
			if (B == nullptr || !ElementOrderSetTest(*B, ElementOrderSet))
				return false;
			unsigned int BN = GetEleOrderSize(*B);
			for (unsigned int I = 0; I < BN; I++) {
				Element& Rec = GetEleOrder(*B, I);
				if (!ElementOrderSetTest(Rec, ElementOrderSet) ||
					GetEleOrderSize(Rec) < 3) continue;
				Element& NE = GetEleOrder(Rec, 0);
				if (NE.KeySpace == nullptr || NE.Size == 0) continue;
				std::string Rn((const char*)NE.KeySpace, NE.Size);
				while (!Rn.empty() && Rn.back() == '\0') Rn.pop_back();
				if (Rn != Name) continue;
				bool Ok = ReadAt(Rec);
				if (SvcDiagOn()) {
					fprintf(stderr, "[READVAR] byname %s ok=%d v=%u%c",
						Name.c_str(), Ok ? 1 : 0, Out, 10);
					fflush(stderr);
				}
				if (Ok) return true;
			}
			return false;
		};

		// 第一趟：优先按名精确匹配（先查投递期 gSandboxVarBind，再查全参数字典 gDbgScopeVarBind），
		// 仅当两处按名均未命中时（如无名 Range 叶）才走按无名项位次兜底。
		if (FindByName(gSandboxVarBind)) return true;
		if (FindByName(gDbgScopeVarBind)) return true;

		Element* Bind = gSandboxVarBind;
		if (Bind != nullptr && ElementOrderSetTest(*Bind, ElementOrderSet) && NameIdx >= 0) {
			unsigned int N = GetEleOrderSize(*Bind);
			int Seen = 0;
			for (unsigned int I = 0; I < N; I++) {
				Element& Rec = GetEleOrder(*Bind, I);
				if (!ElementOrderSetTest(Rec, ElementOrderSet) ||
					GetEleOrderSize(Rec) < 3) continue;
				Element& NE = GetEleOrder(Rec, 0);
				bool Named = NE.KeySpace != nullptr && NE.Size > 0;
				if (Named) continue;
				if (Seen == NameIdx) {
					bool Ok = ReadAt(Rec);
					if (SvcDiagOn()) {
						fprintf(stderr, "[READVAR] bypos %s idx=%d ok=%d v=%u%c",
							Name.c_str(), NameIdx, Ok ? 1 : 0, Out, 10);
						fflush(stderr);
					}
					if (Ok) return true;
					break;
				}
				Seen++;
			}
		}
		// 字符串键直读兜底：图2 内部/子图替换槽（如 RealCalcToInt* 的 OperandResult）
		// 不在图1 签名中，按 {0xFF00, Name+'\0'} 与 {0xFF00, Name} 直接探查 EES。
		if (!Name.empty()) {
			auto TryDirectStrKey = [&](unsigned int KLen) -> bool {
				Element Rec3, U3, CtxE, CU, KeyB;
				NewUIntElementFunction(EmptyElement, U3);
				GetUIntElement(U3) = 3;
				UIntNewElementOrderFunction(U3, Rec3);
				NewUIntElementFunction(EmptyElement, CU);
				GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
				UIntToSuperIndexFunction(CU, CtxE);
				ReleaseElementFunction(EmptyElement, CU);
				GetUIntElement(U3) = KLen;
				ResizeElementFunction(U3, KeyB);
				ReleaseElementFunction(EmptyElement, U3);
				memset(KeyB.KeySpace, 0, KLen);
				memcpy(KeyB.KeySpace, Name.c_str(), Name.size());
				GetEleOrder(Rec3, 1) &= CtxE;
				GetEleOrder(Rec3, 2) &= KeyB;
				bool Hit = ReadAt(Rec3);
				ReleaseElementFunction(EmptyElement, Rec3);
				return Hit;
			};
			if (TryDirectStrKey((unsigned int)Name.size() + 1)) return true;
			if (TryDirectStrKey((unsigned int)Name.size())) return true;
		}
		if (SvcDiagOn()) {
			fprintf(stderr, "[READVAR] miss %s idx=%d%c", Name.c_str(), NameIdx, 10);
			fflush(stderr);
		}
		return false;
	}

	bool SvcSandboxWriteVarUInt(Element& EnvOrEng, const std::string& Name, unsigned int Val)
	{
		if (Name.empty()) return false;
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		Element* EESP = nullptr;
		if (ElementOrderSetTest(EnvOrEng, ElementOrderSet)) {
			if (GetEleOrderSize(EnvOrEng) > Environment::EES &&
				ElementEnvironmentSearcherTest(
					GetEleOrder(EnvOrEng, Environment::EES),
					ElementEnvironmentSearcher)) {
				EESP = &GetEleOrder(EnvOrEng, Environment::EES);
			}
			else if (GetEleOrderSize(EnvOrEng) >
				KRSPollingDrivenZero_Struct::KRSPDZ_EES &&
				ElementEnvironmentSearcherTest(
					GetEleOrder(EnvOrEng, KRSPollingDrivenZero_Struct::KRSPDZ_EES),
					ElementEnvironmentSearcher)) {
				EESP = &GetEleOrder(EnvOrEng,
					KRSPollingDrivenZero_Struct::KRSPDZ_EES);
			}
		}
		if (EESP == nullptr) return false;

		auto WriteInBind = [&](Element* B) -> bool {
			if (B == nullptr || !ElementOrderSetTest(*B, ElementOrderSet)) return false;
			unsigned int BN = GetEleOrderSize(*B);
			for (unsigned int I = 0; I < BN; I++) {
				Element& Rec = GetEleOrder(*B, I);
				if (!ElementOrderSetTest(Rec, ElementOrderSet) ||
					GetEleOrderSize(Rec) < 3) continue;
				Element& NE = GetEleOrder(Rec, 0);
				if (NE.KeySpace == nullptr || NE.Size == 0) continue;
				std::string Rn((const char*)NE.KeySpace, NE.Size);
				while (!Rn.empty() && Rn.back() == '\0') Rn.pop_back();
				if (Rn != Name) continue;
				Element& Ctx = GetEleOrder(Rec, 1);
				Element& Key = GetEleOrder(Rec, 2);
				if (!SuperIndexSetTest(Ctx, SuperIndexSet) ||
					Key.KeySpace == nullptr || Key.Size == 0) continue;
				Element RelP;
				NewOrderedPairFunction(EmptyElement, RelP);
				GetEleOrder(RelP, 0) |= Ctx;
				GetEleOrder(RelP, 1) |= Key;
				try { RelieveOccupyElementEnvironmentSearcherFunction(RelP, *EESP); } catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(RelP, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(RelP, 1));
				ReleaseElementFunction(EmptyElement, RelP);
				Element U, Put3, VU;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, Put3);
				ReleaseElementFunction(EmptyElement, U);
				NewUIntElementFunction(EmptyElement, VU);
				GetUIntElement(VU) = Val;
				GetEleOrder(Put3, 0) |= Ctx;
				GetEleOrder(Put3, 1) |= Key;
				GetEleOrder(Put3, 2) &= VU;
				bool PutOk = false;
				try {
					PutElementEnvironmentSearcherFunction(Put3, *EESP);
					PutOk = true;
				}
				catch (...) { PutOk = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 2));
				ReleaseElementFunction(EmptyElement, Put3);
				if (PutOk) return true;
			}
			return false;
		};
		bool Hit1 = WriteInBind(gSandboxVarBind);
		bool Hit2 = WriteInBind(gDbgScopeVarBind);
		if (Hit1 || Hit2) return true;
		// Direct 0xFF00 fallback so DemoThrowPrepare can pre-seed shared slots before child deployment
		{
			Element CU, CtxE, KeyB, Put3, Pair2, VU;
			NewUIntElementFunction(EmptyElement, CU);
			GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(CU, CtxE);
			GetUIntElement(CU) = (unsigned int)Name.size() + 1u;
			ResizeElementFunction(CU, KeyB);
			memset(KeyB.KeySpace, 0, KeyB.Size);
			memcpy(KeyB.KeySpace, Name.c_str(), Name.size());
			NewOrderedPairFunction(EmptyElement, Pair2);
			GetEleOrder(Pair2, 0) |= CtxE;
			GetEleOrder(Pair2, 1) |= KeyB;
			try {
				if (LoginElementEnvironmentSearcherFunction(Pair2, *EESP)) {
					SortElementEnvironmentSearcherFunction(EmptyElement, *EESP);
				}
			} catch (...) {}
			try { RelieveOccupyElementEnvironmentSearcherFunction(Pair2, *EESP); } catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 1));
			ReleaseElementFunction(EmptyElement, Pair2);

			GetUIntElement(CU) = 3;
			UIntNewElementOrderFunction(CU, Put3);
			ReleaseElementFunction(EmptyElement, CU);
			NewUIntElementFunction(EmptyElement, VU);
			GetUIntElement(VU) = Val;
			GetEleOrder(Put3, 0) |= CtxE;
			GetEleOrder(Put3, 1) |= KeyB;
			GetEleOrder(Put3, 2) &= VU;
			bool PutOk = false;
			try {
				PutElementEnvironmentSearcherFunction(Put3, *EESP);
				PutOk = true;
			}
			catch (...) { PutOk = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 2));
			ReleaseElementFunction(EmptyElement, Put3);
			ReleaseElementFunction(EmptyElement, KeyB);
			ReleaseElementFunction(EmptyElement, CtxE);
			return PutOk;
		}
	}

	bool SvcSandboxWriteVarSISlot(Element& EnvOrEng, unsigned int ItemUInt, bool IsStr,
		unsigned int ValU, const std::string& ValS)
	{
		if (ItemUInt == 0) return false;
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		Element* EESP = nullptr;
		if (ElementOrderSetTest(EnvOrEng, ElementOrderSet)) {
			if (GetEleOrderSize(EnvOrEng) > Environment::EES &&
				ElementEnvironmentSearcherTest(
					GetEleOrder(EnvOrEng, Environment::EES),
					ElementEnvironmentSearcher)) {
				EESP = &GetEleOrder(EnvOrEng, Environment::EES);
			}
			else if (GetEleOrderSize(EnvOrEng) >
				KRSPollingDrivenZero_Struct::KRSPDZ_EES &&
				ElementEnvironmentSearcherTest(
					GetEleOrder(EnvOrEng, KRSPollingDrivenZero_Struct::KRSPDZ_EES),
					ElementEnvironmentSearcher)) {
				EESP = &GetEleOrder(EnvOrEng,
					KRSPollingDrivenZero_Struct::KRSPDZ_EES);
			}
		}
		if (EESP == nullptr || NullElementSetTest(*EESP, NullElementSet)) return false;

		Element CU, CtxE, SlotSI, Pair2, Put3, ValE;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxE);
		GetUIntElement(CU) = ItemUInt;
		UIntToSuperIndexFunction(CU, SlotSI);
		NewOrderedPairFunction(EmptyElement, Pair2);
		GetEleOrder(Pair2, 0) |= CtxE;
		GetEleOrder(Pair2, 1) |= SlotSI;
		bool Exists = false;
		{
			Element ProbeDom, ProbeOut;
			GetUIntElement(CU) = 3;
			UIntNewElementOrderFunction(CU, ProbeDom);
			GetEleOrder(ProbeDom, 0) |= CtxE;
			GetEleOrder(ProbeDom, 1) |= SlotSI;
			GetEleOrder(ProbeDom, 2) |= *EESP;
			try {
				Exists = ReadElementEnvironmentSearcherFunction(ProbeDom, ProbeOut) &&
					!NullElementSetTest(ProbeOut, NullElementSet);
				ZeroElementFunction(EmptyElement, ProbeOut);
			} catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(ProbeDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ProbeDom, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ProbeDom, 2));
			ReleaseElementFunction(EmptyElement, ProbeDom);
		}
		if (!Exists) {
			try {
				LoginElementEnvironmentSearcherFunction(Pair2, *EESP);
				SortElementEnvironmentSearcherFunction(EmptyElement, *EESP);
			} catch (...) {}
		}
		try { RelieveOccupyElementEnvironmentSearcherFunction(Pair2, *EESP); } catch (...) {}
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 1));
		ReleaseElementFunction(EmptyElement, Pair2);

		if (IsStr) {
			DbgMakeBytesE(ValS.c_str(), (unsigned int)ValS.size() + 1u, ValE);
		}
		else {
			NewUIntElementFunction(EmptyElement, ValE);
			GetUIntElement(ValE) = ValU;
		}
		GetUIntElement(CU) = 3;
		UIntNewElementOrderFunction(CU, Put3);
		ReleaseElementFunction(EmptyElement, CU);
		GetEleOrder(Put3, 0) |= CtxE;
		GetEleOrder(Put3, 1) |= SlotSI;
		GetEleOrder(Put3, 2) &= ValE;
		bool PutOk = false;
		try {
			PutElementEnvironmentSearcherFunction(Put3, *EESP);
			PutOk = true;
		} catch (...) { PutOk = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 2));
		ReleaseElementFunction(EmptyElement, Put3);
		ReleaseElementFunction(EmptyElement, SlotSI);
		ReleaseElementFunction(EmptyElement, CtxE);
		return PutOk;
	}

	// 关掉"只显示本任务链参数"的作用域过滤。
	// 为什么要有这个入口：`DumpSandboxVars` 在 `gDbgScopeVarNames` 非空时
	// 只输出**名字在集合里**的项。系统调试的语义是"只看我抛的这条链"，
	// 集合里只有任务键，于是 `OperandA`/`OperandResult` 这些真正的槽
	// 全被过滤掉——`sandbox.vars` 返回空数组，而绑定本身是好的
	// （实测 `solution` 标识已经变成被测方案名，说明 VarBind 已建立）。
	//
	// 案例调试要的恰恰相反：它按名字断言槽值，必须能看到全部槽。
	void SvcSandboxScopeVarFilterOff()
	{
		gDbgScopeVarNames.clear();
	}

	// ==== 步进沙盒（sandbox.load / sandbox.step�?====
	// load：物�?+装配+部署�?**不驱�?**—�?�引擎移�? gSandboxStep* 驻留�?
	//       变量绑定捕获�?"变量注册"；step 每调�?次泵�?�?四相位并重转活�?��??
	extern volatile unsigned long long PDZAllotSeq;	// KRS_PollingDrivenZero：问答流图派单序�?
	extern thread_local bool PDZInSandboxStepPump;
	extern unsigned int PDZAllotLogRead(unsigned long long AfterSeq,
		unsigned int* Addrs, unsigned long long* Seqs, char* Labels,
		unsigned int Max, unsigned int LabelCap);
	static Element* gSandboxStepEngine = nullptr;

	// 维护原语定义在引擎指针之前，给它一个稳定的访问入口。
	Element* SvcMaintainEngineRef() { return gSandboxStepEngine; }
	static Element* gSandboxStepACM = nullptr;
	static bool gSandboxStepEngineOwned = false;
	static std::mutex gSandboxStepMtx;
	static unsigned int gSandboxStepCount = 0;
	unsigned int SvcGetCurrentSandboxStepCount() { return gSandboxStepCount; }
	static bool gSandboxStepFinished = false;
	static unsigned int gSandboxStepIdle = 0;
	// 懒挂接状态：inspire.start attach=0 时 skipped=1；补挂接成功后 done=1。
	// stall：连续两次 step 有挂起却无派单，才判定「可能缺档案解法」。
	static bool gSandboxAttachSkipped = false;
	static bool gSandboxAttachDone = false;
	static unsigned int gSandboxAttachStall = 0;
	bool gSandboxLazyAttachPending = false;
	// inspire.start 幂等短路用：本次部署是否已完成、以及当时用的 attach 值。
	// 引擎被 Teardown（exit/load/下一次真正重臂）时置 false。
	static bool gSandboxInspireReady = false;
	static bool gSandboxInviteAttachDone = true;

	// å¼æ­¥æ´¾åï¼AllotPD æ¾å·¥ä½çº¿ç¨ï¼è¡¨å/ç­å¾èç¹ï¼å¯è¾¾ 60sï¼
	// ä¸åå µ sandbox.step è¯·æ±çº¿ç¨ãbusy é²å¤å®ä¾å¹¶åæ´¾åã
	static std::atomic<bool> gSandboxAllotBusy{ false };
	// 派单工作线程 tid（看护点用）：工作线程首行写入；
	// 若其死于 busy=1 期间，看护线程按死线程判定复位
	// busy，避免永久停派（实证：busy 卡 1 → AllotPD 永不再跑
	// → 建好的链不执行、RMV 空转锁死）。
	static std::atomic<unsigned long> gSandboxAllotTid{ 0 };
	// å¼ææè§£/éåºè¯·æ±ï¼ç­å¾åèç¹è½®è¯¢é´éæ£æ¥ï¼ç½®ä½å³æåè¿åã
	static volatile bool gSandboxWaitAbort = false;
	// æ è®°å½åçº¿ç¨æ¯å¦ä¸ºæ²çæ´¾åå·¥ä½çº¿ç¨ï¼æ­¤æ¶ææ QFM éï¼ã
	static thread_local bool gInSandboxAllot = false;


	// ç­å¾è®©ä½ï¼ç­å¾åèç¹ï¼ServiceFormReceipt/CalcWaitItemï¼è½®è¯¢é´é
	// éæ¾ QFM æåå±éï¼è®©æé/éåº/å¶å®æ­¥è¿çç¸ä½ä¸æ«æå¾ä»¥è¿å¥ï¼
	// è¿åå¼æéåºè¯·æ±æ å¿ãéæ²çæ´¾åçº¿ç¨éåä¸ºçº¯ Sleepï¼ä¸»æµæ°´çº¿ä¸åã
	bool SvcSandboxWaitYield()
	{
		unsigned int YieldDepth = QuestionFlowMapHoldDepth();
		// �=B7=B1=E5=BA=A6=E5=BC=82=E5=B8=B8=EF=BC=88=E8=B4=9F=E8=AE=A1=E6=95=B0=E8=BD=AC=E6=97=A0=E7=AC=A6=E5=8F=B7=E5=B7=A8=E5=80=BC=EF=BC=89=E6=97=B6=E4=B8=8D=E5=81=9A=E9=87=8A=E6=94=BE=EF=BC=9A
		// �=B8��=BA=BF=E6=AC=A1=E8=A7=A3=E9=94��=AE=A9 SRW �=B0��=BF=9C�=87=8f�=B8=8d�=88=B0 0�=BC=8c�=8F��=80=8c�=99=B7�=85=A5�=95=B0�=8D��=BA=BF�=AC=A1
		// unlock/lock �=87=AA=E6=97=8B�=80=82=E9=99=8d�=BA=A7=E4=B8=BA=E7=BA=AF Sleep�=BC=8c�=BE=85=E7=9C=8B=E6=8A=A4/E6=8E=92=E6=B0=B4=E4=BF=AE=E5=A4=8D=E8=AE=A1=E6=95=B0=E3=80=82
		if (YieldDepth == 0 || YieldDepth > 256) { Sleep(10); return gSandboxWaitAbort; }
		// 任何线程实际持 QFM 即全层让位：非派单线程持锁
		// 内联执行等待型节点时纯 Sleep 不放锁，
		// 会饿死派单工作线程（泵持锁睡眠实证）。
		// éå½éä»éæåå±ï¼æ´¾åçº¿ç¨æ°ä¸º 1 å±ï¼
		// æ´æ·±ä¸ä¸æï¼åµå¥æ³µï¼èªç¶éåä¸ºä¸è®©ä½ã
		// 嵌套派单（CalcWaitItem 内联泵）下递归深度可 >1——单层 unlock 等于没放，
		// 等待窗内 QFM 仍被占，外部相位/请求饿死（零 CPU 冻结实证）。
		// 读本线程深度→全层释放→睡眠→原数重锁，让位真正生效。
		for (unsigned int W = 0; W < YieldDepth; W++) QuestionFlowMapMutex.unlock();
		Sleep(10);
		bool Abort = gSandboxWaitAbort;
		for (unsigned int W = 0; W < YieldDepth; W++) QuestionFlowMapMutex.lock();
		return Abort;
	}

	// 拆解驻留步进引擎：置 Exit 收束在�?�描述�?�；在�?�未�?则�?�出�?
	// （同 run 超时堆移交�??义）�? use-after-free�?
	static void SandboxResetStepRoundState();

	static void TeardownSandboxStepEngine()
	{
		// 拆解入口必须**有界**：gSandboxStepMtx 被某个卡住的 step 持有时，
		// 无界 lock_guard 会让 sandbox.inspire.start 直接挂到前端超时
		//（实测第二次重臂 90s 无回包，随后引擎为空、投递全失败）。
		// 拿不到锁就放弃本次清理并如实留痕——引擎会泄漏一次，
		// 但比"整条调试链不可用"代价小得多。
		fprintf(stderr, "[TDN] stage=0 pre-mtx%c", 10); fflush(stderr);
		std::unique_lock<std::mutex> GL(gSandboxStepMtx, std::defer_lock);
		bool GotMtx = false;
		for (int I = 0; I < 60 && !GotMtx; I++) {
			GotMtx = GL.try_lock();
			if (!GotMtx) Sleep(50);
		}
		if (!GotMtx) {
			fprintf(stderr, "[TDN] mtx-timeout(3000ms) abandon-teardown%c", 10);
			fflush(stderr);
			return;
		}
		// 引擎拆除即在飞链终结——信号量表清空防陈旧锁死。
		fprintf(stderr, "[TDN] stage=1 sem-reset\n"); fflush(stderr);
		BootstrapInspireSemResetAll();
		// 调试作用域随引擎生命周期终结（load/inspire.start/exit 统一走此）。
		fprintf(stderr, "[TDN] stage=2 scope-reset\n"); fflush(stderr);
		try { BootstrapDbgScopeReset(); } catch (...) {}
		gDbgScopeVarNames.clear();
		fprintf(stderr, "[TDN] stage=3 varbind\n"); fflush(stderr);
		{
			std::lock_guard<std::recursive_mutex> GL2(gSandboxVarBindMtx);
			if (gDbgScopeVarBind != nullptr) {
				ReleaseElementFunction(EmptyElement, *gDbgScopeVarBind);
				delete gDbgScopeVarBind;
				gDbgScopeVarBind = nullptr;
			}
		}
		gSandboxWaitAbort = true;
		// 派单工作线程排空：AllotPD 在飞期间释放引擎会让工作线程
		// 悬空解引用引擎派生视图（FATAL 实证）。有界等待 busy 落零；
		// 仍不落零时**不释放**（宁可泄漏也不制造 use-after-free）。
		for (int W = 0; W < 600 && gSandboxAllotBusy.load(); W++) Sleep(5);
		if (gSandboxAllotBusy.load()) {
			fprintf(stderr, "[TDN] allot-busy-timeout -> leak engine (no free)%c", 10);
			fflush(stderr);
			gSandboxStepEngine = nullptr;
			gSandboxStepACM = nullptr;
			gSandboxStepEngineOwned = false;
			gSandboxStepCount = 0;
			SandboxResetStepRoundState();
			gSandboxStepFinished = false;
			gSandboxStepIdle = 0;
			return;
		}
		Element* Eng = gSandboxStepEngine;
		Element* Acm = gSandboxStepACM;
		bool Owned = gSandboxStepEngineOwned;
		gSandboxStepEngine = nullptr;
		gSandboxStepACM = nullptr;
		gSandboxStepEngineOwned = false;
		gSandboxStepCount = 0;
		SandboxResetStepRoundState();
		gSandboxStepFinished = false;
		gSandboxStepIdle = 0;
		gSandboxInspireReady = false;
		if (Eng != nullptr) {
			if (!Owned) {
				try {
					using namespace KRSPollingDrivenZero_Struct;
					if (GetEleOrderSize(*Eng) > KRSPDZ_Exit &&
						GetEleOrder(*Eng, KRSPDZ_Exit).KeySpace != nullptr &&
						GetEleOrder(*Eng, KRSPDZ_Exit).Size > 0) {
						GetEleOrder(*Eng, KRSPDZ_Exit).KeySpace[0] = 1;
					}
					unsigned int InF = 1;
					for (int W = 0; W < 100 && InF != 0; W++) {
						try { InF = QuestionFlowExecInFlight(*Eng); }
						catch (...) { InF = 0; }
						if (InF != 0) Sleep(2);
					}
				}
				catch (...) {}
				ZeroElementFunction(EmptyElement, *Eng);
				delete Eng;
				if (Acm != nullptr) {
					ZeroElementFunction(EmptyElement, *Acm);
					delete Acm;
				}
				return;
			}
			bool Released = false;
			try {
				using namespace KRSPollingDrivenZero_Struct;
				if (GetEleOrderSize(*Eng) > KRSPDZ_Exit &&
					GetEleOrder(*Eng, KRSPDZ_Exit).KeySpace != nullptr &&
					GetEleOrder(*Eng, KRSPDZ_Exit).Size > 0) {
					GetEleOrder(*Eng, KRSPDZ_Exit).KeySpace[0] = 1;
				}
				// 无驱动线程�?��?�置 Exit 后等在�?�描述�?�排空（有界 1s）�??
				unsigned int InF = 1;
				for (int W = 0; W < 100 && InF != 0; W++) {
					try { InF = QuestionFlowExecInFlight(*Eng); }
					catch (...) { InF = 0; }
					if (InF != 0) Sleep(10);
				}
				if (InF != 0) {
					fprintf(stderr, "[TDN] inflight-timeout inF=%u\n", InF);
					fflush(stderr);
				}
				if (InF == 0) {
					try { ReleaseKRSPollingDrivenZeroFunction(EmptyElement, *Eng); }
					catch (...) {}
					Released = true;
				}
			}
			catch (...) {}
			if (Released) { delete Eng; }
			// �?�?：引擎�?�出堆，进程�?出时回收�?
			delete Acm;
		}
	}

	// 物化 SLM（档�? SI �? KRS_Solution 相�?�名）�?��?�load �? run 共用�?径�??
	// SEH 包装：CompileSolutionSLM 的部分步骤（HASH 表登录等）没有异常出口，
	// 坏输入直接 AV。AV 是 SEH 而非 C++ 异常，外层 catch 接不住，进程直接
	// FATAL —— 实测 [GV] av=addr=0 + [FATAL] 0xC0000005：进程之后照常存活，
	// 但该键的 SLM 永久缺失，表现为"路由表里有键、永不构建"。
	// 编译只读 lan/pi 并在本地建 SLM，包一层 SEH 把它降级成"未加载"。
	// 必须独立成 noinline 函数：带对象展开的函数体内不允许混用 __try。
	// 注意：C++ 异常（MSVC 0xE06D7363）也会进 __except，必须原样续搜交给
	// C++ 层处理——这里只拦真 AV。用 Catch 异常器而不是 EXECUTE_HANDLER，
	// 否则 .lan/.pi 的语法错误会被当成"编译 AV"，误导定位。
	__declspec(noinline) static int CompileSolutionSLMPassthrough(
		EXCEPTION_POINTERS* EP)
	{
		return EP->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION
			? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
	}

	__declspec(noinline) static bool CompileSolutionSLMGuarded(
		const char* LanPath, const char* PiPath, Element& SLM, unsigned int& AvCode)
	{
		AvCode = 0;
		__try {
			return ServiceEngine::CompileSolutionSLM(LanPath, PiPath, SLM);
		}
		__except (CompileSolutionSLMPassthrough(GetExceptionInformation())) {
			AvCode = (unsigned int)GetExceptionCode();
			return false;
		}
	}

	// 同一护装的对外入口，供 `--slmprobe` 直接复用：探针必须走与 register
	// 完全相同的编译序列，否则测出来的结论不能代表真实路径。
	bool CompileSolutionSLMGuardedForProbe(const char* LanPath, const char* PiPath,
		Element& SLM, unsigned int& AvCode)
	{
		return CompileSolutionSLMGuarded(LanPath, PiPath, SLM, AvCode);
	}


	static bool MaterializeSandboxSLM(unsigned int ArchiveSI,
		const std::string& Name, Element& SLM)
	{
		bool Loaded = false;
		if (ArchiveSI != 0) {
			unsigned int AOff = (ArchiveSI >= 0x10000u) ? (ArchiveSI & 0xFFFF0000u) : 0u;
			std::string HintFolder;
			if (AOff == 0 && !Name.empty()) {
				size_t Sl = Name.find_first_of("\\/");
				std::string Cand = (Sl != std::string::npos) ? Name.substr(0, Sl) : Name;
				if (Cand.size() > 4 && Cand.substr(Cand.size() - 4) == "_KRS") {
					HintFolder = Cand;
				}
			}
			const char* Folder = !HintFolder.empty() ? HintFolder.c_str() :
				(AOff != 0 ? SandboxSegFolder(AOff) : nullptr);
			if (Folder == nullptr && AOff != 0) Folder = SandboxSegFolderByFile(ArchiveSI);
			if (Folder != nullptr) {
				try {
					NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
					Loaded = SolutionArchiveReadFromFolder(
						std::string("..\\..\\KRS\\") + Folder + "\\",
						AOff, ArchiveSI, SLM);
				}
				catch (...) { Loaded = false; }
				if (!Loaded) {
					try { ReleaseSolutionLanguageExplainManagerFunction(
						EmptyElement, SLM); }
					catch (...) {}
				}
			}
			else if (AOff == 0) {
				WIN32_FIND_DATAA FD;
				HANDLE H = FindFirstFileA("..\\..\\KRS\\*_KRS", &FD);
				if (H != INVALID_HANDLE_VALUE) {
					do {
						if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
						std::string N2(FD.cFileName);
						try {
							NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
							Loaded = SolutionArchiveReadFromFolder(
								"..\\..\\KRS\\" + N2 + "\\", 0u, ArchiveSI, SLM);
						}
						catch (...) { Loaded = false; }
						if (Loaded) break;
						try { ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM); }
						catch (...) {}
					} while (FindNextFileA(H, &FD));
					FindClose(H);
				}
			}
		}
		else if (!Name.empty() && Name.find("..") == std::string::npos) {
			std::string CleanName = Name;
			for (size_t ci = 0; ci < CleanName.size(); ci++) {
				if (CleanName[ci] == '/') CleanName[ci] = '\\';
			}
			auto ProbePair = [](const std::string& Base, std::string& OutLan, std::string& OutPi) -> bool {
				std::string L = Base + ".lan";
				std::string P = Base + ".pi";
				FILE* LF = nullptr; fopen_s(&LF, L.c_str(), "rb");
				FILE* PF = nullptr; fopen_s(&PF, P.c_str(), "rb");
				bool Ok = (LF != nullptr && PF != nullptr);
				if (LF) fclose(LF);
				if (PF) fclose(PF);
				if (Ok) { OutLan = L; OutPi = P; }
				return Ok;
			};
			std::string Lan = "..\\..\\KRS\\Data\\KRS_Solution\\" + CleanName + ".lan";
			std::string Pi = "..\\..\\KRS\\Data\\KRS_Solution\\" + CleanName + ".pi";
			bool BothOk = ProbePair("..\\..\\KRS\\Data\\KRS_Solution\\" + CleanName, Lan, Pi);
			if (!BothOk && CleanName.find('\\') != std::string::npos) {
				BothOk = ProbePair("..\\..\\KRS\\" + CleanName, Lan, Pi);
			}
			if (!BothOk && CleanName.find('\\') == std::string::npos) {
				BothOk = ProbePair("..\\..\\KRS\\Data\\KRS_Solution\\cases\\" + CleanName, Lan, Pi);
			}
			if (!BothOk && CleanName.find('\\') == std::string::npos) {
				BothOk = ProbePair("..\\..\\KRS\\ImGui_KRS\\examples\\" + CleanName, Lan, Pi);
			}
			if (!BothOk && CleanName.find('\\') == std::string::npos) {
				WIN32_FIND_DATAA FD;
				HANDLE H = FindFirstFileA("..\\..\\KRS\\*", &FD);
				if (H != INVALID_HANDLE_VALUE) {
					do {
						if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
							std::string D(FD.cFileName);
							if (D == "." || D == "..") continue;
							std::string Cand1 = std::string("..\\..\\KRS\\") + D + "\\solutions\\" + CleanName;
							std::string Cand2 = std::string("..\\..\\KRS\\") + D + "\\examples\\" + CleanName;
							if (ProbePair(Cand1, Lan, Pi) || ProbePair(Cand2, Lan, Pi)) {
								BothOk = true;
								break;
							}
						}
					} while (FindNextFileA(H, &FD));
					FindClose(H);
				}
			}
			// probe both files first: the compile path AVs on a missing
			// file; a bad stem must fail materialization, not kill the host.
			if (SvcDiagOn()) {
				fprintf(stderr, "[MAT] name=%.64s probe lan=%s%c", Name.c_str(), Lan.c_str(), 10);
				fflush(stderr);
			}
			if (BothOk) {
				unsigned int AvCode = 0;
				Loaded = CompileSolutionSLMGuarded(Lan.c_str(), Pi.c_str(), SLM, AvCode);
				if (AvCode != 0) {
					fprintf(stderr, "[MAT] name=%.64s compile-av code=0x%X%c",
						Name.c_str(), AvCode, 10);
					fflush(stderr);
				}
			}
			if (SvcDiagOn()) {
				fprintf(stderr, "[MAT] name=%.64s both-ok=%d loaded=%d%c",
					Name.c_str(), BothOk ? 1 : 0, (int)Loaded, 10);
				if (Loaded) {
					using namespace SolutionLanguageExplainManager_Struct;
					using namespace SolutionLanguageNodeOrder_Struct;
					Element& F1 = GetEleOrder(SLM, SL_FirstMap);
					Element& S2 = GetEleOrder(SLM, SL_SecoundMap);
					Element& P1 = GetEleOrder(F1, SLNO_Parameter);
					Element& P2 = GetEleOrder(S2, SLNO_Parameter);
					fprintf(stderr, "[MAT] name=%.64s maps first=%u second=%u%c", Name.c_str(),
						(unsigned int)GetUIntElement(GetEleOrder(P1, SLNO_End)),
						(unsigned int)GetUIntElement(GetEleOrder(P2, SLNO_End)), 10);
				}
				fflush(stderr);
			}
		}
		return Loaded;
	}

	// Range 6 槽公共初始化：{code, step, finished, inflight, vars, snap}
	static void InitSandboxStepRange(Element& Range)
	{
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 8;
		UIntNewElementOrderFunction(UIntE, Range);
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);
		GetBoolElement(BoolE) = false;
		GetEleOrder(Range, 2) &= BoolE;
		ReleaseElementFunction(EmptyElement, BoolE);
		GetUIntElement(UIntE) = 0;
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 1));
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 3));
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 4));
		UIntNewElementOrderFunction(UIntE, GetEleOrder(Range, 5));
		ReleaseElementFunction(EmptyElement, UIntE);
	}

	static void SetSandboxCode(Element& Range, unsigned int Code)
	{
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
		GetUIntElement(GetEleOrder(Range, 0)) = Code;
	}

	// 按捕获绑定转储活值到 Range[4]（同 run/vars �?义）�?
	// ===== 系统调试作用域：只跟踪投递任务链及其启发出的新链 =====
	// 不动点收集：①投递键对应的构建区间；②MI ∈ 键集合的挂起占位；
	// ③前驱全在作用域内的节点。看到新挂起即把其 MI 加入键集合，
	// 从而把"由该任务启发抛出的新链"纳入作用域。

	static void DbgMakeBytesE(const char* Data, unsigned int Size, Element& Out);

	static bool DbgScopeNodeMI(Element& Node, std::string& Out)
	{
		using namespace QuestionNode_Struct;
		try {
			Element& MI = GetEleOrder(Node, MapInformation);
			if (MI.KeySpace == nullptr || MI.Size == 0) return false;
			Out.assign(MI.KeySpace, MI.Size);
			while (!Out.empty() && Out.back() == '\0') Out.pop_back();
			return !Out.empty();
		}
		catch (...) { return false; }
	}

	static void DbgScopeCollect(Element& Eng, std::set<unsigned int>& Addrs,
		std::set<std::string>& Keys, std::set<std::string>& VarNames)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		std::vector<std::string> Ks;
		std::vector<BootstrapDbgScopeBuildRec> Builds;
		std::vector<BootstrapDbgScopePostRec> Ps;
		try { BootstrapDbgScopeSnapshot(Ks, Builds, Ps); } catch (...) { return; }
		Keys.insert(Ks.begin(), Ks.end());
		if (Keys.empty()) return;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		try {
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			Element& Prm = GetEleOrder(QFM, QFM_Parameter);
			unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, QFM_PageSize));
			unsigned int End = GetUIntElement(GetEleOrder(Prm, QFM_End));
			Element& Order = GetEleOrder(QFM, QFM_Order);
			unsigned int PageCount = GetEleOrderSize(Order);
			if (PageSize == 0 || PageCount == 0 || End > 0x100000u) return;
			// 命中判定预构建：原实现每个地址都线性扫一遍所有构建的 Nodes
			// 列表，链一多是 O(End × Builds × Nodes) × 6 遍，实测吃掉
			// 百毫秒级（[STEPT] scope=281）。这里摊平：节点地址进集合、
			// 构建区间进小表（只保留 Keys 命中的构建）。
			std::set<unsigned int> BuildAddrSet;
			std::vector<std::pair<unsigned int, unsigned int>> BuildSpans;
			for (auto& B : Builds) {
				if (!Keys.count(B.Key)) continue;
				BuildSpans.push_back({ B.Start, B.End });
				for (auto& S : B.Nodes) BuildAddrSet.insert(S.Addr);
			}
			// ===== 候选地址集合（只访问可能有疑点的槽位）=====
			// 原来六遍闭包每遍都扫 [0,End) 全部槽位，每槽还要 ReadQuestionFlowMap
			// 级别的字段访问——链越长越慢，而绝大多数槽位既不命中任何构建、
			// 也不是挂起占位，扫它们纯属浪费。这里先按"便宜判据"（集合命中 +
			// 页槽非空）挑出候选：构建区间内、已知构建节点、Poster 地址、以及
			// 状态为 Pending 的节点（挂起占位只会是 Pending）。
			// 前驱闭包仍完全保留——后继节点必在某个候选的前驱序里被发现，
			// 所以"只收在飞节点及其前驱/后驱"的语义不变。
			std::set<unsigned int> Cand;
			for (unsigned int A = 0; A < End; A++) {
				if (BuildAddrSet.count(A)) { Cand.insert(A); continue; }
				for (auto& SP : BuildSpans) {
					if (A >= SP.first && A < SP.second) { Cand.insert(A); break; }
				}
			}
			for (auto& P : Ps) {
				if (P.Addr != UINT_MAX && P.Addr < End) Cand.insert(P.Addr);
			}
			// 挂起占位扫描：只认 Pending（0x3）——其它状态的节点不可能成为
			// 新链的入口，把它们带进候选只会重新退化成全图扫描。
			unsigned int CandByState = 0;
			for (unsigned int A = 0; A < End; A++) {
				if (Cand.count(A)) continue;
				unsigned int PI = A / PageSize, Slot = A % PageSize;
				if (PI >= PageCount) break;
				Element& Page = GetEleOrder(Order, PI);
				if (!ElementOrderSetTest(Page, ElementOrderSet) ||
					Slot >= GetEleOrderSize(Page)) break;
				Element& Node = GetEleOrder(Page, Slot);
				if (NullElementSetTest(Node, NullElementSet) ||
					!ElementOrderSetTest(Node, ElementOrderSet) ||
					GetEleOrderSize(Node) <= SuperIndex) continue;
				Element& SE = GetEleOrder(Node, MapActiveState);
				if (SE.KeySpace == nullptr || SE.Size != sizeof(unsigned int)) continue;
				if ((GetUIntElement(SE) & 0x7u) != 3u) continue;
				Cand.insert(A);
				CandByState++;
			}
			std::vector<unsigned int> CandVec(Cand.begin(), Cand.end());
			unsigned int Scanned = 0;
			for (int Pass = 0; Pass < 6; Pass++) {
				bool Changed = false;
				for (unsigned int ci = 0; ci < CandVec.size(); ci++) {
					Scanned++;
					unsigned int A = CandVec[ci];
					unsigned int PI = A / PageSize, Slot = A % PageSize;
					if (PI >= PageCount) continue;
					Element& Page = GetEleOrder(Order, PI);
					if (!ElementOrderSetTest(Page, ElementOrderSet) ||
						Slot >= GetEleOrderSize(Page)) continue;
					Element& Node = GetEleOrder(Page, Slot);
					if (NullElementSetTest(Node, NullElementSet) ||
						!ElementOrderSetTest(Node, ElementOrderSet) ||
						GetEleOrderSize(Node) <= SuperIndex) continue;
					std::string MI;
					bool HasMI = DbgScopeNodeMI(Node, MI);
					// 机件/基础设施节点不进调试视野（任务链及其启发链才是主体）；
					// 否则前驱闭包会把引擎相位、捕获链等一并带入。
					if (HasMI && (MI.compare(0, 19, "KRSPollingDrivenZero") == 0 ||
						MI == "DbgCatchKeyedPending" || MI == "ServiceRouteDomain" ||
						MI == "BootstrapBuildKeyedSolution" || MI == "BootstrapInspireRearm" ||
						MI == "BootstrapPostInspireQuestion" || MI == "BootstrapInspireWindDown" ||
						MI == "BootstrapWaitInspireDrain" || MI == "BootstrapCatchInspire")) continue;
					bool Hit = (BuildAddrSet.count(A) != 0);
					if (!Hit) {
						for (auto& SP : BuildSpans) {
							if (A >= SP.first && A < SP.second) { Hit = true; break; }
						}
					}
					if (!Hit && HasMI && Keys.count(MI)) Hit = true;
					bool NewAnte = false;
					if (!Hit) {
						Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
						if (ElementOrderSetTest(AnteOrd, ElementOrderSet)) {
							unsigned int ASize = GetEleOrderSize(AnteOrd);
							unsigned int Seen = 0, In = 0;
							for (unsigned int k = 0; k + 1 < ASize; k += 2) {
								Element& T = GetEleOrder(AnteOrd, k);
								if (T.KeySpace == nullptr || T.Size != sizeof(unsigned int)) continue;
								Seen++;
								unsigned int AV = GetUIntElement(T);
								if (Addrs.count(AV)) In++;
								// 候选本身可能是"前驱在作用域内"的新节点：
								// 把它带进扫描（闭包扩张），不再扫整图。
								else if (Cand.find(AV) == Cand.end() && AV < End) {
									Cand.insert(AV);
									CandVec.push_back(AV);
									NewAnte = true;
								}
							}
							if (Seen > 0 && In == Seen) Hit = true;
						}
					}
					if (NewAnte) Changed = true;
					if (!Hit) continue;
					if (Addrs.insert(A).second) Changed = true;
					if (HasMI && Keys.insert(MI).second) Changed = true;
				}
				if (!Changed) break;
			}
			if (SvcPerfOn()) {
				// 作用域扫描规模指纹：End=全图槽位数 候选=按便宜判据挑出的槽位数
				//（待定状态贡献 cand）+ 闭包扩张新增的候选（inflight 的前驱）。
				fprintf(stderr, "[SCAN] end=%u cand=%u state=%u inflight=%u scanned=%u%c",
					End, (unsigned int)CandVec.size(), CandByState,
					(unsigned int)Addrs.size(), Scanned, 10);
				fflush(stderr);
			}
			// ������ֻȡ���д��ڵ����������ʽ��Ⱦһ�¡������޳��������ٹ��Σ���
			std::vector<char> BLive(Builds.size(), 0);
			for (auto a : Addrs) {
				for (unsigned int bi2 = 0; bi2 < Builds.size(); bi2++) {
					if (a >= Builds[bi2].Start && a < Builds[bi2].End) { BLive[bi2] = 1; continue; }
					for (auto& S : Builds[bi2].Nodes) {
						if (S.Addr == a) { BLive[bi2] = 1; break; }
					}
				}
			}
			// Finished chains stay rendered - skeleton snapshots keep their
			// params in the vars scope (final values remain inspectable).
			for (unsigned int bi2 = 0; bi2 < Builds.size(); bi2++) {
				if (!Builds[bi2].Nodes.empty()) BLive[bi2] = 1;
			}
			for (unsigned int bi2 = 0; bi2 < Builds.size(); bi2++) {
				if (!BLive[bi2]) continue;
				for (auto& Pn : Builds[bi2].Params) VarNames.insert(Pn);
			}
			for (auto& K : Keys) VarNames.insert(K);

			// 作用域合并变量绑定：存活链 SLM 参数行全量绑定。
			{
				std::set<std::string> Seen;
				unsigned int Cnt = 0;
				for (unsigned int bi3 = 0; bi3 < Builds.size(); bi3++) {
					if (!BLive[bi3]) continue;
					for (auto& Vr : Builds[bi3].Vars) {
						if (!Vr.Name.empty() && Seen.insert(Vr.Name).second) Cnt++;
					}
				}
				Element* NewBind = nullptr;
				if (Cnt != 0) {
					NewBind = new Element();
					Element UB, CtxE, CU;
					NewUIntElementFunction(EmptyElement, UB);
					GetUIntElement(UB) = Cnt;
					UIntNewElementOrderFunction(UB, *NewBind);
					NewUIntElementFunction(EmptyElement, CU);
					GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
					UIntToSuperIndexFunction(CU, CtxE);
					ReleaseElementFunction(EmptyElement, CU);
					Seen.clear();
					unsigned int wi = 0;
					for (unsigned int bi3 = 0; bi3 < Builds.size(); bi3++) {
						if (!BLive[bi3]) continue;
						for (auto& Vr : Builds[bi3].Vars) {
							if (Vr.Name.empty() || !Seen.insert(Vr.Name).second) continue;
							Element Rec3, NameB, ModeE;
							GetUIntElement(UB) = 4;
							UIntNewElementOrderFunction(UB, Rec3);
							DbgMakeBytesE(Vr.Name.c_str(),
								(unsigned int)Vr.Name.size() + 1, NameB);
							GetEleOrder(Rec3, 0) &= NameB;
							CopyElementFunction(CtxE, GetEleOrder(Rec3, 1));
							if (Vr.Key != nullptr) {
								DeepCopyElement(*Vr.Key, GetEleOrder(Rec3, 2));
							}
							NewUIntElementFunction(EmptyElement, ModeE);
							GetUIntElement(ModeE) = Vr.Mode;
							GetEleOrder(Rec3, 3) &= ModeE;
							GetEleOrder(*NewBind, wi++) &= Rec3;
						}
					}
					ReleaseElementFunction(EmptyElement, CtxE);
					ReleaseElementFunction(EmptyElement, UB);
				}
				std::lock_guard<std::recursive_mutex> GL2(gSandboxVarBindMtx);
				if (gDbgScopeVarBind != nullptr) {
					ReleaseElementFunction(EmptyElement, *gDbgScopeVarBind);
					delete gDbgScopeVarBind;
				}
				gDbgScopeVarBind = NewBind;
			}
		}
		catch (...) {}
	}

	static void FillSandboxVars(Element& Env, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		Element* Bind = (gDbgScopeVarBind != nullptr &&
			ElementOrderSetTest(*gDbgScopeVarBind, ElementOrderSet) &&
			GetEleOrderSize(*gDbgScopeVarBind) > 0)
			? gDbgScopeVarBind : gSandboxVarBind;
		if (Bind == nullptr) return;
		Element VarsOut;
		try {
			// ���ԻỰ����������˳������ռ� = �޸��ٲ������������ⲿ���õ��޹��ˣ���
			const std::set<std::string>* NF = &gDbgScopeVarNames;
			DumpSandboxVars(Env, *Bind, VarsOut, NF);
		}
		catch (...) {}
		if (ElementOrderSetTest(VarsOut, ElementOrderSet)) {
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, 4));
			GetEleOrder(Range, 4) &= VarsOut;
		}
		else {
			ReleaseElementFunction(EmptyElement, VarsOut);
		}
	}

	// 当前引擎递归流图节点态快照到 Range[5]：部署节点进
	// RecursionOrder.RecursionMap（非 QuestionMap），�? Order[1]{RecursionMap}
	// �?装引擎槽 0 复用 ServiceInspectQFlowFunction（inspect �?�? QFM 锁）�?
	// ä½ç¨åæ¶éï¼æ¯æ¬¡å¿«ç§ä¸æ¬¡ï¼ï¼ä¸å¨ç¹ç»æåæ¶å qflow è¿æ»¤ä¸ vars åç§°è¿æ»¤ã
	static void DbgScopeCollectForSnap(Element& Eng, std::set<unsigned int>& Addrs)
	{
		std::set<std::string> Keys, VarNames;
		try { DbgScopeCollect(Eng, Addrs, Keys, VarNames); } catch (...) {}
		gDbgScopeVarNames = VarNames;
	}

	// Domain[1] = åè®¸å°ååºï¼IDom å¿é¡» 2 æ§½ï¼ç©ºåº = å¨å¾ï¼
	[[maybe_unused]] static void DbgScopeFillIDom(const std::set<unsigned int>& Addrs, Element& IDom)
	{
		// �ռ�Ҳд����Domain[1] ���ڼ����˿������޸��ٶ���ʱ�����ͼ
		//�������� inspect ȱʡ�ò�ʱ��ȫͼ���壩��
		Element ScopeOrd, SU;
		NewUIntElementFunction(EmptyElement, SU);
		GetUIntElement(SU) = (unsigned int)Addrs.size();
		UIntNewElementOrderFunction(SU, ScopeOrd);
		unsigned int wi = 0;
		for (auto a : Addrs) {
			GetUIntElement(SU) = a;
			CopyElementFunction(SU, GetEleOrder(ScopeOrd, wi++));
		}
		ReleaseElementFunction(EmptyElement, SU);
		GetEleOrder(IDom, 1) &= ScopeOrd;
	}

	// 实时节点状态：scope 快照里记的是"构建当时"的 MapActiveState，链推进后
	// 前端仍显示 pending（实测：占位已被替换、子链已建好，流图却一直挂在
	// pending，看起来就像"链不动"）。这里按地址回读实时值；节点已被移除
	// 或读不到锁时保留快照值。
	__declspec(noinline) static unsigned int DbgLiveNodeState(Element& Eng,
		unsigned int Addr, const std::string& ExpectedMI, unsigned int Fallback)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		std::unique_lock<std::recursive_mutex> LK(QuestionFlowMapMutex, std::try_to_lock);
		if (!LK.owns_lock()) return Fallback;
		unsigned int St = Fallback;
		try {
			Element& QF = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			Element P, N, A;
			NewOrderedPairFunction(EmptyElement, P);
			NewUIntElementFunction(EmptyElement, A);
			GetUIntElement(A) = Addr;
			GetEleOrder(P, 0) |= A;
			GetEleOrder(P, 1) |= QF;
			bool Got = false;
			try { ReadQuestionFlowMapFunction(P, N); Got = true; }
			catch (...) { Got = false; }
			if (Got && !NullElementSetTest(N, NullElementSet)) {
				bool SameMI = true;
				if (!ExpectedMI.empty()) {
					try {
						SameMI = (CalcStreamStr(GetEleOrder(N, MapInformation)) == ExpectedMI);
					}
					catch (...) { SameMI = false; }
				}
				if (SameMI) {
					try { St = GetUIntElement(GetEleOrder(N, MapActiveState)); }
					catch (...) {}
				}
			}
			ZeroElementFunction(EmptyElement, N);
			ZeroElementFunction(EmptyElement, GetEleOrder(P, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(P, 1));
			ReleaseElementFunction(EmptyElement, P);
			ReleaseElementFunction(EmptyElement, A);
		}
		catch (...) {}
		return St;
	}

	static void FillSandboxSnap(Element& Eng, Element& Range)
	{
		Element IDom, IU, Snap, FakeEng;
		try {
			using namespace KRSPollingDrivenZero_Struct;
			NewUIntElementFunction(EmptyElement, IU);
			GetUIntElement(IU) = 1;
			UIntNewElementOrderFunction(IU, FakeEng);
			GetEleOrder(FakeEng, 0) |= GetEleOrder(
				GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);
			GetUIntElement(IU) = 2;
			UIntNewElementOrderFunction(IU, IDom);
			ReleaseElementFunction(EmptyElement, IU);
			GetEleOrder(IDom, 0) |= FakeEng;

			{
				// 调用前的源图形状。ServiceInspectQFlowFunction 要求
				// Engine[KRSPDZ_QuestionMap] 是 QFM：QFM_Parameter(=2) 槽是
				// 参数序，且 GetEleOrderSize(Prm) > QFM_End(=3)。任何一条不满足
				// 都会走 SvcEmptyPkg 返回一个 2 项空包（实测 snapn=2），
				// 上层只看到 nodes=[]，看不出是形状不符。
				using namespace KRSPollingDrivenZero_Struct;
				using namespace QuestionFlowMap_Struct;
				Element& RM0 = GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);
				unsigned int Rmn = 0, PrmN = 0, E0 = 0, Pg0 = 0, Ord0 = 0;
				if (RM0.KeySpace != nullptr) {
					Rmn = (unsigned int)GetEleOrderSize(RM0);
					if (ElementOrderSetTest(RM0, ElementOrderSet)) {
						Ord0 = (unsigned int)GetEleOrderSize(GetEleOrder(RM0, QFM_Order));
						if (Rmn > QFM_Parameter) {
							Element& P0 = GetEleOrder(RM0, QFM_Parameter);
							if (P0.KeySpace != nullptr) {
								PrmN = (unsigned int)GetEleOrderSize(P0);
								if (PrmN > QFM_End) {
									E0 = GetUIntElement(GetEleOrder(P0, QFM_End));
									if (GetEleOrder(P0, QFM_PageSize).KeySpace != nullptr)
										Pg0 = GetUIntElement(GetEleOrder(P0, QFM_PageSize));
								}
							}
						}
					}
				}
				fprintf(stderr, "[FLOW] pre rmks=%p rmn=%u ordtest=%d ordn=%u prmn=%u rmend=%u rmpg=%u%c",
					(void*)RM0.KeySpace, Rmn, (int)ElementOrderSetTest(RM0, ElementOrderSet),
					Ord0, PrmN, E0, Pg0, 10);
				fflush(stderr);
			}
			// 递归机件图保持全图：作用域地址是 QuestionMap 槽位，
			// 与 RecursionMap 槽位不同义，过滤只会得到随机子集。
			ServiceInspectQFlowGuardedFunction(IDom, Snap);
			ZeroElementFunction(EmptyElement, GetEleOrder(IDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(FakeEng, 0));
			ReleaseElementFunction(EmptyElement, FakeEng);
			ReleaseElementFunction(EmptyElement, IDom);
		}
		catch (...) {}
		{
			// flow 快照取自 RecursionMap（经 FakeEng 映射到 QuestionMap 槽 0）。
			// 快照为空时上层只看到 "flow.nodes=[]"，看不出是 QFM 里真的没有
			// 节点、还是这里取错了层。把快照形状打出来对账。
			fprintf(stderr, "[FLOW] snapks=%p snapsz=%u snapn=%u ordtest=%d%c",
				(void*)Snap.KeySpace, Snap.Size, (unsigned int)GetEleOrderSize(Snap),
				(int)ElementOrderSetTest(Snap, ElementOrderSet), 10);
			fflush(stderr);
			{
				// 主图 vs 递归图：注入的节点落在哪一个、两边的 End 各是多少。
				// 只看到 flow.nodes=[] 时无法区分"图里没有节点"和"读错了图"。
				using namespace KRSPollingDrivenZero_Struct;
				using namespace QuestionFlowMap_Struct;
				Element& QM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
				unsigned int QMEnd = 0, QMPg = 0, QMOrdN = 0;
				if (QM.KeySpace != nullptr && ElementOrderSetTest(QM, ElementOrderSet) &&
					GetEleOrderSize(QM) > QFM_Parameter) {
					Element& P = GetEleOrder(QM, QFM_Parameter);
					if (P.KeySpace != nullptr && GetEleOrderSize(P) > QFM_End) {
						QMEnd = GetUIntElement(GetEleOrder(P, QFM_End));
						if (GetEleOrder(P, QFM_PageSize).KeySpace != nullptr)
							QMPg = GetUIntElement(GetEleOrder(P, QFM_PageSize));
					}
					QMOrdN = (unsigned int)GetEleOrderSize(GetEleOrder(QM, QFM_Order));
				}
				fprintf(stderr, "[FLOW] qmks=%p qmend=%u qmpg=%u qmordn=%u%c",
					(void*)QM.KeySpace, QMEnd, QMPg, QMOrdN, 10);
				fflush(stderr);
				{
					// 快照的源图：RecursionMap 自己的 End / 页容量。
					Element& RM = GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder),
						KRSPDZ_RecursionMap);
					unsigned int RMEnd = 0, RMPg = 0, RMOrdN = 0;
					if (RM.KeySpace != nullptr && ElementOrderSetTest(RM, ElementOrderSet) &&
						GetEleOrderSize(RM) > QFM_Parameter) {
						Element& P2 = GetEleOrder(RM, QFM_Parameter);
						if (P2.KeySpace != nullptr && GetEleOrderSize(P2) > QFM_End) {
							RMEnd = GetUIntElement(GetEleOrder(P2, QFM_End));
							if (GetEleOrder(P2, QFM_PageSize).KeySpace != nullptr)
								RMPg = GetUIntElement(GetEleOrder(P2, QFM_PageSize));
						}
						RMOrdN = (unsigned int)GetEleOrderSize(GetEleOrder(RM, QFM_Order));
					}
					fprintf(stderr, "[FLOW] rmks=%p rmend=%u rmpg=%u rmordn=%u same_as_qm=%d%c",
						(void*)RM.KeySpace, RMEnd, RMPg, RMOrdN,
						(RM.KeySpace == QM.KeySpace) ? 1 : 0, 10);
					fflush(stderr);
				}
			}
		}
		if (ElementOrderSetTest(Snap, ElementOrderSet)) {
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, 5));
			GetEleOrder(Range, 5) &= Snap;
		}
		else {
			ReleaseElementFunction(EmptyElement, Snap);
		}
	}

	// 业务节点图快照到 Range[6]：同�? inspect �?径作用于
	// KRSPDZ_QuestionMap（业务节点真�?）�?��?�前�?调试流图按真�?
	// QN 状�?�着色（wait/success/processed），区别�? Range[5] �?
	// 递归机件图快照�??
	// ä¸å¡é®ç­æµå¾å¿«ç§ï¼æè°è¯ä½ç¨åè¿æ»¤ï¼
	// åªæ¾ç¤ºæéä»»å¡é¾åå¶å¯ååºçæ°é¾ã
	// ҵ���ʴ���ͼ���յ� Range[6]����ʽ��Ⱦ������ű����Թ��򣩡���
	// ÿ�������񹹽���������������ͼ������ռλ�� pending ���ڵ�����
	// ��ִ���꣨�޴��ڵ㣩��������Ⱦ���޳���
	static void FillSandboxQMap(Element& Eng, Element& Range)
	{
		Element IDom, IU, Snap, FakeEng;
		try {
			using namespace KRSPollingDrivenZero_Struct;
			NewUIntElementFunction(EmptyElement, IU);
			GetUIntElement(IU) = 1;
			UIntNewElementOrderFunction(IU, FakeEng);
			GetEleOrder(FakeEng, 0) |= GetEleOrder(Eng, KRSPDZ_QuestionMap);
			GetUIntElement(IU) = 4;
			UIntNewElementOrderFunction(IU, IDom);
			ReleaseElementFunction(EmptyElement, IU);
			GetEleOrder(IDom, 0) |= FakeEng;
			// Domain[1] = �ѵǼ��������Domain[2] = ������¼����{��,��,ֹ}��
			std::vector<std::string> Ks;
			std::vector<BootstrapDbgScopeBuildRec> Bs;
			std::vector<BootstrapDbgScopePostRec> Ps;
			try { BootstrapDbgScopeSnapshot(Ks, Bs, Ps); } catch (...) {}
			{
				Element KOrd, KU;
				NewUIntElementFunction(EmptyElement, KU);
				GetUIntElement(KU) = (unsigned int)Ks.size();
				UIntNewElementOrderFunction(KU, KOrd);
				ReleaseElementFunction(EmptyElement, KU);
				unsigned int wi = 0;
				for (auto& K : Ks) {
					Element KC;
					DbgMakeBytesE(K.c_str(), (unsigned int)K.size() + 1, KC);
					GetEleOrder(KOrd, wi++) &= KC;
				}
				GetEleOrder(IDom, 1) &= KOrd;
			}
			{
				Element BOrd, BU;
				NewUIntElementFunction(EmptyElement, BU);
				GetUIntElement(BU) = (unsigned int)Bs.size();
				UIntNewElementOrderFunction(BU, BOrd);
				ReleaseElementFunction(EmptyElement, BU);
				auto BuildOwnerOf = [&](unsigned int A) -> int {
					for (int oi = (int)Bs.size() - 1; oi >= 0; oi--) {
						for (auto& SN : Bs[oi].Nodes) {
							if (SN.Addr == A) return oi;
						}
						if (A >= Bs[oi].Start && A < Bs[oi].End) return oi;
					}
					return -1;
				};
				for (unsigned int bi = 0; bi < Bs.size(); bi++) {
					Element Row, RU;
					NewUIntElementFunction(EmptyElement, RU);
					GetUIntElement(RU) = 5;
					UIntNewElementOrderFunction(RU, Row);
					Element KC;
					DbgMakeBytesE(Bs[bi].Key.c_str(), (unsigned int)Bs[bi].Key.size() + 1, KC);
					GetEleOrder(Row, 0) &= KC;
					GetUIntElement(RU) = Bs[bi].Start;
					CopyElementFunction(RU, GetEleOrder(Row, 1));
					GetUIntElement(RU) = Bs[bi].End;
					CopyElementFunction(RU, GetEleOrder(Row, 2));
					GetUIntElement(RU) = Bs[bi].ReplaceAddr;
					CopyElementFunction(RU, GetEleOrder(Row, 4));
					{
						Element NOrd;
						GetUIntElement(RU) = (unsigned int)Bs[bi].Nodes.size();
						UIntNewElementOrderFunction(RU, NOrd);
						for (unsigned int ni = 0; ni < Bs[bi].Nodes.size(); ni++) {
							Element NR;
							GetUIntElement(RU) = 4;
							UIntNewElementOrderFunction(RU, NR);
							GetUIntElement(RU) = Bs[bi].Nodes[ni].Addr;
							CopyElementFunction(RU, GetEleOrder(NR, 0));
							// 仅当该槽位仍归当前构建 bi 所有且节点映射名一致时才回读实时状态，防止槽位复用后把新子链节点的 0x100 启发位污染回已回收的旧节点。
							unsigned int EffFlags = (BuildOwnerOf(Bs[bi].Nodes[ni].Addr) == (int)bi)
								? DbgLiveNodeState(Eng, Bs[bi].Nodes[ni].Addr, Bs[bi].Nodes[ni].MI, Bs[bi].Nodes[ni].Flags)
								: Bs[bi].Nodes[ni].Flags;
							GetUIntElement(RU) = EffFlags;
							CopyElementFunction(RU, GetEleOrder(NR, 3));
							Element MiB;
							DbgMakeBytesE(Bs[bi].Nodes[ni].MI.c_str(),
								(unsigned int)Bs[bi].Nodes[ni].MI.size() + 1, MiB);
							GetEleOrder(NR, 1) &= MiB;
							Element AOrd;
							GetUIntElement(RU) = (unsigned int)Bs[bi].Nodes[ni].Ante.size();
							UIntNewElementOrderFunction(RU, AOrd);
							for (unsigned int ai = 0; ai < Bs[bi].Nodes[ni].Ante.size(); ai++) {
								GetUIntElement(RU) = Bs[bi].Nodes[ni].Ante[ai];
								CopyElementFunction(RU, GetEleOrder(AOrd, ai));
							}
							GetEleOrder(NR, 2) &= AOrd;
							GetEleOrder(NOrd, ni) &= NR;
						}
						GetEleOrder(Row, 3) &= NOrd;
					}
					GetEleOrder(BOrd, bi) &= Row;
					ReleaseElementFunction(EmptyElement, RU);
				}
				GetEleOrder(IDom, 2) &= BOrd;
			}
			{
				Element POrd, PU;
				NewUIntElementFunction(EmptyElement, PU);
				GetUIntElement(PU) = (unsigned int)Ps.size();
				UIntNewElementOrderFunction(PU, POrd);
				for (unsigned int pi = 0; pi < Ps.size(); pi++) {
					Element Row;
					GetUIntElement(PU) = 4;
					UIntNewElementOrderFunction(PU, Row);
					Element KC;
					DbgMakeBytesE(Ps[pi].Key.c_str(),
						(unsigned int)Ps[pi].Key.size() + 1, KC);
					GetEleOrder(Row, 0) &= KC;
					GetUIntElement(PU) = Ps[pi].Addr;
					CopyElementFunction(PU, GetEleOrder(Row, 1));
					GetUIntElement(PU) = Ps[pi].Tick;
					CopyElementFunction(PU, GetEleOrder(Row, 2));
					GetUIntElement(PU) = Ps[pi].Poster;
					CopyElementFunction(PU, GetEleOrder(Row, 3));
					GetEleOrder(POrd, pi) &= Row;
				}
				GetEleOrder(IDom, 3) &= POrd;
				ReleaseElementFunction(EmptyElement, PU);
			}
			ServiceSandboxChainFlowFunction(IDom, Snap);
			ZeroElementFunction(EmptyElement, GetEleOrder(IDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(FakeEng, 0));
			ReleaseElementFunction(EmptyElement, FakeEng);
			ReleaseElementFunction(EmptyElement, IDom);
		}
		catch (...) {}
		if (ElementOrderSetTest(Snap, ElementOrderSet)) {
			// 业务图链头指纹：必须与本函数组装的 Snapshot 同源，才能把
			// "前端看到的空图" 与 "后端某一相把链清掉" 对起来。
			{
				static int QMOn = -1;
				if (QMOn < 0) { char* E2 = nullptr; size_t L2 = 0; _dupenv_s(&E2, &L2, "QA_QFMDIAG"); QMOn = (E2 != nullptr) ? 1 : 0; free(E2); }
				if (QMOn) {
					using namespace KRSPollingDrivenZero_Struct;
					using namespace QuestionFlowMap_Struct;
					using namespace QuestionNode_Struct;
					try {
						Element& Q = GetEleOrder(Eng, KRSPDZ_QuestionMap);
						Element& FE = GetEleOrder(Q, QFM_FEAddress);
						fprintf(stderr, "[QMSTATE] ks=%p end=%u trF=%u trE=%u unF=%u unE=%u peF=%u peE=%u sn=%u%c",
							(void*)Q.KeySpace,
							GetUIntElement(GetEleOrder(GetEleOrder(Q, QFM_Parameter), QFM_End)),
							GetUIntElement(GetEleOrder(FE, QFM_TractableF)),
							GetUIntElement(GetEleOrder(FE, QFM_TractableE)),
							GetUIntElement(GetEleOrder(FE, QFM_UntractableF)),
							GetUIntElement(GetEleOrder(FE, QFM_UntractableE)),
							GetUIntElement(GetEleOrder(FE, QFM_PendingF)),
							GetUIntElement(GetEleOrder(FE, QFM_PendingE)),
							GetEleOrderSize(Snap), 10);
						fflush(stderr);
						if (GetEleOrderSize(Snap) > 2) {
							Element& S3 = GetEleOrder(Snap, 2);
							for (unsigned int SI = 0; SI < GetEleOrderSize(S3); SI++) {
								Element& Row = GetEleOrder(S3, SI);
								Element& Nodes = GetEleOrder(Row, 3);
								for (unsigned int NI = 0; NI < GetEleOrderSize(Nodes); NI++) {
									Element& NR = GetEleOrder(Nodes, NI);
									const char* MI = GetEleOrder(NR, 1).KeySpace;
									fprintf(stderr, "[QMNODE] key=%s a=%u st=%u mi=%s%c",
										GetEleOrder(Row, 0).KeySpace ? GetEleOrder(Row, 0).KeySpace : "",
										GetUIntElement(GetEleOrder(NR, 0)),
										GetUIntElement(GetEleOrder(NR, 3)),
										MI ? MI : "", 10);
								}
							}
						}
						fflush(stderr);
					}
					catch (...) {}
				}
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, 6));
			GetEleOrder(Range, 6) &= Snap;
		}
		else {
			ReleaseElementFunction(EmptyElement, Snap);
		}
	}

	// �?波派单条�?�? Range[7]：Order{addr:UInt, seq:UInt32, label:Str}xK
	// —�?�派单日志按 (Baseline, now] 切片。原始元素（�? pkg），线上对象
	// 打包�? SvcPackStepRange 侧完成�??
	static void FillSandboxAllotted(unsigned long long Baseline, Element& Range)
	{
		unsigned int Addrs[64];
		unsigned long long Seqs[64];
		char Labels[64 * 64];
		unsigned int N = 0;
		try { N = PDZAllotLogRead(Baseline, Addrs, Seqs, Labels, 64, 64); }
		catch (...) { N = 0; }
		if (N == 0) return;
		Element Arr, UIntE;
		try {
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = N;
			UIntNewElementOrderFunction(UIntE, Arr);
			for (unsigned int I = 0; I < N; I++) {
				Element& E = GetEleOrder(Arr, I);
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, E);
				GetUIntElement(UIntE) = Addrs[I];
				CopyElementFunction(UIntE, GetEleOrder(E, 0));
				GetUIntElement(UIntE) = (unsigned int)(Seqs[I] & 0xFFFFFFFFu);
				CopyElementFunction(UIntE, GetEleOrder(E, 1));
				unsigned int Ln = (unsigned int)strlen(Labels + I * 64);
				GetUIntElement(UIntE) = Ln;
				ResizeElementFunction(UIntE, GetEleOrder(E, 2));
				if (Ln != 0) {
					memcpy(GetEleOrder(E, 2).KeySpace, Labels + I * 64, Ln);
				}
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, 7));
			GetEleOrder(Range, 7) &= Arr;
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		catch (...) {
			ReleaseElementFunction(EmptyElement, Arr);
			ReleaseElementFunction(EmptyElement, UIntE);
		}
	}

	// 递归图排空判定（与内�? Recycle 的�??出条件一致，作用�?
	// RecursionMap）：LazyNumber==End 或�?�理�?/挂起/不可处理/�?处理
	// 四链头全空�?��?�归回收相位�?�?不置 PDZ_End，�?�进模式�?此判�?
	// finished 并补�? PDZ_End 保持引擎状�?��??义一致�??
	static bool SandboxEngineDrained(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		try {
			Element& RO = GetEleOrder(Eng, KRSPDZ_RecursionOrder);
			Element& QFM = GetEleOrder(RO, KRSPDZ_RecursionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return true;
			Element& Param = GetEleOrder(QFM, QFM_Parameter);
			Element& FE = GetEleOrder(QFM, QFM_FEAddress);
			unsigned int End = GetUIntElement(GetEleOrder(Param, QFM_End));
			unsigned int Lazy = GetUIntElement(GetEleOrder(Param, QFM_LazyNumber));
			if (Lazy == End) return true;
			bool ListsEmpty =
				GetUIntElement(GetEleOrder(FE, QFM_ProcessedF)) == UINT_MAX &&
				GetUIntElement(GetEleOrder(FE, QFM_PendingF)) == UINT_MAX &&
				GetUIntElement(GetEleOrder(FE, QFM_UntractableF)) == UINT_MAX &&
				GetUIntElement(GetEleOrder(FE, QFM_TractableF)) == UINT_MAX;
			if (!ListsEmpty) return false;
			// Wait 态节点不占四链：已派发 PD 仍占 PDManager 槽位。
			// 四链全空就报排空会把收割轮（RecyclePD）提前闩停——
			// 内联执行已置完成标志的 PD 永远等不到收割，节点滞留
			// Wait、结果不回写。PDManager 仍有活槽即未排空。
			{
				using namespace PollingDrivenManager_Struct;
				Element& PDM = GetEleOrder(Eng, KRSPDZ_PDManager);
				if (!NullElementSetTest(PDM, NullElementSet)) {
					unsigned int PDEnd = GetUIntElement(GetEleOrder(
						GetEleOrder(PDM, PDOrderParameter), PDOrderEnd));
					unsigned int PDEmpty = GetUIntElement(GetEleOrder(
						GetEleOrder(PDM, PDOrderParameter), PDOrderEmptySize));
					if (PDEnd > PDEmpty) return false;
				}
			}
			return true;
		}
		catch (...) { return false; }
	}

	// 业务图活体判定：QuestionMap（业务真图）仍有
	// Tractable/Untractable 节点即未完成——finished 闩停只看
	// RecursionMap（机件图），解法替换注入的业务链在业务图
	// 里继续推进，此期闩停会把未跑完的节点冻住。
	
	// QFM 链孤儿补链：替换/回收竞态会把仍处链态的节点丢出 FE 链
	// （实证：FE 头空而节点仍显 TraUntractable——BusinessLive 闩停、
	// 泵停泵、信号量泄漏 180s 看门狗）。全页扫描找不可达链态
	// 节点，按当前状态经 OrderAdd 补回对应链尾。Wait 不占四链
	// （PDManager 轨迹），补链会双重派单，故排除。
	static unsigned int SandboxChainHeal(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		unsigned int Healed = 0;
		// 锁被持即跳过本轮——补链绝不阻塞泵（工作线程持锁执行节点时
		// 等锁会把整个 step 冻住）。拿到锁后 OrderAdd 的递归锁自然通过。
		if (!QuestionFlowMapMutex.try_lock()) return 0;
		struct QFMUnl { ~QFMUnl() { QuestionFlowMapMutex.unlock(); } } Unl;
		extern std::recursive_mutex SolutionManagerMutex;
		if (!SolutionManagerMutex.try_lock()) return 0;
		struct SLMUnl { ~SLMUnl() { SolutionManagerMutex.unlock(); } } UnlSlm;
		try {
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet) ||
				QFM.KeySpace == nullptr || QFM.Size != 3 * sizeof(Element)) return 0;
			Element& FE = GetEleOrder(QFM, QFM_FEAddress);
			Element& Order = GetEleOrder(QFM, QFM_Order);
			if (!ElementOrderSetTest(Order, ElementOrderSet)) return 0;
			unsigned int PageSize = GetUIntElement(
				GetEleOrder(GetEleOrder(QFM, QFM_Parameter), QFM_PageSize));
			if (PageSize == 0) return 0;
			unsigned int Total = GetEleOrderSize(Order) * PageSize;
			// 悬空链头自愈：FE 头指向死槽或状态不属于该链家族时，按
			// 图扫描原地重建该链。不先治头，下方 Reach 走查断在死头，
			// 会把整条活链误判孤儿并每轮重复 OrderAdd 放大腐化
			// （实证：[CHL] n=6 每轮恒定 + PendingF=6 指向已释放槽）。
			{
				struct CFam { unsigned int F, E; unsigned char S0, S1, S2; };
				static const CFam Fams[4] = {
					{ QFM_TractableF, QFM_TractableE, QN_Tractable, QN_Wait, QN_Success },
					{ QFM_PendingF, QFM_PendingE, QN_Pending, 0xFF, 0xFF },
					{ QFM_UntractableF, QFM_UntractableE, QN_Untractable, QN_TraUntractable, 0xFF },
					{ QFM_ProcessedF, QFM_ProcessedE, QN_Processed, 0xFF, 0xFF },
				};
				for (int FI = 0; FI < 4; FI++) {
					unsigned int HAddr = GetUIntElement(GetEleOrder(FE, Fams[FI].F));
					if (HAddr == UINT_MAX) continue;
					bool HDead = true;
					if (HAddr / PageSize < GetEleOrderSize(Order)) {
						Element& HPg = GetEleOrder(Order, HAddr / PageSize);
						if (ElementOrderSetTest(HPg, ElementOrderSet) &&
							HAddr % PageSize < GetEleOrderSize(HPg)) {
							Element& HN = GetEleOrder(HPg, HAddr % PageSize);
							if (!NullElementSetTest(HN, NullElementSet) &&
								ElementOrderSetTest(HN, ElementOrderSet) &&
								GetEleOrderSize(HN) > MapActiveState) {
								unsigned int HS = GetUIntElement(
									GetEleOrder(HN, MapActiveState)) & 0x7;
								HDead = !(HS == Fams[FI].S0 || HS == Fams[FI].S1 ||
									HS == Fams[FI].S2);
							}
						}
					}
					if (!HDead) continue;
					// 链头"不是本家族状态"不等于链坏：机件节点与业务节点
					// 共用同一张四链语义，一条链上完全可以混居两个家族
					// （实证：[HEADSX] end=14 trF=4294967295 trE=2、unF/unE
					// 全 MAX，而 [SCOPE] 同一时刻仍报 3 个活节点）。旧口径
					// 在这里全图重建，把整个业务图按"链态"重排，节点被挪到
					// 另一条链、前驱判定随之失效，链从此不再推进。
					// 正确口径与链重建扫描一致：只有链头真的走不通（越界/
					// 空槽/非序槽）才算损坏，状态不符一律留给正常晋升。
					{
						bool HWalkable = false;
						if (HAddr / PageSize < GetEleOrderSize(Order)) {
							Element& HPg = GetEleOrder(Order, HAddr / PageSize);
							if (ElementOrderSetTest(HPg, ElementOrderSet) &&
								HAddr % PageSize < GetEleOrderSize(HPg)) {
								Element& HN = GetEleOrder(HPg, HAddr % PageSize);
								HWalkable = !NullElementSetTest(HN, NullElementSet) &&
									ElementOrderSetTest(HN, ElementOrderSet) &&
									GetEleOrderSize(HN) > NextAddress;
							}
						}
						if (HWalkable) continue;
					}
					unsigned int Prev = UINT_MAX, First = UINT_MAX, Cnt = 0;
					for (unsigned int PI2 = 0; PI2 < GetEleOrderSize(Order); PI2++) {
						Element& Pg2 = GetEleOrder(Order, PI2);
						if (!ElementOrderSetTest(Pg2, ElementOrderSet)) continue;
						for (unsigned int SI2 = 0; SI2 < GetEleOrderSize(Pg2); SI2++) {
							Element& Nd2 = GetEleOrder(Pg2, SI2);
							if (NullElementSetTest(Nd2, NullElementSet) ||
								!ElementOrderSetTest(Nd2, ElementOrderSet) ||
								GetEleOrderSize(Nd2) <= MapActiveState) continue;
							Element& StE2 = GetEleOrder(Nd2, MapActiveState);
							if (StE2.KeySpace == nullptr ||
								StE2.Size < sizeof(unsigned int)) continue;
							unsigned int St2 = GetUIntElement(StE2) & 0x7;
							if (St2 != Fams[FI].S0 && St2 != Fams[FI].S1 &&
								St2 != Fams[FI].S2) continue;
							unsigned int A2 = PI2 * PageSize + SI2;
							GetUIntElement(GetEleOrder(Nd2, LastAddress)) = Prev;
							GetUIntElement(GetEleOrder(Nd2, NextAddress)) = UINT_MAX;
							if (Prev != UINT_MAX) {
								Element& Pv = GetEleOrder(
									GetEleOrder(Order, Prev / PageSize),
									Prev % PageSize);
								GetUIntElement(GetEleOrder(Pv, NextAddress)) = A2;
							}
							if (First == UINT_MAX) First = A2;
							Prev = A2; Cnt++;
						}
					}
					GetUIntElement(GetEleOrder(FE, Fams[FI].F)) = First;
					GetUIntElement(GetEleOrder(FE, Fams[FI].E)) = Prev;
					SvcDiagF("[CHL] head-heal fam=%d old=%u n=%u first=%u\n",
						FI, HAddr, Cnt, First);
				}
			}
			std::set<unsigned int> Reach;
			const unsigned int Heads[4] = {
				QFM_TractableF, QFM_PendingF, QFM_UntractableF, QFM_ProcessedF };
			const unsigned int Tails[4] = {
				QFM_TractableE, QFM_PendingE, QFM_UntractableE, QFM_ProcessedE };
			for (int H = 0; H < 4; H++) {
				unsigned int A = GetUIntElement(GetEleOrder(FE, Heads[H]));
				unsigned int LastValidA = UINT_MAX;
				Element* LastValidNd = nullptr;
				for (unsigned int G = 0; A != UINT_MAX && G < Total + 64; G++) {
					if (!Reach.insert(A).second) break;
					if (A / PageSize >= GetEleOrderSize(Order)) break;
					Element& Pg = GetEleOrder(Order, A / PageSize);
					if (!ElementOrderSetTest(Pg, ElementOrderSet) ||
						A % PageSize >= GetEleOrderSize(Pg)) break;
					Element& Nd = GetEleOrder(Pg, A % PageSize);
					if (NullElementSetTest(Nd, NullElementSet) ||
						!ElementOrderSetTest(Nd, ElementOrderSet) ||
						GetEleOrderSize(Nd) <= NextAddress) break;
					LastValidA = A;
					LastValidNd = &Nd;
					A = GetUIntElement(GetEleOrder(Nd, NextAddress));
				}
				if (LastValidNd == nullptr) {
					GetUIntElement(GetEleOrder(FE, Heads[H])) = UINT_MAX;
					GetUIntElement(GetEleOrder(FE, Tails[H])) = UINT_MAX;
				}
				else {
					GetUIntElement(GetEleOrder(*LastValidNd, NextAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(FE, Tails[H])) = LastValidA;
				}
			}
			// 保护尚未执行 SolutionReplace 的待替换解法（SolutionState == Solution_Pending）：
			// SolutionFactory 已将其 AddNode 写入 QFM，但前后驱重连与 SafeOrderAddQFM 入链尚未发生；
			// 若此处将其当作孤儿提前入链派单，新子图节点会在连上父图下游（PANode）之前抢跑完结，导致下游永久失联。
			try {
				using namespace KRSSolutionManager_Struct;
				using namespace Solution_Struct;
				using namespace SolutionStateCode;
				if (GetEleOrderSize(Eng) > KRSPDZ_SolutionManager) {
					Element& Mgr = GetEleOrder(Eng, KRSPDZ_SolutionManager);
					if (ElementOrderSetTest(Mgr, ElementOrderSet) &&
						GetEleOrderSize(Mgr) > KRSSolutionParameter &&
						ElementOrderSetTest(GetEleOrder(Mgr, KRSSolutionParameter), ElementOrderSet) &&
						GetEleOrderSize(GetEleOrder(Mgr, KRSSolutionParameter)) > KRSSolutionOrderEnd) {
						unsigned int SEnd = GetUIntElement(GetEleOrder(
							GetEleOrder(Mgr, KRSSolutionParameter), KRSSolutionOrderEnd));
						Element MPair, MAU;
						NewOrderedPairFunction(EmptyElement, MPair);
						NewUIntElementFunction(EmptyElement, MAU);
						for (unsigned int MI = 0; MI < SEnd; MI++) {
							Element Sol;
							GetUIntElement(MAU) = MI;
							GetEleOrder(MPair, 0) |= MAU;
							GetEleOrder(MPair, 1) |= Mgr;
							try { ReadKRSSolutionManagerFunction(MPair, Sol); }
							catch (...) { ZeroElementFunction(EmptyElement, Sol); }
							ZeroElementFunction(EmptyElement, GetEleOrder(MPair, 0));
							ZeroElementFunction(EmptyElement, GetEleOrder(MPair, 1));
							if (!NullElementSetTest(Sol, NullElementSet) &&
								ElementOrderSetTest(Sol, ElementOrderSet) &&
								GetEleOrderSize(Sol) > Solution_AddNode) {
								Element& SSt = GetEleOrder(Sol, SolutionState);
								if (SSt.KeySpace != nullptr && SSt.Size >= sizeof(unsigned int) &&
									GetUIntElement(SSt) == Solution_Pending) {
									Element& SAdd = GetEleOrder(Sol, Solution_AddNode);
									if (ElementOrderSetTest(SAdd, ElementOrderSet)) {
										for (unsigned int AI = 0; AI < GetEleOrderSize(SAdd); AI++) {
											Element& AE = GetEleOrder(SAdd, AI);
											if (AE.KeySpace != nullptr && AE.Size == sizeof(unsigned int))
												Reach.insert(GetUIntElement(AE));
										}
									}
									Element& SRmv = GetEleOrder(Sol, Solution_RemoveNode);
									if (ElementOrderSetTest(SRmv, ElementOrderSet)) {
										for (unsigned int RI = 0; RI < GetEleOrderSize(SRmv); RI++) {
											Element& RE = GetEleOrder(SRmv, RI);
											if (RE.KeySpace != nullptr && RE.Size == sizeof(unsigned int))
												Reach.insert(GetUIntElement(RE));
										}
									}
								}
							}
							ZeroElementFunction(EmptyElement, Sol);
						}
						ReleaseElementFunction(EmptyElement, MAU);
						ReleaseElementFunction(EmptyElement, MPair);
					}
				}
			}
			catch (...) {}
			Element AddrE;
			NewUIntElementFunction(EmptyElement, AddrE);
			for (unsigned int PI = 0; PI < GetEleOrderSize(Order); PI++) {
				Element& Pg = GetEleOrder(Order, PI);
				if (!ElementOrderSetTest(Pg, ElementOrderSet)) continue;
				for (unsigned int SI = 0; SI < GetEleOrderSize(Pg); SI++) {
					unsigned int A = PI * PageSize + SI;
					if (Reach.count(A)) continue;
					Element& Nd = GetEleOrder(Pg, SI);
					if (NullElementSetTest(Nd, NullElementSet) ||
						!ElementOrderSetTest(Nd, ElementOrderSet) ||
						GetEleOrderSize(Nd) <= MapActiveState) continue;
					Element& StE = GetEleOrder(Nd, MapActiveState);
					if (StE.KeySpace == nullptr || StE.Size < sizeof(unsigned int)) continue;
					unsigned int St = GetUIntElement(StE) & 0x7;
					if (St != QN_Tractable && St != QN_Pending &&
						St != QN_Untractable && St != QN_TraUntractable) continue;
					GetUIntElement(AddrE) = A;
					try {
						if (OrderAddQuestionFlowMapFunction(AddrE, QFM)) {
							Reach.insert(A);
							Healed++;
						}
					}
					catch (...) {}
				}
			}
			ReleaseElementFunction(EmptyElement, AddrE);
		}
		catch (...) {}
		if (Healed != 0) {
			SvcDiagF("[CHL] orphan-heal n=%u\n", Healed);
			fflush(stderr);
		}
		return Healed;
	}

	// 挂起检测前置声明
	static bool DbgPendingDictHit(Element& Env, Element& Eng);
	static bool DbgPendingRouteHit(Element& Eng);

static bool SandboxBusinessLive(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		try {
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return false;
			if (QFM.KeySpace == nullptr || QFM.Size != 3 * sizeof(Element)) return false;
			Element& FE = GetEleOrder(QFM, QFM_FEAddress);
			{
				unsigned int TF = GetUIntElement(GetEleOrder(FE, QFM_TractableF));
				unsigned int UF = GetUIntElement(GetEleOrder(FE, QFM_UntractableF));
				unsigned int PF2 = GetUIntElement(GetEleOrder(FE, QFM_PendingF));
				unsigned int PRF = GetUIntElement(GetEleOrder(FE, QFM_ProcessedF));
				fprintf(stderr, "[BL] chains tr=%u un=%u pend=%u proc=%u%c",
					TF, UF, PF2, PRF, 10);
				fflush(stderr);
				// 链头节点的实时身份：tr 恒定但 seq 不推进时，必须区分
				// 「链头状态不对(派发器跳过)」与「链头根本没被扫到」。
				if (TF != UINT_MAX) {
					try {
						Element PP, ND;
						NewOrderedPairFunction(EmptyElement, PP);
						Element AU; NewUIntElementFunction(EmptyElement, AU);
						GetUIntElement(AU) = TF;
						GetEleOrder(PP, 0) |= AU;
						GetEleOrder(PP, 1) |= QFM;
						ReadQuestionFlowMapFunction(PP, ND);
						ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
						ReleaseElementFunction(EmptyElement, PP);
						ReleaseElementFunction(EmptyElement, AU);
						unsigned int ST = 0; char MI2[40] = { 0 };
						try { ST = GetUIntElement(GetEleOrder(ND, QuestionNode_Struct::MapActiveState)); } catch (...) {}
						try {
							Element& M2 = GetEleOrder(ND, QuestionNode_Struct::MapInformation);
							if (M2.KeySpace != nullptr && M2.Size > 0) {
								unsigned int L2 = M2.Size - 1 < 39 ? M2.Size - 1 : 39;
								memcpy(MI2, M2.KeySpace, L2);
							}
						} catch (...) {}
						ZeroElementFunction(EmptyElement, ND);
						if (SvcDiagOn()) {
							fprintf(stderr, "[BL] trhead a=%u st=0x%X mi=%s%c", TF, ST, MI2, 10);
							fflush(stderr);
						}
					}
					catch (...) {}
				}
				if (TF != UINT_MAX || UF != UINT_MAX) {
					if (SvcDiagOn()) {
						fprintf(stderr, "[BL] -> live by tr/un%c", 10); fflush(stderr);
					}
					return true;
				}
			}
			// 挂起节点不在 Tractable/Untractable 链上：
			// 仍有可匹配字典键的挂起即业务未结束，
			// 否则闩停会把后续任务永远冻在挂起态。
			{
				Element FakeEnv, FU;
				NewUIntElementFunction(EmptyElement, FU);
				GetUIntElement(FU) = 1;
				UIntNewElementOrderFunction(FU, FakeEnv);
				GetEleOrder(FakeEnv, 0) |= GetEleOrder(Eng, KRSPDZ_EES);
				ReleaseElementFunction(EmptyElement, FU);
				bool DH = DbgPendingDictHit(FakeEnv, Eng);
				bool RH = DH ? false : DbgPendingRouteHit(Eng);
				ZeroElementFunction(EmptyElement, GetEleOrder(FakeEnv, 0));
				ReleaseElementFunction(EmptyElement, FakeEnv);
				if (DH || RH) {
					if (SvcDiagOn()) {
						fprintf(stderr, "[BL] -> live by pending-hit dicthit=%d routehit=%d%c",
							(int)DH, (int)RH, 10);
						fflush(stderr);
					}
					return true;
				}
			}
			// Pending-chain sweep: any non-settled member is still real
			// work - deployed entries (plain Pending awaiting expand),
			// live placeholders and chain/state-mismatched nodes all sit
			// here. Consumed tombstones (Processed|Inspire / Success)
			// are skipped. Without this the finished latch freezes the
			// pump while pending nodes still await expansion.
			{
				Element AddrE, NextE, SPair, SNode;
				NewUIntElementFunction(EmptyElement, AddrE);
				NewUIntElementFunction(EmptyElement, NextE);
				NewOrderedPairFunction(EmptyElement, SPair);
				try {
					FirstPendingQuestionFlowMapFunction(QFM, AddrE);
					while (GetUIntElement(AddrE) != UINT_MAX) {
						GetEleOrder(SPair, 0) |= AddrE;
						GetEleOrder(SPair, 1) |= QFM;
						NextQuestionFlowMapAddressFunction(SPair, NextE);
						ZeroElementFunction(EmptyElement, SNode);
						try { ReadQuestionFlowMapFunction(SPair, SNode); }
						catch (...) { ZeroElementFunction(EmptyElement, SNode); }
						ZeroElementFunction(EmptyElement, GetEleOrder(SPair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(SPair, 1));
						if (!NullElementSetTest(SNode, NullElementSet)) {
							unsigned int RawSt = 0;
							try { RawSt = GetUIntElement(
								GetEleOrder(SNode, QuestionNode_Struct::MapActiveState)); }
							catch (...) { RawSt = 0; }
							unsigned int St = RawSt & 0x7;
							ZeroElementFunction(EmptyElement, SNode);
							if ((RawSt & 0x200u) != 0 || (St != 0 && St != 1 && St != 6)) {
								if (SvcDiagOn()) {
									fprintf(stderr, "[BL] -> live by pending-sweep st=%u%c", St, 10);
									fflush(stderr);
								}
								ReleaseElementFunction(EmptyElement, NextE);
								ReleaseElementFunction(EmptyElement, AddrE);
								ReleaseElementFunction(EmptyElement, SPair);
								return true;
							}
						}
						GetUIntElement(AddrE) = GetUIntElement(NextE);
					}
				}
				catch (...) {}
				ReleaseElementFunction(EmptyElement, NextE);
				ReleaseElementFunction(EmptyElement, AddrE);
				ReleaseElementFunction(EmptyElement, SPair);
				ReleaseElementFunction(EmptyElement, SNode);
			}
			if (SvcDiagOn()) {
				fprintf(stderr, "[BL] -> NOT live (drained)%c", 10); fflush(stderr);
			}
			return false;
		}
		catch (...) { return false; }
	}

	// 变量初�?��?�快照：{ctxSI,项键,初�?�元素}xN—�?�载入初始化�?后捕获；
	// 下�?�载入（重置）时先回写到�?境项，使变量采样回到初�?��?��??
	static Element* gSandboxVarInit = nullptr;

	// �? gSandboxVarInit 里存的初值回写到对应�?境项（�?�项 Put�?
	// 项不存在或写失败跳过—�?�绑定键不同的旧值残留无害）�?
	static void RestoreSandboxVarInit(Element& Env)
	{
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		if (gSandboxVarInit == nullptr ||
			!ElementOrderSetTest(*gSandboxVarInit, ElementOrderSet)) return;
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element PutDom, UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, PutDom);
		ReleaseElementFunction(EmptyElement, UIntE);
		unsigned int BN = GetEleOrderSize(*gSandboxVarInit);
		for (unsigned int I = 0; I < BN; I++) {
			Element& Rec = GetEleOrder(*gSandboxVarInit, I);
			if (GetEleOrderSize(Rec) < 3) continue;
			GetEleOrder(PutDom, 0) |= GetEleOrder(Rec, 0);
			GetEleOrder(PutDom, 1) |= GetEleOrder(Rec, 1);
			CopyElementFunction(GetEleOrder(Rec, 2), GetEleOrder(PutDom, 2));
			try { PutElementEnvironmentSearcherFunction(PutDom, EES); }
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 2));
		}
		ReleaseElementFunction(EmptyElement, PutDom);
	}

	// 初�?�化�?结束后捕获各绑定变量的当前元素作为初始�?�快照�??
	// 读不到的项存空元素（回写�? Put 空元素等于清空�?�项）�??
	static void CaptureSandboxVarInit(Element& Env)
	{
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		if (gSandboxVarBind == nullptr ||
			!ElementOrderSetTest(*gSandboxVarBind, ElementOrderSet)) return;
		if (gSandboxVarInit != nullptr) { delete gSandboxVarInit; gSandboxVarInit = nullptr; }
		Element& EES = GetEleOrder(Env, Environment::EES);
		unsigned int BN = GetEleOrderSize(*gSandboxVarBind);
		Element UIntE, ReadDom;
		NewUIntElementFunction(EmptyElement, UIntE);
		gSandboxVarInit = new Element();
		GetUIntElement(UIntE) = BN;
		UIntNewElementOrderFunction(UIntE, *gSandboxVarInit);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, ReadDom);
		GetEleOrder(ReadDom, 2) |= EES;
		for (unsigned int I = 0; I < BN; I++) {
			Element& Rec = GetEleOrder(*gSandboxVarBind, I);
			Element R3, VarEle;
			GetUIntElement(UIntE) = 3;
			UIntNewElementOrderFunction(UIntE, R3);
			DeepCopyElement(GetEleOrder(Rec, 1), GetEleOrder(R3, 0));
			DeepCopyElement(GetEleOrder(Rec, 2), GetEleOrder(R3, 1));
			GetEleOrder(ReadDom, 0) |= GetEleOrder(Rec, 1);
			GetEleOrder(ReadDom, 1) |= GetEleOrder(Rec, 2);
			bool RdOk = false;
			try {
				RdOk = ReadElementEnvironmentSearcherFunction(ReadDom, VarEle) &&
					VarEle.KeySpace != nullptr && VarEle.Size > 0;
				if (RdOk) {
					DeepCopyElement(VarEle, GetEleOrder(R3, 2));
				}
			}
			catch (...) {}
			{
				std::string Nm;
				Element& NmE = GetEleOrder(Rec, 0);
				if (NmE.KeySpace != nullptr && NmE.Size > 0)
					Nm.assign(NmE.KeySpace, NmE.KeySpace[NmE.Size-1]==0 ? NmE.Size-1 : NmE.Size);
			}
			ZeroElementFunction(EmptyElement, VarEle);
			ZeroElementFunction(EmptyElement, GetEleOrder(ReadDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ReadDom, 1));
			GetEleOrder(*gSandboxVarInit, I) &= R3;
			ReleaseElementFunction(EmptyElement, R3);
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		ZeroElementFunction(EmptyElement, GetEleOrder(ReadDom, 2));
		ReleaseElementFunction(EmptyElement, ReadDom);
	}

	// 单相 SEH 边界（同内核 PDZPhaseSafe �?义）：相位函数�?�问冲突
	// 收敛�? false 而不击穿步进调用方�??
	// Pump-phase fingerprint (zero log overhead): the phase function the
	// step pump is currently executing and the thread running it. The
	// watchdog prints it every 5s next to the lock state, so a frozen
	// daemon shows exactly which phase parks and whether that thread is
	// the QFM lock owner.
	static volatile unsigned long long gSvcPumpPhaseFn = 0;
	static volatile unsigned long gSvcPumpTid = 0;
	const char* SvcPumpPhaseText()
	{
		unsigned long long Fn = gSvcPumpPhaseFn;
		if (Fn == 0) return "idle";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroRecursionReplaceFunction) return "RecReplace";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroReplaceFunction) return "Replace";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroRecursionActiveFunction) return "RecActive";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroRecursionPushBackFunction) return "RecPushBack";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroRecursionRecycleFunction) return "RecRecycle";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroRecyclePDFunction) return "RecyclePD";
		if (Fn == (unsigned long long)(MapFunction)KRSPollingDrivenZeroAllotPDFunction) return "AllotPD";
		return "?";
	}
	unsigned long SvcPumpPhaseTid() { return gSvcPumpTid; }
	bool SvcDiagEnabled() { return SvcDiagOn(); }

	// æ³µé¢åå±å±ï¼é¶å¼éçï¼ï¼æ³µå¾ªç¯æ¯ä¸ªæ£æ¥ç¹åä¸ä¸ªæ°ï¼çé¨çè¾åºå³å¯å¤å®æ³µçº¿ç¨åå¨åªä¸æ ¼ã
	static volatile unsigned long gSvcPumpCrumb = 0;
	void SvcPumpCrumbSet(unsigned long C) { gSvcPumpCrumb = C; }
	static volatile unsigned long gSvcAllotCrumb = 0;
	const char* SvcPumpCrumbText()
	{
		switch (gSvcPumpCrumb) {
		case 0: return "idle";
		case 1: return "step-enter";
		case 2: return "step-mtx";
		case 3: return "step-init";
		case 4: return "step-latch";
		case 5: return "loop-top";
		case 61: return "zombie-reap";
		case 62: return "zombie-done";
		case 63: return "finchk-done";
		case 11: return "ph-RecReplace";
		case 12: return "ph-Replace";
		case 13: return "allot-async";
		case 14: return "ph-RecActive";
		case 15: return "ph-RecPushBack";
		case 16: return "ph-RecRecycle";
		case 17: return "ph-RecyclePD";
		case 18: return "chain-heal";
		case 19: return "drained-calc";
		case 20: return "rearm-deploy";
		case 21: return "business-live";
		case 23: return "drained-eval";
		case 24: return "drained-true";
		case 25: return "rearm-pre";
		case 26: return "rearm-post";
		case 27: return "bizlive-check";
		case 30: return "loop-done";
		case 31: return "scope-collect";
		case 32: return "fill-vars";
		case 33: return "fill-snap";
		case 34: return "fill-qmap";
		case 35: return "step-ret";
		case 40: return "prefetch";
		case 50: return "main-loop";
		case 51: return "main-read";
		case 52: return "op-pre";
		case 53: return "op-post";
		case 54: return "op-responded";
		case 55: return "op-probed";
		default: return "other";
		}
	}
	const char* SvcAllotCrumbText()
	{
		switch (gSvcAllotCrumb) {
		case 0: return "idle";
		case 201: return "allot-enter";
		case 202: return "allot-pdmain";
		case 203: return "allot-recycle";
		case 204: return "allot-ret";
		default: return "other";
		}
	}

	// 慢相位探针（独立函数：__try 函数内不得混用 C++ 展开）
	__declspec(noinline) static void SvcSlowPhaseLog(bool(*Fn)(Element&, Element&),
		Element& Eng, unsigned long long Ms, int Ok)
	{
		unsigned int QEnd = 0, QPgs = 0;
		try {
			using namespace KRSPollingDrivenZero_Struct;
			using namespace QuestionFlowMap_Struct;
			Element& QF = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			QEnd = GetUIntElement(GetEleOrder(GetEleOrder(QF, QFM_Parameter), QFM_End));
			QPgs = GetEleOrderSize(GetEleOrder(QF, QFM_Order));
		}
		catch (...) {}
		fprintf(stderr, "[SLW] fn=%p ms=%llu qend=%u pgs=%u ok=%d\n",
			(void*)Fn, Ms, QEnd, QPgs, Ok);
		fflush(stderr);
	}

	__declspec(noinline) static bool SandboxPhaseSafe(
		bool(*Fn)(Element&, Element&), Element& Eng)
	{
		gSvcPumpPhaseFn = (unsigned long long)(MapFunction)Fn;
		gSvcPumpTid = GetCurrentThreadId();
		unsigned long long SlowT0 = GetTickCount64();
		// SEH 跳过 C++ 展开：相位函数内的 lock_guard 不会析构，必须由
		// 本壳补解。但只能解到"进入时深度"——全解会把调用者自己的层
		// 一起解掉，调用者的 lock_guard 随后析构又 unlock 一次，
		// _Count 变负、SRW 永占（[WD] qfm=<tid>/-1 实证）。
		unsigned int EntryDepth = QuestionFlowMapHoldDepth();
		bool Ok = false;
		__try { Ok = Fn(EmptyElement, Eng); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			gSvcPumpPhaseFn = 0;
			unsigned int Now = QuestionFlowMapHoldDepth();
			while (Now > EntryDepth) {
				QuestionFlowMapMutex.unlock();
				Now--;
			}
			return false;
		}

		gSvcPumpPhaseFn = 0;
		unsigned long long SlowMs = GetTickCount64() - SlowT0;
		if (SlowMs >= 300) SvcSlowPhaseLog(Fn, Eng, SlowMs, (int)Ok);
		return Ok;
	}

	// æ´¾åä¸å·¥ä½çº¿ç¨ï¼ç­å¾å PDï¼ServiceFormReceipt â¤ 60sã
	// CalcWaitItem â¤ 30sï¼å¨å·¥ä½çº¿ç¨ä¸åèæ§è¡ï¼step è¯·æ±ä¸åè¢«
	// åæ­¥å µä½ãbusy é²å¤å®ä¾å¹¶åï¼å·¥ä½çº¿ç¨åªè· AllotPDï¼
	// å¶ä½ç¸ä½ä»ç± step æ³µé©±å¨ï¼QFM éä¸²è¡ä¿è¯å®å¨ï¼ã
	static void SandboxAllotAsync(Element* Eng)
	{
		if (gSandboxAllotBusy.exchange(true)) return;
		try {
			std::thread([Eng]() {
				gSandboxAllotTid.store(GetCurrentThreadId());
				gInSandboxAllot = true;
				// 上轮崩溃线程若半程持锁退出，先清孤儿再进派单相位。
				QuestionFlowMapRescueOrphan();
				RecursiveMutexRescueOrphan(KRSWriteMutex);
				// C++ 异常（throw Element 等）逃出线程会 std::terminate 杀进程；
				// 保证 busy 与 gInSandboxAllot 在任何退出路径下复位。
				gSvcAllotCrumb = 201;
				try { SandboxPhaseSafe(KRSPollingDrivenZeroAllotPDFunction, *Eng); }
				catch (...) {}
				gSvcAllotCrumb = 204;
				gInSandboxAllot = false;
				gSandboxAllotBusy.store(false);
				gSandboxAllotTid.store(0);
			}).detach();
		}
		catch (...) { gSandboxAllotBusy.store(false); }
	}

	// 供 VEH 使用的无锁锁簿记快照（顺序与 ServiceTestMain 的调用一致）：
// qfm / KRSWrite / SolutionManager / gSandboxVarBindMtx 各回 {holderTid, count}。
//
// 为什么必须无锁：VEH 运行在**发生异常的那个线程**上，此时线程可能正持有
// 其中任意一把锁。若这里去 lock，就是自己等自己，整个进程立刻静默死掉
// （本项目已记录过同类事故："看门狗若也要拿锁，就会和被卡的线程一起堵死"）。
// 所以只读 SRW 簿记字段。
void SvcLockSnapForVeh(long& QId, long& QCnt, long& KId, long& KCnt,
	long& SId, long& SCnt, long& VId, long& VCnt)
{
	QId = -1; QCnt = 0; KId = -1; KCnt = 0;
	SId = -1; SCnt = 0; VId = -1; VCnt = 0;
	extern std::recursive_mutex SolutionManagerMutex;
	try { RecursiveMutexRawSnap(QuestionFlowMapMutex, QId, QCnt); } catch (...) {}
	try { RecursiveMutexRawSnap(KRSWriteMutex, KId, KCnt); } catch (...) {}
	try { RecursiveMutexRawSnap(SolutionManagerMutex, SId, SCnt); } catch (...) {}
	try { RecursiveMutexRawSnap(gSandboxVarBindMtx, VId, VCnt); } catch (...) {}
}

	// 看护读例：daemon 看护线程按死线程判定复位 busy。
	unsigned long SvcSandboxAllotWorkerTid() { return gSandboxAllotTid.load(); }
	bool SvcSandboxAllotBusyFlag() { return gSandboxAllotBusy.load(); }
	void SvcSandboxAllotBusyClear() { gSandboxAllotBusy.store(false); }

	// 看门狗救援：变量绑定互斥（节点线程/拆解路径可达）孤儿+中毒复位，
	// 与 QFM/KRSWrite/SolutionManagerMutex 同期七机制。
	bool SvcSandboxVarBindRescue()
	{
		bool H = RecursiveMutexRescuePoisoned(gSandboxVarBindMtx);
		H |= RecursiveMutexRescueOrphan(gSandboxVarBindMtx);
		return H;
	}

	// 元素树�?�归查元素：叶子与目�? ElementEqual 即�?�为"指明"—�??
	// 判定参数信息元素�?否出现在�?1(SL_FirstMap) 的节�? Domain/Range 树中
	// （仿 SolutionLanguageParameterDictionariesCalculateFirstAddress 的匹配�??义）�?
static bool ElementTreeHasElement(Element& Ele, Element& Aim)
{
	// �? RecursionSolutionLanguageParameterDictionariesCalculateFirst
	// Address 的叶�?义：Size==0 的元素是叶子，其 [1] �?参数标识�?
	// （Transform �?=名流，后=info 拷贝）；非叶子按子集递归�?
	if (Aim.KeySpace == nullptr || Aim.Size == 0) return false;
	if (Ele.Size == 0) {
		if (!ElementOrderSetTest(Ele, ElementOrderSet) ||
			GetEleOrderSize(Ele) < 2) return false;
		Element& Leaf = GetEleOrder(Ele, 1);
		if (Leaf.KeySpace == nullptr || Leaf.Size == 0) return false;
		if (Leaf.Size == Aim.Size &&
			memcmp(Leaf.KeySpace, Aim.KeySpace, Aim.Size) == 0) return true;
		bool Eq = false;
		try {
			Element Pair2, BoolE;
			NewOrderedPairFunction(EmptyElement, Pair2);
			NewBoolElementFunction(EmptyElement, BoolE);
			GetEleOrder(Pair2, 0) |= Leaf;
			GetEleOrder(Pair2, 1) |= Aim;
			ElementEqualFunction(Pair2, BoolE);
			Eq = GetBoolElement(BoolE);
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 1));
			ReleaseElementFunction(EmptyElement, Pair2);
			ReleaseElementFunction(EmptyElement, BoolE);
		}
		catch (...) { Eq = false; }
		return Eq;
	}
	if (ElementOrderSetTest(Ele, ElementOrderSet)) {
		for (unsigned int I = 0; I < GetEleOrderSize(Ele); I++) {
			if (ElementTreeHasElement(GetEleOrder(Ele, I), Aim)) return true;
		}
	}
	return false;
}

	// 常量初�?�化（按常量标准）：SL_MapParameter �? LoginOutState==Common
	// 且名�?�?�?1指明的参�? �? �? .pi 初�?�元�?(SLPD_Information)写进�?
	// �?境项 {ctxSI=ContextInformation, �?=参数名}，并�? {�?,ctxSI,键}
	// 追加�? gSandboxVarBind—�?�常量进入变量面板且随�??出统�?注销�?
	// Login 态仅由部署完成注册，不做其他处理�?
	static void InitSandboxCommonVarsInner(Element& Env, Element& SLM);

	// SEH 壳：Common 参数播种会做语境项 Login/Put，遇到坏槽/坏键时
	// 0xC0000005 不是 C++ 异常，register 的 catch(...) 捕不到，
	// 整个 task.register 以 [OPAV] 失败（CalcIntInit/CalcCompute 实证）。
	__declspec(noinline) static void InitSandboxCommonVarsGuarded(Element& Env, Element& SLM)
	{
		__try { InitSandboxCommonVarsInner(Env, SLM); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			SvcDiagF("[CVM] seh code=0x%08X\n", (unsigned int)GetExceptionCode());
			fflush(stderr);
		}
	}

	// 读一行参数字段的 SEH 探针（POD 结果，无 C++ 对象展开）。
	//
	// 为什么必须 __try：坏页的 `KeySpace` 非空但内部不能按 Element 解引用，
	// `GetEleOrderSize(E)` 触发的是**访问违例**（0xC0000005），不是 C++
	// 异常，`catch(...)` 接不到。实测本函数因此整段被外层 `[CVM] seh`
	// 放弃 —— 常量播种一次都没完成，`DbgRoutes` 在语境里始终为空，
	// `[RTD] bcr-in sz=0` 就是这么来的。
	// 坏页只让这一行判否，不再废掉整段初始化。
	struct CommonRowProbe {
		unsigned int St;
		unsigned int EN;
		bool Ok;
		bool Rsv;
		bool IsSI;
		char Nm[64];
	};

	// SEH 载体：**只做裸内存读取**，不构造/释放任何 Element，也不带 try。
	// `__try` 与 C++ 对象展开不能同帧（C2712/C2713），所以这里只填 POD。
	__declspec(noinline) static bool ReadCommonRowRaw(
		Element& OrderE, unsigned int Page, unsigned int I, unsigned int* Raw)
	{
		__try {
			Element& E = GetEleOrder(OrderE, I / Page);
			if (E.KeySpace == nullptr) return false;
			Raw[0] = (unsigned int)E.Size;
			Raw[1] = ElementOrderSetTest(E, ElementOrderSet) ? 1u : 0u;
			Raw[2] = ElementOrderSetTest(E, ElementOrderSet)
				? (unsigned int)GetEleOrderSize(E) : 0u;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	// 播种循环专用的 POD 探针：把"取行 + 读登录态 + 判 SI"一次做完。
	//
	// 播种循环里 `HasKey`/`IsLoginVar` 各取过一次 `Row`，循环体再取一次；
	// 三次取值之间没有任何一致性保证，中间任何一次落在坏页上就是
	// 访问违例（实测 `SeedSandboxLoginVarsInner+0x427`，紧接
	// `ServiceSandboxInspireStartFunction`）。这里让**循环体自己**在 SEH
	// 保护下重取一次并拿到全部判据，不再依赖前面两次的结果。
	struct SeedRowProbe {
		unsigned int St;
		unsigned int KeyLen;
		unsigned int KeyBytes;
		bool IsSI;
		bool Ok;
	};

	// 只做"定位行"，把 Row 指针交出去；取值本身在 SEH 内完成，
	// 调用方拿到指针后就不再触碰页层，避免坏页在保护外 AV。
	__declspec(noinline) static bool SeedRowLocate(
		Element& OrderE, unsigned int Page, unsigned int I, Element** OutRow)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		if (OutRow != nullptr) *OutRow = nullptr;
		__try {
			Element& E = GetEleOrder(OrderE, I / Page);
			if (E.KeySpace == nullptr) return false;
			if (!ElementOrderSetTest(E, ElementOrderSet)) return false;
			if (GetEleOrderSize(E) <= (I % Page) * SLPD_OrderSize) return false;
			Element& Row = GetEleOrder(E, (I % Page) * SLPD_OrderSize);
			if (Row.KeySpace == nullptr) return false;
			if (!ElementOrderSetTest(Row, ElementOrderSet)) return false;
			if (OutRow != nullptr) *OutRow = &Row;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	__declspec(noinline) static bool SeedRowRaw(
		Element& OrderE, unsigned int Page, unsigned int I, SeedRowProbe& Out)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationTypeName;
		__try {
			Element& E = GetEleOrder(OrderE, I / Page);
			if (E.KeySpace == nullptr) return false;
			if (!ElementOrderSetTest(E, ElementOrderSet)) return false;
			if (GetEleOrderSize(E) <= (I % Page) * SLPD_OrderSize) return false;
			Element& Row = GetEleOrder(E, (I % Page) * SLPD_OrderSize);
			if (Row.KeySpace == nullptr || !ElementOrderSetTest(Row, ElementOrderSet))
				return false;
			if (GetEleOrderSize(Row) <= SLPD_BaseInformation) return false;
			Element& StateE = GetEleOrder(Row, SLPD_LoginOutState);
			Out.St = (StateE.KeySpace != nullptr &&
				StateE.Size >= sizeof(unsigned int)) ? GetUIntElement(StateE) : 999;
			Element& BITypeE = GetEleOrder(Row, SLPD_BIType);
			Out.IsSI = (BITypeE.KeySpace != nullptr &&
				BITypeE.Size >= sizeof(unsigned int)) &&
				GetUIntElement(BITypeE) == SuperIndex_Type;
		Out.Ok = true;
		Out.Ok = true;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	__declspec(noinline) static bool ReadCommonRowProbeCall(
		Element& OrderE, unsigned int Page, unsigned int I, CommonRowProbe& Out)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationTypeName;
		unsigned int Raw[3] = { 0, 0, 0 };
		if (!ReadCommonRowRaw(OrderE, Page, I, Raw)) { if (SvcDiagOn() && I < 20) { fprintf(stderr, "[CVA] I=%u ret=A%c", I, 10); fflush(stderr); } return false; }
		if (Raw[1] == 0) { if (SvcDiagOn() && I < 20) { fprintf(stderr, "[CVA] I=%u ret=B%c", I, 10); fflush(stderr); } return false; }
		Out.EN = Raw[2];
		if (Out.EN <= (I % Page) * SLPD_OrderSize) return false;   // 行号必须落在页内
		Out.Nm[0] = 0;
		try {
			Element& E = GetEleOrder(OrderE, I / Page);
			Element& Row = GetEleOrder(E, (I % Page) * SLPD_OrderSize);
			if (Row.KeySpace == nullptr || Row.Size == 0) { if (SvcDiagOn() && I < 20) { fprintf(stderr, "[CVA] I=%u ret=C%c", I, 10); fflush(stderr); } return false; }
			if (GetEleOrderSize(Row) < SLPD_OrderSize) { if (SvcDiagOn() && I < 20) { fprintf(stderr, "[CVA] I=%u ret=D%c", I, 10); fflush(stderr); } return false; }
			Element& StateE = GetEleOrder(Row, SLPD_LoginOutState);
			Element& NameE = GetEleOrder(Row, SLPD_ParameterName);
			Element& BITypeE = GetEleOrder(Row, SLPD_BIType);
			Element& BaseE = GetEleOrder(Row, SLPD_BaseInformation);
			if (NameE.KeySpace != nullptr && NameE.Size > 0) {
				unsigned int NL = NameE.Size - 1 < 63 ? NameE.Size - 1 : 63;
				memcpy(Out.Nm, NameE.KeySpace, NL);
				Out.Nm[NL] = 0;
			}
			Out.St = (StateE.KeySpace != nullptr &&
				StateE.Size >= sizeof(unsigned int)) ? GetUIntElement(StateE) : 999;
			Out.IsSI = (BITypeE.KeySpace != nullptr &&
				BITypeE.Size >= sizeof(unsigned int)) &&
				GetUIntElement(BITypeE) == SuperIndex_Type;
			Out.Rsv = false;
			// `SuperIndexToUIntFunction` 直接解引用参数的 KeySpace；这一行如果
			// 没有 BaseInformation（空描述符，实测第 2 行起就是），它就是
			// nullptr+偏移。`catch(...)` 接不到访问违例，整个常量播种会因此
			// 被外层 [CVM] seh 放弃（[CVMI] 只打到 I=0/I=1、[CVM] enter 从不出现，
			// DbgRoutes 因而始终没被播种）。
			if (BaseE.KeySpace != nullptr && BaseE.Size > 0 && BaseE.Size <= sizeof(unsigned int)) {
				unsigned int KU = 0;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				try {
					SuperIndexToUIntFunction(BaseE, U);
					KU = GetUIntElement(U);
				}
				catch (...) { KU = 0; }
				ReleaseElementFunction(EmptyElement, U);
				Out.Rsv = KU == BootstrapInspireContext::DictionariesManagerSI ||
					KU == BootstrapInspireContext::KRSPDZSI ||
					KU == BootstrapInspireContext::AddressCreaterSI;
			}
		}
		catch (...) { return false; }
		if (SvcDiagOn() && I < 8) { fprintf(stderr, "[CVR] I=%u st=%u nm=\"%.24s\" rsv=%d si=%d en=%u%c", I, Out.St, Out.Nm, (int)Out.Rsv, (int)Out.IsSI, Out.EN, 10); fflush(stderr); }
		Out.Ok = true;
		return true;
	}

	static void InitSandboxCommonVarsInner(Element& Env, Element& SLM)
	{
		SvcDiagF("[CVM] top" "\n");
		if (SvcDiagOn()) {
			fprintf(stderr, "[CVMA] enter envsz=%u slmks=%d slmsz=%u%c",
				(unsigned)GetEleOrderSize(Env), SLM.KeySpace != nullptr ? 1 : 0,
				(unsigned)SLM.Size, 10);
			fflush(stderr);
		}
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationLoginoutTypeName;
		using namespace DomainInformationTypeName;

		Element& MP = GetEleOrder(SLM, SL_MapParameter);
		Element& PD = GetEleOrder(MP, SLPD_Parameter);
		if (SvcDiagOn()) {
			fprintf(stderr, "[CVM0] slmks=%p slmsz=%u mpks=%p mpsz=%u mpsz1=%u%c", (void*)SLM.KeySpace, (unsigned)SLM.Size, (void*)MP.KeySpace, (unsigned)MP.Size, MP.KeySpace!=nullptr ? (unsigned)GetEleOrderSize(MP) : 0u, 10);
			fprintf(stderr, "[CVMB] mpks=%d mpsz=%u pdks=%d pdsz=%u%c",
				MP.KeySpace != nullptr ? 1 : 0, (unsigned)MP.Size,
				PD.KeySpace != nullptr ? 1 : 0, (unsigned)PD.Size, 10);
			fflush(stderr);
		}
		// ★ 页槽健康度探测（**只降 End，不 return**）：
		// SL_MapParameter.Order 的某页可能是空序/叶子元素（KeySpace 非空但
		// GetEleOrderSize()==0）。此时 GetEleOrder(E, O+k) 会按 Element* 语义
		// 解引 KeySpace 取到脏偏移 -> AV（实测 [GV] av=addr=0x28 = 空基址+40 字节，
		// 40 = SLPD_OrderSize(7)*5+5，即第 5 槽 SLPD_Information；栈为
		// InitSandboxCommonVarsInner+0x53 / SeedSandboxLoginVarsInner+0x37
		// <- SvcAutoRegisterRouteKey <- ServiceSandboxInspireStart）。
		// 教训：此处**不能**直接 return —— 本函数参与部署期变量播种，提前返回会
		// 让后续流程拿到未初始化绑定而抛异常（实测 bend 从 69 掉到 20、
		// [FATAL] std::terminate、qfm 计数打成 -1）。
		// 正确做法：形状不良时把 End 归零，让下面已有的
		// "if (Page == 0 || End == 0) return;" 自然生效 —— 语义等价于
		// "没有可播种项"，但函数体前半段的正常副作用照旧完成。
		Element& MPOrdE = GetEleOrder(MP, SLPD_Order);
		// 先判缓冲再问形状：ElementOrderSetTest 自己就要解引用 KeySpace，
		// 对空元素调用它就是 nullptr+偏移（实测 [CVME] 之后立刻 [CVM] seh，
		// 每次 register 都发生，整段常量播种因此从未完成）。
		bool MPOrdOk = MPOrdE.KeySpace != nullptr &&
			ElementOrderSetTest(MPOrdE, ElementOrderSet);
		unsigned int MPOPages = MPOrdOk ? GetEleOrderSize(MPOrdE) : 0;
		unsigned int End = MPOrdOk
			? GetUIntElement(GetEleOrder(PD, SLPD_End)) : 0;
		unsigned int Page = MPOrdOk
			? GetUIntElement(GetEleOrder(PD, SLPD_PageSize)) : 0;
		if (Page == 0 || End == 0) return;
		// 页数上限：End/Page 超过实际页序长度即视为形状不良。
		// **只把 End 归零、不 return** —— 归零后本函数后段的所有循环
		// (for I < End) 自然不执行，等价于"没有可处理的项"，
		// 但函数体前半段的正常副作用（CtxSI 建立、gSandboxVarBind 读取等）
		// 照旧完成，不会让后续流程拿到未初始化绑定。
		if ((End + Page - 1) / Page > MPOPages) End = 0;
		if (SvcDiagOn()) {
			fprintf(stderr, "[CVMC] mpord=%d pages=%u end=%u page=%u%c",
				MPOrdOk ? 1 : 0, MPOPages, End, Page, 10);
			Element& OE_ = GetEleOrder(MP, SLPD_Order);
			unsigned int P0N_ = (unsigned)GetEleOrderSize(OE_);
			if (P0N_ > 0) {
				Element& PG_ = GetEleOrder(OE_, 0);
				unsigned int GN_ = (unsigned)GetEleOrderSize(PG_);
				fprintf(stderr, "[CVMP] pg0n=%u pgsz=%u%c", GN_, (unsigned)PG_.Size, 10);
				for (unsigned int R_ = 0; R_ < GN_ && R_ < 32; R_++) {
					Element& RW_ = GetEleOrder(PG_, R_);
					char NM_[48] = {0};
					if (RW_.KeySpace != nullptr && GetEleOrderSize(RW_) >= SLPD_OrderSize) {
						Element& NE_ = GetEleOrder(RW_, SLPD_ParameterName);
						if (NE_.KeySpace != nullptr && NE_.Size > 1) {
							unsigned int L_ = NE_.Size - 1 < 47 ? NE_.Size - 1 : 47;
							memcpy(NM_, NE_.KeySpace, L_);
						}
					}
					fprintf(stderr, "[CVMP]  r%u ks=%p sz=%u nm=\"%s\"%c", R_, (void*)RW_.KeySpace, (unsigned)RW_.Size, NM_, 10);
				}
			}
			fflush(stderr);
		}

		Element& EES = GetEleOrder(Env, Environment::EES);
		if (SvcDiagOn()) {
			fprintf(stderr, "[CVMD] eesks=%d eessz=%u%c",
				EES.KeySpace != nullptr ? 1 : 0, (unsigned)EES.Size, 10);
			fflush(stderr);
		}
		// 沙盒部署�?义：FillInspireContextDictionaries 把一切�??境重定向�?
		// �?发式固定�?�? 0xFF00—�?�常量�??境项同属该�??境�?�SI 元素形�??
		// 直接复用已部署绑定的 ctxSI（自�? UIntToSuperIndex 编码�?�?
		// �? SubEESSuperIndex 不等 �? 兜底建重复�??境�?�项落幻影槽）�??
		Element CtxSI;
		bool HaveCtx = false;
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr &&
				ElementOrderSetTest(*gSandboxVarBind, ElementOrderSet) &&
				GetEleOrderSize(*gSandboxVarBind) > 0 &&
				GetEleOrderSize(GetEleOrder(*gSandboxVarBind, 0)) >= 2 &&
				SuperIndexSetTest(GetEleOrder(
					GetEleOrder(*gSandboxVarBind, 0), 1), SuperIndexSet)) {
				// SuperIndex is NOT an Element tree: DeepCopyElement treats
				// Size==0 with non-null KeySpace as a leaf descriptor and reads
				// ((Element*)KeySpace)[0..1] -> AV at 0xFFFFFFFFFFFFFFFF
				// ([GV] InitSandboxCommonVarsInner+0x476 <-
				// ServiceSandboxTaskRegisterFunction, once per task.register).
				// A shallow top-buffer copy is the correct semantics here.
				CopyElementFunction(GetEleOrder(
					GetEleOrder(*gSandboxVarBind, 0), 1), CtxSI);
				HaveCtx = true;
			}
		}
		if (!HaveCtx) {
			Element CU;
			NewUIntElementFunction(EmptyElement, CU);
			GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(CU, CtxSI);
			ReleaseElementFunction(EmptyElement, CU);
		}

		// 判定：LoginOutState==Common 且参数名�?�?�?1指明
		// （沙�? CompileSolutionSLM 不做 Transform—�?�图树叶子是
		// 参数名流，按名在 SL_FirstMap 树里 ElementEqual �?描）�?
		if (SvcDiagOn()) {
			fprintf(stderr, "[CVME] ctxhave=%d ctxks=%d%c",
				HaveCtx ? 1 : 0, CtxSI.KeySpace != nullptr ? 1 : 0, 10);
			fflush(stderr);
		}
		// Fixed-context items (BSDM/Engine/ACM = SI 1/2/3) are bound by the
		// deploy phase (FillInspireContextDictionaries). Their "init" is the
		// key element itself, so seeding them as Common constants overwrites
		// the context body with raw key bytes (DbgInspireLoop.pi declares
		// BSDM/Engine/ACM exactly this way).
		auto IsReservedCtxKey = [&](Element& KeyE) -> bool {
			unsigned int KU = 0;
			try {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				if (KeyE.KeySpace != nullptr && KeyE.Size > 0) SuperIndexToUIntFunction(KeyE, U);
				KU = GetUIntElement(U);
				ReleaseElementFunction(EmptyElement, U);
			}
			catch (...) { return false; }
			return KU == BootstrapInspireContext::DictionariesManagerSI ||
				KU == BootstrapInspireContext::KRSPDZSI ||
				KU == BootstrapInspireContext::AddressCreaterSI;
		};

		auto IsCommonVar = [&](unsigned int I) -> bool {
			if (SvcDiagOn()) {
				fprintf(stderr, "[CVMI] I=%u end=%u page=%u mpks=%p mpordsz=%u mpordok=%d%c", I, End, Page,
					(void*)MP.KeySpace, (unsigned)GetEleOrderSize(MP), MPOrdOk ? 1 : 0, 10);
				fflush(stderr);
			}
			CommonRowProbe P;
			memset(&P, 0, sizeof(P));
			// `MP` 自身为空时 `GetEleOrder(MP, SLPD_Order)` 就是 nullptr+偏移，
			// 解引用即 AV；而这个 lambda 被播种循环逐行调用，一次 AV 会让
			// 整段常量播种被外层 [CVM] seh 放弃 —— DbgRoutes 因此始终为空，
			// 表现为 [RTD] bcr-in sz=0 / [RT] valid=0 / BuildKeyedSolution
			// 永不落定。直接复用外层已判过的 `MPOrdE`，不再重复取一次。
			if (MP.KeySpace == nullptr || MPOrdE.KeySpace == nullptr ||
				!MPOrdOk) {
				return false;
			}
			if (!ReadCommonRowProbeCall(MPOrdE, Page, I, P))
				return false;
			if (!P.Ok) return false;
			// 逐行判据指纹：addn=0 时必须能区分"状态不是 Common"与
			// "名字被前置图占用/保留键/被当 SI"。只打前若干行。
			{
				static unsigned int sRow = 0;
				// 先证明"我读的确实是页、页里确实是一行行"：
				// 打印第 0 页前 3 行的完整槽形状，否则 st=999 无从归因。
				static bool sShape = false;
				if (SvcDiagOn() && !sShape) {
					sShape = true;
					try {
						Element& OE3 = GetEleOrder(MP, SLPD_Order);
						unsigned int ON = GetEleOrderSize(OE3);
						fprintf(stderr, "[CVMS] ordn=%u rowsz=%u sizeofE=%u%c",
							ON, ON > 0 ? (unsigned)GetEleOrder(OE3, 0).Size : 0u,
							(unsigned)sizeof(Element), 10);
						for (unsigned int R = 0; R < ON && R < 2; R++) {
							Element& RW = GetEleOrder(OE3, R);
							unsigned int RN = ElementOrderSetTest(RW, ElementOrderSet)
								? GetEleOrderSize(RW) : 0;
							fprintf(stderr, "[CVMS] pg%u sz=%u n=%u%c", R,
								(unsigned)RW.Size, RN, 10);
							for (unsigned int C = 0; C < RN && C < 8; C++) {
								Element& CE = GetEleOrder(RW, C);
								char TX[48] = { 0 };
								if (CE.KeySpace != nullptr && CE.Size > 0) {
									unsigned int TL = CE.Size < 47 ? CE.Size : 47;
									memcpy(TX, CE.KeySpace, TL);
									for (unsigned int q = 0; q < TL; q++)
										if ((unsigned char)TX[q] < 32) TX[q] = '.';
									TX[TL] = 0;
								}
								fprintf(stderr, "[CVMS]   c%u sz=%u ks=%d n=%d txt=\"%s\"%c", C,
									(unsigned)CE.Size, CE.KeySpace != nullptr ? 1 : 0,
									ElementOrderSetTest(CE, ElementOrderSet) ? 1 : 0, TX, 10);
								// 若该槽是序，再下探一层：确认"页里放的是行"
								if (ElementOrderSetTest(CE, ElementOrderSet)) {
									unsigned int CN = GetEleOrderSize(CE);
									fprintf(stderr, "[CVMS]     -> ord n=%u%c", CN, 10);
									for (unsigned int D = 0; D < CN && D < 8; D++) {
										Element& DE = GetEleOrder(CE, D);
										char DX[32] = { 0 };
										if (DE.KeySpace != nullptr && DE.Size > 0) {
											unsigned int DL = DE.Size < 31 ? DE.Size : 31;
											memcpy(DX, DE.KeySpace, DL);
											for (unsigned int q = 0; q < DL; q++)
												if ((unsigned char)DX[q] < 32) DX[q] = '.';
											DX[DL] = 0;
										}
										fprintf(stderr, "[CVMS]       d%u sz=%u ks=%d txt=\"%s\"%c",
											D, (unsigned)DE.Size, DE.KeySpace != nullptr ? 1 : 0, DX, 10);
									}
								}
							}
						}
					}
					catch (...) {}
					fflush(stderr);
				}
				// 只关心路由表这一行：它直接决定 DbgRoutes 能否被播种。
			if (P.Nm[0] != 0 && (strstr(P.Nm, "DbgRoutes") != nullptr || I == 3)) {
					fprintf(stderr,
						"[CVMR] i=%u st=%u nm=\"%.32s\" en=%u rsv=%d si=%d%c",
						I, P.St, P.Nm, P.EN, (int)P.Rsv, (int)P.IsSI, 10);
					fflush(stderr);
				}
			}
			// 常量判定：状态 Common 且未被前置流图指明（名字不在 SL_FirstMap 规格树）。
			// 不限类型：UInt/Bool 常量输入同样需要物化（数学案例的操作数即 UInt 常量）。
			// SuperIndex-keyed Common is left unseeded: planting the raw SI
			// bytes as item value shadows dict resolution (ServiceOrderItem
			// requires Size==4 UInt index; a 3-byte SI yields UINT_MAX no-op).
			return P.St == Common_Type && P.Nm[0] != 0 && !P.Rsv && !P.IsSI;
		};
		unsigned int AddN = 0;
		for (unsigned int I = 0; I < End; I++) {
			if (IsCommonVar(I)) AddN++;
		}
		fprintf(stderr, "[CVM] enter end=%u page=%u addn=%u%c", End, Page, AddN, 10);
		fflush(stderr);
		if (AddN == 0) {
			ReleaseElementFunction(EmptyElement, CtxSI);
			return;
		}
		Element Added, UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = AddN;
		UIntNewElementOrderFunction(UIntE, Added);
		ReleaseElementFunction(EmptyElement, UIntE);
		AddN = 0;
		for (unsigned int I = 0; I < End; I++) {
			if (!IsCommonVar(I)) continue;
			fprintf(stderr, "[CVM] seed i=%u%c", I, 10); fflush(stderr);
			Element& E = GetEleOrder(GetEleOrder(MP, SLPD_Order), I / Page);
			Element& Row = GetEleOrder(E, (I % Page) * SLPD_OrderSize);
			Element& NameE = GetEleOrder(Row, SLPD_ParameterName);
			// 规范�?/初�?? = SLPD_BaseInformation：沙�? CompileSolutionSLM
			// 不做 NormalInformation，SLPD_Information 槽恒空�?��?�初�?
			// 字面量在 BaseInformation（SI 形�?�，�? Login 项键同族）�??
			// BaseInformation is an SI-shaped leaf, not an Element tree --
			// DeepCopyElement would read ((Element*)KeySpace)[0..1] and take
			// an AV at 0xFFFFFFFFFFFFFFFF (same class as the CtxSI fix
			// above; [GV] InitSandboxCommonVarsInner+0x4d6).
			Element InfoC;
			CopyElementFunction(GetEleOrder(Row, SLPD_BaseInformation), InfoC);
			Element& InfoE = InfoC;
			std::string Nm;
			if (NameE.KeySpace != nullptr && NameE.Size > 0) {
				Nm.assign(NameE.KeySpace,
					NameE.KeySpace[NameE.Size - 1] == 0 ? NameE.Size - 1 : NameE.Size);
			}
			// 常量处理：仿 SolutionLoginOut —�?? �? Login 建项
			// （�??境缺失则�? SubEES 后重试），项�?=初�?�元素自�?�?
			// 幂等：上�?注册的�??境项�?能仍�?（安全�??出不摘项）�?��??
			// �? Read 探测，存在则跳过 Login 避免重�?�登录异常�??
			bool Logged = false;
			try {
				Element PD0, PU0, PV;
				NewUIntElementFunction(EmptyElement, PU0);
				GetUIntElement(PU0) = 3;
				UIntNewElementOrderFunction(PU0, PD0);
				ReleaseElementFunction(EmptyElement, PU0);
				GetEleOrder(PD0, 0) |= CtxSI;
				GetEleOrder(PD0, 1) |= InfoE;
				GetEleOrder(PD0, 2) |= EES;
				try {
					Logged = ReadElementEnvironmentSearcherFunction(PD0, PV) &&
						PV.KeySpace != nullptr;
				}
				catch (...) { Logged = false; }
				ZeroElementFunction(EmptyElement, PV);
				ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 2));
				ReleaseElementFunction(EmptyElement, PD0);
			}
			catch (...) { Logged = false; }
			if (!Logged) try {
				Element Pair3;
				NewOrderedPairFunction(EmptyElement, Pair3);
				GetEleOrder(Pair3, 0) |= CtxSI;
				GetEleOrder(Pair3, 1) |= InfoE;
				Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				if (!Logged) {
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
					GetEleOrder(LoginOrd, SubEESSuperIndex) |= CtxSI;
					GetEleOrder(LoginOrd, SubEESEle) &= SubEle;
					LoginSuperIndexSubEESMapSetFunction(EmptyElement,
						GetEleOrder(LoginOrd, SubEESMap));
					LoginSubEESEESFunction(LoginOrd, EES);
					ZeroElementFunction(EmptyElement,
						GetEleOrder(LoginOrd, SubEESSuperIndex));
					ReleaseElementFunction(EmptyElement, LoginOrd);
					ReleaseElementFunction(EmptyElement, UIntEl);
					Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				}
				if (Logged) {
					try { SortElementEnvironmentSearcherFunction(EmptyElement, EES); }
					catch (...) {}
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 1));
				ReleaseElementFunction(EmptyElement, Pair3);
			}
			catch (...) { Logged = false; }
			if (Logged) { SvcDiagF("[CVM] exists nm=%.64s" "%s", Nm.c_str(), "\n"); }
			fflush(stderr);
			if (!Logged) {
				SvcDiagF("[CVM] loginfail nm=%.64s" "%s", Nm.c_str(), "\n");
				ReleaseElementFunction(EmptyElement, InfoC);
				continue;
			}
			// 初�?�：项键元素�?�?（�?�即�?存储，同 Login DoInit �?义）�?
			try {
				Element PutDom, PU;
				NewUIntElementFunction(EmptyElement, PU);
				GetUIntElement(PU) = 3;
				UIntNewElementOrderFunction(PU, PutDom);
				ReleaseElementFunction(EmptyElement, PU);
				GetEleOrder(PutDom, 0) |= CtxSI;
				GetEleOrder(PutDom, 1) |= InfoE;
				bool HasNamedOverride = false;
				unsigned int OverrideVal = 0;
				if (!Nm.empty()) {
					std::lock_guard<std::mutex> NL(gDbgSimMtx);
					auto NIt = gSandboxPendingNamedArgs.find(Nm);
					if (NIt != gSandboxPendingNamedArgs.end()) {
						HasNamedOverride = true;
						OverrideVal = NIt->second;
					}
				}
				if (HasNamedOverride) {
					if (InfoE.Size == sizeof(bool)) {
						NewBoolElementFunction(EmptyElement, GetEleOrder(PutDom, 2));
						GetBoolElement(GetEleOrder(PutDom, 2)) = (OverrideVal != 0);
					}
					else {
						NewUIntElementFunction(EmptyElement, GetEleOrder(PutDom, 2));
						GetUIntElement(GetEleOrder(PutDom, 2)) = OverrideVal;
					}
				}
				else {
					CopyElementFunction(InfoE, GetEleOrder(PutDom, 2));
				}
				PutElementEnvironmentSearcherFunction(PutDom, EES);
				{
					Element PB;
					bool POk = false;
					try { POk = DbgFetchBSDM(Env, PB); } catch (...) { POk = false; }
					char KB[40]; unsigned int KP = 0;
					Element& KE = GetEleOrder(PutDom, 1);
					if (KE.KeySpace != nullptr)
						for (unsigned int bi = 0; bi < KE.Size && bi < 8; bi++)
							KP += (unsigned int)sprintf_s(KB + KP,
								sizeof(KB) - KP, "%02X", (unsigned char)KE.KeySpace[bi]);
					KB[KP] = 0;
					SvcDiagF("[CVM] nm=%s ksz=%u k=%s bsdm=%u%c", Nm.c_str(),
						KE.KeySpace != nullptr ? KE.Size : 0u, KB,
						POk ? GetEleOrderSize(PB) : 999u, 10);
					fflush(stderr);
					ZeroElementFunction(EmptyElement, PB);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
				ReleaseElementFunction(EmptyElement, PutDom);
			}
			catch (...) {}
			{
				Element RD, RU2, RVE;
				NewUIntElementFunction(EmptyElement, RU2);
				GetUIntElement(RU2) = 3;
				UIntNewElementOrderFunction(RU2, RD);
				ReleaseElementFunction(EmptyElement, RU2);
				GetEleOrder(RD, 0) |= CtxSI;
				GetEleOrder(RD, 1) |= InfoE;
				GetEleOrder(RD, 2) |= EES;
				bool RdOk = false; unsigned int RdSz = 0;
				try {
					RdOk = ReadElementEnvironmentSearcherFunction(RD, RVE) &&
						RVE.KeySpace != nullptr;
					RdSz = RVE.Size;
				}
				catch (...) { RdOk = false; }
				ZeroElementFunction(EmptyElement, RVE);
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 2));
				ReleaseElementFunction(EmptyElement, RD);
			}
			// 追加绑定记录 {�?,ctxSI,项键=Info元素} —�?? 变量面板与�??出注�?共用�?
			Element Rec3, RU, ModeE;
			NewUIntElementFunction(EmptyElement, RU);
			GetUIntElement(RU) = 4;
			UIntNewElementOrderFunction(RU, Rec3);
			ReleaseElementFunction(EmptyElement, RU);
			CopyElementFunction(NameE, GetEleOrder(Rec3, 0));
			CopyElementFunction(CtxSI, GetEleOrder(Rec3, 1));
			CopyElementFunction(InfoE, GetEleOrder(Rec3, 2));
			NewUIntElementFunction(EmptyElement, ModeE);
			GetUIntElement(ModeE) = Common_Type;
			GetEleOrder(Rec3, 3) &= ModeE;
			GetEleOrder(Added, AddN) &= Rec3;
			ReleaseElementFunction(EmptyElement, Rec3);
			ReleaseElementFunction(EmptyElement, InfoC);
			AddN++;
		}
		ReleaseElementFunction(EmptyElement, CtxSI);
		if (AddN == 0) { ReleaseElementFunction(EmptyElement, Added); return; }

		// 并入 gSandboxVarBind：新�? N+M 逐槽接�?��??
		std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
		Element NewBind, UB;
		NewUIntElementFunction(EmptyElement, UB);
		unsigned int OldN = (gSandboxVarBind != nullptr &&
			ElementOrderSetTest(*gSandboxVarBind, ElementOrderSet))
			? GetEleOrderSize(*gSandboxVarBind) : 0;
		GetUIntElement(UB) = OldN + AddN;
		UIntNewElementOrderFunction(UB, NewBind);
		ReleaseElementFunction(EmptyElement, UB);
		for (unsigned int I = 0; I < OldN; I++) {
			GetEleOrder(NewBind, I) &= GetEleOrder(*gSandboxVarBind, I);
		}
		for (unsigned int I = 0; I < AddN; I++) {
			GetEleOrder(NewBind, OldN + I) &= GetEleOrder(Added, I);
		}
		if (gSandboxVarBind != nullptr) { delete gSandboxVarBind; gSandboxVarBind = nullptr; }
		gSandboxVarBind = new Element();
		*gSandboxVarBind &= NewBind;
		ReleaseElementFunction(EmptyElement, NewBind);
		ReleaseElementFunction(EmptyElement, Added);
	}

	// Login 态参数的注册�?收集（{ctxSI, 键}×N）�?�Login 变量的基�?
	// 信息仅用作生成注册用�?名�?��?�部署时 SolutionLoginOut 会把字面
	// �? Put 成项内�?�（内核�?义，�? SuperIndex/字面量输入�?�取），
	// 沙盒调试�?"Login 不初始化"标准在初始化�?后清空项内�?�，
	// �?注册保持不变�?
	static Element* gSandboxLoginKeys = nullptr;
	static void CollectSandboxLoginKeys(Element& Env, Element& SLM)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationLoginoutTypeName;

		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxLoginKeys != nullptr) { delete gSandboxLoginKeys; gSandboxLoginKeys = nullptr; }
		}

		Element& MP = GetEleOrder(SLM, SL_MapParameter);
		Element& PD = GetEleOrder(MP, SLPD_Parameter);
		// ★ 页槽健康度探测（**只降 End，不 return**）：
		// SL_MapParameter.Order 的某页可能是空序/叶子元素（KeySpace 非空但
		// GetEleOrderSize()==0）。此时 GetEleOrder(E, O+k) 会按 Element* 语义
		// 解引 KeySpace 取到脏偏移 -> AV（实测 [GV] av=addr=0x28 = 空基址+40 字节，
		// 40 = SLPD_OrderSize(7)*5+5，即第 5 槽 SLPD_Information；栈为
		// InitSandboxCommonVarsInner+0x53 / SeedSandboxLoginVarsInner+0x37
		// <- SvcAutoRegisterRouteKey <- ServiceSandboxInspireStart）。
		// 教训：此处**不能**直接 return —— 本函数参与部署期变量播种，提前返回会
		// 让后续流程拿到未初始化绑定而抛异常（实测 bend 从 69 掉到 20、
		// [FATAL] std::terminate、qfm 计数打成 -1）。
		// 正确做法：形状不良时把 End 归零，让下面已有的
		// "if (Page == 0 || End == 0) return;" 自然生效 —— 语义等价于
		// "没有可播种项"，但函数体前半段的正常副作用照旧完成。
		Element& MPOrdE = GetEleOrder(MP, SLPD_Order);
		// 先判缓冲再问形状：ElementOrderSetTest 自己就要解引用 KeySpace，
		// 对空元素调用它就是 nullptr+偏移（实测 [CVME] 之后立刻 [CVM] seh，
		// 每次 register 都发生，整段常量播种因此从未完成）。
		bool MPOrdOk = MPOrdE.KeySpace != nullptr &&
			ElementOrderSetTest(MPOrdE, ElementOrderSet);
		unsigned int MPOPages = MPOrdOk ? GetEleOrderSize(MPOrdE) : 0;
		unsigned int End = MPOrdOk
			? GetUIntElement(GetEleOrder(PD, SLPD_End)) : 0;
		unsigned int Page = MPOrdOk
			? GetUIntElement(GetEleOrder(PD, SLPD_PageSize)) : 0;
		if (Page == 0 || End == 0) return;
		// 页数上限：End/Page 超过实际页序长度即视为形状不良。
		// **只把 End 归零、不 return** —— 归零后本函数后段的所有循环
		// (for I < End) 自然不执行，等价于"没有可处理的项"，
		// 但函数体前半段的正常副作用（CtxSI 建立、gSandboxVarBind 读取等）
		// 照旧完成，不会让后续流程拿到未初始化绑定。
		if ((End + Page - 1) / Page > MPOPages) End = 0;

		// ctxSI �? InitSandboxCommonVars 同解析：复用已部署绑定�??
		Element CtxSI;
		bool HaveCtx = false;
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr &&
				ElementOrderSetTest(*gSandboxVarBind, ElementOrderSet) &&
				GetEleOrderSize(*gSandboxVarBind) > 0 &&
				GetEleOrderSize(GetEleOrder(*gSandboxVarBind, 0)) >= 2 &&
				SuperIndexSetTest(GetEleOrder(
					GetEleOrder(*gSandboxVarBind, 0), 1), SuperIndexSet)) {
				CopyElementFunction(GetEleOrder(
					GetEleOrder(*gSandboxVarBind, 0), 1), CtxSI);
				HaveCtx = true;
			}
		}
		if (!HaveCtx) {
			Element CU;
			NewUIntElementFunction(EmptyElement, CU);
			GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(CU, CtxSI);
			ReleaseElementFunction(EmptyElement, CU);
		}

		auto IsLoginVar = [&](unsigned int I) -> bool {
			// 页 -> 行 -> 字段 是**三层**：页里的元素是"整行"（7 槽的序），
			// 不是扁平槽数组。旧写法 `(I%Page)*SLPD_OrderSize + 字段` 把行号
			// 乘 7 当槽下标，除 I%Page==0 外全部落空，字段恒为空。
			// 走与循环体同一个 SEH 载体：`GetEleOrderSize(E) > I%Page` 只说明
			// 索引不越界，**不保证取到的行可解引用**——坏页会给出看似合理的
			// 计数，随后 `Row` 为空，读 `[Row+0x48]` 即 AV
			// （反汇编 140093507: mov rax,[rdx+48h]，rdx==0）。
			SeedRowProbe IProbe;
			memset(&IProbe, 0, sizeof(IProbe));
			if (!SeedRowRaw(GetEleOrder(MP, SLPD_Order), Page, I, IProbe)) return false;
			return IProbe.Ok && IProbe.St == Login_Type;
		};
		// 计数必须"预分配 == 实写"。`Keys` 是定长序，槽位按这个数一次分配，
		// 循环里若再 `continue` 跳过某一行（例如键为空），就会留下空槽——
		// 空槽被下游 `|=`/释放时表现为 `operator delete[]` 上的 AV
		// （实测帧 #0 rva=CD354 = ??_V@YAXPEAX_K@Z）。
		// 所以这里先按"真正能登记"的条件计数，而不是只按状态位。
		auto HasKey = [&](unsigned int I) -> bool {
			// 同 IsLoginVar：页计数合理不等于行可解引用，必须走 SEH 载体。
			Element* RowP = nullptr;
			if (!SeedRowLocate(GetEleOrder(MP, SLPD_Order), Page, I, &RowP))
				return false;
			if (RowP == nullptr) return false;
			try {
				Element& InfoE = GetEleOrder(*RowP, SLPD_Information);
				Element& BaseE = GetEleOrder(*RowP, SLPD_BaseInformation);
				Element& KeyE = (InfoE.KeySpace != nullptr && InfoE.Size > 0)
					? InfoE : BaseE;
				return KeyE.KeySpace != nullptr && KeyE.Size > 0;
			}
			catch (...) { return false; }
		};
		unsigned int AddN = 0;
		for (unsigned int I = 0; I < End; I++) {
			if (IsLoginVar(I) && HasKey(I)) AddN++;
		}
		if (AddN == 0) { ReleaseElementFunction(EmptyElement, CtxSI); return; }

		Element Keys, UK;
		NewUIntElementFunction(EmptyElement, UK);
		GetUIntElement(UK) = AddN;
		UIntNewElementOrderFunction(UK, Keys);
		ReleaseElementFunction(EmptyElement, UK);
		AddN = 0;
		for (unsigned int I = 0; I < End; I++) {
			if (!IsLoginVar(I) || !HasKey(I)) continue;
			Element& E = GetEleOrder(GetEleOrder(MP, SLPD_Order), I / Page);
			Element& Row = GetEleOrder(E, (I % Page) * SLPD_OrderSize);
			// �? = 登录对同款：SLPD_Information（部署期 NormalInformation
			// 已�?�范化），空则回�? SLPD_BaseInformation�?
			Element& InfoE = GetEleOrder(Row, SLPD_Information);
			Element& BaseE = GetEleOrder(Row, SLPD_BaseInformation);
			Element& KeyE = (InfoE.KeySpace != nullptr && InfoE.Size > 0)
				? InfoE : BaseE;
			// 空键不能登记进 gSandboxLoginKeys。
			//
			// 反汇编实证：崩溃指令是
			//   14009274A  mov rcx,[rsi+8]   ; 取 KeySpace
			//   14009274E  mov eax,[rcx]     ; rcx==0 -> AV
			// 栈 SeedSandboxLoginVarsInner+0x1FE <- InitSandboxCommonVarsInner，
			// 即本函数登记之后、ClearSandboxLoginValues 回来再解引用那份键。
			// KeyE 为空时 CopyElementFunction 会把"空描述符"搬进 RecK，
			// 下游拿它就是解引用 nullptr。
			// 结构侧已确认合法（SLM 7 槽、页 2×112 槽、End=25/Page=16），
			// 所以这不是容量越界，而是"个别键本身为空"。
			if (KeyE.KeySpace == nullptr || KeyE.Size == 0) continue;
			if (KeyE.Size <= sizeof(unsigned int)) {
				unsigned int RsvKU = 0;
				try {
					Element RU0;
					NewUIntElementFunction(EmptyElement, RU0);
					SuperIndexToUIntFunction(KeyE, RU0);
					RsvKU = GetUIntElement(RU0);
					ReleaseElementFunction(EmptyElement, RU0);
				}
				catch (...) { RsvKU = 0; }
				if (RsvKU == BootstrapInspireContext::DictionariesManagerSI ||
					RsvKU == BootstrapInspireContext::KRSPDZSI ||
					RsvKU == BootstrapInspireContext::AddressCreaterSI) {
					continue;
				}
			}
			Element RecK, RK;
			NewUIntElementFunction(EmptyElement, RK);
			GetUIntElement(RK) = 2;
			UIntNewElementOrderFunction(RK, RecK);
			ReleaseElementFunction(EmptyElement, RK);
			CopyElementFunction(CtxSI, GetEleOrder(RecK, 0));
			CopyElementFunction(KeyE, GetEleOrder(RecK, 1));
			GetEleOrder(Keys, AddN) &= RecK;
			AddN++;
		}
		ReleaseElementFunction(EmptyElement, CtxSI);
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			gSandboxLoginKeys = new Element();
			*gSandboxLoginKeys &= Keys;
		}
	}

	// å¸¸éå¤å®çéå¥ï¼Login æåæ°ä¸æ¯å¸¸éââ
	// é¨ç½²æ SolutionLoginOut ä¼æ .pi å­é¢å¼ Put è¿è¯­å¢é¡¹ï¼
	// è°è¯è§å¾éè¿äºæ§½ä½åºæ¾ç¤ºä¸ºâæªåå§åâï¼åªä¿çæ³¨åï¼ã
	// æ³¨æï¼åªæ¸é¤æ§½åå¼ï¼é¡¹æ¬èº«ä»ç¶æ³¨åï¼Occupy å½ä¸­ä¸åå½±ï¼ã
	static void ClearSandboxLoginValues(Element& Env)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		Element Keys;
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxLoginKeys == nullptr ||
				!ElementOrderSetTest(*gSandboxLoginKeys, ElementOrderSet) ||
				GetEleOrderSize(*gSandboxLoginKeys) == 0) return;
			Keys &= *gSandboxLoginKeys;
		}
		Element& EES = GetEleOrder(Env, Environment::EES);
		unsigned int N = GetEleOrderSize(Keys);
		for (unsigned int I = 0; I < N; I++) {
			Element& Rec = GetEleOrder(Keys, I);
			// 形状守卫：`Keys` 是定长序，写入侧跳过某些行时会留空槽。
			// 空槽的 KeySpace 为 null，`GetEleOrderSize(Rec)` 会展开成
			// `[Rec+8]` 再解引用 -> AV 0x8（实测
			// ClearSandboxLoginValues+0x1F1 <- InitSandboxCommonVarsInner+0xE7D）。
			// 先只比描述符，确认是序再进去取槽。
			if (Rec.KeySpace == nullptr) continue;
			if (!ElementOrderSetTest(Rec, ElementOrderSet)) continue;
			if (GetEleOrderSize(Rec) < 2) continue;
			// 读取侧同样挡空键：`gSandboxLoginKeys` 是跨代数保留的静态绑定，
			// 早期版本（本次修复前）可能已经登记过空键；只修写入侧的话，
			// 旧条目仍会在下一次 Clear 时把它搬进 Put3 -> AV。
			if (GetEleOrder(Rec, 0).KeySpace == nullptr ||
				GetEleOrder(Rec, 1).KeySpace == nullptr) continue;
			Element Put3, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, Put3);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Put3, 0) |= GetEleOrder(Rec, 0);
			GetEleOrder(Put3, 1) |= GetEleOrder(Rec, 1);
			// ç©ºåç´ å¼ï¼ååç©ºæ§½ä½ï¼é¡¹ä»å¨ï¼å¼ä¸ºç©ºï¼
			NewOrderedPairFunction(EmptyElement, GetEleOrder(Put3, 2));
			try { PutElementEnvironmentSearcherFunction(Put3, EES); }
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 2));
			ReleaseElementFunction(EmptyElement, Put3);
		}
		ReleaseElementFunction(EmptyElement, Keys);
	}

	// sandbox.exit：�??出调试�?��?�拆解驻留引�? + 注销全部注册�?境项 +
	// 清绑�?/初�?�快照；下�?�调试重新部署注册�??
	// Domain = {Environment}；Range = {code}�?1=已注�?）�??
	// Login 槽重播种：上一代链尾释放节点（ReleaseElement）把共享语境
	// 项清成空元素后，下一代 PD 构造的叶 Read 命中空值即 empty-get
	// 抛出、节点永久驻 tractable（MathCase_UIntAdd 二代实证）。注册时：
	// 1) 项缺失→Login 补建；2) 项值为空→回填 .pi 字面量占位（键即值
	//    自指语义，同部署期 SolutionLoginOut 的 Put）；3) 占用标志
	//    复位——上一代签出未还的项不清标志会让下一代 Occupy 恒失败。
	// 非空项不动：存活值/上代结果原样保留，不做"重置"。
	static void SeedSandboxLoginVarsInner(Element& Env, Element& SLM)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationLoginoutTypeName;
		using namespace DomainInformationTypeName;

		Element& MP = GetEleOrder(SLM, SL_MapParameter);
		Element& PD = GetEleOrder(MP, SLPD_Parameter);
		// ★ 页槽健康度探测（**只降 End，不 return**）：
		// SL_MapParameter.Order 的某页可能是空序/叶子元素（KeySpace 非空但
		// GetEleOrderSize()==0）。此时 GetEleOrder(E, O+k) 会按 Element* 语义
		// 解引 KeySpace 取到脏偏移 -> AV（实测 [GV] av=addr=0x28 = 空基址+40 字节，
		// 40 = SLPD_OrderSize(7)*5+5，即第 5 槽 SLPD_Information；栈为
		// InitSandboxCommonVarsInner+0x53 / SeedSandboxLoginVarsInner+0x37
		// <- SvcAutoRegisterRouteKey <- ServiceSandboxInspireStart）。
		// 教训：此处**不能**直接 return —— 本函数参与部署期变量播种，提前返回会
		// 让后续流程拿到未初始化绑定而抛异常（实测 bend 从 69 掉到 20、
		// [FATAL] std::terminate、qfm 计数打成 -1）。
		// 正确做法：形状不良时把 End 归零，让下面已有的
		// "if (Page == 0 || End == 0) return;" 自然生效 —— 语义等价于
		// "没有可播种项"，但函数体前半段的正常副作用照旧完成。
		Element& MPOrdE = GetEleOrder(MP, SLPD_Order);
		// 先判缓冲再问形状：ElementOrderSetTest 自己就要解引用 KeySpace，
		// 对空元素调用它就是 nullptr+偏移（实测 [CVME] 之后立刻 [CVM] seh，
		// 每次 register 都发生，整段常量播种因此从未完成）。
		bool MPOrdOk = MPOrdE.KeySpace != nullptr &&
			ElementOrderSetTest(MPOrdE, ElementOrderSet);
		unsigned int MPOPages = MPOrdOk ? GetEleOrderSize(MPOrdE) : 0;
		unsigned int End = MPOrdOk
			? GetUIntElement(GetEleOrder(PD, SLPD_End)) : 0;
		unsigned int Page = MPOrdOk
			? GetUIntElement(GetEleOrder(PD, SLPD_PageSize)) : 0;
		fprintf(stderr, "[LVSB] ok=%d pages=%u end=%u page=%u pdn=%u%c",
			MPOrdOk ? 1 : 0, MPOPages, End, Page,
			ElementOrderSetTest(PD, ElementOrderSet) ? GetEleOrderSize(PD) : 0u, 10);
		fflush(stderr);
		{
			Element& OE = GetEleOrder(MP, SLPD_Order);
			bool OEok = ElementOrderSetTest(OE, ElementOrderSet);
			unsigned int OEn = 0;
			try { OEn = OEok ? GetEleOrderSize(OE) : 0; } catch (...) { OEn = 0; }
			fprintf(stderr, "[LVSC] ordoks=%d ordn=%u ordksz=%d need=%u%c",
				OEok ? 1 : 0, OEn, OE.KeySpace != nullptr ? 1 : 0,
				Page ? ((End + Page - 1) / Page) : 0u, 10);
			fflush(stderr);
			for (unsigned int Z = 0; Z < OEn && Z < 4; Z++) {
				Element& Pg = GetEleOrder(OE, Z);
				bool Pk = ElementOrderSetTest(Pg, ElementOrderSet);
				unsigned int Pn = 0;
				try { Pn = Pk ? GetEleOrderSize(Pg) : 0; } catch (...) { Pn = 0; }
				fprintf(stderr, "[LVSC]  pg[%u] ks=%d sz=%u ord=%d n=%u%c", Z,
					Pg.KeySpace != nullptr ? 1 : 0, (unsigned)Pg.Size, Pk ? 1 : 0, Pn, 10);
				fflush(stderr);
			}
		}
		if (Page == 0 || End == 0) return;
		// 页数上限：End/Page 超过实际页序长度即视为形状不良。
		// **只把 End 归零、不 return** —— 归零后本函数后段的所有循环
		// (for I < End) 自然不执行，等价于"没有可处理的项"，
		// 但函数体前半段的正常副作用（CtxSI 建立、gSandboxVarBind 读取等）
		// 照旧完成，不会让后续流程拿到未初始化绑定。
		if ((End + Page - 1) / Page > MPOPages) End = 0;

		Element& EES = GetEleOrder(Env, Environment::EES);
		Element CtxSI;
		bool HaveCtx = false;
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr &&
				ElementOrderSetTest(*gSandboxVarBind, ElementOrderSet) &&
				GetEleOrderSize(*gSandboxVarBind) > 0 &&
				GetEleOrderSize(GetEleOrder(*gSandboxVarBind, 0)) >= 2 &&
				SuperIndexSetTest(GetEleOrder(
					GetEleOrder(*gSandboxVarBind, 0), 1), SuperIndexSet)) {
				CopyElementFunction(GetEleOrder(
					GetEleOrder(*gSandboxVarBind, 0), 1), CtxSI);
				HaveCtx = true;
			}
		}
		if (!HaveCtx) {
			Element CU;
			NewUIntElementFunction(EmptyElement, CU);
			GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
			UIntToSuperIndexFunction(CU, CtxSI);
			ReleaseElementFunction(EmptyElement, CU);
		}

		for (unsigned int I = 0; I < End; I++) {
			// 页形状守卫：下面按 `(I % Page) * SLPD_OrderSize + 字段` 取槽，
			// 页序长度不足时 `GetEleOrder` 越界抛异常。原防护只比了
			// "End/Page 不超页数"，没比**单页槽数**——实测每轮抛 236 次
			// `[GV] av=addr=0`（栈 `SeedSandboxLoginVarsInner+0x205`
			// <- `InitSandboxCommonVarsInner`），异常展开本身就吃掉十几秒，
			// 表现为"每轮 16s 什么都没推进"。
			// 这里要求页序足够容纳至少一整行才继续，否则这一页整体跳过。
			// 行号必须落在页内（页里放的是"整行"，不是扁平槽数组）
			// 循环体自己在 SEH 保护下重取行与判据：前两次（IsLoginVar/HasKey）
			// 的取值不能当作本体的安全保证，实测这里会 AV。
			SeedRowProbe SP;
			memset(&SP, 0, sizeof(SP));
			if (!SeedRowRaw(GetEleOrder(MP, SLPD_Order), Page, I, SP)) continue;
			if (!SP.Ok || SP.St != Login_Type || SP.IsSI) continue;
			// 本体的 Row/KeyE 必须在同一层 SEH 保护下再取一次：
			// `GetEleOrder` 返回引用，坏页在绑定那一刻就 AV，
			// 而上面的 SeedRowRaw 保护的是它自己那一帧。
			Element* RowP = nullptr;
			if (!SeedRowLocate(GetEleOrder(MP, SLPD_Order), Page, I, &RowP)) continue;
			if (RowP == nullptr) continue;
			Element& Row = *RowP;
			Element& NameE = GetEleOrder(Row, SLPD_ParameterName);
			Element& BITypeE = GetEleOrder(Row, SLPD_BIType);
			Element& InfoE = GetEleOrder(Row, SLPD_Information);
			Element& BaseE = GetEleOrder(Row, SLPD_BaseInformation);
			Element& KeyE = (InfoE.KeySpace != nullptr && InfoE.Size > 0)
				? InfoE : BaseE;
			if (KeyE.KeySpace == nullptr || KeyE.Size == 0) continue;
			// 严禁触碰 0xFF00 保留机件项（1=BSDM, 2=Engine, 3=ACM）：防止被当作普通 Login 键覆写机件本体
			if (KeyE.Size <= sizeof(unsigned int)) {
				unsigned int RsvKU = 0;
				try {
					Element RU0;
					NewUIntElementFunction(EmptyElement, RU0);
					SuperIndexToUIntFunction(KeyE, RU0);
					RsvKU = GetUIntElement(RU0);
					ReleaseElementFunction(EmptyElement, RU0);
				}
				catch (...) { RsvKU = 0; }
				if (RsvKU == BootstrapInspireContext::DictionariesManagerSI ||
					RsvKU == BootstrapInspireContext::KRSPDZSI ||
					RsvKU == BootstrapInspireContext::AddressCreaterSI) {
					continue;
				}
			}

			unsigned int RowBIType = (BITypeE.KeySpace != nullptr &&
				BITypeE.Size >= sizeof(unsigned int))
				? GetUIntElement(BITypeE) : 999u;
			// 常量规则：Common 参数的基础信息为常量初值；而 Login 参数若基础信息与参数名同名
			// （如 Result1 String Result1 Unlimited Login）或类型为 Empty_Type，其基础信息仅作
			// 语境注册键名，绝非字符串常量！未开始步进（gSandboxStepCount==0）、槽为空或槽内
			// 残留键名字面量时，统一置 {null, null} 空序偶占位（DumpSandboxVars 输出 0B 待构造，
			// 且 PD 构造不抛 empty-get），在调试过程中由 NewUIntElement 等构造为 UInt 操作并释放。
			bool IsUninitLoginVar = (RowBIType == DomainInformationTypeName::Empty_Type) ||
				(RowBIType == DomainInformationTypeName::String_Type &&
					NameE.KeySpace != nullptr && NameE.Size == KeyE.Size &&
					memcmp(NameE.KeySpace, KeyE.KeySpace, KeyE.Size) == 0);

			bool Logged = false;
			bool EmptyVal = false;
			bool HoldsRawKeyName = false;
			{
				Element PD0, PU0, PV;
				NewUIntElementFunction(EmptyElement, PU0);
				GetUIntElement(PU0) = 3;
				UIntNewElementOrderFunction(PU0, PD0);
				ReleaseElementFunction(EmptyElement, PU0);
				GetEleOrder(PD0, 0) |= CtxSI;
				GetEleOrder(PD0, 1) |= KeyE;
				GetEleOrder(PD0, 2) |= EES;
				try {
					Logged = ReadElementEnvironmentSearcherFunction(PD0, PV);
					EmptyVal = Logged &&
						(PV.KeySpace == nullptr || PV.Size == 0);
					HoldsRawKeyName = Logged && !EmptyVal &&
						PV.Size == KeyE.Size &&
						memcmp(PV.KeySpace, KeyE.KeySpace, KeyE.Size) == 0;
				}
				catch (...) { Logged = false; }
				ZeroElementFunction(EmptyElement, PV);
				ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(PD0, 2));
				ReleaseElementFunction(EmptyElement, PD0);
			}
			if (!Logged) try {
				Element Pair3;
				NewOrderedPairFunction(EmptyElement, Pair3);
				GetEleOrder(Pair3, 0) |= CtxSI;
				GetEleOrder(Pair3, 1) |= KeyE;
				Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				if (!Logged) {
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
					GetEleOrder(LoginOrd, SubEESSuperIndex) |= CtxSI;
					GetEleOrder(LoginOrd, SubEESEle) &= SubEle;
					LoginSuperIndexSubEESMapSetFunction(EmptyElement,
						GetEleOrder(LoginOrd, SubEESMap));
					LoginSubEESEESFunction(LoginOrd, EES);
					ZeroElementFunction(EmptyElement,
						GetEleOrder(LoginOrd, SubEESSuperIndex));
					ReleaseElementFunction(EmptyElement, LoginOrd);
					ReleaseElementFunction(EmptyElement, UIntEl);
					Logged = LoginElementEnvironmentSearcherFunction(Pair3, EES);
				}
				if (Logged) {
					try { SortElementEnvironmentSearcherFunction(EmptyElement, EES); }
					catch (...) {}
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair3, 1));
				ReleaseElementFunction(EmptyElement, Pair3);
				EmptyVal = true;
			}
			catch (...) { Logged = false; }
			if (!Logged) continue;

			if (IsUninitLoginVar) {
				if (EmptyVal || HoldsRawKeyName || gSandboxStepCount == 0) {
					try {
						Element PutD, PU2, EmptySlot;
						NewUIntElementFunction(EmptyElement, PU2);
						GetUIntElement(PU2) = 3;
						UIntNewElementOrderFunction(PU2, PutD);
						ReleaseElementFunction(EmptyElement, PU2);
						GetEleOrder(PutD, 0) |= CtxSI;
						GetEleOrder(PutD, 1) |= KeyE;
						NewOrderedPairFunction(EmptyElement, EmptySlot);
						GetEleOrder(PutD, 2) &= EmptySlot;
						PutElementEnvironmentSearcherFunction(PutD, EES);
						ZeroElementFunction(EmptyElement, GetEleOrder(PutD, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(PutD, 1));
						ZeroElementFunction(EmptyElement, GetEleOrder(PutD, 2));
						ReleaseElementFunction(EmptyElement, PutD);
					}
					catch (...) {}
				}
			}
			else if (EmptyVal) try {
				Element PutD, PU2;
				NewUIntElementFunction(EmptyElement, PU2);
				GetUIntElement(PU2) = 3;
				UIntNewElementOrderFunction(PU2, PutD);
				ReleaseElementFunction(EmptyElement, PU2);
				GetEleOrder(PutD, 0) |= CtxSI;
				GetEleOrder(PutD, 1) |= KeyE;
				if (KeyE.KeySpace != nullptr && KeyE.Size > 0 && KeyE.Size < 48) {
					static std::set<std::string> PlSeen;
					std::string KN(KeyE.KeySpace, KeyE.Size);
					while (!KN.empty() && KN.back() == 0) KN.pop_back();
					if (PlSeen.size() < 48 && PlSeen.insert(KN).second) {
						fprintf(stderr, "[SEED] placeholder key=%s sz=%u",
							KN.c_str(), KeyE.Size);
						fputc(10, stderr); fflush(stderr);
					}
				}
				bool IsBoolLoginRow = (RowBIType == DomainInformationTypeName::Bool_Type);
				if (IsBoolLoginRow) {
					bool InitB = false;
					if (KeyE.Size == sizeof(unsigned int) && KeyE.KeySpace != nullptr) {
						unsigned int BSlot = GetUIntElement(KeyE);
						if (BSlot >= 0x40000u && BSlot < 0x80000u) InitB = ((BSlot & 1u) != 0);
					}
					else if (KeyE.Size == sizeof(bool) && KeyE.KeySpace != nullptr) {
						InitB = (*(const unsigned char*)KeyE.KeySpace != 0);
					}
					Element BVal;
					NewBoolElementFunction(EmptyElement, BVal);
					GetBoolElement(BVal) = InitB;
					GetEleOrder(PutD, 2) &= BVal;
				}
				else {
					CopyElementFunction(KeyE, GetEleOrder(PutD, 2));
				}
				PutElementEnvironmentSearcherFunction(PutD, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(PutD, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PutD, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(PutD, 2));
				ReleaseElementFunction(EmptyElement, PutD);
			}
			catch (...) {}

			try {
				Element RelD;
				NewOrderedPairFunction(EmptyElement, RelD);
				GetEleOrder(RelD, 0) |= CtxSI;
				GetEleOrder(RelD, 1) |= KeyE;
				RelieveOccupyElementEnvironmentSearcherFunction(RelD, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(RelD, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(RelD, 1));
				ReleaseElementFunction(EmptyElement, RelD);
			}
			catch (...) {}
		}
		ReleaseElementFunction(EmptyElement, CtxSI);
	}

	// SEH 壳：同 InitSandboxCommonVarsGuarded 的边界理由——语境项
	// Login/Put/Relieve 遇坏槽/坏键时 0xC0000005 不是 C++ 异常。
	__declspec(noinline) static void SeedSandboxLoginVarsGuarded(Element& Env, Element& SLM)
	{
		__try { SeedSandboxLoginVarsInner(Env, SLM); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			SvcDiagF("[LVS] seh code=0x%08X\n", (unsigned int)GetExceptionCode());
			fflush(stderr);
		}
	}

	bool ServiceSandboxExitFunction(Element& Domain, Element& Range)
	{
		TeardownSandboxStepEngine();
		Element& EES = GetEleOrder(GetEleOrder(Domain, 0), Environment::EES);
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			// 注销�?义（安全版）：内核级 LogoutElementEnvironmentSearcher 会把
			// SubEES 槽元素释放成�?空引用�?��?�重登录遍历�? ElementEqual 读已释放
			// 内存必崩（懒删槽设�?�缺陷，.pi Logout �?在部署期使用故未暴露）�??
			// 因�?��??出不摘项：�??境项回写捕获初�?�（回到初�?��?�）+ 释放调试
			// 绑定表与初�?�快照�?��?�调试注册�?�完全注�?，下次调试经部署重注册�??
			if (gSandboxVarBind != nullptr &&
				ElementOrderSetTest(*gSandboxVarBind, ElementOrderSet) &&
				gSandboxVarInit != nullptr &&
				ElementOrderSetTest(*gSandboxVarInit, ElementOrderSet)) {
				Element PutDom, UIntE;
				NewUIntElementFunction(EmptyElement, UIntE);
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, PutDom);
				ReleaseElementFunction(EmptyElement, UIntE);
				unsigned int BN = GetEleOrderSize(*gSandboxVarInit);
				for (unsigned int I = 0; I < BN; I++) {
					Element& Rec = GetEleOrder(*gSandboxVarInit, I);
					if (GetEleOrderSize(Rec) < 3) continue;
					GetEleOrder(PutDom, 0) |= GetEleOrder(Rec, 0);
					GetEleOrder(PutDom, 1) |= GetEleOrder(Rec, 1);
					CopyElementFunction(GetEleOrder(Rec, 2), GetEleOrder(PutDom, 2));
					bool POk = false;
					try { POk = PutElementEnvironmentSearcherFunction(PutDom, EES); }
					catch (...) { POk = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 2));
				}
				ReleaseElementFunction(EmptyElement, PutDom);
			}
			if (gSandboxVarBind != nullptr) { delete gSandboxVarBind; gSandboxVarBind = nullptr; }
			if (gSandboxVarInit != nullptr) { delete gSandboxVarInit; gSandboxVarInit = nullptr; }
			if (gSandboxLoginKeys != nullptr) { delete gSandboxLoginKeys; gSandboxLoginKeys = nullptr; }
			gSandboxVarBindTag.clear();
		}
		Element CodeE;
		NewUIntElementFunction(EmptyElement, CodeE);
		GetUIntElement(CodeE) = 1;
		ZeroElementFunction(EmptyElement, Range);
		Range &= CodeE;
		ReleaseElementFunction(EmptyElement, CodeE);
		return true;
	}

	// sandbox.load：Domain = {Environment, ArchiveSI, Name}�?
	// Range = {code, step, finished, inflight, vars}；code 1=已部�? 0=部署失败 3=物化失败�?
	bool ServiceSandboxLoadFunction(Element& Domain, Element& Range)
	{
		TeardownSandboxStepEngine();
		gSandboxWaitAbort = false;
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr) { delete gSandboxVarBind; gSandboxVarBind = nullptr; }
			if (gSandboxLoginKeys != nullptr) { delete gSandboxLoginKeys; gSandboxLoginKeys = nullptr; }
			gSandboxVarBindTag.clear();
		}
		InitSandboxStepRange(Range);

		unsigned int ArchiveSI = GetEleOrderSize(Domain) > 1 &&
			GetEleOrder(Domain, 1).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain, 1)) : 0;
		std::string Name;
		if (GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).KeySpace != nullptr &&
			GetEleOrder(Domain, 2).Size > 0) {
			Name.assign(GetEleOrder(Domain, 2).KeySpace,
				GetEleOrder(Domain, 2).Size - 1);
		}

		Element SLM;
		if (!MaterializeSandboxSLM(ArchiveSI, Name, SLM)) {
			SetSandboxCode(Range, 3);
			ReleaseElementFunction(EmptyElement, SLM);
			return true;
		}

		Element& Env = GetEleOrder(Domain, 0);
		Element Engine, ACM, VarBind;
		bool Deployed = false;
		unsigned int QfmB = 0, QfmE = 0;
		try {
			Deployed = SandboxAssembleEngine(Env, Engine, ACM);
			if (Deployed) {
				using namespace KRSPollingDrivenZero_Struct;
				using namespace QuestionFlowMap_Struct;
				QfmB = GetUIntElement(GetEleOrder(GetEleOrder(
					GetEleOrder(Engine, KRSPDZ_QuestionMap), QFM_Parameter), QFM_End));
				Deployed = DeployLoopSolution(Env, Engine, ACM, SLM, &VarBind);
				QfmE = GetUIntElement(GetEleOrder(GetEleOrder(
					GetEleOrder(Engine, KRSPDZ_QuestionMap), QFM_Parameter), QFM_End));
			}
		}
		catch (...) { Deployed = false; }
		if (!Deployed) {
			SetSandboxCode(Range, 0);
			ReleaseElementFunction(EmptyElement, SLM);
			ReleaseElementFunction(EmptyElement, Engine);
			ReleaseElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, VarBind);
			return true;
		}

		// 变量注册：绑定深拷贝入库 + 来源标�?��??
				// 调试作用域：登记本次载入的节点区间+参数（脚本调试只看该解法链）。
		if (QfmE > QfmB) {
			try {
				std::string ScK = !Name.empty() ? Name : ("archive:" + std::to_string(ArchiveSI));
				Element KeyE, KU;
				NewUIntElementFunction(EmptyElement, KU);
				GetUIntElement(KU) = (unsigned int)ScK.size() + 1;
				ResizeElementFunction(KU, KeyE);
				memcpy(KeyE.KeySpace, ScK.c_str(), ScK.size() + 1);
				ReleaseElementFunction(EmptyElement, KU);
				BootstrapDbgScopeAddKeyEl(KeyE);
				BootstrapDbgScopeNoteBuild(KeyE, QfmB, QfmE, SLM,
					GetEleOrder(Engine, KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap),
					std::vector<unsigned int>());
				ReleaseElementFunction(EmptyElement, KeyE);
			}
			catch (...) {}
		}
{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (ElementOrderSetTest(VarBind, ElementOrderSet)) {
				gSandboxVarBind = new Element();
				*gSandboxVarBind &= VarBind;
				gSandboxVarBindTag = !Name.empty() ? Name
					: ("archive:" + std::to_string(ArchiveSI));
			}
		}

		// 常量标准：Common 态且�?�?�?1指明的参�? �? 初�?�物化进�?境项
		// 并追加进绑定�?；Login 仅部署注册，不做其他处理�?
		InitSandboxCommonVarsGuarded(Env, SLM);
		// Login 标准：收集注册键—�?�初始化�?后清空项内�?�（Login 基�??
		// 信息�?生成注册名，不初始化数�?�）�?
		try { CollectSandboxLoginKeys(Env, SLM); }
		catch (...) {}
		ReleaseElementFunction(EmptyElement, SLM);

		// 引擎留堆待�?�进：不�?动驱动线程�?��?�之后每点一�?"下一�?"�?
		// sandbox.step 泵一�?主循�?四相位，变量值随真实执�?��?��?�更新�??
		{
			std::lock_guard<std::mutex> GL(gSandboxStepMtx);
			BootstrapBranchFilterResetGates();
			gSandboxStepEngine = new Element();
			*gSandboxStepEngine &= Engine;
			gSandboxStepACM = new Element();
			*gSandboxStepACM &= ACM;
			gSandboxStepCount = 0;
			gSandboxStepFinished = false;
			gSandboxStepIdle = 0;
			gSandboxStepEngineOwned = true;
		}

		// 初�?��?�回写：Login 不�?�盖非空�?境项，上�?�?运�?�的结果值会
		// 残留在项里�?��?�把上�?�载入时捕获的初始�?�先写回去，重置后才
		// 显示 .pi 的初始�?��?�不�?旧结果�??
		RestoreSandboxVarInit(Env);
		// 初�?�化�?：部署只把参数绑定挂进�??境槽（KeySpace 尚空），首轮
		// 四相位才�? .pi Login 初�?�物化进�?境项并令节点入场—�?�泵�?�?
		// 让载入返回即显示初�?�化变量值（计算节点此轮尚不执�?�）�?
		if (gSandboxStepEngine != nullptr) {
			std::lock_guard<std::mutex> GL(gSandboxStepMtx);
			Element& Eng = *gSandboxStepEngine;
			PDZInSandboxStepPump = true;  // sync pump thread: skip machinery AllotPD inline dispatch
			SandboxPhaseSafe(KRSPollingDrivenZeroRecursionReplaceFunction, Eng);
			SandboxPhaseSafe(KRSPollingDrivenZeroReplaceFunction, Eng);
			gDbgLoopDeployQueued.store(false);
			// 派单上工作线程：载入含等待节点的解法时，
			// 同步 AllotPD 会把 load 堵到该节点超时（可达 60s）。
			// 异步派单 + 有界排空：快节点（Login 物化）照常完成，
			// 等待型 PD 留给后续 step 泵驱动。
			SandboxAllotAsync(&Eng);
			{
				unsigned long long DrainEnd = GetTickCount64() + 1500;
				while (gSandboxAllotBusy.load() && GetTickCount64() < DrainEnd) Sleep(5);
			}
			SandboxPhaseSafe(KRSPollingDrivenZeroRecursionActiveFunction, Eng);
			SandboxPhaseSafe(KRSPollingDrivenZeroRecursionPushBackFunction, Eng);
			// Business-graph PushBack: Recursion* variants act on
			// KRSPDZ_RecursionMap (machinery, End~6) only. Without the
			// QuestionMap variant here the deployed business chain stays
			// QN_TraUntractable forever (28 nodes at 0x7, incl. the
			// CalcPostKeyedTask node) -> no task key is ever posted.
			SandboxPhaseSafe(KRSPollingDrivenZeroPushBackFunction, Eng);
			SandboxPhaseSafe(KRSPollingDrivenZeroRecursionRecycleFunction, Eng);
			SandboxPhaseSafe(KRSPollingDrivenZeroRecycleFunction, Eng);
			PDZInSandboxStepPump = false;
			using namespace KRSPollingDrivenZero_Struct;
			try {
				if (GetEleOrderSize(Eng) > KRSPDZ_RecursionOrder &&
					GetUIntElement(GetEleOrder(
						GetEleOrder(Eng, KRSPDZ_RecursionOrder),
						KRSPDZ_RecursionState)) == PDZRecursionStateCode::PDZ_End) {
					gSandboxStepFinished = true;
				}
			}
			catch (...) {}
		}
		// Login 不初始化：初始化�? SolutionLoginOut 已把字面�? Put
		// 进�??境项—�?��?��?�清空（�?注册保留），�?"初�?��??"�?照为空�?��??
		try { ClearSandboxLoginValues(Env); } catch (...) {}
		CaptureSandboxVarInit(Env);
		SetSandboxCode(Range, 1);
		std::set<unsigned int> ScopeAddrs;
		if (gSandboxStepEngine != nullptr) {
			try { DbgScopeCollectForSnap(*gSandboxStepEngine, ScopeAddrs); } catch (...) {}
		}
		FillSandboxVars(Env, Range);
		if (gSandboxStepEngine != nullptr) {
			FillSandboxSnap(*gSandboxStepEngine, Range);
			FillSandboxQMap(*gSandboxStepEngine, Range);
		}
		ReleaseElementFunction(EmptyElement, VarBind);
		return true;
	}

	// sandbox.step：�??义�?�进—�?�连泵主�?�?四相位（replace→active�?
	// pushback→recycle）直到问答流图有节点�?始�??�?询机派单为�??�?
	// �?次调�? = �?�?节点从派单到执�?�完成的�?见�?�进，随后重�?
	// 运�?��?? + 变量�?照；Exit/PDZ_End/停滞封顶→finished�?
	// Domain = {Environment}；Range �? load；未载入�? code=0�?
	static Element* gDbgRoutesEl = nullptr;
	static unsigned int gDbgRoutesCount = 0;

	static bool SvcRearmDeployGuarded(Element& Env, Element& Engine,
		Element& ACM, Element& SLM, bool& Ok);

	// Rearm with a freshly materialized SLM: the stored route-0 copy can
	// carry degraded leaf bindings ({null,null} leaves -> instances that
	// construct but never execute). Re-compiling DbgInspireLoop gives the
	// same proven-good input as the first inspire.start deploy; fall back
	// to the stored copy only when materialization fails.
	static bool SvcRearmDeployFresh(Element& Env, Element& Engine,
		Element& ACM, Element* StoredSLM, bool& Ok)
	{
		Element Fresh;
		bool Have = false;
		try { Have = MaterializeSandboxSLM(0, "DbgInspireLoop", Fresh); }
		catch (...) { Have = false; }
		if (!Have) {
			ReleaseElementFunction(EmptyElement, Fresh);
			if (StoredSLM == nullptr ||
				NullElementSetTest(*StoredSLM, NullElementSet)) {
				Ok = false;
				return false;
			}
			return SvcRearmDeployGuarded(Env, Engine, ACM, *StoredSLM, Ok);
		}
		SvcRearmDeployGuarded(Env, Engine, ACM, Fresh, Ok);
		ReleaseElementFunction(EmptyElement, Fresh);
		return true;
	}

	// ── 自举解法字典工具（统一调度：Pending 键取自各解法字典）────────
	// 读 0xFF00 自举语境的 BSDM 项（视图，用毕 ZeroElement）。
	static bool DbgFetchBSDM(Element& Env, Element& BSDM)
	{
		using namespace BootstrapInspireContext;
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element UIntE, CtxSI, SIE, ParaOrder;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = ContextSI;
		UIntToSuperIndexFunction(UIntE, CtxSI);
		GetUIntElement(UIntE) = DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntE, SIE);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntE);
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= SIE;
		GetEleOrder(ParaOrder, 2) |= EES;
		bool Ok = false;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, BSDM);
			Ok = !NullElementSetTest(BSDM, NullElementSet);
		}
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, SIE);
		if (!Ok) ZeroElementFunction(EmptyElement, BSDM);
		return Ok;
	}

	static std::string DbgGbkToUtf8(const char* S, unsigned int N)
	{
		if (S == nullptr || N == 0) return "";
		while (N > 0 && S[N - 1] == 0) N--;
		if (N == 0) return "";
		bool Asc = true;
		for (unsigned int I = 0; I < N; I++)
			if ((unsigned char)S[I] >= 0x80) { Asc = false; break; }
		if (Asc) return std::string(S, N);
		int WN = MultiByteToWideChar(936, 0, S, (int)N, nullptr, 0);
		if (WN <= 0) return std::string(S, N);
		std::wstring W((size_t)WN, 0);
		MultiByteToWideChar(936, 0, S, (int)N, &W[0], WN);
		int UN = WideCharToMultiByte(CP_UTF8, 0, W.c_str(), WN,
			nullptr, 0, nullptr, nullptr);
		if (UN <= 0) return std::string(S, N);
		std::string O((size_t)UN, 0);
		WideCharToMultiByte(CP_UTF8, 0, W.c_str(), WN, &O[0], UN,
			nullptr, nullptr);
		return O;
	}

	// 读 SI 对象 ShowStream 名（优先按 HintCtxU 直读，避免 0基对象跨语境碰撞）。
	static std::string DbgObjectShowName(Element& SIEl, unsigned int SIU,
		Element& EES, unsigned int HintCtxU = 0)
	{
		using namespace EES_Base_Struct;
		std::string Name;
		Element CtxSI, Pair, Sel, ParaOrder, Obj, Idx, ShowSI, Mat, UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		NewUIntElementFunction(EmptyElement, Sel);
		NewUIntElementFunction(EmptyElement, Idx);
		NewOrderedPairFunction(EmptyElement, Pair);
		try {
			bool Found = false;
			if (HintCtxU != 0) {
				GetUIntElement(UIntE) = HintCtxU;
				UIntToSuperIndexFunction(UIntE, CtxSI);
				Found = true;
			}
			else if (SIU >= 0x10000u) {
				unsigned int SubN = GetEleOrderSize(GetEleOrder(EES, EESSubEES));
				for (unsigned int I = 0; I < SubN && !Found; I++) {
					Element& SE = GetEleOrder(GetEleOrder(EES, EESSubEES), I);
					if (GetUIntElement(GetEleOrder(SE, SubEESSuperIndex)) == 0)
						continue;
					GetEleOrder(Pair, 0) |= SIEl;
					GetEleOrder(Pair, 1) |= GetEleOrder(SE, SubEESEle);
					try { SelectSuperIndexSubEESFunction(Pair, Sel); }
					catch (...) { GetUIntElement(Sel) = UINT_MAX; }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					if (GetUIntElement(Sel) != UINT_MAX) {
						CopyElementFunction(GetEleOrder(SE, SubEESSuperIndex), CtxSI);
						Found = true;
					}
				}
			}
			if (Found) {
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, ParaOrder);
				GetEleOrder(ParaOrder, 0) |= CtxSI;
				GetEleOrder(ParaOrder, 1) |= SIEl;
				GetEleOrder(ParaOrder, 2) |= EES;
				try { ReadElementEnvironmentSearcherFunction(ParaOrder, Obj); }
				catch (...) { ZeroElementFunction(EmptyElement, Obj); }
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				ReleaseElementFunction(EmptyElement, ParaOrder);
				if (!NullElementSetTest(Obj, NullElementSet)) {
					GetUIntElement(UIntE) = (SIU >= 0x10000u ? (SIU & 0xFFFF0000u) : 0u) +
						IntentionalitySuperIndex::ShowStream;
					UIntToSuperIndexFunction(UIntE, ShowSI);
					GetEleOrder(Pair, 0) |= ShowSI;
					GetEleOrder(Pair, 1) |= Obj;
					try { SelectIntentionalityObjectFunction(Pair, Idx); }
					catch (...) { GetUIntElement(Idx) = UINT_MAX; }
					if (GetUIntElement(Idx) != UINT_MAX) {
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						GetEleOrder(Pair, 0) |= Idx;
						try { ReadIntentionalityObjectFunction(Pair, Mat); }
						catch (...) { ZeroElementFunction(EmptyElement, Mat); }
						if (Mat.KeySpace != nullptr && Mat.Size > 0)
							Name = DbgGbkToUtf8(Mat.KeySpace, Mat.Size);
						ZeroElementFunction(EmptyElement, Mat);
					}
				}
			}
		}
		catch (...) {}
		ReleaseElementFunction(EmptyElement, CtxSI);
		ZeroElementFunction(EmptyElement, Obj);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Sel);
		ReleaseElementFunction(EmptyElement, Idx);
		ReleaseElementFunction(EmptyElement, ShowSI);
		ReleaseElementFunction(EmptyElement, UIntE);
		return Name;
	}

	// 遍历 BSDM 全部解法条目：Fn( DictSI, SolSI, KeyEl ) 返回 false 终止。
	template<typename F>
	static void DbgDictEachCore(Element& BSDM, F&& Fn)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace SolutionMatchInformationManagerDictionaries_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace BootstrapEmptyParentDictionaries_Struct;
		if (NullElementSetTest(BSDM, NullElementSet)) return;
		unsigned int PgSize = GetUIntElement(GetEleOrder(
			GetEleOrder(BSDM, BSDM_Parameter), BSDM_PageSize));
		unsigned int DEnd = GetUIntElement(GetEleOrder(
			GetEleOrder(BSDM, BSDM_Parameter), BSDM_End));
		for (unsigned int D = 0; D < DEnd; D++) {
			Element& Dict = GetEleOrder(GetEleOrder(GetEleOrder(
				BSDM, BSDM_Order), D / PgSize),
				(D % PgSize) * BSDM_OrderSize + BSDM_Dictionaries);
			if (NullElementSetTest(Dict, NullElementSet)) continue;
			if (SolutionMatchInformationManagerDictionariesTest(
				Dict, SolutionMatchInformationManagerDictionaries)) {
				unsigned int sPg = GetUIntElement(GetEleOrder(GetEleOrder(
					Dict, SMIMD_Parameter), SMIMD_PageSize));
				unsigned int sEnd = GetUIntElement(GetEleOrder(GetEleOrder(
					Dict, SMIMD_Parameter), SMIMD_End));
				for (unsigned int E = 0; E < sEnd; E++) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Dict, SMIMD_Order), E / sPg),
						(E % sPg) * SMIMD_OrderSize + SMIMD_SuperIndex),
						NullElementSet)) continue;
					Element& SMIM = GetEleOrder(GetEleOrder(GetEleOrder(
						Dict, SMIMD_Order), E / sPg),
						(E % sPg) * SMIMD_OrderSize + SMIMD_Manager);
					if (!SolutionMatchInformationManagerTest(SMIM,
						SolutionMatchInformationManager)) continue;
					Element& SMIO = GetEleOrder(SMIM, SMIM_FirstLevelInformation);
					if (!ElementOrderSetTest(SMIO, ElementOrderSet)) continue;
					unsigned int KEnd = GetUIntElement(GetEleOrder(SMIO, SMIO_End));
					Element& KOrd = GetEleOrder(SMIO, SMIO_Order);
					for (unsigned int K = 0; K < KEnd; K++) {
						Element& KeyEl = GetEleOrder(KOrd,
							K * SMIO_OrderSize + SMIO_MapInformation);
						if (NullElementSetTest(KeyEl, NullElementSet)) continue;
						if (!Fn(GetEleOrder(GetEleOrder(GetEleOrder(
							BSDM, BSDM_Order), D / PgSize),
							(D % PgSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex),
							GetEleOrder(GetEleOrder(GetEleOrder(
							Dict, SMIMD_Order), E / sPg),
							(E % sPg) * SMIMD_OrderSize + SMIMD_SuperIndex), KeyEl, SMIM)) return;
					}
				}
			}
			else if (BootstrapEmptyParentDictionariesTest(Dict,
				BootstrapEmptyParentDictionaries)) {
				unsigned int bPg = GetUIntElement(GetEleOrder(GetEleOrder(
					Dict, BEPD_Parameter), BEPD_PageSize));
				unsigned int bEnd = GetUIntElement(GetEleOrder(GetEleOrder(
					Dict, BEPD_Parameter), BEPD_End));
				for (unsigned int E = 0; E < bEnd; E++) {
					Element* SIP = (bPg == 0) ? nullptr : BepdEntrySlot(Dict, E, BEPD_SuperIndex);
					if (SIP == nullptr || NullElementSetTest(*SIP, NullElementSet)) continue;
					Element* BALP = BepdEntrySlot(Dict, E, BEPD_AllowLoad);
					if (BALP != nullptr && !NullElementSetTest(*BALP, NullElementSet) &&
						BALP->KeySpace != nullptr && !GetBoolElement((*BALP))) continue;
					Element* KeyP = BepdEntrySlot(Dict, E, BEPD_KeyInformation);
					if (KeyP == nullptr || NullElementSetTest(*KeyP, NullElementSet)) continue;
					Element* EffectiveKeyP = KeyP;
					// BEPD 多分支候选的 KeyInformation 是序 {父问题键, 判据/符号}：
					// 解包首元素（父问题键）交付给字典键扫描与捕获比对，同时校验子元素指针合法性，避免 16B/32B 纯文本串误判为序。
					if (ElementOrderSetTest(*KeyP, ElementOrderSet) &&
						KeyP->KeySpace != nullptr && GetEleOrderSize(*KeyP) > 0 && GetEleOrderSize(*KeyP) <= 64) {
						bool ValidOrd = true;
						for (unsigned int K = 0; K < GetEleOrderSize(*KeyP); K++) {
							Element& KE = GetEleOrder(*KeyP, K);
							if (KE.KeySpace == nullptr) {
								if (KE.Size != 0) { ValidOrd = false; break; }
								continue;
							}
							unsigned long long PtrU = (unsigned long long)(uintptr_t)KE.KeySpace;
							if (PtrU < 0x10000ull || (PtrU >> 48) != 0ull || KE.Size > 4096) {
								ValidOrd = false;
								break;
							}
						}
						if (ValidOrd && !NullElementSetTest(GetEleOrder(*KeyP, 0), NullElementSet)) {
							EffectiveKeyP = &GetEleOrder(*KeyP, 0);
						}
					}
					if (!Fn(GetEleOrder(GetEleOrder(GetEleOrder(
						BSDM, BSDM_Order), D / PgSize),
						(D % PgSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex),
						*SIP, *EffectiveKeyP, EmptyElement)) return;
				}
			}
		}
	}

	// SEH 薄壳：EES 视图在引擎拆除/字典改写并发下可能悬空，
	// GetEleOrder/键比较裸解引用即 AV（svc_engine_crash.log 多条
	// 0xC0000005 同址实证）。收敛为遍历终止——调用方按"未命中"走
	// 兜底/重试，不再击穿进程。
	template<typename F>
	static void DbgDictEach(Element& BSDM, F&& Fn)
	{
		__try { DbgDictEachCore(BSDM, Fn); }
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	// 条目展示名：SI 键/解法对象 ShowStream 优先，字节键直用，
	// 最后回退 solSI 十六进制。
	// Unified-dispatch dict SLM lookup: a pending node keyed by a
	// BSDM dictionary key (SMIMD entry) needs no route table entry -
	// the SMIM carries the SLM. Returns SLMOut as a |= view of the
	// dictionary-owned SLM (LiveSLMStore keeps it alive).
	bool SvcBSDMFindSLMInner(Element& Engine, Element& MI, Element& SLMOut)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		Element Env, U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 1;
		UIntNewElementOrderFunction(U, Env);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Env, 0) |= GetEleOrder(Engine, KRSPDZ_EES);
		Element BSDM;
		bool Ok = false;
		try { Ok = DbgFetchBSDM(Env, BSDM); }
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(Env, 0));
		ReleaseElementFunction(EmptyElement, Env);
		if (!Ok) { ZeroElementFunction(EmptyElement, BSDM); return false; }
		Element PP, BB;
		NewOrderedPairFunction(EmptyElement, PP);
		NewBoolElementFunction(EmptyElement, BB);
		bool Found = false;
		std::string MIStr = CalcStreamStr(MI);
		const unsigned int DedicatedBranchPageSI = MIStr.empty() ? 0u : BootstrapBranchFilterPageSIOf(MIStr);

		// ===== 专属分支候选页优先（若该问题已登记分支候选/专属筛选方案）=====
		// attach=1 时 SMIMD 中可能同时挂着同一父问题的全部归档分支（如 RealCalcToIntAdd..Mod），
		// 若先扫 SMIMD 会永远命中第 0 条归档方案而架空专属筛选方案在 BEPD 页上放行的分支。
		if (DedicatedBranchPageSI != 0u) {
			try {
				using namespace BootstrapSolutionDictionariesManager_Struct;
				using namespace BootstrapEmptyParentDictionaries_Struct;
				Element WantPageKey;
				{
					Element TmpU;
					NewUIntElementFunction(EmptyElement, TmpU);
					GetUIntElement(TmpU) = DedicatedBranchPageSI;
					UIntToSuperIndexFunction(TmpU, WantPageKey);
					ReleaseElementFunction(EmptyElement, TmpU);
				}
				unsigned int PgSize = GetUIntElement(GetEleOrder(
					GetEleOrder(BSDM, BSDM_Parameter), BSDM_PageSize));
				unsigned int PEnd = GetUIntElement(GetEleOrder(
					GetEleOrder(BSDM, BSDM_Parameter), BSDM_End));
				for (unsigned int P = 0; P < PEnd && PgSize != 0 && !Found; P++) {
					Element& PgKey = GetEleOrder(GetEleOrder(
						GetEleOrder(BSDM, BSDM_Order), P / PgSize),
						(P % PgSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
					if (NullElementSetTest(PgKey, NullElementSet)) continue;
					GetEleOrder(PP, 0) |= PgKey;
					GetEleOrder(PP, 1) |= WantPageKey;
					ElementEqualFunction(PP, BB);
					ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
					if (!GetBoolElement(BB)) continue;

					Element& PgDict = GetEleOrder(GetEleOrder(
						GetEleOrder(BSDM, BSDM_Order), P / PgSize),
						(P % PgSize) * BSDM_OrderSize + BSDM_Dictionaries);
					if (!NullElementSetTest(PgDict, NullElementSet) &&
						BootstrapEmptyParentDictionariesTest(PgDict, BootstrapEmptyParentDictionaries)) {
						Element SD, SI;
						NewUIntElementFunction(EmptyElement, SI);
						NewOrderedPairFunction(EmptyElement, SD);
						GetEleOrder(SD, 0) |= PgDict;
						GetEleOrder(SD, 1) |= MI;
						GetUIntElement(SI) = UINT_MAX;
						try { BootstrapBranchCandidateSelectFunction(SD, SI); }
						catch (...) { GetUIntElement(SI) = UINT_MAX; }
						ZeroElementFunction(EmptyElement, GetEleOrder(SD, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(SD, 1));
						unsigned int Hit = GetUIntElement(SI);
						unsigned int EPg = GetUIntElement(GetEleOrder(
							GetEleOrder(PgDict, BEPD_Parameter), BEPD_PageSize));
						if (Hit != UINT_MAX && EPg != 0) {
							Element* CandP = BepdEntrySlot(PgDict, Hit, BEPD_SolutionInformation);
							if (CandP != nullptr && !NullElementSetTest(*CandP, NullElementSet) &&
								SolutionLanguageExplainManagerSetTest(*CandP, SolutionLanguageExplainManager)) {
								SLMOut |= *CandP;
								Found = true;
							}
						}
						ReleaseElementFunction(EmptyElement, SI);
						ReleaseElementFunction(EmptyElement, SD);
					}
					break;
				}
				ReleaseElementFunction(EmptyElement, WantPageKey);
			}
			catch (...) {}
		}

		if (!Found && DedicatedBranchPageSI == 0u) try {
			DbgDictEach(BSDM, [&](Element& DSI, Element& SolSI,
				Element& KeyEl, Element& SMIM) -> bool {
				GetEleOrder(PP, 0) |= MI;
				GetEleOrder(PP, 1) |= KeyEl;
				try { ElementEqualFunction(PP, BB); }
				catch (...) { GetBoolElement(BB) = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
				if (!GetBoolElement(BB)) return true;
				if (SolutionMatchInformationManagerTest(SMIM,
					SolutionMatchInformationManager)) {
					Element& SLMv = GetEleOrder(SMIM, SMIM_SolutionManager);
					unsigned int FE = 0, SE = 0, DV = 0, SV = 0;
					try {
						using namespace SolutionLanguageExplainManager_Struct;
						using namespace SolutionLanguageNodeOrder_Struct;
						FE = GetUIntElement(GetEleOrder(GetEleOrder(
							GetEleOrder(SLMv, SL_FirstMap),
							SLNO_Parameter), SLNO_End));
						SE = GetUIntElement(GetEleOrder(GetEleOrder(
							GetEleOrder(SLMv, SL_SecoundMap),
							SLNO_Parameter), SLNO_End));
					}
					catch (...) {}
					try {
						Element UU; NewUIntElementFunction(EmptyElement, UU);
						if (SuperIndexToUIntFunction(DSI, UU)) DV = GetUIntElement(UU);
						ReleaseElementFunction(EmptyElement, UU);
						Element UU2; NewUIntElementFunction(EmptyElement, UU2);
						if (SuperIndexToUIntFunction(SolSI, UU2)) SV = GetUIntElement(UU2);
						ReleaseElementFunction(EmptyElement, UU2);
					}
					catch (...) {}
					fprintf(stderr, "[BSL] hit dsi=%u solsi=%u fend=%u send=%u\n",
						DV, SV, FE, SE); fflush(stderr);
					SLMOut |= SLMv;

					Found = true;
				}
				return false;
			});
		}
		catch (...) {}
		// ===== 候选字典回退：问题键 → 被筛选段放行的候选 SLM =====
		// 按名查找只解决"键就是解法名"的老形态。铁律要求投递给的是
		// **问题**：候选字典（BEPD）里挂着该父方案的全部候选，筛选段放行
		// 唯一一条，构建段再按键取到它。这里在按名（SMIMD）失败后回退。
		// 只认 AllowLoad=true 且键域**显式声明并等于**问题键的条目——
		// 空键域条目（恒通页）一律不参与，否则会抢走所有按名查找。
		if (!Found) {
			try {
				using namespace BootstrapSolutionDictionariesManager_Struct;
				using namespace BootstrapEmptyParentDictionaries_Struct;
				unsigned int PgSize = GetUIntElement(GetEleOrder(
					GetEleOrder(BSDM, BSDM_Parameter), BSDM_PageSize));
				unsigned int PEnd = GetUIntElement(GetEleOrder(
					GetEleOrder(BSDM, BSDM_Parameter), BSDM_End));
				for (unsigned int P = 0; P < PEnd && PgSize != 0 && !Found; P++) {
					Element& PgDict = GetEleOrder(GetEleOrder(
						GetEleOrder(BSDM, BSDM_Order), P / PgSize),
						(P % PgSize) * BSDM_OrderSize + BSDM_Dictionaries);
					if (NullElementSetTest(PgDict, NullElementSet)) continue;
					if (!BootstrapEmptyParentDictionariesTest(PgDict,
						BootstrapEmptyParentDictionaries)) continue;
					Element SD, SI;
					NewUIntElementFunction(EmptyElement, SI);
					NewOrderedPairFunction(EmptyElement, SD);
					GetEleOrder(SD, 0) |= PgDict;
					GetEleOrder(SD, 1) |= MI;
					GetUIntElement(SI) = UINT_MAX;
					try { BootstrapBranchCandidateSelectFunction(SD, SI); }
					catch (...) { GetUIntElement(SI) = UINT_MAX; }
					ZeroElementFunction(EmptyElement, GetEleOrder(SD, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(SD, 1));
					unsigned int Hit = GetUIntElement(SI);
					unsigned int EPg = GetUIntElement(GetEleOrder(
						GetEleOrder(PgDict, BEPD_Parameter), BEPD_PageSize));
					if (Hit != UINT_MAX && EPg != 0) {
						Element* CandP = BepdEntrySlot(PgDict, Hit, BEPD_SolutionInformation);
						if (CandP != nullptr && !NullElementSetTest(*CandP, NullElementSet) &&
							SolutionLanguageExplainManagerSetTest(*CandP,
								SolutionLanguageExplainManager)) {
							SLMOut |= *CandP;
							Found = true;
							fprintf(stderr, "[BEPD] branch hit cand=%u%c", Hit, 10);
							fflush(stderr);
						}
					}
					ReleaseElementFunction(EmptyElement, SI);
					ReleaseElementFunction(EmptyElement, SD);
				}
			}
			catch (...) {}
		}
		ReleaseElementFunction(EmptyElement, PP);
		ReleaseElementFunction(EmptyElement, BB);
		ZeroElementFunction(EmptyElement, BSDM);
		SvcDiagF("[BSL] found=%d\n", (int)Found); fflush(stderr);
		return Found;
	}

	// 整函数 SEH 薄壳：引擎拆除期间 Engine/EES 派生视图悬空，
	// DbgFetchBSDM 前置访问也会 AV；字典遍历内部由
	// DbgDictEach 薄壳收敛。失败即走兜底/重试，进程不死。
	// A task key registered through sandbox.task.register (stem/archiveSI) is
	// served by the compiled .lan/.pi in the route table. The BSDM dictionary
	// is a SEPARATE source that can still hold an OLD archived solution under
	// the same name -- and the self-heal scan consults the dictionary only.
	// That mismatch built CalcCompute from the stale archive (28 params, with
	// InitKeyS=MathUIntInit) instead of the route's compiled graph, which then
	// posted an unrelated task and dropped the whole arithmetic chain.
	// Route ownership wins: when the name is in the route table the dictionary
	// must not answer for it.
	static bool SvcRouteOwnsName(const std::string& Key)
	{
		if (gDbgRoutesEl == nullptr) return false;
		if (!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
		if (Key.empty()) return false;
		// 容量 = 元素个数（GetEleOrderSize 已除过 sizeof(Element)）
		unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
		for (unsigned int R = 1; R < RN; R++) {
			Element& RE = GetEleOrder(*gDbgRoutesEl, R);
			if (!ElementOrderSetTest(RE, ElementOrderSet)) continue;
			if (GetEleOrderSize(RE) < 1) continue;
			Element& NmE = GetEleOrder(RE, 0);
			if (NmE.KeySpace == nullptr || NmE.Size == 0) continue;
			std::string N(NmE.KeySpace, NmE.Size);
			while (!N.empty() && N.back() == '\0') N.pop_back();
			if (N == Key) return true;
		}
		return false;
	}

	static bool SvcRouteOwnsKey(Element& MI)
	{
		if (MI.KeySpace == nullptr || MI.Size == 0) return false;
		std::string Key(MI.KeySpace, MI.Size);
		while (!Key.empty() && Key.back() == '\0') Key.pop_back();
		return SvcRouteOwnsName(Key);
	}

	__declspec(noinline) bool SvcBSDMFindSLM(Element& Engine,
		Element& MI, Element& SLMOut)
	{
		if (SvcRouteOwnsKey(MI)) return false;
		__try { return SvcBSDMFindSLMInner(Engine, MI, SLMOut); }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	static std::string DbgDictKeyName(Element& KeyEl, Element& SolSIEl,
		Element& EES, Element* EnvP = nullptr, Element* DSIP = nullptr)
	{
		unsigned int HintCtxU = 0;
		{
			Element DU;
			NewUIntElementFunction(EmptyElement, DU);
			unsigned int DVal = 0;
			if (DSIP != nullptr) {
				try { if (SuperIndexToUIntFunction(*DSIP, DU)) DVal = GetUIntElement(DU); }
				catch (...) { DVal = 0; }
			}
			ReleaseElementFunction(EmptyElement, DU);
			if (DVal > 0x900000u) HintCtxU = DVal - 0x900000u;
			else if (EnvP != nullptr && DVal != 0) CoreKRSResolveKRSContextUInt(*EnvP, DVal, HintCtxU);
		}
		// 若 KeyEl 本身是以 NUL 结尾的可见文本键（如 "UIntAdd\0"、"+\0"），直接取字符串，绝不按 0基 SI 解码
		if (KeyEl.KeySpace != nullptr && KeyEl.Size >= 2 &&
			(unsigned char)KeyEl.KeySpace[KeyEl.Size - 1] == 0u) {
			bool LooksText = true;
			for (unsigned int Bi = 0; Bi + 1 < KeyEl.Size; ++Bi) {
				unsigned char Ch = (unsigned char)KeyEl.KeySpace[Bi];
				if (Ch < 0x20u && Ch != '\t') { LooksText = false; break; }
			}
			if (LooksText) return DbgGbkToUtf8(KeyEl.KeySpace, KeyEl.Size);
		}
		for (int Pass = 0; Pass < 2; Pass++) {
			Element& E = Pass == 0 ? KeyEl : SolSIEl;
			Element UIntE;
			NewUIntElementFunction(EmptyElement, UIntE);
			bool IsSI = false;
			try {
				IsSI = SuperIndexToUIntFunction(E, UIntE) &&
					GetUIntElement(UIntE) != 0 &&
					(Pass == 1 || GetUIntElement(UIntE) >= 0x10000u);
			}
			catch (...) { IsSI = false; }
			if (IsSI) {
				std::string N;
				try { N = DbgObjectShowName(E, GetUIntElement(UIntE), EES, Pass == 1 ? HintCtxU : 0u); }
				catch (...) {}
				ReleaseElementFunction(EmptyElement, UIntE);
				if (!N.empty()) return N;
				continue;
			}
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		if (KeyEl.KeySpace != nullptr && KeyEl.Size > 0)
			return DbgGbkToUtf8(KeyEl.KeySpace, KeyEl.Size);
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		std::string N;
		try {
			if (SuperIndexToUIntFunction(SolSIEl, UIntE)) {
				char HB[24];
				sprintf_s(HB, sizeof(HB), "si:%u", GetUIntElement(UIntE));
				N = HB;
			}
		}
		catch (...) {}
		ReleaseElementFunction(EmptyElement, UIntE);
		return N;
	}

	// 按展示名查字典键元素（拷贝到 KeyOut）；SpecOut 非空时附带
	// 该 SMIM 解法首图 spec 节点的 {DomainTree, RangeTree} 深拷贝对
	// （Pending 父任务参数树模板——深匹配参数测试按形比对）。
	// spec 参数叶绑定回填：叶 {绑定值,参数名} 中绑定值为空时，
	// 按名在解法 SLPD 取 SLPD_BaseInformation（.pi 声明的项键 SI）
	// 回填——部署叶 {ctxSI,项键} 才签出到语境项（空键恒 unbound-
	// wait），同时登录对项键与 vars 绑定同源一致。
	static void DbgFixSpecLeafBinds(Element& Tree, Element& SLPD)
	{
		if (Tree.KeySpace != nullptr && Tree.Size == 0) {
			Element* LP = (Element*)Tree.KeySpace;
			if (LP[0].KeySpace != nullptr || LP[1].KeySpace == nullptr) return;
			Element PP, Addr, BI;
			NewOrderedPairFunction(EmptyElement, PP);
			NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;
			GetEleOrder(PP, 0) |= LP[1];
			GetEleOrder(PP, 1) |= SLPD;
			try {
				SelectSolutionLanguageParameterDictionariesFunction(PP, Addr);
				ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
				GetEleOrder(PP, 0) |= Addr;
				ReadBaseInformationSolutionLanguageParameterDictionariesFunction(PP, BI);
				if (BI.KeySpace != nullptr) {
					DeepCopyElement(BI, LP[0]);
				}
				ZeroElementFunction(EmptyElement, BI);
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
			ReleaseElementFunction(EmptyElement, PP);
			ReleaseElementFunction(EmptyElement, Addr);
			return;
		}
		unsigned int N = GetEleOrderSize(Tree);
		for (unsigned int I = 0; I < N; I++) {
			DbgFixSpecLeafBinds(GetEleOrder(Tree, I), SLPD);
		}
	}

	// 从**已登记的路由表**取 spec 对（不查解法字典）。
//
// 为什么需要：`DbgDictFindKey` 只在方案**已归档进解法字典**时才命中，
// 而 `sandbox.dbg.case` 的被测方案往往只是 `KRS/Data/KRS_Solution/<stem>.lan`
// 里的一份源文件，从没归档过。字典查不到 → `SpecPair` 为空 →
// `DbgSeedSandboxTaskVars` 不执行 → `sandbox.vars` 拿到空数组 →
// 案例跑完了却读不到任何输出槽（实测 `expect=7 got=0 present=false`）。
//
// 路由表里登记的就是同一个 SLM，取它构造 spec 对即可，语义与字典路径一致：
// spec = {DomainTree, RangeTree}，取图1 里 MI 与键名相同的那个节点。
	static bool DbgRouteFindSpec(const std::string& Name, Element* SpecOut)
	{
		if (SpecOut == nullptr) return false;
		if (gDbgRoutesEl == nullptr ||
			!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
		unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
		if (gDbgRoutesCount < RN) RN = gDbgRoutesCount;
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		bool Found = false;
		// 索引 0 保留（与 ServiceRouteDomain 的建表约定一致），从 1 起扫
		for (unsigned int R = 1; R < RN && !Found; R++) {
			Element& RE = GetEleOrder(*gDbgRoutesEl, R);
			if (!ElementOrderSetTest(RE, ElementOrderSet) ||
				GetEleOrderSize(RE) < 2) continue;
			Element& NmEl = GetEleOrder(RE, 0);
			if (NmEl.KeySpace == nullptr || NmEl.Size == 0) continue;
			std::string N((const char*)NmEl.KeySpace, NmEl.Size);
			while (!N.empty() && N.back() == '\0') N.pop_back();
			if (N != Name) continue;
			Element& SLM = GetEleOrder(RE, 1);
			if (SLM.KeySpace == nullptr) continue;
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			using namespace QuestionNode_Struct;
			Element& FMap = GetEleOrder(SLM, SL_FirstMap);
			if (NullElementSetTest(FMap, NullElementSet) || FMap.KeySpace == nullptr) continue;
			unsigned int FEnd = 1;
			try {
				FEnd = GetUIntElement(GetEleOrder(GetEleOrder(FMap, SLNO_Parameter), SLNO_End));
				if (FEnd == 0) FEnd = 1;
			}
			catch (...) { FEnd = 1; }
			Element NIdx, PP, SNode;
			NewUIntElementFunction(EmptyElement, NIdx);
			NewOrderedPairFunction(EmptyElement, PP);
			for (unsigned int FI = 0; FI < FEnd && !Found; FI++) {
				GetUIntElement(NIdx) = FI;
				GetEleOrder(PP, 0) |= NIdx;
				GetEleOrder(PP, 1) |= FMap;
				try { ReadSolutionLanguageNodeOrderFunction(PP, SNode); }
				catch (...) { ZeroElementFunction(EmptyElement, SNode); }
				ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
				if (NullElementSetTest(SNode, NullElementSet)) continue;
				// FEnd==1 时 Fig1 只有一个节点，就是它；多节点才按 MI 比对。
				bool Eq = true;
				if (FEnd > 1) {
					GetEleOrder(PP, 0) |= GetEleOrder(SNode, MapInformation);
					GetEleOrder(PP, 1) |= NmEl;
					try { ElementEqualFunction(PP, BoolE); }
					catch (...) { GetBoolElement(BoolE) = true; }
					ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
					Eq = GetBoolElement(BoolE);
				}
				if (Eq) {
					Element U;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 2;
					UIntNewElementOrderFunction(U, *SpecOut);
					ReleaseElementFunction(EmptyElement, U);
					DeepCopyElementFunction(GetEleOrder(SNode, DomainTree),
						GetEleOrder(*SpecOut, 0));
					DeepCopyElementFunction(GetEleOrder(SNode, RangeTree),
						GetEleOrder(*SpecOut, 1));
					try {
						Element& SLPD = GetEleOrder(SLM, SL_MapParameter);
						DbgFixSpecLeafBinds(GetEleOrder(*SpecOut, 0), SLPD);
						DbgFixSpecLeafBinds(GetEleOrder(*SpecOut, 1), SLPD);
					}
					catch (...) {}
					Found = true;
				}
				ZeroElementFunction(EmptyElement, SNode);
			}
			ReleaseElementFunction(EmptyElement, NIdx);
			ReleaseElementFunction(EmptyElement, PP);
		}
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, BoolE);
		return Found;
	}

	static bool DbgDictFindKey(Element& Env, const std::string& Name,
		Element& KeyOut, Element* SpecOut = nullptr)
	{
		Element BSDM;
		ElementViewGuard GBSDM(BSDM);
		if (!DbgFetchBSDM(Env, BSDM)) return false;
		Element& EES = GetEleOrder(Env, Environment::EES);
		bool Found = false;
		try {
			DbgDictEach(BSDM, [&](Element& DSI, Element& SolSI,
				Element& KeyEl, Element& SMIM) -> bool {
				std::string N;
				try { N = DbgDictKeyName(KeyEl, SolSI, EES, &Env, &DSI); }
				catch (...) {}
				if (N == Name) {
					CopyElementFunction(KeyEl, KeyOut);
					SvcDiagF("[POST] st1 key-copied\n"); fflush(stderr);
					try {
						Element UU; NewUIntElementFunction(EmptyElement, UU);
						unsigned int SolU = SuperIndexToUIntFunction(SolSI, UU) ? GetUIntElement(UU) : 0;
						ReleaseElementFunction(EmptyElement, UU);
						SvcDiagF("[POST] name=%s solsi=%u keysz=%u\n", Name.c_str(), SolU, KeyEl.Size);
						fflush(stderr);
					}
					catch (...) {}
					if (SpecOut != nullptr &&
						!NullElementSetTest(SMIM, NullElementSet)) {
						using namespace SolutionLanguageExplainManager_Struct;
						using namespace SolutionLanguageNodeOrder_Struct;
						using namespace QuestionNode_Struct;
						SvcDiagF("[POST] st2 pre-slm\n"); fflush(stderr);
						Element& SLM = GetEleOrder(SMIM,
							SolutionMatchInformationManager_Struct::SMIM_SolutionManager);
						SvcDiagF("[POST] st3 slm-sz=%u\n", GetEleOrderSize(SLM)); fflush(stderr);
						Element& FMap = GetEleOrder(SLM, SL_FirstMap);
						SvcDiagF("[POST] st4 fmap-null=%d\n",
							(int)NullElementSetTest(FMap, NullElementSet)); fflush(stderr);
						if (!NullElementSetTest(FMap, NullElementSet)) {
							Element NIdx, PP, SNode, BoolE;
							NewUIntElementFunction(EmptyElement, NIdx);
							NewOrderedPairFunction(EmptyElement, PP);
							NewBoolElementFunction(EmptyElement, BoolE);
							SvcDiagF("[POST] st4a news-ok fsz=%u pnull=%d\n",
								GetEleOrderSize(FMap),
								(int)NullElementSetTest(GetEleOrder(FMap, SLNO_Parameter), NullElementSet));
							fflush(stderr);
							unsigned int FEnd = 1;
							try {
								FEnd = GetUIntElement(GetEleOrder(GetEleOrder(
									FMap, SLNO_Parameter), SLNO_End));
								if (FEnd == 0) FEnd = 1;
							}
							catch (...) { FEnd = 1; }
							SvcDiagF("[POST] st5 fend=%u\n", FEnd); fflush(stderr);
							for (unsigned int FI = 0; FI < FEnd; FI++) {
								GetUIntElement(NIdx) = FI;
								GetEleOrder(PP, 0) |= NIdx;
								GetEleOrder(PP, 1) |= FMap;
								try { ReadSolutionLanguageNodeOrderFunction(PP, SNode); }
								catch (...) { ZeroElementFunction(EmptyElement, SNode); }
								ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
								ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
								SvcDiagF("[POST] st6 fi=%u node-null=%d\n", FI,
									(int)NullElementSetTest(SNode, NullElementSet)); fflush(stderr);
								if (NullElementSetTest(SNode, NullElementSet)) continue;
								bool Eq = true;
								if (FEnd > 1) {
									GetEleOrder(PP, 0) |= GetEleOrder(SNode, MapInformation);
									GetEleOrder(PP, 1) |= KeyEl;
									try { ElementEqualFunction(PP, BoolE); }
									catch (...) { GetBoolElement(BoolE) = true; }
									ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
									ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
									Eq = GetBoolElement(BoolE);
								}
								SvcDiagF("[POST] st7 eq=%d\n", (int)Eq); fflush(stderr);
								if (Eq) {
									Element U;
									NewUIntElementFunction(EmptyElement, U);
									GetUIntElement(U) = 2;
									UIntNewElementOrderFunction(U, *SpecOut);
									ReleaseElementFunction(EmptyElement, U);
									DeepCopyElementFunction(GetEleOrder(SNode, DomainTree),
										GetEleOrder(*SpecOut, 0));
									DeepCopyElementFunction(GetEleOrder(SNode, RangeTree),
										GetEleOrder(*SpecOut, 1));
									try {
										Element& SLPD = GetEleOrder(SLM, SL_MapParameter);
										DbgFixSpecLeafBinds(GetEleOrder(*SpecOut, 0), SLPD);
										DbgFixSpecLeafBinds(GetEleOrder(*SpecOut, 1), SLPD);
									}
									catch (...) {}
									ZeroElementFunction(EmptyElement, SNode);
									break;
								}
								ZeroElementFunction(EmptyElement, SNode);
							}
							ReleaseElementFunction(EmptyElement, NIdx);
							ReleaseElementFunction(EmptyElement, PP);
							ReleaseElementFunction(EmptyElement, BoolE);
						}
					}
					Found = true;
					return false;
				}
				return true;
			});
		}
		catch (...) { Found = false; }
		ZeroElementFunction(EmptyElement, BSDM);
		return Found;
	}

	// Drain-redeploy gate: true when the question map still holds a
	// pending node whose MapInformation equals a first-level match key
	// in any BSDM solution dictionary - work the unified catch+construct
	// chain would still consume.
	// Route-keyed variant of DbgPendingDictHit: a live 0x100 pending
	// whose MI matches any DbgRoutes key (route entries [1..n), elem0).
	// Route-registered keys never enter the BSDM dictionary, so the
	// dict-only check misses them and the rearm never fires.
	static bool DbgNodeAntecedentsReady(Element& QFMap, Element& Node, Element& Pair)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		if (NullElementSetTest(Node, NullElementSet) ||
			!ElementOrderSetTest(GetEleOrder(Node, AntecedentQuestionOrder), ElementOrderSet))
			return true;
		Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
		for (unsigned int AI = 0; AI + 1 < GetEleOrderSize(AnteOrd); AI += 2) {
			Element& AE = GetEleOrder(AnteOrd, AI);
			if (NullElementSetTest(AE, NullElementSet)) continue;
			Element ANode;
			ZeroElementFunction(EmptyElement, ANode);
			GetEleOrder(Pair, 0) |= AE;
			GetEleOrder(Pair, 1) |= QFMap;
			try { ReadQuestionFlowMapFunction(Pair, ANode); }
			catch (...) { ANode.KeySpace = nullptr; ANode.Size = 0; }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			if (ANode.KeySpace == nullptr || NullElementSetTest(ANode, NullElementSet)) {
				ZeroElementFunction(EmptyElement, ANode);
				continue;
			}
			unsigned int RawASt = QN_Zero;
			try { RawASt = GetUIntElement(GetEleOrder(ANode, MapActiveState)); }
			catch (...) { RawASt = QN_Zero; }
			unsigned int ASt = RawASt & 0x7;
			ZeroElementFunction(EmptyElement, ANode);
			if ((RawASt & 0x200u) != 0 ||
				(ASt != QN_Processed && ASt != QN_Success && ASt != QN_Zero))
				return false;
		}
		return true;
	}

	static bool DbgPendingRouteHit(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		if (gDbgRoutesEl == nullptr ||
			!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet) ||
			GetEleOrderSize(*gDbgRoutesEl) < 2) return false;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& QFMap = GetEleOrder(Eng, KRSPDZ_QuestionMap);
		Element Addr, Next, Pair, Node, BoolE;
		NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;
		NewUIntElementFunction(EmptyElement, Next);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewBoolElementFunction(EmptyElement, BoolE);
		bool Hit = false;
		unsigned int HitCap = 0x400000u;
		try {
			using namespace QuestionFlowMap_Struct;
			HitCap = GetUIntElement(GetEleOrder(GetEleOrder(QFMap, QFM_Parameter), QFM_End)) + 64;
			if (HitCap > 0x400000u) HitCap = 0x400000u;
		}
		catch (...) {}
		unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
		if (gDbgRoutesCount < RN) RN = gDbgRoutesCount;
		try {
			// 与 DbgCatchScanGuarded 同口径扫三链（Pending / Untractable / Tractable）：
			// 图2 子方案占位（如 MathUIntAdd ... Untractable）落在 UntractableF(0x104)
			// 或晋升到 TractableF(0x102)，也有纯 Pending/Wait 的路由已知方案名占位。
			for (unsigned int ChainSel = 0; ChainSel < 3 && !Hit; ChainSel++) {
				if (ChainSel == 0) FirstPendingQuestionFlowMapFunction(QFMap, Addr);
				else if (ChainSel == 1) FirstUntractableQuestionFlowMapFunction(QFMap, Addr);
				else FirstTractableQuestionFlowMapFunction(QFMap, Addr);
				unsigned int HitIter = 0;
				while (!Hit && GetUIntElement(Addr) != UINT_MAX) {
					if (++HitIter > HitCap) {
						fprintf(stderr, "[CYC] routehit chain=%u addr=%u cap=%u\n",
							ChainSel, GetUIntElement(Addr), HitCap);
						fflush(stderr);
						break;
					}
					GetEleOrder(Pair, 0) |= Addr;
					GetEleOrder(Pair, 1) |= QFMap;
					NextQuestionFlowMapAddressFunction(Pair, Next);
					ZeroElementFunction(EmptyElement, Node);
					try { ReadQuestionFlowMapFunction(Pair, Node); }
					catch (...) { Node.KeySpace = nullptr; Node.Size = 0; }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					if (Node.KeySpace != nullptr && !NullElementSetTest(Node, NullElementSet)) {
						bool Candidate = false;
						try {
							unsigned int RSt = GetUIntElement(GetEleOrder(Node, MapActiveState));
							unsigned int Base = RSt & 0x7;
							bool Settled = (Base == QN_Processed) || (Base == QN_Success) ||
								(Base == QN_Zero);
							if (!Settled) {
								if ((RSt & QN_Inspire) != 0) Candidate = true;
								else if (Base == QN_Pending || Base == QN_Wait) Candidate = true;
							}
						}
						catch (...) { Candidate = false; }
						if (Candidate && DbgNodeAntecedentsReady(QFMap, Node, Pair)) {
							Element& MI = GetEleOrder(Node, MapInformation);
							for (unsigned int R = 1; R < RN && !Hit; R++) {
								Element& RE = GetEleOrder(*gDbgRoutesEl, R);
								if (!ElementOrderSetTest(RE, ElementOrderSet) ||
									GetEleOrderSize(RE) < 2) continue;
								GetEleOrder(Pair, 0) |= MI;
								GetEleOrder(Pair, 1) |= GetEleOrder(RE, 0);
								try { ElementEqualFunction(Pair, BoolE); }
								catch (...) { GetBoolElement(BoolE) = false; }
								ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
								ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
								Hit = GetBoolElement(BoolE);
							}
							if (Hit && BootstrapInspireSemGateOn() &&
								BootstrapInspireSemBusyEl(MI)) {
								Hit = false;
							}
						}
					}
					ZeroElementFunction(EmptyElement, Node);
					GetUIntElement(Addr) = GetUIntElement(Next);
				}
			}
		}
		catch (...) { Hit = false; }
		ZeroElementFunction(EmptyElement, Node);
		ReleaseElementFunction(EmptyElement, Addr);
		ReleaseElementFunction(EmptyElement, Next);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, BoolE);
		return Hit;
	}
	static bool DbgPendingDictHit(Element& Env, Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		Element BSDM;
		ElementViewGuard GBSDM(BSDM);
		if (!DbgFetchBSDM(Env, BSDM)) return false;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& QFMap = GetEleOrder(Eng, KRSPDZ_QuestionMap);
		Element Addr, Next, Pair, Node, BoolE;
		NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;
		NewUIntElementFunction(EmptyElement, Next);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewBoolElementFunction(EmptyElement, BoolE);
		bool Hit = false;
		unsigned int HitCap = 0x400000u;
		try {
			using namespace QuestionFlowMap_Struct;
			HitCap = GetUIntElement(GetEleOrder(GetEleOrder(QFMap, QFM_Parameter), QFM_End)) + 64;
			if (HitCap > 0x400000u) HitCap = 0x400000u;
		}
		catch (...) {}
		try {
			for (unsigned int ChainSel = 0; ChainSel < 3 && !Hit; ChainSel++) {
				if (ChainSel == 0) FirstPendingQuestionFlowMapFunction(QFMap, Addr);
				else if (ChainSel == 1) FirstUntractableQuestionFlowMapFunction(QFMap, Addr);
				else FirstTractableQuestionFlowMapFunction(QFMap, Addr);
				unsigned int HitIter = 0;
				while (!Hit && GetUIntElement(Addr) != UINT_MAX) {
					if (++HitIter > HitCap) {
						fprintf(stderr, "[CYC] dicthit chain=%u addr=%u cap=%u\n",
							ChainSel, GetUIntElement(Addr), HitCap);
						fflush(stderr);
						break;
					}
					GetEleOrder(Pair, 0) |= Addr;
					GetEleOrder(Pair, 1) |= QFMap;
					NextQuestionFlowMapAddressFunction(Pair, Next);
					ZeroElementFunction(EmptyElement, Node);
					try { ReadQuestionFlowMapFunction(Pair, Node); }
					catch (...) { Node.KeySpace = nullptr; Node.Size = 0; }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					bool InspireNode = false;
					if (Node.KeySpace != nullptr && !NullElementSetTest(Node, NullElementSet)) {
						try {
							unsigned int RSt = GetUIntElement(GetEleOrder(Node, MapActiveState));
							unsigned int Base = RSt & 0x7;
							bool Settled = (Base == QN_Processed) || (Base == QN_Success) ||
								(Base == QN_Zero);
							InspireNode = ((RSt & QN_Inspire) != 0) && !Settled;
						}
						catch (...) { InspireNode = false; }
					}
					if (InspireNode && DbgNodeAntecedentsReady(QFMap, Node, Pair)) {
						Element& MI = GetEleOrder(Node, MapInformation);
						std::string MIStr;
						try { MIStr = CalcStreamStr(MI); } catch (...) {}
						if (!MIStr.empty() && BootstrapBranchFilterHasProblem(MIStr)) {
							Hit = true;
						}
						if (!Hit) DbgDictEach(BSDM, [&](Element& DSI, Element& SolSI,
							Element& KeyEl, Element& SMIM) -> bool {
							GetEleOrder(Pair, 0) |= MI;
							GetEleOrder(Pair, 1) |= KeyEl;
							try { ElementEqualFunction(Pair, BoolE); }
							catch (...) { GetBoolElement(BoolE) = false; }
							ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
							ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
							if (GetBoolElement(BoolE)) { Hit = true; return false; }
							return true;
						});
						if (Hit && BootstrapInspireSemGateOn() &&
							BootstrapInspireSemBusyEl(MI)) {
							Hit = false;
						}
					}
					ZeroElementFunction(EmptyElement, Node);
					GetUIntElement(Addr) = GetUIntElement(Next);
				}
			}
		}
		catch (...) { Hit = false; }
		ZeroElementFunction(EmptyElement, Node);
		ZeroElementFunction(EmptyElement, BSDM);
		ReleaseElementFunction(EmptyElement, Addr);
		ReleaseElementFunction(EmptyElement, Next);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, BoolE);
		return Hit;
	}


	// Stream compare: node MapInformation holds the map name bytes
	// (optionally NUL-padded). Used to spot live capture-generation
	// nodes anywhere in the question map.
	static bool DbgMIIs(Element& MI, const char* S)
	{
		unsigned int N = (unsigned int)strlen(S);
		if (MI.KeySpace == nullptr || MI.Size < N) return false;
		if (memcmp(MI.KeySpace, S, N) != 0) return false;
		for (unsigned int I = N; I < MI.Size; I++)
			if (MI.KeySpace[I] != 0) return false;
		return true;
	}

	// Live-generation test for the debug capture chain
	// (DbgCatchKeyedPending->ServiceRouteDomain->BootstrapBuildKeyedSolution).
	// A generation counts as live while any of its nodes sits in a
	// non-terminal state (Tractable/Pending/Wait/TraUntractable) -
	// dead-end Untractable and finished nodes do not suppress rearm.
	static bool DbgCatchGenLive(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		if (gDbgLoopDeployQueued.load() && (gSandboxStepEngine == nullptr || gSandboxStepEngine == &Eng)) {
			return true;
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& QFMap = GetEleOrder(Eng, KRSPDZ_QuestionMap);
		unsigned int End = GetUIntElement(GetEleOrder(
			GetEleOrder(QFMap, QFM_Parameter), QFM_End));
		Element Pair, Node, AU;
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, AU);
		NewUIntElementFunction(EmptyElement, Node);
		bool Live = false;
		try {
			for (unsigned int A = 0; A < End && !Live; A++) {
				GetUIntElement(AU) = A;
				GetEleOrder(Pair, 0) |= AU;
				GetEleOrder(Pair, 1) |= QFMap;
				try { ReadQuestionFlowMapFunction(Pair, Node); }
				catch (...) { ZeroElementFunction(EmptyElement, Node); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (NullElementSetTest(Node, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Node);
					continue;
				}
				Element& MI = GetEleOrder(Node, MapInformation);
				// DbgInspireLoop 全链四节点任一在飞（Tractable/Pending/Wait）
				// 或处于前驱未死的 TraUntractable 时，本代均视为存活——若只看链头
				// DbgCatchKeyedPending，链头刚 Processed 时后继 ServiceRouteDomain /
				// BootstrapBuildKeyedSolution 尚未派发，就会误触发重臂风暴覆盖 BCR/BKDom。
				const bool IsCatchHead = DbgMIIs(MI, "DbgCatchKeyedPending");
				const bool IsCatchStage = IsCatchHead ||
					DbgMIIs(MI, "BootstrapConstructSolution") ||
					DbgMIIs(MI, "ServiceRouteDomain") ||
					DbgMIIs(MI, "BootstrapBuildKeyedSolution");
				if (!IsCatchStage) {
					ZeroElementFunction(EmptyElement, Node);
					continue;
				}
				unsigned int St = 0;
				try { St = GetUIntElement(GetEleOrder(Node, MapActiveState)) & 0x7; }
				catch (...) { St = 0; }
				if (St == QuestionNode_StateCode::QN_Tractable ||
					St == QuestionNode_StateCode::QN_Pending ||
					St == QuestionNode_StateCode::QN_Wait) {
					Live = true;
				}
				else if (St == QuestionNode_StateCode::QN_TraUntractable) {
					bool AnteDead = false;
					try {
						Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
						if (ElementOrderSetTest(AnteOrd, ElementOrderSet)) {
							for (unsigned int AI = 0; AI + 1 < GetEleOrderSize(AnteOrd); AI += 2) {
								Element& AE = GetEleOrder(AnteOrd, AI);
								if (NullElementSetTest(AE, NullElementSet)) continue;
								Element AN;
								ZeroElementFunction(EmptyElement, AN);
								GetEleOrder(Pair, 0) |= AE;
								GetEleOrder(Pair, 1) |= QFMap;
								try { ReadQuestionFlowMapFunction(Pair, AN); }
								catch (...) { AN.KeySpace = nullptr; AN.Size = 0; }
								ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
								ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
								if (AN.KeySpace == nullptr || NullElementSetTest(AN, NullElementSet)) {
									AnteDead = true;
									ZeroElementFunction(EmptyElement, AN);
									break;
								}
								unsigned int ASt = 0;
								try { ASt = GetUIntElement(GetEleOrder(AN, MapActiveState)) & 0x7; }
								catch (...) { ASt = 0; }
								ZeroElementFunction(EmptyElement, AN);
								if (ASt == QuestionNode_StateCode::QN_Untractable) {
									AnteDead = true;
									break;
								}
							}
						}
					}
					catch (...) { AnteDead = false; }
					if (!AnteDead) Live = true;
				}
				ZeroElementFunction(EmptyElement, Node);
			}
		}
		catch (...) { Live = true; }
		ZeroElementFunction(EmptyElement, Node);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, AU);
		return Live;
	}
	// True while any node of the DbgInspireLoop capture chain still
	// exists in the question map. A fresh generation's route/build
	// nodes wait in UntractableF - invisible to TractableF/InFlight
	// checks - but a second generation must not deploy over them
	// (concurrent-generation replace race).
	static bool DbgLoopNodeAlive(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		if (gDbgLoopDeployQueued.load() && (gSandboxStepEngine == nullptr || gSandboxStepEngine == &Eng)) {
			return true;
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& QFMap = GetEleOrder(Eng, KRSPDZ_QuestionMap);
		unsigned int End = GetUIntElement(GetEleOrder(
			GetEleOrder(QFMap, QFM_Parameter), QFM_End));
		Element Pair, Node, AU, PNode;
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, AU);
		bool Alive = false;
		try {
			for (unsigned int A = 0; A < End && !Alive; A++) {
				GetUIntElement(AU) = A;
				GetEleOrder(Pair, 0) |= AU;
				GetEleOrder(Pair, 1) |= QFMap;
				try { ReadQuestionFlowMapFunction(Pair, Node); }
				catch (...) { ZeroElementFunction(EmptyElement, Node); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (NullElementSetTest(Node, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Node);
					continue;
				}
				Element& MI = GetEleOrder(Node, MapInformation);
				if (DbgMIIs(MI, "BootstrapCatchInspire")) {
					// 调试代捕获节点：后继链须含 BootstrapConstructSolution——
					// ServiceLoop 僵尸图的同名捕获节点后继是
					// ServiceRouteDomain/BootstrapBuildKeyedSolution。
					Element& PostOrd = GetEleOrder(Node, PostQuestionOrder);
					unsigned int PSz = ElementOrderSetTest(PostOrd, ElementOrderSet)
						? GetEleOrderSize(PostOrd) : 0;
					for (unsigned int M = 0; M + 1 < PSz && !Alive; M += 2) {
						Element& Tgt = GetEleOrder(PostOrd, M);
						if (Tgt.KeySpace == nullptr ||
							Tgt.Size != sizeof(unsigned int)) continue;
						GetEleOrder(Pair, 0) |= Tgt;
						GetEleOrder(Pair, 1) |= QFMap;
						try { ReadQuestionFlowMapFunction(Pair, PNode); }
						catch (...) { ZeroElementFunction(EmptyElement, PNode); }
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
						if (!NullElementSetTest(PNode, NullElementSet) &&
							DbgMIIs(GetEleOrder(PNode, MapInformation),
								"BootstrapConstructSolution")) {
							Alive = true;
						}
						ZeroElementFunction(EmptyElement, PNode);
					}
				}
				else if (DbgMIIs(MI, "BootstrapConstructSolution")) {
					// 构建节点仅在前驱链读为 BootstrapCatchInspire 时属
					// 调试代——前驱已被移除的孤儿节点是死负载。
					Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
					unsigned int ASz = ElementOrderSetTest(AnteOrd, ElementOrderSet)
						? GetEleOrderSize(AnteOrd) : 0;
					for (unsigned int M = 0; M + 1 < ASz && !Alive; M += 2) {
						Element& Tgt = GetEleOrder(AnteOrd, M);
						if (Tgt.KeySpace == nullptr ||
							Tgt.Size != sizeof(unsigned int)) continue;
						GetEleOrder(Pair, 0) |= Tgt;
						GetEleOrder(Pair, 1) |= QFMap;
						try { ReadQuestionFlowMapFunction(Pair, PNode); }
						catch (...) { ZeroElementFunction(EmptyElement, PNode); }
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
						if (!NullElementSetTest(PNode, NullElementSet) &&
							DbgMIIs(GetEleOrder(PNode, MapInformation),
								"BootstrapCatchInspire")) {
							Alive = true;
						}
						ZeroElementFunction(EmptyElement, PNode);
					}
				}
				ZeroElementFunction(EmptyElement, Node);
			}
		}
		catch (...) { Alive = true; }
		ZeroElementFunction(EmptyElement, Node);
		ZeroElementFunction(EmptyElement, PNode);
		ReleaseElementFunction(EmptyElement, AU);
		ReleaseElementFunction(EmptyElement, Pair);
		return Alive;
	}


	// ServiceInspireLoop zombie-chain purge: the daemon-start
	// ServiceEnginePrepare registers the 13-node service loop into the
	// shared engine SolutionManager. The first replace phase deploys it
	// into the sandbox engine where its shared slots (SemRel/SemOk/...)
	// are empty - the SemRelease head parks at Wait after bounded retries
	// and the successors stay TraUntractable forever. The zombie nodes
	// still view-share the solution tree, so the slot GC (round>=64)
	// leaves dangling views = a permanent AV source. The sandbox engine
	// only runs DbgInspireLoop: logout un-deployed service-loop slots and
	// remove already-injected chain components at inspire.start.
	static bool DbgMIIsServiceLoopOnly(Element& MI)
	{
		// Loop-unique map names (ServiceOrderItem family also appears in
		// routed service solutions - not used as markers).
		static const char* Names[] = {
			"ServiceRouteFilter", "ServiceRequestNext",
			"ServiceRouteMatch", "ServiceRouteDomain" };
		for (unsigned int I = 0; I < sizeof(Names) / sizeof(const char*); I++)
			if (DbgMIIs(MI, Names[I])) return true;
		return false;
	}

	// BFS over Antecedent/PostQuestionOrder pairs collecting the whole
	// link component that contains Start.
	static void DbgCollectLinkComponent(Element& QFMap, Element& Pair,
		Element& AU, unsigned int Start, std::vector<unsigned int>& Out)
	{
		using namespace QuestionNode_Struct;
		Element Node;
		std::vector<unsigned int> Stk;
		Stk.push_back(Start);
		Out.push_back(Start);
		while (!Stk.empty()) {
			unsigned int A = Stk.back();
			Stk.pop_back();
			GetUIntElement(AU) = A;
			GetEleOrder(Pair, 0) |= AU;
			GetEleOrder(Pair, 1) |= QFMap;
			try { ReadQuestionFlowMapFunction(Pair, Node); }
			catch (...) { ZeroElementFunction(EmptyElement, Node); }
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			if (NullElementSetTest(Node, NullElementSet)) {
				ZeroElementFunction(EmptyElement, Node);
				continue;
			}
			for (unsigned int Side = 0; Side < 2; Side++) {
				Element& Ord = GetEleOrder(Node,
					Side == 0 ? AntecedentQuestionOrder : PostQuestionOrder);
				unsigned int OSz = ElementOrderSetTest(Ord, ElementOrderSet)
					? GetEleOrderSize(Ord) : 0;
				for (unsigned int M = 0; M + 1 < OSz; M += 2) {
					Element& Tgt = GetEleOrder(Ord, M);
					if (Tgt.KeySpace == nullptr ||
						Tgt.Size != sizeof(unsigned int)) continue;
					unsigned int TA = GetUIntElement(Tgt);
					if (TA == UINT_MAX) continue;
					bool Seen = false;
					for (unsigned int J = 0; J < Out.size(); J++)
						if (Out[J] == TA) { Seen = true; break; }
					if (!Seen) { Out.push_back(TA); Stk.push_back(TA); }
				}
			}
			ZeroElementFunction(EmptyElement, Node);
		}
	}

	// SEH-wrapped per-lib inspire attach (separate fn: __try cannot
// coexist with object unwinding in the caller).
// 调试会话重置：共享 0xFF00 语境里的引擎构件跨轮复用，上一轮的
// 捕获链节点（ServiceRouteDomain/BootstrapBuildKeyedSolution）会残留在
// 新会话的 Pending 链上，新投递占位符反而脱链——同一 daemon 第二轮
// 恒为“零捕获 + 立即 finished”（[SCN] pend=4/5 残留 + itemsz=2 空项实证）。
// inspire.start 语义上是一次全新调试会话，这里把业务问答流图彻底清空。
static void SandboxResetQuestionMap(Element& Eng)
{
	using namespace KRSPollingDrivenZero_Struct;
	using namespace QuestionFlowMap_Struct;
	BootstrapBranchFilterResetGates();
	try {
		Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
		if (NullElementSetTest(QFM, NullElementSet) || QFM.KeySpace == nullptr ||
			QFM.Size != 3 * sizeof(Element)) return;
		Element& Prm = GetEleOrder(QFM, QFM_Parameter);
		Element& FE = GetEleOrder(QFM, QFM_FEAddress);
		Element& Ord = GetEleOrder(QFM, QFM_Order);
		if (!ElementOrderSetTest(Ord, ElementOrderSet)) return;
		unsigned int Pages = GetEleOrderSize(Ord);
		for (unsigned int P = 0; P < Pages; P++) {
			Element& Pg = GetEleOrder(Ord, P);
			if (!ElementOrderSetTest(Pg, ElementOrderSet)) continue;
			unsigned int N = GetEleOrderSize(Pg);
			for (unsigned int I = 0; I < N; I++)
				ZeroElementFunction(EmptyElement, GetEleOrder(Pg, I));
		}
		if (ElementOrderSetTest(FE, ElementOrderSet)) {
			unsigned int FN = GetEleOrderSize(FE);
			for (unsigned int F = 0; F < FN; F++) {
				Element& FX = GetEleOrder(FE, F);
				if (FX.KeySpace != nullptr && FX.Size == sizeof(unsigned int))
					GetUIntElement(FX) = UINT_MAX;
			}
		}
		if (ElementOrderSetTest(Prm, ElementOrderSet)) {
			Element& PE = GetEleOrder(Prm, QFM_End);
			if (PE.KeySpace != nullptr && PE.Size == sizeof(unsigned int))
				GetUIntElement(PE) = 0;
			if (GetEleOrderSize(Prm) > QFM_LazyNumber) {
				Element& LZ = GetEleOrder(Prm, QFM_LazyNumber);
				if (LZ.KeySpace != nullptr && LZ.Size == sizeof(unsigned int))
					GetUIntElement(LZ) = 0;
			}
		}
		// 同步重置引擎内的解决方案管理器与轮询驱动管理器：若上一会话未跑完即重载/退出，
		// 旧会话残留的解决方案槽位仍记住低地址节点（0..N），会干扰新会话首轮展开与单步分波。
		if (GetEleOrderSize(Eng) > KRSPDZ_SolutionManager) {
			if (!NullElementSetTest(GetEleOrder(Eng, KRSPDZ_SolutionManager), NullElementSet)) {
				try { ReleaseKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Eng, KRSPDZ_SolutionManager)); }
				catch (...) {}
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(Eng, KRSPDZ_SolutionManager));
			try { NewKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Eng, KRSPDZ_SolutionManager)); }
			catch (...) {}
		}
		if (GetEleOrderSize(Eng) > KRSPDZ_PDManager) {
			if (!NullElementSetTest(GetEleOrder(Eng, KRSPDZ_PDManager), NullElementSet)) {
				try { ReleasePollingDrivenManagerFunction(EmptyElement, GetEleOrder(Eng, KRSPDZ_PDManager)); }
				catch (...) {}
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(Eng, KRSPDZ_PDManager));
			try { NewPollingDrivenManagerFunction(EmptyElement, GetEleOrder(Eng, KRSPDZ_PDManager)); }
			catch (...) {}
		}
		fprintf(stderr, "[IST] qmap-reset pages=%u%c", Pages, 10);
		fflush(stderr);
	}
	catch (...) {}
}

static bool DbgAttachLibCore(Element& Engine, Element& BSDM,
	unsigned int EntrySI, unsigned int OffU)
{
	extern bool BootstrapAttachInspireSolutionsFunction(
		Element& Domain, Element& Range);
	Element ND, NR, NU1, NU2, NCnt;
	NewUIntElementFunction(EmptyElement, NCnt);
	GetUIntElement(NCnt) = 4;
	UIntNewElementOrderFunction(NCnt, ND);
	NewUIntElementFunction(EmptyElement, NU1);
	GetUIntElement(NU1) = EntrySI;
	NewUIntElementFunction(EmptyElement, NU2);
	GetUIntElement(NU2) = OffU;
	GetEleOrder(ND, 0) |= Engine;
	GetEleOrder(ND, 1) &= NU1;
	GetEleOrder(ND, 2) &= NU2;
	GetEleOrder(ND, 3) |= BSDM;
	NewUIntElementFunction(EmptyElement, NR);
	bool Ok = false;
	try { Ok = BootstrapAttachInspireSolutionsFunction(ND, NR); }
	catch (...) { Ok = false; }
	ZeroElementFunction(EmptyElement, GetEleOrder(ND, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(ND, 3));
	ReleaseElementFunction(EmptyElement, ND);
	ReleaseElementFunction(EmptyElement, NU1);
	ReleaseElementFunction(EmptyElement, NU2);
	ReleaseElementFunction(EmptyElement, NCnt);
	ReleaseElementFunction(EmptyElement, NR);
	return Ok;
}
static bool DbgAttachLibGuarded(Element& Engine, Element& BSDM,
	unsigned int EntrySI, unsigned int OffU)
{
	__try {
		return DbgAttachLibCore(Engine, BSDM, EntrySI, OffU);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		fprintf(stderr, "[NLB] attach AV entry=%u\n", EntrySI);
		fflush(stderr);
		return false;
	}
}

static void SandboxPurgeServiceLoop(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace KRSSolutionManager_Struct;
		using namespace Solution_Struct;
		using namespace SolutionStateCode;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& QFMap = GetEleOrder(
			GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);
		Element& QMap = GetEleOrder(Eng, KRSPDZ_QuestionMap);
		Element Pair, AU, Node;
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, AU);

		// 1) Pending slots: logout whole solutions whose add-nodes carry a
		//    loop-unique map name - the loop is never injected afterwards.
		try {
			Element& Mgr = GetEleOrder(Eng, KRSPDZ_SolutionManager);
			if (ElementOrderSetTest(Mgr, ElementOrderSet) &&
				GetEleOrderSize(Mgr) > KRSSolutionParameter &&
				ElementOrderSetTest(
					GetEleOrder(Mgr, KRSSolutionParameter), ElementOrderSet) &&
				GetEleOrderSize(GetEleOrder(Mgr, KRSSolutionParameter)) >
					KRSSolutionOrderEnd) {
				unsigned int SEnd = GetUIntElement(GetEleOrder(
					GetEleOrder(Mgr, KRSSolutionParameter),
					KRSSolutionOrderEnd));
				for (unsigned int I = 0; I < SEnd; I++) {
					Element Sol;
					GetUIntElement(AU) = I;
					GetEleOrder(Pair, 0) |= AU;
					GetEleOrder(Pair, 1) |= Mgr;
					try { ReadKRSSolutionManagerFunction(Pair, Sol); }
					catch (...) { ZeroElementFunction(EmptyElement, Sol); }
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					bool Svc = false;
					if (!NullElementSetTest(Sol, NullElementSet) &&
						GetEleOrderSize(Sol) > Solution_AddNode &&
						ElementOrderSetTest(
							GetEleOrder(Sol, Solution_AddNode),
							ElementOrderSet)) {
						Element& AN = GetEleOrder(Sol, Solution_AddNode);
						for (unsigned int J = 0;
							J < GetEleOrderSize(AN) && !Svc; J++) {
							Element& AE = GetEleOrder(AN, J);
							if (AE.KeySpace == nullptr ||
								AE.Size != sizeof(unsigned int)) continue;
							for (unsigned int MapSel = 0; MapSel < 2; MapSel++) {
								Element& RMap = MapSel == 0 ? QFMap : QMap;
								if (NullElementSetTest(RMap, NullElementSet))
									continue;
								GetEleOrder(Pair, 0) |= AE;
								GetEleOrder(Pair, 1) |= RMap;
								try { ReadQuestionFlowMapFunction(Pair, Node); }
								catch (...) {
									ZeroElementFunction(EmptyElement, Node);
								}
								ZeroElementFunction(EmptyElement,
									GetEleOrder(Pair, 0));
								ZeroElementFunction(EmptyElement,
									GetEleOrder(Pair, 1));
								if (!NullElementSetTest(Node, NullElementSet) &&
									DbgMIIsServiceLoopOnly(GetEleOrder(
										Node, MapInformation)))
									Svc = true;
								ZeroElementFunction(EmptyElement, Node);
								if (Svc) break;
							}
						}
					}
					ZeroElementFunction(EmptyElement, Sol);
					if (Svc) {
						GetUIntElement(AU) = I;
						try { LogoutKRSSolutionManagerFunction(AU, Mgr); }
						catch (...) {}
					}
				}
			}
		}
		catch (...) {}

		// 2) Deployed zombie chains: flood-fill the link component of any
		//    marker node and remove every member. A parked QN_Wait head
		//    (bounded construct-retry exhausted, no live PD) is moved off
		//    Wait first so RemoveQuestionFlowMapNode accepts it - skipped
		//    entirely while anything is still in flight.
		bool NoFly = true;
		try { NoFly = (QuestionFlowExecInFlight(Eng) == 0); }
		catch (...) {}
		for (unsigned int MapSel = 0; MapSel < 2; MapSel++) {
			Element& RMap = MapSel == 0 ? QFMap : QMap;
			if (NullElementSetTest(RMap, NullElementSet)) continue;
			if (!ElementOrderSetTest(
				GetEleOrder(RMap, QFM_Parameter), ElementOrderSet)) continue;
			unsigned int End = GetUIntElement(GetEleOrder(
				GetEleOrder(RMap, QFM_Parameter), QFM_End));
			std::vector<unsigned int> Comp;
			for (unsigned int A = 0; A < End; A++) {
				GetUIntElement(AU) = A;
				GetEleOrder(Pair, 0) |= AU;
				GetEleOrder(Pair, 1) |= RMap;
				try { ReadQuestionFlowMapFunction(Pair, Node); }
				catch (...) { ZeroElementFunction(EmptyElement, Node); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (NullElementSetTest(Node, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Node);
					continue;
				}
				bool Marker = DbgMIIsServiceLoopOnly(
					GetEleOrder(Node, MapInformation));
				ZeroElementFunction(EmptyElement, Node);
				if (Marker)
					DbgCollectLinkComponent(RMap, Pair, AU, A, Comp);
			}
			for (unsigned int J = 0; J < Comp.size(); J++) {
				GetUIntElement(AU) = Comp[J];
				GetEleOrder(Pair, 0) |= AU;
				GetEleOrder(Pair, 1) |= RMap;
				try { ReadQuestionFlowMapFunction(Pair, Node); }
				catch (...) { ZeroElementFunction(EmptyElement, Node); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (NullElementSetTest(Node, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Node);
					continue;
				}
				bool Drop = true;
				unsigned int St = GetUIntElement(
					GetEleOrder(Node, MapActiveState)) & 0x7;
				if (St == QN_Wait) {
					if (!NoFly) Drop = false;
					else GetUIntElement(
						GetEleOrder(Node, MapActiveState)) =
						(GetUIntElement(GetEleOrder(Node,
							MapActiveState)) & ~7u) | QN_Untractable;
				}
				ZeroElementFunction(EmptyElement, Node);
				if (!Drop) continue;
				GetUIntElement(AU) = Comp[J];
				try { RemoveQuestionFlowMapNodeFunction(AU, RMap); }
				catch (...) {}
			}
		}
		ReleaseElementFunction(EmptyElement, Node);
		ReleaseElementFunction(EmptyElement, AU);
		ReleaseElementFunction(EmptyElement, Pair);
	}
	// Starved check for the sandbox pump: pending nodes exist but the
	// map can never dispatch again - no tractable/processed nodes,
	// nothing in flight, and no live capture generation (its route/
	// build nodes may be waiting in UntractableF and must run).
	// [FIN] 每步终态判定指纹：闩停条件到底卡在哪一项。
	// 任一为真都会阻止 finished：
	//   rstate（递归机状态，==PDZ_End 才算 GuardEnd）
	//   四链头（UINT_MAX = 空）+ PDManager 槽（end>empty 即未排空）
	//   dicthit/routehit（挂起命中）/ inflight（在飞 PD）/ waitN（孤儿待回收）
	// 业务图停滞 dump：四链全空但 Untractable 非空、PD 池已清、无在飞
	// —— 此时没有任何节点可被推进，必须看清哪一条前驱链断了。
	static void SandboxBizDumpInner(Element& Eng, unsigned int Step);
	// SEH shell: the dump walks every slot page and a stale/empty slot
	// makes a getter deref a null KeySpace ([GV] av=addr=0x0
	// SandboxBizDump+0x1f9). Diagnostics must never break the step.
	__declspec(noinline) static void SandboxBizDump(Element& Eng, unsigned int Step)
	{
		__try { SandboxBizDumpInner(Eng, Step); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[BIZ] av step=%u", Step); fputc(10, stderr); fflush(stderr);
		}
	}
	static void SandboxBizDumpInner(Element& Eng, unsigned int Step)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		try {
			Element& BQ = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(BQ, NullElementSet)) return;
			Element& Param = GetEleOrder(BQ, QFM_Parameter);
			Element& Order = GetEleOrder(BQ, QFM_Order);
			unsigned int End = GetUIntElement(GetEleOrder(Param, QFM_End));
			unsigned int PS = GetUIntElement(GetEleOrder(Param, QFM_PageSize));
			if (PS == 0) PS = 1;
			if (End > 0x1000000u) End = 0x1000000u;
			for (unsigned int I = 0; I < End; I++) {
				unsigned int Pg = I / PS;
				if (Pg >= GetEleOrderSize(Order)) break;
				Element& Page = GetEleOrder(Order, Pg);
				if (!ElementOrderSetTest(Page, ElementOrderSet) ||
					Page.KeySpace == nullptr ||
					I % PS >= GetEleOrderSize(Page)) continue;
				Element& Node = GetEleOrder(Page, I % PS);
				unsigned int St = 0;
				if (!SafeReadQuestionNodeState(Node, St)) continue;
				char MN[64] = {0};
				unsigned int AnteN = 0, PostN = 0;
				try {
					Element& MIE = GetEleOrder(Node, MapInformation);
					if (MIE.KeySpace != nullptr) {
						unsigned int ML = MIE.Size - 1 < 63 ? MIE.Size - 1 : 63;
						memcpy(MN, MIE.KeySpace, ML);
					}
				}
				catch (...) {}
				try {
					Element& A = GetEleOrder(Node, AntecedentQuestionOrder);
					if (!NullElementSetTest(A, NullElementSet)) AnteN = GetEleOrderSize(A);
				}
				catch (...) {}
				char AB[128] = {0}; unsigned int AP2 = 0;
				unsigned int RawSt = 0;
				try { RawSt = GetUIntElement(GetEleOrder(Node, MapActiveState)); } catch (...) {}
				try {
					Element& A2 = GetEleOrder(Node, AntecedentQuestionOrder);
					if (ElementOrderSetTest(A2, ElementOrderSet))
						for (unsigned int AI = 0; AI < GetEleOrderSize(A2) && AI < 8; AI++)
							AP2 += (unsigned int)sprintf_s(AB + AP2, sizeof(AB) - AP2, "%u,",
								GetUIntElement(GetEleOrder(A2, AI)));
				}
				catch (...) {}
				fprintf(stderr, "[BIZ] step=%u a=%u raw=0x%X st=%u ante=[%s] mi=%s" "%c",
					Step, I, RawSt, St, AB, MN, 10);
			}
			fflush(stderr);
		}
		catch (...) {}
	}

	static bool SandboxDbgStarved(Element& Eng);
	static void SandboxFinChkLog(Element& Eng, Element& Domain, unsigned int Step)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace PollingDrivenManager_Struct;
		const unsigned int NU = 0xFFFFFFFFu;
		unsigned int RState = NU, RProc = NU, RPend = NU, RUntr = NU, RTrac = NU;
		unsigned int PDEnd = NU, PDEmpty = NU;
		unsigned int BProc = NU, BPend = NU, BUntr = NU, BTrac = NU, BEnd = 0;
		unsigned int WaitN = 0;
		try {
			// 逐层判空：这几层任一为空时 `GetEleOrder` 返回的是 nullptr+偏移，
			// 解引用即 AV。本函数是"只读观测"，`try/catch` 接不到 SEH，
			// 一次 AV 就会让整个 sandbox.step 返回 false（实测 crumb 停在
			// 62(zombie-done)，之后的 63 与 [ASQ] 一次都不出现）。
			Element& RO = GetEleOrder(Eng, KRSPDZ_RecursionOrder);
			if (RO.KeySpace != nullptr) {
				Element& RSE = GetEleOrder(RO, KRSPDZ_RecursionState);
				if (RSE.KeySpace != nullptr) RState = GetUIntElement(RSE);
				Element& RQ = GetEleOrder(RO, KRSPDZ_RecursionMap);
				if (RQ.KeySpace != nullptr) {
					Element& RFE = GetEleOrder(RQ, QFM_FEAddress);
					if (RFE.KeySpace != nullptr) {
						if (GetEleOrder(RFE, QFM_ProcessedF).KeySpace != nullptr)
							RProc = GetUIntElement(GetEleOrder(RFE, QFM_ProcessedF));
						if (GetEleOrder(RFE, QFM_PendingF).KeySpace != nullptr)
							RPend = GetUIntElement(GetEleOrder(RFE, QFM_PendingF));
						if (GetEleOrder(RFE, QFM_UntractableF).KeySpace != nullptr)
							RUntr = GetUIntElement(GetEleOrder(RFE, QFM_UntractableF));
						if (GetEleOrder(RFE, QFM_TractableF).KeySpace != nullptr)
							RTrac = GetUIntElement(GetEleOrder(RFE, QFM_TractableF));
					}
				}
			}
		}
		catch (...) {}
		try {
			Element& PDM = GetEleOrder(Eng, KRSPDZ_PDManager);
			if (!NullElementSetTest(PDM, NullElementSet) && PDM.KeySpace != nullptr) {
				Element& PPP = GetEleOrder(PDM, PDOrderParameter);
				if (PPP.KeySpace != nullptr) {
					if (GetEleOrder(PPP, PDOrderEnd).KeySpace != nullptr)
						PDEnd = GetUIntElement(GetEleOrder(PPP, PDOrderEnd));
					if (GetEleOrder(PPP, PDOrderEmptySize).KeySpace != nullptr)
						PDEmpty = GetUIntElement(GetEleOrder(PPP, PDOrderEmptySize));
				}
			}
		}
		catch (...) {}
		try {
			Element& BQ = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			// Engine 被换成空壳时，QFM/Order 都是空描述符：裸取子槽即 AV
			// （[STEPAV] crumb=63(finchk-done)）。判空后按"读到零"处理。
			if (NullElementSetTest(BQ, NullElementSet) || BQ.KeySpace == nullptr ||
				GetEleOrderSize(BQ) <= QFM_Order ||
				GetEleOrder(BQ, QFM_Order).KeySpace == nullptr ||
				GetEleOrderSize(BQ) <= QFM_Parameter ||
				GetEleOrder(BQ, QFM_Parameter).KeySpace == nullptr ||
				GetEleOrderSize(BQ) <= QFM_FEAddress ||
				GetEleOrder(BQ, QFM_FEAddress).KeySpace == nullptr ||
				GetEleOrderSize(GetEleOrder(BQ, QFM_FEAddress)) <= QFM_TractableF ||
				GetEleOrderSize(GetEleOrder(BQ, QFM_Parameter)) <= QFM_PageSize) {
				throw 0;
			}
			Element& BFE = GetEleOrder(BQ, QFM_FEAddress);
			BProc = GetUIntElement(GetEleOrder(BFE, QFM_ProcessedF));
			BPend = GetUIntElement(GetEleOrder(BFE, QFM_PendingF));
			BUntr = GetUIntElement(GetEleOrder(BFE, QFM_UntractableF));
			BTrac = GetUIntElement(GetEleOrder(BFE, QFM_TractableF));
			Element& Param = GetEleOrder(BQ, QFM_Parameter);
			Element& Order = GetEleOrder(BQ, QFM_Order);
			BEnd = GetUIntElement(GetEleOrder(Param, QFM_End));
			unsigned int PS = GetUIntElement(GetEleOrder(Param, QFM_PageSize));
			if (PS == 0) PS = 1;
			unsigned int Cap = BEnd > 0x1000000u ? 0x1000000u : BEnd;
			for (unsigned int I = 0; I < Cap; I++) {
				unsigned int Pg = I / PS;
				if (Pg >= GetEleOrderSize(Order)) break;
				Element& Page = GetEleOrder(Order, Pg);
				if (!ElementOrderSetTest(Page, ElementOrderSet) ||
					I % PS >= GetEleOrderSize(Page)) continue;
				unsigned int St = 0;
				if (SafeReadQuestionNodeState(GetEleOrder(Page, I % PS), St) && St == 5) WaitN++;
			}
		}
		catch (...) {}
		bool DH = false, RH = false, BL = false, GL = false, ST = false;
		unsigned int InF = 0;
		try { DH = DbgPendingDictHit(GetEleOrder(Domain, 0), Eng); } catch (...) {}
		try { RH = DbgPendingRouteHit(Eng); } catch (...) {}
		try { BL = SandboxBusinessLive(Eng); } catch (...) {}
		try { GL = DbgCatchGenLive(Eng); } catch (...) {}
		try { ST = SandboxDbgStarved(Eng); } catch (...) {}
		try { InF = QuestionFlowExecInFlight(Eng); } catch (...) {}
		// PD 槽泄漏定位：清单列出未完成的 PD（状态/节点地址/MI）。
		// pdend>pdempty 会让 SandboxEngineDrained 恒假，回收分支永远进不去。
		try {
			using namespace PollingDriven_Struct;
			using namespace PollingDrivenManager_Struct;
			Element& PDM2 = GetEleOrder(Eng, KRSPDZ_PDManager);
			if (!NullElementSetTest(PDM2, NullElementSet)) {
				unsigned int End2 = GetUIntElement(GetEleOrder(GetEleOrder(PDM2, PDOrderParameter), PDOrderEnd));
				unsigned int Cap2 = End2 > 8 ? 8 : End2;
				for (unsigned int I = 0; I < Cap2; I++) {
					Element UU, P2, B2, PDE;
					NewUIntElementFunction(EmptyElement, UU);
					NewBoolElementFunction(EmptyElement, B2);
					NewOrderedPairFunction(EmptyElement, P2);
					GetUIntElement(UU) = I;
					GetEleOrder(P2, 0) |= UU;
					GetEleOrder(P2, 1) |= PDM2;
					int R2 = -1;
					bool Cmp2 = false;
					unsigned int St2 = 0xFFFFFFFFu, NodeA = 0xFFFFFFFFu, NodeSt = 0xFFFFFFFFu;
					char MN[64] = {0};
					try {
						ReadPollingDrivenManagerFunction(P2, PDE);
						if (!NullElementSetTest(PDE, NullElementSet)) {
							PollingDrivenComplateTestFunction(PDE, B2);
							Cmp2 = GetBoolElement(B2);
							try { St2 = GetUIntElement(GetEleOrder(PDE, PD_State)); } catch (...) {}
							try {
								Element& QN2 = GetEleOrder(PDE, PD_QuestionNode);
								{
									Element A2;
									NewUIntElementFunction(EmptyElement, A2);
									try {
										SuperIndexToUIntFunction(GetEleOrder(QN2, QuestionNode_Struct::SuperIndex), A2);
										NodeA = GetUIntElement(A2);
									}
									catch (...) {}
									ReleaseElementFunction(EmptyElement, A2);
								}
								NodeSt = GetUIntElement(GetEleOrder(QN2, QuestionNode_Struct::MapActiveState));
								Element& MIE2 = GetEleOrder(QN2, QuestionNode_Struct::MapInformation);
								if (MIE2.KeySpace != nullptr) {
									unsigned int MN2 = MIE2.Size - 1 < 63 ? MIE2.Size - 1 : 63;
									memcpy(MN, MIE2.KeySpace, MN2);
								}
							}
							catch (...) {}
							R2 = Cmp2 ? 1 : 0;
						}
						else R2 = 2;
					}
					catch (...) { R2 = -1; }
					fprintf(stderr, "[FIN] pdslot i=%u r=%d st=%d naddr=%d nst=%d mi=%s" "%c",
						I, R2, (int)St2 == -1 ? -1 : (int)St2,
						(int)NodeA == -1 ? -1 : (int)NodeA,
						(int)NodeSt == -1 ? -1 : (int)NodeSt, MN, 10);
					fflush(stderr);
					ZeroElementFunction(EmptyElement, GetEleOrder(P2, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(P2, 1));
					ReleaseElementFunction(EmptyElement, P2);
					ReleaseElementFunction(EmptyElement, UU);
					ReleaseElementFunction(EmptyElement, B2);
					ZeroElementFunction(EmptyElement, PDE);
				}
			}
		}
		catch (...) {}
		if ((BTrac == 0xFFFFFFFFu && PDEnd == PDEmpty &&
			(BPend != 0xFFFFFFFFu || BUntr != 0xFFFFFFFFu)) ||
			(SvcDiagOn() && Step % 40 == 20)) {
			static unsigned int LastBizDump = 0xFFFFFFFFu;
			if (LastBizDump == 0xFFFFFFFFu || Step - LastBizDump >= 20) {
				LastBizDump = Step;
				SandboxBizDump(Eng, Step);
			}
		}
		fprintf(stderr,
			"[FIN] chk step=%u rstate=%u rproc=%d rpend=%d runtr=%d rtrac=%d "
			"pdend=%d pdempty=%d bend=%u bproc=%d bpend=%d buntr=%d btrac=%d "
			"wait=%u dicthit=%d routehit=%d live=%d gen=%d starved=%d inflight=%u\n",
			Step, RState,
			(int)RProc == -1 ? -1 : (int)RProc, (int)RPend == -1 ? -1 : (int)RPend,
			(int)RUntr == -1 ? -1 : (int)RUntr, (int)RTrac == -1 ? -1 : (int)RTrac,
			(int)PDEnd == -1 ? -1 : (int)PDEnd, (int)PDEmpty == -1 ? -1 : (int)PDEmpty,
			BEnd,
			(int)BProc == -1 ? -1 : (int)BProc, (int)BPend == -1 ? -1 : (int)BPend,
			(int)BUntr == -1 ? -1 : (int)BUntr, (int)BTrac == -1 ? -1 : (int)BTrac,
			WaitN, (int)DH, (int)RH, (int)BL, (int)GL, (int)ST, InF);
		fflush(stderr);
	}

	// 只读观测的 SEH 壳。
	//
	// `SandboxFinChkLog` 要遍历引擎、递归序、PD 池和节点槽，全是链式
	// `GetEleOrder`；它内部的 try/catch 只能接 C++ 异常，接不到访问违例。
	// 一次 AV 会让整个 `sandbox.step` 返回 false——实测表现为 crumb 停在
	// 62(zombie-done)、后面的 63 和 [ASQ] 一次都不出现，而调用方只看到
	// "step 失败"，看不出是观测函数自己崩的。
	// 它只是诊断，丢掉一轮观测远好过丢掉整步。
	__declspec(noinline) static void SandboxFinChkGuarded(Element& Eng, Element& Domain, unsigned int Step)
	{
		__try {
			SandboxFinChkLog(Eng, Domain, Step);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[FINse] chk-av code=0x%08X%c",
				(unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
		}
	}

	static bool SandboxDbgStarved(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		try {
			if (!ElementOrderSetTest(Eng, ElementOrderSet) ||
				Eng.KeySpace == nullptr ||
				GetEleOrderSize(Eng) <= KRSPDZ_QuestionMap)
				return false;
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet) || QFM.KeySpace == nullptr ||
				!ElementOrderSetTest(QFM, ElementOrderSet) ||
				GetEleOrderSize(QFM) <= QFM_FEAddress)
				return false;
			Element& FE = GetEleOrder(QFM, QFM_FEAddress);
			if (FE.KeySpace == nullptr || !ElementOrderSetTest(FE, ElementOrderSet) ||
				GetEleOrderSize(FE) <= QFM_TractableF)
				return false;
			if (GetUIntElement(GetEleOrder(FE, QFM_TractableF)) != UINT_MAX ||
				GetUIntElement(GetEleOrder(FE, QFM_ProcessedF)) != UINT_MAX)
				return false;
			if (QuestionFlowExecInFlight(Eng) != 0) return false;
			return !DbgCatchGenLive(Eng);
		}
		catch (...) { return false; }
	}

	// Wait 孤儿回收：等待型 PD 在 PDMain 执行期间**不入 PDManager**，
	// 构造失败重试窗（90s/512）耗尽后节点永久驻 QN_Wait——链头僵死、
	// 后继全 TraUntractable，AllotPD 每轮只把 head 读一遍就跳过
	// （[ALOT] head 恒定 + [PDM] enter 零次 实证）。
	// 四条件同时满足才复位，避免误伤合法在飞的等待型 PD：
	//   ① 本步零派单（PDZAllotSeq 未推进）② 派单线程不忙
	//   ③ PDManager 无在册槽（排除已完成待收割）④ 连续 Wait 超过 2s
	static std::map<unsigned int, unsigned long long>& SandboxWaitSeenMap()
	{
		static std::map<unsigned int, unsigned long long> M;
		return M;
	}
	// 僵尸占位符回收：0x103（Pending|Inspire）占位符只有被捕获链消费
	// 才有意义（消费时建模型路径就把它标成 QN_Processed|0x100）。当捕获
	// 代已全部退出、无在飞 PD、派单空闲，且路由/字典都不再命中时，
	// 没有任何实例会来认领它——它永久驻留 Pending 链，自己注入子链
	// 的后继全部 TraUntractable，业务图永不排空、finished 永不闩停，
	// 并且链尾 BootstrapSemRelease 永远不跑→信号量长期占用（同键后续
	// 抛链全被 catch-skip busy 挡住）。按「已消费」语义打墓碑，
	// 后继由 PushBack 正常推进。宽限 2s + 全局空闲双门控，避免误收刚投递的占位。
	static std::map<unsigned int, unsigned long long>& SandboxZombieSeenMap()
	{
		static std::map<unsigned int, unsigned long long> M;
		return M;
	}

	// Forward decl: defined further down; used by the per-node catchability
	// re-check in the zombie reaper.
	static bool CalcRouteFindKey(const std::string& Name, Element& KeyOut);

	static unsigned int SandboxZombiePlaceholderReap(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace PollingDrivenManager_Struct;
		if (!QuestionFlowMapMutex.try_lock()) return 0;
		if (SvcDiagOn()) {
			fprintf(stderr, "[ZRe] locked%c", 10); fflush(stderr);
		}
		struct QFMUnl { ~QFMUnl() { QuestionFlowMapMutex.unlock(); } } Unl;
		unsigned int N = 0;
		unsigned long long Now = GetTickCount64();
		std::map<unsigned int, unsigned long long>& Seen = SandboxZombieSeenMap();
		try {
			// 双门控：PD 池已清 + 无在飞执行 + 无活捕获代。
			Element& PDM = GetEleOrder(Eng, KRSPDZ_PDManager);
			if (!NullElementSetTest(PDM, NullElementSet)) {
				unsigned int PDEnd = GetUIntElement(GetEleOrder(
					GetEleOrder(PDM, PDOrderParameter), PDOrderEnd));
				unsigned int PDEmpty = GetUIntElement(GetEleOrder(
					GetEleOrder(PDM, PDOrderParameter), PDOrderEmptySize));
				if (PDEnd > PDEmpty) return 0;
			}
			if (QuestionFlowExecInFlight(Eng) != 0) return 0;
			if (DbgCatchGenLive(Eng)) return 0;
			// 派单空闲判据用「序号长时间无推进」而非忙标志——
			// busy 标志本身会漏掉卡住，把回收器永久挡住。
			{
				static unsigned long long ZLastSeq = 0xFFFFFFFFFFFFFFFFull;
				static unsigned long long ZLastMove = 0;
				unsigned long long Seq = PDZAllotSeq;
				if (Seq != ZLastSeq) { ZLastSeq = Seq; ZLastMove = Now; }
				else if (Now - ZLastMove < 3000ull) return 0;
			}
			if (DbgPendingRouteHit(Eng)) return 0;
			{
				Element FakeEnv, FU;
				NewUIntElementFunction(EmptyElement, FU);
				GetUIntElement(FU) = 1;
				UIntNewElementOrderFunction(FU, FakeEnv);
				GetEleOrder(FakeEnv, 0) |= GetEleOrder(Eng, KRSPDZ_EES);
				ReleaseElementFunction(EmptyElement, FU);
				bool DH = DbgPendingDictHit(FakeEnv, Eng);
				ZeroElementFunction(EmptyElement, GetEleOrder(FakeEnv, 0));
				ReleaseElementFunction(EmptyElement, FakeEnv);
				if (DH) return 0;
			}
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return 0;
			Element& Param = GetEleOrder(QFM, QFM_Parameter);
			Element& Order = GetEleOrder(QFM, QFM_Order);
			unsigned int End = GetUIntElement(GetEleOrder(Param, QFM_End));
			unsigned int PS = GetUIntElement(GetEleOrder(Param, QFM_PageSize));
			if (PS == 0) PS = 1;
			if (End > 0x1000000u) End = 0x1000000u;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			for (unsigned int I = 0; I < End; I++) {
				unsigned int Pg = I / PS;
				if (Pg >= GetEleOrderSize(Order)) break;
				Element& Page = GetEleOrder(Order, Pg);
				if (!ElementOrderSetTest(Page, ElementOrderSet) ||
					I % PS >= GetEleOrderSize(Page)) continue;
				Element& Node = GetEleOrder(Page, I % PS);
				unsigned int St = 0;
				if (!SafeReadQuestionNodeState(Node, St) || (St & 0x107) != 0x103) {
					Seen.erase(I);
					continue;
				}
				auto It = Seen.find(I);
				if (It == Seen.end()) { Seen[I] = Now; continue; }
				if (Now - It->second < 2000ull) continue;
				// Per-node catchability re-check. The chain-level guards above
				// (DbgPendingRouteHit / DbgPendingDictHit) are sampled once per
				// pass; under sibling contention the chain can look drained at
				// that instant and the reap then buries a placeholder whose key
				// IS still serviceable. It gets flipped to Processed without ever
				// being captured or built -- the "posted ret=1, never built"
				// jitter. Re-ask per node and leave live keys alone.
				{
					bool StillCatchable = false;
					try {
						std::string ZK = CalcStreamStr(
							GetEleOrder(Node, QuestionNode_Struct::MapInformation));
						if (!ZK.empty()) {
							Element ZPostKey;
							try { StillCatchable = CalcRouteFindKey(ZK, ZPostKey); }
							catch (...) { StillCatchable = false; }
							if (!StillCatchable) {
								Element ZEnv, ZSpec;
								Element& ZEES = GetEleOrder(Eng, KRSPDZ_EES);
								Element ZU;
								NewUIntElementFunction(EmptyElement, ZU);
								GetUIntElement(ZU) = 8;
								UIntNewElementOrderFunction(ZU, ZEnv);
								GetEleOrder(ZEnv, 0) |= ZEES;
								try { StillCatchable = DbgDictFindKey(ZEnv, ZK, ZPostKey, &ZSpec); }
								catch (...) { StillCatchable = false; }
								ZeroElementFunction(EmptyElement, GetEleOrder(ZEnv, 0));
								ReleaseElementFunction(EmptyElement, ZEnv);
								ReleaseElementFunction(EmptyElement, ZU);
								ReleaseElementFunction(EmptyElement, ZPostKey);
								ReleaseElementFunction(EmptyElement, ZSpec);
							}
						}
					}
					catch (...) { StillCatchable = false; }
					if (StillCatchable) { Seen[I] = Now; continue; }
				}
				GetUIntElement(U) = QN_Processed | (St & ~0x7u);
				SetQuestionNodeStateFunction(U, Node);
				Seen.erase(It);
				N++;
				if (SvcDiagOn()) {
					fprintf(stderr, "[ZPB] reap a=%u raw=0x%X" "%c", I, St, 10);
					fflush(stderr);
				}
			}
			ReleaseElementFunction(EmptyElement, U);
		}
		catch (...) {}
		return N;
	}

	static unsigned int SandboxWaitOrphanRecover(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace PollingDrivenManager_Struct;
		if (!QuestionFlowMapMutex.try_lock()) return 0;
		struct QFMUnl { ~QFMUnl() { QuestionFlowMapMutex.unlock(); } } Unl;
		extern std::recursive_mutex SolutionManagerMutex;
		if (!SolutionManagerMutex.try_lock()) return 0;
		struct SLMUnl { ~SLMUnl() { SolutionManagerMutex.unlock(); } } UnlSlm;
		unsigned int N = 0;
		unsigned long long Now = GetTickCount64();
		std::map<unsigned int, unsigned long long>& Seen = SandboxWaitSeenMap();
		try {
			Element& PDM = GetEleOrder(Eng, KRSPDZ_PDManager);
			if (!NullElementSetTest(PDM, NullElementSet)) {
				unsigned int PDEnd = GetUIntElement(GetEleOrder(
					GetEleOrder(PDM, PDOrderParameter), PDOrderEnd));
				unsigned int PDEmpty = GetUIntElement(GetEleOrder(
					GetEleOrder(PDM, PDOrderParameter), PDOrderEmptySize));
				if (PDEnd > PDEmpty) return 0;
			}
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return 0;
			Element& Param = GetEleOrder(QFM, QFM_Parameter);
			Element& Order = GetEleOrder(QFM, QFM_Order);
			unsigned int End = GetUIntElement(GetEleOrder(Param, QFM_End));
			unsigned int PS = GetUIntElement(GetEleOrder(Param, QFM_PageSize));
			if (PS == 0) PS = 1;
			if (End > 0x1000000u) End = 0x1000000u;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			for (unsigned int I = 0; I < End; I++) {
				unsigned int Pg = I / PS;
				if (Pg >= GetEleOrderSize(Order)) break;
				Element& Page = GetEleOrder(Order, Pg);
				if (!ElementOrderSetTest(Page, ElementOrderSet) ||
					I % PS >= GetEleOrderSize(Page)) continue;
				Element& Node = GetEleOrder(Page, I % PS);
				unsigned int St = 0;
				if (!SafeReadQuestionNodeState(Node, St) || St != QN_Wait) {
					Seen.erase(I);
					continue;
				}
				auto It = Seen.find(I);
				if (It == Seen.end()) { Seen[I] = Now; continue; }
				if (Now - It->second < 2000ull) continue;
				GetUIntElement(U) = QN_Tractable;
				SetQuestionNodeStateFunction(U, Node);
				Seen.erase(It);
				N++;
			}
			ReleaseElementFunction(EmptyElement, U);
		}
		catch (...) {}
		return N;
	}

static void DbgMakeBytesE(const char* Data, unsigned int Size, Element& Out);



	// 停顿归因指纹：一次 step 超过阈值时打印"卡在哪个相位、卡在哪个节点、
	// 这个节点是宿主原生算子还是脚本占位"。
	// 判读口径：native=1 且 crumb 在 wait/拿锁相位 → 系统层；native=0（MI 不在
	// SvcPMapTable）→ 脚本层（占位未被替换，或 .lan 签名/参数不匹配）。
	static void SvcStallFingerprint(unsigned long long Ms, Element* EngP)
	{
		unsigned int Inf = 0, Live = 0, A = UINT_MAX, MIsz = 0;
		char MI[64] = { 0 };
		bool Native = false;
		if (EngP != nullptr) {
			try { Inf = QuestionFlowExecInFlight(*EngP); } catch (...) {}
			try { Live = SandboxBusinessLive(*EngP) ? 1 : 0; } catch (...) {}
			try {
				extern unsigned int PDZDiagLastAllotNode();
				A = PDZDiagLastAllotNode();
			}
			catch (...) { A = UINT_MAX; }
			if (A != UINT_MAX) {
				std::unique_lock<std::recursive_mutex> QLK(QuestionFlowMapMutex, std::try_to_lock);
				if (QLK.owns_lock()) try {
					using namespace KRSPollingDrivenZero_Struct;
					Element& QFM = GetEleOrder(*EngP, KRSPDZ_QuestionMap);
					Element Pair, Node, AU;
					NewOrderedPairFunction(EmptyElement, Pair);
					NewUIntElementFunction(EmptyElement, AU);
					GetUIntElement(AU) = A;
					GetEleOrder(Pair, 0) |= AU;
					GetEleOrder(Pair, 1) |= QFM;
					try { ReadQuestionFlowMapFunction(Pair, Node); }
					catch (...) { ZeroElementFunction(EmptyElement, Node); }
					Element& M = GetEleOrder(Node,
						QuestionNode_Struct::MapInformation);
					MIsz = M.Size;
					if (M.KeySpace != nullptr && M.Size > 0) {
						unsigned int N = M.Size < 63 ? M.Size : 63;
						for (unsigned int I = 0; I < N; I++) {
							char C = M.KeySpace[I];
							MI[I] = (C >= 32 && C < 127) ? C : '.';
						}
						MI[N] = 0;
					}
					ZeroElementFunction(EmptyElement, Node);
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
					ReleaseElementFunction(EmptyElement, Pair);
					ReleaseElementFunction(EmptyElement, AU);
				}
				catch (...) {}
			}
		}
		if (MI[0] != 0) {
			unsigned int CN = sizeof(SvcPMapTable) / sizeof(SvcPMapTable[0]);
			for (unsigned int I = 0; I < CN; I++) {
				if (SvcPMapTable[I].Name != nullptr &&
					strcmp(SvcPMapTable[I].Name, MI) == 0) { Native = true; break; }
			}
		}
		fprintf(stderr,
			"[STALL] ms=%llu crumb=%lu(%s) allot=%lu(%s) node=%u mi=%s misz=%u"
			" native=%d inflight=%u live=%u%c",
			Ms, gSvcPumpCrumb, SvcPumpCrumbText(),
			gSvcAllotCrumb, SvcAllotCrumbText(), A, MI, MIsz,
			Native ? 1 : 0, Inf, Live, 10);
		fflush(stderr);
	}

	// 步进看门狗：硬阻塞时函数不返回，泵内探针也到不了（实测卡在
	// SandboxPhaseSafe 的某个相位里）。起一个只看计时的线程，到点就抓指纹，
	// 这样"卡住"也能归因：crumb/allot-crumb 指出相位，native 指出是宿主
	// 算子还是脚本占位。
	static std::atomic<int> gStepInflight{ 0 };
	static std::atomic<int> gStepStallLogged{ 0 };
	static volatile unsigned long long gStepStartMs = 0;
	static volatile LONG gStepWatchdogStarted = 0;

	// 看门狗的附加读数单独成函数：本文件里含 __try 的函数不允许混入
	// 需要 C++ 展开的局部对象（C2712/C2713），所以 try/catch 挪到这里。
	__declspec(noinline) static void SvcStallRawExtra(long& QId, long& QCnt,
		unsigned long& ATid, int& ABusy, unsigned int& AStage,
		char* AMI, size_t AMICap)
	{
		QId = -1; QCnt = 0; ATid = 0; ABusy = 0; AStage = 0;
		if (AMI != nullptr && AMICap > 0) AMI[0] = 0;
		try { QuestionFlowMapRawSnap(QId, QCnt); } catch (...) {}
		try {
			extern unsigned long SvcSandboxAllotWorkerTid();
			extern bool SvcSandboxAllotBusyFlag();
			ATid = SvcSandboxAllotWorkerTid();
			ABusy = SvcSandboxAllotBusyFlag() ? 1 : 0;
		}
		catch (...) {}
		try {
			extern unsigned int PDZDiagAllotStage();
			AStage = PDZDiagAllotStage();
		}
		catch (...) {}
		try {
			extern const char* PDZDiagAllotMI();
			const char* S = PDZDiagAllotMI();
			if (S != nullptr && AMI != nullptr && AMICap > 1) {
				size_t I = 0;
				for (; S[I] != 0 && I + 1 < AMICap; I++)
					AMI[I] = (S[I] >= 32 && S[I] < 127) ? S[I] : '?';
				AMI[I] = 0;
			}
		}
		catch (...) {}
		try {
			extern unsigned int PollingDrivenMainStageGet();
			AStage = (AStage << 8) | (PollingDrivenMainStageGet() & 0xFFu);
		}
		catch (...) {}
		try {
			extern unsigned int BsDiagStageGet();
			AStage = (AStage << 8) | (BsDiagStageGet() & 0xFFu);
		}
		catch (...) {}
	}

	static DWORD WINAPI SvcStepWatchdogProc(LPVOID)
	{
		for (;;) {
			Sleep(2000);
			if (gStepInflight.load() == 0) continue;
			if (gStepStartMs == 0) continue;
			unsigned long long El = GetTickCount64() - gStepStartMs;
			if (El < 20000ull) continue;
			if (gStepStallLogged.exchange(1) != 0) continue;
			// 先打**无锁**指纹：泵卡住时通常正持 QFM 锁，带锁的详细探针会
			// 跟着一起阻塞（实测一条都打不出来）。这里只读 volatile 全局
			// 与 SRW 簿记字段（qfm=<持有 tid>/<深度>）。
			long QId = -1, QCnt = 0;
			unsigned long ATid = 0;
			int ABusy = 0;
			unsigned int AStage = 0;
			char AMI[64];
			SvcStallRawExtra(QId, QCnt, ATid, ABusy, AStage, AMI, sizeof(AMI));
			fprintf(stderr,
				"[STALL-RAW] ms=%llu crumb=%lu(%s) allot=%lu(%s)"
				" qfm=%ld/%ld pump=%lu allotTid=%lu allotBusy=%d stg=%u/%u/%u mi=%s%c",
				El, gSvcPumpCrumb, SvcPumpCrumbText(),
				gSvcAllotCrumb, SvcAllotCrumbText(),
				QId, QCnt, gSvcPumpTid, ATid, ABusy,
				AStage >> 16, (AStage >> 8) & 0xFFu, AStage & 0xFFu, AMI, 10);
			fflush(stderr);
			__try { SvcStallFingerprint(El, gSandboxStepEngine); }
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}
		return 0;
	}

	static void SvcStepWatchdogEnsure()
	{
		if (InterlockedCompareExchange(&gStepWatchdogStarted, 1, 0) != 0) return;
		HANDLE H = CreateThread(nullptr, 0, SvcStepWatchdogProc, nullptr, 0, nullptr);
		if (H != nullptr) CloseHandle(H);
	}

	// ===== 图2 占位的运行期自解析 =====
	// 症状：深层子方案的占位节点（MI = 另一个方案名）既不在路由表、也不在
	// BSDM 字典里 —— 捕获器两路都无命中，于是整条链在第一个占位处静止，
	// 表现为"step 有回包但 qflow 不再变化"，而不是任何一条错误日志。
	// 以前靠系统调试前端每步 register 一条来补路由，既慢（每次一趟交换 +
	// 一次 .lan 编译）又不稳（重复登记/容量满/与泵竞争）。
	// 这里把"占位 MI 就是方案名"这一句话变成运行期事实：泵短暂持锁收集
	// Pending 且 0x103 的节点名，解锁后按名物化（编译 .lan/.pi）并写回路由表。
	// 未命中的名字进黑名单，避免每轮重复 IO。
	static std::set<std::string>& DbgPrefetchMissSet()
	{
		static std::set<std::string> S;
		return S;
	}

	static void SvcClearDbgPrefetchMissCallback()
	{
		DbgPrefetchMissSet().clear();
	}
	namespace {
		struct SvcInstallLcClearHook {
			SvcInstallLcClearHook() { KBLifecycleSetSandboxClearMissFn(&SvcClearDbgPrefetchMissCallback); }
		} gSvcInstallLcClearHook;
	}

	static unsigned int DbgCollectPendingInspireMI(Element& Eng,
		std::vector<std::string>& Out, unsigned int Cap)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		std::unique_lock<std::recursive_mutex> LK(QuestionFlowMapMutex, std::try_to_lock);
		if (!LK.owns_lock()) return 0;
		unsigned int N = 0;
		try {
			Element& QF = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			// 形状闸：Engine 若被别的算子换成了空壳/异构视图，
			// `GetEleOrder(Eng, QuestionMap)` 取到的描述符就读不动，
			// 后面 First*QuestionFlowMap 会在泵的 prefetch 相位里 AV
			// （[STEPAV] crumb=40(prefetch)）。这里判空即返回 0。
			if (NullElementSetTest(QF, NullElementSet) ||
				QF.KeySpace == nullptr ||
				GetEleOrderSize(QF) <= QFM_FEAddress ||
				GetEleOrder(QF, QFM_FEAddress).KeySpace == nullptr ||
				GetEleOrderSize(GetEleOrder(QF, QFM_FEAddress)) <= QFM_PendingF) {
				return 0;
			}
			Element Addr, Next, Pair, Node;
			NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;
			NewUIntElementFunction(EmptyElement, Next);
			NewOrderedPairFunction(EmptyElement, Pair);
			for (unsigned int ChainSel = 0; ChainSel < 2; ChainSel++) {
				if (ChainSel == 0) FirstPendingQuestionFlowMapFunction(QF, Addr);
				else FirstUntractableQuestionFlowMapFunction(QF, Addr);
				unsigned int Walk = 0;
			while (GetUIntElement(Addr) != UINT_MAX && N < Cap) {
				if (Walk++ > 8192) break;
				GetEleOrder(Pair, 0) |= Addr;
				GetEleOrder(Pair, 1) |= QF;
				NextQuestionFlowMapAddressFunction(Pair, Next);
				ZeroElementFunction(EmptyElement, Node);
				try { ReadQuestionFlowMapFunction(Pair, Node); }
				catch (...) { ZeroElementFunction(EmptyElement, Node); }
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				if (!NullElementSetTest(Node, NullElementSet)) {
					unsigned int St = 0;
					bool StOk = false;
					try {
						St = GetUIntElement(GetEleOrder(Node, MapActiveState));
						StOk = true;
					}
					catch (...) { StOk = false; }
					// 0x103 = 投递占位；0x104 = 图2 声明 Untractable 的
					// 图内占位（深层子方案的常态形态）。只收 0x103 会漏掉
					// 第二层起的全部占位，它们既不在路由表也不在字典，
					// 于是永远等不到替换（ParadigmConclusionDerive /
					// ParadigmStep 这类深层卡点）。
					if (StOk && ((St & 0x107) == 0x103 ||
						(ChainSel == 1 && (St & 0x107) == 0x104))) {
						std::string MI;
						try {
							Element& MIE = GetEleOrder(Node, MapInformation);
							if (MIE.KeySpace != nullptr && MIE.Size > 0) {
								MI.assign(MIE.KeySpace, MIE.Size);
								while (!MI.empty() && MI.back() == '\0') MI.pop_back();
							}
						}
						catch (...) {}
						if (!MI.empty()) { Out.push_back(MI); N++; }
					}
				}
				ZeroElementFunction(EmptyElement, Node);
				GetUIntElement(Addr) = GetUIntElement(Next);
			}
			}
			ReleaseElementFunction(EmptyElement, Addr);
			ReleaseElementFunction(EmptyElement, Next);
			ReleaseElementFunction(EmptyElement, Pair);
		}
		catch (...) {}
		return N;
	}

	// 每轮最多物化 MaxAdd 个（单次 .lan 编译是毫秒级，逐个摊薄不拖慢一步）。
	// 2 → 6：深层子链一层可能同时露出 4~6 个占位，限 2 会让"每轮只补两条路由"
	// 成为新瓶颈，链在每层又多等 2~3 轮。
	static unsigned int SandboxPrefetchRoutes(Element& Eng, Element& Env,
		unsigned int MaxAdd = 6)
	{
		extern bool SvcAutoRegisterRouteKey(Element&, const std::string&);
		if (gDbgRoutesEl == nullptr) return 0;
		if (MaxAdd == 0) return 0;
		std::vector<std::string> MIs;
		try { DbgCollectPendingInspireMI(Eng, MIs, 32); }
		catch (...) { return 0; }
		unsigned int Added = 0;
		for (unsigned int I = 0; I < MIs.size() && Added < MaxAdd; I++) {
			const std::string& Nm = MIs[I];
			if (Nm.empty()) continue;
			if (BootstrapBranchFilterHasProblem(Nm)) {
				try { SvcAutoRegisterRouteKey(Env, Nm); } catch (...) {}
				continue;
			}
			if (SvcRouteOwnsName(Nm)) continue;
			if (DbgPrefetchMissSet().count(Nm) != 0) continue;
			bool Ok = false;
			try { Ok = SvcAutoRegisterRouteKey(Env, Nm); }
			catch (...) { Ok = false; }
			if (Ok) {
				Added++;
				if (SvcDiagOn()) {
					fprintf(stderr, "[PRE] route+ key=%s n=%u", Nm.c_str(),
						gDbgRoutesCount);
					fputc(10, stderr); fflush(stderr);
				}
			}
			else {
				DbgPrefetchMissSet().insert(Nm);
				if (SvcDiagOn()) {
					fprintf(stderr, "[PRE] miss key=%s", Nm.c_str());
					fputc(10, stderr); fflush(stderr);
				}
			}
		}
		return Added;
	}

	// 业务图"已落定"快照差分：把当前 Processed/Success 的地址并入 Seen，
	// 返回本次新增数量。轮次语义靠它落地——
	//   · 一次 step 里只要有新节点落定就算推进一轮；
	//   · 同一次泵轮内落定的并行节点算同一轮（一起并入）；
	//   · 一旦检测到新增就结束本步，串行后继留给下一次 step。
	// 节点地址 → 轮次（拓扑深度）。一次会话内累积；重臂/拆解时清空。
	static std::map<unsigned int, unsigned int> gNodeRound;
	static unsigned int gNodeRoundMax = 0;

	static void SandboxResetStepRoundState()
	{
		gNodeRound.clear();
		gNodeRoundMax = 0;
		gDbgLoopDeployQueued.store(false);
	}

	static bool SandboxIsBizMI(const std::string& MI)
	{
		if (MI.empty()) return false;
		if (MI.compare(0, 9, "Bootstrap") == 0) return false;
		if (MI.compare(0, 3, "Dbg") == 0) return false;
		if (MI.compare(0, 7, "Service") == 0) return false;
		if (MI.compare(0, 16, "KRSPollingDriven") == 0) return false;
		return true;
	}

	// 单步入口基线采样：记录当前已处于 Processed/Success 的地址（Seen）与
	// 存活中的业务节点（BizLive: addr -> MI），不推进轮次计数。
	// 随后同一 step 内无论是节点留驻 Processed/Success，还是在同一泵轮内被
	// RecyclePD / RecursionRecycle / SolutionReplace 回收或替换，都能被
	// SandboxCollectNewDone 精确捕获为"推进了一波"并立即停步。
	static unsigned int SandboxCollectNewDone(Element& Eng,
		std::set<unsigned int>& Seen,
		std::map<unsigned int, std::string>& BizLive,
		bool BaselineOnly)
	{
		unsigned int New = 0;
		std::map<unsigned int, std::string> LiveNow;
		bool Scanned = false;
		const unsigned int WaveRound = gNodeRoundMax + 1;
		unsigned int MaxRInWave = gNodeRoundMax;
		try {
			using namespace KRSPollingDrivenZero_Struct;
			using namespace QuestionFlowMap_Struct;
			using namespace QuestionNode_Struct;
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return 0;
			if (QFM.KeySpace == nullptr || QFM.Size != 3 * sizeof(Element)) return 0;
			Element& Order = GetEleOrder(QFM, QFM_Order);
			unsigned int PageSize = GetUIntElement(
				GetEleOrder(GetEleOrder(QFM, QFM_Parameter), QFM_PageSize));
			if (PageSize == 0) return 0;
			unsigned int Pages = GetEleOrderSize(Order);
			Scanned = true;
			for (unsigned int P = 0; P < Pages; P++) {
				Element& Pg = GetEleOrder(Order, P);
				if (NullElementSetTest(Pg, NullElementSet) ||
					!ElementOrderSetTest(Pg, ElementOrderSet)) continue;
				for (unsigned int S = 0; S < GetEleOrderSize(Pg); S++) {
					Element& Nd = GetEleOrder(Pg, S);
					if (NullElementSetTest(Nd, NullElementSet) ||
						!ElementOrderSetTest(Nd, ElementOrderSet)) continue;
					unsigned int St = 0xFFFFFFFFu;
					try { St = GetUIntElement(GetEleOrder(Nd, MapActiveState)) & 0x7; }
					catch (...) { continue; }
					if (St == 0) continue;
					std::string MI;
					try {
						Element& MIE = GetEleOrder(Nd, MapInformation);
						if (MIE.KeySpace != nullptr && MIE.Size > 0) {
							MI.assign(MIE.KeySpace, MIE.Size);
							while (!MI.empty() && MI.back() == '\0') MI.pop_back();
						}
					}
					catch (...) {}
					if (!SandboxIsBizMI(MI)) continue;
					unsigned int Addr = P * PageSize + S;
					if (St != 1 && St != 6) {
						LiveNow[Addr] = MI;
						continue;
					}
					if (!Seen.insert(Addr).second) continue;
					if (BaselineOnly) continue;
					New++;
					unsigned int R = WaveRound;
					try {
						Element& AnteOrd = GetEleOrder(Nd, AntecedentQuestionOrder);
						if (ElementOrderSetTest(AnteOrd, ElementOrderSet)) {
							for (unsigned int K = 0; K + 1 < GetEleOrderSize(AnteOrd); K += 2) {
								Element& AE = GetEleOrder(AnteOrd, K);
								if (AE.KeySpace == nullptr || AE.Size < sizeof(unsigned int)) continue;
								auto It = gNodeRound.find(GetUIntElement(AE));
								if (It != gNodeRound.end() && It->second + 1 > R) R = It->second + 1;
							}
						}
					}
					catch (...) {}
					gNodeRound[Addr] = R;
					if (R > MaxRInWave) MaxRInWave = R;
				}
			}
		}
		catch (...) {}
		if (!Scanned) return New;
		if (!BaselineOnly) {
			// 同波内并行完成并被直接回收（或被子图替换移除）的业务节点共享同一波轮次 WaveRound，
			// 避免两个并行节点把轮次虚增 +2。
			for (auto& KV : BizLive) {
				auto It = LiveNow.find(KV.first);
				if (It != LiveNow.end() && It->second == KV.second) continue;
				if (Seen.count(KV.first)) continue;
				Seen.insert(KV.first);
				New++;
				gNodeRound[KV.first] = WaveRound;
				if (WaveRound > MaxRInWave) MaxRInWave = WaveRound;
			}
			if (New != 0 && MaxRInWave > gNodeRoundMax) {
				gNodeRoundMax = MaxRInWave;
			}
		}
		BizLive.swap(LiveNow);
		return New;
	}

	// 尾部空槽截断：只把 QFM_End 往下收，**不搬任何节点**。
	// 尾部是空的（Null 或 Zero）就说明这一段地址空间完全没用，
	// 收掉它对任何链/引用都没有影响——这是最安全的一档缩容，
	// 可以每泵轮都做。整表压实（搬活节点）留给收敛时刻的 SandboxMaybeDefrag。
	static bool SandboxTrimTail(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		try {
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return false;
			Element& Prm = GetEleOrder(QFM, QFM_Parameter);
			unsigned int End = GetUIntElement(GetEleOrder(Prm, QFM_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, QFM_PageSize));
			if (End == 0 || PageSize == 0) return false;
			Element& Order = GetEleOrder(QFM, QFM_Order);
			unsigned int NewEnd = End;
			while (NewEnd > 0) {
				unsigned int PI = (NewEnd - 1) / PageSize, Slot = (NewEnd - 1) % PageSize;
				if (PI >= GetEleOrderSize(Order)) { NewEnd--; continue; }
				Element& Pg = GetEleOrder(Order, PI);
				if (NullElementSetTest(Pg, NullElementSet) ||
					!ElementOrderSetTest(Pg, ElementOrderSet)) { NewEnd--; continue; }
				if (Slot >= GetEleOrderSize(Pg)) { NewEnd--; continue; }
				Element& Nd = GetEleOrder(Pg, Slot);
				if (!NullElementSetTest(Nd, NullElementSet)) break;   // 有节点（含 Wait）就停
				NewEnd--;
			}
			if (NewEnd >= End) return false;
			// 安全护栏：任何链头/链尾指针（含 FirstEmpty）若落在被砍掉的区间，
			// 截断会把它们变成越界地址，BadAddr 判定随即把整条链判成死链
			// （实测 [DFT] end=73->13 之后链直接停摆）。所以 NewEnd 必须
			// 严格大于所有仍然有效的指针。
			{
				unsigned int MaxPtr = 0;
				Element& FEOrd2 = GetEleOrder(QFM, QFM_FEAddress);
				const unsigned int PtrFields[9] = {
					QFM_TractableF, QFM_TractableE, QFM_PendingF, QFM_PendingE,
					QFM_UntractableF, QFM_UntractableE, QFM_ProcessedF, QFM_ProcessedE,
					QFM_FirstEmpty
				};
				for (int fi = 0; fi < 9; fi++) {
					Element& PE = (PtrFields[fi] == QFM_FirstEmpty)
						? GetEleOrder(Prm, QFM_FirstEmpty)
						: GetEleOrder(FEOrd2, PtrFields[fi]);
					unsigned int V = UINT_MAX;
					try { V = GetUIntElement(PE); } catch (...) { V = UINT_MAX; }
					if (V != UINT_MAX && V > MaxPtr) MaxPtr = V;
				}
				if (NewEnd <= MaxPtr) NewEnd = MaxPtr + 1;
				if (NewEnd >= End) return false;
			}
			GetUIntElement(GetEleOrder(Prm, QFM_End)) = NewEnd;
			unsigned int FE = GetUIntElement(GetEleOrder(Prm, QFM_FirstEmpty));
			if (FE != UINT_MAX && FE >= NewEnd) {
				GetUIntElement(GetEleOrder(Prm, QFM_FirstEmpty)) = NewEnd;   // 空槽指针收回
			}
			if (SvcDiagOn()) {
				fprintf(stderr, "[DFT] end=%u->%u%c", End, NewEnd, 10);
				fflush(stderr);
			}
			return true;
		}
		catch (...) { return false; }
	}

	// 业务图地址空间缩容：`DefragmentQuestionFlowMap` 一直只被注册成算子、
	// 没有任何调用方，于是 QFM_End 只增不减（实测一条 30 层链 bend=72 且
	// 之后不再回落）。每条相位、每次捕获、每轮快照都是 O(End) 走查，
	// 长线任务里"节点数只涨不落 → 越跑越慢"就是这条路径。
	// 这里按空洞数（QFM_LazyNumber）触发：无在飞 PD 时压一次，
	// 把 End 收回到真实节点数附近。
	static bool SandboxMaybeDefrag(Element& Eng)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		try {
			if (QuestionFlowExecInFlight(Eng) != 0) return false;
			Element& QFM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			if (NullElementSetTest(QFM, NullElementSet)) return false;
			Element& Prm = GetEleOrder(QFM, QFM_Parameter);
			unsigned int Lazy = GetUIntElement(GetEleOrder(Prm, QFM_LazyNumber));
			unsigned int End = GetUIntElement(GetEleOrder(Prm, QFM_End));
			unsigned int FE = GetUIntElement(GetEleOrder(Prm, QFM_FirstEmpty));
			// 验证期阈值（QA_QF_MAINTAIN=1 时放宽，便于确认原语与闸门工作）
			static int QfMOn = -1;
			if (QfMOn < 0) {
				char* ME = nullptr; size_t ML = 0;
				_dupenv_s(&ME, &ML, "QA_QF_MAINTAIN");
				QfMOn = (ME != nullptr) ? 1 : 0;
				if (ME) free(ME);
			}
			if (QfMOn) {
				if (Lazy < 4u || FE == UINT_MAX || End < 16u) return false;
			}
			else if (Lazy < 16u || FE == UINT_MAX || End < 48u) return false;
			// 业务图静默判定：Tractable/Pending/Untractable 三条链都空，
			// 说明"已注册的解决方案全部替换完、没有待执行/待替换的节点"，
			// 此刻只剩后推步骤会碰问答流图（维护原语内部会把它悬停）。
			if (!QfMOn) {
				Element& FEo = GetEleOrder(QFM, QFM_FEAddress);
				unsigned int TF = GetUIntElement(GetEleOrder(FEo, QFM_TractableF));
				unsigned int PF = GetUIntElement(GetEleOrder(FEo, QFM_PendingF));
				unsigned int UF = GetUIntElement(GetEleOrder(FEo, QFM_UntractableF));
				if (TF != UINT_MAX || PF != UINT_MAX || UF != UINT_MAX) return false;
			}
			// 统一走维护原语：它在**同一条语句**里完成
			// "悬停后推 + 阻断构建 → 压实 → 恢复"，避免压实期间
			// 后推按旧地址追写链指针、以及新解法注入改写地址空间。
			{
				Element Dom, Rng;
				NewOrderedPairFunction(EmptyElement, Dom);
				try { ServiceQuestionFlowMaintainFunction(Dom, Rng); }
				catch (...) {
					ZeroElementFunction(EmptyElement, Dom);
					return false;
				}
				ZeroElementFunction(EmptyElement, Rng);
				ReleaseElementFunction(EmptyElement, Rng);
				ZeroElementFunction(EmptyElement, Dom);
				ReleaseElementFunction(EmptyElement, Dom);
			}
			unsigned int End2 = 0;
			try { End2 = GetUIntElement(GetEleOrder(Prm, QFM_End)); } catch (...) {}
			if (SvcDiagOn()) {
				fprintf(stderr, "[DFG] lazy=%u end=%u->%u%c", Lazy, End, End2, 10);
				fflush(stderr);
			}
			return true;
		}
		catch (...) { return false; }
	}

	// 轮次闸门（定义在 PollingDriven_Zero_Base.cpp）：本轮已完成地址计数、
	// 被闸门挡下的派单数、本轮新完成的节点数（均为原子量，跨线程可见）。
	extern std::atomic<unsigned int> gPDZRoundDoneN;
	extern std::atomic<unsigned int> gPDZRoundHeld;
	extern std::atomic<unsigned int> gPDZRoundDoneNow;
	extern volatile unsigned int gPDZRoundWrittenN;

	// 一步之内任何访问违例都必须**显式落地**成 step 的状态码，而不是
	// 从交换目录里消失。此前 AV 发生在泵里，step 没有任何回包，外部
	// 只看到 "round N finished=None"——与"引擎还在跑、只是慢"外观
	// 完全相同，整条诊断线因此被一段空洞阻塞。
	static bool ServiceSandboxStepBody(Element& Domain, Element& Range)
	{
		struct StepCrumbDump {
			unsigned long long T0;
			Element* EngP;
			StepCrumbDump() : T0(GetTickCount64()), EngP(nullptr) {}
			~StepCrumbDump() {
				if (gSvcPumpCrumb != 35) {
					fprintf(stderr, "[STPF] exit crumb=%lu(%s) allot=%lu(%s)",
						gSvcPumpCrumb, SvcPumpCrumbText(),
						gSvcAllotCrumb, SvcAllotCrumbText());
					fputc(10, stderr); fflush(stderr);
				}
				unsigned long long Ms = GetTickCount64() - T0;
				if (Ms >= 15000ull) SvcStallFingerprint(Ms, EngP);
			}
		} StepCrumbGuard;
		SvcStepWatchdogEnsure();
		gStepStallLogged.store(0);
		gStepStartMs = GetTickCount64();
		gStepInflight.store(1);
		struct StepInflightGuard {
			~StepInflightGuard() { gStepInflight.store(0); gStepStartMs = 0; }
		} StepInflightGuardObj;

		// 泵线程入口：QFM 半程持锁孤儿会让本函数在下方相位内永久阻塞。
		gSvcPumpCrumb = 1;
		// 本轮口径从零开始：只有本步内真有节点落定，轮次才 +1。
		gPDZRoundDoneNow.store(0);
		gPDZRoundHeld.store(0);
		gPDZRoundDoneN.store(0);
		{ extern void PdZRoundClearHeld(); PdZRoundClearHeld(); }
		// 旁路表同轮清零：它记录的是"本轮内已写回的地址"，
		// 跨轮残留会让上一轮的写回给这一轮的门控放行。
		gPDZRoundWrittenN = 0;
		bool StepRoundAdvanced = false;
		unsigned int RoundsDone = 0;
		QuestionFlowMapRescueOrphan();
		RecursiveMutexRescueOrphan(KRSWriteMutex);
		gSvcPumpCrumb = 2;
		std::lock_guard<std::mutex> GL(gSandboxStepMtx);
		gSvcPumpCrumb = 3;
		InitSandboxStepRange(Range);
		if (gSandboxStepEngine == nullptr) {
			SetSandboxCode(Range, 0);
			return true;
		}
		Element& Eng = *gSandboxStepEngine;
		StepCrumbGuard.EngP = &Eng;
		// 引擎换代（inspire.start/重臂/exit 后再部署）→ 轮次表与计数从头开始，
		// 否则上一次会话的地址复用会把新链的轮次抬到旧值上。
		{
			static Element* SeenEngine = nullptr;
			if (SeenEngine != gSandboxStepEngine) {
				SeenEngine = gSandboxStepEngine;
				SandboxResetStepRoundState();
				gSandboxStepCount = 0;
			}
		}
		auto GuardEnd = [&Eng]() -> bool {
			using namespace KRSPollingDrivenZero_Struct;
			try {
				if (GetEleOrderSize(Eng) <= KRSPDZ_RecursionOrder) return true;
				if (GetUIntElement(GetEleOrder(
					GetEleOrder(Eng, KRSPDZ_RecursionOrder),
					KRSPDZ_RecursionState)) == PDZRecursionStateCode::PDZ_End) return true;
				if (!NullElementSetTest(GetEleOrder(Eng, KRSPDZ_Exit), NullElementSet) &&
					GetEleOrder(Eng, KRSPDZ_Exit).KeySpace != nullptr &&
					GetEleOrder(Eng, KRSPDZ_Exit).Size > 0 &&
					GetBoolElement(GetEleOrder(Eng, KRSPDZ_Exit))) return true;
			}
			catch (...) {}
			return false;
		};
		// Exit is a hard stop; PDZ_End is not. The recycle phase sets
		// PDZ_End as soon as Processed/Untractable/Tractable lists drain -
		// it never checks PendingF, so a map holding only route-matched
		// pendings "ends" the same way. Those pendings still need a fresh
		// catch instance; only an explicit Exit forbids rearming.
		auto ExitRequested = [&Eng]() -> bool {
			using namespace KRSPollingDrivenZero_Struct;
			try {
				if (GetEleOrderSize(Eng) <= KRSPDZ_Exit) return false;
				Element& X = GetEleOrder(Eng, KRSPDZ_Exit);
				return !NullElementSetTest(X, NullElementSet) &&
					X.KeySpace != nullptr && X.Size > 0 && GetBoolElement(X);
			}
			catch (...) { return false; }
		};
		// finished is a latch, not a terminal state: when live business
		// work reappears after the latch (async chain injection, pending
		// expand, late placeholder promotion) reopen and keep pumping
		// instead of freezing the whole engine forever.
		// 孤儿补链先于活性判定：被丢出链的链态节点补回后
		// BusinessLive 才能看见，否则闩停一去不回。
		if (gSandboxStepFinished) SandboxChainHeal(Eng);
		if (gSandboxStepFinished && !ExitRequested() &&
			SandboxBusinessLive(Eng)) {
			gSandboxStepFinished = false;
			try {
				GetUIntElement(GetEleOrder(
					GetEleOrder(Eng, KRSPollingDrivenZero_Struct::KRSPDZ_RecursionOrder),
					KRSPollingDrivenZero_Struct::KRSPDZ_RecursionState)) = 0;
			}
			catch (...) {}
		}
		if (!gSandboxStepFinished) {
			if (GuardEnd() &&
				(ExitRequested() || !(DbgPendingDictHit(GetEleOrder(Domain, 0), Eng) ||
							 DbgPendingRouteHit(Eng) ||
							 SandboxBusinessLive(Eng)))) {
				if (SvcDiagOn()) {
					fprintf(stderr, "[FIN] pre-latch exit=%d\n", (int)ExitRequested());
					fflush(stderr);
				}
				gSandboxStepFinished = true;
			}
			else {
				// �?义�?�进：一�?四相位不算一步�?��?�连泵直到问答流�?
				// 有节点开始�??�?询机派单（AllotPD 递�?? PDZAllotSeq�?
				// 才�?�一步�?�节点在派单当轮内联执�?�完，返回时变量
				// �?照即该节点写入后的�?�；节点间的机件�?�?在单�?
				// 调用内消化，不再逐轮�?返文件交�?�?
				// 上限：连�? 512 �?仍无派单视为停滞（约 100 �?机件
				// 周期，远超�?�常 ~10 �?/节点）�?��?�收尾报 finished�?
				// RAII: this thread is the sandbox step pump - RecursionActive skips
				// the machinery AllotPD node (business dispatch is on the worker).
				struct PDZPumpTLSGuard {
					PDZPumpTLSGuard() { PDZInSandboxStepPump = true; }
					~PDZPumpTLSGuard() { PDZInSandboxStepPump = false; }
				} PumpTLSGuard;
				const unsigned long long StepEntryBaseline = PDZAllotSeq;
				unsigned long long Baseline = PDZAllotSeq;
				unsigned int Rearms = 0;
				bool MadeProgress = false;
				unsigned int Progress = 0;
				unsigned long long LastProgressTick = 0;
				// 轮次计数在 step 入口已清零；这里只保证进入泵时也是 0。
				gPDZRoundDoneN.store(0);
		{ extern void PdZRoundClearHeld(); PdZRoundClearHeld(); }
				gPDZRoundHeld.store(0);
				gPDZRoundDoneNow.store(0);
				std::set<unsigned int> DoneSeen;
				std::map<unsigned int, std::string> BizLive;
				SandboxCollectNewDone(Eng, DoneSeen, BizLive, true);

				// 硬阻塞时函数不会返回，析构里的指纹永远打不出来——在泵循环
				// 内部按时间兜一次，保证"卡住"也有可判读的证据。
				bool StallLogged = false;
				for (unsigned int R = 0; R < 512; R++) {
					gSvcPumpCrumb = 5;
					if (R == 0) {
						gSvcPumpCrumb = 61;
						unsigned int ZR = SandboxZombiePlaceholderReap(Eng);
						gSvcPumpCrumb = 62;
						if (SvcDiagOn()) {
							fprintf(stderr, "[ZR] R=%u reap=%u%c", R, ZR, 10); fflush(stderr);
						}
						if (ZR != 0) {
							fprintf(stderr, "[ZPB] reset=%u\n", ZR);
							fflush(stderr);
						}
					}
					if (R == 0 && SvcDiagOn()) SandboxFinChkGuarded(Eng, Domain, gSandboxStepCount);
					// 每次泵迭代 = 一层：落定集合必须随之清零。
					// 不清的话，第一次被拦下的后继在**后续每一次**迭代里
					// 都因"前驱仍在集合里"继续被拦——泵空转到 512 上限，
					// 表现为 `R=1..几百` 一路空转、构建段一次都跑不起来。
					gPDZRoundDoneN.store(0);
		{ extern void PdZRoundClearHeld(); PdZRoundClearHeld(); }
					gPDZRoundHeld.store(0);
					gPDZRoundWrittenN = 0;
					if (SvcDiagOn()) {
						fprintf(stderr, "[FIN] done R=%u%c", R, 10); fflush(stderr);
					}
					gSvcPumpCrumb = 63;
					if (!StallLogged) {
						unsigned long long El = GetTickCount64() - StepCrumbGuard.T0;
						if (El >= 15000ull) {
							StallLogged = true;
							try {
								auto SafeStallFp = [](unsigned long long E2, Element* EngP) {
									__try { SvcStallFingerprint(E2, EngP); }
									__except (EXCEPTION_EXECUTE_HANDLER) {}
								};
								SafeStallFp(El, &Eng);
							}
							catch (...) {}
						}
					}
					gSvcPumpCrumb = 11;
					SandboxPhaseSafe(KRSPollingDrivenZeroRecursionReplaceFunction, Eng);
					gSvcPumpCrumb = 12;
					SandboxPhaseSafe(KRSPollingDrivenZeroReplaceFunction, Eng);
					gDbgLoopDeployQueued.store(false);
					// 占位自解析：把本轮 Pending 里的启发占位名落到路由表，
					// 让下一轮捕获就能命中（不再依赖外部逐条 register）。
					// 放在 Replace 之后：本轮刚展开的占位当轮即可被试解析。
					gSvcPumpCrumb = 40;
					try {
						if (GetEleOrderSize(Domain) > 0)
							SandboxPrefetchRoutes(Eng, GetEleOrder(Domain, 0));
					}
					catch (...) {}
					// æ´¾åä¸å·¥ä½çº¿ç¨ï¼è¡¨å/ç­å¾ PD ä¸åå µ stepï¼
					// å·¥ä½çº¿ç¨å¿æ¶æ¬è½®è·³è¿ï¼å·²æä¸è¶æ´¾åå¨é£ï¼ã
					gSvcPumpCrumb = 13;
					if (SvcDiagOn()) {
						static unsigned long long s_LastSeq = 0;
						static unsigned int s_SameSeq = 0;
						unsigned long long SeqNow = PDZAllotSeq;
						if (SeqNow == s_LastSeq) s_SameSeq++; else { s_SameSeq = 0; s_LastSeq = SeqNow; }
						if ((s_SameSeq % 8) == 0) {
							fprintf(stderr, "[ASQ] R=%u seq=%llu same=%u busy=%d inflight=%u%c",
								R, SeqNow, s_SameSeq, SvcSandboxAllotBusyFlag() ? 1 : 0,
								QuestionFlowExecInFlight(Eng), 10);
							fflush(stderr);
						}
					}
					const unsigned long long SeqBeforeAllot = PDZAllotSeq;
					const bool WasBusyBeforeAllot = gSandboxAllotBusy.load();
					SandboxAllotAsync(&Eng);
					// 仅在本轮新发起派单（入场时工作线程空闲）时给快原语短窗口（<=500ms）内联完成，
					// 确保 UIntAdd / UIntSub 等算术原语同轮必定被 RecyclePD 收割写回 EES、再 PushBack 仅晋升直接后继层；
					// 若上一轮已有 60s 表单/等待型 PD 在飞（WasBusyBeforeAllot==true），本轮绝不重复睡眠阻塞泵循环。
					if (!WasBusyBeforeAllot) {
						unsigned int SpinA = 0;
						while (gSandboxAllotBusy.load() && SpinA < 256) {
							SwitchToThread();
							SpinA++;
						}
						if (gSandboxAllotBusy.load()) {
							unsigned long long AllotWaitEnd = GetTickCount64() + 500ull;
							while (gSandboxAllotBusy.load() && GetTickCount64() < AllotWaitEnd) Sleep(1);
						}
					}
					if (!WasBusyBeforeAllot && PDZAllotSeq != SeqBeforeAllot) {
						unsigned int SpinE = 0;
						unsigned long long ExecWaitEnd = GetTickCount64() + 300ull;
						while (GetTickCount64() < ExecWaitEnd) {
							unsigned int InFNow = 0;
							try { InFNow = QuestionFlowExecInFlight(Eng); } catch (...) { InFNow = 0; }
							if (InFNow == 0 && !gSandboxAllotBusy.load()) break;
							if (SpinE < 256) { SwitchToThread(); SpinE++; }
							else Sleep(1);
						}
					}
					gSvcPumpCrumb = 14;
					SandboxPhaseSafe(KRSPollingDrivenZeroRecursionActiveFunction, Eng);
					// 先收割已完成 PD（把输出写回 EES 并置节点 Success），再执行 PushBack 晋升下一串行层并回收本层 Processed 节点。
					gSvcPumpCrumb = 17;
					SandboxPhaseSafe(KRSPollingDrivenZeroRecyclePDFunction, Eng);
					gSvcPumpCrumb = 15;
					SandboxPhaseSafe(KRSPollingDrivenZeroRecursionPushBackFunction, Eng);
					SandboxPhaseSafe(KRSPollingDrivenZeroPushBackFunction, Eng);
					gSvcPumpCrumb = 16;
					SandboxPhaseSafe(KRSPollingDrivenZeroRecursionRecycleFunction, Eng);
					// 地址空间缩容只在**收敛时刻**做整表压实（见下方
					// SandboxMaybeDefrag）。泵内的尾部截断默认关闭：实测它会把
					// End 砍到 3/4 而业务图尚未收敛（[DFT] end=72->4），
					// 之后 finished 判定拿不到收敛信号，前端会一直空转。
					// 需要时用 QA_TRIMTAIL=1 打开做实验。
					{
						static int TrimOn = -1;
						if (TrimOn < 0) {
							char* TE = nullptr; size_t TL = 0;
							_dupenv_s(&TE, &TL, "QA_TRIMTAIL");
							TrimOn = (TE != nullptr) ? 1 : 0;
							if (TE) free(TE);
						}
						if (TrimOn) SandboxTrimTail(Eng);
					}
					// 链尾释放（自举负责）：方案脚本不再自带 BootstrapSemRelease，
					// 由构建期登记的"本链节点集合"在这里统一判定——全部落定即
					// 释放该键，同键任务才可再抛。放在 recycle 之后，保证本轮
					// 刚跑完的节点已被计数为终态。
					gSvcPumpCrumb = 20;
					try { BootstrapSemSweepReleases(Eng); }
					catch (...) {}
					gSvcPumpCrumb = 17;
					// 每 16 轮补链一次：替换期间新孤儿当轮即可见，
					// 不等下个 step——排空/闩停判定前必须先补，
					// 否则孤儿导致的假排空会提前闩停整个引擎。
					gSvcPumpCrumb = 18;
					if ((R & 15) == 15) SandboxChainHeal(Eng);
					gSvcPumpCrumb = 19;
					// ★ 单步闸门必须位于 GuardEnd()/Drained/Starved 分支之前！
					// 否则当 DbgInspireLoop 机件图排空（GuardEnd()==true）而业务图仍有后继层时，
					// 下方 `if (SandboxBusinessLive(Eng)) continue;` 会直接跳过新落定检测，
					// 把全部串行层在单次 sandbox.step 内一口气跑完。
					{
						unsigned int NewDone = SandboxCollectNewDone(Eng, DoneSeen, BizLive, false);
						if (NewDone != 0) {
							gSandboxStepCount++;
							StepRoundAdvanced = true;
							(void)RoundsDone;
							gPDZRoundDoneN.store(0);
							{ extern void PdZRoundClearHeld(); PdZRoundClearHeld(); }
							gPDZRoundHeld.store(0);
							gPDZRoundWrittenN = 0;
							RoundsDone++;
							if (SvcDiagOn()) {
								fprintf(stderr, "[RD] round done+%u round=%u%c",
									NewDone, gSandboxStepCount, 10);
								fflush(stderr);
							}
							// 若本波恰好是业务图最后一层（无存活业务节点、无在飞 PD、无待捕挂起），直接锁存收敛标志。
							unsigned int InFDone = 0;
							try { InFDone = QuestionFlowExecInFlight(Eng); } catch (...) { InFDone = 0; }
							if (ExitRequested() ||
								(InFDone == 0 && BizLive.empty() && !SandboxBusinessLive(Eng))) {
								gSandboxStepFinished = true;
							}
							break;
						}
					}
					bool Drained = false;
					// Starved: the KRS-engine end state recycle never flags -
					// pendings remain but nothing can dispatch (no tractable
					// or processed nodes, none in flight) and no capture
					// generation is still alive to consume them.
					bool Starved = false;
					gSvcPumpCrumb = 23;
					if (GuardEnd() || (Drained = SandboxEngineDrained(Eng)) ||
						(Starved = SandboxDbgStarved(Eng))) {
						gSvcPumpCrumb = 24;
						// Drained but matching pendings remain: deploy a fresh
						// catch instance (from the route-0 SLM) and keep pumping
						// instead of finishing - bounded so a pending that never
						// builds cannot spin the redeploy forever.
						bool Rearmed = false;
						// 链头 Wait 孤儿优先回收：零派单 + 派单线程空闲时，
						// 驻 Wait 的节点已死，复位后本轮即可重新派发。
						if (!ExitRequested() && PDZAllotSeq == Baseline &&
							!SvcSandboxAllotBusyFlag()) {
							unsigned int WR = SandboxWaitOrphanRecover(Eng);
							if (WR != 0) {
								fprintf(stderr, "[WTR] reset=%u\n", WR);
								fflush(stderr);
							}
						}
						// Generation-gate: no new catch instance while any
						// capture-generation node exists in the map. Dozens of
						// live instances contend on the shared Engine/DbgRoutes
						// context items - mass occupy contention wedges every
						// generation at Wait and the rearm storm never ends.
						SandboxChainHeal(Eng);
						if (!ExitRequested() && Rearms < 32 &&
							gSandboxStepACM != nullptr &&
							QuestionFlowExecInFlight(Eng) == 0 &&
							!DbgCatchGenLive(Eng) &&
							(DbgPendingDictHit(GetEleOrder(Domain, 0), Eng) ||
							 DbgPendingRouteHit(Eng)) &&
							GetEleOrderSize(*gDbgRoutesEl) > 0) {
							Element& R0 = GetEleOrder(*gDbgRoutesEl, 0);
							if (ElementOrderSetTest(R0, ElementOrderSet) &&
								GetEleOrderSize(R0) > 1 &&
								!NullElementSetTest(GetEleOrder(R0, 1), NullElementSet)) {
								gSvcPumpCrumb = 25;
								SvcRearmDeployFresh(GetEleOrder(Domain, 0), Eng,
									*gSandboxStepACM, &GetEleOrder(R0, 1), Rearmed);
								gSvcPumpCrumb = 26;
							}
							Rearms++;
						}
						if (Rearmed) {
							try {
								using namespace KRSPollingDrivenZero_Struct;
								GetUIntElement(GetEleOrder(
									GetEleOrder(Eng, KRSPDZ_RecursionOrder),
									KRSPDZ_RecursionState)) = 0;
							}
							catch (...) {}
							continue;
						}
						// 业务图仍有未完节点时不闩停：机件图
						// 排空只说明捕获链跑完，解法注入的业务
						// 节点还需要 AllotPD/PushBack 继续推进。
						gSvcPumpCrumb = 27;
						if (SandboxBusinessLive(Eng)) { continue; }
						if (SvcDiagOn()) SandboxBizDump(Eng, gSandboxStepCount);
						if (SvcDiagOn()) {
							unsigned int PF = 0xFFFFFFFFu, PE = 0xFFFFFFFFu;
							try {
								using namespace QuestionFlowMap_Struct;
								using namespace KRSPollingDrivenZero_Struct;
								Element& RO2 = GetEleOrder(Eng, KRSPDZ_RecursionOrder);
								Element& QF2 = GetEleOrder(RO2, KRSPDZ_RecursionMap);
								Element& FE2 = GetEleOrder(QF2, QFM_FEAddress);
								PF = GetUIntElement(GetEleOrder(FE2, QFM_PendingF));
								PE = GetUIntElement(GetEleOrder(FE2, QFM_PendingE));
							}
							catch (...) {}
							bool GL = DbgCatchGenLive(Eng);
							bool DH = DbgPendingDictHit(GetEleOrder(Domain, 0), Eng);
							bool RH = DbgPendingRouteHit(Eng);
							fprintf(stderr, "[FIN] latch pendF=%u pendE=%u genlive=%d dicthit=%d routehit=%d inflight=%u drained=%d starved=%d rearms=%u\n",
								PF, PE, (int)GL, (int)DH, (int)RH,
								QuestionFlowExecInFlight(Eng), (int)Drained, (int)Starved, Rearms);
							fflush(stderr);
						}
						gSandboxStepFinished = true;
						try {
							using namespace KRSPollingDrivenZero_Struct;
							GetUIntElement(GetEleOrder(
								GetEleOrder(Eng, KRSPDZ_RecursionOrder),
								KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_End;
						}
						catch (...) {}
						break;
					}
					if (PDZAllotSeq != Baseline) {
						// 有派单进展：等这批执行完，继续泵下一层。
						// 轮次由上面的"新落定检测"逐层结算，不在这里退出。
						unsigned int SpinB = 0;
						while (gSandboxAllotBusy.load() && SpinB < 256) {
							SwitchToThread();
							SpinB++;
						}
						if (gSandboxAllotBusy.load()) {
							unsigned long long BatchEnd = GetTickCount64() + 2500ull;
							while (gSandboxAllotBusy.load() && GetTickCount64() < BatchEnd) Sleep(1);
						}
						Baseline = PDZAllotSeq;
						MadeProgress = true;
						LastProgressTick = GetTickCount64();
						Progress++;
					}
					// PD å¨é£ï¼å¤ä¸ºç­å¾èç¹ï¼ä¸æ¬è½®æ æ°æ´¾åï¼
					// ä¸åç©ºè½¬å° 512ï¼æ©éè®©ä½ï¼ä¸è½®åæ¶å²ã
					if (R >= 6) {
						unsigned int InF3 = 0;
						try { InF3 = QuestionFlowExecInFlight(Eng); } catch (...) { InF3 = 0; }
						if (InF3 > 0) {
							// 在飞 PD 未完成：刚派过单就短暂让出、继续收，
							// 别把整条子链摊成"每步一个节点"（旧口径下
							// 2 秒内能跑完的链要几十次 step）。1.5s 内没有
							// 新进展就认定为等待型节点（表单/回执），照旧早退。
							if (LastProgressTick != 0 &&
								GetTickCount64() - LastProgressTick < 1500ull) {
								Sleep(2);
								continue;
							}
							break;
						}
					}
				}
				if (!gSandboxStepFinished && PDZAllotSeq == Baseline && !MadeProgress) {
					// 本轮没推进但仍有可匹配字典的挂起：捕获链实例已耗尽
					// （上一个任务排空后全部退出），此处补部署一个，否则后续
					// 投递的挂起永远无人认领（链路卡在输入表单之后）。
					bool ReDeployed = false;
					SandboxChainHeal(Eng);
					if (gSandboxStepACM != nullptr &&
						QuestionFlowExecInFlight(Eng) == 0 &&
						!DbgCatchGenLive(Eng) &&
						(DbgPendingDictHit(GetEleOrder(Domain, 0), Eng) ||
							 DbgPendingRouteHit(Eng)) &&
						gDbgRoutesEl != nullptr &&
						ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet) &&
						GetEleOrderSize(*gDbgRoutesEl) > 0) {
						Element& R0 = GetEleOrder(*gDbgRoutesEl, 0);
						if (ElementOrderSetTest(R0, ElementOrderSet) &&
							GetEleOrderSize(R0) > 1 &&
							!NullElementSetTest(GetEleOrder(R0, 1), NullElementSet)) {
							bool Dp = false;
							SvcRearmDeployFresh(GetEleOrder(Domain, 0), Eng,
								*gSandboxStepACM, &GetEleOrder(R0, 1), Dp);
							ReDeployed = Dp;
						}
					}
					// 懒挂接（attach=0 会话兜底）：有匹配挂起却整轮无派单、无在飞、
					// 无业务活——脚本很可能引用了档案里的复合解法（未挂接则匹配必失）。
					// 补一次完整档案挂接，置 done 后不再重复；下次 step 走档案匹配。
					if (!ReDeployed && gSandboxAttachSkipped && !gSandboxAttachDone &&
						QuestionFlowExecInFlight(Eng) == 0 &&
						(DbgPendingDictHit(GetEleOrder(Domain, 0), Eng) ||
							DbgPendingRouteHit(Eng))) {
						// 只置标志：本函数持 gSandboxStepMtx，挂接要取 QFMLock，
						// 就地调用有锁序风险——由 handler 在 step 返回后执行。
						if (++gSandboxAttachStall >= 2) {
							gSandboxLazyAttachPending = true;
							gSandboxAttachStall = 0;
						}
					}
					if (!ReDeployed) {
						// 在飞 PD（异步派单的等待型节点）存活期间不得闩停——
						// 否则表单等待窗口内 finished 提前锁存，回执到达后
						// 泵不再运转，链永远冻在等待节点之后。
						unsigned int InFTail = 0;
						try { InFTail = QuestionFlowExecInFlight(Eng); } catch (...) {}
						if (InFTail == 0 && !SandboxBusinessLive(Eng)) gSandboxStepFinished = true;
					}
				}
				FillSandboxAllotted(StepEntryBaseline, Range);
			}
		}
		// 轮次口径：只有"本轮有节点被执行完成"才算推进一轮。
		// 空转（捕获未命中/等表单回执）不增加轮次，避免前端看到虚增的轮数。
		// 轮次口径：payload.step = 业务图已完成节点的最大拓扑轮次。
		// 与"节点执行完成"严格绑定：没有新节点落定就不涨；并行节点落在
		// 同一轮；串行后继必然比前驱晚一轮。
		if (gNodeRoundMax > gSandboxStepCount) gSandboxStepCount = gNodeRoundMax;
		(void)StepRoundAdvanced;
		SetSandboxCode(Range, 1);
		Element StepE, InfE;
		NewUIntElementFunction(EmptyElement, StepE);
		GetUIntElement(StepE) = gSandboxStepCount;
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
		GetEleOrder(Range, 1) &= StepE;
		unsigned int InF = 0;
		try { InF = QuestionFlowExecInFlight(Eng); }
		catch (...) {}
		NewUIntElementFunction(EmptyElement, InfE);
		GetUIntElement(InfE) = InF;
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 3));
		GetEleOrder(Range, 3) &= InfE;
		if (gSandboxStepFinished) {
			NewBoolElementFunction(EmptyElement, GetEleOrder(Range, 2));
			GetBoolElement(GetEleOrder(Range, 2)) = true;
		}
		// QFM è§æ¨¡æ¢éï¼å¿«ç§å¿«ç§æ¯ O(å¨å¾)ï¼å°åç©ºé´è¨èåæ¯æ­¥è¶æ¥è¶æ¢ã
		gSvcPumpCrumb = 30;
		{
			unsigned int BEnd = 0, BPgs = 0, REnd = 0, RPgs = 0;
			try {
				using namespace KRSPollingDrivenZero_Struct;
				using namespace QuestionFlowMap_Struct;
				Element& BQ = GetEleOrder(Eng, KRSPDZ_QuestionMap);
				BEnd = GetUIntElement(GetEleOrder(GetEleOrder(BQ, QFM_Parameter), QFM_End));
				BPgs = GetEleOrderSize(GetEleOrder(BQ, QFM_Order));
				Element& RQ = GetEleOrder(GetEleOrder(Eng, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap);
				REnd = GetUIntElement(GetEleOrder(GetEleOrder(RQ, QFM_Parameter), QFM_End));
				RPgs = GetEleOrderSize(GetEleOrder(RQ, QFM_Order));
			}
			catch (...) {}
			fprintf(stderr, "[QN] step=%u bend=%u bpgs=%u rend=%u rpgs=%u\n",
				gSandboxStepCount, BEnd, BPgs, REnd, RPgs);
			fflush(stderr);
		}
		// 收敛时刻（本轮闩停）才做整表压实：此时没有在飞链，搬活节点不会
		// 破坏进行中的状态。搬完地址全变，轮次表按新地址重建。
		// 每步末尾都尝试一次维护：内部会判定"是否可以安全压实"
		// （无在飞 PD + 业务图静默 + 空洞足够）。收敛时刻必然满足，
		// 业务图静默的中间态也满足——这正是维护知识库的合法时机。
		if (SandboxMaybeDefrag(Eng)) { gNodeRound.clear(); }
		gSvcPumpCrumb = 31;
		unsigned long long TSnap0 = GetTickCount64();
		std::set<unsigned int> ScopeAddrs;
		try { DbgScopeCollectForSnap(Eng, ScopeAddrs); } catch (...) {}
		unsigned long long TSnap1 = GetTickCount64();
		gSvcPumpCrumb = 32;
		if (GetEleOrderSize(Domain) > 0) FillSandboxVars(GetEleOrder(Domain, 0), Range);
		unsigned long long TSnap2 = GetTickCount64();
		gSvcPumpCrumb = 33;
		FillSandboxSnap(Eng, Range);
		unsigned long long TSnap3 = GetTickCount64();
		gSvcPumpCrumb = 34;
		FillSandboxQMap(Eng, Range);
		unsigned long long TSnap4 = GetTickCount64();
		gSvcPumpCrumb = 35;
		if (SvcPerfOn()) {
			// 快照开销指纹：scope=前驱闭包 vars=变量绑定 snap=状态快照 qmap=链流图
			fprintf(stderr, "[STEPT] scope=%llu vars=%llu snap=%llu qmap=%llu pump=%llu%c",
				TSnap1 - TSnap0, TSnap2 - TSnap1, TSnap3 - TSnap2, TSnap4 - TSnap3,
				TSnap0 - StepCrumbGuard.T0, 10);
			fflush(stderr);
		}
		return true;
	}

	// SEH 外壳：一步之内任何访问违例都显式落成 step 的状态码，而不是
	// 从交换目录里消失。此前 AV 发生在泵里，step 没有回包，外部只看到
	// "round N finished=None"——与"引擎还在跑、只是慢"外观完全相同，整条诊断线被止在空洞上。
	__declspec(noinline) bool ServiceSandboxStepFunction(Element& Domain, Element& Range)
	{
		__try {
			return ServiceSandboxStepBody(Domain, Range);
		}
		// 只接**真正的访问违例**。0xE06D7363 是 C++(EHsc) 异常本身的
		// 传播码：泵内 protected 段里抛出的 Element 异常会穿过这里，
		// 若一并接住，整个泵连同 `gSandboxStepMtx` 的 lock_guard 一起被
		// 放弃——后续每次 step 都卡在 crumb=2 拿不到锁，外观是
		// "0.3s 就返回、finished=None"，比原本要查的 AV 更没线索。
		__except (GetExceptionCode() == 0xC0000005
			? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
			fprintf(stderr, "[STEPAV] code=0x%08X crumb=%lu(%s)%c",
				GetExceptionCode(), gSvcPumpCrumb, SvcPumpCrumbText(), 10);
			fflush(stderr);
			return false;
		}
	}

	// �?愈重投：专用引擎�?题图长时间无派单（服务循�?死链/耗尽）时
	// 由�?�主调用，经 SolutionFactory 再部署一�? ServiceLoop 实例�?
	// Domain = {Environment, KRSPDZ}；Range = Bool�?1=已重投）�?

	// ===== ϵͳ���ԣ������������� =====
	// ��ɳ�� daemon �� 0xFF00 �����ﾳר�û����ϲ��� DbgInspireLoop
	// ��Catch��KeyedDomain��BuildKeyed����Ͷ���֣����ⲿ�� sandbox.task.post
	// Ͷ�� Pending ������MI=����������sandbox.task.register �Ǽ�
	// ����������������SLM �� DbgRoutes �ۣ�sandbox.step �������ִ�����
	static void DbgMakeBytesE(const char* Data, unsigned int Size, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Size;
		ResizeElementFunction(U, Out);
		if (Size) memcpy_s(Out.KeySpace, Out.Size, Data, Size);
		ReleaseElementFunction(EmptyElement, U);
	}

   // DbgRoutes ���� {name��,SLM,flags}xN���͵�׷�ӣ�

	// �� 0xFF00 �ﾳд������ {����,ctxSI,value}��Э��ͬ RestoreSandboxVarInit��
		// Append one {name,SLM,flags} entry into the live "DbgRoutes"
	// context item in place: whole-table DeepCopy AVs on
	// heterogeneous SLM slots, so the item keeps its own
	// freshly materialized SLM (item-owned, release-safe).
	static bool MaterializeSandboxSLM(unsigned int ArchiveSI,
		const std::string& Name, Element& SLM);
	__declspec(noinline) static void DbgRoutesOwnKeyInner(Element& Src, Element& Dst)
	{
		Element KeyCopy;
		DeepCopyElement(Src, KeyCopy);
		ZeroElementFunction(EmptyElement, Dst);
		Dst |= KeyCopy;
		ZeroElementFunction(EmptyElement, KeyCopy);
	}

	// SEH must live in its own noinline function: the caller body has C++
	// exception handling and the two cannot share a frame.
	__declspec(noinline) static void DbgRoutesOwnKeyGuarded(Element& Src, Element& Dst,
		unsigned int Slot)
	{
		__try {
			DbgRoutesOwnKeyInner(Src, Dst);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[RAP] keycopy seh slot=%u code=0x%08X%c",
				Slot, GetExceptionCode(), 10);
			fflush(stderr);
		}
	}

	// 路由表在语境里的项名。
	//
	// `DbgInspireLoop.pi` 把该参数声明成**具名语境** `DbgRoutesCtx`，而不是
	// 写入键必须是**参数名**，不是语境名。
	// 
	// 语境遍历由参数行的 `SLPD_ContextInformation`（.pi 的语境列 `DbgRoutesCtx`）决定，
	// 项键则由参数名 `DbgRoutes` 决定。两者是两层，不能混用。
	//
	// 实测（[KEYX] 三路对照）：按语境名 `DbgRoutesCtx` 写入时，
	// `named=4096 param=0`：项建了、但脚本按参数名取值，取不到。
	// 修正后两端同一个项。

	static const char* const kDbgRoutesKey = "DbgRoutes";

	static bool DbgRoutesItemAppend(Element& Env, Element& NameEl,
		unsigned int ArchU, const std::string& Stem, unsigned int Slot)
	{
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element Key, CtxSI, Dom, CU, IV;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxSI);
		DbgMakeBytesE(kDbgRoutesKey, (unsigned int)strlen(kDbgRoutesKey) + 1, Key);
		GetUIntElement(CU) = 3;
		UIntNewElementOrderFunction(CU, Dom);
		ReleaseElementFunction(EmptyElement, CU);
		GetEleOrder(Dom, 0) |= CtxSI;
		GetEleOrder(Dom, 1) |= Key;
		GetEleOrder(Dom, 2) |= EES;
		bool Ok = false;
		// 键名探针：写入侧用字面量 "DbgRoutes"，而脚本参数在编译期会被
		// `[CTXALLOC]` 改名成 `DbgRoutes#0`（.pi 声明为 Unlimited）。
		// 两边若不是同一语境项，就会出现"写入成功、读取恒空"。
		// 注意：每次探测必须**重建** Dom/Key——复用已被 ZeroElement 清空的
		// 元素会让第二次 Read 往已释放槽写入（实测 av=addr=0x10 write=1）。
		if (Slot == 15 || Slot == 1 || Slot == 2) {
			auto ProbeKey = [&](const char* Nm2, unsigned int NmLen) -> unsigned int {
				Element D2, K2, V2, CU2;
				unsigned int HitN = 0;
				try {
					NewUIntElementFunction(EmptyElement, CU2);
					GetUIntElement(CU2) = 3;
					UIntNewElementOrderFunction(CU2, D2);
					GetEleOrder(D2, 0) |= CtxSI;
					DbgMakeBytesE(Nm2, NmLen, K2);
					GetEleOrder(D2, 1) |= K2;
					GetEleOrder(D2, 2) |= EES;
					try {
						if (ReadElementEnvironmentSearcherFunction(D2, V2) &&
							ElementOrderSetTest(V2, ElementOrderSet))
							HitN = GetEleOrderSize(V2);
					}
					catch (...) { HitN = 0; }
				}
				catch (...) { HitN = 0; }
				ZeroElementFunction(EmptyElement, V2);
				ZeroElementFunction(EmptyElement, GetEleOrder(D2, 0));
				ReleaseElementFunction(EmptyElement, CU2);
				return HitN;
			};
			unsigned int HR = ProbeKey(kDbgRoutesKey, (unsigned int)strlen(kDbgRoutesKey) + 1);
			unsigned int HC = ProbeKey("DbgRoutes#0", 12);
			// 具名语境下参数行 ContextInformation = "DbgRoutesCtx"，
			// 工厂按它在语境字典里查超索引；这里同步探测该名在语境中的项，
			// 用来区分"键名对了但语境项没建"与"名字仍不匹配"。
			unsigned int HN = ProbeKey("DbgRoutesCtx", 13);
			unsigned int HP = ProbeKey("DbgRoutes", 10);   // 参数名本身
			fprintf(stderr, "[KEYX] slot=%u raw=%u ctx=%u named=%u param=%u%c", Slot, HR, HC, HN, HP, 10);
			fflush(stderr);
		}
		try {
			// GetEleOrderSize 返回的是**元素个数**（= Size/sizeof(Element)），
			// 不能再除 sizeof(Element)——那会把容量算成 0，`(cap) > Slot`
			// 恒为假，本函数每次都在这里 return，EES 里的 DbgRoutes 从不更新，
			// ServiceRouteDomain 于是拿到空 Routes、[RT] valid=0、
			// 捕获阶段没有任何键可匹配，整条链停在占位处。
			Ok = ReadElementEnvironmentSearcherFunction(Dom, IV) &&
				ElementOrderSetTest(IV, ElementOrderSet) &&
				GetEleOrderSize(IV) > Slot;
		}
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
		ReleaseElementFunction(EmptyElement, Dom);
		ReleaseElementFunction(EmptyElement, Key);
		ReleaseElementFunction(EmptyElement, CtxSI);
		if (!Ok) {
			fprintf(stderr, "[RAP] miss slot=%u ivks=%p ivn=%u gN=%u%c", Slot,
				(void*)IV.KeySpace,
				ElementOrderSetTest(IV, ElementOrderSet) ? GetEleOrderSize(IV) : 0,
				gDbgRoutesEl != nullptr && ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)
					? GetEleOrderSize(*gDbgRoutesEl) : 0, 10);
			fflush(stderr);
			ZeroElementFunction(EmptyElement, IV); return false;
		}
		SvcDiagF("[RAP] s1 slot=%u isz=%u\n", Slot, GetEleOrderSize(IV));
		Element& ISlot = GetEleOrder(IV, Slot);
		SvcDiagF("[RAP] s2 ks=%p sz=%u\n", (void*)ISlot.KeySpace, ISlot.Size);
		if (!ElementOrderSetTest(ISlot, ElementOrderSet) ||
			GetEleOrderSize(ISlot) < 3) {
			// å¿é¡»å¾æå­æ§½åéå»ºï¼ç´æ¥ `&= NO` ä¼ææ§ ISlot
			// æè¿°ç¬¦ä¸¢æï¼èå®èåè¿æç EES é¡µæ§½çå­å¨ï¼
			// ä¸ä¸æ¬¡è¯»åå°±æ¯æ¬ç©ºã
			Element NU, NO;
			NewUIntElementFunction(EmptyElement, NU);
			GetUIntElement(NU) = 3;
			UIntNewElementOrderFunction(NU, NO);
			ReleaseElementFunction(EmptyElement, NU);
			ReleaseElementFunction(EmptyElement, ISlot);
			ISlot &= NO;
		}
		// slot aliases into the process-lifetime gDbgRoutesEl table:
		// name/SLM/flag all owned by the global - no deep-copy of
		// heterogeneous SLM internals (DeepCopyElement on those AVs -
		// OPAV/RAP evidence) and no dangling after local release.
		SvcDiagF("[RAP] s3 slot=%u gN=%u ivN=%u\n", Slot,
			gDbgRoutesEl ? GetEleOrderSize(*gDbgRoutesEl) : 0u,
			GetEleOrderSize(IV));
		// Indexing past the table end reads a null KeySpace and faults:
		// gDbgRoutesEl 的容量就是元素个数。
		if (gDbgRoutesEl == nullptr ||
			Slot >= GetEleOrderSize(*gDbgRoutesEl)) {
			fprintf(stderr, "[RAP] skip-oob slot=%u\n", Slot); fflush(stderr);
			ZeroElementFunction(EmptyElement, IV);
			return false;
		}
		try {
			Element& MEnt = GetEleOrder(*gDbgRoutesEl, Slot);
			// 槽内可能残留同一块缓冲：早期 MEnt 与 ISlot 浅绑定时，下次
			// 循环再写就是 AV；而 [RAP] reissue 又从 MEnt 拷回同一份旧内容，
			// 永远修不好。EES 页槽自身已坏时只能就地重建，不从全局表回读。
			if (ISlot.KeySpace != nullptr && MEnt.KeySpace == ISlot.KeySpace) {
				ZeroElementFunction(EmptyElement, ISlot);
				Element NU3, NO3;
				NewUIntElementFunction(EmptyElement, NU3);
				GetUIntElement(NU3) = 3;
				UIntNewElementOrderFunction(NU3, NO3);
				ReleaseElementFunction(EmptyElement, NU3);
				ISlot &= NO3;
				fprintf(stderr, "[RAP] alias-rebuild slot=%u%c", Slot, 10);
				fflush(stderr);
			}
			// â å¿é¡»æ·±æ·è´åå¥ã`|=` åªæ ISlot çå­æ§½å«å
			// å°å¨å±è¡¨ MEnt ä¸ï¼MEnt ä¸ä¸æ¬¡éåï¼åä¸ Slot è¢«å
			// register ä¸æ¬¡ï¼æ¶ï¼ISlot å°±æåè¢«éæ¾çæ§ç¼å²åº
			// ââ æè·æ«æè¯» EES éç DbgRoutes é¡¹æ¶ï¼åå­å­èçèµ·æ¥å®å¨
			// æ­£ç¡®ï¼ElementEqual å´ä¸å¾å¤ä¸ç­ã
			// CopyElementFunction is a SHALLOW copy: both ISlot and MEnt then
			// share one KeySpace. When this same slot is re-registered the
			// global table rewrites its buffer, and every EES slot that was
			// shallow-bound to it starts pointing at the freed block - the
			// name bytes still look perfect but ElementEqual says "not equal",
			// which is exactly the nomatch-with-foundAt-and-eq=1 signature.
			// The key (child 0) is small and always safe to own; deep-copy it
			// so the route slot keeps its own storage.
			DbgRoutesOwnKeyGuarded(GetEleOrder(MEnt, 0), GetEleOrder(ISlot, 0), Slot);
			// The SLM child (index 1) is the ONLY thing ServiceRouteDomain
			// accepts a pair by, and it is never populated above: the code set
			// ISlot from the global table with CopyElementFunction (shallow),
			// then a re-registration rebuilt the slot and left child 1 empty.
			// Result: mslm=1 but sslm=0 on EVERY slot - the route table shows
			// the key, the domain drops the pair, and the solution never builds.
			// Re-point child 1 at the global table's SLM (alias, not deep copy:
			// the SLM is heterogeneous and DeepCopyElement AVs on it).
			{
				Element& MG = GetEleOrder(MEnt, 1);
				Element& SG = GetEleOrder(ISlot, 1);
				if (MG.KeySpace != nullptr && SG.KeySpace != MG.KeySpace) {
					SG |= MG;
					fprintf(stderr, "[RAPX] repointer slot=%u%c", Slot, 10);
					fflush(stderr);
				}
			}
			// Always-on: report whether the SLM child actually landed in the
			// route slot. ServiceRouteDomain drops any pair whose SLM is null,
			// so a registration that "succeeds" (code=1) but stores an empty
			// SLM makes the solution invisible to the build domain even though
			// its key is present in the route table.
			{
				Element& MS = GetEleOrder(MEnt, 1);
				Element& SS = GetEleOrder(ISlot, 1);
				char KB[64]; unsigned int KP = 0;
				Element& MK = GetEleOrder(MEnt, 0);
				if (MK.KeySpace != nullptr) {
					unsigned int KL = MK.Size;
					while (KL > 0 && (MK.KeySpace[KL-1] == 0 || MK.KeySpace[KL-1] == 10)) KL--;
					KP = (unsigned int)sprintf_s(KB, sizeof(KB), "%.*s", (int)KL, MK.KeySpace);
				} else KB[0] = 0;
				fprintf(stderr, "[RAPX] slot=%u key=%s mslm=%d sslm=%d%c",
					Slot, KB, (int)(MS.KeySpace != nullptr),
					(int)(SS.KeySpace != nullptr), 10);
				fflush(stderr);
			}
			// 校验到位置：EES 页槽的子槽可能是释放后的残留描述符，
			// 此刻 |= 不一定生效（名字看似正确、ElementEqual 却判不等）。
			if (GetEleOrder(ISlot, 0).KeySpace == nullptr &&
				GetEleOrder(MEnt, 0).KeySpace != nullptr) {
				ZeroElementFunction(EmptyElement, ISlot);
				Element NU2, NO2;
				NewUIntElementFunction(EmptyElement, NU2);
				GetUIntElement(NU2) = 3;
				UIntNewElementOrderFunction(NU2, NO2);
				ReleaseElementFunction(EmptyElement, NU2);
				ISlot &= NO2;
				CopyElementFunction(GetEleOrder(MEnt, 0), GetEleOrder(ISlot, 0));
				CopyElementFunction(GetEleOrder(MEnt, 1), GetEleOrder(ISlot, 1));
				CopyElementFunction(GetEleOrder(MEnt, 2), GetEleOrder(ISlot, 2));
				fprintf(stderr, "[RAP] reissue slot=%u%c", Slot, 10); fflush(stderr);
			}
			// ★ 拒绝损坏槽：MEnt 与 ISlot 别名时上面那条 reissue 拷回的就是
			// 同一份坏内容。语境项一旦是坏的视图，后续每次迭代都在它上面
			// AV（[RAP] keycopy seh 每次 register 一条），捕获/构建永远拿不到
			// 合法路由。这里只接受"刚按 3 个子槽建好的算子槽"，其余一律
			// 当登记失败如实报出，让上层知道路由没进去。
			if (ISlot.KeySpace == nullptr || ISlot.Size != 3 * sizeof(Element) ||
				GetEleOrder(ISlot, 0).KeySpace == nullptr ||
				GetEleOrder(ISlot, 1).KeySpace == nullptr) {
				fprintf(stderr, "[RAP] bad-slot slot=%u sz=%u k0=%d k1=%d%c", Slot,
					(unsigned int)ISlot.Size,
					(int)(GetEleOrder(ISlot, 0).KeySpace != nullptr),
					(int)(GetEleOrder(ISlot, 1).KeySpace != nullptr), 10);
				fflush(stderr);
				Ok = false;
			}
		}
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, IV);
		return Ok;
	}

static void DbgCtxPutInner(Element& PutDom, Element& EES)
	{
		try { PutElementEnvironmentSearcherFunction(PutDom, EES); } catch (Element& _e) { fprintf(stderr, "[CTXPUT] throw elem sz=%u\n", _e.Size); fflush(stderr); } catch (...) { fprintf(stderr, "[CTXPUT] throw other\n"); fflush(stderr); }
	}
	__declspec(noinline) static void DbgCtxPutGuarded(Element& PutDom, Element& EES)
	{
		__try {
			DbgCtxPutInner(PutDom, EES);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[CTXPUT] seh code=0x%08X\n", GetExceptionCode()); fflush(stderr);
		}
	}
	static unsigned int LeftRoutesMapN(Element& Routes)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		try {
			if (Routes.KeySpace == nullptr || Routes.Size < sizeof(Element) * 2) return 0;
			Element& E = GetEleOrder(Routes, 0);
			if (E.KeySpace == nullptr || E.Size < sizeof(Element) * 3) return 0;
			Element& SLM = GetEleOrder(E, 1);
			if (SLM.KeySpace == nullptr || SLM.Size < sizeof(Element) * 6) return 0;
			Element& S2 = GetEleOrder(SLM, SL_SecoundMap);
			if (S2.KeySpace == nullptr || S2.Size < sizeof(Element) * 2) return 0;
			Element& P2 = GetEleOrder(S2, SLNO_Parameter);
			if (P2.KeySpace == nullptr || P2.Size < sizeof(Element) * 2) return 0;
			return GetUIntElement(GetEleOrder(P2, SLNO_End));
		}
		catch (...) { return 0; }
	}

	static void DbgCtxPutItem(Element& Env, const char* Name, Element& Value)
	{
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element Key, CtxSI, PutDom, CU;
		DbgMakeBytesE(Name, (unsigned int)strlen(Name) + 1, Key);
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxSI);
		ReleaseElementFunction(EmptyElement, CU);
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = 3;
		UIntNewElementOrderFunction(CU, PutDom);
		ReleaseElementFunction(EmptyElement, CU);
		// Put only writes values into existing item slots - a missing key
		// throws OrderOut at SubEESOutTest (select returns UINT_MAX).
		// Probe first: Read -> when absent Login+Sort creates the slot.
		{
			bool Exists = false;
			{
				Element RD, RCU, PV;
				NewUIntElementFunction(EmptyElement, RCU);
				GetUIntElement(RCU) = 3;
				UIntNewElementOrderFunction(RCU, RD);
				ReleaseElementFunction(EmptyElement, RCU);
				GetEleOrder(RD, 0) |= CtxSI;
				GetEleOrder(RD, 1) |= Key;
				GetEleOrder(RD, 2) |= EES;
				try {
					Exists = ReadElementEnvironmentSearcherFunction(RD, PV) &&
						PV.KeySpace != nullptr;
				}
				catch (...) { Exists = false; }
				ZeroElementFunction(EmptyElement, PV);
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 2));
				ReleaseElementFunction(EmptyElement, RD);
			}
			if (!Exists) {
				Element Pair2;
				NewOrderedPairFunction(EmptyElement, Pair2);
				GetEleOrder(Pair2, 0) |= CtxSI;
				GetEleOrder(Pair2, 1) |= Key;
				try {
					LoginElementEnvironmentSearcherFunction(Pair2, EES);
					SortElementEnvironmentSearcherFunction(EmptyElement, EES);
				}
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 1));
				ReleaseElementFunction(EmptyElement, Pair2);
			}
		}
		Element PutVal;
		// 深拷贝前的表内 SLM 大小指纹：路由表里 SLM 的第二图节点数若在
		// 这一步被截断，后面工厂拿到的 [C2ND] end 必然也是截断值。
		{
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			unsigned int N0 = Value.KeySpace != nullptr && Value.Size >= sizeof(Element) ? LeftRoutesMapN(Value) : 0;
			fprintf(stderr, "[CTXP] pre dc n=%u sz=%u%c", N0, Value.Size, 10);
			fflush(stderr);
		}
		DeepCopyElement(Value, PutVal);
		{
			fprintf(stderr, "[CTXP] post dc mapn=%u sz=%u%c", LeftRoutesMapN(PutVal), PutVal.Size, 10);
			fflush(stderr);
		}
		GetEleOrder(PutDom, 0) |= CtxSI;
		GetEleOrder(PutDom, 1) |= Key;
		GetEleOrder(PutDom, 2) &= PutVal;
		DbgCtxPutGuarded(PutDom, EES);
		{
			// 写进 EES 之后再读回一次：路由表里的 SLM 若在这一步被截断，
			// 说明是 EnvironmentSearcher 的 Put/Sort 路径在改写异构子树。
			fprintf(stderr, "[CTXP] after put src_n=%u%c", LeftRoutesMapN(PutVal), 10);
			fflush(stderr);
			Element Back;
			Element RD, RCU, PV;
			NewUIntElementFunction(EmptyElement, RCU);
			GetUIntElement(RCU) = 3;
			UIntNewElementOrderFunction(RCU, RD);
			GetEleOrder(RD, 0) |= CtxSI;
			GetEleOrder(RD, 1) |= Key;
			GetEleOrder(RD, 2) |= EES;
			try {
				if (ReadElementEnvironmentSearcherFunction(RD, PV)) {
					fprintf(stderr, "[CTXP] readback n=%u sz=%u%c", LeftRoutesMapN(PV), PV.Size, 10);
				}
				else {
					fprintf(stderr, "[CTXP] readback miss%c", 10);
				}
			}
			catch (...) { fprintf(stderr, "[CTXP] readback throw%c", 10); }
			ZeroElementFunction(EmptyElement, PV);
			ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(RD, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(RD, 2));
			ReleaseElementFunction(EmptyElement, RD);
			ReleaseElementFunction(EmptyElement, RCU);
			ReleaseElementFunction(EmptyElement, Back);
			fflush(stderr);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(PutDom, 1));
		ReleaseElementFunction(EmptyElement, GetEleOrder(PutDom, 2));
		ReleaseElementFunction(EmptyElement, PutDom);
		ReleaseElementFunction(EmptyElement, Key);
		ReleaseElementFunction(EmptyElement, CtxSI);
	}

	// Ensure a string-keyed shared item exists in the 0xFF00 context:
	// probe Read -> Login+Sort when missing -> Put key-as-init-value.
	// Common params that appear as map-tree leaves (BCR/BKDom/Produced)
	// are excluded from InitSandboxCommonVars auto-registration and the
	// failed service-prepare path never logged them - without the item
	// the leaf resolution throws and the node reverts forever.
	static void DbgCtxEnsureItem(Element& Env, const char* Name)
	{
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element Key, CtxSI, Dom, CU;
		DbgMakeBytesE(Name, (unsigned int)strlen(Name) + 1, Key);
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxSI);
		ReleaseElementFunction(EmptyElement, CU);
		// probe
		bool Exists = false;
		{
			NewUIntElementFunction(EmptyElement, CU);
			GetUIntElement(CU) = 3;
			UIntNewElementOrderFunction(CU, Dom);
			ReleaseElementFunction(EmptyElement, CU);
			Element PV;
			GetEleOrder(Dom, 0) |= CtxSI;
			GetEleOrder(Dom, 1) |= Key;
			GetEleOrder(Dom, 2) |= EES;
			try {
				Exists = ReadElementEnvironmentSearcherFunction(Dom, PV) &&
					PV.KeySpace != nullptr;
			}
			catch (...) { Exists = false; }
			ZeroElementFunction(EmptyElement, PV);
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
			ReleaseElementFunction(EmptyElement, Dom);
		}
		if (!Exists) {
			Element Pair2;
			NewOrderedPairFunction(EmptyElement, Pair2);
			GetEleOrder(Pair2, 0) |= CtxSI;
			GetEleOrder(Pair2, 1) |= Key;
			try {
				LoginElementEnvironmentSearcherFunction(Pair2, EES);
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 1));
			ReleaseElementFunction(EmptyElement, Pair2);
		}
		// init value: only fill when the item is still empty
		{
			NewUIntElementFunction(EmptyElement, CU);
			GetUIntElement(CU) = 3;
			UIntNewElementOrderFunction(CU, Dom);
			ReleaseElementFunction(EmptyElement, CU);
			Element PV;
			bool HasVal = false;
			GetEleOrder(Dom, 0) |= CtxSI;
			GetEleOrder(Dom, 1) |= Key;
			GetEleOrder(Dom, 2) |= EES;
			try {
				HasVal = ReadElementEnvironmentSearcherFunction(Dom, PV) &&
					PV.KeySpace != nullptr;
			}
			catch (...) { HasVal = false; }
			ZeroElementFunction(EmptyElement, PV);
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
			if (!HasVal) {
				Element Val;
				DeepCopyElement(Key, Val);
				GetEleOrder(Dom, 0) |= CtxSI;
				GetEleOrder(Dom, 1) |= Key;
				GetEleOrder(Dom, 2) &= Val;
				try { PutElementEnvironmentSearcherFunction(Dom, EES); }
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
			}
			ReleaseElementFunction(EmptyElement, Dom);
		}
		ReleaseElementFunction(EmptyElement, Key);
		ReleaseElementFunction(EmptyElement, CtxSI);
	}

	// �� 0xFF00 �ﾳ����������������Э��ͬ ServiceEnginePrepareFunction ��2��
	// Ensure an SI-keyed constant item in the 0xFF00 context - mirror of
	// ServiceEnginePrepareFunction's PutSvcItem (probe -> Login+Sort -> Put).
	// The sandbox inspire path never runs ServiceEnginePrepareFunction, so
	// .pi "SuperIndex <SI>" leaves resolve to empty elements; e.g. WaitMs
	// then has Size!=4 and ServiceFormReceipt degrades to a single scan
	// (timeout=0), killing the Calculator chain right after FormSubmit.
	static void DbgCtxPutSIConst(Element& Env, unsigned int ItemUInt, Element& Value)
	{
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element ItemSI, SlotSI, EESPara, ParaPair, CU;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, ItemSI);
		GetUIntElement(CU) = 3;
		UIntNewElementOrderFunction(CU, EESPara);
		GetEleOrder(EESPara, 0) |= ItemSI;
		GetEleOrder(EESPara, 2) |= EES;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetUIntElement(CU) = ItemUInt;
		UIntToSuperIndexFunction(CU, SlotSI);
		ReleaseElementFunction(EmptyElement, CU);
		bool Exists = false;
		{
			GetEleOrder(EESPara, 1) |= SlotSI;
			Element Probe;
			try {
				Exists = ReadElementEnvironmentSearcherFunction(EESPara, Probe) &&
					!NullElementSetTest(Probe, NullElementSet);
				ZeroElementFunction(EmptyElement, Probe);
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
		}
		if (!Exists) {
			GetEleOrder(ParaPair, 0) |= ItemSI;
			GetEleOrder(ParaPair, 1) |= SlotSI;
			try {
				LoginElementEnvironmentSearcherFunction(ParaPair, EES);
				SortElementEnvironmentSearcherFunction(EmptyElement, EES);
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		}
		{
			GetEleOrder(EESPara, 1) |= SlotSI;
			Element Keep;
			DeepCopyElement(Value, Keep);
			GetEleOrder(EESPara, 2) &= Keep;
			GetEleOrder(EESPara, 0) |= ItemSI;
			try { PutElementEnvironmentSearcherFunction(EESPara, EES); }
			catch (...) {}
			GetEleOrder(EESPara, 2) |= EES;
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
		}
		ReleaseElementFunction(EmptyElement, ItemSI);
		ReleaseElementFunction(EmptyElement, SlotSI);
		ReleaseElementFunction(EmptyElement, EESPara);
		ReleaseElementFunction(EmptyElement, ParaPair);
	}

	static void DbgCtxPutSIConstStr(Element& Env, unsigned int ItemUInt, const char* S)
	{
		Element StrE, SV;
		NewStringFunction(EmptyElement, StrE);
		GetStringElement(StrE) = S;
		StringToStreamFunction(StrE, SV);
		DbgCtxPutSIConst(Env, ItemUInt, SV);
		ReleaseElementFunction(EmptyElement, SV);
		ReleaseElementFunction(EmptyElement, StrE);
	}

	static void DbgCtxPutSIConstUInt(Element& Env, unsigned int ItemUInt, unsigned int V)
	{
		Element ValU;
		NewUIntElementFunction(EmptyElement, ValU);
		GetUIntElement(ValU) = V;
		DbgCtxPutSIConst(Env, ItemUInt, ValU);
		ReleaseElementFunction(EmptyElement, ValU);
	}

	static void DbgCtxPutSIConstBool(Element& Env, unsigned int ItemUInt, bool V)
	{
		Element ValB;
		NewBoolElementFunction(EmptyElement, ValB);
		GetBoolElement(ValB) = V;
		DbgCtxPutSIConst(Env, ItemUInt, ValB);
		ReleaseElementFunction(EmptyElement, ValB);
	}

	static bool DbgInspireFetch(Element& Env, Element& Engine, Element& BSDM, Element& ACM)
	{
		BootstrapEngWatchPoll("fetch-entry");
		using namespace BootstrapInspireContext;
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element UIntE, CtxSI, EngineSI, BSDMSI, ACMSI, ParaOrder;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = ContextSI;
		UIntToSuperIndexFunction(UIntE, CtxSI);
		GetUIntElement(UIntE) = KRSPDZSI;
		UIntToSuperIndexFunction(UIntE, EngineSI);
		GetUIntElement(UIntE) = DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntE, BSDMSI);
		GetUIntElement(UIntE) = AddressCreaterSI;
		UIntToSuperIndexFunction(UIntE, ACMSI);
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntE);
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		GetEleOrder(ParaOrder, 1) |= EngineSI;
		ReadElementEnvironmentSearcherFunction(ParaOrder, Engine);
		BootstrapEngWatchPoll("fetch-eng-read");
		BootstrapEngWatchArm(Engine.KeySpace);
		unsigned int FetchW0 = Engine.KeySpace != nullptr && Engine.Size >= 4
			? *(unsigned int*)Engine.KeySpace : 0;
		{
			char TB[33]; unsigned int TN = Engine.Size < 32 ? Engine.Size : 32;
			for (unsigned int TI = 0; TI < TN && Engine.KeySpace != nullptr; TI++) {
				unsigned char C = (unsigned char)Engine.KeySpace[TI];
				TB[TI] = (C >= 32 && C < 127) ? (char)C : (char)46;
			}
			TB[TN] = 0;
			SvcDiagF("[IST] fetch eng=%p sz=%u raw=%s%c",
				(void*)Engine.KeySpace, Engine.Size, Engine.KeySpace ? TB : "null", 10);
			fflush(stderr);
		}
		BootstrapEngWatchPoll("fetch-pre-bsdm");
		GetEleOrder(ParaOrder, 1) |= BSDMSI;
		ReadElementEnvironmentSearcherFunction(ParaOrder, BSDM);
		BootstrapEngWatchPoll("fetch-post-bsdm");
		if (Engine.KeySpace != nullptr && Engine.Size >= 4 &&
			*(unsigned int*)Engine.KeySpace != FetchW0) {
			fprintf(stderr, "[ENGCORRUPT] fetch after-BSDM%c", 10); fflush(stderr);
		}
		GetEleOrder(ParaOrder, 1) |= ACMSI;
		ReadElementEnvironmentSearcherFunction(ParaOrder, ACM);
		BootstrapEngWatchPoll("fetch-post-acm");
		if (Engine.KeySpace != nullptr && Engine.Size >= 4 &&
			*(unsigned int*)Engine.KeySpace != FetchW0) {
			fprintf(stderr, "[ENGCORRUPT] fetch after-ACM%c", 10); fflush(stderr);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, EngineSI);
		ReleaseElementFunction(EmptyElement, BSDMSI);
		ReleaseElementFunction(EmptyElement, ACMSI);
		return KRSPollingDrivenZeroTest(Engine, KRSPollingDrivenZero);
	}

	// 解法档案字典挂接（独立块）：Math_KRS 全槽扫描 + MathInit_KRS/Calc_KRS
	// 直挂 + 字典 reload。inspire.start 在 attach=1 时调用；attach=0 会话
	// 若引擎停滞（脚本引用了档案里的复合解法），step 侧懒调一次补齐。

	static bool SvcArchiveAttachBlock(Element& Env,
		unsigned int libEntry, unsigned int libOffset)
	{
		extern bool BootstrapAttachInspireSolutionsFunction(
			Element& Domain, Element& Range);
		Element Engine, BSDM, ACM;
		ElementViewGuard GEngine(Engine), GBSDM(BSDM), GACM(ACM);
		bool Fetched = false;
		try { Fetched = DbgInspireFetch(Env, Engine, BSDM, ACM); }
		catch (...) { Fetched = false; }
		if (!Fetched || BSDM.KeySpace == nullptr) return false;
		Element& CoreKRSD = GetEleOrder(Env, Environment::CoreKRSDictionaries);
		Element& EES = GetEleOrder(Env, Environment::EES);
		auto ProbeBSDM = [&](const char* Tag) {
			Element PB;
			bool POk = false;
			try { POk = DbgFetchBSDM(Env, PB); } catch (...) { POk = false; }
			SvcDiagF("[BST] %s ok=%d sz=%u ordset=%d ks=%p%c", Tag, (int)POk,
				POk ? GetEleOrderSize(PB) : 0u,
				POk && ElementOrderSetTest(PB, ElementOrderSet) ? 1 : 0,
				POk ? (void*)PB.KeySpace : nullptr, 10);
			fflush(stderr);
			ZeroElementFunction(EmptyElement, PB);
		};
		ProbeBSDM("pre-attach");

		Element ADom, AR, AU1, AU2, ACount;
		NewUIntElementFunction(EmptyElement, ACount);
		GetUIntElement(ACount) = 4;
		UIntNewElementOrderFunction(ACount, ADom);
		NewUIntElementFunction(EmptyElement, AU1);
		GetUIntElement(AU1) = libEntry;
		NewUIntElementFunction(EmptyElement, AU2);
		GetUIntElement(AU2) = libOffset;
		GetEleOrder(ADom, 0) |= Engine;
		GetEleOrder(ADom, 1) &= AU1;
		GetEleOrder(ADom, 2) &= AU2;
		GetEleOrder(ADom, 3) |= BSDM;
		NewUIntElementFunction(EmptyElement, AR);
		try { BootstrapAttachInspireSolutionsFunction(ADom, AR); }
		catch (...) {}
		ProbeBSDM("post-math-attach");
		ZeroElementFunction(EmptyElement, GetEleOrder(ADom, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ADom, 3));
		ReleaseElementFunction(EmptyElement, ADom);
		ReleaseElementFunction(EmptyElement, AU1);
		ReleaseElementFunction(EmptyElement, AU2);
		ReleaseElementFunction(EmptyElement, ACount);
		ReleaseElementFunction(EmptyElement, AR);

		// MathInit_KRS (66136/0xD0000) + Calc_KRS (66138/0xE0000)
		// Calc_Service_KRS(66175/0x340000): separated L3 service-execution
		// solutions must be capturable in dbg sandbox, so attach it too.
		static const unsigned int NewLibs[][2] = {
			{ 66136, 0 }, { 66139, 0 },
			{ 66175, 0 },   // LAST: overrides same-name keys
			//   from Calc_KRS (BSDM is write-last-wins)
		};
		for (unsigned int NL = 0; NL < sizeof(NewLibs) / sizeof(NewLibs[0]); NL++) {
			bool NLOk = DbgAttachLibGuarded(Engine, BSDM,
				NewLibs[NL][0], NewLibs[NL][1]);
			fprintf(stderr, "[NLB] attach %u -> %d\n",
				NewLibs[NL][0], (int)NLOk); fflush(stderr);
		}
		ProbeBSDM("post-newlib-attach");

		Element LDom, LC, LU;
		NewUIntElementFunction(EmptyElement, LU);
		GetUIntElement(LU) = 2;
		UIntNewElementOrderFunction(LU, LDom);
		ReleaseElementFunction(EmptyElement, LU);
		GetEleOrder(LDom, 0) |= CoreKRSD;
		GetEleOrder(LDom, 1) |= EES;
		NewUIntElementFunction(EmptyElement, LC);
		try { BootstrapLoadInspireDictionariesFunction(LDom, LC); }
		catch (...) {}
		SvcDiagF("[DDE] reload=%u%c",
			LC.KeySpace != nullptr ? GetUIntElement(LC) : 999, 10);
		ProbeBSDM("post-reload");
		ZeroElementFunction(EmptyElement, GetEleOrder(LDom, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(LDom, 1));
		ReleaseElementFunction(EmptyElement, LDom);
		ReleaseElementFunction(EmptyElement, LC);
		return true;
	}

	// 懒挂接执行入口（handler 层，step 返回后锁已释放）：把一次完整档案
	// 挂接补上，供 attach=0 会话在「有挂起但长期无派单」时自愈。
	// 归档后挂接：daemon 触发。把目标库的档案注册进自举构建字典（SMIMD）。
	// 用户指出的可见性关键：方案必须在加载时注册进自举建构字典，
	// 运行期翻字典即可得知有哪些方案。不挂接则档案在盘上但不可用。
	bool SvcArchiveAttachLibPublic(Element& Env,
		unsigned int libEntry, unsigned int libOffset)
	{
		if (Env.KeySpace == nullptr || libEntry == 0) return false;
		try { return SvcArchiveAttachBlock(Env, libEntry, libOffset); }
		catch (...) { return false; }
	}

	bool SvcSandboxLazyAttachIfPending(Element& Env)
	{
		if (!gSandboxLazyAttachPending) return false;
		gSandboxLazyAttachPending = false;
		if (gSandboxAttachDone || !gSandboxAttachSkipped) return false;
		fprintf(stderr, "[LZA] lazy archive attach begin\n"); fflush(stderr);
		bool Ok = false;
		try { Ok = SvcArchiveAttachBlock(Env); }
		catch (...) { Ok = false; }
		fprintf(stderr, "[LZA] done ok=%d\n", (int)Ok); fflush(stderr);
		if (Ok) { gSandboxAttachDone = true; gSandboxAttachSkipped = false; }
		return Ok;
	}

	// sandbox.inspire.start��Domain={Env} �� Range={code,step,finished,...}
	// code: 1=���� 0=����δ���� 3=DbgInspireLoop ����ʧ�� 4=����ʧ��
	// Forward decls for the hole-reuse veto (defined with the CalcPostKeyed helpers further down). The owner table maps a business-QFM slot to the task key whose live Pending|Inspire placeholder still holds it.
	static std::map<unsigned int, std::string> SvcPostSlotOwner;
	static bool SvcPostSlotReserve(unsigned int Addr);

	bool ServiceSandboxInspireStartFunction(Element& Domain, Element& Range)
	{
		// 语义说明：inspire.start 就是「重置 + 再部署」。不要在这里做
		// 幂等短路——短路会让上一轮的链留在图里，同键再投递被信号量
		// 判为 busy（[SEM] bk-skip busy），用户看到的是「投递没反应」。
		// 真正需要避免的是「后台每 10s 自动重臂」，那在插件侧已按
		// pid + 用户介入锁定解决。
		//
		// 但**有活跃链时不重臂**：这时重臂等于把用户正在跑的链清掉，而且
		// 实测重臂在"上一轮刚跑过链"的状态下有概率失败（返回 code=3）或
		// 卡在部署的 fetch 阶段。系统调试的语义是"准备好之后一路投递/步进"，
		// 链在飞时再点"启动"只应保证就绪。
		// 已就绪直接成功，**不做重臂**：实测"上一轮跑过链之后再重臂"会在
		// 部署的 fetch 阶段失败（返回 code=3），用户看到的却是「投递失败」。
		// 需要真正重置时走 sandbox.exit（拆引擎会把 gSandboxInspireReady 清掉）。
		bool DoAttach = true;
		if (GetEleOrderSize(Domain) > 1 && GetEleOrder(Domain, 1).KeySpace != nullptr)
			DoAttach = GetUIntElement(GetEleOrder(Domain, 1)) != 0;
		if (gSandboxStepEngine != nullptr && gSandboxInspireReady &&
			(!DoAttach || !gSandboxAttachSkipped)) {
			bool BsdmHealthy = false;
			if (GetEleOrderSize(Domain) > 0) {
				Element PB;
				ElementViewGuard GPB(PB);
				try {
					if (DbgFetchBSDM(GetEleOrder(Domain, 0), PB) &&
						PB.KeySpace != nullptr &&
						ElementOrderSetTest(PB, ElementOrderSet) &&
						GetEleOrderSize(PB) >= 2 &&
						DcReadable(PB.KeySpace, PB.Size) &&
						GetEleOrder(PB, 1).KeySpace != nullptr) {
						using namespace BootstrapSolutionDictionariesManager_Struct;
						Element& PrmB = GetEleOrder(PB, BSDM_Parameter);
						unsigned int EndB = (ElementOrderSetTest(PrmB, ElementOrderSet) &&
							GetEleOrderSize(PrmB) > BSDM_End &&
							GetEleOrder(PrmB, BSDM_End).KeySpace != nullptr &&
							GetEleOrder(PrmB, BSDM_End).Size >= sizeof(unsigned int))
							? GetUIntElement(GetEleOrder(PrmB, BSDM_End)) : 0u;
						BsdmHealthy = (EndB == 0u || GetEleOrder(PB, 0).KeySpace != nullptr);
					}
				}
				catch (...) { BsdmHealthy = false; }
			}
			if (BsdmHealthy) {
				extern void BootstrapResetHealDone();
				extern void BootstrapPostGateReset();
				BootstrapInspireSemResetAll();
				BootstrapResetHealDone();
				BootstrapPostGateReset();
				SvcPostSlotOwner.clear();
				if (gSandboxStepFinished) {
					gSandboxStepFinished = false;
					try {
						using namespace KRSPollingDrivenZero_Struct;
						GetUIntElement(GetEleOrder(
							GetEleOrder(*gSandboxStepEngine, KRSPDZ_RecursionOrder),
							KRSPDZ_RecursionState)) = 0;
					}
					catch (...) {}
				}
				InitSandboxStepRange(Range);
				SetSandboxCode(Range, 1);
				if (SvcDiagOn()) {
					fprintf(stderr,
						"[IST] already-ready -> keep engine (no rearm)%c", 10);
					fflush(stderr);
				}
				return true;
			}
		}
		// BSDM 字典 SLM 查找注入给自举层
		// （Bootstrap_Base 无 BSDM 实现，需宿主注入）。
		{
			extern bool SvcBSDMFindSLM(Element&, Element&, Element&);
			extern void BootstrapSetBSDMFindSLM(bool (*)(Element&, Element&, Element&));
			BootstrapSetBSDMFindSLM(&SvcBSDMFindSLM);
			extern void BootstrapWaitYieldHookSet(bool (*Fn)(void));
			// Reserve slots still held by live post placeholders so the
			// allocator stops recycling them (see SvcPostSlotReserve).
			extern void QuestionFlowSlotReserveHookSet(bool (*Fn)(unsigned int));
			QuestionFlowSlotReserveHookSet(&SvcPostSlotReserve);
			SvcPostSlotOwner.clear();
			BootstrapWaitYieldHookSet(&SvcSandboxWaitYield);
			extern void BootstrapResetHealDone();
			BootstrapResetHealDone();
			extern void BootstrapPostGateReset();
			BootstrapPostGateReset();
		}
		SvcHeapChk("start-entry");
		if (gSandboxStepEngine != nullptr || gSandboxAllotBusy.load()) {
			TeardownSandboxStepEngine();
		}
		gSandboxWaitAbort = false;
		// 在飞信号量：沙盒调试链启用门控（主流水线不经此路径，
		// 门控保持关闭——旧引擎行为不变）。复位清上轮残留。
		BootstrapInspireSemResetAll();
		BootstrapInspireSemGateSet(true);
		// 系统调试作用域：新一轮调试从空键集合开始（只跟踪本次投递的链）
		fprintf(stderr, "[TDN] stage=2 scope-reset\n"); fflush(stderr);
		try { BootstrapDbgScopeReset(); } catch (...) {}
		gDbgScopeVarNames.clear();
		fprintf(stderr, "[TDN] stage=3 varbind\n"); fflush(stderr);
		{
			std::lock_guard<std::recursive_mutex> GL2(gSandboxVarBindMtx);
			if (gDbgScopeVarBind != nullptr) {
				ReleaseElementFunction(EmptyElement, *gDbgScopeVarBind);
				delete gDbgScopeVarBind;
				gDbgScopeVarBind = nullptr;
			}
		}
		// The route table is process-lifetime state: Prepare-stage
		// registrations already landed in it and destroying it here threw
		// every one of them away before the chain could use them.
		// It is refreshed (slot 0 rewritten) further below instead.

		InitSandboxStepRange(Range);
		DbgPrefetchMissSet().clear();
		Element& Env = GetEleOrder(Domain, 0);
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element& CoreKRSD = GetEleOrder(Env, Environment::CoreKRSDictionaries);

		// �����ﾳϵͳ�ݵ�ȷ����ר�û���+BSDM+ACM �� 0xFF00��
		{
			Element UIntE, LoadDomain, Count;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = 2;
			UIntNewElementOrderFunction(UIntE, LoadDomain);
			ReleaseElementFunction(EmptyElement, UIntE);
			GetEleOrder(LoadDomain, 0) |= CoreKRSD;
			GetEleOrder(LoadDomain, 1) |= EES;
			NewUIntElementFunction(EmptyElement, Count);
			try { BootstrapLoadInspireDictionariesFunction(LoadDomain, Count); }
			catch (...) {}
			ReleaseElementFunction(EmptyElement, Count);
			ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
			ReleaseElementFunction(EmptyElement, LoadDomain);
		}

		SvcHeapChk("post-load");
		BootstrapEngWatchPoll("post-load");
		fprintf(stderr, "[IST] s2 pre-fetch%c", 10); fflush(stderr);
		Element Engine, BSDM, ACM;
		ElementViewGuard GEngine(Engine), GBSDM(BSDM), GACM(ACM);
		if (DbgInspireFetch(Env, Engine, BSDM, ACM) &&
			!BootstrapInspireEngineShapeTest(Engine)) {
			// The registered engine item failed the shape probe (stale or
			// reused buffer). Re-run the dictionary ensure: its strengthened
			// probe rebuilds and re-registers a fresh engine, then re-fetch.
			ZeroElementFunction(EmptyElement, Engine);
			ZeroElementFunction(EmptyElement, BSDM);
			ZeroElementFunction(EmptyElement, ACM);
			Element ReDom, ReCount, ReU;
			NewUIntElementFunction(EmptyElement, ReU);
			GetUIntElement(ReU) = 2;
			UIntNewElementOrderFunction(ReU, ReDom);
			ReleaseElementFunction(EmptyElement, ReU);
			GetEleOrder(ReDom, 0) |= CoreKRSD;
			GetEleOrder(ReDom, 1) |= EES;
			NewUIntElementFunction(EmptyElement, ReCount);
			try { BootstrapLoadInspireDictionariesFunction(ReDom, ReCount); }
			catch (...) {}
			ReleaseElementFunction(EmptyElement, ReCount);
			ZeroElementFunction(EmptyElement, GetEleOrder(ReDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ReDom, 1));
			ReleaseElementFunction(EmptyElement, ReDom);
			DbgInspireFetch(Env, Engine, BSDM, ACM);
		}
		SandboxResetQuestionMap(Engine);
		if (!DbgInspireFetch(Env, Engine, BSDM, ACM) ||
			!BootstrapInspireEngineShapeTest(Engine)) {
			SetSandboxCode(Range, 0);
			ZeroElementFunction(EmptyElement, Engine);
			ZeroElementFunction(EmptyElement, BSDM);
			ZeroElementFunction(EmptyElement, ACM);
			return true;
		}
		extern bool BootstrapAttachInspireSolutionsFunction(
		Element& Domain, Element& Range);

		// BSDM 项健康探针：Size/ordset——挂接各阶段后确认活跃项未被写坏。
		auto ProbeBSDM = [&](const char* Tag) {
			Element PB;
			bool POk = false;
			try { POk = DbgFetchBSDM(Env, PB); } catch (...) { POk = false; }
			SvcDiagF("[BST] %s ok=%d sz=%u ordset=%d ks=%p%c", Tag, (int)POk,
				POk ? GetEleOrderSize(PB) : 0u,
				POk && ElementOrderSetTest(PB, ElementOrderSet) ? 1 : 0,
				POk ? (void*)PB.KeySpace : nullptr, 10);
			fflush(stderr);
			ZeroElementFunction(EmptyElement, PB);
		};
		ProbeBSDM("pre-attach");

	// 解法字典挂接：辅助库档案→SMIMD 持久化到字典对象，再重跑
		// 一遍启发字典加载进活动 BSDM——统一调度的解法数据源。
		// （幂等：已持久化字典的库仅走 Login 探测。）
		if (DoAttach) {
			if (!gSandboxAttachDone) {
				gSandboxAttachDone = SvcArchiveAttachBlock(Env);
			}
			gSandboxAttachSkipped = false;
		}
		else if (!gSandboxAttachDone) {
			// 跳过档案挂接：脚本调试常态（SLM 由 stem 物化、运算走运算字典）。
			// 若脚本引用档案复合解法，step 停滞时由懒挂接补一次。
			gSandboxAttachSkipped = true;
		}

		// Purge the service-loop chain prepare registered on the shared
		// engine before deploying DbgInspireLoop (slots + zombies).
		// Skip when the daemon engine thread is driving it: the loop is
		// live traffic then (service op dispatch), not a zombie chain.
		try { if (!SvcEngineDrivenFlag()) SandboxPurgeServiceLoop(Engine); }
		catch (...) {}
		fprintf(stderr, "[IST] s3 pre-install%c", 10); fflush(stderr);
		InstallSvcPMapSet(Engine);
		fprintf(stderr, "[IST] s4 pre-slm%c", 10); fflush(stderr);

		Element SLM, VarBind;
		// ★ `QA_SANDBOX_NO_LOOP=1`：只部署单跳调试壳，不装自举主循环。
		//
		// 为什么需要：想验证"第二跳本身通不通"时，主循环会一起跑并
		// 与单跳投递争抢状态——实测直接 `sandbox.dbg.case` 投递
		// `MathUIntAdd` 会 `[SEH] code=0xC0000005`，而裸启动又因为
		// 沙盒图未部署让 `sandbox.task.*` 返回 unknown_op。
		// 两者都不是"第二跳不通"，是环境不对。
		//
		// 开关打开后走 DbgInspireLoop（单跳），把"第二跳通不通"
		// 与"循环再入"彻底解耦，便于单独定位。
		bool FullBootLoop = false;
		{
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_SANDBOX_FULL_BOOTLOOP");
			FullBootLoop = (E != nullptr && E[0] == '1');
			free(E);
		}
		if (!FullBootLoop || !MaterializeSandboxSLM(0, "BootstrapInspireLoop", SLM)) {
			if (SvcDiagOn()) {
				fprintf(stderr, "[IST] deploy DbgInspireLoop (full=%d)%c",
					FullBootLoop ? 1 : 0, 10);
				fflush(stderr);
			}
			if (!MaterializeSandboxSLM(0, "DbgInspireLoop", SLM)) {
				SetSandboxCode(Range, 3);
				ReleaseElementFunction(EmptyElement, SLM);
				ZeroElementFunction(EmptyElement, Engine);
				ZeroElementFunction(EmptyElement, ACM);
				return true;
			}
			FullBootLoop = false;
		}
		if (SvcDiagOn()) { fprintf(stderr, "[IST] s5 pre-deploy%c", 10); fflush(stderr); }
		bool Deployed = false;
		try { Deployed = DeployLoopSolution(Env, Engine, ACM, SLM, &VarBind); }
		catch (...) { Deployed = false; }
		if (SvcDiagOn()) { fprintf(stderr, "[IST] s6 post-deploy%c", 10); fflush(stderr); }
		ProbeBSDM("post-deploy");
		if (!Deployed) {
			SetSandboxCode(Range, 4);
			ReleaseElementFunction(EmptyElement, SLM);
			ZeroElementFunction(EmptyElement, Engine);
			ZeroElementFunction(EmptyElement, ACM);
			ReleaseElementFunction(EmptyElement, VarBind);
			return true;
		}
		gDbgLoopDeployQueued.store(true);
		extern bool BootstrapConstructInspireSLMSolutionFunction(
			Element& Domain, Element& Range);
		if (FullBootLoop) {
			auto EngineShape = [&](const char* Tag) {
				if (!SvcDiagOn()) return;
				using namespace KRSPollingDrivenZero_Struct;
				unsigned int ESz = Engine.Size;
				unsigned int QKs = 0, QSz = 0, QN = 0;
				try {
					Element& Q = GetEleOrder(Engine, KRSPDZ_QuestionMap);
					QKs = Q.KeySpace != nullptr ? 1u : 0u;
					QSz = (unsigned int)Q.Size;
					QN = ElementOrderSetTest(Q, ElementOrderSet) ?
						(unsigned)GetEleOrderSize(Q) : 0u;
				}
				catch (...) {}
				fprintf(stderr, "[BSTG] %s esz=%u qks=%u qsz=%u qn=%u%c",
					Tag, ESz, QKs, QSz, QN, 10);
				fflush(stderr);
			};
			EngineShape("pre-init");
			try {
				Element FetchU, CtxSI2, ItemSI2, FetchOrder, GotSLM;
				NewUIntElementFunction(EmptyElement, FetchU);
				GetUIntElement(FetchU) = BootstrapInspireContext::ContextSI;
				UIntToSuperIndexFunction(FetchU, CtxSI2);
				GetUIntElement(FetchU) = 164113;
				UIntToSuperIndexFunction(FetchU, ItemSI2);
				GetUIntElement(FetchU) = 3;
				UIntNewElementOrderFunction(FetchU, FetchOrder);
				GetEleOrder(FetchOrder, 0) |= CtxSI2;
				GetEleOrder(FetchOrder, 1) |= ItemSI2;
				GetEleOrder(FetchOrder, 2) |= GetEleOrder(Env, Environment::EES);
				bool HaveInit = false;
				try {
					ReadElementEnvironmentSearcherFunction(FetchOrder, GotSLM);
					HaveInit = !NullElementSetTest(GotSLM, NullElementSet);
				}
				catch (...) { HaveInit = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(FetchOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(FetchOrder, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(FetchOrder, 2));
				ReleaseElementFunction(EmptyElement, FetchOrder);
				ReleaseElementFunction(EmptyElement, CtxSI2);
				ReleaseElementFunction(EmptyElement, ItemSI2);
				ReleaseElementFunction(EmptyElement, FetchU);
				if (HaveInit) {
					Element DD, DR, CntU;
					NewUIntElementFunction(EmptyElement, CntU);
					GetUIntElement(CntU) = 3;
					UIntNewElementOrderFunction(CntU, DD);
					ReleaseElementFunction(EmptyElement, CntU);
					GetEleOrder(DD, 0) |= GotSLM;
					GetEleOrder(DD, 1) |= Engine;
					GetEleOrder(DD, 2) |= ACM;
					NewUIntElementFunction(EmptyElement, DR);
					bool InitOk = false;
					try { InitOk = BootstrapConstructInspireSLMSolutionFunction(DD, DR); }
					catch (...) { InitOk = false; }
					if (SvcDiagOn()) {
						fprintf(stderr, "[BSTG] init-deploy ret=%u ok=%d%c",
							GetUIntElement(DR), (int)InitOk, 10);
						fflush(stderr);
					}
					ZeroElementFunction(EmptyElement, GetEleOrder(DD, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(DD, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(DD, 2));
					ReleaseElementFunction(EmptyElement, DD);
					ReleaseElementFunction(EmptyElement, DR);
				}
				ZeroElementFunction(EmptyElement, GotSLM);
			}
			catch (...) {}
			EngineShape("post-init");
		}
		// 步进引擎的唯一发布点在函数末尾（s9 pre-publish 块）。
		// 这里曾经并存过两次绑定：先 `&=`（转移所有权，源置空）再 `|=`
		// （别名），后者别名到已被搬空的 Engine → gSandboxStepEngine 变成
		// Size=0 的空元素，step 进来 GuardEnd() 立即为真、allot=0(idle)，
		// 表现为「能泵但不派单、链永远 pending」。一处绑定才不会自相覆盖。
		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr) {
				delete gSandboxVarBind; gSandboxVarBind = nullptr;
			}
			if (ElementOrderSetTest(VarBind, ElementOrderSet)) {
				gSandboxVarBind = new Element();
				*gSandboxVarBind &= VarBind;
				gSandboxVarBindTag = "DbgInspireLoop";
			}
		}
		fprintf(stderr, "[IST] s7 pre-vars%c", 10); fflush(stderr);
		InitSandboxCommonVarsGuarded(Env, SLM);
		// 机件解法同代重播种：跨代共享语境项被释放节点清空后
		// 同样 empty-get 驻留（MathCase_UIntAdd 二代实证的对称修复）。
		SeedSandboxLoginVarsGuarded(Env, SLM);
		try { CollectSandboxLoginKeys(Env, SLM); } catch (...) {}
		fprintf(stderr, "[IST] s8 post-vars%c", 10); fflush(stderr);
		ProbeBSDM("post-vars");

		// DbgRoutes �ۣ����� = ѭ��������DbgLoop����SLM ���������Ͷ����
		// �ɴ˼������� �� Replace ����ѭ���ڵ㡣
		{
			Element Routes, U;
			NewUIntElementFunction(EmptyElement, U);
			// 对齐标准 §3：UIntNewElementOrderFunction 入参是【元素个数】（内部乘 sizeof(Element)），
			// 写 256 即分配 256 个槽位（4096 字节）。
			GetUIntElement(U) = 256;
			UIntNewElementOrderFunction(U, Routes);
			ReleaseElementFunction(EmptyElement, U);
			Element Nm, Cp, Fl, Ent;
			DbgMakeBytesE("DbgLoop", 8, Nm);
			DeepCopyElement(SLM, Cp);
			NewUIntElementFunction(EmptyElement, Fl);
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, Ent);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Ent, 0) &= Nm;
			GetEleOrder(Ent, 1) &= Cp;
			GetEleOrder(Ent, 2) &= Fl;
			GetEleOrder(Routes, 0) &= Ent;
			ReleaseElementFunction(EmptyElement, Nm);
			ReleaseElementFunction(EmptyElement, Cp);
			ReleaseElementFunction(EmptyElement, Fl);
			ReleaseElementFunction(EmptyElement, Ent);
			static std::deque<Element> s_RetiredRouteTables;
			if (gDbgRoutesEl == nullptr) {
				gDbgRoutesEl = new Element();
			} else if (gDbgRoutesEl->KeySpace != nullptr) {
				// 归档旧路由表防异构 SLM 视图悬空，同时重置为仅含 slot 0 (DbgLoop) 的新表，
				// 避免跨案例累积异构 SLM 导致 DbgCtxPutItem DeepCopy 中途截断。
				s_RetiredRouteTables.push_back(Element());
				s_RetiredRouteTables.back() &= *gDbgRoutesEl;
			}
			*gDbgRoutesEl &= Routes;
			gDbgRoutesCount = 1;
			SvcAutoRouteSubScannedSet().clear();
			SvcAutoRouteBranchScannedSet().clear();
			DbgPrefetchMissSet().clear();
			DbgCtxPutItem(Env, kDbgRoutesKey, *gDbgRoutesEl);
			ReleaseElementFunction(EmptyElement, Routes);
		}
		ProbeBSDM("post-routes");
		BootstrapBranchFilterResetGates();
		try {
			BootstrapBranchFilterScanAllKRS(nullptr);
			SvcSandboxPopulateBranchFilters(Env);
		}
		catch (...) {}
		fprintf(stderr, "[IST] s8b pre-calc-routes%c", 10); fflush(stderr);
		// 计算链的键在路由表建立之后登记：仅在 attach=1（系统调试/完整挂接）时预编译整套 13 条计算子链；
		// attach=0（单脚本调试）下被引用子方案已由 refs + SandboxPrefetchRoutes 按需即时编译登记，省掉每次载入 13×(.lan+.pi) 磁盘重编与 ~325 次语境播种。
		if (DoAttach) {
			static const char* CalcChainKeys[] = {
				"CalcCompute", "CalcIntInit", "CalcIntInitB",
				"CalcIntAdd", "CalcIntSub", "CalcIntMul",
				"CalcIntDiv", "CalcIntMod",
				"CalcIntDivBody", "CalcIntModBody", "CalcIntEmpty",
				"CalcResultForm", "CalcResultError" };
			// 注意：RealCalc 故意不登记路由——它必须由候选字典在匹配阶段
			// 选出一条方案来构建，登记成路由就等于又回到"按名直连自举构建"。
			unsigned int Rk = 0;
			for (unsigned int midK = 0;
				midK < sizeof(CalcChainKeys) / sizeof(CalcChainKeys[0]); midK++) {
				try {
					if (SvcAutoRegisterRouteKey(Env, CalcChainKeys[midK])) Rk++;
				}
				catch (...) {}
			}
			fprintf(stderr, "[CAND] calc chain routes=%u%c", Rk, 10);
			fflush(stderr);
		}
		fprintf(stderr, "[IST] s8b2 post-calc-routes%c", 10); fflush(stderr);
		// Shared leaf items for DbgInspireLoop Range/slot names - without
		// these the BCR/BKDom/Produced leaves throw on resolve and the
		// catch chain reverts to Tractable forever.
		try {
			DbgCtxEnsureItem(Env, "BCR");
			DbgCtxEnsureItem(Env, "BKDom");
			DbgCtxEnsureItem(Env, "Produced");
			{
				const char* LitNames[] = {
					"Calculator", "expr", "Expression", "CalcCompute",
					"RealCalc", "BCRDict", "DictBuilt",
					"Done", "MathUIntInit", "MathUIntInitB",
					"InitSource",
					"InitSourceB", "CalcResultForm", "DoneC",
					"CalcResult", "result", "Answer", "DoneR",
					"MathInitUInt", "MathInitUIntB" };
				for (unsigned int LI = 0;
					LI < sizeof(LitNames) / sizeof(LitNames[0]); LI++) {
					DbgCtxEnsureItem(Env, LitNames[LI]);
				}
			}
		}
		catch (...) {}
		ProbeBSDM("post-lititems");
		// SI-keyed service constants (mirror of ServiceEnginePrepareFunction):
		// 只读固定 SI 常量（164170..164196, 65280）在同一 EES 实例内仅需播种一次。
		static char* s_SeededSIConstEES = nullptr;
		if (s_SeededSIConstEES != EES.KeySpace) try {
			DbgCtxPutSIConstStr(Env, 164170, "..\\..\\KRS\\Service_Exchange");
			DbgCtxPutSIConstUInt(Env, 164171, 1000);
			DbgCtxPutSIConstStr(Env, 164172,
				"service.ping,service.echo,service.shutdown,"
				"service.inspect.qflow,service.inspect.machine");
			DbgCtxPutSIConstUInt(Env, 164173, 0);
			DbgCtxPutSIConstUInt(Env, 164174, 1);
			DbgCtxPutSIConstStr(Env, 164175, "op");
			DbgCtxPutSIConstStr(Env, 164176, "service.ping");
			DbgCtxPutSIConstStr(Env, 164177, "service.echo");
			DbgCtxPutSIConstStr(Env, 164178, "service.shutdown");
			DbgCtxPutSIConstBool(Env, 164179, true);
			DbgCtxPutSIConstUInt(Env, 164180, 3);
			DbgCtxPutSIConstUInt(Env, 164181, 4);
			DbgCtxPutSIConstStr(Env, 164182, "unknown_op");
			DbgCtxPutSIConstBool(Env, 164183, false);
			DbgCtxPutSIConstStr(Env, 164184, "pong");
			DbgCtxPutSIConstStr(Env, 164185, "bye");
			DbgCtxPutSIConstStr(Env, 164186, "params");
			DbgCtxPutSIConstStr(Env, 164187, "service.inspect.qflow");
			DbgCtxPutSIConstStr(Env, 164188, "service.inspect.machine");
			DbgCtxPutSIConstStr(Env, 164189, "str");
			DbgCtxPutSIConstStr(Env, 164190, "uint");
			DbgCtxPutSIConstStr(Env, 164191, "bool");
			DbgCtxPutSIConstStr(Env, 164192, "si");
			DbgCtxPutSIConstStr(Env, 164193, "dbg-demo");
			DbgCtxPutSIConstUInt(Env, 164194, 2);
			DbgCtxPutSIConstUInt(Env, 164195, 60000);
			DbgCtxPutSIConstUInt(Env, 164196, 60000);
			{
				Element CtxSelfU, CtxSelfSI;
				NewUIntElementFunction(EmptyElement, CtxSelfU);
				GetUIntElement(CtxSelfU) = 65280;
				UIntToSuperIndexFunction(CtxSelfU, CtxSelfSI);
				DbgCtxPutSIConst(Env, 65280, CtxSelfSI);
				ReleaseElementFunction(EmptyElement, CtxSelfSI);
				ReleaseElementFunction(EmptyElement, CtxSelfU);
			}
			s_SeededSIConstEES = EES.KeySpace;
		}
		catch (...) {}
		ReleaseElementFunction(EmptyElement, SLM);
		ProbeBSDM("post-siconsts");
		fprintf(stderr, "[IST] s8c post-siconsts%c", 10); fflush(stderr);
		fprintf(stderr, "[IST] s9 pre-publish%c", 10); fflush(stderr);

		// 步进引擎的唯一发布点（全函数只此一处把 Engine 交给 step 侧）。
		// 语义必须是 `&=`（所有权转移）：`|=` 只是别名，源被 Zero 之后
		// 步进侧就指向空缓冲；而两次绑定（先 &= 再 |=）会让后一次别名到
		// 已被搬空的 Engine —— 两种写法都导致 step 泵空转 allot=0(idle)。
		{
			std::lock_guard<std::mutex> GL(gSandboxStepMtx);
			// 上一代残留：本函数开头已 Teardown，这里只清理本地指针。
			if (gSandboxStepEngine != nullptr) {
				if (gSandboxStepEngineOwned) ReleaseElementFunction(EmptyElement, *gSandboxStepEngine);
				else ZeroElementFunction(EmptyElement, *gSandboxStepEngine);
				delete gSandboxStepEngine;
			}
			if (gSandboxStepACM != nullptr) {
				if (gSandboxStepEngineOwned) ReleaseElementFunction(EmptyElement, *gSandboxStepACM);
				else ZeroElementFunction(EmptyElement, *gSandboxStepACM);
				delete gSandboxStepACM;
			}
			gSandboxStepEngine = new Element();
			*gSandboxStepEngine &= Engine;      // 转移借用视图：Engine 变 {0,null}
			gSandboxStepACM = new Element();
			*gSandboxStepACM &= ACM;
			gSandboxStepCount = 0;
			gSandboxStepFinished = false;
			gSandboxStepIdle = 0;
			// Engine 与 ACM 是 0xFF00 共享语境条目的借用视图（见 DbgInspireFetch），跨会话复用并在 SandboxResetQuestionMap 原地清空，
			// 绝不可置 Owned=true 在 Teardown 时直接 ReleaseKRSPollingDrivenZero，否则会使 EES 中 ACM 持有的 QuestionMap 视图悬空。
			gSandboxStepEngineOwned = false;
			// The shared context engine is reused across sessions: a
			// previous generation may leave RecursionState=PDZ_End or
			// Exit set, which would latch GuardEnd on the first step
			// before the freshly deployed chain ever pumps. Reset both.
			try {
				using namespace KRSPollingDrivenZero_Struct;
				Element& RO = GetEleOrder(*gSandboxStepEngine,
					KRSPDZ_RecursionOrder);
				if (ElementOrderSetTest(RO, ElementOrderSet) &&
					GetEleOrderSize(RO) > KRSPDZ_RecursionState &&
					GetEleOrder(RO, KRSPDZ_RecursionState).KeySpace
						!= nullptr)
					GetUIntElement(GetEleOrder(RO,
						KRSPDZ_RecursionState)) = 0;
				Element& XS = GetEleOrder(*gSandboxStepEngine,
					KRSPDZ_Exit);
				if (!NullElementSetTest(XS, NullElementSet) &&
					XS.KeySpace != nullptr && XS.Size > 0)
					GetBoolElement(XS) = false;
			}
			catch (...) {}
			fprintf(stderr, "[IST] step-engine bound sz=%u ordsz=%u%c",
				(unsigned int)gSandboxStepEngine->Size,
				ElementOrderSetTest(*gSandboxStepEngine, ElementOrderSet)
					? GetEleOrderSize(*gSandboxStepEngine) : 0u, 10);
			fflush(stderr);
		}
		// Engine/ACM 已在上面被搬走（Size=0），这里只需收掉引用，
		// 不再对已转移的缓冲做任何假设。
		ZeroElementFunction(EmptyElement, Engine);
		ZeroElementFunction(EmptyElement, BSDM);
		ZeroElementFunction(EmptyElement, ACM);
		SetSandboxCode(Range, 1);
		gSandboxInspireReady = true;
		gSandboxInviteAttachDone = DoAttach;
		ProbeBSDM("pre-return");
		fprintf(stderr, "[IST] s10 done code=1%c", 10); fflush(stderr);
		return true;
	}
	// ---- Sandbox post whitelist ------------------------------------------
	// Which solution keys may be POSTED as sandbox tasks. Two gates:
	//
	//   1. basic eligibility -- the key must be reachable (present in the
	//      BSDM dictionary OR registered as a DbgRoute) so a post has
	//      something to build from. BootstrapEmptyParentDictionaries
	//      entries are skeleton placeholders, never postable, and are
	//      already filtered out by DbgDictEach.
	//
	//   2. explicit allow-list -- even an eligible key is rejected unless
	//      it is named here. File format: one key per line, '#' starts a
	//      comment, blank lines ignored. Missing file == allow nothing.
	//
	// Resolution order: QA_ALLOW_POST_FILE env, then
	// ../KRS/Service_Exchange/allow_post.txt. Set QA_ALLOW_ALL_POST=1 to
	// bypass gate 2 for debugging (gate 1 still applies).
	static bool SvcAllowAllPost()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_ALLOW_ALL_POST");
			On = (E != nullptr && E[0] == '1') ? 1 : 0;
			if (E) free(E);
		}
		return On != 0;
	}

	static const std::set<std::string>& SvcPostAllowList()
	{
		static std::set<std::string> Cached;
		static bool Loaded = false;
		if (Loaded) return Cached;
		Loaded = true;
		std::string Path;
		{
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_ALLOW_POST_FILE");
			if (E != nullptr && E[0] != 0) Path.assign(E);
			if (E) free(E);
		}
		if (Path.empty()) Path = "..\\..\\KRS\\Service_Exchange\\allow_post.txt";
		std::ifstream F(Path.c_str());
		if (!F) {
			SvcDiagF("[ALW] allow-list missing: %s (nothing postable)", Path.c_str());
			fputc(10, stderr); fflush(stderr);
			return Cached;
		}
		std::string Line;
		while (std::getline(F, Line)) {
			size_t H = Line.find('#');
			if (H != std::string::npos) Line.erase(H);
			size_t B = Line.find_first_not_of(" \t\r");
			if (B == std::string::npos) continue;
			size_t E2 = Line.find_last_not_of(" \t\r");
			Cached.insert(Line.substr(B, E2 - B + 1));
		}
		SvcDiagF("[ALW] allow-list loaded: %u key(s) from %s", (unsigned)Cached.size(), Path.c_str());
		fputc(10, stderr); fflush(stderr);
		return Cached;
	}

	// Catalog for the qflow view: the allow-listed key set, so the UI can show
	// postable-but-not-this-run solutions as idle nodes instead of hiding them.
	const std::set<std::string>& SvcPostCatalogKeys()
	{
		return SvcPostAllowList();
	}
	// Gate 2 only: is this key explicitly allowed to be posted?
	// A key registered through sandbox.task.register is authorised by the
	// registration itself: that call had to materialise an SLM for the stem,
	// so the caller already proved it can build the key. The file list then
	// only needs to cover keys posted WITHOUT registering (UI shortcuts).
	static bool SvcPostKeyRegistered(const std::string& Key)
	{
		if (gDbgRoutesEl == nullptr) return false;
		if (!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
		// 容量 = 元素个数（GetEleOrderSize 已除过 sizeof(Element)）
		unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
		for (unsigned int R = 1; R < RN; R++) {
			Element& RE = GetEleOrder(*gDbgRoutesEl, R);
			if (!ElementOrderSetTest(RE, ElementOrderSet)) continue;
			if (GetEleOrderSize(RE) < 1) continue;
			Element& KN = GetEleOrder(RE, 0);
			if (KN.KeySpace == nullptr || KN.Size == 0) continue;
			std::string RS(KN.KeySpace,
				KN.KeySpace[KN.Size - 1] == 0 ? KN.Size - 1 : KN.Size);
			if (RS == Key) return true;
		}
		return false;
	}

	static bool SvcPostKeyAllowed(const std::string& Key)
	{
		if (SvcAllowAllPost()) return true;
		if (SvcPostKeyRegistered(Key)) return true;
		return SvcPostAllowList().count(Key) != 0;
	}


	// sandbox.task.list：Domain={Env}；Range[0]=code，Range[1]=
	// 条目序 {名, solSI(UInt), dictSI(UInt)}。解法取自 BSDM 各
	// 解法字典——统一调度下 Pending 键由字典决定，不再登记。
	// ── 系统调试启发任务入口表（权威在工作坊知识库，这里是同步产物）─────────
	// 只允许投递"问答流图视图顶层、且在册"的启发任务。KB 对象由
	// tools/inspire_entry_gen.py 维护并生成同步产物；内核首次使用时读取。
	// 文件格式：stem<TAB>target<TAB>allow（# 开头为注释）。
	static std::map<std::string, std::string>* SvcInspireEntryMap()
	{
		static std::map<std::string, std::string> Table;
		static bool Loaded = false;
		if (Loaded) return &Table;
		Loaded = true;
		FILE* F = nullptr;
		if (fopen_s(&F, "../../KRS/Workshop_KRS/inspire_entries.txt", "r") != 0 ||
			F == nullptr) {
			fprintf(stderr, "[ENTRY] registry missing: all sandbox posts blocked%c", 10);
			fflush(stderr);
			return &Table;
		}
		char Line[512];
		while (fgets(Line, sizeof(Line), F) != nullptr) {
			if (Line[0] == '#' || Line[0] == 0 || Line[0] == 10 || Line[0] == 13) continue;
			std::string S(Line);
			while (!S.empty() && ((unsigned char)S.back() == 10 ||
				(unsigned char)S.back() == 13)) S.pop_back();
			size_t T1 = S.find((char)9);
			if (T1 == std::string::npos) continue;
			size_t T2 = S.find((char)9, T1 + 1);
			std::string Stem = S.substr(0, T1);
			std::string Rest = S.substr(T1 + 1,
				(T2 == std::string::npos ? S.size() : T2) - T1 - 1);
			if (!Stem.empty()) Table[Stem] = Rest;
		}
		fclose(F);
		fprintf(stderr, "[ENTRY] registry loaded n=%u%c",
			(unsigned int)Table.size(), 10);
		fflush(stderr);
		return &Table;
	}

	bool SvcInspireEntryAllowed(const std::string& Stem)
	{
		std::map<std::string, std::string>* T = SvcInspireEntryMap();
		if (T->find(Stem) != T->end()) return true;
		// 入口名与任务键可以不同：`ParadigmSyllogismCaseViewSource` 是顶层
		// 源头方案（系统调试里看到的名字），它抛出的问句键是
		// `ParadigmSyllogismCaseView`。两者都算"已登记"，否则要么下拉里
		// 的名字投递不了、要么真正的任务键投递不了。
		for (auto& Kv : *T) {
			const std::string& Rest = Kv.second;
			size_t Tab = Rest.find((char)9);
			std::string Tgt = Tab == std::string::npos ? Rest : Rest.substr(0, Tab);
			while (!Tgt.empty() && (Tgt.back() == 13 || Tgt.back() == 32)) Tgt.pop_back();
			if (!Tgt.empty() && Tgt == Stem) return true;
		}
		return false;
	}

	// 入口名 → 实际投递键（字典第二列；空则与入口名相同）。系统调试按顶层
	// 方案名投递，但链里等待的是它抛出的问句键，投递必须用后者作 MI，
	// 否则没有占位能被捕获。
	std::string SvcInspireEntryTargetOf(const std::string& Stem)
	{
		std::map<std::string, std::string>* T = SvcInspireEntryMap();
		auto It = T->find(Stem);
		if (It == T->end()) return std::string();
		const std::string& Rest = It->second;
		size_t Tab = Rest.find((char)9);
		std::string Tgt = Tab == std::string::npos ? Rest : Rest.substr(0, Tab);
		while (!Tgt.empty() && (Tgt.back() == 13 || Tgt.back() == 32)) Tgt.pop_back();
		if (Tgt == Stem) return std::string();
		return Tgt;
	}

	// 入口名与它的投递键成对导出（entry.list 用）。
	void SvcInspireEntryPairs(std::vector<std::pair<std::string, std::string> >& Out)
	{
		Out.clear();
		std::map<std::string, std::string>* T = SvcInspireEntryMap();
		for (auto& Kv : *T) {
			std::string Tgt = SvcInspireEntryTargetOf(Kv.first);
			if (Tgt.empty()) Tgt = Kv.first;
			Out.push_back(std::make_pair(Kv.first, Tgt));
		}
		std::sort(Out.begin(), Out.end());
	}

	// 任务键 → 入口名（task.list 的显示名）：系统调试下拉里必须看到**顶层
	// 方案名**，而不是它抛出的问句键。字典里若某条的 target 等于这个键，
	// 就显示该条的入口名；否则原样返回。
	std::string SvcInspireEntryStemOf(const std::string& Key)
	{
		std::map<std::string, std::string>* T = SvcInspireEntryMap();
		for (auto& Kv : *T) {
			std::string Tgt = SvcInspireEntryTargetOf(Kv.first);
			if (!Tgt.empty() && Tgt == Key) return Kv.first;
		}
		return std::string();
	}

	// 入口字典全量（系统调试下拉的数据源：字典为准，不依赖 BSDM 是否装载）
	void SvcInspireEntryNames(std::vector<std::string>& Out)
	{
		Out.clear();
		std::map<std::string, std::string>* T = SvcInspireEntryMap();
		for (auto& Kv : *T) Out.push_back(Kv.first);
		std::sort(Out.begin(), Out.end());
	}

	bool ServiceSandboxTaskListFunction(Element& Domain, Element& Range)
	{
		SvcDiagF("[TLS] s1 enter domsz=%u%c", GetEleOrderSize(Domain), 10);
		fflush(stderr);
		InitSandboxStepRange(Range);
		Element BSDM;
		bool BOk = false;
		try { BOk = DbgFetchBSDM(GetEleOrder(Domain, 0), BSDM); }
		catch (...) { BOk = false; }
		SvcDiagF("[TLS] s2 bsdm-ok=%d null=%d%c", (int)BOk,
			NullElementSetTest(BSDM, NullElementSet) ? 1 : 0, 10);
		fflush(stderr);
		if (!BOk) {
			SetSandboxCode(Range, 2);
			return true;
		}
		Element& EnvE = GetEleOrder(Domain, 0);
		SvcDiagF("[TLS] s2b env sz=%u ks=%p%c", GetEleOrderSize(EnvE),
			(void*)EnvE.KeySpace, 10); fflush(stderr);
		Element* EESP = nullptr;
		try { EESP = &GetEleOrder(EnvE, Environment::EES); }
		catch (...) { EESP = nullptr; }
		SvcDiagF("[TLS] s2c ees=%p sz=%u%c", (void*)EESP,
			EESP != nullptr ? GetEleOrderSize(*EESP) : 0u, 10); fflush(stderr);
		if (EESP == nullptr) {
			SetSandboxCode(Range, 2);
			ZeroElementFunction(EmptyElement, BSDM);
			return true;
		}
		Element& EES = *EESP;
		{
			using namespace BootstrapSolutionDictionariesManager_Struct;
			unsigned int Pg = 0, DEnd = 0;
			try {
				SvcDiagF("[TLS] s3a bsdm sz=%u ks=%p ordset=%d%c",
					GetEleOrderSize(BSDM), (void*)BSDM.KeySpace,
					ElementOrderSetTest(BSDM, ElementOrderSet) ? 1 : 0, 10);
				fflush(stderr);
				Element& ParamE = GetEleOrder(BSDM, BSDM_Parameter);
				SvcDiagF("[TLS] s3b param sz=%u ks=%p ordset=%d%c",
					GetEleOrderSize(ParamE), (void*)ParamE.KeySpace,
					ElementOrderSetTest(ParamE, ElementOrderSet) ? 1 : 0, 10);
				fflush(stderr);
				Pg = GetUIntElement(GetEleOrder(GetEleOrder(
					BSDM, BSDM_Parameter), BSDM_PageSize));
				DEnd = GetUIntElement(GetEleOrder(GetEleOrder(
					BSDM, BSDM_Parameter), BSDM_End));
			}
			catch (...) {
				SvcDiagF("[TLS] s3 bsdm-param-throw%c", 10); fflush(stderr);
				SetSandboxCode(Range, 2);
				ZeroElementFunction(EmptyElement, BSDM);
				return true;
			}
			SvcDiagF("[TLS] s3 bsdm param pg=%u dend=%u%c", Pg, DEnd, 10);
			fflush(stderr);
			unsigned int NSub = 0;
			try { NSub = GetEleOrderSize(GetEleOrder(EES, EES_Base_Struct::EESSubEES)); }
			catch (...) {}
			SvcDiagF("[DDE] dend=%u pg=%u nsub=%u%c", DEnd, Pg, NSub, 10);
			for (unsigned int D = 0; D < DEnd; D++) {
				Element& Dict = GetEleOrder(GetEleOrder(GetEleOrder(
				BSDM, BSDM_Order), D / Pg),
				(D % Pg) * BSDM_OrderSize + BSDM_Dictionaries);
				unsigned int DSI = 0;
				{ Element UU; NewUIntElementFunction(EmptyElement, UU);
				  try { SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(
					GetEleOrder(BSDM, BSDM_Order), D / Pg),
					(D % Pg) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), UU); } catch (...) {}
				  DSI = GetUIntElement(UU); ReleaseElementFunction(EmptyElement, UU); }
				SvcDiagF("[DDE] d%u dsi=%u ord=%d smimd=%d bepd=%d bsdmld=%d subsz=%u%c", D, DSI,
					(int)ElementOrderSetTest(Dict, ElementOrderSet),
					(int)SolutionMatchInformationManagerDictionariesTest(
						Dict, SolutionMatchInformationManagerDictionaries),
					(int)BootstrapEmptyParentDictionariesTest(
						Dict, BootstrapEmptyParentDictionaries),
					(int)BootstrapSDMLoginoutDictionariesTest(
						Dict, BootstrapSDMLoginoutDictionaries),
					GetEleOrderSize(Dict), 10);
			}
			fflush(stderr);
		}
		Element Items;
		DbgDictEach(BSDM, [&](Element& DSI, Element& SolSI,
			Element& KeyEl, Element& SMIM) -> bool {
			std::string N;
			try { N = DbgDictKeyName(KeyEl, SolSI, EES, &EnvE, &DSI); }
			catch (...) {}
			if (N.empty()) N = "<unnamed>";
			// Gate 1+2: skeleton placeholders got filtered inside DbgDictEach;
			// a dict key is reachable by definition, so only the explicit
			// allow-list remains.
			if (!SvcPostKeyAllowed(N)) return true;
			// 显示名换成入口名：字典里把"顶层方案名 → 问句键"登记成一条时，
			// 下拉里必须看到顶层方案名，不能把问句键也列出来（否则"只登记
			// XSource"在界面上看起来完全没生效）。
			{
				std::string St = SvcInspireEntryStemOf(N);
				if (!St.empty()) N = St;
			}
			Element Item, NmE, SU, DU, UU;
			NewUIntElementFunction(EmptyElement, UU);
			GetUIntElement(UU) = 3;
			UIntNewElementOrderFunction(UU, Item);
			DbgMakeBytesE(N.c_str(), (unsigned int)N.size() + 1, NmE);
			NewUIntElementFunction(EmptyElement, SU);
			NewUIntElementFunction(EmptyElement, DU);
			try { SuperIndexToUIntFunction(SolSI, UU); }
			catch (...) { GetUIntElement(UU) = 0; }
			GetUIntElement(SU) = GetUIntElement(UU);
			try { SuperIndexToUIntFunction(DSI, UU); }
			catch (...) { GetUIntElement(UU) = 0; }
			GetUIntElement(DU) = GetUIntElement(UU);
			GetEleOrder(Item, 0) &= NmE;
			GetEleOrder(Item, 1) &= SU;
			GetEleOrder(Item, 2) &= DU;
			PushElementOrderFunction(Item, Items);
			ReleaseElementFunction(EmptyElement, Item);
			ReleaseElementFunction(EmptyElement, UU);
			return true;
		});
		// Route-registered keys (sandbox.task.register) never enter BSDM --
		// without this they would be postable but invisible in the task list
		// (CalculatorStart is exactly that case). Gate 1 is satisfied by the
		// route entry itself; gate 2 still applies.
		SvcDiagF("[ALW] routes=%p allow=%u",
			(void*)(gDbgRoutesEl ? gDbgRoutesEl->KeySpace : nullptr),
			(unsigned)SvcPostAllowList().size());
		fputc(10, stderr); fflush(stderr);
		if (gDbgRoutesEl != nullptr &&
			ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) {
			std::set<std::string> Seen;
			try {
				unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
				for (unsigned int R = 1; R < RN; R++) {
					Element& RE = GetEleOrder(*gDbgRoutesEl, R);
					if (!ElementOrderSetTest(RE, ElementOrderSet) ||
						GetEleOrderSize(RE) < 1) continue;
					Element& KN = GetEleOrder(RE, 0);
					if (KN.KeySpace == nullptr || KN.Size == 0) continue;
					std::string RS(KN.KeySpace,
						KN.KeySpace[KN.Size - 1] == 0 ? KN.Size - 1 : KN.Size);
					if (RS.empty()) continue;
					if (!SvcPostKeyAllowed(RS)) continue;
					// 路由键 → 入口名（同 BSDM 分支：下拉只显示顶层方案名）。
					{
						std::string St = SvcInspireEntryStemOf(RS);
						if (!St.empty()) RS = St;
					}
					if (!Seen.insert(RS).second) continue;
					Element Item, NmE, SU, DU, UU;
					NewUIntElementFunction(EmptyElement, UU);
					GetUIntElement(UU) = 3;
					UIntNewElementOrderFunction(UU, Item);
					DbgMakeBytesE(RS.c_str(), (unsigned int)RS.size() + 1, NmE);
					NewUIntElementFunction(EmptyElement, SU);
					NewUIntElementFunction(EmptyElement, DU);
					GetUIntElement(SU) = 0;
					GetUIntElement(DU) = 0;
					GetEleOrder(Item, 0) &= NmE;
					GetEleOrder(Item, 1) &= SU;
					GetEleOrder(Item, 2) &= DU;
					PushElementOrderFunction(Item, Items);
					ReleaseElementFunction(EmptyElement, Item);
					ReleaseElementFunction(EmptyElement, UU);
				}
			}
			catch (...) {}
		}
		if (!NullElementSetTest(Items, NullElementSet)) {
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
			GetEleOrder(Range, 1) &= Items;
		}
		else {
			ReleaseElementFunction(EmptyElement, Items);
		}
		ZeroElementFunction(EmptyElement, BSDM);
		SetSandboxCode(Range, 1);
		return true;
	}

	// sandbox.task.post��Domain={Env, name��, countUInt}
	// Ͷ Pending ������ڵ㣨MI=��������������ͣ��̬�Զ����ѡ�
	// Range={code, addr,...} code: 1=��Ͷ�� 0=����δ����
	// spec 参数树叶枚举：叶描述符 {绑定值,参数名}（Size==0 且
	// KeySpace 携双子元素槽）。收集引用供 vars 绑定与 args 注入。
	static void DbgSpecLeaves(Element& Tree, std::vector<Element*>& Out)
	{
		if (Tree.KeySpace != nullptr && Tree.Size == 0) {
			// 叶子描述符 {绑定值 LP[0], 参数名 LP[1]}，或空序——两者形状相同。
			// 只收"至少有一个可信槽"的：两个槽都空说明 KeySpace 指向的不是
			// Element[2]（实测 RangeTree 可能是 `ord=1 n=0` 的空序），
			// 当叶子读会立刻野指针。
			// 注意无名叶子是**合法**的（输出槽常是裸槽位），不能因 LP[1] 空就丢。
			Element* LP = (Element*)Tree.KeySpace;
			if (LP[0].KeySpace == nullptr && LP[1].KeySpace == nullptr) return;
			Out.push_back(&Tree);
			return;
		}
		unsigned int N = GetEleOrderSize(Tree);
		for (unsigned int I = 0; I < N; I++) {
			DbgSpecLeaves(GetEleOrder(Tree, I), Out);
		}
	}

	// task.post 字典键命中附带：按 spec 参数树建 vars 绑定
	// {name,ctxSI,itemSI} 入 gSandboxVarBind（sandbox.vars 数据源）；
	// args UInt 序按 DomainTree 叶序 Login+Put 进沙盒 0xFF00 语境——
	// Login 不覆写非空项，先种值部署期 Login 占位失败跳过初值，
	// 种入的操作数值原样保留供节点签出。
	static void DbgSeedSandboxTaskVars(Element& Engine,
		Element& SpecPair, Element* ArgsOrd, const std::string& Tag)
	{
		using namespace KRSPollingDrivenZero_Struct;
		if (SvcDiagOn()) {
			fprintf(stderr, "[VARSEED0] tag=%s spok=%d spn=%u argsn=%u%c", Tag.c_str(),
				(int)ElementOrderSetTest(SpecPair, ElementOrderSet),
				ElementOrderSetTest(SpecPair, ElementOrderSet) ?
					(unsigned)GetEleOrderSize(SpecPair) : 0u,
				ArgsOrd != nullptr ? (unsigned)GetEleOrderSize(*ArgsOrd) : 0u, 10);
			fflush(stderr);
		}
		if (!ElementOrderSetTest(SpecPair, ElementOrderSet) ||
			GetEleOrderSize(SpecPair) < 2) return;
		Element& EES = GetEleOrder(Engine, KRSPDZ_EES);

		Element CtxSI, CU, UIntE;
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, CtxSI);
		NewUIntElementFunction(EmptyElement, UIntE);

		std::vector<Element*> DomL, RngL;
		DbgSpecLeaves(GetEleOrder(SpecPair, 0), DomL);
		DbgSpecLeaves(GetEleOrder(SpecPair, 1), RngL);
		unsigned int Total = (unsigned int)(DomL.size() + RngL.size());
		if (SvcDiagOn()) {
			fprintf(stderr, "[VARSEED] tag=%s dom=%u rng=%u%c", Tag.c_str(),
				(unsigned)DomL.size(), (unsigned)RngL.size(), 10);
			fflush(stderr);
		}
		if (Total == 0) {
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, CU);
			ReleaseElementFunction(EmptyElement, UIntE);
			return;
		}

		Element VarBind;
		GetUIntElement(UIntE) = Total;
		UIntNewElementOrderFunction(UIntE, VarBind);
		unsigned int VB = 0, ArgI = 0;
		unsigned int ArgsN = ArgsOrd != nullptr ? GetEleOrderSize(*ArgsOrd) : 0;

		for (unsigned int T = 0; T < 2; T++) {
			std::vector<Element*>& LV = T == 0 ? DomL : RngL;
			for (unsigned int LI = 0; LI < LV.size(); LI++) {
				Element* LP = (Element*)LV[LI]->KeySpace;
				// 叶子描述符必须是"两个可信槽"。空槽 deep-copy 会把
				// KeySpace=null 搬进绑定，后续按绑定读语境项时空指针解引用
				// （实测 [VARSEED] 之后立刻 [SEH] av=addr=0）。
				// 形状不对就跳过这一叶：少一条绑定好过整条链崩掉。
				if (LP == nullptr) continue;
				bool IsRsvBootstrapKey = (LP[0].KeySpace != nullptr && LP[0].Size == 1 &&
					(unsigned char)LP[0].KeySpace[0] >= 1u &&
					(unsigned char)LP[0].KeySpace[0] <= 3u);
				if (IsRsvBootstrapKey) continue;
				Element Rec;
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, Rec);
				// 名字可以为空（输出槽就是无名裸槽位），此时把名字槽留空，
				// 由 `SvcSandboxReadVarUInt` 的第二趟"按无名项位次"兜底匹配。
				// 早先这里遇到无名直接 continue，等于把所有输出槽排除在绑定之外。
				if (LP[1].KeySpace != nullptr && LP[1].Size > 0)
					DeepCopyElement(LP[1], GetEleOrder(Rec, 0));
				DeepCopyElement(CtxSI, GetEleOrder(Rec, 1));
				if (LP[0].KeySpace != nullptr) DeepCopyElement(LP[0], GetEleOrder(Rec, 2));
				GetEleOrder(VarBind, VB++) &= Rec;
				ReleaseElementFunction(EmptyElement, Rec);

				if (T == 1) {
					if (ArgsOrd != nullptr && LP[0].KeySpace != nullptr) {
						Element P3, PV;
						bool Exists = false;
						GetUIntElement(UIntE) = 3;
						UIntNewElementOrderFunction(UIntE, P3);
						GetEleOrder(P3, 0) |= CtxSI;
						GetEleOrder(P3, 1) |= LP[0];
						GetEleOrder(P3, 2) |= EES;
						unsigned int PrevSz = 0;
						try {
							Exists = ReadElementEnvironmentSearcherFunction(P3, PV) &&
								PV.KeySpace != nullptr;
							if (Exists) PrevSz = PV.Size;
						}
						catch (...) { Exists = false; }
						ZeroElementFunction(EmptyElement, PV);
						ZeroElementFunction(EmptyElement, GetEleOrder(P3, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(P3, 1));
						ZeroElementFunction(EmptyElement, GetEleOrder(P3, 2));
						ReleaseElementFunction(EmptyElement, P3);
						if (Exists) {
							Element Put3, Sentinel;
							GetUIntElement(UIntE) = 3;
							UIntNewElementOrderFunction(UIntE, Put3);
							if (PrevSz == sizeof(unsigned int)) {
								NewUIntElementFunction(EmptyElement, Sentinel);
								GetUIntElement(Sentinel) = 0xDEADBEEFu;
							}
							else if (PrevSz == sizeof(bool)) {
								Element B1;
								NewUIntElementFunction(EmptyElement, B1);
								GetUIntElement(B1) = 1;
								ResizeElementFunction(B1, Sentinel);
								ReleaseElementFunction(EmptyElement, B1);
								*(unsigned char*)Sentinel.KeySpace = 0x7Fu;
							}
							else {
								NewOrderedPairFunction(EmptyElement, Sentinel);
							}
							GetEleOrder(Put3, 0) |= CtxSI;
							GetEleOrder(Put3, 1) |= LP[0];
							GetEleOrder(Put3, 2) &= Sentinel;
							try { PutElementEnvironmentSearcherFunction(Put3, EES); }
							catch (...) {}
							ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 0));
							ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 1));
							ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 2));
							ReleaseElementFunction(EmptyElement, Put3);
							ReleaseElementFunction(EmptyElement, Sentinel);
						}
					}
					continue;
				}
				bool HasSeedVal = false;
				bool NamedMode = false;
				const bool HasLeafName = (LP[1].KeySpace != nullptr && LP[1].Size > 0);
				unsigned int AV = 0;
				{
					std::lock_guard<std::mutex> NL(gDbgSimMtx);
					NamedMode = !gSandboxPendingNamedArgs.empty();
					if (HasLeafName) {
						std::string LeafNm((const char*)LP[1].KeySpace, LP[1].Size);
						while (!LeafNm.empty() && LeafNm.back() == '\0') LeafNm.pop_back();
						auto NIt = gSandboxPendingNamedArgs.find(LeafNm);
						if (NIt != gSandboxPendingNamedArgs.end()) {
							AV = NIt->second;
							HasSeedVal = true;
							if (ArgI < ArgsN) ArgI++;
						}
					}
				}
				if (!HasSeedVal) {
					if ((NamedMode && HasLeafName) || ArgI >= ArgsN) continue;
					AV = GetUIntElement(GetEleOrder(*ArgsOrd, ArgI));
					ArgI++;
				}
				Element P3, PV;
				bool Exists = false;
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, P3);
				GetEleOrder(P3, 0) |= CtxSI;
				GetEleOrder(P3, 1) |= LP[0];
				GetEleOrder(P3, 2) |= EES;
				try {
					Exists = ReadElementEnvironmentSearcherFunction(P3, PV) &&
						PV.KeySpace != nullptr;
				}
				catch (...) { Exists = false; }
				ZeroElementFunction(EmptyElement, PV);
				ZeroElementFunction(EmptyElement, GetEleOrder(P3, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(P3, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(P3, 2));
				ReleaseElementFunction(EmptyElement, P3);
				if (!Exists) {
					Element Pair2;
					NewOrderedPairFunction(EmptyElement, Pair2);
					GetEleOrder(Pair2, 0) |= CtxSI;
					GetEleOrder(Pair2, 1) |= LP[0];
					try {
						LoginElementEnvironmentSearcherFunction(Pair2, EES);
						SortElementEnvironmentSearcherFunction(EmptyElement, EES);
					}
					catch (...) {}
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair2, 1));
					ReleaseElementFunction(EmptyElement, Pair2);
				}
				{
					Element Put3, VU;
					GetUIntElement(UIntE) = 3;
					UIntNewElementOrderFunction(UIntE, Put3);
					NewUIntElementFunction(EmptyElement, VU);
					GetUIntElement(VU) = AV;
					GetEleOrder(Put3, 0) |= CtxSI;
					GetEleOrder(Put3, 1) |= LP[0];
					GetEleOrder(Put3, 2) &= VU;
					try { PutElementEnvironmentSearcherFunction(Put3, EES); }
					catch (...) {}
					ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(Put3, 2));
					ReleaseElementFunction(EmptyElement, Put3);
				}
			}
		}

		{
			std::lock_guard<std::recursive_mutex> GL(gSandboxVarBindMtx);
			if (gSandboxVarBind != nullptr) { delete gSandboxVarBind; gSandboxVarBind = nullptr; }
			gSandboxVarBind = new Element();
			*gSandboxVarBind &= VarBind;
			gSandboxVarBindTag = Tag;
		}
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, CU);
		ReleaseElementFunction(EmptyElement, UIntE);
	}

	bool ServiceSandboxTaskPostFunction(Element& Domain, Element& Range)
	{
		// Domain[5] = 显式放行标志（调试通路专用），在函数顶层读一次：
		// 下面的门控块与"字典未命中回退"要用同一个值，
		// 放在块里会导致回退那段取不到（曾因作用域导致整段回退失效）。
		bool AllowAnyKey = false;
		if (GetEleOrderSize(Domain) > 5 && GetEleOrder(Domain, 5).KeySpace != nullptr)
			AllowAnyKey = GetBoolElement(GetEleOrder(Domain, 5));
		InitSandboxStepRange(Range);
		{
			Element ZU;
			NewUIntElementFunction(EmptyElement, ZU);
			GetEleOrder(Range, 1) &= ZU;
			ReleaseElementFunction(EmptyElement, ZU);
		}
		{
			std::string Nm0;
			if (GetEleOrderSize(Domain) > 1 && GetEleOrder(Domain, 1).KeySpace != nullptr &&
				GetEleOrder(Domain, 1).Size > 0) {
				unsigned int N1 = GetEleOrder(Domain, 1).Size;
				while (N1 > 0 && GetEleOrder(Domain, 1).KeySpace[N1 - 1] == 0) N1--;
				Nm0.assign(GetEleOrder(Domain, 1).KeySpace, N1);
			}
			// 不在全局放宽门控：白名单存在的意义是防止误投（例如把内部
			// 辅助方案当入口抛出去，链永远不收敛）。放宽它等于把所有方案
			// 都变成入口。改为**由调用方显式声明**：`sandbox.dbg.case`
			// 是调试通路，它知道自己在投什么，由它置位；
			// `sandbox.task.post`（前端/脚本投递）不置位，行为不变。
			if (!AllowAnyKey && !SvcInspireEntryAllowed(Nm0)) {
				fprintf(stderr, "[ENTRY] post rejected key=%s%c", Nm0.c_str(), 10);
				fflush(stderr);
				SetSandboxCode(Range, 6);
				return true;
			}
		}
		std::lock_guard<std::mutex> GL(gSandboxStepMtx);
		if (gSandboxStepEngine == nullptr) { SetSandboxCode(Range, 0); return true; }
		Element& Eng = *gSandboxStepEngine;

		// ͣ�����ѣ�����̬ RecursionState=PDZ_End ʱ������������
		// finished flag covers both hard PDZ_End and the stall cap -
		// either way a drained engine needs a fresh catch instance.
		try {
			using namespace KRSPollingDrivenZero_Struct;
			if (GetEleOrderSize(Eng) > KRSPDZ_RecursionOrder) {
				Element& RO = GetEleOrder(Eng, KRSPDZ_RecursionOrder);
				if (GetEleOrderSize(RO) > KRSPDZ_RecursionState &&
					GetUIntElement(GetEleOrder(RO, KRSPDZ_RecursionState)) != 0) {
					GetUIntElement(GetEleOrder(RO, KRSPDZ_RecursionState)) = 0;
				}
			}
		}
		catch (...) {}
		gSandboxStepFinished = false;
		gSandboxStepIdle = 0;

		// Drained engine: all loop instances were consumed and repost
		// pendings orphaned. Re-deploy a fresh loop instance from the
		// route-0 SLM and re-seed the repost so new posts get caught.
		// 每次投递都确保有存活的捕获实例：上一次任务的捕获链在排空后已
		// 退出，若此时没有新实例，本次投递的挂起无人认领（链路卡在输入
		// 表单之后）。WasEnd 只覆盖"刚判定完成"的情形，跨轮次连续投递
		// 会漏掉，故改为无条件重部署（重复实例由构建端去重兜住）。
		if (!DbgCatchGenLive(Eng) &&
			gDbgRoutesEl != nullptr &&
			ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet) &&
			GetEleOrderSize(*gDbgRoutesEl) > 0 &&
			gSandboxStepACM != nullptr) {
			Element& R0 = GetEleOrder(*gDbgRoutesEl, 0);
			if (ElementOrderSetTest(R0, ElementOrderSet) &&
				GetEleOrderSize(R0) > 1 &&
				!NullElementSetTest(GetEleOrder(R0, 1), NullElementSet)) {
				bool Dp = false;
				SvcRearmDeployFresh(GetEleOrder(Domain, 0), Eng,
					*gSandboxStepACM, &GetEleOrder(R0, 1), Dp);
			}
		}

		unsigned int Count = GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain, 2)) > 0
			? GetUIntElement(GetEleOrder(Domain, 2)) : 1;
		// Domain[3]=dup UInt: post duplicate pending parents even when a
		// same-key node is already pending. count>1 implies dup since
		// repeated posts would otherwise all collapse onto one node.
		unsigned int Dup = GetEleOrderSize(Domain) > 3 &&
			GetEleOrder(Domain, 3).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain, 3)) : 0;
		if (Count > 1) Dup = 1;

		Element PostDom, Addr, U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, PostDom);
		ReleaseElementFunction(EmptyElement, U);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Dup ? 1 : 0;
		GetEleOrder(PostDom, 2) &= U;
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(PostDom, 0) |= Eng;
		NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;

		// 统一调度：name 先按解法字典键解析——命中则拷贝该键元素
		// 投递（与 SMIMD 首层匹配键字节相等），并附带该解法首图
		// spec 节点参数树模板（PostDom[3]）补齐 Pending 形——
		// 缺形深匹配参数测试必失。查无此名回退裸字符串 MI。
		Element PostKey;
		Element SpecPair;
		// 入口名与实际投递键可以不同：下拉里登记的是**顶层源头方案名**
		// （ParadigmSyllogismCaseViewSource），而链里等待的是它抛出的问句键
		// （ParadigmSyllogismCaseView）。用入口名直接当 MI 会抛出一个没有任何
		// 占位能匹配的节点，链永远不推进。这里按字典把 name 解析成投递键。
		Element UseKeyEl;
		std::string UseNm;
		Element* PostMI = &GetEleOrder(Domain, 1);
		{
			Element& NmE = GetEleOrder(Domain, 1);
			std::string Nm;
			if (NmE.KeySpace != nullptr && NmE.Size > 0)
				Nm.assign(NmE.KeySpace, NmE.Size);
			while (!Nm.empty() && Nm.back() == 0) Nm.pop_back();
			// Gate 2 for posts: reject anything not on the allow-list even when
			// the caller bypasses the UI. Gate 1 (reachability) is enforced by
			// the dict/route lookup right below -- an unknown key already fails.
			if (!AllowAnyKey && !SvcPostKeyAllowed(Nm)) {
				SvcDiagF("[ALW] post-denied key=%s", Nm.c_str());
				fputc(10, stderr); fflush(stderr);
				SetSandboxCode(Range, 3);
				ReleaseElementFunction(EmptyElement, PostDom);
				ReleaseElementFunction(EmptyElement, Addr);
				return true;
			}
			{
				std::string Tgt = SvcInspireEntryTargetOf(Nm);
				if (!Tgt.empty()) {
					DbgMakeBytesE(Tgt.c_str(), (unsigned int)Tgt.size() + 1, UseKeyEl);
					PostMI = &UseKeyEl;
					UseNm = Tgt;
					fprintf(stderr, "[POST] entry %s -> key %s%c",
						Nm.c_str(), Tgt.c_str(), 10);
					fflush(stderr);
				}
				else {
					UseNm = Nm;
				}
			}

			// ROUTE BEFORE DICT (when AllowAnyKey=true, i.e. sandbox.loadTask / sandbox.dbg.case):
			// 若同一守护进程先跑过 attach=1，BSDM 中会残留归档版同名方案（图1 叶片名已被归档变换剥离），
			// 若先查 BSDM 会截流并丢失具名参数播种（OperandA/OperandB 维持未初始化空序偶）。
			// 已显式登记进 DbgRoutes 的源码编译版 SLM 保留完整形参名，优先取其 SpecPair；
			// 多分支问题（如 RealCalc）不在 DbgRoutes 中，自然回落下方 BSDM 候选集路径。
			if (AllowAnyKey) {
				bool RHit = false;
				try { RHit = DbgRouteFindSpec(UseNm, &SpecPair); }
				catch (...) { RHit = false; }
				fprintf(stderr, "[POST] route-spec key=%s hit=%d%c",
					UseNm.c_str(), RHit ? 1 : 0, 10);
				fflush(stderr);
				if (RHit && !NullElementSetTest(SpecPair, NullElementSet)) {
					GetEleOrder(PostDom, 3) |= SpecPair;
					try {
						DbgSeedSandboxTaskVars(Eng, SpecPair,
							GetEleOrderSize(Domain) > 4 ? &GetEleOrder(Domain, 4) : nullptr,
							UseNm);
					}
					catch (...) {}
				}
			}

			if (NullElementSetTest(SpecPair, NullElementSet)) {
				SvcDiagF("[POST] findkey begin\n"); fflush(stderr);
				try {
					if (DbgDictFindKey(GetEleOrder(Domain, 0), UseNm, PostKey, &SpecPair)) {
						PostMI = &PostKey;
						SvcDiagF("[POST] key-hit spec=%d\n",
							(int)!NullElementSetTest(SpecPair, NullElementSet)); fflush(stderr);
						if (!NullElementSetTest(SpecPair, NullElementSet)) {
							GetEleOrder(PostDom, 3) |= SpecPair;
							try {
								DbgSeedSandboxTaskVars(Eng, SpecPair,
									GetEleOrderSize(Domain) > 4 ? &GetEleOrder(Domain, 4) : nullptr,
									UseNm);
							}
							catch (...) {}
						}
					}
				}
				catch (...) { SvcDiagF("[POST] findkey exc\n"); fflush(stderr); }
				SvcDiagF("[POST] findkey done\n"); fflush(stderr);
			}
		}
		unsigned int Last = 0;
		for (unsigned int I = 0; I < Count; I++) {
			GetUIntElement(Addr) = UINT_MAX;
			GetEleOrder(PostDom, 1) |= *PostMI;
			try { BootstrapPostInspireQuestionFunction(PostDom, Addr); }
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 1));
			if (Addr.Size == sizeof(unsigned int)) Last = GetUIntElement(Addr);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 3));
		ReleaseElementFunction(EmptyElement, PostDom);
		ReleaseElementFunction(EmptyElement, PostKey);
		ReleaseElementFunction(EmptyElement, SpecPair);
		ReleaseElementFunction(EmptyElement, UseKeyEl);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Last;
		GetEleOrder(Range, 1) &= U;
		ReleaseElementFunction(EmptyElement, U);
		ReleaseElementFunction(EmptyElement, Addr);
		SetSandboxCode(Range, 1);
		return true;
	}

	// sandbox.task.register��Domain={Env, name��, archiveSI, stem��}
	// ����������������SLM �͵�׷�ӽ� DbgRoutes��ѭ�����ּ���Ч����
	// Range={code, routesSize,...} code: 1=�ѵǼ� 0=δ���� 3=�ﻯʧ��
	bool ServiceSandboxTaskRegisterFunction(Element& Domain, Element& Range)
	{
		InitSandboxStepRange(Range);
		{
			Element ZU;
			NewUIntElementFunction(EmptyElement, ZU);
			GetEleOrder(Range, 1) &= ZU;
			ReleaseElementFunction(EmptyElement, ZU);
		}
		// 注意：register 不做入口门控。它登记的是"某键的 SLM"（构建子链要用），
		// 属于内部机制；入口限制只作用在投递（sandbox.task.post）上。
		// 曾经在这里也加门控，结果子方案（CaseQuery/CaseRun/…）注册被拒，
		// 占位没有路由可解析 → 子链永远不构建（实测链停在 Query:pending）。
		unsigned int ArchU = GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain, 2)) : 0;
		std::string Stem = GetEleOrderSize(Domain) > 3 &&
			GetEleOrder(Domain, 3).KeySpace != nullptr &&
			GetEleOrder(Domain, 3).Size > 0
			? std::string(GetEleOrder(Domain, 3).KeySpace,
				GetEleOrder(Domain, 3).Size - 1) : "";
		Element SLM;
		fprintf(stderr, "[REG] enter stem=%s arch=%u%c", Stem.c_str(), ArchU, 10);
		fflush(stderr);
		SvcDiagF("[REG] s2 pre-mat\n");
		if (!MaterializeSandboxSLM(ArchU, Stem, SLM)) {
			SetSandboxCode(Range, 3);
			ReleaseElementFunction(EmptyElement, SLM);
			return true;
		}
		SvcDiagF("[REG] s3 post-mat\n");
		// task.register 路径缺常量物化：注册的 SLM 仅入 DbgRoutes，
		// .pi 的 Common 字面量（InitKeyS 等）从不落语境项——splice 部署后
		// PD 构造 {ctxSI,字符串} 查项抛异常，节点无限 Tractable 重试（CalcInitIntA
		// 实证）。放在 append 前：DbgRoutesItemAppend 存在 AV 边界（OPAV 实证），后置会跳过物化。
		InitSandboxCommonVarsGuarded(GetEleOrder(Domain, 0), SLM);
		// Login 槽同代重播种：释放节点清空的共享项在下一代 PD 构造
		// 即 empty-get 驻留——项缺失补建/值空回填占位/占用标志复位。
		SeedSandboxLoginVarsGuarded(GetEleOrder(Domain, 0), SLM);
		// 链尾 SemRelease 节点的 Range 槽 SemRel<Key> 同步播种：
		// 登记时就建项，捕获时再保底一次。
		try {
			SeedInspireSemKeyItem(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1));
			SeedInspireSemRelItem(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1));
		}
		catch (...) {}
		Element Nm, Fl, Ent, U;
		DbgMakeBytesE(GetEleOrder(Domain, 1).KeySpace,
			GetEleOrder(Domain, 1).Size, Nm);
		NewUIntElementFunction(EmptyElement, Fl);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Ent);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Ent, 0) &= Nm;
		GetEleOrder(Ent, 1) &= SLM;
		GetEleOrder(Ent, 2) &= Fl;
		SvcDiagF("[REG] s4 pre-append\n");
		extern void SvcAutoRouteInvalidateKey(const std::string& Nm);
		static std::deque<Element> gRetiredRouteSLMs;
		std::string RegKeyName;
		if (GetEleOrder(Domain, 1).KeySpace != nullptr && GetEleOrder(Domain, 1).Size > 0) {
			RegKeyName.assign((const char*)GetEleOrder(Domain, 1).KeySpace, GetEleOrder(Domain, 1).Size);
			while (!RegKeyName.empty() && (RegKeyName.back() == 0 || RegKeyName.back() == 10))
				RegKeyName.pop_back();
		}
		if (!RegKeyName.empty()) {
			DbgPrefetchMissSet().erase(RegKeyName);
			SvcAutoRouteInvalidateKey(RegKeyName);
		}
		// 若路由键已存在于 gDbgRoutesEl[1..gDbgRoutesCount-1]，原地替换其 SLM 并同步 EES，
		// 避免旧槽（如启动期预登记的 CalcResultForm 或前一案例的替换桩）抢先命中。
		unsigned int ExistingSlot = 0;
		if (!RegKeyName.empty() && gDbgRoutesEl != nullptr &&
			ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) {
			unsigned int ScanMax = GetEleOrderSize(*gDbgRoutesEl);
			if (gDbgRoutesCount < ScanMax) ScanMax = gDbgRoutesCount;
			for (unsigned int R = 1; R < ScanMax; R++) {
				Element& RE = GetEleOrder(*gDbgRoutesEl, R);
				if (!ElementOrderSetTest(RE, ElementOrderSet) || GetEleOrderSize(RE) < 2) continue;
				Element& NE = GetEleOrder(RE, 0);
				if (NE.KeySpace == nullptr || NE.Size == 0) continue;
				std::string NStr((const char*)NE.KeySpace, NE.Size);
				while (!NStr.empty() && (NStr.back() == 0 || NStr.back() == 10)) NStr.pop_back();
				if (NStr == RegKeyName) {
					ExistingSlot = R;
					break;
				}
			}
		}
		if (ExistingSlot != 0) {
			Element& MEnt = GetEleOrder(*gDbgRoutesEl, ExistingSlot);
			gRetiredRouteSLMs.push_back(Element());
			gRetiredRouteSLMs.back() &= GetEleOrder(MEnt, 1);
			GetEleOrder(MEnt, 1) &= GetEleOrder(Ent, 1);
			try {
				DbgRoutesItemAppend(GetEleOrder(Domain, 0),
					GetEleOrder(Domain, 1), ArchU, Stem,
					ExistingSlot);
			}
			catch (...) {}
			ReleaseElementFunction(EmptyElement, Nm);
			ReleaseElementFunction(EmptyElement, SLM);
			ReleaseElementFunction(EmptyElement, Fl);
			ReleaseElementFunction(EmptyElement, Ent);
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = gDbgRoutesCount;
			GetEleOrder(Range, 1) &= U;
			ReleaseElementFunction(EmptyElement, U);
			SetSandboxCode(Range, 1);
			return true;
		}
		// ★ `GetEleOrderSize` 宏本身就是 `Size` 除以 `sizeof(Element)`，
		// 返回的**已经是元素个数**，不能再除一次。
		// 旧写法多做了一次除法，把它算成 0，
		// 于是下面 `gDbgRoutesCount >= N` 恒为真、每次都在这里 return，
		// 路由项从来没写进 `gDbgRoutesEl` —— 这就是捕获侧拿不到路由、
		// `[RTD] routes n=0`、`[CATCH] anyhit=0` 的直接原因。
		unsigned int N = GetEleOrderSize(*gDbgRoutesEl);
		if (gDbgRoutesCount >= N) {
			SetSandboxCode(Range, 4);
			SvcDiagF("[REG] s7 post-item\n");
		ReleaseElementFunction(EmptyElement, Nm);
			ReleaseElementFunction(EmptyElement, SLM);
			ReleaseElementFunction(EmptyElement, Fl);
			ReleaseElementFunction(EmptyElement, Ent);
			return true;
		}
		SvcDiagF("[REG] s5 pre-move cnt=%u\n", gDbgRoutesCount);
		GetEleOrder(*gDbgRoutesEl, gDbgRoutesCount) &= Ent;
		gDbgRoutesCount++;
		// In-place append into the live "DbgRoutes" item: a full
		// table DeepCopy AVs on heterogeneous SLM slots (the item
		// owns its own freshly materialized SLM copy instead).
		SvcDiagF("[REG] s6 pre-item\n");
		// whole-table write-back: per-slot view append AVs on stale
		// slots and cnt desyncs after failure -> cascade. gDbgRoutesEl
		// &= already holds the entry; DbgCtxPutItem serializes the
		// full table via proper Login+Put commit.
		try {
			DbgRoutesItemAppend(GetEleOrder(Domain, 0),
				GetEleOrder(Domain, 1), ArchU, Stem,
				gDbgRoutesCount - 1);
		}
		catch (...) {}


		ReleaseElementFunction(EmptyElement, Nm);
		ReleaseElementFunction(EmptyElement, SLM);
		ReleaseElementFunction(EmptyElement, Fl);
		ReleaseElementFunction(EmptyElement, Ent);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = gDbgRoutesCount;
		GetEleOrder(Range, 1) &= U;
		ReleaseElementFunction(EmptyElement, U);
		SetSandboxCode(Range, 1);
		return true;
	}

	void SvcDbgRestoreStubRoutes(Element& Env, const std::vector<std::string>& StubKeys)
	{
		extern void SvcAutoRouteInvalidateKey(const std::string& Nm);
		for (size_t I = 0; I < StubKeys.size(); I++) {
			const std::string& K = StubKeys[I];
			if (K.empty()) continue;
			SvcAutoRouteInvalidateKey(K);
			DbgPrefetchMissSet().erase(K);
			// 若正式方案目录存在同名方案，则原地恢复正式 SLM；否则将路由键改写为退役占位符
			std::string RealLan = "..\\..\\KRS\\Data\\KRS_Solution\\" + K + ".lan";
			std::string RealPi = "..\\..\\KRS\\Data\\KRS_Solution\\" + K + ".pi";
			FILE* LF = nullptr; fopen_s(&LF, RealLan.c_str(), "rb");
			FILE* PF = nullptr; fopen_s(&PF, RealPi.c_str(), "rb");
			bool HasReal = (LF != nullptr && PF != nullptr);
			if (LF) fclose(LF);
			if (PF) fclose(PF);
			if (HasReal) {
				Element RD, RO, RU, NE, AU, SE;
				NewUIntElementFunction(EmptyElement, RU);
				GetUIntElement(RU) = 4;
				UIntNewElementOrderFunction(RU, RD);
				ReleaseElementFunction(EmptyElement, RU);
				GetEleOrder(RD, 0) |= Env;
				DbgMakeBytesE(K.c_str(), (unsigned int)K.size() + 1, NE);
				GetEleOrder(RD, 1) &= NE;
				NewUIntElementFunction(EmptyElement, AU);
				GetUIntElement(AU) = 0;
				GetEleOrder(RD, 2) &= AU;
				DbgMakeBytesE(K.c_str(), (unsigned int)K.size() + 1, SE);
				GetEleOrder(RD, 3) &= SE;
				NewUIntElementFunction(EmptyElement, RO);
				try { ServiceSandboxTaskRegisterFunction(RD, RO); } catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
				ReleaseElementFunction(EmptyElement, RD);
				ReleaseElementFunction(EmptyElement, RO);
			}
			else if (gDbgRoutesEl != nullptr && ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) {
				unsigned int ScanMax = GetEleOrderSize(*gDbgRoutesEl);
				if (gDbgRoutesCount < ScanMax) ScanMax = gDbgRoutesCount;
				for (unsigned int R = 1; R < ScanMax; R++) {
					Element& RE = GetEleOrder(*gDbgRoutesEl, R);
					if (!ElementOrderSetTest(RE, ElementOrderSet) || GetEleOrderSize(RE) < 2) continue;
					Element& NE = GetEleOrder(RE, 0);
					if (NE.KeySpace == nullptr || NE.Size == 0) continue;
					std::string NStr((const char*)NE.KeySpace, NE.Size);
					while (!NStr.empty() && (NStr.back() == 0 || NStr.back() == 10)) NStr.pop_back();
					if (NStr == K) {
						static const char* const kRetired = "__retired_stub__";
						Element RetKey;
						DbgMakeBytesE(kRetired, (unsigned int)strlen(kRetired) + 1, RetKey);
						ReleaseElementFunction(EmptyElement, GetEleOrder(RE, 0));
						GetEleOrder(RE, 0) &= RetKey;
						Element RetView;
						DbgMakeBytesE(kRetired, (unsigned int)strlen(kRetired) + 1, RetView);
						try { DbgRoutesItemAppend(Env, RetView, 0, kRetired, R); } catch (...) {}
						ReleaseElementFunction(EmptyElement, RetView);
					}
				}
			}
		}
	}

	// deploy 调用的窄 SEH 边界：持锁方在调用�?�作用域内�?��??
	// 锁的释放依赖�?函数捕获 AV 后�?�常返回（C++ 析构恢�?�执行）�?
	__declspec(noinline) static bool SvcRearmDeployGuarded(
		Element& Env, Element& Engine, Element& ACM, Element& SLM, bool& Ok)
	{
		__try {
			Ok = DeployLoopSolution(Env, Engine, ACM, SLM);
			if (Ok) gDbgLoopDeployQueued.store(true);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			QuestionFlowMapDrainSelf();
			Ok = false;
			return false;
		}
	}

	bool SvcEngineRearmLoopFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace BootstrapInspireContext;

		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;
		if (GetEleOrderSize(Domain) < 2) return true;
		Element& Env = GetEleOrder(Domain, 0);
		Element& Engine = GetEleOrder(Domain, 1);
		if (!ElementOrderSetTest(Engine, ElementOrderSet) ||
			GetEleOrderSize(Engine) <= KRSPDZ_QuestionMap) return true;
		// 已置�?出标志时不再重投（收�?/关机�?径）�?
		if (GetEleOrderSize(Engine) > KRSPDZ_Exit) {
			Element& Ex = GetEleOrder(Engine, KRSPDZ_Exit);
			if (Ex.KeySpace != nullptr && Ex.Size > 0 && Ex.KeySpace[0] != 0) {
				return true;
			}
		}

		bool Ok = false;
		try {
			Element& EES = GetEleOrder(Env, Environment::EES);
			Element UIntElement, CtxSI, ACMSI, ACM, ParaOrder;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = ContextSI;
			UIntToSuperIndexFunction(UIntElement, CtxSI);
			GetUIntElement(UIntElement) = AddressCreaterSI;
			UIntToSuperIndexFunction(UIntElement, ACMSI);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 1) |= ACMSI;
			GetEleOrder(ParaOrder, 2) |= EES;
			ZeroElementFunction(EmptyElement, ACM);
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, ACM);
			}
			catch (...) { ZeroElementFunction(EmptyElement, ACM); }
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, ACMSI);

			if (NullElementSetTest(ACM, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, ACM);
				return true;
			}

			// SLM 首�?��??境内 164150 项（prepare 注册�? LoopSLM �?�?�?
			// 借用视图即用即弃），失败回落档�?�文件夹直�?��??
			Element SLM;
			ZeroElementFunction(EmptyElement, SLM);
			bool Loaded = false;
			{
				Element SlmSI, PO2, CtxSI2, SlmSIE;
				NewUIntElementFunction(EmptyElement, SlmSI);
				GetUIntElement(SlmSI) = 164150;
				UIntToSuperIndexFunction(SlmSI, SlmSIE);
				GetUIntElement(SlmSI) = ContextSI;
				UIntToSuperIndexFunction(SlmSI, CtxSI2);
				GetUIntElement(SlmSI) = 3;
				UIntNewElementOrderFunction(SlmSI, PO2);
				ReleaseElementFunction(EmptyElement, SlmSI);
				GetEleOrder(PO2, 0) |= CtxSI2;
				GetEleOrder(PO2, 1) |= SlmSIE;
				GetEleOrder(PO2, 2) |= EES;
				try {
					ReadElementEnvironmentSearcherFunction(PO2, SLM);
					Loaded = !NullElementSetTest(SLM, NullElementSet);
				}
				catch (...) { Loaded = false; }
				ZeroElementFunction(EmptyElement, GetEleOrder(PO2, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PO2, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(PO2, 2));
				ReleaseElementFunction(EmptyElement, PO2);
				ReleaseElementFunction(EmptyElement, SlmSIE);
				ReleaseElementFunction(EmptyElement, CtxSI2);
			}
			if (!Loaded) {
				ReleaseElementFunction(EmptyElement, SLM);
				NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				try {
					Loaded = SolutionArchiveReadFromFolder(
						"..\\..\\KRS\\Service_KRS\\", 0u, 40u, SLM);
				}
				catch (...) { Loaded = false; }
			}

			if (Loaded) {
				extern std::recursive_mutex SolutionManagerMutex;
				std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
				std::lock_guard<std::recursive_mutex> SLMLock(SolutionManagerMutex);
				// deploy 单独�? noinline __try—�?�AV 由�?�函数内 __except
				// 捕获并�?�常返回，本作用�? lock_guard 得以析构�?
				// 否则 SEH 直接跳到外层 __except 不做 C++ 展开�?
				// 两把锁�??宿主线程永久泄漏（引擎�?�锁根因）�??
				SvcRearmDeployGuarded(Env, Engine, ACM, SLM, Ok);
				GetBoolElement(Range) = Ok;
				fprintf(stderr, "[REARM] loop redeploy %s\n", Ok ? "ok" : "fail");
				fflush(stderr);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				fprintf(stderr, "[REARM] loop slm load fail\n");
				fflush(stderr);
			}
			ReleaseElementFunction(EmptyElement, ACM);
		}
		catch (...) {
		}
		return true;
	}
	// 数�?�知识库挂接：直接物�? Math 档�?�并提交匹配字典�?
	// 不依�? mount 的�??境确保路径（math.ctx/assist.kb.load 维护挂载�?义）�?
	// 返回真实挂接的档案数�?
	static void MathAttachTrace(const char* Fmt, ...)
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

	__declspec(noinline) static unsigned int MathAttachBody(Element& Engine, Element& Env)
	{
		(void)Env;
		MathAttachTrace("[MATHAT] body enter\n");
		Element Mdom, Mu;
		NewUIntElementFunction(EmptyElement, Mu);
		GetUIntElement(Mu) = 3;
		UIntNewElementOrderFunction(Mu, Mdom);
		ReleaseElementFunction(EmptyElement, Mu);
		GetEleOrder(Mdom, 0) |= Engine;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Mdom, 1));
		GetUIntElement(GetEleOrder(Mdom, 1)) = 66055;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Mdom, 2));
		GetUIntElement(GetEleOrder(Mdom, 2)) = 0;
		Element Mr;
		NewUIntElementFunction(EmptyElement, Mr);
		unsigned int Attached = 0;
		try {
			BootstrapAttachInspireSolutions.MapActive(Mdom, Mr);
			Attached = GetUIntElement(Mr);
		}
		catch (...) {
			Attached = 0;
		}
		MathAttachTrace("[MATHAT] post-map attached=%u\n", Attached);
		ReleaseElementFunction(EmptyElement, Mr);
		ReleaseElementFunction(EmptyElement, Mdom);
		return Attached;
	}

	unsigned int MathAttachSafe(Element& Engine, Element& Env)
	{
		__try {
			return MathAttachBody(Engine, Env);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			MathAttachTrace("[MATHAT] av code=0x%08X\n", GetExceptionCode());
			return 0;
		}
	}

}

namespace Q_A {
// ===== calculator / number-init helper maps =====
// CalcParseExpr {expr stream} -> Order[3]{aStr, opKeyStream, bStr}
static bool CalcParseExprFn(Element& Domain, Element& Range)
{
	std::string E = CalcStreamStr(GetEleOrder(Domain, 0));
	Element U, Ord;
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = 3;
	UIntNewElementOrderFunction(U, Ord);
	ReleaseElementFunction(EmptyElement, U);
	size_t Op = std::string::npos;
	char OC = 0;
	for (size_t I = 0; I < E.size(); I++) {
		char C = E[I];
		if (C == '+' || C == '-' || C == '*' || C == '/' || C == '%') { Op = I; OC = C; break; }
	}
	auto TrimL = [](const std::string& S) {
		size_t B = S.find_first_not_of(" \t\r\n");
		if (B == std::string::npos) return std::string();
		size_t E2 = S.find_last_not_of(" \t\r\n");
		return S.substr(B, E2 - B + 1);
	};
	std::string A, B, K;
	if (Op != std::string::npos) {
		A = TrimL(E.substr(0, Op));
		B = TrimL(E.substr(Op + 1));
		K = OC == '+' ? "CalcIntAdd" : OC == '-' ? "CalcIntSub" :
			OC == '*' ? "CalcIntMul" : OC == '/' ? "CalcIntDiv" : "CalcIntMod";
	}
	for (unsigned int I = 0; I < 3; I++) {
		const std::string& S = I == 0 ? A : I == 1 ? K : B;
		Element B_;
		DbgMakeBytesE(S.c_str(), (unsigned int)S.size() + 1, B_);
		GetEleOrder(Ord, I) &= B_;
	}
	Range &= Ord;
	ReleaseElementFunction(EmptyElement, Ord);
	return true;
}
Map CalcParseExpr(&ElementOrderSet, &ElementOrderSet, CalcParseExprFn);

// CalcRouteFindKey: resolve a task key against the DbgRoutes table.
// DbgRoutes[i] = { nameBytes, SLM, flags } for i >= 1 (slot 0 is DbgLoop).
// Matching is byte-equality on the trailing-NUL-trimmed name. On hit the
// caller gets a freshly built bytes element holding exactly the registered
// name (no NUL), which is what a posted placeholder MI must equal for the
// catch chain to pair it.
static bool CalcRouteFindKey(const std::string& Name, Element& KeyOut)
{
	if (gDbgRoutesEl == nullptr) return false;
	if (!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
	unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
	if (gDbgRoutesCount < RN) RN = gDbgRoutesCount;
	for (unsigned int R = 1; R < RN; R++) {
		Element& RE = GetEleOrder(*gDbgRoutesEl, R);
		if (!ElementOrderSetTest(RE, ElementOrderSet)) continue;
		if (GetEleOrderSize(RE) < 1) continue;
		Element& NmE = GetEleOrder(RE, 0);
		if (NmE.KeySpace == nullptr || NmE.Size == 0) continue;
		std::string N(NmE.KeySpace, NmE.Size);
		while (!N.empty() && N.back() == 0) N.pop_back();
		if (N != Name) continue;
		// Deliver the registered name bytes VERBATIM, trailing NUL included.
		// The catch chain pairs a posted placeholder MI with the route-name
		// element via ElementEqual (byte-for-byte) and the registered name
		// normally carries a trailing NUL: trimming it here makes every
		// capture miss and the poster re-fires forever ([CHF] a=0 loop).
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = NmE.Size;
		ResizeElementFunction(U, KeyOut);
		ReleaseElementFunction(EmptyElement, U);
		memcpy_s(KeyOut.KeySpace, KeyOut.Size, NmE.KeySpace, NmE.Size);
		return true;
	}
	return false;
}


// CalcPostKeyedTask {Engine, KeyStr} -> Bool
// Post-slot ownership registry. Expansion reuses freed slots, so two sibling
// posts can be handed the SAME address; the later one overwrites the earlier
// placeholder and that task is never built even though it reported ret=1.
// The pre-post chain walk cannot detect this (the chain is often not
// walkable at that instant), so ownership is tracked here instead: a slot
// still claimed by a DIFFERENT live key refuses the new post, and the
// posting node retries next round instead of silently losing the task.

// Hole-reuse veto for the allocator (see QuestionFlowSlotReserveHookSet).
// Returns true when Addr must NOT be recycled because it still anchors a
// live Pending|Inspire placeholder on the business QuestionMap. A stale
// registry entry is self-healing: if the key is no longer pending the entry
// is dropped and the slot is released, so a slot can never stay reserved
// forever and starve the allocator.
static bool SvcPostSlotReserve(unsigned int Addr)
{
	auto It = SvcPostSlotOwner.find(Addr);
	if (It == SvcPostSlotOwner.end()) return false;
	const std::string Key = It->second;
	if (gSandboxStepEngine == nullptr) { SvcPostSlotOwner.erase(It); return false; }
	bool Alive = false;
	try {
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		Element& QFM = GetEleOrder(*gSandboxStepEngine, KRSPDZ_QuestionMap);
		if (!NullElementSetTest(QFM, NullElementSet)) {
			Element A, N, P, ND;
			NewUIntElementFunction(EmptyElement, A);
			NewUIntElementFunction(EmptyElement, N);
			NewOrderedPairFunction(EmptyElement, P);
			FirstPendingQuestionFlowMapFunction(QFM, A);
			unsigned int Cap = 8192, It2 = 0;
			while (GetUIntElement(A) != UINT_MAX && It2++ < Cap && !Alive) {
				GetEleOrder(P, 0) |= A;
				GetEleOrder(P, 1) |= QFM;
				NextQuestionFlowMapAddressFunction(P, N);
				ZeroElementFunction(EmptyElement, ND);
				try { ReadQuestionFlowMapFunction(P, ND); } catch (...) { ZeroElementFunction(EmptyElement, ND); }
				if (!NullElementSetTest(ND, NullElementSet)) {
					unsigned int St = 0;
					try { St = GetUIntElement(GetEleOrder(ND, MapActiveState)); } catch (...) { St = 0; }
					if ((St & 0x107) == 0x103) {
						try {
							if (CalcStreamStr(GetEleOrder(ND, MapInformation)) == Key) Alive = true;
						} catch (...) {}
					}
				}
				ZeroElementFunction(EmptyElement, ND);
				ZeroElementFunction(EmptyElement, GetEleOrder(P, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(P, 1));
				GetUIntElement(A) = GetUIntElement(N);
			}
			ReleaseElementFunction(EmptyElement, A);
			ReleaseElementFunction(EmptyElement, N);
			ReleaseElementFunction(EmptyElement, P);
		}
	}
	catch (...) { Alive = false; }
	if (!Alive) SvcPostSlotOwner.erase(It);
	return Alive;
}

// Script-driven posts must guarantee a live capture generation. The post
// body below touches plenty of shared state and can take a hardware
// exception; when the rearm lived at the END of that body a single AV
// skipped it, leaving ret=1 placeholders on the pending chain with no
// scanner alive -- the intermittent "delivered but never built" loss.
// Wrapped in its own SEH frame so it always gets a chance to run.
__declspec(noinline) static bool SvcPostRearmGuarded(Element& Eng, bool& Ok)
{
	__try {
		Ok = false;
		if (gDbgRoutesEl == nullptr) return false;
		if (!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
		if (GetEleOrderSize(*gDbgRoutesEl) == 0) return false;
		if (gSandboxStepACM == nullptr) return false;
		// Only when NO generation is alive. Posting on every key otherwise
		// stacks a fresh capture chain per post and the overlapping
		// generations race for the same shared context items.
		if (DbgCatchGenLive(Eng)) return false;
		Element& RA0 = GetEleOrder(*gDbgRoutesEl, 0);
		if (!ElementOrderSetTest(RA0, ElementOrderSet)) return false;
		if (GetEleOrderSize(RA0) <= 1) return false;
		if (NullElementSetTest(GetEleOrder(RA0, 1), NullElementSet)) return false;
		return SvcRearmDeployFresh(Eng, Eng, *gSandboxStepACM,
			&GetEleOrder(RA0, 1), Ok);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { Ok = false; return false; }
}

// On-demand route registration.
//
// A solution chain spawns its successors through CalcPostKeyedTask, but only
// keys the caller registered (sandbox.task.register) live in DbgRoutes. The
// system-debug flow posts ONE key and registers nothing, so the first successor
// misses both the dictionary and the route table, the post stalls, and the chain
// parks right after CalculatorStart -- the reported "启发任务无法完成替换".
//
// The key always names a real <stem>.lan/.pi under KRS/Data/KRS_Solution, so a
// post can materialise it here. Only a genuine failure (no such stem, or the SLM
// will not compile) still stalls, preserving the S5 contract that a missing
// service fails loudly instead of being stepped over.
__declspec(noinline) static bool SvcDeepCopyElementGuarded(Element& Src, Element& Dst)
{
	__try { return DeepCopyElementFunction(Src, Dst); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ===== 投递键 -> 候选方案登记（三段式第一段）=====
// 为什么不能直接构建：投递只给"问题"（键 + 签名），谁来解决是筛选段的事。
// 旧路径对未登记海报方案表的键回落 InspireTaskPost 通用模板，那只会抛一个
// 占位节点（[BBS] slm-size first=0 second=1），目标方案图2 永远不展开。
// 这里把该键自己的 SLM 登记成 BEPD 候选（登录即 AllowLoad=false 休眠），
// 由 BootstrapBranchCandidateSelect / FilterApplyAllowLoad 按签名放行。
// 投递键 -> 稳定候选超索引。
// 为什么不能像分支候选那样用 "基址 + 行号"：投递键是运行期来的任意名字，
// 没有编译期行表可依。也绝不能用 "名字长度"——长度相同的两个方案会撞号，
// 后登记的候选会覆盖前一个的 SLM，表现为"同一个键有时能建有时不能"。
// 这里用键名内容的 FNV-1a 哈希取低位，落在 0x28400 起的专属候选段。
// 段宽 0x100：与分支候选段（0x28300 + 行号）和 KRS 库段都不重叠。
// SEH 壳：候选登记里对字典管理的调用可能 AV（异构字典页），
// 而 AV 是 SEH 不是 C++ 异常——外层 catch(...) 接不住，
// 会表现为"函数静默提前返回、一行指纹都不留"。
__declspec(noinline) static int SvcSelectDictPassthrough(EXCEPTION_POINTERS* EP)
{
	return EP->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION
		? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

__declspec(noinline) static bool SvcSelectDictGuarded(Element& D, Element& Out, unsigned int& AvCode)
{
	AvCode = 0;
	__try {
		SelectBootstrapSolutionDictionariesManagerFunction(D, Out);
		return true;
	}
	__except (SvcSelectDictPassthrough(GetExceptionInformation())) {
		AvCode = (unsigned int)GetExceptionCode();
		return false;
	}
}

static constexpr unsigned int PostCandidateBase = 0x28400u;
static constexpr unsigned int PostCandidateSpan = 0x100u;

static unsigned int PostCandidateSI(const std::string& Nm)
{
	unsigned int H = 2166136261u;
	for (unsigned int I = 0; I < Nm.size(); I++) {
		H ^= (unsigned char)Nm[I];
		H *= 16777619u;
	}
	return PostCandidateBase + (H % PostCandidateSpan);
}


__declspec(noinline) bool SvcRegisterPostKeyAsCandidate(Element& Env,
	const std::string& Nm, unsigned int& CandidateAddress)
{
	using namespace BootstrapEmptyParentDictionaries_Struct;
	CandidateAddress = UINT_MAX;
	fprintf(stderr, "[CANDREG] enter key=%s%c", Nm.c_str(), 10); fflush(stderr);
	try {
		Element& EES = GetEleOrder(Env, Environment::EES);
		Element UIntElement, ParaPair, EESPara, ItemSI, CU;
		NewUIntElementFunction(EmptyElement, UIntElement);
		NewOrderedPairFunction(EmptyElement, ParaPair);
		NewUIntElementFunction(EmptyElement, CU);
		GetUIntElement(CU) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(CU, ItemSI);
		ReleaseElementFunction(EmptyElement, CU);

		// 1) 取 BEPD 候选页。
		fprintf(stderr, "[CANDREG] step=A ees=%d%c", (int)(EES.KeySpace != nullptr), 10); fflush(stderr);
		Element DictSI, DictAddr, D;
		unsigned int DictPageAddress = UINT_MAX;
		GetUIntElement(UIntElement) = 164162;	// 候选页（与分支候选同页）
		UIntToSuperIndexFunction(UIntElement, DictSI);
		Element BSDM;
		ElementViewGuard GBSDM(BSDM);
		{
			Element FEnv;
			Element FU;
			NewUIntElementFunction(EmptyElement, FU);
			GetUIntElement(FU) = 1;
			UIntNewElementOrderFunction(FU, FEnv);
			GetEleOrder(FEnv, 0) |= EES;
			ReleaseElementFunction(EmptyElement, FU);
			bool Ok = false;
			try { Ok = DbgFetchBSDM(FEnv, BSDM); } catch (...) { Ok = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(FEnv, 0));
			ReleaseElementFunction(EmptyElement, FEnv);
			fprintf(stderr, "[CANDREG] step=fetch-bsdm ok=%d%c", (int)Ok, 10); fflush(stderr);
			if (!Ok) { ReleaseElementFunction(EmptyElement, DictSI); return false; }
		}
		fprintf(stderr, "[CANDREG] step=B bsdm=%p sz=%u ordN=%u prmks=%p%c", (void*)BSDM.KeySpace,
			BSDM.Size, (unsigned int)GetEleOrderSize(GetEleOrder(BSDM, 0)),
			(void*)GetEleOrder(BSDM, 1).KeySpace, 10); fflush(stderr);
		{
			using namespace BootstrapSolutionDictionariesManager_Struct;
			try {
				Element& Pri = GetEleOrder(BSDM, BSDM_Parameter);
				fprintf(stderr, "[CANDREG] bsdm prm sz=%u end=%u page=%u empty=%u%c",
					Pri.Size,
					GetUIntElement(GetEleOrder(Pri, BSDM_End)),
					GetUIntElement(GetEleOrder(Pri, BSDM_PageSize)),
					GetUIntElement(GetEleOrder(Pri, BSDM_EmptyNumber)), 10);
			}
			catch (...) { fprintf(stderr, "[CANDREG] bsdm prm-throw%c", 10); }
			// 三子槽形状常开指纹：BSDM 本体被写坏时 Order/Parameter 的
			// KeySpace 会变成野值甚至非指针量（实证 ordN=84227364），
			// 与"BSDM 完好、只是键选不中"（三槽都在、ordN 正常）必须能区分。
			try {
				fprintf(stderr, "[CANDREG] bsdm slt=%u ordks=%p prmks=%p par=%u%c",
					GetEleOrderSize(BSDM), (void*)GetEleOrder(BSDM, 0).KeySpace,
					(void*)GetEleOrder(BSDM, 1).KeySpace,
					(unsigned int)GetEleOrder(BSDM, 2).Size, 10);
			}
			catch (...) { fprintf(stderr, "[CANDREG] bsdm slt-throw%c", 10); }
			fflush(stderr);
		}
		unsigned int PgSz = 0, DictEnd = 0;
		{
			Element PD, PPg, PEnd;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, D);
			// Select 的输出 Range 必须先是**合法 UInt**：它内部直接写
			// *(unsigned int*)Range.KeySpace。未初始化的 Element 的 KeySpace
			// 为空，一旦命中（ElementEqual 返回 true）就 AV——症状是
			// "[BSDMsel] eq mid=1 r=1" 之后立刻 sel=0 av=0xC0000005，
			// 而同一函数在传入合法 UInt 的正常路径上毫发无伤。
			NewUIntElementFunction(EmptyElement, DictAddr);
			GetUIntElement(DictAddr) = UINT_MAX;
			fprintf(stderr, "[CANDREG] step=C d=%p dsz=%u dictSI=%p%c", (void*)D.KeySpace,
				D.Size, (void*)DictSI.KeySpace, 10); fflush(stderr);
			// 不能深拷贝这两个描述符：SuperIndex 是 2 字节常量叶、
			// BSDM 是异构字典管理本体，DeepCopyElementFunction 都会按
			// 元素序解释它们的 KeySpace 而破坏形状，Select 读 Domain[1]
			// 时即 AV。Select 只读不写，直接给视图（|=，不转移所有权）。
			GetEleOrder(D, 0) |= DictSI;
			GetEleOrder(D, 1) |= BSDM;
			fprintf(stderr, "[CANDREG] step=D pre-select%c", 10); fflush(stderr);
			{
				unsigned int AvC = 0;
				bool SelOk = SvcSelectDictGuarded(D, DictAddr, AvC);
				fprintf(stderr, "[CANDREG] step=E sel=%d av=0x%X addr=%u%c",
					(int)SelOk, AvC,
					SelOk ? GetUIntElement(DictAddr) : 0u, 10);
				fflush(stderr);
			}
			if (GetUIntElement(DictAddr) == UINT_MAX) {
				GetUIntElement(DictAddr) = UINT_MAX;
				try { LoginBootstrapSolutionDictionariesManagerFunction(DictSI, BSDM); }
				catch (Element& EX) {
					fprintf(stderr, "[CANDREG] login-throw ele sz=%u%c", EX.Size, 10); fflush(stderr);
					throw;
				}
				catch (...) { fprintf(stderr, "[CANDREG] login-throw other%c", 10); fflush(stderr); throw; }
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
				GetEleOrder(D, 0) |= DictSI;
				GetEleOrder(D, 1) |= BSDM;
				try { SelectBootstrapSolutionDictionariesManagerFunction(D, DictAddr); }
				catch (...) { fprintf(stderr, "[CANDREG] reselect-throw%c", 10); fflush(stderr); throw; }
			}
			fprintf(stderr, "[CANDREG] step=page addr=%u%c", GetUIntElement(DictAddr), 10); fflush(stderr);
			DictPageAddress = GetUIntElement(DictAddr);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ReleaseElementFunction(EmptyElement, D);
			ReleaseElementFunction(EmptyElement, DictAddr);
			if (DictPageAddress == UINT_MAX) {
				ReleaseElementFunction(EmptyElement, DictSI);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ParaPair);
				ReleaseElementFunction(EmptyElement, ItemSI);
				return false;
			}
		}

		// 2) 物化该键自己的 SLM（与路由表同一来源）。
		Element SLM;
		if (!MaterializeSandboxSLM(0, Nm, SLM)) {
			fprintf(stderr, "[CANDREG] step=materialize fail%c", 10); fflush(stderr);
			ReleaseElementFunction(EmptyElement, SLM);
			ReleaseElementFunction(EmptyElement, DictSI);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ItemSI);
			return false;
		}
		fprintf(stderr, "[CANDREG] step=materialize ok%c", 10); fflush(stderr);

		// 3) 登录为候选：优先取出 BSDM 在 DictPageAddress 已有的候选页（保留既有分支候选），
		//    仅当该页尚未挂载 BEPD 时新建空字典；SLM 通过 &= 直接移交所有权，严禁浅拷贝后 Release(SLM)。
		static std::deque<Element> s_RetiredCandSLMs;
		Element CandDict;
		{
			Element GetDom, AddrU;
			NewUIntElementFunction(EmptyElement, AddrU);
			GetUIntElement(AddrU) = DictPageAddress;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, GetDom);
			GetEleOrder(GetDom, 0) |= AddrU;
			GetEleOrder(GetDom, 1) |= BSDM;
			try { GetBootstrapSolutionDictionariesManagerDictionariesFunction(GetDom, CandDict); }
			catch (...) { ZeroElementFunction(EmptyElement, CandDict); }
			ZeroElementFunction(EmptyElement, GetEleOrder(GetDom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetDom, 1));
			ReleaseElementFunction(EmptyElement, GetDom);
			ReleaseElementFunction(EmptyElement, AddrU);
		}
		if (NullElementSetTest(CandDict, NullElementSet) ||
			!ElementOrderSetTest(CandDict, ElementOrderSet) ||
			GetEleOrderSize(CandDict) < 2) {
			ZeroElementFunction(EmptyElement, CandDict);
			NewBootstrapEmptyParentDictionariesFunction(EmptyElement, CandDict);
		}
		Element Entry, EntrySI;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Entry);
		const unsigned int CandSI = PostCandidateSI(Nm);
		GetUIntElement(UIntElement) = CandSI;
		UIntToSuperIndexFunction(UIntElement, EntrySI);
		GetEleOrder(Entry, 0) |= EntrySI;
		GetEleOrder(Entry, 1) &= SLM;
		bool Logged = false;
		try { LoginBootstrapEmptyParentDictionariesFunction(Entry, CandDict); Logged = true; }
		catch (...) { Logged = false; }
		{
			// 按超索引回查刚登录（或已存在同 CandSI）的候选行，刷新 SLM / AllowLoad / KeyInformation。
			Element& Prm = GetEleOrder(CandDict, BEPD_Parameter);
			unsigned int Pg2 = GetUIntElement(GetEleOrder(Prm, BEPD_PageSize));
			unsigned int En2 = GetUIntElement(GetEleOrder(Prm, BEPD_End));
			Element KeyBytes;
			DbgMakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, KeyBytes);
			for (unsigned int MI2 = 0; Pg2 != 0 && MI2 < En2; MI2++) {
				Element* SlotSIP = BepdEntrySlot(CandDict, MI2, BEPD_SuperIndex);
				if (SlotSIP == nullptr) continue;
				Element& SlotSI = *SlotSIP;
				unsigned int SIv = 0;
				try {
					Element SIU;
					NewUIntElementFunction(EmptyElement, SIU);
					SuperIndexToUIntFunction(SlotSI, SIU);
					SIv = GetUIntElement(SIU);
					ReleaseElementFunction(EmptyElement, SIU);
				}
				catch (...) { SIv = 0; }
				if (SIv != CandSI) continue;
				if (!Logged && !NullElementSetTest(GetEleOrder(Entry, 1), NullElementSet)) {
					if (Element* SlotSolP = BepdEntrySlot(CandDict, MI2, BEPD_SolutionInformation)) {
						s_RetiredCandSLMs.push_back(Element());
						s_RetiredCandSLMs.back() &= *SlotSolP;
						*SlotSolP &= GetEleOrder(Entry, 1);
					}
				}
				Element En;
				NewOrderedPairFunction(EmptyElement, En);
				NewUIntElementFunction(EmptyElement, GetEleOrder(En, 0));
				GetUIntElement(GetEleOrder(En, 0)) = MI2;
				NewBoolElementFunction(EmptyElement, GetEleOrder(En, 1));
				GetBoolElement(GetEleOrder(En, 1)) = true;
				SetBootstrapEmptyParentAllowLoadFunction(En, CandDict);
				ReleaseElementFunction(EmptyElement, En);
				Element KIEn;
				NewOrderedPairFunction(EmptyElement, KIEn);
				NewUIntElementFunction(EmptyElement, GetEleOrder(KIEn, 0));
				GetUIntElement(GetEleOrder(KIEn, 0)) = MI2;
				GetEleOrder(KIEn, 1) |= KeyBytes;
				try { SetBootstrapEmptyParentKeyInformationFunction(KIEn, CandDict); }
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(KIEn, 1));
				ReleaseElementFunction(EmptyElement, KIEn);
				CandidateAddress = MI2;
				Logged = true;
			}
			ReleaseElementFunction(EmptyElement, KeyBytes);
		}
		if (!NullElementSetTest(GetEleOrder(Entry, 1), NullElementSet)) {
			s_RetiredCandSLMs.push_back(Element());
			s_RetiredCandSLMs.back() &= GetEleOrder(Entry, 1);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Entry, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Entry, 1));
		ReleaseElementFunction(EmptyElement, Entry);
		ReleaseElementFunction(EmptyElement, EntrySI);
		fprintf(stderr, "[CANDREG] step=login logged=%d cand=%u%c", (int)Logged, CandidateAddress, 10); fflush(stderr);

		// 4) 写回候选页（即使本次未新增行，也必须把刚 Get 出来的 CandDict 归位写回 BSDM）。
		{
			Element AddrU, DictMove, DictMap, PW;
			NewUIntElementFunction(EmptyElement, AddrU);
			GetUIntElement(AddrU) = DictPageAddress;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, PW);
			GetEleOrder(PW, 0) |= AddrU;
			DictMove &= CandDict;
			GetEleOrder(PW, 1) &= DictMove;
			SetBootstrapSolutionDictionariesManagerDictionariesFunction(PW, BSDM);
			GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
			GetEleOrder(PW, 1) &= DictMap;
			SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(PW, BSDM);
			ZeroElementFunction(EmptyElement, GetEleOrder(PW, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PW, 1));
			ReleaseElementFunction(EmptyElement, PW);
			ReleaseElementFunction(EmptyElement, AddrU);
		}
		ReleaseElementFunction(EmptyElement, DictSI);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EESPara);
		ReleaseElementFunction(EmptyElement, ItemSI);
		return Logged && CandidateAddress != UINT_MAX;
	}
	catch (...) { return false; }
}

// 该名字是否已在 DbgRoutes 里登记过（捕获阶段用它判断
// "这个 Pending 节点是不是一个可被替换的方案占位"）。
bool SvcAutoRouteKeyKnown(const std::string& Nm)
{
	try {
		if (gDbgRoutesEl == nullptr ||
			!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
		unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
		if (gDbgRoutesCount < RN) RN = gDbgRoutesCount;
		for (unsigned int R = 1; R < RN; R++) {
			Element& RE = GetEleOrder(*gDbgRoutesEl, R);
			if (!ElementOrderSetTest(RE, ElementOrderSet) ||
				GetEleOrderSize(RE) < 2) continue;
			Element& NE = GetEleOrder(RE, 0);
			if (NE.KeySpace == nullptr || NE.Size == 0) continue;
			std::string N((const char*)NE.KeySpace, NE.Size);
			while (!N.empty() && (N.back() == 0 || N.back() == 10)) N.pop_back();
			if (N == Nm) return true;
		}
	}
	catch (...) {}
	return false;
}

static void SvcAutoRegisterSubNodes(Element& Env, const std::string& Nm, Element& SLM)
{
	static thread_local unsigned int s_RegDepth = 0;
	if (s_RegDepth >= 4) return;
	s_RegDepth++;
	try {
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;
		Element& SMap = GetEleOrder(SLM, SL_SecoundMap);
		unsigned int SEnd = 0;
		try {
			SEnd = GetUIntElement(GetEleOrder(GetEleOrder(SMap, SLNO_Parameter), SLNO_End));
		}
		catch (...) { SEnd = 0; }
		Element Idx, PP, SN;
		NewUIntElementFunction(EmptyElement, Idx);
		NewOrderedPairFunction(EmptyElement, PP);
		for (unsigned int SI = 0; SI < SEnd && SI < 64; SI++) {
			GetUIntElement(Idx) = SI;
			ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
			GetEleOrder(PP, 0) |= Idx;
			GetEleOrder(PP, 1) |= SMap;
			bool ROk = false;
			try { ReadSolutionLanguageNodeOrderFunction(PP, SN); ROk = true; }
			catch (...) { ROk = false; }
			ZeroElementFunction(EmptyElement, GetEleOrder(PP, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(PP, 1));
			if (!ROk || NullElementSetTest(SN, NullElementSet)) {
				ZeroElementFunction(EmptyElement, SN);
				continue;
			}
			std::string Sub;
			try { Sub = CalcStreamStr(GetEleOrder(SN, MapInformation)); }
			catch (...) {}
			ZeroElementFunction(EmptyElement, SN);
			while (!Sub.empty() && (Sub.back() == 0 || Sub.back() == 10))
				Sub.pop_back();
			if (!Sub.empty() && Sub != Nm) {
				extern bool SvcAutoRegisterRouteKey(Element&, const std::string&);
				try { SvcAutoRegisterRouteKey(Env, Sub); } catch (...) {}
			}
		}
		ReleaseElementFunction(EmptyElement, Idx);
		ReleaseElementFunction(EmptyElement, PP);
	}
	catch (...) {}
	s_RegDepth--;
}

static std::set<std::string>& SvcAutoRouteSubScannedSet()
{
	static std::set<std::string> S;
	return S;
}

static std::set<std::string>& SvcAutoRouteBranchScannedSet()
{
	static std::set<std::string> S;
	return S;
}

void SvcAutoRouteInvalidateKey(const std::string& Nm)
{
	SvcAutoRouteSubScannedSet().erase(Nm);
	SvcAutoRouteBranchScannedSet().erase(Nm);
}

void SvcRetireDbgRouteKey(Element& Env, const std::string& K)
{
	if (K.empty()) return;
	SvcAutoRouteInvalidateKey(K);
	DbgPrefetchMissSet().erase(K);
	if (gDbgRoutesEl != nullptr && ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) {
		unsigned int ScanMax = GetEleOrderSize(*gDbgRoutesEl);
		if (gDbgRoutesCount < ScanMax) ScanMax = gDbgRoutesCount;
		for (unsigned int R = 1; R < ScanMax; R++) {
			Element& RE = GetEleOrder(*gDbgRoutesEl, R);
			if (!ElementOrderSetTest(RE, ElementOrderSet) || GetEleOrderSize(RE) < 2) continue;
			Element& NE = GetEleOrder(RE, 0);
			if (NE.KeySpace == nullptr || NE.Size == 0) continue;
			std::string NStr((const char*)NE.KeySpace, NE.Size);
			while (!NStr.empty() && (NStr.back() == 0 || NStr.back() == 10)) NStr.pop_back();
			if (NStr == K) {
				static const char* const kRetired = "__retired_stub__";
				Element RetKey;
				DbgMakeBytesE(kRetired, (unsigned int)strlen(kRetired) + 1, RetKey);
				ReleaseElementFunction(EmptyElement, GetEleOrder(RE, 0));
				GetEleOrder(RE, 0) &= RetKey;
				Element RetView;
				DbgMakeBytesE(kRetired, (unsigned int)strlen(kRetired) + 1, RetView);
				try { DbgRoutesItemAppend(Env, RetView, 0, kRetired, R); } catch (...) {}
				ReleaseElementFunction(EmptyElement, RetView);
			}
		}
	}
}

bool SvcSandboxPopulateBranchFilters(Element& Env)
{
	Element BSDM;
	if (!DbgFetchBSDM(Env, BSDM)) {
		ZeroElementFunction(EmptyElement, BSDM);
		return false;
	}
	auto LoaderCb = [](const BootstrapBranchCandidateSpec& Spec, void* Ctx, Element& OutSLM) -> bool {
		Element* EnvP = static_cast<Element*>(Ctx);
		if (!MaterializeSandboxSLM(Spec.ArchiveSI, Spec.CandidateStem, OutSLM)) {
			return false;
		}
		if (EnvP != nullptr) {
			try { InitSandboxCommonVarsGuarded(*EnvP, OutSLM); } catch (...) {}
			try { SeedSandboxLoginVarsGuarded(*EnvP, OutSLM); } catch (...) {}
		}
		return true;
	};
	unsigned int Logged = BootstrapBranchFilterPopulateBSDM(BSDM, LoaderCb, &Env);
	ZeroElementFunction(EmptyElement, BSDM);
	return Logged > 0;
}

__declspec(noinline) bool SvcAutoRegisterRouteKey(Element& Env,
	const std::string& Nm)
{
	try {
		if (Nm.empty()) return false;
		std::set<std::string>& s_SubScanned = SvcAutoRouteSubScannedSet();
		std::set<std::string>& s_BrScanned = SvcAutoRouteBranchScannedSet();
		if (gDbgRoutesEl == nullptr ||
			!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet) ||
			gDbgRoutesEl->KeySpace == nullptr) {
			s_SubScanned.clear();
			s_BrScanned.clear();
			Element RcU, RcRoutes;
			NewUIntElementFunction(EmptyElement, RcU);
			GetUIntElement(RcU) = 256;
			UIntNewElementOrderFunction(RcU, RcRoutes);
			ReleaseElementFunction(EmptyElement, RcU);
			if (gDbgRoutesEl == nullptr) {
				try { gDbgRoutesEl = new Element(); } catch (...) { gDbgRoutesEl = nullptr; }
				if (gDbgRoutesEl == nullptr) {
					ReleaseElementFunction(EmptyElement, RcRoutes);
					return false;
				}
			}
			ReleaseElementFunction(EmptyElement, *gDbgRoutesEl);
			*gDbgRoutesEl &= RcRoutes;
			gDbgRoutesCount = 1;
		}
		if (gDbgRoutesCount <= 1) {
			s_SubScanned.clear();
			s_BrScanned.clear();
		}
		// 多分支问题键（已由知识库 branch_filters 或专属筛选协议登记）严禁落入 1:1 DbgRoutes 单槽路由表，
		// 否则同名海报空壳（如 RealCalc.lan）会直接截流并绕过筛选与 BEPD 候选集。
		// 此处预热其专属筛选方案、各候选分支自身的 Common/Login 槽及候选分支内的全部下游子任务路由。
		if (BootstrapBranchFilterHasProblem(Nm)) {
			if (!s_BrScanned.insert(Nm).second) {
				return false;
			}
			std::string Flt = BootstrapBranchFilterKeyOf(Nm);
			if (!Flt.empty() && Flt != "-" && Flt != Nm) {
				try { SvcAutoRegisterRouteKey(Env, Flt); } catch (...) {}
			}
			std::vector<BootstrapBranchCandidateSpec> Specs;
			BootstrapBranchFilterCollectProblemSpecs(Nm, Specs);
			for (size_t SI = 0; SI < Specs.size(); SI++) {
				if (!Specs[SI].CandidateStem.empty()) {
					Element CandSLM;
					if (MaterializeSandboxSLM(Specs[SI].ArchiveSI, Specs[SI].CandidateStem, CandSLM)) {
						try { InitSandboxCommonVarsGuarded(Env, CandSLM); } catch (...) {}
						try { SeedSandboxLoginVarsGuarded(Env, CandSLM); } catch (...) {}
						try { SvcAutoRegisterSubNodes(Env, Specs[SI].CandidateStem, CandSLM); } catch (...) {}
					}
					ReleaseElementFunction(EmptyElement, CandSLM);
				}
				if (!Specs[SI].NextKey.empty() && Specs[SI].NextKey != Nm) {
					try { SvcAutoRegisterRouteKey(Env, Specs[SI].NextKey); } catch (...) {}
				}
			}
			return false;
		}
		if (DbgPrefetchMissSet().count(Nm) != 0) return false;
		if (SvcAutoRouteKeyKnown(Nm)) {
			if (s_SubScanned.insert(Nm).second) {
				unsigned int RN = GetEleOrderSize(*gDbgRoutesEl);
				if (gDbgRoutesCount < RN) RN = gDbgRoutesCount;
				for (unsigned int R = 1; R < RN; R++) {
					Element& RE = GetEleOrder(*gDbgRoutesEl, R);
					if (!ElementOrderSetTest(RE, ElementOrderSet) ||
						GetEleOrderSize(RE) < 2) continue;
					Element& NE = GetEleOrder(RE, 0);
					if (NE.KeySpace == nullptr || NE.Size == 0) continue;
					std::string N((const char*)NE.KeySpace, NE.Size);
					while (!N.empty() && (N.back() == 0 || N.back() == 10)) N.pop_back();
					if (N == Nm && !NullElementSetTest(GetEleOrder(RE, 1), NullElementSet)) {
						SvcAutoRegisterSubNodes(Env, Nm, GetEleOrder(RE, 1));
						break;
					}
				}
			}
			return true;
		}

		if (!ElementOrderSetTest(*gDbgRoutesEl, ElementOrderSet)) return false;
		if (gDbgRoutesEl->KeySpace == nullptr) return false;
		unsigned int Cap = GetEleOrderSize(*gDbgRoutesEl);
		if (gDbgRoutesCount >= Cap) return false;
		Element SLM;
		if (!MaterializeSandboxSLM(0, Nm, SLM)) {
			DbgPrefetchMissSet().insert(Nm);
			ReleaseElementFunction(EmptyElement, SLM);
			return false;
		}
		Element NmE, U, Ent, Fl;
		DbgMakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NmE);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Ent);
		NewUIntElementFunction(EmptyElement, Fl);
		// â 必须以 **深拷贝** 写进路由表：`&=` 只搬运描述符指针，
		// 而 NmE / Ent / Fl 都是本函数的局部元素——返回时析构会把缓冲区
		// 一起释放，路由条目里留下悬空 KeySpace。表象极具误导性：
		// [RT] 打出来的名字字节完全正确（释放前的内容还没被复用），
		// 但 [CATCH] 的 ElementEqual 一律判不等 -> 占位永远 nomatch。
		CopyElementFunction(NmE, GetEleOrder(Ent, 0));
		// SLM 必须**深拷贝**：CopyElementFunction 只复制顶层 {Size,KeySpace}，
		// 而 SLM 是 {FirstMap, SecoundMap, MapParameter, ...} 的异构树，内部
		// 页表/节点序仍指向局部 SLM 的缓冲区。函数返回时局部析构释放它们，
		// 路由条目里就留下"指针看着有效、内容已被复用"的半悬空树——症状是
		// 工厂拿到的第一/第二图节点数变成 first=0 second=1（实测
		// [BBS] slm-size first=0 second=1，而 [MAT] 物化时是 first=1 second=5），
		// 于是构建只产出一个 pending 节点、链路永不展开。
		//
		// 这里原先写的是 CopyElementFunction（浅拷贝），与上面这段注释直接
		// 矛盾：路由条目在函数返回后 KeySpace 悬空，ServiceRouteDomain 的
		// "SLM 非空" 校验判为无效，于是 [RT] valid=0、构建域里没有任何
		// {key,SLM} 对，BootstrapBuildKeyedSolution 只能建出 0 个节点。
		Element NameEl;
		DbgMakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NameEl);
		try { InitSandboxCommonVarsGuarded(Env, SLM); } catch (...) {}
		try { SeedSandboxLoginVarsGuarded(Env, SLM); } catch (...) {}
		const unsigned int MySlot = gDbgRoutesCount;
		gDbgRoutesCount++;
		s_SubScanned.insert(Nm);
		GetEleOrder(Ent, 1) &= SLM;
		CopyElementFunction(Fl, GetEleOrder(Ent, 2));
		CopyElementFunction(Ent, GetEleOrder(*gDbgRoutesEl, MySlot));
		ReleaseElementFunction(EmptyElement, NmE);
		ReleaseElementFunction(EmptyElement, Fl);
		ReleaseElementFunction(EmptyElement, Ent);
		// ä¿¡å·éç§å­ä¼å¨ EES éè¯»é¡µæ§½ï¼EES å½¢ç¶ä¸å¯¹æ¶è¿éä¼ AV
		// ï¼0xC0000005 @ addr=0x28ï¼ãå®ä¸è½æ register æ´ä¸ªåæï¼ä½
		// ä¹ä¸è¯¥æè¿ç¨å¸¦ä¸å»ââç¨ SEH å£³åä½ï¼åé¡¹å¤±è´¥ç®éã
		SvcSeedSemGuarded(Env, NameEl);
		ReleaseElementFunction(EmptyElement, NameEl);
		try {
			Element NmView;
			DbgMakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NmView);
			DbgRoutesItemAppend(Env, NmView, 0, Nm, MySlot);
			ReleaseElementFunction(EmptyElement, NmView);
		}
		catch (...) {}
		ReleaseElementFunction(EmptyElement, U);
		if (SvcDiagOn()) {
			fprintf(stderr, "[AUTO] route+ key=%s slot=%u", Nm.c_str(), MySlot);
			fputc(10, stderr); fflush(stderr);
		}
		SvcAutoRegisterSubNodes(Env, Nm, GetEleOrder(GetEleOrder(*gDbgRoutesEl, MySlot), 1));

		return true;
	}
	catch (...) { return false; }
}

static bool CalcPostKeyedTaskFn(Element& Domain, Element& Range)
{
	SvcDiagF("[MAP] PostKeyed enter\n"); fflush(stderr);
	if (NullElementSetTest(Range, NullElementSet)) {
		NewBoolElementFunction(EmptyElement, Range);
	}
	GetBoolElement(Range) = false;
	if (GetEleOrderSize(Domain) < 2) return true;
	Element& Eng = GetEleOrder(Domain, 0);
	if (NullElementSetTest(Eng, NullElementSet)) return true;
	std::string Nm = CalcStreamStr(GetEleOrder(Domain, 1));
	extern unsigned int PDZDiagLastAllotNode();
	// Snapshot the poster ONCE. PDZLastActiveNode is a single global that
	// every AllotPD dispatch overwrites; re-reading it after the
	// BootstrapPostInspireQuestion round-trip can return a DIFFERENT node
	// when sibling dispatches interleave. That mismatch wired the
	// placeholder to the wrong predecessor, so the sibling task never had
	// its ante satisfied and was never captured -- the multi-case jitter.
	const unsigned int PosterAddr = PDZDiagLastAllotNode();
	SvcDiagF("[MAP] PostKeyed dom=%u key=%s act=%u\n",
		(unsigned int)GetEleOrderSize(Domain), Nm.c_str(), PDZDiagLastAllotNode());
	if (Nm.empty()) return true;
	using namespace KRSPollingDrivenZero_Struct;
	Element Env, U, PostKey, SpecPair, PostDom, Addr, Dup;
	{
		Element& EES = GetEleOrder(Eng, KRSPDZ_EES);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 8;
		UIntNewElementOrderFunction(U, Env);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Env, 0) |= EES;
	}
	bool Hit = false;
	// ROUTE BEFORE DICT. The route table holds the SLM compiled from the
	// CURRENT <stem>.lan/.pi; the BSDM dictionary can still carry an older
	// archived solution under the same name. Posting through the archive
	// built a stale graph with no delivery nodes at all -- observed as
	// params=48 instead of 50, [POSTK] never firing, and the chain parking
	// right after CalculatorStart. The build path already vetoes the dict
	// for route-owned keys (SvcRouteOwnsKey); the POST path needs the same
	// precedence, so resolve the route first and only fall back to the
	// dictionary when the key is not registered.
	try { Hit = CalcRouteFindKey(Nm, PostKey); }
	catch (...) { Hit = false; }
	if (Hit) {
		// route hits carry no first-graph spec template: clear SpecPair so
		// PostDom[3] gets an explicit empty rather than an uninitialized one.
		ZeroElementFunction(EmptyElement, SpecPair);
		SvcDiagF("[MAP] PostKeyed key=%s route-hit=1\n", Nm.c_str());
		fflush(stderr);
	}
	if (!Hit) {
		// Register-on-demand must come BEFORE the dictionary fallback.
		// The dict can hold an OLD archived solution under the same name (it
		// built params=48 with no delivery nodes while the current .lan has
		// 50 and three CalcPostKeyedTask nodes). Falling back to the dict
		// first meant the stale graph was chosen every time nothing had been
		// registered, [POSTK] never fired, and the chain parked right after
		// CalculatorStart -- the system-debug symptom.
		// Compiling the stem from disk is authoritative, so try it first and
		// only consult the dictionary when the stem genuinely has no source.
		if (SvcAutoRegisterRouteKey(Env, Nm)) {
			try { Hit = CalcRouteFindKey(Nm, PostKey); }
			catch (...) { Hit = false; }
			if (Hit) ZeroElementFunction(EmptyElement, SpecPair);
			SvcDiagF("[MAP] PostKeyed key=%s auto-hit=%d\n",
				Nm.c_str(), (int)Hit);
			fflush(stderr);
		}
	}
	if (!Hit) {
		try { Hit = DbgDictFindKey(Env, Nm, PostKey, &SpecPair); }
		catch (...) { Hit = false; }
		SvcDiagF("[MAP] PostKeyed key=%s dict-hit=%d\n", Nm.c_str(), (int)Hit);
		fflush(stderr);
	}
	if (!Hit) {
		// S5 missing-service-must-fail: the key has no stem to compile.
		// Return false so the node reverts to Tractable and retries -- the
		// chain parks at the delivery point instead of silently stepping
		// past a service it could not reach.
		SvcDiagF("[MAP] PostKeyed key=%s MISS -> stall\n", Nm.c_str());
		fflush(stderr);
		ZeroElementFunction(EmptyElement, GetEleOrder(Env, 0));
		ReleaseElementFunction(EmptyElement, Env);
		return false;
	}
	SvcDiagF("[MAP] PostKeyed key=%s hit=%d\n", Nm.c_str(), (int)Hit);
	// Domain[2]（可选）= 父任务的实际参数值（如算子符号）。做成 spec 叶片
	// {值, "OpInS"} 随挂起节点下发，于是候选条目的适配判据能在匹配阶段按
	// 这个父任务真正的参数把不适配的候选筛掉。复用已可达的映射名（不新增
	// 导出符号），绕开"新映射名解析不到"的静默停摆。
	bool OpSpecOn = GetEleOrderSize(Domain) > 2 &&
		!NullElementSetTest(GetEleOrder(Domain, 2), NullElementSet);
	if (OpSpecOn) {
		try {
			std::string OpVal = CalcStreamStr(GetEleOrder(Domain, 2));
			Element OpValE, OpNameE, OpLeaf, OpDomTree, OpRangeTree, OpSpec;
			DbgMakeBytesE(OpVal.c_str(), (unsigned int)OpVal.size() + 1, OpValE);
			DbgMakeBytesE("OpInS", 6, OpNameE);
			NewOrderedPairFunction(EmptyElement, OpLeaf);
			OpLeaf.Size = 0;
			CopyElementFunction(OpValE, GetEleOrder(OpLeaf, 0));
			CopyElementFunction(OpNameE, GetEleOrder(OpLeaf, 1));
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 1;
			UIntNewElementOrderFunction(U, OpDomTree);
			GetEleOrder(OpDomTree, 0) |= OpLeaf;
			GetUIntElement(U) = 0;
			UIntNewElementOrderFunction(U, OpRangeTree);
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, OpSpec);
			GetEleOrder(OpSpec, 0) |= OpDomTree;
			GetEleOrder(OpSpec, 1) |= OpRangeTree;
			ReleaseElementFunction(EmptyElement, U);
			ZeroElementFunction(EmptyElement, SpecPair);
			ReleaseElementFunction(EmptyElement, SpecPair);
			SpecPair |= OpSpec;
			fprintf(stderr, "[MAP] PostKeyed spec key=%s op=%s%c", Nm.c_str(),
				OpVal.c_str(), 10);
			fflush(stderr);
			ReleaseElementFunction(EmptyElement, OpDomTree);
			ReleaseElementFunction(EmptyElement, OpRangeTree);
			ReleaseElementFunction(EmptyElement, OpLeaf);
			ReleaseElementFunction(EmptyElement, OpNameE);
			ReleaseElementFunction(EmptyElement, OpValE);
		}
		catch (...) {
			fprintf(stderr, "[MAP] PostKeyed spec-fail key=%s%c", Nm.c_str(), 10);
			fflush(stderr);
		}
	}
	if (Hit) {
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, PostDom);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(PostDom, 0) |= Eng;
		GetEleOrder(PostDom, 1) |= PostKey;
		NewUIntElementFunction(EmptyElement, Dup);
		GetUIntElement(Dup) = 0;
		GetEleOrder(PostDom, 2) &= Dup;
		GetEleOrder(PostDom, 3) |= SpecPair;
		NewUIntElementFunction(EmptyElement, Addr);
		GetUIntElement(Addr) = UINT_MAX;
		// Snapshot which key already owns each pending placeholder BEFORE the
		// post. Expansion reuses freed slots, and SolutionReplace can hand back
		// a stale Solution_AddNode[0], so a new post may land on a slot that is
		// still owned by a sibling key. Post-hoc self-checks cannot see that
		// (the clobber already happened), so capture the pre-state here.
		std::map<unsigned int, std::string> PreOcc;
		try {
			using namespace QuestionFlowMap_Struct;
			using namespace QuestionNode_Struct;
			Element& PQM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
			Element PAddr, PNext, PPair, PNode, PU;
			NewUIntElementFunction(EmptyElement, PAddr);
			NewUIntElementFunction(EmptyElement, PNext);
			NewOrderedPairFunction(EmptyElement, PPair);
			NewUIntElementFunction(EmptyElement, PU);
			FirstPendingQuestionFlowMapFunction(PQM, PAddr);
			unsigned int PreCap = 0x40000u, PreIter = 0;
			while (GetUIntElement(PAddr) != UINT_MAX && PreIter++ < PreCap) {
				unsigned int PA = GetUIntElement(PAddr);
				GetEleOrder(PPair, 0) |= PAddr;
				GetEleOrder(PPair, 1) |= PQM;
				NextQuestionFlowMapAddressFunction(PPair, PNext);
				ZeroElementFunction(EmptyElement, PNode);
				try { ReadQuestionFlowMapFunction(PPair, PNode); } catch (...) {}
				if (!NullElementSetTest(PNode, NullElementSet)) {
					unsigned int PSt = 0;
					try { PSt = GetUIntElement(GetEleOrder(PNode, MapActiveState)); }
					catch (...) { PSt = 0; }
					if ((PSt & 0x107) == 0x103) {
						try {
							PreOcc[PA] = CalcStreamStr(GetEleOrder(PNode, MapInformation));
						}
						catch (...) {}
					}
				}
				ZeroElementFunction(EmptyElement, PNode);
				ZeroElementFunction(EmptyElement, GetEleOrder(PPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(PPair, 1));
				GetUIntElement(PAddr) = GetUIntElement(PNext);
			}
			ReleaseElementFunction(EmptyElement, PAddr);
			ReleaseElementFunction(EmptyElement, PNext);
			ReleaseElementFunction(EmptyElement, PPair);
			ReleaseElementFunction(EmptyElement, PU);
		}
		catch (...) {}
		// Always-on low-volume: show what already owns the pending chain
		// before this post. If a sibling key posted moments ago is absent
		// here, its placeholder was dropped before any capture scan ran,
		// which is the "posted ret=1 but never built" fingerprint.
		static int PostPendDiag = -1;
		if (PostPendDiag < 0) {
			char* PE = nullptr; size_t PL = 0;
			_dupenv_s(&PE, &PL, "QA_DIAG_POST");
			PostPendDiag = (PE != nullptr) ? 1 : 0;
			if (PE) free(PE);
		}
		if (PostPendDiag) {
			std::string PO;
			for (auto& KV : PreOcc) {
				PO += std::to_string(KV.first);
				PO += ":";
				PO += KV.second;
				PO += " ";
			}
			fprintf(stderr, "[PEND] before=%s posting=%s", PO.c_str(), Nm.c_str());
			fputc(10, stderr); fflush(stderr);
		}
		try {
			// Serialize post + splice as one critical section. Three sibling
			// CalcPostKeyedTask nodes are TraUntractable, so the allocator can
			// dispatch them concurrently: without this, thread B expands a freed
			// slot and overwrites A's placeholder in the window between A's
			// BootstrapPostInspireQuestion return and A's splice -- A then
			// reports ret=1 yet is never captured or built, which is exactly the
			// "one of three siblings gets swallowed" multi-case jitter.
			// QuestionFlowMapMutex is recursive and already held inside
			// BootstrapPostInspireQuestionFunction, so nesting is safe.
			std::lock_guard<std::recursive_mutex> PostLock(QuestionFlowMapMutex);
			GetBoolElement(Range) =
				BootstrapPostInspireQuestionFunction(PostDom, Addr);
			unsigned int PostA = Addr.Size == sizeof(unsigned int) ?
				GetUIntElement(Addr) : UINT_MAX;
			// Slot-collision guard: SolutionReplace reports Solution_AddNode[0]
			// as the placeholder address, but expansion reuses freed slots, so
			// two sibling posts can be handed the SAME address. The earlier
			// placeholder is then overwritten before its capture chain runs and
			// that task is never built -- while still reporting ret=1. Compare
			// against the pre-post ownership snapshot and refuse the post when
			// the slot already belongs to a different key, so the posting node
			// retries on the next round instead of silently losing the task.
			if (GetBoolElement(Range) && PostA != UINT_MAX) {
				auto PreIt = SvcPostSlotOwner.find(PostA);
				// Stale-entry pruning: a registry entry only means something
				// while that slot still holds a live placeholder of the recorded
				// key. Once the sibling was captured (or its slot was cleared)
				// the entry must go, otherwise a legitimately reused slot would
				// be refused forever and the chain would deadlock.
				if (PreIt != SvcPostSlotOwner.end() && PreIt->second != Nm) {
					bool OwnerAlive = false;
					try {
						using namespace QuestionFlowMap_Struct;
						using namespace QuestionNode_Struct;
						Element OPair, ONode, OU;
						NewOrderedPairFunction(EmptyElement, OPair);
						NewUIntElementFunction(EmptyElement, OU);
						GetUIntElement(OU) = PostA;
						GetEleOrder(OPair, 0) |= OU;
						GetEleOrder(OPair, 1) |= GetEleOrder(Eng, KRSPDZ_QuestionMap);
						ReadQuestionFlowMapFunction(OPair, ONode);
						if (!NullElementSetTest(ONode, NullElementSet)) {
							unsigned int OS = 0;
							try { OS = GetUIntElement(GetEleOrder(ONode, MapActiveState)); }
							catch (...) { OS = 0; }
							if ((OS & 0x107) == 0x103) {
								try {
									OwnerAlive = CalcStreamStr(
										GetEleOrder(ONode, MapInformation)) == PreIt->second;
								}
								catch (...) { OwnerAlive = false; }
							}
						}
						ZeroElementFunction(EmptyElement, GetEleOrder(OPair, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(OPair, 1));
						ReleaseElementFunction(EmptyElement, OPair);
						ReleaseElementFunction(EmptyElement, OU);
						ZeroElementFunction(EmptyElement, ONode);
					}
					catch (...) { OwnerAlive = false; }
					if (!OwnerAlive) { SvcPostSlotOwner.erase(PostA); PreIt = SvcPostSlotOwner.end(); }
				}
				bool Clash = (PreIt != SvcPostSlotOwner.end() &&
					PreIt->second != Nm);
				if (!Clash) SvcPostSlotOwner[PostA] = Nm;
				if (Clash) {
					fprintf(stderr, "[POSTK] key=%s CLASH addr=%u heldby=%s",
						Nm.c_str(), PostA, PreIt->second.c_str());
					fputc(10, stderr); fflush(stderr);
					GetBoolElement(Range) = false;
				}
			}
			fprintf(stderr, "[POSTK] key=%s ret=%d addr=%u poster=%u",
				Nm.c_str(), (int)GetBoolElement(Range), PostA, PosterAddr);
			fputc(10, stderr); fflush(stderr);
			// Rearm FIRST, before any AV-prone work below. A post that
			// succeeded but left no live capture generation is unrecoverable
			// (ret=1 with zero [CATCH]/[SEM] lines and a parked chain), so the
			// generation hand-off must not sit behind code that can fault.
			if (GetBoolElement(Range)) {
				bool RD0 = false;
				try { SvcPostRearmGuarded(Eng, RD0); } catch (...) { RD0 = false; }
				fprintf(stderr, "[POSTK] key=%s rearm=%d", Nm.c_str(), (int)RD0);
				fputc(10, stderr); fflush(stderr);
			}
			// Post-state of the pending chain: tells whether THIS key's
			// placeholder actually landed on it. A missing entry here while
			// ret=1 is the decisive "delivered but unreachable" fingerprint.
			if (PostPendDiag) {
				std::string PO2;
				try {
					using namespace QuestionFlowMap_Struct;
					using namespace QuestionNode_Struct;
					Element& PQM2 = GetEleOrder(Eng, KRSPDZ_QuestionMap);
					Element A2, N2, P2, ND2;
					NewUIntElementFunction(EmptyElement, A2);
					NewUIntElementFunction(EmptyElement, N2);
					NewOrderedPairFunction(EmptyElement, P2);
					FirstPendingQuestionFlowMapFunction(PQM2, A2);
					unsigned int C2 = 0, It2 = 0;
					while (GetUIntElement(A2) != UINT_MAX && It2++ < 4096) {
						GetEleOrder(P2, 0) |= A2;
						GetEleOrder(P2, 1) |= PQM2;
						NextQuestionFlowMapAddressFunction(P2, N2);
						ZeroElementFunction(EmptyElement, ND2);
						try { ReadQuestionFlowMapFunction(P2, ND2); } catch (...) {}
						if (!NullElementSetTest(ND2, NullElementSet)) {
							unsigned int S2 = 0;
							try { S2 = GetUIntElement(GetEleOrder(ND2, MapActiveState)); }
							catch (...) { S2 = 0; }
							PO2 += std::to_string(GetUIntElement(A2));
							PO2 += ":";
							try { PO2 += CalcStreamStr(GetEleOrder(ND2, MapInformation)); }
							catch (...) {}
							PO2 += "@";
							PO2 += std::to_string(S2 & 0x107);
							PO2 += " ";
						}
						ZeroElementFunction(EmptyElement, ND2);
						ZeroElementFunction(EmptyElement, GetEleOrder(P2, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(P2, 1));
						GetUIntElement(A2) = GetUIntElement(N2);
					}
					ReleaseElementFunction(EmptyElement, A2);
					ReleaseElementFunction(EmptyElement, N2);
					ReleaseElementFunction(EmptyElement, P2);
				}
				catch (...) {}
				fprintf(stderr, "[PEND] after=%s for=%s", PO2.c_str(), Nm.c_str());
				fputc(10, stderr); fflush(stderr);
			}
			SvcDiagF("[MAP] PostKeyed post key=%s ret=%d addr=%u poster=%u\n",
				Nm.c_str(), (int)GetBoolElement(Range), PostA, PosterAddr);
			fflush(stderr);
			// Post-delivery read-back: BootstrapPostInspireQuestionFunction reports
			// Solution_AddNode[0] as the placeholder address, but SolutionReplace
			// silently skips its own writes when the slot guard trips. A stale/
			// clobbered slot then yields a valid-looking address that holds a
			// DIFFERENT key (or nothing). Three sibling posts colliding on slot 0
			// is exactly how CalcIntInit got swallowed and OperandA stayed garbage.
			// Verify the node really is this key's Pending|Inspire placeholder;
			// otherwise report failure so the posting node retries next round.
			if (GetBoolElement(Range) && PostA != UINT_MAX) {
				bool OkPlaceholder = false;
				try {
					using namespace QuestionFlowMap_Struct;
					using namespace QuestionNode_Struct;
					Element VPair, VNode;
					NewOrderedPairFunction(EmptyElement, VPair);
					Element& VQM = GetEleOrder(Eng, KRSPDZ_QuestionMap);
					Element VU;
					NewUIntElementFunction(EmptyElement, VU);
					GetUIntElement(VU) = PostA;
					GetEleOrder(VPair, 0) |= VU;
					GetEleOrder(VPair, 1) |= VQM;
					ReadQuestionFlowMapFunction(VPair, VNode);
					if (!NullElementSetTest(VNode, NullElementSet)) {
						unsigned int VSt = 0;
						try { VSt = GetUIntElement(GetEleOrder(VNode, MapActiveState)); }
						catch (...) { VSt = 0; }
						bool VInsp = (VSt & 0x107) == 0x103;
						bool VKey = false;
						if (VInsp) {
							try {
								Element& VMI = GetEleOrder(VNode, MapInformation);
								VKey = CalcStreamStr(VMI) == Nm;
							}
							catch (...) { VKey = false; }
						}
						OkPlaceholder = VInsp && VKey;
					}
					ZeroElementFunction(EmptyElement, GetEleOrder(VPair, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(VPair, 1));
					ReleaseElementFunction(EmptyElement, VPair);
					ReleaseElementFunction(EmptyElement, VU);
					ZeroElementFunction(EmptyElement, VNode);
				}
				catch (...) { OkPlaceholder = false; }
				if (!OkPlaceholder) {
					fprintf(stderr, "[POSTK] key=%s BAD addr=%u poster=%u -- revert",
						Nm.c_str(), PostA, PosterAddr);
					fputc(10, stderr); fflush(stderr);
					GetBoolElement(Range) = false;
				}
			}
			if (GetBoolElement(Range)) {
				extern void BsDbgScopeNoteKeyedPost(const std::string&, unsigned int, unsigned int);
				try { BsDbgScopeNoteKeyedPost(Nm, PostA, PosterAddr); }
				catch (...) {}
				// 串行门控：占位接入"投递者→后继"之间——后继 ante 改指占位，
				// Replace 摘除占位时自动重接到子图 P 边界（等子图全解）。
				extern bool BsSplicePosterPlaceholderGuarded(Element&, unsigned int, unsigned int);
				try { BsSplicePosterPlaceholderGuarded(Eng, PosterAddr, PostA); }
				catch (...) {}
			}
		}
		catch (...) { SvcDiagF("[MAP] PostKeyed post-exc key=%s\n", Nm.c_str()); }
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDom, 3));
		ReleaseElementFunction(EmptyElement, PostDom);
		ReleaseElementFunction(EmptyElement, Addr);
	}
	ZeroElementFunction(EmptyElement, GetEleOrder(Env, 0));
	ReleaseElementFunction(EmptyElement, Env);
	ReleaseElementFunction(EmptyElement, PostKey);
	ReleaseElementFunction(EmptyElement, SpecPair);
	return true;
}
Map CalcPostKeyedTask(&ElementOrderSet, &BoolSet, CalcPostKeyedTaskFn);

// CalcPostKeyedIf {Engine, BoolCond, KeyStr} -> Bool
// Conditional variant of CalcPostKeyedTask: post the key only when the
// condition is true. Reuses CalcPostKeyedTaskFn so route-key fallback,
// S5 stall semantics and poster splicing all behave identically.
static bool CalcPostKeyedIfFn(Element& Domain, Element& Range)
{
	if (NullElementSetTest(Range, NullElementSet)) {
		NewBoolElementFunction(EmptyElement, Range);
	}
	GetBoolElement(Range) = false;
	if (GetEleOrderSize(Domain) < 3) return true;
	Element& Cond = GetEleOrder(Domain, 1);
	bool Pass = false;
	try {
		Pass = Cond.Size == sizeof(bool) ?
			GetBoolElement(Cond) : (Cond.Size == sizeof(unsigned int) &&
				GetUIntElement(Cond) != 0);
	}
	catch (...) { Pass = false; }
	SvcDiagF("[MAP] PostKeyedIf pass=%d\n", (int)Pass);
	fflush(stderr);
	if (!Pass) return true;
	Element Sub;
	Element U;
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = 2;
	UIntNewElementOrderFunction(U, Sub);
	ReleaseElementFunction(EmptyElement, U);
	GetEleOrder(Sub, 0) |= GetEleOrder(Domain, 0);
	GetEleOrder(Sub, 1) |= GetEleOrder(Domain, 2);
	try { CalcPostKeyedTaskFn(Sub, Range); }
	catch (...) { GetBoolElement(Range) = false; }
	ZeroElementFunction(EmptyElement, GetEleOrder(Sub, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(Sub, 1));
	ReleaseElementFunction(EmptyElement, Sub);
	return true;
}
Map CalcPostKeyedIf(&ElementOrderSet, &BoolSet, CalcPostKeyedIfFn);

static bool UIntFromStreamFn(Element& Domain, Element& Range)
{
	std::string S = CalcStreamStr(GetEleOrder(Domain, 0));
	unsigned int V = 0;
	for (char C : S) {
		if (C >= '0' && C <= '9') V = V * 10 + (unsigned int)(C - '0');
	}
	DbgMakeBytesE((const char*)&V, sizeof(unsigned int), Range);
	return true;
}
Map UIntFromStream(&ElementOrderSet, &UIntSet, UIntFromStreamFn);

static bool IntFromStreamFn(Element& Domain, Element& Range)
{
	std::string S = CalcStreamStr(GetEleOrder(Domain, 0));
	// IntSet requires Size == sizeof(int); Math's GetIntElement is
	// (*(int*)KeySpace). Writing a long long (8B) made every value fail
	// IntSetTest, so downstream TwoIntAdd consumed garbage.
	int V = (int)_strtoi64(S.c_str(), nullptr, 10);
	DbgMakeBytesE((const char*)&V, sizeof(V), Range);
	return true;
}
Map IntFromStream(&ElementOrderSet, &NullElementSet, IntFromStreamFn);

static bool DoubleFromStreamFn(Element& Domain, Element& Range)
{
	std::string S = CalcStreamStr(GetEleOrder(Domain, 0));
	double V = atof(S.c_str());
	DbgMakeBytesE((const char*)&V, sizeof(V), Range);
	return true;
}
Map DoubleFromStream(&ElementOrderSet, &NullElementSet, DoubleFromStreamFn);
}

namespace Q_A {
Map CalcUIntStr(&ElementOrderSet, &NullElementSet,
	[](Element& Domain, Element& Range) -> bool {
		unsigned int V = GetEleOrder(Domain, 0).Size == sizeof(unsigned int)
			? GetUIntElement(GetEleOrder(Domain, 0)) : 0;
		char Buf[32];
		snprintf(Buf, sizeof(Buf), "%u", V);
		std::string S = Buf;
		DbgMakeBytesE(S.c_str(), (unsigned int)S.size() + 1, Range);
		return true;
	});
	Map CalcIntStr(&ElementOrderSet, &NullElementSet,
		[](Element& Domain, Element& Range) -> bool {
			// Renderer input fingerprint. Everything upstream funnels through
			// here, so when a report carries a bogus number this line says
			// exactly what shape/value the renderer was handed: a 4-byte
			// "Oper" here means the slot still held a key-name placeholder,
			// while a 14-byte value means an int was read out of a longer
			// structure.
			{
				static std::set<std::string> Seen;
				Element& RE = GetEleOrder(Domain, 0);
				char RB[192]; unsigned int RP = 0;
				RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP,
					"[REND] int sz=%u b=", RE.Size);
				for (unsigned int i = 0; RE.KeySpace != nullptr &&
					i < RE.Size && i < 16 && RP < sizeof(RB) - 8; i++) {
					unsigned char c = (unsigned char)RE.KeySpace[i];
					RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP, "%02X", c);
				}
				std::string RS(RB, RP);
				if (Seen.size() < 64 && Seen.insert(RS).second) {
					RB[RP++] = 10; RB[RP] = 0;
					fputs(RB, stderr); fflush(stderr);
				}
			}
			long long V = GetEleOrder(Domain, 0).Size >= sizeof(long long)
				? GetIntElement(GetEleOrder(Domain, 0)) : 0;
			char Buf[40];
			snprintf(Buf, sizeof(Buf), "%lld", V);
			std::string S = Buf;
			DbgMakeBytesE(S.c_str(), (unsigned int)S.size() + 1, Range);
			return true;
		});

// SEH-guarded single poll for CalcWaitItem: concurrent EES mutation
// during the wait can AV inside ReadEES - degrade to false, never kill daemon.
// Published-value fingerprint. The renderer downstream turns whatever is
// in this slot into the answer string, so when a run reports a bogus
// answer the only useful question is "what shape did the waiter see".
// Print once per (branch,size,first-word) so a run shows every distinct
// shape it encountered without flooding the log.
static void WaitShapeNote(const char* Branch, const char* Src, Element& V)
{
	static std::set<std::string> Seen;
	char B[192]; unsigned int BP = 0;
	BP += (unsigned int)sprintf_s(B + BP, sizeof(B) - BP,
		"[WAIT] %s/%s sz=%u", Branch, Src, V.Size);
	std::string Sig = B;
	BP += (unsigned int)sprintf_s(B + BP, sizeof(B) - BP, " b=");
	unsigned int Lim = V.Size < 16 ? V.Size : 16;
	for (unsigned int i = 0; V.KeySpace != nullptr && i < Lim && BP < sizeof(B) - 8; i++) {
		unsigned char c = (unsigned char)V.KeySpace[i];
		BP += (unsigned int)sprintf_s(B + BP, sizeof(B) - BP, "%02X", c);
	}
	Sig += B + Sig.size();
	if (Seen.size() < 64 && Seen.insert(Sig).second) {
		B[BP++] = 10; B[BP] = 0;
		fputs(B, stderr); fflush(stderr);
	}
}

// Fingerprint helper kept OUTSIDE the SEH frame: __try forbids objects
// that need unwinding (std::string / std::set), and inlining them there
// is a hard C2712 error.
static void WaitNoteOnce(Element& V)
{
	static std::set<std::string> Seen;
	char PB[128]; unsigned int PP = 0;
	PP += (unsigned int)sprintf_s(PB + PP, sizeof(PB) - PP,
		"[WAIT] name sz=%u b=", V.Size);
	for (unsigned int i = 0; i < V.Size && i < 16 && PP < sizeof(PB) - 8; i++) {
		unsigned char c = (unsigned char)V.KeySpace[i];
		PP += (unsigned int)sprintf_s(PB + PP, sizeof(PB) - PP, "%02X", c);
	}
	std::string Sig(PB, PP);
	if (Seen.size() < 32 && Seen.insert(Sig).second) {
		PB[PP++] = 10; PB[PP] = 0;
		fputs(PB, stderr); fflush(stderr);
	}
}

static bool CalcWaitReadGuarded(Element& P3, Element& V)
{
	bool Ok = false;
	__try {
		bool R = ReadElementEnvironmentSearcherFunction(P3, V);
		Ok = R && V.KeySpace != nullptr && V.Size >= sizeof(unsigned int);
		// The value slot of these items is a FIXED 14-byte layout:
		// [4-byte value]["andResult\0"], so requiring exactly 4 bytes never
		// matched and the waiter always burned its full 30s timeout. An
		// unpublished slot has had its bytes overwritten with the key name,
		// whose first four bytes are printable ASCII ("Oper"). A genuine int
		// that large would be ~1.9e9, far outside this pipeline, so printable
		// ASCII in all four bytes reliably means "placeholder, not value".
		if (Ok) {
			for (unsigned int i = 0; i < sizeof(unsigned int); i++) {
				unsigned char c = (unsigned char)V.KeySpace[i];
				if (c < 0x20 || c >= 0x7F) { Ok = true; break; }
				if (i + 1 == sizeof(unsigned int)) Ok = false;
			}
		}
		return Ok;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
		return false;
	}
}

// CalcWaitItem {Engine, ItemKey, TimeoutMs UInt} -> Bool
//   poll {0xFF00,ItemKey} until non-empty (posted task result wait).
static bool CalcWaitItemFn(Element& Domain, Element& Range)
{
	fprintf(stderr, "[MAP] WaitItem enter\n"); fflush(stderr);
	if (NullElementSetTest(Range, NullElementSet)) {
		NewBoolElementFunction(EmptyElement, Range);
	}
	GetBoolElement(Range) = false;
	if (GetEleOrderSize(Domain) < 2) return true;
	Element& Eng = GetEleOrder(Domain, 0);
	if (NullElementSetTest(Eng, NullElementSet)) return true;
	unsigned int TimeoutMs = GetEleOrderSize(Domain) > 2 &&
		GetEleOrder(Domain, 2).Size == sizeof(unsigned int)
		? GetUIntElement(GetEleOrder(Domain, 2)) : 30000;
	if (TimeoutMs > 30000) TimeoutMs = 30000;
	using namespace KRSPollingDrivenZero_Struct;
	Element& EES = GetEleOrder(Eng, KRSPDZ_EES);
	Element CtxSI, U;
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = 0xFF00;
	UIntToSuperIndexFunction(U, CtxSI);
	ReleaseElementFunction(EmptyElement, U);
	Element P3;
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = 3;
	UIntNewElementOrderFunction(U, P3);
	ReleaseElementFunction(EmptyElement, U);
	// Domain[1] 双形态：可打印名字串 -> 按名读 {0xFF00,key} 项；
	// 已绑定的项叶子（.pi Common 按名绑到既有语境项，叶子=项值载体，
	// 探针实证 sz=4 非打印字节）-> 叶子非空即"项已发布"，直读叶子。
	Element& WK = GetEleOrder(Domain, 1);
	bool KeyIsName = false;
	if (WK.KeySpace != nullptr && WK.Size > 0 && WK.Size < 64) {
		KeyIsName = true;
		for (unsigned int i = 0; i < WK.Size; i++) {
			char c = WK.KeySpace[i];
			if (c != 0 && (c < 32 || c >= 127)) { KeyIsName = false; break; }
		}
	}
	GetEleOrder(P3, 0) |= CtxSI;
	GetEleOrder(P3, 1) |= GetEleOrder(Domain, 1);
	GetEleOrder(P3, 2) |= EES;
	unsigned long long Deadline = GetTickCount64() + TimeoutMs;
	unsigned int WaitIdle = 0;
	for (;;) {
		bool Has = false;
		if (KeyIsName) {
			Element V;
			ZeroElementFunction(EmptyElement, V);
			Has = CalcWaitReadGuarded(P3, V);
			if (Has) WaitNoteOnce(V);
			ZeroElementFunction(EmptyElement, V);
		}
		else {
			Element& L = GetEleOrder(Domain, 1);
			Has = L.KeySpace != nullptr && L.Size > 0;
			if (Has) WaitShapeNote("leaf", "leaf", L);
		}
		if (Has) { GetBoolElement(Range) = true; break; }
		if (GetTickCount64() >= Deadline) break;
		// 嵌套泵：等待内驱动一轮沙盒相位，使被
		// 投递的任务（MathUIntInit 等）能被捕获/构建/执行
		// ——纯阻塞等待会把引擎堵死（PD 内联执
		// 行期间业务图不推进），项永远不出现。
		SandboxPhaseSafe(KRSPollingDrivenZeroRecursionReplaceFunction, Eng);
		SandboxPhaseSafe(KRSPollingDrivenZeroReplaceFunction, Eng);
		gDbgLoopDeployQueued.store(false);
		SandboxPhaseSafe(KRSPollingDrivenZeroAllotPDFunction, Eng);
		SandboxPhaseSafe(KRSPollingDrivenZeroRecursionActiveFunction, Eng);
		SandboxPhaseSafe(KRSPollingDrivenZeroRecursionPushBackFunction, Eng);
		// 业务图变体必须与 Recursion* 并列：Recursion* 只动机制图
		// (KRSPDZ_RecursionMap, End~6)，被部署的业务链在 QuestionMap 上
		// 一直停在 QN_TraUntractable，没人把它推进 Pending。嵌套泵缺这两
		// 行时等待中的 PD 一轮轮空转、step 再也回不来（实证：打包树里
		// sandbox.step 180s 不返回，而 [STALL-RAW] stg=25 说明 AllotPD
		// 早已返回，堵住的是这里）。
		SandboxPhaseSafe(KRSPollingDrivenZeroPushBackFunction, Eng);
		SandboxPhaseSafe(KRSPollingDrivenZeroRecursionRecycleFunction, Eng);
		SandboxPhaseSafe(KRSPollingDrivenZeroRecycleFunction, Eng);
		SandboxPhaseSafe(KRSPollingDrivenZeroRecyclePDFunction, Eng);
		// 排空�=97��=A1��=83=A8�=BD=B2�=8D=95�=8E=B7�=AE��=BE��=9a�=BE=85=E6=8D=95=E6=8C=82=E8=B5=B7=E5=AD=98=E5=9C=A8=E4=BD=86
		if (++WaitIdle >= 4) {
			WaitIdle = 0;
			try {
				Element FakeEnv, FU;
				NewUIntElementFunction(EmptyElement, FU);
				GetUIntElement(FU) = 1;
				UIntNewElementOrderFunction(FU, FakeEnv);
				GetEleOrder(FakeEnv, 0) |= EES;
				ReleaseElementFunction(EmptyElement, FU);
				bool Rearm2 = false;
				if (gSandboxStepACM != nullptr && gDbgRoutesEl != nullptr &&
					GetEleOrderSize(*gDbgRoutesEl) > 0 &&
					QuestionFlowExecInFlight(Eng) == 0 &&
					!DbgCatchGenLive(Eng) &&
					(DbgPendingDictHit(FakeEnv, Eng) ||
					 DbgPendingRouteHit(Eng))) {
					Element& R0 = GetEleOrder(*gDbgRoutesEl, 0);
					if (ElementOrderSetTest(R0, ElementOrderSet) &&
						GetEleOrderSize(R0) > 1 &&
						!NullElementSetTest(GetEleOrder(R0, 1), NullElementSet)) {
						SvcRearmDeployFresh(FakeEnv, Eng, *gSandboxStepACM,
							&GetEleOrder(R0, 1), Rearm2);
					}
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(FakeEnv, 0));
				ReleaseElementFunction(EmptyElement, FakeEnv);
			}
			catch (...) {}
		}
		// 让位：释放 QFM 最内层，让投递/退出/其它步进进入；
		// 拆解/退出请求时提前返回，不再烧满超时。
		if (SvcSandboxWaitYield()) break;
	}
	ZeroElementFunction(EmptyElement, GetEleOrder(P3, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(P3, 1));
	ZeroElementFunction(EmptyElement, GetEleOrder(P3, 2));
	ReleaseElementFunction(EmptyElement, P3);
	ReleaseElementFunction(EmptyElement, CtxSI);
	return true;
}
Map CalcWaitItem(&ElementOrderSet, &BoolSet, CalcWaitItemFn);

// ConstantLoginUInt compatible clone (Constant_Base is an exe target, not linkable).
// Domain={ContextSI, Key, Value, EES}; Range=UInt. Registers the key if absent,
// then Puts a deep copy of the value - same semantics as Constant_Base::ConstantLoginPut.
// SEH shell. Run inside the sandbox pump with a Domain carrying a live
// SuperIndex from a .pi leaf; if that leaf is momentarily malformed the
// put walks a bad ContextSI and raises 0xC0000005. Failing one publish
// is recoverable; letting the AV escape aborts the whole sandbox phase
// and the chain parks -- the observed "built but never published".
static bool ConstantLoginUIntFnBody(Element&, Element&);
__declspec(noinline) static bool ConstantLoginUIntFn(Element& Domain, Element& Range)
{
	__try {
		return ConstantLoginUIntFnBody(Domain, Range);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		fprintf(stderr, "[CLU] seh code=0x%08X",
			(unsigned int)GetExceptionCode());
		fputc(10, stderr); fflush(stderr);
		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
			return true;
		}
		return true;
	}
}

static bool ConstantLoginUIntFnBody(Element& Domain, Element& Range)
{
	// Shape gate BEFORE touching the EES. The AV seen in failing runs had
	// dom[0].Size == 2 -- a 2-byte "SuperIndex" is not a valid SI and walking
	// the searcher with it faults. Reporting the malformed domain turns an
	// opaque 0xC0000005 (which aborts the sandbox phase and leaves the
	// producer unpublished) into a clear, attributable failure.
	if (GetEleOrderSize(Domain) < 4 ||
		GetEleOrder(Domain, 0).KeySpace == nullptr ||
		GetEleOrder(Domain, 0).Size != sizeof(unsigned int) ||
		GetEleOrder(Domain, 1).KeySpace == nullptr ||
		GetEleOrder(Domain, 1).Size == 0 ||
		GetEleOrder(Domain, 2).Size != sizeof(unsigned int)) {
		fprintf(stderr, "[CLU] malformed n=%u ctxsz=%u keysz=%u valsz=%u",
			GetEleOrderSize(Domain), (unsigned int)GetEleOrder(Domain, 0).Size,
			(unsigned int)GetEleOrder(Domain, 1).Size,
			(unsigned int)GetEleOrder(Domain, 2).Size);
		fputc(10, stderr); fflush(stderr);
		return false;
	}
	SvcDiagF("[CLU] s1 dom=%u\n\n", GetEleOrderSize(Domain)); fflush(stderr);
	Element& ContextSI = GetEleOrder(Domain, 0);
	Element& Key = GetEleOrder(Domain, 1);
	Element& Value = GetEleOrder(Domain, 2);
	Element& EES = GetEleOrder(Domain, 3);
	SvcDiagF("[CLU] s2 ctxks=%p keyks=%p valks=%p eesks=%p\n\n",
		(void*)ContextSI.KeySpace, (void*)Key.KeySpace,
		(void*)Value.KeySpace, (void*)EES.KeySpace); fflush(stderr);
	Element UIntElement;
	NewUIntElementFunction(EmptyElement, UIntElement);
	Element ParaOrder;
	GetUIntElement(UIntElement) = 3;
	UIntNewElementOrderFunction(UIntElement, ParaOrder);
	GetEleOrder(ParaOrder, 0) |= ContextSI;
	GetEleOrder(ParaOrder, 1) |= Key;
	GetEleOrder(ParaOrder, 2) |= EES;
	Element Probe;
	ZeroElementFunction(EmptyElement, Probe);
	bool Registered = true;
	try { ReadElementEnvironmentSearcherFunction(ParaOrder, Probe); }
	catch (...) { Registered = false; }
	ZeroElementFunction(EmptyElement, Probe);
	SvcDiagF("[CLU] s3 reg=%d\n\n", (int)Registered); fflush(stderr);
	if (!Registered) {
		Element LoginPair;
		NewOrderedPairFunction(EmptyElement, LoginPair);
		GetEleOrder(LoginPair, 0) |= ContextSI;
		GetEleOrder(LoginPair, 1) |= Key;
		LoginElementEnvironmentSearcherFunction(LoginPair, EES);
		ReleaseElementFunction(EmptyElement, LoginPair);
		SortElementEnvironmentSearcherFunction(EmptyElement, EES);
	}
	SvcDiagF("[CLU] s4\n\n", 0); fflush(stderr);
	Element Copy;
	CopyElementFunction(Value, Copy);
	GetEleOrder(ParaOrder, 0) |= ContextSI;
	GetEleOrder(ParaOrder, 1) |= Key;
	GetEleOrder(ParaOrder, 2) &= Copy;
	PutElementEnvironmentSearcherFunction(ParaOrder, EES);
	SvcDiagF("[CLU] s5 done\n\n", 0); fflush(stderr);
	{
		unsigned int One = 1;
		DbgMakeBytesE((const char*)&One, sizeof(unsigned int), Range);
	}
	ReleaseElementFunction(EmptyElement, ParaOrder);
	ReleaseElementFunction(EmptyElement, UIntElement);
	return true;
}
Map ConstantLoginUInt(&ElementOrderSet, &UIntSet, ConstantLoginUIntFn);


}
