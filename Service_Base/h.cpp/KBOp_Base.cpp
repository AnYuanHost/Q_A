#include"KBOp_Base.h"
#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"


#include<Windows.h>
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
	}	// end anonymous helpers

	bool KBOpDumpDomain(const char* Tag, Element& Domain, Element* EES)
	{
		FILE* F = nullptr;
		if (fopen_s(&F, "daemon_err.log", "ab") != 0 || F == nullptr) return false;
		fprintf(F, "[KBO] %s dsz=%u ees=%d ord=%d", Tag, GetEleOrderSize(Domain),
			EES != nullptr ? 1 : 0, ElementOrderSetTest(Domain, ElementOrderSet) ? 1 : 0);
		for (unsigned int I = 0; I <= GetEleOrderSize(Domain); I++) {
			Element* C = KBOpChild(Domain, I);
			if (C == nullptr) { fprintf(F, " [%u:nil]", I); continue; }
			fprintf(F, " [%u:sz=%u ord=%d ks=%d", I, C->Size,
				ElementOrderSetTest(*C, ElementOrderSet) ? 1 : 0,
				C->KeySpace != nullptr ? 1 : 0);
			if (C->Size == 4 && C->KeySpace != nullptr) {
				fprintf(F, " u=%u", GetUIntElement(*C));
			}
			fprintf(F, "]");
		}
		fprintf(F, "\n");
		fclose(F);
		return true;
	}

	// KBOpFindLibrary {Engine, folder} -> {CtxSI}
	//
	// The SubEES parameter block of each mounted library carries the folder
	// string the daemon used at mount time ("..\..\KRS\X_KRS"). Matching on a
	// normalised suffix keeps solutions independent of the sandbox root, which
	// differs between the repo tree and the packaged layout.
	bool KBOpFindLibraryFunction(Element& Domain, Element& Range)
	{
		KBOpMakeUInt(UINT_MAX, Range);
		Element* EES = KBOpEES(Domain);
		{
			// A primitive that returns "not found" and a primitive that never
			// ran look identical from the script side, so report the resolved
			// argument shape on every call. Change-only printing would hide the
			// first call, which is the one that matters.
			FILE* F = nullptr;
			if (fopen_s(&F, "daemon_err.log", "ab") == 0 && F) {
				Element* FE = KBOpChild(Domain, KBOp_FindLibrary_Folder);
				std::string W = FE ? KBOpStream(*FE) : std::string("<none>");
				fprintf(F, "[KBO] FindLibrary ees=%d dsz=%u want=%s\n",
					EES != nullptr ? 1 : 0, GetEleOrderSize(Domain), W.c_str());
				fclose(F);
			}
		}
		if (EES == nullptr) return true;

		KBOpDumpDomain("FindLibrary", Domain, EES);
		Element* Folder = KBOpChild(Domain, KBOp_FindLibrary_Folder);
		if (Folder == nullptr) return true;
		std::string Want = KBOpStream(*Folder);
		if (Want.empty()) return true;
		for (size_t I = 0; I < Want.size(); I++) if (Want[I] == '/') Want[I] = '\\';

		std::vector<KBOpSubEES> All;
		KBOpCollectSubEES(*EES, All);
		unsigned int BestCtx = UINT_MAX;
		for (size_t I = 0; I < All.size(); I++) {
			Element& P = GetEleOrder(*All[I].Ele, SuperIndexSubEES_Struct::SEES_SI_Parameter);
			if (P.KeySpace == nullptr) continue;
			for (unsigned int K = 0; K < GetEleOrderSize(P); K++) {
				std::string S = KBOpStream(GetEleOrder(P, K));
				if (S.empty()) continue;
				for (size_t J = 0; J < S.size(); J++) if (S[J] == '/') S[J] = static_cast<char>(0x5C);
				// Accept three spellings, most specific first: the exact folder,
				// a path ending in it, or the bare directory name. Scripts pass
				// the bare name because a .pi literal cannot carry backslashes
				// reliably (the reader treats them as escapes).
				bool Hit = (S == Want);
				if (!Hit && S.size() > Want.size()) {
					size_t Cut = S.size() - Want.size();
					Hit = S.compare(Cut, Want.size(), Want) == 0 &&
						(S[Cut - 1] == static_cast<char>(0x5C));
				}
				if (!Hit) {
					// Bare name: compare the last path component.
					size_t Slash = S.find_last_of(static_cast<char>(0x5C));
					std::string Leaf = Slash == std::string::npos ? S : S.substr(Slash + 1);
					Hit = (Leaf == Want);
				}
				if (Hit) {
					KBOpMakeUInt(All[I].SuperIndex, Range);
					return true;
				}
				(void)BestCtx;
			}
		}
		if (BestCtx != UINT_MAX) KBOpMakeUInt(BestCtx, Range);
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
		{
			FILE* F = nullptr;
			if (fopen_s(&F, "daemon_err.log", "ab") == 0 && F) {
				Element* CE = KBOpChild(Domain, KBOp_FindObject_Ctx);
				Element* NE = KBOpChild(Domain, KBOp_FindObject_Name);
				std::string N = NE ? KBOpStream(*NE) : std::string("<none>");
				fprintf(F, "[KBO] FindObject ees=%d dsz=%u ctxsz=%u ctx=%u name=%s\n",
					EES != nullptr ? 1 : 0, GetEleOrderSize(Domain),
					CE ? CE->Size : 0u,
					(CE && CE->Size == 4) ? GetUIntElement(*CE) : 0u, N.c_str());
				fclose(F);
			}
		}
		if (EES == nullptr) return true;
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
		if (Sub == nullptr) return true;

		Element& Order = GetEleOrder(*Sub, SuperIndexSubEES_Struct::SEES_SI_Order);
		if (Order.KeySpace == nullptr) return true;

		// The symbol table is paged: each page is a flat order of entries laid
		// out as {SuperIndex, name} pairs. Walk every page and compare names;
		// this avoids depending on the page-size field, which is not part of
		// the public SubEES parameter layout.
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
				if (KBOpStream(NameE) != Want) continue;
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
		// A small payload that decodes to a mounted SuperIndex is a reference.
		bool IsRef = false;
		unsigned int RefV = 0;
		if (Payload.KeySpace != nullptr && Payload.Size >= 2 && Payload.Size <= 4) {
			Element TU;
			NewUIntElementFunction(EmptyElement, TU);
			bool Ok = false;
			try { Ok = SuperIndexToUIntFunction(Payload, TU); }
			catch (...) { Ok = false; }
			if (Ok) {
				unsigned int V = GetUIntElement(TU);
				if (V != 0 && V != Obj) {
					// Mounted-set check: the same walk the daemon does. Doing it
					// here keeps `Src` honest for ordinary numbers, which must
					// NOT be reported as references.
					std::unordered_set<unsigned int> Mounted;
					Element MU;
					NewUIntElementFunction(EmptyElement, MU);
					SvcCollectMountedSIs(*EES, MU, Mounted);
					ReleaseElementFunction(EmptyElement, MU);
					if (Mounted.find(V) != Mounted.end()) { IsRef = true; RefV = V; }
				}
			}
			ReleaseElementFunction(EmptyElement, TU);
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
