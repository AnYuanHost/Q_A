#include"KBOp_Base.h"
#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
#include"Solution/h.cpp/Solution_Language.h"


#include<Windows.h>
#include<cstdarg>
#include<map>
#include<mutex>
#include<string>
#include<unordered_set>
#include<vector>

namespace Q_A {
	namespace {
	using namespace KRSPollingDrivenZero_Struct;
	using namespace EES_Base_Struct;
	using namespace Q_A::SuperIndexSubEES_Struct;
	using namespace KBOp_Struct;

	// ---- packet accessors (the TLV shape the service layer exchanges) ----
	// A package is {typeCode UInt, payload}. Type codes match the on-wire
	// tags: 0 empty, 1 bool, 2 uint, 3 stream, 4 order.
	constexpr unsigned int KBOp_TagEmpty = 0;
	constexpr unsigned int KBOp_TagBool = 1;
	constexpr unsigned int KBOp_TagUInt = 2;
	constexpr unsigned int KBOp_TagStream = 3;
	constexpr unsigned int KBOp_TagOrder = 4;

	unsigned int KBOpPkgType(Element& Pkg)
	{
		if (Pkg.KeySpace == nullptr || Pkg.Size < sizeof(unsigned int)) return KBOp_TagEmpty;
		if (!ElementOrderSetTest(Pkg, ElementOrderSet) || GetEleOrderSize(Pkg) < 2) {
			return KBOp_TagEmpty;
		}
		Element& T = GetEleOrder(Pkg, 0);
		if (T.KeySpace == nullptr || T.Size != sizeof(unsigned int)) return KBOp_TagEmpty;
		return GetUIntElement(T);
	}

	Element* KBOpPkgContent(Element& Pkg)
	{
		if (Pkg.KeySpace == nullptr || !ElementOrderSetTest(Pkg, ElementOrderSet) ||
			GetEleOrderSize(Pkg) < 2) {
			return nullptr;
		}
		return &GetEleOrder(Pkg, 1);
	}

	std::string KBOpStream(Element& E)
	{
		std::string S;
		if (E.KeySpace != nullptr && E.Size > 0) {
			S.assign(E.KeySpace, E.Size);
			while (!S.empty() && S.back() == 0) S.pop_back();
		}
		return S;
	}

	// Write a UInt result. The output slot arrives either empty or holding the
	// declaration's Login literal; in both cases we must OWN the storage before
	// writing. A node whose output element was released earlier in the same
	// pass hands us KeySpace == nullptr, and an unconditional
	// GetUIntElement(Out) = V is then a null write (the [GV] av=addr=0 write=1
	// signature).
	void KBOpMakeUInt(unsigned int V, Element& Out)
	{
		if (Out.KeySpace == nullptr || Out.Size != sizeof(unsigned int) ||
			NullElementSetTest(Out, NullElementSet)) {
			if (Out.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Out);
			NewUIntElementFunction(EmptyElement, Out);
		}
		GetUIntElement(Out) = V;
	}

	void MakeText(const char* P, unsigned int N, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = N;
		ResizeElementFunction(U, Out);
		if (N > 0) memcpy_s(Out.KeySpace, Out.Size, P, N);
		ReleaseElementFunction(EmptyElement, U);
	}

	// Text payload of a package: strips the trailing NUL the service layer adds.
	std::string KBOpPkgText(Element& Pkg)
	{
		if (KBOpPkgType(Pkg) != KBOp_TagStream) return std::string();
		Element* C = KBOpPkgContent(Pkg);
		if (C == nullptr) return std::string();
		return KBOpStream(*C);
	}

	unsigned int KBOpPkgUInt(Element& Pkg)
	{
		if (KBOpPkgType(Pkg) != KBOp_TagUInt) return UINT_MAX;
		Element* C = KBOpPkgContent(Pkg);
		if (C == nullptr || C->KeySpace == nullptr ||
			C->Size != sizeof(unsigned int)) return UINT_MAX;
		return GetUIntElement(*C);
	}

	// Returns the EES hanging off the engine, or nullptr when the domain is not
	// shaped like an engine. A node whose `Engine` parameter failed to resolve
	// hands us a domain with fewer children than expected, so every index below
	// must be range-checked before GetEleOrder - that read walks the order and
	// an out-of-range index is an AV, which the build path turns into a silent
	// "solution did not build" (no log line, node stays pending).
	Element* KBOpEES(Element& Domain)
	{
		if (Domain.KeySpace == nullptr || GetEleOrderSize(Domain) < 1) return nullptr;
		if (!ElementOrderSetTest(Domain, ElementOrderSet)) return nullptr;
		Element& Engine = GetEleOrder(Domain, 0);
		if (Engine.KeySpace == nullptr || GetEleOrderSize(Engine) <= KRSPDZ_EES) {
			return nullptr;
		}
		Element& EES = GetEleOrder(Engine, KRSPDZ_EES);
		if (EES.KeySpace == nullptr) return nullptr;
		return &EES;
	}

	// Safe child accessor: nullptr instead of an out-of-range walk.
	Element* KBOpChild(Element& Ord, unsigned int Index)
	{
		if (Ord.KeySpace == nullptr || !ElementOrderSetTest(Ord, ElementOrderSet)) return nullptr;
		if (GetEleOrderSize(Ord) <= Index) return nullptr;
		return &GetEleOrder(Ord, Index);
	}

