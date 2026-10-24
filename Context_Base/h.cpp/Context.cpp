#include"Context.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"Solution/h.cpp/Solution_Language.h"

namespace Q_A {
	using namespace EES_Base_Struct;

	namespace {
		// 探测语境 SI 是否已在 EES 注册（遍历 EES[EESSubEES] 比对
		// SubEESSuperIndex 槽）。返回命中项下标，未注册返回 UINT_MAX。
		unsigned int ContextProbeSubEES(Element& ContextSI, Element& EES)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			GetEleOrder(ParaPair, 0) |= ContextSI;
			unsigned int Count = GetEleOrderSize(GetEleOrder(EES, EESSubEES));
			unsigned int midI;
			for (midI = 0; midI < Count; midI++) {
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(
					GetEleOrder(EES, EESSubEES), midI), SubEESSuperIndex);
				ElementEqualFunction(ParaPair, BoolElement);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
				if (GetBoolElement(BoolElement)) {
					break;
				}
			}

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, BoolElement);

			return midI == Count ? UINT_MAX : midI;
		}

		// 构造 SuperIndexSubEES 检索器并按登录项 {SI, Ele, MapSet} 直登 EES。
		// SI 已预留三槽项（Apply 路径）或未登记（固定语境路径）均可——
		// LoginSubEESEES 对空 Ele 槽填充、对未知 SI 追加。
		void ContextLoginSubEES(Element& ContextSI, Element& EES)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element SubEESParameter;
			NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubEESParameter);
			Element SubEESElement;
			NewSuperIndexSubEESFunction(SubEESParameter, SubEESElement);
			ReleaseElementFunction(EmptyElement, SubEESParameter);

			Element LoginOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, LoginOrder);
			GetEleOrder(LoginOrder, SubEESSuperIndex) |= ContextSI;
			GetEleOrder(LoginOrder, SubEESEle) &= SubEESElement;
			LoginSuperIndexSubEESMapSetFunction(EmptyElement,
				GetEleOrder(LoginOrder, SubEESMap));
			LoginSubEESEESFunction(LoginOrder, EES);

			ZeroElementFunction(EmptyElement, GetEleOrder(LoginOrder, SubEESSuperIndex));
			ReleaseElementFunction(EmptyElement, LoginOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// 解出源中的 SLCD：SMRP（2槽,[1]为3槽SMPP）→ [1][语境槽]；
		// SMPP（3槽）→ [语境槽]；其余按 SLCD 本体直用（只读视图）。
		// SMPP 语境槽=1（SMRP_ParameterPackage→SMPP_Context），与
		// Bootstrap SolutionMatch.h 布局一致——本库不依赖 Bootstrap，
		// 槽序变化时须同步。
		constexpr unsigned int ContextSMPPContext = 1;
		constexpr unsigned int ContextSMPPPackage = 1;
		Element& ContextSourceDictionaries(Element& Source)
		{
			// Structural discrimination (no Bootstrap dependency):
			//   SMRP {AddressOrder, SMPP}  → SMPP[Context]
			//   SMPP {Dict, Context, N}    → [Context] when SLCD
			//   SLCD                        → itself
			//   anything else (SLM/BEPD)    → null view, skip
			static Element NullView;
			if (GetEleOrderSize(Source) < 2) {
				return SolutionLanguageContextDictionariesTest(
					Source, SolutionLanguageContextDictionaries)
					? Source : NullView;
			}
			Element& Pkg = GetEleOrder(Source, ContextSMPPPackage);
			if (GetEleOrderSize(Source) == 2 &&
				GetEleOrderSize(Pkg) == 3 &&
				SolutionLanguageContextDictionariesTest(GetEleOrder(
					Pkg, ContextSMPPContext),
					SolutionLanguageContextDictionaries)) {
				return GetEleOrder(Pkg, ContextSMPPContext);
			}
			if (GetEleOrderSize(Source) == 3 &&
				SolutionLanguageContextDictionariesTest(GetEleOrder(
					Source, ContextSMPPContext),
					SolutionLanguageContextDictionaries)) {
				return GetEleOrder(Source, ContextSMPPContext);
			}
			if (SolutionLanguageContextDictionariesTest(
				Source, SolutionLanguageContextDictionaries)) {
				return Source;
			}
			return NullView;
		}
	}

	// ===== A. 语境（SubEES）生命周期 =====

	bool ContextApplyFunction(Element& Domain, Element& Range)
	{
		// Domain 即总元素环境检索器本体；Range 输出新语境 SI。
		ApplySubEESSuperIndexFunction(Domain, Range);
		ContextLoginSubEES(Range, Domain);
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextApply(&ElementEnvironmentSearcher, &NullElementSet, ContextApplyFunction); }

	bool ContextEnsureFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;

		Element& ContextSI = GetEleOrder(Domain, 0);
		Element& EES = GetEleOrder(Domain, 1);

		if (ContextProbeSubEES(ContextSI, EES) != UINT_MAX) {
			GetBoolElement(Range) = true;
			return true;
		}

		ContextLoginSubEES(ContextSI, EES);
		GetBoolElement(Range) = true;
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextEnsure(&ElementOrderSet, &BoolSet, ContextEnsureFunction); }

	bool ContextLogoutFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);

		Element SubEESElement;
		ZeroElementFunction(EmptyElement, SubEESElement);
		try {
			LogoutSubEESEESFunction(ParaPair, SubEESElement);
		}
		catch (Element&) {
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		ReleaseElementFunction(EmptyElement, ParaPair);

		if (NullElementSetTest(SubEESElement, NullElementSet)) {
			return true;
		}

		// Logout 移交检索器本体——按专用释放函数释放（含内部分页结构）。
		ReleaseSuperIndexSubEESFunction(EmptyElement, SubEESElement);
		GetBoolElement(Range) = true;
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextLogout(&ElementOrderSet, &BoolSet, ContextLogoutFunction); }

	// ===== B. 语境信息（SLCD）管理与分配 =====

	bool ContextSelectFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
		SelectSolutionLanguageContextDictionariesFunction(ParaPair, Address);
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

		if (GetUIntElement(Address) != UINT_MAX) {
			Element View;
			ZeroElementFunction(EmptyElement, View);
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
			ReadSolutionLanguageContextDictionariesFunction(ParaPair, View);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

			if (!NullElementSetTest(View, NullElementSet)) {
				CopyElementFunction(View, Range);
			}
			ZeroElementFunction(EmptyElement, View);
		}

		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, Address);
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextSelect(&ElementOrderSet, &NullElementSet, ContextSelectFunction); }

	bool ContextAssignFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
		SelectSolutionLanguageContextDictionariesFunction(ParaPair, Address);
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

		if (GetUIntElement(Address) != UINT_MAX) {
			GetEleOrder(ParaPair, 0) |= Address;
			Element Copy;
			CopyElementFunction(GetEleOrder(Domain, 2), Copy);
			GetEleOrder(ParaPair, 1) &= Copy;
			PutSolutionLanguageContextDictionariesFunction(ParaPair, GetEleOrder(Domain, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			GetBoolElement(Range) = true;
		}

		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, Address);
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextAssign(&ElementOrderSet, &BoolSet, ContextAssignFunction); }

	bool ContextAssignUnsetFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		Element& Dictionaries = GetEleOrder(Domain, 0);
		Element& ContextSI = GetEleOrder(Domain, 1);

		unsigned int PageSize = GetUIntElement(GetEleOrder(
			GetEleOrder(Dictionaries, SLCD_Parameter), SLCD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(
			GetEleOrder(Dictionaries, SLCD_Parameter), SLCD_End));

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Index;
		NewUIntElementFunction(EmptyElement, Index);

		for (unsigned int midI = 0; midI < End; midI++) {
			Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
				Dictionaries, SLCD_Order), midI / PageSize),
				(midI % PageSize) * SLCD_OrderSize + SLCD_SuperIndex);
			if (!NullElementSetTest(Slot, NullElementSet)) {
				continue;
			}

			GetUIntElement(Index) = midI;
			GetEleOrder(ParaPair, 0) |= Index;
			Element Copy;
			CopyElementFunction(ContextSI, Copy);
			GetEleOrder(ParaPair, 1) &= Copy;
			PutSolutionLanguageContextDictionariesFunction(ParaPair, Dictionaries);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			GetUIntElement(Range)++;
		}

		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, Index);
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextAssignUnset(&ElementOrderSet, &UIntSet, ContextAssignUnsetFunction); }

	bool ContextInheritFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 0;

		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet) ||
			NullElementSetTest(GetEleOrder(Domain, 1), NullElementSet)) {
			return true;
		}

		Element& Source = ContextSourceDictionaries(GetEleOrder(Domain, 0));
		Element& Dictionaries = GetEleOrder(Domain, 1);

		if (NullElementSetTest(Source, NullElementSet)) {
			return true;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(
			GetEleOrder(Dictionaries, SLCD_Parameter), SLCD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(
			GetEleOrder(Dictionaries, SLCD_Parameter), SLCD_End));

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element Index;
		NewUIntElementFunction(EmptyElement, Index);

		for (unsigned int midI = 0; midI < End; midI++) {
			Element& Entry = GetEleOrder(GetEleOrder(
				Dictionaries, SLCD_Order), midI / PageSize);
			unsigned int Offset = (midI % PageSize) * SLCD_OrderSize;
			if (!NullElementSetTest(GetEleOrder(Entry,
				Offset + SLCD_SuperIndex), NullElementSet)) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Entry, Offset + SLCD_Information);
			GetEleOrder(ParaPair, 1) |= Source;
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, Address);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

			if (GetUIntElement(Address) == UINT_MAX) {
				continue;
			}

			Element View;
			ZeroElementFunction(EmptyElement, View);
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= Source;
			ReadSolutionLanguageContextDictionariesFunction(ParaPair, View);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));

			if (NullElementSetTest(View, NullElementSet)) {
				continue;
			}

			GetUIntElement(Index) = midI;
			GetEleOrder(ParaPair, 0) |= Index;
			Element Copy;
			CopyElementFunction(View, Copy);
			ZeroElementFunction(EmptyElement, View);
			GetEleOrder(ParaPair, 1) &= Copy;
			PutSolutionLanguageContextDictionariesFunction(ParaPair, Dictionaries);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			GetUIntElement(Range)++;
		}

		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, Address);
		ReleaseElementFunction(EmptyElement, Index);
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextInherit(&ElementOrderSet, &UIntSet, ContextInheritFunction); }

	bool ContextNewFunction(Element& Domain, Element& Range)
	{
		NewSolutionLanguageContextDictionariesFunction(EmptyElement, Range);
		return true;
	}

extern "C" { __declspec(dllexport) Q_A::Map ContextNew(&NullElementSet, &SolutionLanguageContextDictionaries, ContextNewFunction); }
}
