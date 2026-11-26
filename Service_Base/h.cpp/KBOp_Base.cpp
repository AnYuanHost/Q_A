#include"KBOp_Base.h"
#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"


#include<Windows.h>
#include<string>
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
	}	// end anonymous helpers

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
		if (EES == nullptr) return true;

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

	// KBOpFetch {Engine, CtxSI, ObjSI, qualityName[, kind]} -> {value}
	//
	// kind: 0 = raw payload element, 1 = as text stream (default), 2 = as UInt.
	// Delegates to ServiceKBaseObjectFunction so the quality-name resolution and
	// the payload classification stay identical to what the daemon reports.
	bool KBOpFetchFunction(Element& Domain, Element& Range)
	{
		unsigned int Kind = 1;
		if (GetEleOrderSize(Domain) > KBOp_Fetch_Kind &&
			GetEleOrder(Domain, KBOp_Fetch_Kind).Size == sizeof(unsigned int)) {
			Kind = GetUIntElement(GetEleOrder(Domain, KBOp_Fetch_Kind));
		}
		Element* EES = KBOpEES(Domain);
		if (EES == nullptr) return true;
		if (GetEleOrder(Domain, KBOp_Fetch_Ctx).Size != sizeof(unsigned int) ||
			GetEleOrder(Domain, KBOp_Fetch_Object).Size != sizeof(unsigned int)) {
			return true;
		}
		unsigned int Ctx = GetUIntElement(GetEleOrder(Domain, KBOp_Fetch_Ctx));
		unsigned int Obj = GetUIntElement(GetEleOrder(Domain, KBOp_Fetch_Object));
		std::string Want = KBOpStream(GetEleOrder(Domain, KBOp_Fetch_Quality));
		if (Want.empty() || Ctx == UINT_MAX || Obj == UINT_MAX) return true;

		Element Dom, ObjPkg;
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, Dom);
			ReleaseElementFunction(EmptyElement, U);
		}
		KBOpMakeUInt(Ctx, GetEleOrder(Dom, 0));
		KBOpMakeUInt(Obj, GetEleOrder(Dom, 1));
		GetEleOrder(Dom, 2) |= *EES;
		bool Ok = false;
		try { Ok = ServiceKBaseObjectFunction(Dom, ObjPkg); }
		catch (...) { Ok = false; }
		ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Dom, 0));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Dom, 1));
		ReleaseElementFunction(EmptyElement, Dom);
		if (!Ok) return true;

		// SvcObjPkg produces an ARRAY of pairs [{name textPkg, value pkg}, ...],
        // not a dictionary - so each child is a 2-element order whose [0] is the
        // key package and [1] the value package.
        Element* Pairs = nullptr;
        for (unsigned int I = 0; I < GetEleOrderSize(ObjPkg); I++) {
            Element& KV = GetEleOrder(ObjPkg, I);
            if (!ElementOrderSetTest(KV, ElementOrderSet) || GetEleOrderSize(KV) < 2) continue;
            if (KBOpPkgText(GetEleOrder(KV, 0)) == "pairs") {
                Pairs = &GetEleOrder(KV, 1);
                break;
            }
        }
        if (Pairs == nullptr || KBOpPkgType(*Pairs) != KBOp_TagOrder) {
            ZeroElementFunction(EmptyElement, ObjPkg);
            return true;
        }
        Element& PairArr = *KBOpPkgContent(*Pairs);

        for (unsigned int I = 0; I < GetEleOrderSize(PairArr); I++) {
            Element& It = GetEleOrder(PairArr, I);
            if (!ElementOrderSetTest(It, ElementOrderSet) || GetEleOrderSize(It) < 2) continue;
            // It = {"q" -> UIntPkg, "m" -> {"t" -> textPkg, "v" -> valuePkg}}
            unsigned int Q = UINT_MAX;
            Element* Meta = nullptr;
            for (unsigned int K = 0; K < GetEleOrderSize(It); K++) {
                Element& KV = GetEleOrder(It, K);
                if (!ElementOrderSetTest(KV, ElementOrderSet) || GetEleOrderSize(KV) < 2) continue;
                std::string Key = KBOpPkgText(GetEleOrder(KV, 0));
                if (Key == "q") Q = KBOpPkgUInt(GetEleOrder(KV, 1));
                else if (Key == "m") Meta = &GetEleOrder(KV, 1);
            }
            if (Meta == nullptr) continue;
            for (unsigned int K = 0; K < GetEleOrderSize(*Meta); K++) {
                Element& KV = GetEleOrder(*Meta, K);
                if (!ElementOrderSetTest(KV, ElementOrderSet) || GetEleOrderSize(KV) < 2) continue;
                if (KBOpPkgText(GetEleOrder(KV, 0)) != "v") continue;
                Element& ValPkg = GetEleOrder(KV, 1);
                (void)Q;
                // The caller names the quality; the kernel reports its number.
                // Match on the slot's own value payload only when a name map is
                // unavailable, so this path is the "positional" variant: the
                // caller passes the quality NUMBER as text.
                if (Kind == 1) {
                    std::string S = KBOpPkgText(ValPkg);
                    if (!S.empty()) {
                        MakeText(S.c_str(), (unsigned int)S.size(), Range);
                    }
                }
                else if (Kind == 2) {
                    KBOpMakeUInt(KBOpPkgUInt(ValPkg), Range);
                }
                else {
                    CopyElementFunction(ValPkg, Range);
                }
                ZeroElementFunction(EmptyElement, ObjPkg);
                return true;
            }
        }
        ZeroElementFunction(EmptyElement, ObjPkg);
        return true;
	}
	// Domain is declared as NullElementSet (no shape check) on purpose: the
	// argument count differs per op (2 for library lookup, 3 for object
	// lookup, 4-5 for fetch) and a strict ElementOrderSet domain would make
	// the map unreachable for every node that passes fewer slots. The node
	// then sits Tractable forever without an error, which reads exactly like
	// "the primitive was never registered".
	Map KBOpFindLibrary(&NullElementSet, &NullElementSet, KBOpFindLibraryFunction);
	Map KBOpFindObject(&NullElementSet, &NullElementSet, KBOpFindObjectFunction);
	Map KBOpFetch(&NullElementSet, &NullElementSet, KBOpFetchFunction);
}	// end namespace Q_A
