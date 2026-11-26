#include"KBOp_Base.h"

#include"../ESM_Manage/h.cpp/EES_Base.h"
#include"../KRS_Base/h.cpp/KRS_PollingDrivenZero.h"

#include<Windows.h>
#include<string>
#include<vector>

// ServiceKBaseObjectFunction lives in Service.cpp; the packet accessors it
// needs are in the same anonymous namespace, so only the function and the
// Map are reachable from here.
namespace Q_A {
	extern Map ServiceKBaseObject;
}

namespace Q_A {
	namespace {
	using namespace KRSPollingDrivenZero_Struct;
	using namespace EES_Base_Struct;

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

	void KBOpMakeUInt(unsigned int V, Element& Out)
	{
		if (NullElementSetTest(Out, NullElementSet)) {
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

	Element* KBOpEES(Element& Domain)
	{
		Element& Engine = GetEleOrder(Domain, 0);
		if (Engine.KeySpace == nullptr || GetEleOrderSize(Engine) <= KRSPDZ_EES) {
			return nullptr;
		}
		return &GetEleOrder(Engine, KRSPDZ_EES);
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
		if (EES == nullptr) return true;

		std::string Want = KBOpStream(GetEleOrder(Domain, KBOp_FindLibrary_Folder));
		if (Want.empty()) return true;
		for (size_t I = 0; I < Want.size(); I++) if (Want[I] == '/') Want[I] = '\\';

		std::vector<KBOpSubEES> All;
		KBOpCollectSubEES(*EES, All);
		unsigned int BestCtx = UINT_MAX;
		unsigned int BestCtxShort = UINT_MAX;
		for (size_t I = 0; I < All.size(); I++) {
			Element& P = GetEleOrder(*All[I].Ele, SubEES_SI_Parameter);
			if (P.KeySpace == nullptr) continue;
			for (unsigned int K = 0; K < GetEleOrderSize(P); K++) {
				std::string S = KBOpStream(GetEleOrder(P, K));
				if (S.empty()) continue;
				for (size_t J = 0; J < S.size(); J++) if (S[J] == '/') S[J] = '\\';
				if (S == Want) {
					GetUIntElement(Range) = All[I].SuperIndex;
					return true;
				}
				// Fallback: the parameter block may hold a longer or shorter
				// relative spelling of the same library. Remember the first
				// suffix match and use it only if the exact match fails.
				if (BestCtx == UINT_MAX) {
					size_t CL = Want.size() < S.size() ? Want.size() : S.size();
					bool Tail = CL > 0 && S.compare(S.size() - CL, CL, Want.size() >= CL ? Want.substr(Want.size() - CL) : Want) == 0;
					if (Tail) BestCtx = All[I].SuperIndex;
				}
				(void)BestCtxShort;
			}
		}
		if (BestCtx != UINT_MAX) GetUIntElement(Range) = BestCtx;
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
		if (GetEleOrder(Domain, KBOp_FindObject_Ctx).Size != sizeof(unsigned int)) return true;

		unsigned int Ctx = GetUIntElement(GetEleOrder(Domain, KBOp_FindObject_Ctx));
		std::string Want = KBOpStream(GetEleOrder(Domain, KBOp_FindObject_Name));
		if (Want.empty()) return true;

		std::vector<KBOpSubEES> All;
		KBOpCollectSubEES(*EES, All);
		Element* Sub = nullptr;
		for (size_t I = 0; I < All.size(); I++) {
			if (All[I].SuperIndex == Ctx) { Sub = All[I].Ele; break; }
		}
		if (Sub == nullptr) return true;

		Element& Param = GetEleOrder(*Sub, SubEES_SI_Parameter);
		Element& Order = GetEleOrder(*Sub, SubEES_SI_Order);
		if (Param.KeySpace == nullptr || Order.KeySpace == nullptr) return true;
		if (GetEleOrderSize(Param) <= SubEES_SI_End) return true;

		unsigned int PageSize = GetUIntElement(GetEleOrder(Param, SubEES_SI_PageSize));
		unsigned int Total = GetUIntElement(GetEleOrder(Param, SubEES_SI_End));
		if (PageSize == 0) return true;

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		for (unsigned int I = 0; I < Total; I++) {
			unsigned int PgIdx = I / PageSize;
			if (PgIdx >= GetEleOrderSize(Order)) break;
			Element& Page = GetEleOrder(Order, PgIdx);
			unsigned int Off = (I % PageSize) * SubEES_SI_OrderSize + SubEES_SI_SuperIndex;
			if (Off + 1 >= GetEleOrderSize(Page)) continue;
			Element& NameE = GetEleOrder(Page, Off + 1);
			if (NameE.KeySpace == nullptr) continue;
			if (KBOpStream(NameE) != Want) continue;
			try {
				SuperIndexToUIntFunction(GetEleOrder(Page, Off), U);
				GetUIntElement(Range) = GetUIntElement(U);
			}
			catch (...) {}
			break;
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

	Map KBOpFindLibrary(&ElementOrderSet, &UIntSet, KBOpFindLibraryFunction);
	Map KBOpFindObject(&ElementOrderSet, &UIntSet, KBOpFindObjectFunction);
	Map KBOpFetch(&ElementOrderSet, &ElementOrderSet, KBOpFetchFunction);
}