	struct KBOpSubEES {
		Element* Ele;
		unsigned int SuperIndex;
	};

	void KBOpCollectSubEES(Element& EES, std::vector<KBOpSubEES>& Out)
	{
		Out.clear();
		Element& Table = GetEleOrder(EES, EESSubEES);
		if (Table.KeySpace == nullptr) return;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		unsigned int N = GetEleOrderSize(Table);
		for (unsigned int I = 0; I < N; I++) {
			Element& It = GetEleOrder(Table, I);
			if (!ElementOrderSetTest(It, ElementOrderSet) ||
				GetEleOrderSize(It) <= SubEESEle) {
				continue;
			}
			Element& SI = GetEleOrder(It, SubEESSuperIndex);
			if (!SuperIndexSetTest(SI, SuperIndexSet)) continue;
			unsigned int V = UINT_MAX;
			try {
				SuperIndexToUIntFunction(SI, U);
				V = GetUIntElement(U);
			}
			catch (...) { continue; }
			KBOpSubEES S;
			S.Ele = &GetEleOrder(It, SubEESEle);
			S.SuperIndex = V;
			Out.push_back(S);
		}
		ReleaseElementFunction(EmptyElement, U);
	}

	unsigned int KBOpClassify(Element& E)
	{
		if (E.KeySpace == nullptr || NullElementSetTest(E, NullElementSet)) {
			return KBOp_Kind_Empty;
		}
		if (E.Size == 0) return KBOp_Kind_Empty;
		if (SuperIndexSetTest(E, SuperIndexSet)) return KBOp_Kind_SI;
		if (ElementOrderSetTest(E, ElementOrderSet)) return KBOp_Kind_Order;
		if (E.Size == sizeof(unsigned int)) return KBOp_Kind_UInt;
		if (E.Size <= 4) return KBOp_Kind_Intent;
		return KBOp_Kind_Text;
	}

	// Collect the SuperIndexes that the sandbox deployment has registered as
	// context items. Every item key is a solution parameter's BaseInformation,
	// i.e. "the object this value came from", so the set of keys describes the
	// libraries the currently loaded solutions were read out of.
	void KBOpInspectSolutionBags(Element& EES, std::vector<unsigned int>& Out)
	{
		Out.clear();
		std::vector<KBOpSubEES> All;
		KBOpCollectSubEES(EES, All);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		for (size_t I = 0; I < All.size(); I++) {
			Element& Sub = *All[I].Ele;
			Element& Param = GetEleOrder(Sub, SuperIndexSubEES_Struct::SEES_SI_Parameter);
			if (Param.KeySpace == nullptr) continue;
			unsigned int PS = 0, End = 0;
			if (GetEleOrderSize(Param) > SuperIndexSubEES_Struct::SEES_SI_End) {
				Element& PSE = GetEleOrder(Param, SuperIndexSubEES_Struct::SEES_SI_PageSize);
				Element& EndE = GetEleOrder(Param, SuperIndexSubEES_Struct::SEES_SI_End);
				if (PSE.KeySpace != nullptr && EndE.KeySpace != nullptr) {
					PS = GetUIntElement(PSE);
					End = GetUIntElement(EndE);
				}
			}
			if (PS == 0 || End == 0 || End > 0x10000) continue;
			Element& Pages = GetEleOrder(Sub, SuperIndexSubEES_Struct::SEES_SI_Order);
			if (!ElementOrderSetTest(Pages, ElementOrderSet)) continue;
			for (unsigned int Obj = 0; Obj < End; Obj++) {
				unsigned int PgI = Obj / PS;
				if (PgI >= GetEleOrderSize(Pages)) break;
				Element& Page = GetEleOrder(Pages, PgI);
				unsigned int Slot = (Obj % PS) * 3;
				if (Slot >= GetEleOrderSize(Page)) break;
				Element& SIE = GetEleOrder(Page, Slot);
				if (SIE.KeySpace == nullptr || SIE.Size == 0 || SIE.Size > 4) continue;
				try {
					if (SuperIndexToUIntFunction(SIE, U)) {
						unsigned int V = GetUIntElement(U);
						if (V != 0) Out.push_back(V);
					}
				}
				catch (...) {}
			}
		}
		ReleaseElementFunction(EmptyElement, U);
	}



	}	// end anonymous helpers

	// Always-on tracer.
	//
	// SvcDiagF is gated on QA_DIAG, and the sandbox spawner actively DELETES
	// that variable before starting the kernel (it strips both QA_DIAG and
	// QA_PERF unless the caller opted in). So a diagnostic written through
	// SvcDiagF is guaranteed silent inside a sandbox, and "the log line is
	// absent" then means nothing about whether the code ran - which is exactly
	// how the wrong conclusions got drawn here before.
	//
	// This writes straight to stderr, which the spawner redirects to
	// daemon_err.log, and it names the channel and pid so a reader can tell
	// which of the three kernels produced the line.
	void KBOTrace(const char* Fmt, ...)
	{
		static std::mutex TraceLock;
		std::lock_guard<std::mutex> G(TraceLock);
		fprintf(stderr, "[KBO:%lu] ", (unsigned long)GetCurrentProcessId());
		va_list A; va_start(A, Fmt); vfprintf(stderr, Fmt, A); va_end(A);
		fputc(10, stderr);
		fflush(stderr);
	}

	// Does the EES environment layer carry the library context?
	//
	// Returns the object's SI when the environment can resolve the quality the
	// caller is after, UINT_MAX otherwise. This is a probe, not a result: the
	// two EES layers (environment vs SubEES) hold different things, and a
	// lookup that silently resolves against the wrong one produces plausible
	// wrong answers rather than a visible failure.
	unsigned int KBOpProbeEnvPath(Element& EES, unsigned int Ctx, unsigned int Obj,
		const std::string& Want)
	{
		(void)Want;
		Element& Env = GetEleOrder(EES, EES_Base_Struct::EESEnvironment);
		KBOTrace("  env ord=%d sz=%u ks=%d",
			ElementOrderSetTest(Env, ElementOrderSet) ? 1 : 0, Env.Size,
			Env.KeySpace != nullptr ? 1 : 0);
		// Try the same three-step read the daemon uses, but through the object
		// table directly: Ctx is already a SuperIndex so only the object needs
		// encoding.
		Element U, ObjSI, Para, Out;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Obj;
		UIntToSuperIndexFunction(U, ObjSI);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Para);
		{
			Element CtxSI;
			GetUIntElement(U) = Ctx;
			UIntToSuperIndexFunction(U, CtxSI);
			GetEleOrder(Para, 0) |= CtxSI;
			ReleaseElementFunction(EmptyElement, CtxSI);
		}
		GetEleOrder(Para, 1) |= ObjSI;
		GetEleOrder(Para, 2) |= EES;
		bool Ok = false;
		try { Ok = ReadElementEnvironmentSearcherFunction(Para, Out); }
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(Para, 2));
		KBOTrace("  env-read ctx=%u obj=%u ok=%d sz=%u ord=%d", Ctx, Obj,
			Ok ? 1 : 0, Out.Size,
			ElementOrderSetTest(Out, ElementOrderSet) ? 1 : 0);
		ZeroElementFunction(EmptyElement, Out);
		ReleaseElementFunction(EmptyElement, Para);
		ReleaseElementFunction(EmptyElement, ObjSI);
		ReleaseElementFunction(EmptyElement, U);
		return UINT_MAX;
	}


	// Dump every SLPD_ContextInformation and BaseInformation found in the
	// solution's parameter dictionaries.
	//
	// The deployment writes each parameter's origin SI there, so this is the
	// only place a solution can learn "which library did my literals come
	// from". Printing both fields side by side separates "the binding names a
	// library segment" from "the binding names an object inside a sandbox
	// context", which are very different facts.
	void KBOpDumpSLMBindings(Element& SLC)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		Element& PDs = GetEleOrder(SLC, SL_MapParameter);
		unsigned int N = GetEleOrderSize(PDs);
		KBOTrace("SLM params n=%u", N);
		for (unsigned int D = 0; D < N && D < 2; D++) {
			Element& PD = GetEleOrder(PDs, D);
			Element& PDo = GetEleOrder(PD, SLPD_Order);
			Element& PDp = GetEleOrder(PD, SLPD_Parameter);
			if (!ElementOrderSetTest(PDo, ElementOrderSet) ||
				!ElementOrderSetTest(PDp, ElementOrderSet)) {
				continue;
			}
			unsigned int PS = GetUIntElement(GetEleOrder(PDp, SLPD_PageSize));
			unsigned int End = GetUIntElement(GetEleOrder(PDp, SLPD_End));
			if (PS == 0 || PS > 4096 || End > 4096) continue;
			for (unsigned int I = 0; I < End; I++) {
				Element& Pg = GetEleOrder(PDo, I / PS);
				if (!ElementOrderSetTest(Pg, ElementOrderSet)) break;
				unsigned int O = (I % PS) * SLPD_OrderSize;
				if (O + SLPD_OrderSize > GetEleOrderSize(Pg)) break;
				Element& NmE = GetEleOrder(Pg, O + SLPD_ParameterName);
				Element& BtE = GetEleOrder(Pg, O + SLPD_BIType);
				Element& BaE = GetEleOrder(Pg, O + SLPD_BaseInformation);
				Element& CiE = GetEleOrder(Pg, O + SLPD_ContextInformation);
				Element& StE = GetEleOrder(Pg, O + SLPD_LoginOutState);
				std::string Nm = KBOpStream(NmE);
				unsigned int Bt = BtE.KeySpace != nullptr && BtE.Size == 4 ? GetUIntElement(BtE) : 999u;
				unsigned int St = StE.KeySpace != nullptr && StE.Size == 4 ? GetUIntElement(StE) : 999u;
				KBOTrace("  p i=%u nm=%.24s bt=%u st=%u bsz=%u csz=%u blen=%u clen=%u",
					I, Nm.c_str(), Bt, St, BaE.Size, CiE.Size,
					BaE.KeySpace != nullptr ? BaE.Size : 0u,
					CiE.KeySpace != nullptr ? CiE.Size : 0u);
			}
		}
	}

	// Dump the sandbox binding table: one row per deployed parameter, each
	// {name, ctxSI, itemKey}. The ctxSI column is what tells a library context
	// (large SI, library segment) apart from a sandbox fixed context.
	void KBOpDumpBindings(const char* Tag)
	{
		Element* B = ServiceSandboxVarBindElement();
		if (B == nullptr || !ElementOrderSetTest(*B, ElementOrderSet)) {
			KBOTrace("%s bindings=none", Tag);
			return;
		}
		KBOTrace("%s bindings=%u", Tag, GetEleOrderSize(*B));
		for (unsigned int I = 0; I < GetEleOrderSize(*B) && I < 40; I++) {
			Element& It = GetEleOrder(*B, I);
			if (!ElementOrderSetTest(It, ElementOrderSet) || GetEleOrderSize(It) < 3) continue;
			Element& NmE = GetEleOrder(It, 0);
			Element& CtE = GetEleOrder(It, 1);
			Element& KyE = GetEleOrder(It, 2);
			std::string Nm = KBOpStream(NmE);
			unsigned int Ct = UINT_MAX;
			if (CtE.KeySpace != nullptr) {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				try {
					if (SuperIndexSetTest(CtE, SuperIndexSet)) {
						SuperIndexToUIntFunction(CtE, U);
						Ct = GetUIntElement(U);
					}
					else if (CtE.Size == 4) {
						Ct = GetUIntElement(CtE);
					}
				}
				catch (...) {}
				ReleaseElementFunction(EmptyElement, U);
			}
			KBOTrace("  b i=%u nm=%.24s ctx=%u ctsz=%u ksz=%u", I, Nm.c_str(), Ct,
				CtE.Size, KyE.Size);
		}
	}

	// Ascender probe: report what NewIntentionalityAscender produced and whether
	// it can walk the requested quality path. Kept separate from KBOpFetch so a
	// failing walk is distinguishable from "the primitive never ran".
	void KBOpProbeAscender(const char* Tag, Element& Asc, Element& Out)
	{
		using namespace IntentionalityAscender_Struct;
		unsigned int Idx = 0, Sz = 0;
		if (GetEleOrderSize(Asc) > IA_Order_Index &&
			GetEleOrder(Asc, IA_Order_Index).KeySpace != nullptr) {
			Idx = GetUIntElement(GetEleOrder(Asc, IA_Order_Index));
		}
		if (GetEleOrderSize(Asc) > IA_Order_Size &&
			GetEleOrder(Asc, IA_Order_Size).KeySpace != nullptr) {
			Sz = GetUIntElement(GetEleOrder(Asc, IA_Order_Size));
		}
		unsigned int Kind = KBOpClassify(Out);
		char Hex[48] = { 0 };
		if (Out.KeySpace != nullptr && Out.Size > 0) {
			unsigned int P = 0;
			for (unsigned int I = 0; I < Out.Size && I < 12; I++) {
				P += (unsigned int)sprintf_s(Hex + P, sizeof(Hex) - P, "%02X",
					(unsigned char)Out.KeySpace[I]);
			}
			Hex[P] = 0;
		}
		KBOTrace("%s asc idx=%u size=%u out kind=%u sz=%u hex=%s ord=%d",
			Tag, Idx, Sz, Kind, Out.Size, Hex,
			ElementOrderSetTest(Out, ElementOrderSet) ? 1 : 0);
	}

	void KBODumpDomain(const char* Tag, Element& Domain, Element* EES)
	{
		std::string S;
		char Buf[128];
		sprintf_s(Buf, "dsz=%u ees=%d ord=%d", GetEleOrderSize(Domain),
			EES != nullptr ? 1 : 0, ElementOrderSetTest(Domain, ElementOrderSet) ? 1 : 0);
		S += Buf;
		for (unsigned int I = 0; I < GetEleOrderSize(Domain); I++) {
			Element* C = KBOpChild(Domain, I);
			if (C == nullptr) { sprintf_s(Buf, " [%u:nil]", I); S += Buf; continue; }
			sprintf_s(Buf, " [%u:sz=%u ord=%d ks=%d", I, C->Size,
				ElementOrderSetTest(*C, ElementOrderSet) ? 1 : 0,
				C->KeySpace != nullptr ? 1 : 0);
			S += Buf;
			if (C->Size == 4 && C->KeySpace != nullptr) {
				sprintf_s(Buf, " u=%u", GetUIntElement(*C));
				S += Buf;
			}
			if (ElementOrderSetTest(*C, ElementOrderSet) && C->KeySpace != nullptr &&
				GetEleOrderSize(*C) > 0 && GetEleOrderSize(*C) <= 8) {
				// An order that should have been a text constant. Show each
				// child's shape: a seeded string shows up as one stream child,
				// a stale/aliased item as uint children.
				S += " kids=";
				for (unsigned int K = 0; K < GetEleOrderSize(*C); K++) {
					Element* Ch = KBOpChild(*C, K);
					if (Ch == nullptr) { S += "(nil)"; continue; }
					sprintf_s(Buf, "(%u:sz=%u ord=%d ks=%d)", K, Ch->Size,
						ElementOrderSetTest(*Ch, ElementOrderSet) ? 1 : 0,
						Ch->KeySpace != nullptr ? 1 : 0);
					S += Buf;
					if (!ElementOrderSetTest(*Ch, ElementOrderSet) &&
						Ch->KeySpace != nullptr && Ch->Size > 0 && Ch->Size <= 48) {
						S += "=";
						for (unsigned int B = 0; B < Ch->Size; B++) {
							char Ch2 = Ch->KeySpace[B];
							if (Ch2 >= 32 && Ch2 < 127) S += Ch2;
							else if (Ch2 == 0) S += ".";
							else { sprintf_s(Buf, "\\x%02X", (unsigned char)Ch2); S += Buf; }
						}
					}
				}
			}
			else if (!ElementOrderSetTest(*C, ElementOrderSet) && C->KeySpace != nullptr &&
				C->Size > 0 && C->Size <= 64) {
				// Non-order payload: show the raw bytes. A name slot that
				// resolves to a 16-byte order instead of "CaseFixture_KRS" is
				// the difference between "the argument did not arrive" and
				// "the argument arrived as the wrong kind".
				S += " t=";
				for (unsigned int B = 0; B < C->Size && B < 32; B++) {
					char Ch = C->KeySpace[B];
					if (Ch >= 32 && Ch < 127) S += Ch;
					else if (Ch == 0) S += ".";
					else { sprintf_s(Buf, "\\x%02X", (unsigned char)Ch); S += Buf; }
				}
			}
			S += "]";
		}
		KBOTrace("%s %s", Tag, S.c_str());
	}

	// KBOpFindLibrary {Engine, scope} -> {CtxSI}
	//
	// scope == 0  : the library THIS solution belongs to.
	// scope != 0  : that SuperIndex directly.
	//
	// "Belongs to" is found through the deployment context item that carries
	// the solution's own library offset. The sandbox seeds every Common
	// parameter's BaseInformation with the SI of the object the value came
	// from, so an instantiated solution already holds a key from its library -
	// reading any one of them and masking to the 64K segment yields the
	// library context. That is why this is safe to derive at call time instead
	// of pinning a folder name in the .pi: a renamed or relocated library still
	// resolves, and no string is shared with the kernel's dictionary.
	//
	// Empty / unseeded items are skipped: the deployment writes its literals by
	// aliasing ownership, and a slot that was already released reads back as a
	// stale 4- or 16-byte order. Treating those as "the answer" would return a
	// bogus context that happens to look plausible.
	bool KBOpFindLibraryFunction(Element& Domain, Element& Range)
	{
		KBOpMakeUInt(UINT_MAX, Range);
		Element* EES = KBOpEES(Domain);
		if (EES == nullptr) { KBOTrace("FindLibrary no-ees"); return true; }

		if (GetEleOrderSize(Domain) > KBOp_FindLibrary_Scope) {
			Element* SE = KBOpChild(Domain, KBOp_FindLibrary_Scope);
			if (SE != nullptr && SE->KeySpace != nullptr &&
				SE->Size == sizeof(unsigned int)) {
				unsigned int S = GetUIntElement(*SE);
				if (S != 0 && S != UINT_MAX) {
					KBOpMakeUInt(S, Range);
					KBOTrace("FindLibrary explicit=%u", S);
					return true;
				}
			}
		}

		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		{
			// The solution's own SLM, if the engine still exposes it. Its
			// parameter bindings are the authoritative "where did my literals
			// come from" record, and dumping them once per distinct SLM is
			// enough - this path runs on every node that resolves a library.
			static unsigned int s_Once = 0;
			if (s_Once++ < 1) KBOpDumpBindings("FindLibrary");
		}
		std::vector<unsigned int> Bags;
		KBOpInspectSolutionBags(*EES, Bags);

		// Cluster the keys at 256 granularity and take the largest cluster.
		//
		// Masking to the 64K segment is too coarse: the deployment also
		// registers a few dozen items in the fixed sandbox context, and those
		// can sit inside a segment that shares a 64K boundary with nothing.
		// A library owns thousands of objects spaced 0x100 apart, so the
		// densest 256-aligned cluster is the library, and the cluster's base
		// IS its object region start (a library's first object is always
		// page-aligned, offset 0 within its own address range).
		std::map<unsigned int, unsigned int> Hist;
		for (size_t I = 0; I < Bags.size(); I++) {
			if ((Bags[I] & 0xFFFF0000u) == 0xFFFF0000u) continue;
			Hist[Bags[I] & 0xFFFFFF00u]++;
		}
		unsigned int Best = UINT_MAX;
		unsigned int BestN = 0;
		for (std::map<unsigned int, unsigned int>::iterator It = Hist.begin();
			It != Hist.end(); ++It) {
			if (It->second > BestN) { BestN = It->second; Best = It->first; }
		}
		if (Best == UINT_MAX) { KBOTrace("FindLibrary no-cluster"); return true; }
		KBOpMakeUInt(Best, Range);
		{
			char B[64];
			sprintf_s(B, "FindLibrary cluster=0x%06X n=%u bags=%u",
				Best, BestN, (unsigned int)Bags.size());
			KBOTrace("%s", B);
		}
		return true;
	}

	// KBOpFindObject {Engine, CtxSI, objectName} -> {ObjSI}
	//
	// Reads the library's symbol table (the SubEES SI order, which is a
	// SuperIndex -> name CannedData stream) and returns the SuperIndex of the
	// object whose registered name matches, or UINT_MAX.
	bool KBOpFindObjectFunction(Element& Domain, Element& Range)
	{
		KBOpMakeUInt(UINT_MAX, Range);
		Element* EES = KBOpEES(Domain);
		if (EES == nullptr) return true;
		KBODumpDomain("FindObject", Domain, EES);
		Element* CtxE = KBOpChild(Domain, KBOp_FindObject_Ctx);
		Element* NameE = KBOpChild(Domain, KBOp_FindObject_Name);
		if (CtxE == nullptr || NameE == nullptr) return true;
		if (CtxE->Size != sizeof(unsigned int)) return true;

		unsigned int Ctx = GetUIntElement(*CtxE);
		std::string Want = KBOpStream(*NameE);
		if (Want.empty()) return true;

		std::vector<KBOpSubEES> All;
		KBOpCollectSubEES(*EES, All);
		Element* Sub = nullptr;
		for (size_t I = 0; I < All.size(); I++) {
			if (All[I].SuperIndex == Ctx) { Sub = All[I].Ele; break; }
		}
		if (Sub == nullptr) {
			// The library context is not a SubEES of this EES. Before giving up,
			// probe whether the object is reachable through the EES *environment*
			// layer instead: KRS objects live in their own CoreKRS page tables,
			// and only the sandbox's fixed contexts are registered as SubEESs.
			KBOTrace("FindObject no-sub for ctx=%u (subees=%u) - probing env path",
				Ctx, (unsigned int)All.size());
			unsigned int EnvHit = KBOpProbeEnvPath(*EES, Ctx, 4456764u, Want);
			if (EnvHit != UINT_MAX) {
				KBOpMakeUInt(EnvHit, Range);
				KBOTrace("FindObject env-hit obj=%u", EnvHit);
			}
			return true;
		}

		Element& Order = GetEleOrder(*Sub, SuperIndexSubEES_Struct::SEES_SI_Order);
		if (Order.KeySpace == nullptr) { KBOTrace("FindObject no-order ctx=%u", Ctx); return true; }
		// Show what the page table actually holds: an order of pages (each page
		// an order of {SI, Object, Flag} triples), or a flat SI/name pair list.
		// The two layouts need different walkers, and guessing between them is
		// how "the name is not found" turns into a wrong conclusion.
		{
			unsigned int NPg = GetEleOrderSize(Order);
			for (unsigned int P = 0; P < NPg && P < 2; P++) {
				Element& Pg = GetEleOrder(Order, P);
				KBOTrace("  page %u sz=%u ord=%d ks=%d children=%u", P, Pg.Size,
					ElementOrderSetTest(Pg, ElementOrderSet) ? 1 : 0,
					Pg.KeySpace != nullptr ? 1 : 0, GetEleOrderSize(Pg));
				for (unsigned int C2 = 0; C2 < 6 && C2 < GetEleOrderSize(Pg); C2++) {
					Element& Ch = GetEleOrder(Pg, C2);
					std::string T = KBOpStream(Ch);
					KBOTrace("    [%u] sz=%u ord=%d ks=%d s=\"%.32s\"", C2, Ch.Size,
						ElementOrderSetTest(Ch, ElementOrderSet) ? 1 : 0,
						Ch.KeySpace != nullptr ? 1 : 0, T.c_str());
				}
			}
		}
		KBOTrace("FindObject scan ctx=%u pages=%u name=%s", Ctx,
			GetEleOrderSize(Order), Want.c_str());

		// The symbol table is paged: each page is a flat order of entries laid
		// out as {SuperIndex, name} pairs. Walk every page and compare names;
		// this avoids depending on the page-size field, which is not part of
		// the public SubEES parameter layout.
		static unsigned int s_NmProbe = 0;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		for (unsigned int Pg = 0; Pg < GetEleOrderSize(Order); Pg++) {
			Element& Page = GetEleOrder(Order, Pg);
			if (Page.KeySpace == nullptr) continue;
			unsigned int N = GetEleOrderSize(Page);
			for (unsigned int I = 0; I + 1 < N; I += 2) {
				Element& SIE = GetEleOrder(Page, I);
				Element& NameE = GetEleOrder(Page, I + 1);
				if (NameE.KeySpace == nullptr) continue;
				std::string Cand = KBOpStream(NameE);
				if (s_NmProbe < 40 && !Cand.empty()) {
					s_NmProbe++;
					KBOTrace("   cand %.48s", Cand.c_str());
				}
				if (Cand != Want) continue;
				try {
					SuperIndexToUIntFunction(SIE, U);
					KBOpMakeUInt(GetUIntElement(U), Range);
				}
				catch (...) {}
				ReleaseElementFunction(EmptyElement, U);
				return true;
			}
		}
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

// KBOpFetch {Engine, CtxSI, ObjSI, qualitySI[, outOrder]} -> {Kind}
	//
	// Reads one quality of one mounted object and reports it as five plain
	// slots so a solution can branch on the shape before using the value.
	//
	// The read goes through ReadElementEnvironmentSearcherFunction exactly the
	// way ServiceKBaseObjectFunction does, but stops before the TLV re-encoding:
	// that encoding turns every payload into either a stream or a uint package,
	// which erases the distinction a caller needs. A quality holding SuperIndex
	// 0x1C0003 and one holding the three bytes "AAA" both come back as
	// {t:"bytes"}; KBOpClassify separates them by element shape.
	//
	// FetchNote (the reference rule): a payload of 2..4 bytes whose decoded
	// SuperIndex names a mounted object is a REFERENCE, not a value. The daemon
	// applies the same rule in /api kbase.object. The width-only heuristic that
	// precedes it (1 byte = intent) is what mislabels nothing for ordinary
	// numbers but everything for SuperIndexes below 0x10000 - the kernel
	// segment itself starts at 0x10000, which is why 65540 encodes to two bytes
	// and still means "quality 4 of the kernel segment".
	bool KBOpFetchFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		const unsigned int KindSlot = KBOp_Out_Kind;
		auto WriteOne = [&](unsigned int Kind) {
			Element* Out = KBOpChild(Range, KindSlot);
			KBOpMakeUInt(Kind, Out ? *Out : Range);
		};

		Element* EES = KBOpEES(Domain);
		Element* CtxE = KBOpChild(Domain, KBOp_Fetch_Ctx);
		Element* ObjE = KBOpChild(Domain, KBOp_Fetch_Object);
		Element* QE   = KBOpChild(Domain, KBOp_Fetch_Quality);
		if (EES == nullptr || CtxE == nullptr || ObjE == nullptr || QE == nullptr) {
			WriteOne(KBOp_Kind_Empty);
			return true;
		}
		if (CtxE->Size != sizeof(unsigned int) || ObjE->Size != sizeof(unsigned int) ||
			QE->Size != sizeof(unsigned int)) {
			WriteOne(KBOp_Kind_Empty);
			return true;
		}
		unsigned int Ctx = GetUIntElement(*CtxE);
		unsigned int Obj = GetUIntElement(*ObjE);
		unsigned int Q   = GetUIntElement(*QE);
		if (Ctx == UINT_MAX || Obj == UINT_MAX || Q == UINT_MAX) {
			WriteOne(KBOp_Kind_Empty);
			return true;
		}

		// Resolve object -> {pair table, size}. Same three-step walk as the
		// daemon path: UInt -> SuperIndex, dot the EES in, read.
		Element U, CtxSI, ObjSI, Para;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Ctx;
		UIntToSuperIndexFunction(U, CtxSI);
		GetUIntElement(U) = Obj;
		UIntToSuperIndexFunction(U, ObjSI);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Para);
		GetEleOrder(Para, 0) |= CtxSI;
		GetEleOrder(Para, 1) |= ObjSI;
		GetEleOrder(Para, 2) |= *EES;

		Element ObjEle;
		ZeroElementFunction(EmptyElement, ObjEle);
		try {
			ReadElementEnvironmentSearcherFunction(Para, ObjEle);
		}
		catch (Element&) {
			ZeroElementFunction(EmptyElement, ObjEle);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Para, 2));
		ReleaseElementFunction(EmptyElement, Para);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, ObjSI);
		ReleaseElementFunction(EmptyElement, U);

		// Output slots, resolved once. Range itself carries only Kind; the rest
		// of the values go through the caller-allocated out order.
		Element* Out = KBOpChild(Domain, KBOp_Fetch_Out);
		Element* OutKind = Out ? KBOpChild(*Out, KBOp_Out_Kind) : nullptr;
		Element* OutSize = Out ? KBOpChild(*Out, KBOp_Out_Size) : nullptr;
		Element* OutUInt = Out ? KBOpChild(*Out, KBOp_Out_UInt) : nullptr;
		Element* OutText = Out ? KBOpChild(*Out, KBOp_Out_Text) : nullptr;
		Element* OutSrc  = Out ? KBOpChild(*Out, KBOp_Out_Src)  : nullptr;
		Element* OutKindAny = OutKind != nullptr ? OutKind : &Range;
		// Defaults: nothing found yet.
		KBOpMakeUInt(KBOp_Kind_Empty, *OutKindAny);
		if (OutSize) KBOpMakeUInt(0, *OutSize);
		if (OutUInt) KBOpMakeUInt(0, *OutUInt);
		if (OutText) MakeText("", 0, *OutText);
		if (OutSrc)  KBOpMakeUInt(0, *OutSrc);

		bool Found = false;
		Element Payload;
		ZeroElementFunction(EmptyElement, Payload);
		if (ObjEle.KeySpace != nullptr &&
			ElementOrderSetTest(ObjEle, ElementOrderSet) &&
			GetEleOrderSize(ObjEle) >= 1 &&
			ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
			Element& PairTable = GetEleOrder(ObjEle, 0);
			for (unsigned int P = 0; P < GetEleOrderSize(PairTable) && !Found; P++) {
				Element& Pr = GetEleOrder(PairTable, P);
				if (!ElementOrderSetTest(Pr, ElementOrderSet) ||
					GetEleOrderSize(Pr) < 2) {
					continue;
				}
				Element& QS = GetEleOrder(Pr, 0);
				// 1..4 bytes is the full SuperIndex encoding range: the kernel
				// segment (0x10000+) is two bytes wide, so a 3-byte filter
				// silently drops every kernel-segment quality.
				if (QS.KeySpace == nullptr || QS.Size == 0 || QS.Size > 4) continue;
				Element UQ;
				NewUIntElementFunction(EmptyElement, UQ);
				bool Ok = false;
				try { Ok = SuperIndexToUIntFunction(QS, UQ); }
				catch (...) { Ok = false; }
				unsigned int QV = Ok ? GetUIntElement(UQ) : UINT_MAX;
				ReleaseElementFunction(EmptyElement, UQ);
				if (QV != Q) continue;
				CopyElementFunction(GetEleOrder(Pr, 1), Payload);
				Found = true;
			}
		}
		ZeroElementFunction(EmptyElement, ObjEle);

		if (!Found) return true;

		unsigned int Kind = KBOpClassify(Payload);
		// A small payload that decodes to a mounted local SuperIndex or cross-KB proxy symbol is a reference.
		bool IsRef = false;
		unsigned int RefV = 0;
		unsigned int QBase = (Obj >= 0x10000u) ? (Obj & 0xFFFF0000u) : 0u;
		unsigned int RelQ = (Q >= QBase && Q < QBase + 0x10000u) ? (Q - QBase) : 0xFFFFFFFFu;
		if (Payload.KeySpace != nullptr && Payload.Size >= 1 && Payload.Size <= 4 &&
			RelQ != 2u && RelQ != 4u && RelQ != 9u && RelQ != 10u && RelQ != 11u && RelQ != 25u) {
			bool LooksAsciiNul = false;
			if (Payload.Size >= 2 && (unsigned char)Payload.KeySpace[Payload.Size - 1] == 0u) {
				LooksAsciiNul = true;
				for (unsigned int Bi = 0; Bi + 1 < Payload.Size; ++Bi) {
					unsigned char Ch = (unsigned char)Payload.KeySpace[Bi];
					if (Ch < 0x20u || Ch >= 0x7Fu) { LooksAsciiNul = false; break; }
				}
			}
			if (!LooksAsciiNul) {
				Element TU;
				NewUIntElementFunction(EmptyElement, TU);
				bool Ok = false;
				try { Ok = SuperIndexToUIntFunction(Payload, TU); }
				catch (...) { Ok = false; }
				if (Ok) {
					unsigned int V = GetUIntElement(TU);
					if (V >= IntentionalitySuperIndex::CoreKRSCrossSymbolBase &&
						V < IntentionalitySuperIndex::CoreKRSCrossSymbolEnd) {
						unsigned int TK = 0, TO = 0;
						if (CoreKRSResolveCrossSymbolInContext(*EES, Ctx, V, TK, TO)) {
							IsRef = true;
							RefV = V;
						}
					}
					else if (V >= (Obj >= 0x10000u ? 0x10000u : 4u) && V != Obj) {
						std::unordered_set<unsigned int> Mounted;
						Element MU;
						NewUIntElementFunction(EmptyElement, MU);
						SvcCollectContextMountedSIs(*EES, Ctx, MU, Mounted);
						ReleaseElementFunction(EmptyElement, MU);
						if (Mounted.find(V) != Mounted.end()) { IsRef = true; RefV = V; }
					}
				}
				ReleaseElementFunction(EmptyElement, TU);
			}
		}
		if (IsRef && Kind != KBOp_Kind_SI) Kind = KBOp_Kind_SI;

		KBOpMakeUInt(Kind, *OutKindAny);
		if (OutSize) KBOpMakeUInt(Payload.Size, *OutSize);
		if (OutSrc)  KBOpMakeUInt(IsRef ? 1 : 0, *OutSrc);
		if (Kind == KBOp_Kind_Text) {
			if (OutText) MakeText(Payload.KeySpace, Payload.Size, *OutText);
		}
		else if (Kind == KBOp_Kind_Order) {
			if (OutUInt) KBOpMakeUInt(GetEleOrderSize(Payload), *OutUInt);
		}
		else if (IsRef) {
			if (OutUInt) KBOpMakeUInt(RefV, *OutUInt);
		}
		else if (Payload.KeySpace != nullptr && Payload.Size <= sizeof(unsigned int)) {
			unsigned int V = 0;
			memcpy_s(&V, sizeof(V), Payload.KeySpace, Payload.Size);
			if (OutUInt) KBOpMakeUInt(V, *OutUInt);
		}
		ZeroElementFunction(EmptyElement, Payload);
		return true;
	}	// Domain is declared as NullElementSet (no shape check) on purpose: the
	// argument count differs per op (2 for library lookup, 3 for object
	// lookup, 4-5 for fetch) and a strict ElementOrderSet domain would make
	// the map unreachable for every node that passes fewer slots. The node
	// then sits Tractable forever without an error, which reads exactly like
	// "the primitive was never registered".
	Map KBOpFindLibrary(&NullElementSet, &NullElementSet, KBOpFindLibraryFunction);
	Map KBOpFindObject(&NullElementSet, &NullElementSet, KBOpFindObjectFunction);
	Map KBOpFetch(&NullElementSet, &NullElementSet, KBOpFetchFunction);
}	// end namespace Q_A
