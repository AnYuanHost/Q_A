#include"Solution_Language.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Solution/h.cpp/All_Solution.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Language/h.cpp/All_Language.h"
#include"Math/h.cpp/All_Math.h"
#include"Intentionality/h.cpp/All_Intentionality.h"

#include<iostream>
#include<vector>
#include<string>
#include<cstdlib>
#include<atomic>

namespace Q_A {

	static bool SL_DiagOn()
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

	using namespace Serial_Parallel_State;

	bool FstreamSolutionLanguageTestFunction(Element& Domain, Element& Range)
	{
		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageMapTestFunction(Domain, Range);

		if (!GetBoolElement(Range)) {
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageMapTestFunction(Domain, Range);

		return true;
	}

	Map FstreamSolutionLanguageTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageTestFunction);

	bool FstreamSolutionLanguageJumpSpaceFunction(Element& Domain, Element& Range)
	{
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		bool WhileState;

		char FstreamIn;

		WhileState = true;

		while (WhileState) {
			FstreamSolutionLanguageEOFTestFunction(Range, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetBoolElement(BoolElement) = false;
				return true;
			}

			FstreamIn = GetFstreamElement(Range).peek();

			switch (FstreamIn) {
			case '\n':
			case ' ':
			case '\t':
			case '\r':
				FstreamIn = GetFstreamElement(Range).get();
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map FstreamSolutionLanguageJumpSpace(&NullElementSet, &FstreamSet, FstreamSolutionLanguageJumpSpaceFunction);

	bool FstreamSolutionLanguageEOFTestFunction(Element& Domain, Element& Range)
	{
		if (GetFstreamElement(Domain).peek() == EOF) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map FstreamSolutionLanguageEOFTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageEOFTestFunction);

	bool FstreamSolutionLanguageMapTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == EOF) {
			GetBoolElement(Range) = false;
			return true;
		}

		switch (InChar) {
		case '{':
			if (SL_DiagOn()) std::cout << "{\n";

			break;
		default:
			GetBoolElement(Range) = false;
			return true;
		}

		InChar = GetFstreamElement(Domain).get();

		bool WhileState = true;

		while (WhileState) {

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {
				GetBoolElement(Range) = false;
				return true;
			}

			FstreamSolutionLanguageMapEndTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {
				GetBoolElement(Range) = true;
				break;
			}

			FstreamSolutionLanguageSerialParallelTestFunction(Domain, Range);

			if (GetBoolElement(Range) == Serial_State) {
				FstreamSolutionLanguageSerialTestFunction(Domain, Range);
			}
			else {
				GetFstreamElement(Domain).get();

				FstreamSolutionLanguageParallelTestFunction(Domain, Range);
			}

			if (GetBoolElement(Range) == false) {
				GetBoolElement(Range) = false;
			}
			else {
				GetBoolElement(Range) = true;
			}
		}

		return true;
	}

	Map FstreamSolutionLanguageMapTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageMapTestFunction);

	bool FstreamSolutionLanguageMapEndTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == '}') {
			if (SL_DiagOn()) std::cout << "}\n";

			InChar = GetFstreamElement(Domain).get();
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map FstreamSolutionLanguageMapEndTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageMapEndTestFunction);

	bool FstreamSolutionLanguageSerialParallelTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == '[') {
			if (SL_DiagOn()) std::cout << "[\n";

			GetBoolElement(Range) = Parallel_State;
		}
		else {
			GetBoolElement(Range) = Serial_State;
		}

		return true;
	}

	Map FstreamSolutionLanguageSerialParallelTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageSerialParallelTestFunction);

	bool FstreamSolutionLanguageRecursionInformationTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == '(') {
			if (SL_DiagOn()) std::cout << "(\n";

			InChar = GetFstreamElement(Domain).get();

			bool WhileState = true;

			while (WhileState) {
				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, Range);

				if (GetBoolElement(Range)) {
					GetBoolElement(Range) = true;

					return true;
				}

				InChar = GetFstreamElement(Domain).peek();

				if (InChar == '(') {
					FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);

					if (GetBoolElement(Range) == false) {
						GetBoolElement(Range) = false;
						return true;
					}
				}
				else if (InChar == ')') {
					if (SL_DiagOn()) std::cout << ")\n";

					InChar = GetFstreamElement(Domain).get();
					GetBoolElement(Range) = true;
					return true;
				}
				else {
					Element StringElement;
					NewStringFunction(EmptyElement, StringElement);

					GetFstreamElement(Domain) >> GetStringElement(StringElement);

					ReleaseStringFunction(EmptyElement, StringElement);
				}
			}
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map FstreamSolutionLanguageRecursionInformationTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageRecursionInformationTestFunction);

	bool FstreamSolutionLanguageInformationTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == '(') {
			FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);
		}
		else {
			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			ReleaseStringFunction(EmptyElement, StringElement);
		}

		return true;
	}

	Map FstreamSolutionLanguageInformationTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageInformationTestFunction);

	namespace Node_State_Stream {
		const char* NE_Tractable_Name = "Tractable";
		const char* NE_Pending_Name = "Pending";
		const char* NE_Untractable_Name = "Untractable";
		const char* NE_TraUntractable_Name = "TraUntractable";
	}
	
	bool FstreamSolutionLanguageNodeStateTestFunction(Element& Domain, Element& Range)
	{
		using namespace Node_State_Stream;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		GetFstreamElement(Domain) >> GetStringElement(StringElement);

		if (GetStringElement(StringElement) == NE_Tractable_Name) {
			GetBoolElement(Range) = true;
		}
		else if (GetStringElement(StringElement) == NE_Pending_Name) {
			GetBoolElement(Range) = true;
		}
		else if (GetStringElement(StringElement) == NE_Untractable_Name) {
			GetBoolElement(Range) = true;
		}
		else if (GetStringElement(StringElement) == NE_TraUntractable_Name) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamSolutionLanguageNodeStateTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageNodeStateTestFunction);

	bool FstreamSolutionLanguageSerialTestFunction(Element& Domain, Element& Range)
	{
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		GetFstreamElement(Domain) >> GetStringElement(StringElement);

		ReleaseStringFunction(EmptyElement, StringElement);

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageInformationTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageInformationTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageNodeStateTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
		}
		else {
			GetBoolElement(Range) = true;
		}

		return true;
	}

	Map FstreamSolutionLanguageSerialTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageSerialTestFunction);

	bool FstreamSolutionLanguageParallelTestFunction(Element& Domain, Element& Range)
	{
		bool WhileState = true;

		bool ParallelState = true;

		bool ParallelEndState = false;

		while (WhileState) {
			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, Range);

			if (GetBoolElement(Range) == true) {
				GetBoolElement(Range) = false;
				return false;
			}

			FstreamSolutionLanguageParallelEndTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {

				GetFstreamElement(Domain).get();

				WhileState = false;
				break;
			}

			FstreamSolutionLanguageSerialParallelTestFunction(Domain, Range);

			if (GetBoolElement(Range) == Serial_State) {
				ParallelEndState = false;

				FstreamSolutionLanguageSerialTestFunction(Domain, Range);
			}
			else {
				if (ParallelState) {
					GetBoolElement(Range) = false;
					return true;
				}

				ParallelEndState = true;

				FstreamSolutionLanguageParallelTestFunction(Domain, Range);
			}

			ParallelState = false;

			if (GetBoolElement(Range) == false) {
				GetBoolElement(Range) = false;
				WhileState = false;
				break;
			}
			else {
				GetBoolElement(Range) = true;
			}
		}

		if (ParallelState) {
			GetBoolElement(Range) = false;
			return false;
		}

		return false;
	}

	Map FstreamSolutionLanguageParallelTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageParallelTestFunction);

	bool FstreamSolutionLanguageParallelEndTestFunction(Element& Domain, Element& Range)
	{
		char InChar;
		
		InChar = GetFstreamElement(Domain).peek();

		if (InChar == ']') {
			if (SL_DiagOn()) std::cout << "]\n";

			InChar = GetFstreamElement(Domain).get();
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map FstreamSolutionLanguageParallelEndTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageParallelEndTestFunction);

	bool SolutionLanguageNodeOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  SLNO_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLNO_Parameter),  SLNO_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLNO_Parameter),  SLNO_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLNO_Parameter),  SLNO_ExpandSize), UIntSet)) {
						return true;
					}
				}
			}
		}

		return false;
	}

	Set SolutionLanguageNodeOrder(EmptyElement, SolutionLanguageNodeOrderTest);

	bool NewSolutionLanguageNodeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLNO_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_ExpandSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_ExpandSize)) = 2;

		// 页数组必须预建，且容量要覆盖"扩容判据成立之前"的整个区间。
		//
		// 崩溃机理（实测）：扩容只在 End % PageSize == 0 时判定，也就是每
		// PageSize 个节点才检查一次。若预建 2 页（= 2*16 = 32 槽）而判据放
		// 在 End/PageSize >= 页数，则 End=32 才会扩到 3 页；但 End=32 之前
		// 每一步都要写 Order[End/16][End%16]，End=32 正好落在第 2 页边界——
		// 写的是下一页的第 0 槽，而那一页此时还不存在 → 空 KeySpace 解引用
		// → 进程内 SEH → ws.sol.compile 整体 compile_failed，且不带任何
		// 阶段名（异常出在 Map 内部，宿主 catch(...) 拿不到线索）。
		// 现象就是"32 个节点通过、33 个失败"，与节点形态完全无关。
		//
		// 修法：一次性预建足够宽的页数组（PRESET_PAGES 页），让常见规模的方案
		// 永远走不到扩容分支；同时把扩容判据收紧为 >=（见 Login...），
		// 使超过预建容量的超大方案仍能继续线性扩容。
		{
			const unsigned int PresetPages = 64;	// 64 * 16 = 1024 个节点
			Element NewOrder;
			GetUIntElement(UIntElement) = PresetPages;
			UIntNewElementOrderFunction(UIntElement, NewOrder);
			GetUIntElement(UIntElement) = 16;
			for (unsigned int pi = 0; pi < PresetPages; pi++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  pi));
			}
			GetEleOrder(Range,  SLNO_Order) &= NewOrder;
		}

		return true;
	}

	Map NewSolutionLanguageNodeOrder(&NullElementSet, &NullElementSet, NewSolutionLanguageNodeOrderFunction);

	bool LoginSolutionLanguageNodeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End));
		
		if (End % PageSize == 0 &&
			End / PageSize >= GetEleOrderSize(GetEleOrder(Domain,  SLNO_Order))) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_ExpandSize));

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element NewOrder;

			unsigned int midI;
			unsigned int AimLength;

			AimLength = GetEleOrderSize(GetEleOrder(Domain,  SLNO_Order)) + ExpandSize;
			GetUIntElement(UIntElement) = AimLength;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int OldPages = GetEleOrderSize(GetEleOrder(Domain,  SLNO_Order));
			for (midI = 0; midI < OldPages; midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Domain,  SLNO_Order),  midI);
			}

			// 只新建新增的那几页：对**已有页**再调一次
			// UIntNewElementOrderFunction 会把整页重置，已写入的节点全丢
			// （扩容时机恰好落在页边界上，重置的正是刚写满的整页）。
			GetUIntElement(UIntElement) = PageSize;
			for (midI = OldPages; midI < AimLength; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain,  SLNO_Order));
			GetEleOrder(Domain,  SLNO_Order) &= NewOrder;
		}
		else if (End / PageSize >= GetEleOrderSize(GetEleOrder(Domain,  SLNO_Order))) {
			// 兜底：End 已经越过已有页（PageSize 被改小、或页数组被别处重建过）。
			// 直接把页补齐，绝不能让下面那句写到不存在的页上——那是一次
			// 空指针解引用，表现为整个 ws.sol.compile 静默失败。
			Element NewOrder, UIntEl;
			NewUIntElementFunction(EmptyElement, UIntEl);
			unsigned int OldPages = GetEleOrderSize(GetEleOrder(Domain,  SLNO_Order));
			unsigned int Need = End / PageSize + 1;
			GetUIntElement(UIntEl) = Need;
			UIntNewElementOrderFunction(UIntEl, NewOrder);
			unsigned int midI;
			for (midI = 0; midI < OldPages; midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Domain,  SLNO_Order),  midI);
			}
			GetUIntElement(UIntEl) = PageSize;
			for (midI = OldPages; midI < Need; midI++) {
				UIntNewElementOrderFunction(UIntEl, GetEleOrder(NewOrder,  midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain,  SLNO_Order));
			GetEleOrder(Domain,  SLNO_Order) &= NewOrder;
			ReleaseElementFunction(EmptyElement, UIntEl);
		}

		NewQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLNO_Order),  End / PageSize),  End % PageSize));
		
		GetUIntElement(Range) = End;

		GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End))++;

		return true;
	}

	Map LoginSolutionLanguageNodeOrder(&SolutionLanguageNodeOrder, &UIntSet, LoginSolutionLanguageNodeOrderFunction);

	bool ReadSolutionLanguageNodeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLNO_Parameter),  SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLNO_Parameter),  SLNO_PageSize));

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= End) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLNO_Order),  Address / PageSize),  Address % PageSize);

		return true;
	}

	Map ReadSolutionLanguageNodeOrder(&OrderedPairSet, &NullElementSet, ReadSolutionLanguageNodeOrderFunction);

	bool ReleaseSolutionLanguageNodeOrderFunction(Element& Doamin, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			ReleaseQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLNO_Order),  midI / PageSize),  midI % PageSize));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  SLNO_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Order),  midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLNO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_ExpandSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLNO_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageNodeOrder(&NullElementSet, &SolutionLanguageNodeOrder, ReleaseSolutionLanguageNodeOrderFunction);

	bool SolutionLanguageParameterDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  SLPD_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele,  SLPD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele,  SLPD_Parameter)) == 3) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLPD_Parameter),  SLPD_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLPD_Parameter),  SLPD_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLPD_Parameter),  SLPD_ExpandSize), UIntSet)) {
							return true;
						}

					}
				}
			}
		}

		return false;
	}

	Set SolutionLanguageParameterDictionaries(EmptyElement, SolutionLanguageParameterDictionariesTest);

	bool NewSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLPD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_ExpandSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_ExpandSize)) = 2;

		// ★ 页数组必须在这里就建好（初始 0 页，首个 Login 在页边界上扩容）。
		//
		// `LoginSolutionLanguageParameterDictionariesFunction` 的扩容条件是
		// `Address / PageSize == GetEleOrderSize(Range, SLPD_Order)`。若
		// `SLPD_Order` 保持 `{Size=0, KeySpace=nullptr}`，`GetEleOrderSize`
		// 恒为 0，而 Address 从 0 开始 —— `0 == 0` 只在 Address=0 时成立，
		// 于是只有第一行能扩出页，之后每写一行都落在不存在的页上。
		// 后果：参数行从未被建成，工厂一个参数都绑定不上。
		//
		// 与 `NewSolutionLanguageNodeOrderFunction` 同样是"先给若干页、
		// 让常规规模永远走不到扩容分支"。
		{
			Element PageOrder;
			GetUIntElement(UIntElement) = 2;	// 2 * 16 = 32 行预建
			UIntNewElementOrderFunction(UIntElement, PageOrder);
			GetUIntElement(UIntElement) = 16 * SLPD_OrderSize;
			for (unsigned int pi = 0; pi < GetEleOrderSize(PageOrder); pi++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(PageOrder, pi));
			}
			GetEleOrder(Range, SLPD_Order) &= PageOrder;
		}

		return true;
	}

	Map NewSolutionLanguageParameterDictionaries(&NullElementSet, &NullElementSet, NewSolutionLanguageParameterDictionariesFunction);

	bool LoginSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		// 归档反序列化路径（`DataConstructSolutionLanguageParameterDictionaries`）
		// 传入的是一个**还没建好的**字典：`SLPD_Parameter` 尚未分配。直接读
		// `GetEleOrder(...SLPD_Parameter...SLPD_End)` 就是对空指针解引用
		//（实测 daemon 在引擎准备阶段 AV 退出，栈顶正是本函数）。
		// 先把 `SLPD_Parameter` 补齐成合法形状再继续。
		{
			Element& PD = GetEleOrder(Range, SLPD_Parameter);
			if (PD.KeySpace == nullptr || GetEleOrderSize(PD) < 3) {
				Element UIntFix;
				NewUIntElementFunction(EmptyElement, UIntFix);
				GetUIntElement(UIntFix) = 3;
				UIntNewElementOrderFunction(UIntFix, PD);
				ReleaseElementFunction(EmptyElement, UIntFix);
				NewUIntElementFunction(EmptyElement, GetEleOrder(PD, SLPD_PageSize));
				NewUIntElementFunction(EmptyElement, GetEleOrder(PD, SLPD_End));
				NewUIntElementFunction(EmptyElement, GetEleOrder(PD, SLPD_ExpandSize));
				GetUIntElement(GetEleOrder(PD, SLPD_PageSize)) = 16;
				GetUIntElement(GetEleOrder(PD, SLPD_End)) = 0;
				GetUIntElement(GetEleOrder(PD, SLPD_ExpandSize)) = 2;
			}
			// 页数组同样可能在反序列化后为空：扩张判据依赖
			// `GetEleOrderSize(Range, SLPD_Order)`，为 0 时只有 Address==0
			// 能扩出页，之后每行都落在不存在的页上。
			if (GetEleOrderSize(GetEleOrder(Range, SLPD_Order)) == 0) {
				Element PageOrder;
				Element UIntPages;
				NewUIntElementFunction(EmptyElement, UIntPages);
				GetUIntElement(UIntPages) = 2;
				UIntNewElementOrderFunction(UIntPages, PageOrder);
				GetUIntElement(UIntPages) = 16 * SLPD_OrderSize;
				for (unsigned int pi = 0; pi < GetEleOrderSize(PageOrder); pi++) {
					UIntNewElementOrderFunction(UIntPages, GetEleOrder(PageOrder, pi));
				}
				ReleaseElementFunction(EmptyElement, UIntPages);
				GetEleOrder(Range, SLPD_Order) &= PageOrder;
			}
		}

		unsigned int Address = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		// PageSize 是页容量，绝不能为 0（否则 `Address % PageSize` 直接除零）。
		// 归档反序列化可能把该槽留成 `{Size=0, KeySpace=非空}` 的残骸，
		// `GetUIntElement` 于是读到 0 —— 实测 daemon 在引擎准备阶段 AV 退出。
		if (PageSize == 0) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize)) = 16;
			PageSize = 16;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= Range;
		SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			return true;
		}

		if ((Address % PageSize) == 0 && (Address / PageSize == GetEleOrderSize(GetEleOrder(Range,  SLPD_Order)))) {
			Element NewOrder;
			GetUIntElement(UIntElement) = Address / PageSize + GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_ExpandSize));
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI, midJ;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  SLPD_Order)); midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI);
			}

			GetUIntElement(UIntElement) = PageSize * SLPD_OrderSize;
			for (midI; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLPD_Order));
			GetEleOrder(Range,  SLPD_Order) &= NewOrder;
		}

		// ★ 参数名必须写进行的 `SLPD_ParameterName` **子槽**，不能写进行本身。
		//
		// `GetEleOrder(Page, (Address % PageSize) * SLPD_OrderSize)` 给出的是
		// **整行**（一个 `SLPD_OrderSize` 槽的序）。旧实现把 `Domain`（参数名
		// 流）直接拷到整行上，于是整行被替换成 `{Size = 名字长度, KeySpace = 名字
		// 缓冲}` —— 行不再是序，行内所有槽（名字/类型/语境/首地址）全部丢失。
		// 实测指纹：[CPD] row0 sz=4 n=0 namesz=0，工厂因此拿不到任何参数行、
		// 一个叶子都绑不上。
		{
			Element& TargetRow = GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order),
				Address / PageSize), (Address % PageSize) * SLPD_OrderSize);
			// 行槽可能还没被实化成合法行（扩容/反序列化后是空元素，
			// 或残留 `{Size=0, KeySpace=非空}` 的残骸）。先建满
			// `SLPD_OrderSize` 个槽，`GetEleOrder(TargetRow, 0)` 才有意义。
			if (TargetRow.KeySpace == nullptr || GetEleOrderSize(TargetRow) < SLPD_OrderSize) {
				Element RowShape;
				GetUIntElement(UIntElement) = SLPD_OrderSize;
				UIntNewElementOrderFunction(UIntElement, RowShape);
				ReleaseElementFunction(EmptyElement, TargetRow);
				TargetRow &= RowShape;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(TargetRow, SLPD_ParameterName));
			CopyElementFunction(Domain, GetEleOrder(TargetRow, SLPD_ParameterName));
					// 类型/登录态槽都必须是合法的 UInt：调用方随后会直接
					// `GetUIntElement` 读它们，空槽即空指针解引用。
					if (GetEleOrder(TargetRow, SLPD_BIType).KeySpace == nullptr) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(TargetRow, SLPD_BIType));
					}
					if (GetEleOrder(TargetRow, SLPD_LoginOutState).KeySpace == nullptr) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(TargetRow, SLPD_LoginOutState));
					}
		}


		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End))++;

		SortSolutionLanguageParameterDictionariesFunction(EmptyElement, Range);

		return true;
	}
	
	Map LoginSolutionLanguageParameterDictionaries(&StreamSet, &SolutionLanguageParameterDictionaries, LoginSolutionLanguageParameterDictionariesFunction);

	bool SelectSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End));
		unsigned int midAddress;

		GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
		while (1) {
			if (Start >= End) {
				break;
			}

			midAddress = (Start + End) >> 1;

			GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain,  1),  SLPD_Order),  midAddress / PageSize), (midAddress % PageSize) * SLPD_OrderSize), SLPD_ParameterName);

			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midAddress;
				return true;
			}

			StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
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

	Map SelectSolutionLanguageParameterDictionaries(&OrderedPairSet, &UIntSet, SelectSolutionLanguageParameterDictionariesFunction);

	bool ReadBITypeSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_BIType));

		return true;
	}

	Map ReadBITypeSolutionLanguageParameterDictionaries(&OrderedPairSet, &UIntSet, ReadBITypeSolutionLanguageParameterDictionariesFunction);

	bool PutBITypeSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_BIType))
			= GetUIntElement(GetEleOrder(Domain,  1));

		return true;
	}

	Map PutBITypeSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutBITypeSolutionLanguageParameterDictionariesFunction);

	bool ReadBaseInformationSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_BaseInformation);

		return true;
	}

	Map ReadBaseInformationSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, ReadBaseInformationSolutionLanguageParameterDictionariesFunction);

	bool GetBaseInformationSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_BaseInformation);

		return true;
	}

	Map GetBaseInformationSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, GetBaseInformationSolutionLanguageParameterDictionariesFunction);

	bool PutBaseInformationSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		// 写入前先按"页内偏移 + 子槽 2"定位；旧写法把整槽地址算成
		// (Address%PageSize)*7+2，但 &= 会整体替换该子元素——正确做法是
		// 停在"第几行"上再取 BaseInformation 子槽，否则整行被名字流覆盖。
		Element& Page = GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize);
		Element& Row = GetEleOrder(Page,  (Address % PageSize) * SLPD_OrderSize);
		if (GetEleOrder(Row,  SLPD_BaseInformation).KeySpace != GetEleOrder(Domain,  1).KeySpace) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Row,  SLPD_BaseInformation));
		}
		GetEleOrder(Row,  SLPD_BaseInformation) &= GetEleOrder(Domain,  1);

		return true;
	}

	Map PutBaseInformationSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutBaseInformationSolutionLanguageParameterDictionariesFunction);

	bool ReadStateSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_LoginOutState));

		return true;
	}

	Map ReadStateSolutionLanguageParameterDictionaries(&OrderedPairSet, &UIntSet, ReadStateSolutionLanguageParameterDictionariesFunction);

	bool PutStateSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_LoginOutState))
			= GetUIntElement(GetEleOrder(Domain,  1));

		return true;
	}

	Map PutStateSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutStateSolutionLanguageParameterDictionariesFunction);

	bool ReadContextSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_ContextInformation);

		return true;
	}

	Map ReadContextSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, ReadContextSolutionLanguageParameterDictionariesFunction);

	bool GetContextSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain,  1),  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_ContextInformation);

		return true;
	}

	Map GetContextSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, GetContextSolutionLanguageParameterDictionariesFunction);

	bool PutContextSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), ((Address % PageSize) * SLPD_OrderSize)), SLPD_ContextInformation)
			&= GetEleOrder(Domain,  1);

		return true;
	}

	Map PutContextSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutContextSolutionLanguageParameterDictionariesFunction);

	bool ReadSolutionLanguageParameterDictionariesInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_Information);

		return true;
	}

	Map ReadSolutionLanguageParameterDictionariesInformation(&OrderedPairSet, &NullElementSet, ReadSolutionLanguageParameterDictionariesInformationFunction);

	bool GetSolutionLanguageParameterDictionariesInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLPD_Parameter),  SLPD_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  1),  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_Information);

		return true;
	}

	Map GetSolutionLanguageParameterDictionariesInformation(&OrderedPairSet, &NullElementSet, GetSolutionLanguageParameterDictionariesInformationFunction);

	bool PutSolutionLanguageParameterDictionariesInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_Information) &= GetEleOrder(Domain,  1);

		return true;
	}

	Map PutSolutionLanguageParameterDictionariesInformation(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutSolutionLanguageParameterDictionariesInformationFunction);

	bool SortSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));

		if (End == 0) {
			return true;
		}

		bool SwapState;
		bool SwapTest;

		unsigned int midI, midJ;
		for (midI = 1; midI < End; midI++) {
			SwapState = true;
			for (midJ = End - 1; midJ >= midI; midJ--) {
				SwapTest = false;
				GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midJ / PageSize), (midJ % PageSize) * SLPD_OrderSize), SLPD_ParameterName);
				GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLPD_OrderSize), SLPD_ParameterName);
				StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SwapTest = true;
				}
				else {
					ElementEqualFunction(ParaPair, BoolElement);

					if (GetBoolElement(BoolElement)) {
						GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midJ / PageSize), ((midJ % PageSize) * SLPD_OrderSize)), SLPD_ContextInformation);
						GetEleOrder(ParaPair,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  (midJ - 1) / PageSize), (((midJ - 1) % PageSize) * SLPD_OrderSize)), SLPD_ContextInformation);
					
						StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							SwapTest = true;
						}
					}
				}
				if (SwapTest) {
					SwapState = false;
					// ★ 必须交换**整行全部 `SLPD_OrderSize` 个槽**。
					//
					// 旧实现硬编码只交换 +0..+4 五个槽，而一行有 7 个槽
					//（`SLPD_Information` = 5、`SLPD_FirstAddress` = 6 从未移动）。
					// 排完序的行于是是"前五个交换过、尾巴留在上一行位置"的
					// 缝合体，第 5/6 槽挂到了别的参数名下。
					Element& RowA = GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), (midJ % PageSize) * SLPD_OrderSize);
					Element& RowB = GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLPD_OrderSize);
					for (unsigned int SlotI = 0; SlotI < SLPD_OrderSize; SlotI++) {
						SwapElementFunction(GetEleOrder(RowA, SlotI), GetEleOrder(RowB, SlotI));
					}
				}
			}

			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortSolutionLanguageParameterDictionaries(&NullElementSet, &SolutionLanguageParameterDictionaries, SortSolutionLanguageParameterDictionariesFunction);

	bool RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain,  0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain,  0),  1).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain,  2),  0) |= GetEleOrder(GetEleOrder(Domain,  0),  1);
				GetEleOrder(GetEleOrder(Domain,  2),  1) |= GetEleOrder(Domain,  1);
				ElementEqualFunction(GetEleOrder(Domain,  2), GetEleOrder(Domain,  3));

				return true;
			}
		}
		else {
			Element ParaOrder;
			GetUIntElement(GetEleOrder(Domain,  4)) = 5;
			UIntNewElementOrderFunction(GetEleOrder(Domain,  4), ParaOrder);

			GetUIntElement(GetEleOrder(Domain,  5))++;

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain,  0)); midI++) {
				((unsigned int*)Range.KeySpace)[GetUIntElement(GetEleOrder(Domain,  5)) - 1] = midI;

				GetEleOrder(ParaOrder,  0) |= GetEleOrder(GetEleOrder(Domain,  0),  midI);
				GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
				GetEleOrder(ParaOrder,  2) |= GetEleOrder(Domain,  2);
				GetEleOrder(ParaOrder,  3) |= GetEleOrder(Domain,  3);
				GetEleOrder(ParaOrder,  4) |= GetEleOrder(Domain,  4);
				GetEleOrder(ParaOrder,  5) |= GetEleOrder(Domain,  5);
				RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(ParaOrder, Range);

				if (GetBoolElement(GetEleOrder(Domain,  3))) {
					break;
				}
			}

			if (midI == GetEleOrderSize(GetEleOrder(Domain,  0))) {
				((unsigned int*)Range.KeySpace)[GetUIntElement(GetEleOrder(Domain,  5)) - 1] = UINT_MAX;
				GetUIntElement(GetEleOrder(Domain,  5))--;
			}
		}

		return true;
	}

	Map RecursionSolutionLanguageParameterDictionariesCalculateFirstAddress(&ElementOrderSet, &UniversalSet, RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction);

	bool SolutionLanguageParameterDictionariesCalculateFirstAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace QuestionNode_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		GetUIntElement(UIntElement) = End;

		unsigned int NodeEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End));
		unsigned int NodePageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_PageSize));

		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLPD_FirstAddress));

		Element UIntArray;
		GetUIntElement(UIntElement) = sizeof(unsigned int) * 64;
		ResizeElementFunction(UIntElement, UIntArray);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element Depth;
		NewUIntElementFunction(EmptyElement, Depth);

		unsigned int midI, midJ, midK;

		GetBoolElement(BoolElement) = false;

		for (midI = 0; midI < End; midI++) {
			for (midK = 0; midK < NodeEnd; midK++) {
				for (midJ = 0; midJ < 64; midJ++) {
					((unsigned int*)UIntArray.KeySpace)[midJ] = UINT_MAX;
				}

				GetUIntElement(Depth) = 0;

				GetEleOrder(ParaOrder,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain,  SLNO_Order),  midK / NodePageSize),  midK % NodePageSize),  DomainTree);
				GetEleOrder(ParaOrder,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_Information);
				GetEleOrder(ParaOrder,  2) |= ParaPair;
				GetEleOrder(ParaOrder,  3) |= BoolElement;
				GetEleOrder(ParaOrder,  4) |= UIntElement;
				GetEleOrder(ParaOrder,  5) |= Depth;
				RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(ParaOrder, UIntArray);

				if (GetUIntElement(Depth) != 0) {
					GetUIntElement(UIntElement) = (GetUIntElement(Depth) + 1) * sizeof(unsigned int);
				if (SL_DiagOn()) {
					Element& NmE2 = GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName);
					char Nm2[40] = { 0 };
					if (NmE2.KeySpace != nullptr && NmE2.Size > 0) {
						unsigned int L2 = NmE2.Size - 1 < 39 ? NmE2.Size - 1 : 39;
						memcpy(Nm2, NmE2.KeySpace, L2);
					}
					fprintf(stderr, "[FADDR] p=%s node=%u tree=%u depth=%u path=",
						Nm2, midK, midK * 2, GetUIntElement(Depth));
					for (unsigned int DJ = 0; DJ < GetUIntElement(Depth); DJ++) {
						fprintf(stderr, "%u,", ((unsigned int*)UIntArray.KeySpace)[DJ]);
					}
					fprintf(stderr, "\n");
					fflush(stderr);
				}
					GetUIntElement(UIntElement) = (GetUIntElement(Depth) + 1) * sizeof(unsigned int);
					ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SLPD_FirstAddress),  midI));

					((unsigned int*)GetEleOrder(GetEleOrder(Range,  SLPD_FirstAddress),  midI).KeySpace)[0] = midK * 2;

					for (midJ = 0; midJ < GetUIntElement(Depth); midJ++) {
						((unsigned int*)GetEleOrder(GetEleOrder(Range,  SLPD_FirstAddress),  midI).KeySpace)[midJ + 1] =
							((unsigned int*)UIntArray.KeySpace)[midJ];
					}

					break;
				}
				else {
					GetUIntElement(Depth) = 0;

					GetEleOrder(ParaOrder,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain,  SLNO_Order),  midK / NodePageSize),  midK % NodePageSize),  RangeTree);
					GetEleOrder(ParaOrder,  1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_Information);
					GetEleOrder(ParaOrder,  2) |= ParaPair;
					GetEleOrder(ParaOrder,  3) |= BoolElement;
					GetEleOrder(ParaOrder,  4) |= UIntElement;
					GetEleOrder(ParaOrder,  5) |= Depth;
					RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(ParaOrder, UIntArray);

					if (GetUIntElement(Depth) != 0) {
						GetUIntElement(UIntElement) = (GetUIntElement(Depth) + 1) * sizeof(unsigned int);
						ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SLPD_FirstAddress),  midI));

						((unsigned int*)GetEleOrder(GetEleOrder(Range,  SLPD_FirstAddress),  midI).KeySpace)[0] = midK * 2 + 1;

						for (midJ = 0; midJ < GetUIntElement(Depth); midJ++) {
							((unsigned int*)GetEleOrder(GetEleOrder(Range,  SLPD_FirstAddress),  midI).KeySpace)[midJ + 1] =
								((unsigned int*)UIntArray.KeySpace)[midJ];
						}

						break;
					}
				}
			}
		}

		return true;
	}

	Map SolutionLanguageParameterDictionariesCalculateFirstAddress(&SolutionLanguageNodeOrder, &SolutionLanguageParameterDictionaries, SolutionLanguageParameterDictionariesCalculateFirstAddressFunction);

	bool DataConstructSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		Element StreamElement;

		unsigned int End = *(unsigned int*)Domain.KeySpace;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));

		unsigned int UIntTest = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));

		unsigned int midI, Address;

		GetUIntElement(Offset) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder,  0) |= Domain;
			GetEleOrder(ParaOrder,  1) |= Offset;
			StreamReadElementFunction(ParaOrder, StreamElement);

			LoginSolutionLanguageParameterDictionariesFunction(StreamElement, Range);

			GetEleOrder(ParaOrder,  0) |= StreamElement;
			GetEleOrder(ParaOrder,  1) |= Range;
			SelectSolutionLanguageParameterDictionariesFunction(ParaOrder, UIntElement);

			Address = GetUIntElement(UIntElement);

			GetUIntElement(Offset) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_ParameterName).Size;

			GetEleOrder(ParaOrder,  0) |= Domain;
			GetEleOrder(ParaOrder,  1) |= Offset;
			StreamGetElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_BaseInformation));

			GetUIntElement(Offset) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_BaseInformation).Size;

			GetEleOrder(ParaOrder,  0) |= Domain;
			GetEleOrder(ParaOrder,  1) |= Offset;
			StreamGetElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_ContextInformation));

			GetUIntElement(Offset) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_ContextInformation).Size;

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_LoginOutState));

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range,  SLPD_Order),  Address / PageSize), (Address % PageSize) * SLPD_OrderSize), SLPD_LoginOutState)) =
				*(unsigned int*)(Domain.KeySpace + GetUIntElement(Offset));

			GetUIntElement(Offset) += sizeof(unsigned int);

			ZeroElementFunction(EmptyElement, StreamElement);
		}

		return true;
	}

	Map DataConstructSolutionLanguageParameterDictionaries(&StreamSet, &SolutionLanguageParameterDictionaries, DataConstructSolutionLanguageParameterDictionariesFunction);

	bool CopySolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int PageEnd = GetEleOrderSize(GetEleOrder(Domain,  SLPD_Order));
		unsigned int midI;

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_End));
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_ExpandSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_ExpandSize));

		GetUIntElement(UIntElement) = PageEnd;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLPD_Order));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_PageSize)) * SLPD_OrderSize;

		for (midI = 0; midI < PageEnd; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI));

			CopyElementOrderFunction(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI), GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI));
		}

		return true;
	}

	Map CopySolutionLanguageParameterDictionaries(&SolutionLanguageParameterDictionaries, &SolutionLanguageParameterDictionaries, CopySolutionLanguageParameterDictionariesFunction);

	bool SolutionLanguageParameterDictionariesNormalInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationTypeName;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_BIType))
				== Empty_Type) {
				continue;
			}

			CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_BaseInformation),
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_Information));
		}

		return true;
	}

	Map SolutionLanguageParameterDictionariesNormalInformation(&NullElementSet, &SolutionLanguageParameterDictionaries, SolutionLanguageParameterDictionariesNormalInformationFunction);

	bool ReleaseSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), ((midI % PageSize) * SLPD_OrderSize)), SLPD_BIType));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), ((midI % PageSize) * SLPD_OrderSize)), SLPD_BaseInformation));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), ((midI % PageSize) * SLPD_OrderSize)), SLPD_ContextInformation));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), ((midI % PageSize) * SLPD_OrderSize)), SLPD_LoginOutState));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), ((midI % PageSize) * SLPD_OrderSize)), SLPD_Information));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI / PageSize), ((midI % PageSize) * SLPD_OrderSize)), SLPD_FirstAddress));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  SLPD_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Order),  midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLPD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLPD_Parameter),  SLPD_ExpandSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLPD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageParameterDictionaries(&NullElementSet, &SolutionLanguageParameterDictionaries, ReleaseSolutionLanguageParameterDictionariesFunction);

	using namespace SolutionLanguageExplainManager_Struct;

	bool SolutionLanguageExplainManagerSetTest(Element& Ele, Set& S)
	{
		if (GetEleOrderSize(Ele) == SL_OrderSize) {
			if (SolutionLanguageNodeOrderTest(GetEleOrder(Ele,  SL_FirstMap), SolutionLanguageNodeOrder) &&
				SolutionLanguageNodeOrderTest(GetEleOrder(Ele,  SL_SecoundMap), SolutionLanguageNodeOrder) &&
				ElementOrderSetTest(GetEleOrder(Ele,  SL_MapParameter), ElementOrderSet)) {
				return true;
			}
		}
		return false;
	}

	Set SolutionLanguageExplainManager(EmptyElement, SolutionLanguageExplainManagerSetTest);

	bool NewSolutionLanguageExplainManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = SL_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewSolutionLanguageNodeOrderFunction(EmptyElement, GetEleOrder(Range,  SL_FirstMap));
		NewSolutionLanguageNodeOrderFunction(EmptyElement, GetEleOrder(Range,  SL_SecoundMap));

		NewSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_MapParameter));

		NewSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_MPContext));

		NewLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_LoginInformation));
		NewLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_LogoutInformation));

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SL_APNode));

		return true;
	}

	Map NewSolutionLanguageExplainManager(&NullElementSet, &NullElementSet, NewSolutionLanguageExplainManagerDictionariesFunction);

	bool FstreamConstructSolutionMapFunction(Element& Domain, Element& Range)
	{
		char InChar;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder,  3));

		Element ParallelLink;
		Element ParallelNextLink;

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));
		
		FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

		if (GetBoolElement(BoolElement)) {
			Element ExcElement;
			throw ExcElement;
		}
		
		InChar = GetFstreamElement(GetEleOrder(Domain,  0)).get();

		if (SL_DiagOn()) std::cout << '{' << std::endl;

		bool WhileState = true;

		unsigned int midI;

		while (WhileState) {

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			FstreamSolutionLanguageMapEndTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			FstreamSolutionLanguageSerialParallelTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement) == Serial_State) {

				GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
				GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
				GetEleOrder(ParaOrder,  2) &= ParallelLink;
				GetEleOrder(ParaOrder,  4) &= ParallelNextLink;
				FstreamConstructSolutionSerialFunction(ParaOrder, Range);
			}
			else {
				GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
				GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
				GetEleOrder(ParaOrder,  2) &= ParallelLink;
				GetEleOrder(ParaOrder,  4) &= ParallelNextLink;
				FstreamConstructSolutionParallelFunction(ParaOrder, Range);
			}

			ParallelLink &= GetEleOrder(ParaOrder,  2);
			ParallelNextLink &= GetEleOrder(ParaOrder,  4);

			unsigned int UIntTest = GetEleOrderSize(ParallelNextLink);

			for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink,  midI));
			}
			ReleaseElementFunction(EmptyElement, ParallelLink);

			ParallelLink &= ParallelNextLink;
		}

		for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink,  midI));
		}
		ReleaseElementFunction(EmptyElement, ParallelLink);

		for (midI = 0; midI < GetEleOrderSize(ParallelNextLink); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelNextLink,  midI));
		}
		ReleaseElementFunction(EmptyElement, ParallelNextLink);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder,  3));

		return true;
	}

	Map FstreamConstructSolutionMap(&OrderedPairSet, &SolutionLanguageExplainManager, FstreamConstructSolutionMapFunction);

	bool FstreamConstructSolutionRecursionInformationFunction(Element& Domain, Element& Range)
	{
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element NewOrder;

		Element NewStream;

		char InChar;

		InChar = GetFstreamElement(GetEleOrder(Domain,  0)).peek();

		if (InChar == '(') {

			if (SL_DiagOn()) std::cout << '(' << std::endl;

			InChar = GetFstreamElement(GetEleOrder(Domain,  0)).get();

			bool WhileState = true;

			while (WhileState) {
				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

				FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

				InChar = GetFstreamElement(GetEleOrder(Domain,  0)).peek();

				if (InChar == ')') {
					if (SL_DiagOn()) std::cout << ')' << std::endl;

					InChar = GetFstreamElement(GetEleOrder(Domain,  0)).get();
					break;
				}
				else {
					unsigned int IndexAddress;
					IndexAddress = GetEleOrderSize(Range);

					GetUIntElement(UIntElement) = IndexAddress + 1;
					UIntNewElementOrderFunction(UIntElement, NewOrder);

					// 顺序必须是"搬移 -> 只释放外层"，不能先整包 Release：
					// `ReleaseElementFunction(Range)` 会递归释放旧序的每个子元素
					// （它们的 KeySpace 已经不归 Range 了，搬移只移动描述符），
					// 于是刚搬进 NewOrder 的叶子缓冲被释放，新序里全是悬空描述符
					// —— 实测叶子的 {[0],[1]} 两个槽读出来 Size/KeySpace 全为 0。
					unsigned int midI;
					for (midI = 0; midI < IndexAddress; midI++) {
						GetEleOrder(NewOrder,  midI) &= GetEleOrder(Range,  midI);
					}

					// 旧序的缓冲已被逐个搬走，这里只清外层，不能再递归释放。
					Range.KeySpace = nullptr;
					Range.Size = 0;
					Range &= NewOrder;

					if (InChar == '(') {
						FstreamConstructSolutionRecursionInformationFunction(Domain, GetEleOrder(Range,  IndexAddress));
					}
					else {
						GetFstreamElement(GetEleOrder(Domain,  0)) >> GetStringElement(StringElement);

						StringToStreamFunction(StringElement, NewStream);

						LoginSolutionLanguageParameterDictionariesFunction(NewStream, GetEleOrder(Domain,  2));

						NewOrderedPairFunction(EmptyElement, GetEleOrder(Range,  IndexAddress));
						GetEleOrder(Range,  IndexAddress).Size = 0;

						GetEleOrder(GetEleOrder(Range,  IndexAddress),  1) &= NewStream;
					}
				}
			}
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamConstructSolutionRecursionInformation(&ElementOrderSet, &NullElementSet, FstreamConstructSolutionRecursionInformationFunction);

	bool FstreamConstructSolutionInformationFunction(Element& Domain, Element& Range)
	{
		Element NewStream;

		char InChar;

		InChar = GetFstreamElement(GetEleOrder(Domain,  0)).peek();

		if (InChar == '(') {
			FstreamConstructSolutionRecursionInformationFunction(Domain, Range);
		}
		else {
			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);

			GetFstreamElement(GetEleOrder(Domain,  0)) >> GetStringElement(StringElement);

			StringToStreamFunction(StringElement, NewStream);

			LoginSolutionLanguageParameterDictionariesFunction(NewStream, GetEleOrder(Domain,  2));

			NewOrderedPairFunction(EmptyElement, Range);
			Range.Size = 0;

			// 必须**拥有**自己的缓冲区，不能 `&=` 搬走 NewStream。
			// `&=` 只搬描述符 {Size, KeySpace}，NewStream 随即被源置空，
			// 但函数返回时 NewStream 析构会把它指向的那块缓冲释放 ——
			// `Range[1].KeySpace` 于是悬空。叶子的第二项（参数名）一离开
			// 本函数就读不到内容，整份 .lan 的参数名全部丢失，工厂再无从
			// 按名查字典，业务节点的域叶子一律为空。
			{
				Element& Dst = GetEleOrder(Range,  1);
				ZeroElementFunction(EmptyElement, Dst);
				if (NewStream.KeySpace != nullptr && NewStream.Size > 0) {
					Dst.KeySpace = new char[NewStream.Size];
					Dst.Size = NewStream.Size;
					memcpy(Dst.KeySpace, NewStream.KeySpace, NewStream.Size);
				}
			}

			ReleaseStringFunction(EmptyElement, StringElement);
		}

		return true;
	}

	Map FstreamConstructSolutionInformation(&ElementOrderSet, &NullElementSet, FstreamConstructSolutionInformationFunction);

	// 前瞻：下一个词是否为节点状态字（Tractable/Pending/Untractable/
	// TraUntractable）。首图只有 DomainTree 一个输出位置，必须靠这个判断
	// "输出名已读完"，否则状态字会被当成第二个输出名消费掉。
	bool FstreamSolutionLanguageStateWordTestFunction(Element& Domain, Element& Range)
	{
		using namespace Node_State_Stream;
		GetBoolElement(Range) = false;
		std::istream& IS = GetFstreamElement(Domain);
		std::streampos Pos = IS.tellg();
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);
		try { IS >> GetStringElement(StringElement); }
		catch (...) {}
		const std::string& W = GetStringElement(StringElement);
		if (W == NE_Tractable_Name || W == NE_Pending_Name ||
			W == NE_Untractable_Name || W == NE_TraUntractable_Name) {
			GetBoolElement(Range) = true;
		}
		IS.clear();
		if (Pos != std::streampos(-1)) IS.seekg(Pos);
		ReleaseStringFunction(EmptyElement, StringElement);
		return true;
	}

	bool FstreamConstructSolutionNodeStateFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace Node_State_Stream;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		GetFstreamElement(Domain) >> GetStringElement(StringElement);

		if (GetStringElement(StringElement) == NE_Tractable_Name) {
			GetUIntElement(GetEleOrder(Range,  MapActiveState)) = QN_Tractable;
		}
		else if (GetStringElement(StringElement) == NE_Pending_Name) {
			Element* EleTest;
			EleTest = &GetEleOrder(Range,  MapActiveState);

			GetUIntElement(GetEleOrder(Range,  MapActiveState)) = QN_Pending;
		}
		else if (GetStringElement(StringElement) == NE_Untractable_Name) {
			GetUIntElement(GetEleOrder(Range,  MapActiveState)) = QN_Untractable;
		}
		else if (GetStringElement(StringElement) == NE_TraUntractable_Name) {
			GetUIntElement(GetEleOrder(Range,  MapActiveState)) = QN_TraUntractable;
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return false;
	}

	Map FstreamConstructSolutionNodeState(&FstreamSet, &QuestionNodeSet, FstreamConstructSolutionNodeStateFunction);

	bool FstreamConstructSolutionSerialFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element NewNode;

		if (GetBoolElement(GetEleOrder(Domain,  1))) {
			LoginSolutionLanguageNodeOrderFunction(GetEleOrder(Range,  SL_FirstMap), GetEleOrder(Domain,  3));

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  3);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, NewNode);
		}
		else {
			LoginSolutionLanguageNodeOrderFunction(GetEleOrder(Range,  SL_SecoundMap), GetEleOrder(Domain,  3));

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  3);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, NewNode);
		}

		Element LastNode;

		Element NewOrder;

		GetFstreamElement(GetEleOrder(Domain,  0)) >> GetStringElement(StringElement);

		if (SL_DiagOn()) std::cout << GetStringElement(StringElement) << std::endl;

		StringToStreamFunction(StringElement, GetEleOrder(NewNode,  MapInformation));

		unsigned int midI, midJ;

		if (GetBoolElement(GetEleOrder(Domain,  1))) {

			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain,  2)) << 1;

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewNode,  AntecedentQuestionOrder));

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain,  2)); midI++) {
				GetEleOrder(ParaOrder,  0) |= GetEleOrder(GetEleOrder(Domain,  2),  midI);
				GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
				ReadSolutionLanguageNodeOrderFunction(ParaOrder, LastNode);

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(LastNode,  PostQuestionOrder)) + 2;
				UIntNewElementOrderFunction(UIntElement, NewOrder);

				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(LastNode,  PostQuestionOrder)); midJ++) {
					GetEleOrder(NewOrder,  midJ) &= GetEleOrder(GetEleOrder(LastNode,  PostQuestionOrder),  midJ);
				}

				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder,  midJ));
				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder,  midJ + 1));

				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2 + 1));

				GetUIntElement(GetEleOrder(NewOrder,  midJ)) = GetUIntElement(GetEleOrder(Domain,  3));
				GetUIntElement(GetEleOrder(NewOrder,  midJ + 1)) = midI;

				GetUIntElement(GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2)) = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  2),  midI));
				GetUIntElement(GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2 + 1)) = midJ >> 1;

				ReleaseElementFunction(EmptyElement, GetEleOrder(LastNode,  PostQuestionOrder));

				GetEleOrder(LastNode,  PostQuestionOrder) &= NewOrder;

				ZeroElementFunction(EmptyElement, LastNode);
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
			GetEleOrder(ParaOrder,  2) |= GetEleOrder(Range,  SL_MapParameter);
			FstreamConstructSolutionInformationFunction(ParaOrder, GetEleOrder(NewNode,  DomainTree));

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
			GetEleOrder(ParaOrder,  2) |= GetEleOrder(Range,  SL_MapParameter);
			FstreamConstructSolutionInformationFunction(ParaOrder, GetEleOrder(NewNode,  RangeTree));
		}
		else {
			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain,  2)) << 1;

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewNode,  AntecedentQuestionOrder));

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain,  2)); midI++) {
				GetEleOrder(ParaOrder,  0) |= GetEleOrder(GetEleOrder(Domain,  2),  midI);
				GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
				ReadSolutionLanguageNodeOrderFunction(ParaOrder, LastNode);

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(LastNode,  PostQuestionOrder)) + 2;
				UIntNewElementOrderFunction(UIntElement, NewOrder);

				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(LastNode,  PostQuestionOrder)); midJ++) {
					GetEleOrder(NewOrder,  midJ) &= GetEleOrder(GetEleOrder(LastNode,  PostQuestionOrder),  midJ);
				}

				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder,  midJ));
				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder,  midJ + 1));

				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2 + 1));

				GetUIntElement(GetEleOrder(NewOrder,  midJ)) = GetUIntElement(GetEleOrder(Domain,  3));
				GetUIntElement(GetEleOrder(NewOrder,  midJ + 1)) = midI;

				GetUIntElement(GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2)) = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  2),  midI));
				GetUIntElement(GetEleOrder(GetEleOrder(NewNode,  AntecedentQuestionOrder),  midI * 2 + 1)) = midJ >> 1;

				ReleaseElementFunction(EmptyElement, GetEleOrder(LastNode,  PostQuestionOrder));
				GetEleOrder(LastNode,  PostQuestionOrder) &= NewOrder;

				ZeroElementFunction(EmptyElement, LastNode);
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
			GetEleOrder(ParaOrder,  2) |= GetEleOrder(Range,  SL_MapParameter);
			FstreamConstructSolutionInformationFunction(ParaOrder, GetEleOrder(NewNode,  DomainTree));

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
			GetEleOrder(ParaOrder,  2) |= GetEleOrder(Range,  SL_MapParameter);
			FstreamConstructSolutionInformationFunction(ParaOrder, GetEleOrder(NewNode,  RangeTree));
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

		FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

		if (GetBoolElement(BoolElement)) {
			Element ExcElement;
			throw ExcElement;
		}

		FstreamConstructSolutionNodeStateFunction(GetEleOrder(Domain,  0), NewNode);

		ZeroElementFunction(EmptyElement, NewNode);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Domain,  4));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain,  4),  0));

		GetUIntElement(GetEleOrder(GetEleOrder(Domain,  4),  0)) = GetUIntElement(GetEleOrder(Domain,  3));

		return true;
	}

	Map FstreamConstructSolutionSerial(&ElementOrderSet, &SolutionLanguageExplainManager, FstreamConstructSolutionSerialFunction);

	bool FstreamConstructSolutionParallelFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ParallelLink;
		Element ParallelNextLink;

		Element NewOrder;

		char InChar;

		bool WhileState = true;

		bool FirstState = true;

		unsigned int midI, midJ;

		while (WhileState) {

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

			InChar = GetFstreamElement(GetEleOrder(Domain,  0)).peek();

			if (InChar == ']') {

				if (SL_DiagOn()) std::cout << "]\n";

				FirstState = true;

				InChar = GetFstreamElement(GetEleOrder(Domain,  0)).get();

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain,  4)) + GetEleOrderSize(ParallelLink);
				UIntNewElementOrderFunction(UIntElement, NewOrder);

				for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain,  4)); midI++) {
					GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Domain,  4),  midI);
				}
				for (midI, midJ = 0; midI < GetEleOrderSize(NewOrder); midI++, midJ++) {
					GetEleOrder(NewOrder,  midI) &= GetEleOrder(ParallelLink,  midJ);
				}

				ReleaseElementFunction(EmptyElement, GetEleOrder(Domain,  4));
				GetEleOrder(Domain,  4) &= NewOrder;

				ReleaseElementFunction(EmptyElement, ParallelLink);
			}
			else {
				if (InChar == '[') {

					if (FirstState == true) {

						FirstState = false;

						InChar = GetFstreamElement(GetEleOrder(Domain,  0)).get();

						FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

						FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

						GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
						GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
						GetEleOrder(ParaOrder,  2) |= GetEleOrder(Domain,  2);
						GetEleOrder(ParaOrder,  3) |= GetEleOrder(Domain,  3);
						GetEleOrder(ParaOrder,  4) &= ParallelNextLink;
						FstreamConstructSolutionSerialFunction(ParaOrder, Range);

						ParallelNextLink &= GetEleOrder(ParaOrder,  4);

						ParallelLink &= ParallelNextLink;
					}
					else {

						if (SL_DiagOn()) std::cout << "[\n";

						GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
						GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
						GetEleOrder(ParaOrder,  2) &= ParallelLink;
						GetEleOrder(ParaOrder,  3) |= GetEleOrder(Domain,  3);
						GetEleOrder(ParaOrder,  4) &= ParallelNextLink;
						FstreamConstructSolutionParallelFunction(ParaOrder, Range);

						ParallelLink &= GetEleOrder(ParaOrder,  2);
						ParallelNextLink &= GetEleOrder(ParaOrder,  4);

						for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
							ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink,  midI));
						}
						ReleaseElementFunction(EmptyElement, ParallelLink);

						ParallelLink &= ParallelNextLink;
					}
				}
				else {

					if (FirstState) {
						break;
					}

					FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain,  0));

					FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain,  0), BoolElement);

					GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
					GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
					GetEleOrder(ParaOrder,  2) &= ParallelLink;
					GetEleOrder(ParaOrder,  3) |= GetEleOrder(Domain,  3);
					GetEleOrder(ParaOrder,  4) &= ParallelNextLink;
					FstreamConstructSolutionSerialFunction(ParaOrder, Range);

					ParallelLink &= GetEleOrder(ParaOrder,  2);
					ParallelNextLink &= GetEleOrder(ParaOrder,  4);

					for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink,  midI));
					}
					ReleaseElementFunction(EmptyElement, ParallelLink);

					ParallelLink &= ParallelNextLink;
				}
			}
		}

		return true;
	}

	Map FstreamConstructSolutionParallel(&ElementOrderSet, &SolutionLanguageExplainManager, FstreamConstructSolutionParallelFunction);

	bool FstreamConstructSolutionLanguageExplainManagerMapFunction(Element& Domain, Element& Range)
	{
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetBoolElement(BoolElement) = true;
		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= BoolElement;
		FstreamConstructSolutionMapFunction(ParaPair, Range);

		GetBoolElement(BoolElement) = false;
		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= BoolElement;
		FstreamConstructSolutionMapFunction(ParaPair, Range);

		return true;
	}

	Map FstreamConstructSolutionLanguageExplainManagerMap(&FstreamSet, &SolutionLanguageExplainManager, FstreamConstructSolutionLanguageExplainManagerMapFunction);

	bool SolutionLanguageExplainManagerConstructAPNodeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);

		Element ActiveNode;

		unsigned int midI;
		unsigned int End;

		unsigned int FirstANumber, FirstPNumber, SecoundANumber, SecoundPNumber;

		FirstANumber = FirstPNumber = SecoundANumber = SecoundPNumber = 0;

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_FirstMap),  SLNO_Parameter),  SLNO_End));
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			if (NullElementSetTest(GetEleOrder(ActiveNode,  AntecedentQuestionOrder), NullElementSet)) {
				FirstANumber++;
			}
			if (NullElementSetTest(GetEleOrder(ActiveNode,  PostQuestionOrder), NullElementSet)) {
				FirstPNumber++;
			}

			ZeroElementFunction(EmptyElement, ActiveNode);
		}

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_SecoundMap),  SLNO_Parameter),  SLNO_End));
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			if (NullElementSetTest(GetEleOrder(ActiveNode,  AntecedentQuestionOrder), NullElementSet)) {
				SecoundANumber++;
			}
			if (NullElementSetTest(GetEleOrder(ActiveNode,  PostQuestionOrder), NullElementSet)) {
				SecoundPNumber++;
			}

			ZeroElementFunction(EmptyElement, ActiveNode);
		}

		GetUIntElement(UIntElement) = FirstANumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_FirstMapANode));
		GetUIntElement(UIntElement) = FirstPNumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_FirstMapPNode));
		GetUIntElement(UIntElement) = SecoundANumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_SecoundMapANode));
		GetUIntElement(UIntElement) = SecoundPNumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_SecoundMapPNode));

		FirstANumber = FirstPNumber = SecoundANumber = SecoundPNumber = 0;

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_FirstMap),  SLNO_Parameter),  SLNO_End));
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			if (NullElementSetTest(GetEleOrder(ActiveNode,  AntecedentQuestionOrder), NullElementSet)) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_FirstMapANode),  FirstANumber));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_FirstMapANode),  FirstANumber)) = midI;

				FirstANumber++;
			}
			if (NullElementSetTest(GetEleOrder(ActiveNode,  PostQuestionOrder), NullElementSet)) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_FirstMapPNode),  FirstPNumber));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_FirstMapPNode),  FirstPNumber)) = midI;

				FirstPNumber++;
			}

			ZeroElementFunction(EmptyElement, ActiveNode);
		}

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_SecoundMap),  SLNO_Parameter),  SLNO_End));
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			if (NullElementSetTest(GetEleOrder(ActiveNode,  AntecedentQuestionOrder), NullElementSet)) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_SecoundMapANode),  SecoundANumber));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_SecoundMapANode),  SecoundANumber)) = midI;

				SecoundANumber++;
			}
			if (NullElementSetTest(GetEleOrder(ActiveNode,  PostQuestionOrder), NullElementSet)) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_SecoundMapPNode),  SecoundPNumber));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_APNode),  SL_SecoundMapPNode),  SecoundPNumber)) = midI;

				SecoundPNumber++;
			}

			ZeroElementFunction(EmptyElement, ActiveNode);
		}

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, NodeAddress);

		return true;
	}

	Map SolutionLanguageExplainManagerConstructAPNodeOrder(&NullElementSet, &SolutionLanguageExplainManager, SolutionLanguageExplainManagerConstructAPNodeOrderFunction);

	bool SolutionLanguageAPNodeToDataFunctiuon(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI, midJ;

		unsigned int StreamSize;

		unsigned int Offset;

		StreamSize = sizeof(unsigned int) * 4;

		for (midI = 0; midI < 4; midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Domain,  midI)); midJ++) {
				StreamSize += sizeof(unsigned int);
			}
		}

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		((unsigned int*)Range.KeySpace)[0] = GetEleOrderSize(GetEleOrder(Domain,  0));
		((unsigned int*)Range.KeySpace)[1] = GetEleOrderSize(GetEleOrder(Domain,  1));
		((unsigned int*)Range.KeySpace)[2] = GetEleOrderSize(GetEleOrder(Domain,  2));
		((unsigned int*)Range.KeySpace)[3] = GetEleOrderSize(GetEleOrder(Domain,  3));

		Offset = 4;

		for (midI = 0; midI < 4; midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Domain,  midI)); midJ++) {
				((unsigned int*)Range.KeySpace)[Offset] = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  midI),  midJ));

				Offset++;
			}
		}

		return true;
	}

	Map SolutionLanguageAPNodeToData(&ElementOrderSet, &NullElementSet, SolutionLanguageAPNodeToDataFunctiuon);

	bool DataToSolutionLanguageAPNodeFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI, midJ;

		unsigned int Offset;

		Offset = 4;

		for (midI = 0; midI < 4; midI++) {
			GetUIntElement(UIntElement) = ((unsigned int*)Range.KeySpace)[midI];
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  midI));

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Range,  midI)); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  midI),  midJ));

				GetUIntElement(GetEleOrder(GetEleOrder(Range,  midI),  midJ)) = ((unsigned int*)Range.KeySpace)[Offset];

				Offset++;
			}
		}

		return true;
	}

	Map DataToSolutionLanguageAPNode(&StreamSet, &ElementOrderSet, DataToSolutionLanguageAPNodeFunction);

	bool ReleaseSolutionLanguageExplainManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		for (midI = 0; midI < 4; midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range,  SL_APNode),  midI)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range,  SL_APNode),  midI),  midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SL_APNode),  midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SL_APNode));

		ReleaseSolutionLanguageNodeOrderFunction(EmptyElement, GetEleOrder(Range,  SL_FirstMap));
		ReleaseSolutionLanguageNodeOrderFunction(EmptyElement, GetEleOrder(Range,  SL_SecoundMap));

		ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_MapParameter));

		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_MPContext));

		ReleaseLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_LoginInformation));
		ReleaseLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range,  SL_LogoutInformation));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageExplainManager(&NullElementSet, &SolutionLanguageExplainManager, ReleaseSolutionLanguageExplainManagerFunction);

	namespace DomainInformationTypeName {
		const char* String_TypeName = "String";
		const char* UInt_TypeName = "UInt";
		const char* SuperIndex_TypeName = "SuperIndex";
		const char* Bool_TypeName = "Bool";
		const char* Empty_TypeName = "EmptyElement";
	}

	Element EmptyElementName;

	bool InitializeEmptyElementNameFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 13;
		ResizeElementFunction(UIntElement, EmptyElementName);
		memcpy_s(EmptyElementName.KeySpace, 13, (char*)"EmptyElement", 13);

		return true;
	}

	Map InitializeEmptyElementName(&NullElementSet, &NullElementSet, InitializeEmptyElementNameFunction);

	namespace DomainInformationLoginoutTypeName {
		const char* Login_TypeName = "Login";
		const char* Logout_TypeName = "Logout";
		const char* Common_TypeName = "Common";
		const char* LoginOut_TypeName = "LoginOut";
	}

		// 语境槽号分配（A 方案）。.pi 第三列是语境内的项地址，而不是注释用的
	// 序号：`One UInt 1` 与 `MoodCode UInt 1` 过去都落到语境槽 1 上互相覆盖
	// （实测 One 读到 33、FigOut 读到 33，正确值为 1）。这里按名字分配复用
	// 槽号：同名必同槽（求值器要求字面量与引用可互换），异名必异槽。
	// 独立成函数并自带异常边界：本函数在 fstream 主循环里，任何抛出都会
	// 让整个 .pi 解析中断（实测 AV）。失败即回退旧语义（按名字建项）。
	// 按名字在参数字典里选中记录并读回它的 BaseInformation（槽号）。
	// 登录会 Sort，所以只能用名字做键，不能用声明顺序当行号。
	static bool SelectSolutionParameter(Element& Dict, Element& NmSlot,
		unsigned int SlotNumber, unsigned int& BaseInfo)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		BaseInfo = 0;
		Element& Nm = GetEleOrder(NmSlot,  SlotNumber);
		if (Nm.KeySpace == nullptr) return false;
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		GetEleOrder(Pair,  0) |= Nm;
		GetEleOrder(Pair,  1) |= Dict;
		Element Addr;
		NewUIntElementFunction(EmptyElement, Addr);
		bool Ok = false;
		try {
			SelectSolutionLanguageParameterDictionariesFunction(Pair, Addr);
			if (GetUIntElement(Addr) != UINT_MAX) {
				Element& Pg = GetEleOrder(GetEleOrder(Dict,  SLPD_Order), 
					GetUIntElement(Addr) / GetUIntElement(GetEleOrder(GetEleOrder(Dict,  SLPD_Parameter),  SLPD_PageSize)));
				unsigned int Off = (GetUIntElement(Addr) %
					GetUIntElement(GetEleOrder(GetEleOrder(Dict,  SLPD_Parameter),  SLPD_PageSize))) * SLPD_OrderSize;
				Element& Row = GetEleOrder(Pg,  Off);
				Element& BI = GetEleOrder(Row,  SLPD_BaseInformation);
				if (BI.KeySpace != nullptr && BI.Size >= sizeof(unsigned int)) {
					BaseInfo = GetUIntElement(BI);
					Ok = true;
				}
			}
		}
		catch (...) {}
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair,  1));
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Addr);
		return Ok;
	}

	__declspec(noinline) static bool AssignSolutionParameterSlotInner(
		Element& SlotOrder, Element& NameE, unsigned int& SlotNumber)
	{
		// SlotOrder 可能是空元素（KeySpace==nullptr）：GetEleOrder 是裸下标
		// 宏，对空元素取子项就是 [GV] av=addr=0。槽名字表按"元素个数"维护，
		// 容量与已用个数分开记，杜绝空基址下标。
		if (SlotOrder.KeySpace == nullptr || SlotOrder.Size % sizeof(Element) != 0) {
			ZeroElementFunction(EmptyElement, SlotOrder);
			Element SlotU0;
			NewUIntElementFunction(EmptyElement, SlotU0);
			GetUIntElement(SlotU0) = 1;
			UIntNewElementOrderFunction(SlotU0, SlotOrder);
			ReleaseElementFunction(EmptyElement, SlotU0);
		}
		// 槽名表本身就是"名字 → 槽号"的全表：第 i 项的名字就占槽 i。
		// 新名字取"已登记个数"，与 .pi 的声明顺序一一对应，不再扫描空项
		// （扫描空项会让槽号整体错位一格，实测 Index 拿到 0 而不是 0 号位
		// 的正确参数，One 落到 2）。
		unsigned int Used = 0;
		while (Used < GetEleOrderSize(SlotOrder) &&
			!NullElementSetTest(GetEleOrder(SlotOrder,  Used), NullElementSet)) {
			Used++;
		}
		SlotNumber = Used;
		for (unsigned int SlotI = 0; SlotI < GetEleOrderSize(SlotOrder); SlotI++) {
			Element& Known = GetEleOrder(SlotOrder,  SlotI);
			if (Known.KeySpace == nullptr || NameE.KeySpace == nullptr) continue;
			unsigned int MinL = Known.Size < NameE.Size ? Known.Size : NameE.Size;
			if (Known.Size == NameE.Size && memcmp(Known.KeySpace, NameE.KeySpace, MinL) == 0) {
				SlotNumber = SlotI;
				return true;
			}
		}
		Element NewSlot;
		Element SlotU;
		NewUIntElementFunction(EmptyElement, SlotU);
		GetUIntElement(SlotU) = SlotNumber + 1;
		UIntNewElementOrderFunction(SlotU, NewSlot);
		ReleaseElementFunction(EmptyElement, SlotU);
		for (unsigned int SlotI = 0; SlotI < GetEleOrderSize(SlotOrder); SlotI++) {
			GetEleOrder(NewSlot,  SlotI) &= GetEleOrder(SlotOrder,  SlotI);
		}
		ReleaseElementFunction(EmptyElement, SlotOrder);
		SlotOrder &= NewSlot;
		Element NameCopy;
		DeepCopyElementFunction(NameE, NameCopy);
		GetEleOrder(SlotOrder,  SlotNumber) &= NameCopy;
		ReleaseElementFunction(EmptyElement, NameCopy);
		return true;
	}

	// AV 是 SEH 而不是 C++ 异常：catch(...) 接不住，整个 .pi 解析会被打断
	// （实测 [GV] av=addr=0 落在本函数内）。只把真 AV 降级成"沿用旧语义"，
	// C++ 异常原样续搜交给上层主循环（那里本来就有异常契约）。
	__declspec(noinline) static int AssignSlotPassthrough(EXCEPTION_POINTERS* EP)
	{
		return EP->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION
			? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
	}

	__declspec(noinline) static bool AssignSolutionParameterSlotGuarded(
		Element& SlotOrder, Element& NameE, unsigned int& SlotNumber, unsigned int& AvCode)
	{
		AvCode = 0;
		__try { return AssignSolutionParameterSlotInner(SlotOrder, NameE, SlotNumber); }
		__except (AssignSlotPassthrough(GetExceptionInformation())) {
			AvCode = (unsigned int)GetExceptionCode();
			return false;
		}
	}

	static bool AssignSolutionParameterSlot(
		Element& SlotOrder, Element& NameE, unsigned int& SlotNumber)
	{
		unsigned int AvCode = 0;
		bool Ok = AssignSolutionParameterSlotGuarded(SlotOrder, NameE, SlotNumber, AvCode);
		if (AvCode != 0) {
			fprintf(stderr, "[PISLOT] av=0x%X name=%.24s%c", AvCode,
				NameE.KeySpace != nullptr ? NameE.KeySpace : "", 10);
			fflush(stderr);
		}
		return Ok;
	}

bool FstreamConstructSolutionParameterInformationFunction(Element& Domain, Element& Range)
	{
		using namespace DomainInformationTypeName;
		using namespace DomainInformationLoginoutTypeName;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Length = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_MapParameter),  SLPD_Parameter),  SLPD_End));

		unsigned int LoginNumber = 0;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element Address1;
		NewUIntElementFunction(EmptyElement, Address1);

		Element LoginStream;

		Element Information;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midUInt;

		bool ParameterEmptyState;

		// 语境槽名字表（A 方案）：.pi 第三列是语境内的**槽号**，而不是任意
		// 注释用的序号。旧口径把它当装饰、只按参数名建项，于是
		// `One UInt 1` 与 `MoodCode UInt 1` 落到同一个语境槽 1 上互相覆盖
		// （实测 One 读到 33、FigOut 读到 33 而正确值是 1）。这里按名字分配
		// 复用槽号：同名必同槽（求值器需要字面量与引用可互换），异名必异槽。
		Element SlotOrder;
		// 生命周期在语境之后才解析，而槽号分配在其之前——缓存一次供纠偏用。
		unsigned int LifecycleState = 0;
		unsigned int RowLiteral = 0;
		unsigned int RowLiteralSlot = 0;
		bool RowLiteralSlotSet = false;
		static std::atomic<unsigned int> s_GlobalBoolLoginSeq{ 0 };
		bool RowBoolLiteral = false;
		{
			using namespace DomainInformationLoginoutTypeName;
			(void)LifecycleState;
		}
		{
			Element SlotU, SlotN;
			NewUIntElementFunction(EmptyElement, SlotU);
			GetUIntElement(SlotU) = 1;
			UIntNewElementOrderFunction(SlotU, SlotN);
			ReleaseElementFunction(EmptyElement, SlotU);
			UIntNewElementOrderFunction(SlotN, SlotOrder);
		}

		while (1) {
			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			StringToStreamFunction(StringElement, LoginStream);

			GetEleOrder(ParaPair,  0) |= LoginStream;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MapParameter);
			SelectSolutionLanguageParameterDictionariesFunction(ParaPair, Address);

			if (GetUIntElement(Address) == UINT_MAX) {
				// 纯注销参数等可不出现在 .lan 节点中——自动登记名记录。
				LoginSolutionLanguageParameterDictionariesFunction(
					LoginStream, GetEleOrder(Range,  SL_MapParameter));
				GetEleOrder(ParaPair,  0) |= LoginStream;
				GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MapParameter);
				SelectSolutionLanguageParameterDictionariesFunction(
					ParaPair, Address);
			}
			if (GetUIntElement(Address) == UINT_MAX) {
				ReleaseElementFunction(EmptyElement, StringElement);

				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaPair,  0) |= LoginStream;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MapParameter);
			SelectSolutionLanguageParameterDictionariesFunction(ParaPair, Address);

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			ParameterEmptyState = false;

			if (GetStringElement(StringElement) == String_TypeName) {
				midUInt = String_Type;

				GetFstreamElement(Domain) >> GetStringElement(StringElement);
				StringToStreamFunction(StringElement, Information);
			}
			else if (GetStringElement(StringElement) == UInt_TypeName) {
				midUInt = UInt_Type;

				NewUIntElementFunction(EmptyElement, Information);
				GetFstreamElement(Domain) >> GetUIntElement(Information);
			}
			else if (GetStringElement(StringElement) == SuperIndex_TypeName) {
				midUInt = SuperIndex_Type;

				GetFstreamElement(Domain) >> GetUIntElement(UIntElement);
				UIntToSuperIndexFunction(UIntElement, Information);
			}
			else if (GetStringElement(StringElement) == Bool_TypeName) {
				midUInt = Bool_Type;

				NewBoolElementFunction(EmptyElement, Information);
				GetFstreamElement(Domain) >> GetBoolElement(Information);
				RowBoolLiteral = GetBoolElement(Information);
			}
			else if (GetStringElement(StringElement) == Empty_TypeName) {
				ParameterEmptyState = true;

				midUInt = Empty_Type;

				ZeroElementFunction(EmptyElement, Information);
				GetFstreamElement(Domain) >> GetStringElement(StringElement);
			}
			else {
				Element ExcElement;
				throw ExcElement;
			}

			GetUIntElement(UIntElement) = midUInt;

			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			PutBITypeSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range,  SL_MapParameter));

			// &= 是就地移动（会把 Information 清空），所以字面量必须先缓存。
			RowLiteral = (midUInt == UInt_Type && Information.KeySpace != nullptr &&
				Information.Size >= sizeof(unsigned int)) ? GetUIntElement(Information) : 0;
			{
				Element InfoCopy;
				InfoCopy |= Information;	// 移动：写进字典后原对象为空
				GetEleOrder(ParaPair,  0) |= Address;
				GetEleOrder(ParaPair,  1) &= InfoCopy;
			}
			PutBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range,  SL_MapParameter));

			// 槽号分配：第三列只在 UInt 类型上构成槽号（String/SuperIndex/Bool
			// 的第三列是取值，沿用旧语义，不参与槽）。同名取已分配的槽，
			// 异名取新槽。
			if (midUInt == UInt_Type) {
				unsigned int SlotNumber = 0;
				RowLiteralSlotSet = false;
				// 槽号必须按语境分段：.pi 的 Common 行与 Login 行此前共用同一段
				// 连续槽（实测 CaseFixtureInit：One=0 Eight=1 Code64=2 Seq=3
				// 后面紧接 Slot=4 Index=5 MoodCode=6 FigBase=7 FigCode=8），
				// 于是两个语境的变量首尾相接、互占槽位；一旦登录时机错开，
				// 同名槽就被对方写入的值覆盖（One 被读成 33 即此机制）。
				//
				// 这里让 Login/Logout 语境整体平移到各自区间，Common 保持
				// 从 0 起的原语义（绝大多数既有 .lan/.pi 只依赖 Common 段，
				// 不受影响）。区间宽度取 0x1000，远大于单份 .pi 的变量数。
				// 注意：偏移只作用在**新分配**上——同名复用必须返回同一个
				// 槽（含偏移），否则同一变量每行都会换槽。
				if (SlotOrder.KeySpace == nullptr) {
					Element SlotU0;
					NewUIntElementFunction(EmptyElement, SlotU0);
					GetUIntElement(SlotU0) = 1;
					UIntNewElementOrderFunction(SlotU0, SlotOrder);
					ReleaseElementFunction(EmptyElement, SlotU0);
				}
				{
					const unsigned int LifecycleSlotBase =
						LifecycleState == Login_Type ? 0x1000u :
						LifecycleState == Logout_Type ? 0x2000u : 0u;
					// 命中已有：直接沿用登记好的槽号（不再加偏移）。
					bool Hit = false;
					for (unsigned int SlotI = 0; SlotI < GetEleOrderSize(SlotOrder); SlotI++) {
						Element& Known = GetEleOrder(SlotOrder,  SlotI);
						if (Known.KeySpace == nullptr || LoginStream.KeySpace == nullptr) continue;
						if (Known.Size != LoginStream.Size) continue;
						if (memcmp(Known.KeySpace, LoginStream.KeySpace, Known.Size) != 0) continue;
						SlotNumber = SlotI;
						Hit = true;
						break;
					}
					if (!Hit) {
						unsigned int Used = 0;
						while (Used < GetEleOrderSize(SlotOrder) &&
							!NullElementSetTest(GetEleOrder(SlotOrder,  Used), NullElementSet)) {
							Used++;
						}
						SlotNumber = Used;
						// .pi 第三列显式槽号优先：用户口径是"由自举构建/解决方案
						// 工厂明确确定每个语境对应哪个槽"，不能再依赖"按出现顺序
						// 递增"这套隐式约定（那正是 One 与 MoodCode 撞同一槽、
						// 造成语境界值串扰的根源）。
						// 仅当该列给出了一个**尚未被别的名字占用**的正槽号时才采信；
						// 0 与冲突值一律退回顺序分配，保证既有 .pi 不被破坏。
						// 采信时**不再叠加语境界区**——显式槽号就是最终槽号，
						// 叠加会把 Index 声明的 12 变成 4108。
						bool Explicit = false;
						// 上限必须收紧：第三列既可能是"槽号"也可能是"取值"，
						// .pi 里 `CtxUInt UInt 65280` 那种把常量写在第三列的行
						// 一旦被当成槽号，就会拿到 0xFF00 —— 与固定语境超索引
						// BootstrapInspireContext::ContextSI 撞值，语境项被覆盖。
						// 真实槽号远小于 256，据此划线最稳妥。
						if (RowLiteral != 0 && RowLiteral < 256u) {
							bool Occupied = false;
							for (unsigned int SlotI = 0; SlotI < GetEleOrderSize(SlotOrder); SlotI++) {
								Element& Known = GetEleOrder(SlotOrder,  SlotI);
								if (Known.KeySpace == nullptr) continue;
								if (SlotI == RowLiteral) { Occupied = true; break; }
							}
							if (!Occupied) {
								if (RowLiteral >= GetEleOrderSize(SlotOrder)) {
									Element GrowU, Grow;
									NewUIntElementFunction(EmptyElement, GrowU);
									GetUIntElement(GrowU) = RowLiteral + 1;
									UIntNewElementOrderFunction(GrowU, Grow);
									ReleaseElementFunction(EmptyElement, GrowU);
									for (unsigned int SlotI = 0; SlotI < GetEleOrderSize(SlotOrder); SlotI++) {
										GetEleOrder(Grow,  SlotI) &= GetEleOrder(SlotOrder,  SlotI);
									}
									ZeroElementFunction(EmptyElement, SlotOrder);
									SlotOrder &= Grow;
								}
								SlotNumber = RowLiteral;
								Explicit = true;
							}
						}
						Element NewSlot, SlotU;
						NewUIntElementFunction(EmptyElement, SlotU);
						GetUIntElement(SlotU) = GetEleOrderSize(SlotOrder) + 1;
						UIntNewElementOrderFunction(SlotU, NewSlot);
						ReleaseElementFunction(EmptyElement, SlotU);
						for (unsigned int SlotI = 0; SlotI < GetEleOrderSize(SlotOrder); SlotI++) {
							GetEleOrder(NewSlot,  SlotI) &= GetEleOrder(SlotOrder,  SlotI);
						}
						CopyElementFunction(LoginStream, GetEleOrder(NewSlot,  SlotNumber));
						ZeroElementFunction(EmptyElement, SlotOrder);
						SlotOrder &= NewSlot;
						if (!Explicit) SlotNumber += LifecycleSlotBase;
					}
				}
				{
					RowLiteralSlot = SlotNumber;
					RowLiteralSlotSet = true;
					// Empty 类型行的 BaseInformation 是空元素（KeySpace==nullptr），
					// GetUIntElement 会直接解引用空基址（实测 [GV] av=addr=0，
					// 整个 .pi 解析被吞）。必须现建一个 UInt 再写槽号。
					if (Information.KeySpace == nullptr || Information.Size < sizeof(unsigned int)) {
						ZeroElementFunction(EmptyElement, Information);
						NewUIntElementFunction(EmptyElement, Information);
					}
					GetUIntElement(Information) = SlotNumber;
					GetEleOrder(ParaPair,  0) |= Address;
					GetEleOrder(ParaPair,  1) |= Information;
					PutBaseInformationSolutionLanguageParameterDictionariesFunction(
						ParaPair, GetEleOrder(Range,  SL_MapParameter));
					if (SL_DiagOn()) {
						fprintf(stderr, "[PISLOT] name=%.*s slot=%u%c",
							(int)(LoginStream.Size > 24 ? 24 : LoginStream.Size),
							LoginStream.KeySpace != nullptr ? LoginStream.KeySpace : "", SlotNumber, 10);
						fflush(stderr);
					}
				}
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			if (GetStringElement(StringElement) == UnlimitedContextDictionaries::UnlimitedContextName || ParameterEmptyState) {
				ZeroElementFunction(EmptyElement, Information);
				Information |= EmptyElement;

				GetEleOrder(ParaPair,  0) |= Address;
				GetEleOrder(ParaPair,  1) &= Information;
				PutContextSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range,  SL_MapParameter));
			}
			else {
				// 先清空再写入：`StringToStreamFunction` 直接覆盖 {Size, KeySpace}，
				// 槽上残留的上一轮描述符既不释放、新内容也可能写不进去。
				ZeroElementFunction(EmptyElement, Information);
				StringToStreamFunction(StringElement, Information);

				GetEleOrder(ParaPair,  0) |= Information;
				GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MPContext);
				SelectSolutionLanguageContextDictionariesFunction(ParaPair, Address1);

				if (GetUIntElement(Address1) == UINT_MAX) {
					LoginSolutionLanguageContextDictionariesFunction(Information, GetEleOrder(Range,  SL_MPContext));
				}

				GetEleOrder(ParaPair,  0) |= Address;
				GetEleOrder(ParaPair,  1) &= Information;
				PutContextSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range,  SL_MapParameter));
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			if (GetStringElement(StringElement) == Login_TypeName) {
				GetUIntElement(UIntElement) = Login_Type;
				LifecycleState = Login_Type;
			}
			else if (GetStringElement(StringElement) == Logout_TypeName) {
				GetUIntElement(UIntElement) = Logout_Type;
				LifecycleState = Logout_Type;
			}
			else if (GetStringElement(StringElement) == Common_TypeName) {
				GetUIntElement(UIntElement) = Common_Type;
				LifecycleState = Common_Type;
			}
			else if (GetStringElement(StringElement) == LoginOut_TypeName) {
				GetUIntElement(UIntElement) = LoginOut_Type;
				LifecycleState = LoginOut_Type;
			}
			else {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaPair,  0) |= Address;
			GetEleOrder(ParaPair,  1) |= UIntElement;
			PutStateSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range,  SL_MapParameter));

			// Bool 型的 Login/Logout/LoginOut 运行期变量不得保留 1 字节 Bool(0/1) 作为 EES 项键：
			// Bool(1) 为 1 字节 [0x01]，与 0xFF00 语境中的 SuperIndex(1)（即 BSDM 字典管理器）逐字节相同，
			// 一旦算子（如 ImGuiNewFrame）向 Bool 1 Login 槽写回结果，将直接覆盖销毁 BSDM 导致自举链死锁。
			// 在生命周期列解析完成后，为其分配 [0x3000, 0x3FFF] 区间的独立 4 字节 UInt 槽号（最低位编码初值）。
			if (midUInt == Bool_Type && LifecycleState != Common_Type) {
				unsigned int Seq = s_GlobalBoolLoginSeq.fetch_add(1u) & 0xFFFFu;
				unsigned int BoolSlot = 0x40000u + Seq * 2u + (RowBoolLiteral ? 1u : 0u);
				Element BoolSlotEl;
				NewUIntElementFunction(EmptyElement, BoolSlotEl);
				GetUIntElement(BoolSlotEl) = BoolSlot;
				GetEleOrder(ParaPair,  0) |= Address;
				GetEleOrder(ParaPair,  1) &= BoolSlotEl;
				PutBaseInformationSolutionLanguageParameterDictionariesFunction(
					ParaPair, GetEleOrder(Range,  SL_MapParameter));
			}
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		LoginUnlimitedSolutionLanguageContextDictionariesFunction(GetEleOrder(Range,  SL_MapParameter), GetEleOrder(Range,  SL_MPContext));

		SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, Range);

		return true;
	}

	Map FstreamConstructSolutionParameterInformation(&FstreamSet, &SolutionLanguageExplainManager, FstreamConstructSolutionParameterInformationFunction);

	bool RecursionTransformSolutionParameterInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Information;

		if (Range.KeySpace == nullptr || Range.Size % sizeof(Element) != 0) {
			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return true;	// 空树/非序：无可物化项
		}

		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			// 叶子判据不能只看 Size==0：工厂叶子是 {语境键, 参数名} 对偶，
			// 但槽号分配会把 slot1 覆写成 UInt 槽号（Size==4），此时按旧判据
			// 会把它当成"还有子层"递归下去，对 UInt 缓冲取子项即 AV
			// （实测 [GV] av=addr=0 落在 +0x1BC，整个 .pi 解析被吞）。
			// 真正的判据是"子项数 > 0"，与 RecursionSolutionLanguageNodeOrder
			// ParameterDataLengthCalculate 的叶子判据保持一致。
			// 槽号写入后叶子 slot1 是 UInt（无子项），而真正"未物化"的叶子
			// slot1 可能是空元素（Size==0 且 KeySpace==nullptr）。后者按名字
			// 查字典必然 UINT_MAX，旧代码就地 throw；改成整棵跳过，交给
			// 调用方按"无可物化项"处理（槽号叶子由运行期语境解析）。
			// GetEleOrder 是裸下标宏（无边界检查），KeySpace 为空或在空序上
			// 取子项都是直接的 [GV] av=addr=0。判据必须先用 Size 守住。
			Element& Leaf = GetEleOrder(Range,  midI);
			unsigned int LeafN = GetEleOrderSize(Leaf);
			if (LeafN == 0 && Leaf.KeySpace == nullptr) {
				continue;	// 无内容：交给调用方按"无可物化项"处理
			}
			if (LeafN <= 1) {
				continue;	// 槽号叶子（slot1 已被覆写）/ 不完整对偶
			}
			if (LeafN == 2 && Leaf.Size % sizeof(Element) != 0) {
				// 非序结构（UInt 等）：不是 {语境键, 参数名} 叶，跳过
				continue;
			}
			if (LeafN > 2) {
				RecursionTransformSolutionParameterInformationFunction(Domain, Leaf);
				continue;
			}
			{
				Element& LeafSlot1 = GetEleOrder(Leaf,  1);
				GetEleOrder(ParaPair,  0) |= LeafSlot1;
				GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  SL_MapParameter);
				SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

				if (GetUIntElement(UIntElement) != UINT_MAX) {
					GetEleOrder(ParaPair,  0) |= UIntElement;
					GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  SL_MapParameter);
					ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, Information);

					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  midI),  1));
					// 物化边界深拷贝：Information 是字典条目的 |= 视图，
					// CopyElementFunction 仅拷顶层缓冲使叶 slot1 子元素与
					// 参数字典共享 KeySpace——树/字典各自释放即双重释放。
					DeepCopyElementFunction(Information, GetEleOrder(GetEleOrder(Range,  midI),  1));

					ZeroElementFunction(EmptyElement, Information);
				}
				else {
					Element ExcElement;
					throw ExcElement;
				}
			}
		}

		return true;
	}

	Map RecursionTransformSolutionParameterInformation(&SolutionLanguageExplainManager, &ElementOrderSet, RecursionTransformSolutionParameterInformationFunction);

	bool TransformSolutionParameterInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;
		using namespace SolutionLanguageExplainManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);

		Element ActiveNode;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_FirstMap),  SLNO_Parameter),  SLNO_End));
		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

		}

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_SecoundMap),  SLNO_Parameter),  SLNO_End));

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

		}

		/*

		FirstUntractableQuestionFlowMapFunction(GetEleOrder(Range,  SL_FirstMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstTractableQuestionFlowMapFunction(GetEleOrder(Range,  SL_FirstMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstPendingQuestionFlowMapFunction(GetEleOrder(Range,  SL_FirstMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_FirstMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstUntractableQuestionFlowMapFunction(GetEleOrder(Range,  SL_SecoundMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstTractableQuestionFlowMapFunction(GetEleOrder(Range,  SL_SecoundMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstPendingQuestionFlowMapFunction(GetEleOrder(Range,  SL_SecoundMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode,  RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder,  0) |= NodeAddress;
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Range,  SL_SecoundMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		*/

		return true;
	}

	Map TransformSolutionParameterInformation(&NullElementSet, &SolutionLanguageExplainManager, TransformSolutionParameterInformationFunction);

	bool SolutionLanguageNodeOrderMapInformationToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		Element Node;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_PageSize));

		unsigned int midI;

		unsigned int StreamSize;
		StreamSize = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			StreamSize += sizeof(unsigned int) + GetEleOrder(Node,  MapInformation).Size;

			ZeroElementFunction(EmptyElement, Node);
		}

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = End;

		GetUIntElement(Offset) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			GetEleOrder(ParaPair,  0) |= GetEleOrder(Node,  MapInformation);
			GetEleOrder(ParaPair,  1) |= Offset;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(Offset) += sizeof(unsigned int) + GetEleOrder(Node,  MapInformation).Size;

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map SolutionLanguageNodeOrderMapInformationToData(&SolutionLanguageNodeOrder, &NullElementSet, SolutionLanguageNodeOrderMapInformationToDataFunction);

	bool DataConstructSolutionLanguageNodeOrderMapInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		unsigned int NodeNumber;

		NodeNumber = *(unsigned int*)Domain.KeySpace;

		unsigned int midI;

		Element NodeElement;

		GetUIntElement(Offset) = sizeof(unsigned int);

		for (midI = 0; midI < NodeNumber; midI++) {
			LoginSolutionLanguageNodeOrderFunction(Range, UIntElement);
			
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, NodeElement);

			GetEleOrder(ParaOrder,  0) |= Domain;
			GetEleOrder(ParaOrder,  1) |= Offset;
			StreamGetElementFunction(ParaOrder, GetEleOrder(NodeElement,  MapInformation));

			GetUIntElement(Offset) += GetEleOrder(NodeElement,  MapInformation).Size + sizeof(unsigned int);

			ZeroElementFunction(EmptyElement, NodeElement);
		}

		return true;
	}

	Map DataConstructSolutionLanguageNodeOrderMapInformation(&StreamSet, &SolutionLanguageNodeOrder, DataConstructSolutionLanguageNodeOrderMapInformationFunction);

	bool SolutionLanguageNodeOrderInsideLinkToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Node;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_PageSize));

		unsigned int midI, midJ;
		unsigned int Offset;

		unsigned int UIntNumber = 0;
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			UIntNumber++;

			UIntNumber += GetEleOrderSize(GetEleOrder(Node,  AntecedentQuestionOrder));

			UIntNumber++;

			UIntNumber += GetEleOrderSize(GetEleOrder(Node,  PostQuestionOrder));

			ZeroElementFunction(EmptyElement, Node);
		}

		UIntNumber *= sizeof(unsigned int);

		GetUIntElement(UIntElement) = UIntNumber;
		ResizeElementFunction(UIntElement, Range);

		Offset = 0;
		
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			((unsigned int*)Range.KeySpace)[Offset++] = GetEleOrderSize(GetEleOrder(Node,  AntecedentQuestionOrder));
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node,  AntecedentQuestionOrder)); midJ++) {
				((unsigned int*)Range.KeySpace)[Offset++] = GetUIntElement(GetEleOrder(GetEleOrder(Node,  AntecedentQuestionOrder),  midJ));
			}

			((unsigned int*)Range.KeySpace)[Offset++] = GetEleOrderSize(GetEleOrder(Node,  PostQuestionOrder));
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node,  PostQuestionOrder)); midJ++) {
				((unsigned int*)Range.KeySpace)[Offset++] = GetUIntElement(GetEleOrder(GetEleOrder(Node,  PostQuestionOrder),  midJ));
			}

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map SolutionLanguageNodeOrderInsideLinkToData(&SolutionLanguageNodeOrder, &NullElementSet, SolutionLanguageNodeOrderInsideLinkToDataFunction);

	bool DataConstructSolutionLanguageNodeOrderInsideLinkFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		// Empty/short node-order guard (damaged archive first-map): bail out
		// before dereferencing Range[SLNO_Parameter][SLNO_End].
		bool StructOk = ElementOrderSetTest(Range, ElementOrderSet) &&
			GetEleOrderSize(Range) > SLNO_Parameter &&
			ElementOrderSetTest(GetEleOrder(Range,  SLNO_Parameter), ElementOrderSet) &&
			GetEleOrderSize(GetEleOrder(Range,  SLNO_Parameter)) > SLNO_End;
		if (!StructOk) {
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End));

		unsigned int midI, midJ;
		unsigned int Offset = 0;
		unsigned int OrderSize;

		Element Node;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			OrderSize = ((unsigned int*)Domain.KeySpace)[Offset++];

			GetUIntElement(UIntElement) = OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Node,  AntecedentQuestionOrder));
			for (midJ = 0; midJ < OrderSize; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Node,  AntecedentQuestionOrder),  midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(Node,  AntecedentQuestionOrder),  midJ)) = ((unsigned int*)Domain.KeySpace)[Offset++];
			}

			OrderSize = ((unsigned int*)Domain.KeySpace)[Offset++];

			GetUIntElement(UIntElement) = OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Node,  PostQuestionOrder));
			for (midJ = 0; midJ < OrderSize; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Node,  PostQuestionOrder),  midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(Node,  PostQuestionOrder),  midJ)) = ((unsigned int*)Domain.KeySpace)[Offset++];
			}
			
			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map DataConstructSolutionLanguageNodeOrderInsideLink(&StreamSet, &SolutionLanguageNodeOrder, DataConstructSolutionLanguageNodeOrderInsideLinkFunction);

	bool SolutionLanguageNodeOrderStateToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Node;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_PageSize));

		unsigned int midI;

		unsigned int StreamSize;
		StreamSize = sizeof(unsigned int) * End;

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			((unsigned int*)Range.KeySpace)[midI] = GetUIntElement(GetEleOrder(Node,  MapActiveState));

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map SolutionLanguageNodeOrderStateToData(&SolutionLanguageNodeOrder, &NullElementSet, SolutionLanguageNodeOrderStateToDataFunction);

	bool DataConstructSolutionLanguageNodeOrderStateFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		// Empty/short node-order guard: bail before Range[Parameter][End] deref.
		bool StructOk = ElementOrderSetTest(Range, ElementOrderSet) &&
			GetEleOrderSize(Range) > SLNO_Parameter &&
			ElementOrderSetTest(GetEleOrder(Range,  SLNO_Parameter), ElementOrderSet) &&
			GetEleOrderSize(GetEleOrder(Range,  SLNO_Parameter)) > SLNO_End;
		if (!StructOk) {
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End));

		unsigned int midI;

		Element Node;

		// State stream may be absent/short on damaged archives - clamp to
		// available uint count and skip unreadable nodes (null KeySpace guard).
		unsigned int Avail = (Domain.KeySpace != nullptr) ?
			Domain.Size / sizeof(unsigned int) : 0;
		if (End > Avail) End = Avail;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			if (Node.KeySpace != nullptr) {
				GetUIntElement(GetEleOrder(Node,  MapActiveState)) = ((unsigned int*)Domain.KeySpace)[midI];
			}

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map DataConstructSolutionLanguageNodeOrderState(&StreamSet, &SolutionLanguageNodeOrder, DataConstructSolutionLanguageNodeOrderStateFunction);

	bool RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) += sizeof(unsigned int);

		unsigned int midI;

		// 叶子判据必须是**子键个数为 0**，不能是 Domain.Size == 0。
		// 本元素是「序表（0..n-1）+ 叶子键值（下标 1）」的杂合体：
		// 叶片形（裸名）由 NewOrderedPairFunction 建出 Size=sizeof(Element)*2，
		// 而 `( )` 空参数组 / 单元素组由 UIntNewElementOrderFunction 建出
		// Size=0（0 元素）或 sizeof(Element)（1 元素）—— 后者 Size!=0 却不是序表，
		// 旧判据会走进 for 循环、对叶子键值做 ElementOrderSetTest 而 throw，
		// 于是「显式写出 `( )` 的空参数节点」在 ws.sol.archive 里整体失败（实测）。
		if (GetEleOrderSize(Domain) == 0) {
			// KeySpace 为空说明这是一棵**未初始化的空树**（后图的 RangeTree 常见）：
			// 此时不存在下标 1 的叶子键值，直接按"空叶子"计长——
			// 不加这层判断会解引用 nullptr（GetEleOrder 是裸指针运算），
			// 表现是 stage_lan 抛异常且日志里毫无线索。
			unsigned int KeySize = Domain.KeySpace != nullptr ?
				GetEleOrder(Domain,  1).Size : 0;
			GetUIntElement(Range) += KeySize + sizeof(unsigned int);
			return true;
		}

		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			if (ElementOrderSetTest(GetEleOrder(Domain,  midI), ElementOrderSet)) {
				RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(GetEleOrder(Domain,  midI), Range);
			}
			else {
				Element ExcElement;
				throw ExcElement;
			}
		}

		return true;
	}

	Map RecursionSolutionLanguageNodeOrderParameterDataLengthCalculate(&ElementOrderSet, &UIntSet, RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction);

	bool RecursionSolutionLanguageNodeOrderParameterToDataFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		// 空树（Domain[0].KeySpace == 空）没有叶子键值可写：
		// 与长度计算同口径按"空叶子"处理（写一个长度 0 的槽，不碰 Domain[0] 下标 1）。
		if (GetEleOrder(Domain,  0).KeySpace == nullptr) {
			*((unsigned int*)(Range.KeySpace + GetUIntElement(GetEleOrder(Domain,  1)))) = 0;

			GetUIntElement(GetEleOrder(Domain,  1)) += sizeof(unsigned int);

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(GetEleOrder(Domain,  1)) += sizeof(unsigned int);

			return true;
		}

		*((unsigned int*)(Range.KeySpace + GetUIntElement(GetEleOrder(Domain,  1)))) = GetEleOrderSize(GetEleOrder(Domain,  0));

		GetUIntElement(GetEleOrder(Domain,  1)) += sizeof(unsigned int);

		// 与长度计算同口径：叶子 = 子键个数为 0（见 DataLengthCalculate 的说明）。
		if (GetEleOrderSize(GetEleOrder(Domain,  0)) == 0) {
			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(Domain,  0),  1);
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(GetEleOrder(Domain,  1)) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain,  0),  1).Size;

			return true;
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain,  0)); midI++) {
			if (ElementOrderSetTest(GetEleOrder(GetEleOrder(Domain,  0),  midI), ElementOrderSet)) {

				GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(Domain,  0),  midI);
				GetEleOrder(ParaPair,  1) |= GetEleOrder(Domain,  1);
				RecursionSolutionLanguageNodeOrderParameterToDataFunction(ParaPair, Range);
			}
			else {
				Element ExcElement;
				throw ExcElement;
			}
		}

		return true;
	}

	Map RecursionSolutionLanguageNodeOrderParameterToData(&OrderedPairSet, &StreamSet, RecursionSolutionLanguageNodeOrderParameterToDataFunction);

	bool RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int OrderSize;
		OrderSize = *((unsigned int*)(GetEleOrder(Domain,  0).KeySpace + GetUIntElement(GetEleOrder(Domain,  1))));

		GetUIntElement(GetEleOrder(Domain,  1)) += sizeof(unsigned int);

		if (OrderSize == 0) {
			NewOrderedPairFunction(EmptyElement, Range);

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Domain,  0);
			GetEleOrder(ParaOrder,  1) |= GetEleOrder(Domain,  1);
			StreamGetElementFunction(ParaOrder, GetEleOrder(Range,  1));

			Element* EleTest = &GetEleOrder(Range,  1);

			GetUIntElement(GetEleOrder(Domain,  1)) += GetEleOrder(Range,  1).Size + sizeof(unsigned int);

			Range.Size = 0;
		}
		else {
			GetUIntElement(UIntElement) = OrderSize;
			UIntNewElementOrderFunction(UIntElement, Range);

			unsigned int midI;
			for (midI = 0; midI < OrderSize; midI++) {
				RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(Domain, GetEleOrder(Range,  midI));
			}
		}

		return true;
	}

	Map RecursionDataConstructSolutionLanguageNodeOrderParameter(&OrderedPairSet, &NullElementSet, RecursionDataConstructSolutionLanguageNodeOrderParameterFunction);

	bool SolutionLanguageNodeOrderDomainParameterToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		GetUIntElement(Offset) = 0;

		Element Node;

		unsigned int midI;
		unsigned int NodeNumber = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLNO_Parameter),  SLNO_End));

		for (midI = 0; midI < NodeNumber; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(GetEleOrder(Node,  DomainTree), Offset);
			RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(GetEleOrder(Node,  RangeTree), Offset);

			ZeroElementFunction(EmptyElement, Node);
		}

		ResizeElementFunction(Offset, Range);

		GetUIntElement(Offset) = 0;

		for (midI = 0; midI < NodeNumber; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Node,  DomainTree);
			GetEleOrder(ParaOrder,  1) |= Offset;
			RecursionSolutionLanguageNodeOrderParameterToDataFunction(ParaOrder, Range);

			GetEleOrder(ParaOrder,  0) |= GetEleOrder(Node,  RangeTree);
			GetEleOrder(ParaOrder,  1) |= Offset;
			RecursionSolutionLanguageNodeOrderParameterToDataFunction(ParaOrder, Range);

			ZeroElementFunction(ParaOrder, Node);
		}

		return true;
	}

	Map SolutionLanguageNodeOrderDomainParameterToData(&SolutionLanguageNodeOrder, &NullElementSet, SolutionLanguageNodeOrderDomainParameterToDataFunction);

	bool DataConstructSolutionLanguageNodeOrderDomainParameterFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLNO_Parameter),  SLNO_End));

		unsigned int midI;

		Element ParaDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaDomain);
		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		GetEleOrder(ParaDomain,  0) |= Domain;
		GetEleOrder(ParaDomain,  1) |= Offset;

		Element Node;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder,  0) |= UIntElement;
			GetEleOrder(ParaOrder,  1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(ParaDomain, GetEleOrder(Node,  DomainTree));

			RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(ParaDomain, GetEleOrder(Node,  RangeTree));

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map DataConstructSolutionLanguageNodeOrderDomainParameter(&StreamSet, &SolutionLanguageNodeOrder, DataConstructSolutionLanguageNodeOrderDomainParameterFunction);

	bool SolutionLanguageParameterDictionariesToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		
		unsigned int End;
		unsigned int Length;
		unsigned int midI;
		unsigned int PageSize;

		End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_End));
		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_PageSize));

		Length = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			Length += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName).Size;

			Length += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_BaseInformation).Size;

			Length += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ContextInformation).Size;

			Length += sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = End;
		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName);
			GetEleOrder(ParaPair,  1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName).Size;

			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_BaseInformation);
			GetEleOrder(ParaPair,  1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_BaseInformation).Size;

			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ContextInformation);
			GetEleOrder(ParaPair,  1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ContextInformation).Size;

			*(unsigned int*)(Range.KeySpace + GetUIntElement(UIntElement)) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain,  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_LoginOutState));

			GetUIntElement(UIntElement) += sizeof(unsigned int);
		}

		return true;
	}

	Map SolutionLanguageParameterDictionariesToData(&SolutionLanguageParameterDictionaries, &NullElementSet, SolutionLanguageParameterDictionariesToDataFunction);

	bool SolutionLanguageExplainManagerConstructContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ContextElement;

		unsigned int End;
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_MapParameter),  SLPD_Parameter),  SLPD_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MapParameter);
			ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextElement);

			GetEleOrder(ParaPair,  0) |= ContextElement;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MPContext);
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);
			
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				LoginSolutionLanguageContextDictionariesFunction(ContextElement, GetEleOrder(Range,  SL_MPContext));
			}

			ZeroElementFunction(EmptyElement, ContextElement);
		}

		return true;
	}

	Map SolutionLanguageExplainManagerConstructContextDictionaries(&NullElementSet, &SolutionLanguageExplainManager, SolutionLanguageExplainManagerConstructContextDictionariesFunction);

	bool SolutionLanguageContextDictionariesToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLCD_Parameter),  SLCD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLCD_Parameter),  SLCD_PageSize));

		unsigned int Length;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Length = sizeof(unsigned int);

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			Length += GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLCD_Order),  midI / PageSize),  (midI % PageSize) * SLCD_OrderSize + SLCD_Information).Size + sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)(Range.KeySpace) = End;

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLCD_Order),  midI / PageSize),  (midI % PageSize) * SLCD_OrderSize + SLCD_Information);
			GetEleOrder(ParaPair,  1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Domain,  SLCD_Order),  midI / PageSize),  (midI % PageSize) * SLCD_OrderSize + SLCD_Information).Size;
		}

		return true;
	}

	Map SolutionLanguageContextDictionariesToData(&SolutionLanguageContextDictionaries, &NullElementSet, SolutionLanguageContextDictionariesToDataFunction);

	bool SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace DomainInformationLoginoutTypeName;
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element StateUInt;
		NewUIntElementFunction(EmptyElement, StateUInt);

		Element Information;

		unsigned int LoginNumber, LogoutNumber;

		LoginNumber = 0;
		LogoutNumber = 0;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_MapParameter),  SLPD_Parameter),  SLPD_PageSize));

		unsigned int midI;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_MapParameter),  SLPD_Parameter),  SLPD_End));

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MapParameter);

			ReadStateSolutionLanguageParameterDictionariesFunction(ParaPair, StateUInt);

			switch (GetUIntElement(StateUInt)) {
			case Login_Type:
				LoginNumber++;
				break;
			case Logout_Type:
				LogoutNumber++;
				break;
			case LoginOut_Type:
				LoginNumber++;
				LogoutNumber++;
				break;
			}
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SL_LoginInformation),  LIOID_Number)) = LoginNumber;
		GetUIntElement(UIntElement) = LoginNumber;
		UIntNewElementOrderFunction(UIntElement,
			GetEleOrder(GetEleOrder(Range,  SL_LoginInformation),  LIOID_Order));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SL_LogoutInformation),  LIOID_Number)) = LogoutNumber;
		GetUIntElement(UIntElement) = LogoutNumber;
		UIntNewElementOrderFunction(UIntElement,
			GetEleOrder(GetEleOrder(Range,  SL_LogoutInformation),  LIOID_Order));

		LoginNumber = 0;
		LogoutNumber = 0;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair,  0) |= UIntElement;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MapParameter);

			ReadStateSolutionLanguageParameterDictionariesFunction(ParaPair, StateUInt);

			switch (GetUIntElement(StateUInt)) {
			case Login_Type:
				Information |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range,  SL_MapParameter),  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName);

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_LoginInformation),  LIOID_Order),  LoginNumber));

				ZeroElementFunction(EmptyElement, Information);

				LoginNumber++;
				break;
			case Logout_Type:
				Information |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range,  SL_MapParameter),  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName);

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_LogoutInformation),  LIOID_Order),  LogoutNumber));

				ZeroElementFunction(EmptyElement, Information);

				LogoutNumber++;
				break;
			case LoginOut_Type:
				Information |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range,  SL_MapParameter),  SLPD_Order),  midI / PageSize), (midI % PageSize) * SLPD_OrderSize), SLPD_ParameterName);

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_LoginInformation),  LIOID_Order),  LoginNumber));
				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_LogoutInformation),  LIOID_Order),  LogoutNumber));

				ZeroElementFunction(EmptyElement, Information);

				LoginNumber++;
				LogoutNumber++;

				break;
			}
		}

		return true;
	}

	Map SolutionLanguageExplainManagerConstructLoginOutDictionaries(&NullElementSet, &SolutionLanguageExplainManager, SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction);

	bool IntentionalityObjectConstructSolutionLanguageExplainManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element CoreKRSSuperIndex;

		Element ActiveSuperIndex;

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		
		return true;
	}

	Map IntentionalityObjectConstructSolutionLanguageExplainManager(&IntentionalityObjectSet, &SolutionLanguageExplainManager, IntentionalityObjectConstructSolutionLanguageExplainManagerFunction);

	namespace UnlimitedContextDictionaries {
		const char* UnlimitedContextName = "Unlimited";
	}

	bool SolutionLanguageContextDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele,  SLCD_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele,  SLCD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele,  SLCD_Parameter)) == 3) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLCD_Parameter),  SLCD_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLCD_Parameter),  SLCD_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele,  SLCD_Parameter),  SLCD_PageSize), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set SolutionLanguageContextDictionaries(EmptyElement, SolutionLanguageContextDictionariesTest);

	bool NewSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLCD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize)) = 16;

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLCD_Order));

		GetUIntElement(UIntElement) = PageSize * SLCD_OrderSize;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize)); midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range,  SLCD_Order),  midI));
		}

		return true;
	}

	Map NewSolutionLanguageContextDictionaries(&NullElementSet, &NullElementSet, NewSolutionLanguageContextDictionariesFunction);

	bool SelectSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLCD_Parameter),  SLCD_PageSize));

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLCD_Parameter),  SLCD_End));

		unsigned int Address;

		GetEleOrder(ParaPair,  0) |= GetEleOrder(Domain,  0);
		while (1) {
			if (Start >= End) {
				break;
			}

			Address = (Start + End) / 2;

			// 行首槽与信息槽是**两层**：页→行(扁平槽号)→信息槽。
			// 此前把两者加在同一层，取到的是"整行"而非"名字"
			// 键因此对不上。
			GetEleOrder(ParaPair,  1) |= GetEleOrder(
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLCD_Order),  Address / PageSize),
					(Address % PageSize) * SLCD_OrderSize),
				SLCD_Information);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement) == true) {
				GetUIntElement(Range) = Address;
				return true;
			}
			StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = Address;
			}
			else {
				Start = Address + 1;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectSolutionLanguageContextDictionaries(&OrderedPairSet, &UIntSet, SelectSolutionLanguageContextDictionariesFunction);

	bool LoginSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair,  0) |= Domain;
		GetEleOrder(ParaPair,  1) |= Range;
		SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			return true;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End));

		if (End % PageSize == 0 && End / PageSize == GetEleOrderSize(GetEleOrder(Range,  SLCD_Order))) {
			Element NewOrder;

			// ★ 旧页数必须在搬第一页之前固定。
			// `&=` 会置空源元素（`Ele.Size = 0; Ele.KeySpace = 0;`），
			// 若循环边界写成在条件里反复求值 `GetEleOrderSize(旧页表)`，
			// 旧表 `Size` 一旦被扰动，边界就跟着变，未搬走的页当场丢失。
			// 实测：修复前同一字典页 0 的 `Size` 大量读出垃圾值
			// （`[CDW] pg0sz=140694538682880`，22 次里 15 次），
			// 修复后稳定为 512（22 次全部正确）。
			unsigned int OldPages = (unsigned)GetEleOrderSize(GetEleOrder(Range, SLCD_Order));

			GetUIntElement(UIntElement) = OldPages +
				GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize));

			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < OldPages; midI++) {
				GetEleOrder(NewOrder,  midI) &= GetEleOrder(GetEleOrder(Range,  SLCD_Order),  midI);
			}

			GetUIntElement(UIntElement) = PageSize * SLCD_OrderSize;
			for (; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder,  midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLCD_Order));
			GetEleOrder(Range,  SLCD_Order) &= NewOrder;
		}

		// ★ 语境名必须写进行的 `SLCD_Information` **子槽**，不能写进行本身。
		// 与参数名字典同一个错误：旧写法把名字流直接拷到整行上，把
		// `{SLCD_Information, SLCD_SuperIndex}` 的序替换成了
		// `{Size = 名字长度, KeySpace = 名字缓冲}`。此后按名二分查找读到的
		// 永远是垃圾（实测 [CD] r0sz=4 n0sz=5063489），工厂因此一个语境都
		// 查不到、叶子第一半恒为空。
		{
			Element& CtxRow = GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_Order),
				End / PageSize), (End % PageSize) * SLCD_OrderSize);
			if (CtxRow.KeySpace == nullptr || GetEleOrderSize(CtxRow) < SLCD_OrderSize) {
				Element RowShape;
				GetUIntElement(UIntElement) = SLCD_OrderSize;
				UIntNewElementOrderFunction(UIntElement, RowShape);
				ReleaseElementFunction(EmptyElement, CtxRow);
				CtxRow &= RowShape;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(CtxRow, SLCD_Information));
			CopyElementFunction(Domain, GetEleOrder(CtxRow, SLCD_Information));
			// ★ 超索引必须和名字**在同一次登录里**写进同一行。
			//
			// 旧实现只写 `SLCD_Information`，槽 1（`SLCD_SuperIndex`）一直是
			// `{Size=垃圾, KeySpace=nullptr}`：语境能按名命中，却读不出超索引
			// （实测 `[CDR] addr=4 inf=Engine#0 infks=1 supks=0`，
			// 绑定侧 `[CE] src sz=0 ks=0`，参数照样绑成空元素）。
			//
			// 也不能"登录后再按行号补写"：本函数末尾会
			// `Sort...ContextDictionaries` 重排行序，登录时记下的序号与
			// 之后按名命中的行号不是同一个数（实测写入侧 `row=6`、
			// 绑定侧 `hit=4`）。写进同一行、由 `Sort` 整行搬移，
			// 编号才始终自洽。
			//
			// 具名语境（`.lan` 里 `<名> SuperIndex <n>`）会在本函数返回后
			// 用 `UIntToSuperIndexFunction` 覆盖该槽，这里给的是默认值。
			if (GetEleOrder(CtxRow, SLCD_SuperIndex).KeySpace == nullptr) {
				Element DefSI;
				NewUIntElementFunction(EmptyElement, DefSI);
				// `Unlimited` 语义："不同的语境名允许指向同一个语境"，
				// 默认即固定语境超索引 0xFF00（`BootstrapInspireContext::ContextSI`；
				// 本层不依赖 Bootstrap，按值引用并在此注明出处）。
				GetUIntElement(DefSI) = 0xFF00u;
				UIntToSuperIndexFunction(DefSI, GetEleOrder(CtxRow, SLCD_SuperIndex));
				ReleaseElementFunction(EmptyElement, DefSI);
			}
		}


		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End))++;

		// è¯­å¢å­å¸çè¯»åè·¯å¾ `Select...ContextDictionaries`
		// æ¯**äºåæ¥æ¾**ï¼èæ¬å½æ°ä¸ç´åªè¿½å ãä»ä¸æåºã
		// äºæ¯é¤äºç¬¬ 0 æ¡ï¼å¡æ¯æ¥è¯¢çé½å¾ `UINT_MAX`ï¼
		// éå¥è·¯å¾å æ­¤æ¿ä¸å°è¯­å¢ SIï¼æ´ä¸ªåæ°æ¥ç©ºå¼ã
		// å®æµï¼åä¸æ¹é¡¹æ `{ContextSI, åå­}` è¯» EES è½å½ä¸­ï¼
		// èæè¯­å¢å­å¸ `Select` å¨é¨ `hit=UINT_MAX`ã
		SortSolutionLanguageContextDictionariesFunction(EmptyElement, Range);

		// 语境字典**保持插入顺序**，不排序。
		//
		// 归档是"按当前行序"写的：`SolutionLanguageContextDictionariesToData`
		// 遍历 0..End 依次写名字，反序列化 `DataConstruct...` 再依次 Login
		// 读回来。插入即排序会让读回时的游标与写下的偏移错位
		// （实测 `StreamGetElementFunction` 读到流尾外，daemon 直接 AV）。
		// 二分查找要求有序这件事由**查找方**负责，不能靠写入路径隐式排序
		// 破坏归档布局。

		return true;
	}

	Map LoginSolutionLanguageContextDictionaries(&StreamSet, &SolutionLanguageContextDictionaries, LoginSolutionLanguageContextDictionariesFunction);

	bool LoginUnlimitedSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace SolutionLanguageContextDictionaries_Struct;
		using namespace DomainInformationTypeName;

		// Unlimited 语境的权威语义（用户口径）：
		//
		//   `.pi` 的语境列写 Unlimited，表示**该参数不属于任何人为命名的语境**。
		//   此时引擎要为它**自动分配一个语境名**（在语境字典里能和别的参数
		//   区分开），而这些不同的语境名**允许指向同一个语境**（超索引相同）。
		//   要点：是「参数名被加工成语境名」，不是「参数名本身就是语境名」。
		//
		// 数据结构事实（决定了这里只能这么做）：
		//   · `.pi` 解析 Unlimited 时把 SLPD_ContextInformation 写成 EmptyElement；
		//   · 语境字典行 = {SLCD_Information: 语境名流, SLCD_SuperIndex: 超索引}；
		//   · 工厂后面按 SLPD_ContextInformation 去语境字典查超索引，
		//     所以**写回**与**登记**必须用同一个名字，否则工厂必然查不到。
		//
		// 实现要点：两遍扫描。
		//   第 1 遍只探测：为每个 Unlimited 参数算出「参数名#序号」这个未被占用的
		//               语境名，并暂存。
		//   第 2 遍统一写回 + 登记。
		// 不能边探测边 Login：Login 会扩容并重排语境字典的页表，同一遍里后续
		// 的 Select 读到的是位移过的行，探测结果就不可信了。

		unsigned int PDPageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_PageSize));
		unsigned int PDEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLPD_Parameter),  SLPD_End));
		if (PDPageSize == 0) return true;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		// ── 第 1 遍：为每个 Unlimited 参数行算出语境名 ────────────────────
		struct UnlimitedPick { unsigned int Row; Element Name; };
		std::vector<UnlimitedPick> Picks;

		for (unsigned int midI = 0; midI < PDEnd; midI++) {
			Element& Row = GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PDPageSize);
			unsigned int Off = (midI % PDPageSize) * SLPD_OrderSize;

			// 只处理「语境未指定」的行：ContextInformation 为空 == Unlimited。
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Row, Off), SLPD_ContextInformation), NullElementSet)) {
				continue;
			}
			// Empty 类型行是空声明，不参与语境分配。
			if (GetUIntElement(GetEleOrder(GetEleOrder(Row, Off), SLPD_BIType)) == Empty_Type) {
				continue;
			}

			Element& NameE = GetEleOrder(GetEleOrder(Row, Off), SLPD_ParameterName);
			if (NameE.KeySpace == nullptr || NameE.Size == 0) {
				continue;
			}
			std::string BaseName;
			BaseName.assign(NameE.KeySpace,
				NameE.KeySpace[NameE.Size - 1] == 0 ? NameE.Size - 1 : NameE.Size);

			// 加工候选名并探测占用；'#' 分隔避免与用户真声明的 `Got0` 撞车。
			bool Found = false;
			for (unsigned int Seq = 0; Seq < 1000; Seq++) {
				std::string Cand = BaseName + "#" + std::to_string(Seq);
				Element StrE, CandStream;
				NewStringFunction(EmptyElement, StrE);
				GetStringElement(StrE) = Cand;
				StringToStreamFunction(StrE, CandStream);
				ReleaseStringFunction(EmptyElement, StrE);

				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));
				GetEleOrder(ParaPair,  0) |= CandStream;
				GetEleOrder(ParaPair,  1) |= Range;
				SelectSolutionLanguageContextDictionariesFunction(ParaPair, Address);
				bool Taken = GetUIntElement(Address) != UINT_MAX;
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair,  1));

				// 已被本轮先前的参数占用也算占用（第 1 遍不写字典，
				// 所以要同时查已暂存的 picks）。
				if (!Taken) {
					for (size_t pi = 0; pi < Picks.size(); pi++) {
						if (Picks[pi].Name.KeySpace == nullptr) continue;
						if (Picks[pi].Name.Size != CandStream.Size) continue;
						if (memcmp(Picks[pi].Name.KeySpace, CandStream.KeySpace,
							CandStream.Size) == 0) { Taken = true; break; }
					}
				}

				if (!Taken) {
					UnlimitedPick P;
					P.Row = midI;
					ZeroElementFunction(EmptyElement, P.Name);
					CopyElementFunction(CandStream, P.Name);
					Picks.push_back(P);
					Found = true;
					ReleaseElementFunction(EmptyElement, CandStream);
					break;
				}
				ReleaseElementFunction(EmptyElement, CandStream);
			}
			if (!Found) {
				fprintf(stderr, "[CTXALLOC] param=%.40s 无法分配语境名（1000 次探测全被占用）%c",
					BaseName.c_str(), 10);
				fflush(stderr);
			}
		}

		// ── 第 2 遍：写回 SLPD_ContextInformation，并把同一个名字登记进语境字典 ──
		for (size_t pi = 0; pi < Picks.size(); pi++) {
			unsigned int midI = Picks[pi].Row;
			Element& Row = GetEleOrder(GetEleOrder(Domain,  SLPD_Order),  midI / PDPageSize);
			unsigned int Off = (midI % PDPageSize) * SLPD_OrderSize;

			// 写回：该参数从此只认这个加工名（工厂按它查语境字典）。
			Element& CtxSlot = GetEleOrder(GetEleOrder(Row, Off), SLPD_ContextInformation);
			ZeroElementFunction(EmptyElement, CtxSlot);
			DeepCopyElementFunction(Picks[pi].Name, CtxSlot);

			// 登记：必须用同一个名字，保证后续 Select 必能命中。
			// 超索引由 `Login...ContextDictionaries` 在同一次写入里补上，
			// 随 `Sort` 整行搬移，不需要在这里按行号回填。
			LoginSolutionLanguageContextDictionariesFunction(Picks[pi].Name, Range);

			if (SL_DiagOn()) {
				Element& NmE = GetEleOrder(GetEleOrder(Row, Off), SLPD_ParameterName);
				unsigned int NL = (NmE.KeySpace != nullptr && NmE.Size > 0)
					? ((unsigned)NmE.Size < 40u ? (unsigned)NmE.Size : 40u) : 0u;
				unsigned int CL = (Picks[pi].Name.KeySpace != nullptr && Picks[pi].Name.Size > 0)
					? ((unsigned)Picks[pi].Name.Size < 40u ? (unsigned)Picks[pi].Name.Size : 40u) : 0u;
				fprintf(stderr, "[CTXALLOC] param=%.*s -> ctx=%.*s%c",
					(int)NL, NmE.KeySpace != nullptr ? NmE.KeySpace : "",
					(int)CL, Picks[pi].Name.KeySpace != nullptr ? Picks[pi].Name.KeySpace : "", 10);
				fflush(stderr);
			}
		}

		for (size_t pi = 0; pi < Picks.size(); pi++) {
			ZeroElementFunction(EmptyElement, Picks[pi].Name);
		}

		ReleaseElementFunction(EmptyElement, Address);
		ReleaseElementFunction(EmptyElement, ParaPair);
		return true;
	}

	Map LoginUnlimitedSolutionLanguageContextDictionaries(&SolutionLanguageParameterDictionaries, &SolutionLanguageContextDictionaries, LoginUnlimitedSolutionLanguageContextDictionariesFunction);

	bool ReadSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLCD_Parameter),  SLCD_PageSize));

		// ★ 必须**两步**取：先取行，再取行内的 `SLCD_SuperIndex` 子槽。
		//
		// 旧写法一步取 `GetEleOrder(页, 行偏移*OrderSize + SuperIndex)`，
		// 数学上与两步等价，实测**不等价**：
		//
		//   [CMP] adr=12 off=24 one=0/0000000000000000
		//                twoRow=32/000002290DE16260 two=2/000002290DD7E320 eq=0
		//
		// 同一个 `addr`，一步取到空，两步取到 2 字节超索引。
		// 而逐行 dump（同样两步）25 行全部 `supks=1 supsz=2`。
		// 也就是说页里的 `Element` 并非"行槽扁平铺开"：行是**独立分配的
		// 2 槽子序**（`Size=32`，自己的 `KeySpace`），页里放的是**行描述符**。
		// 一步取法把"行描述符"当成了"行内子槽"，于是永远读到空。
		{
			Element& Pg = GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLCD_Order),
				Address / PageSize);
			Element& Rw = GetEleOrder(Pg, (Address % PageSize) * SLCD_OrderSize);
			Range |= GetEleOrder(Rw, SLCD_SuperIndex);
		}
		if (SL_DiagOn()) {
			Element& D1 = GetEleOrder(Domain, 1);
			size_t D1Sz = D1.Size;
			int D1Ks = D1.KeySpace != nullptr ? 1 : 0;
			Element& PgD = GetEleOrder(GetEleOrder(D1, SLCD_Order), Address / PageSize);
			Element& RwD = GetEleOrder(PgD, (Address % PageSize) * SLCD_OrderSize);
			Element& Src = GetEleOrder(RwD, SLCD_SuperIndex);
			size_t SrcSz = Src.Size;
			int SrcKs = Src.KeySpace != nullptr ? 1 : 0;
			size_t DstSz = Range.Size;
			fprintf(stderr, "[CRD] addr=%u ps=%u srcks=%d srcsz=%zu dstsz=%zu d1ks=%d d1sz=%zu%c",
				Address, PageSize, SrcKs, SrcSz, DstSz, D1Ks, D1Sz, 10);
			fflush(stderr);
		}

		return true;
	}

	Map ReadSolutionLanguageContextDictionaries(&OrderedPairSet, &NullElementSet, ReadSolutionLanguageContextDictionariesFunction);

	bool GetSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain,  1),  SLCD_Parameter),  SLCD_PageSize));

		// 两步取，理由同 `Read...`：页里放的是行描述符，不是扁平的行槽。
		{
			Element& Pg = GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLCD_Order),
				Address / PageSize);
			Element& Rw = GetEleOrder(Pg, (Address % PageSize) * SLCD_OrderSize);
			Range &= GetEleOrder(Rw, SLCD_SuperIndex);
		}

		return true;
	}

	Map GetSolutionLanguageContextDictionaries(&OrderedPairSet, &NullElementSet, GetSolutionLanguageContextDictionariesFunction);

	bool PutSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain,  0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		// 两步取，理由同 `Read...`：页里放的是行描述符，不是扁平的行槽。
		{
			Element& Pg = GetEleOrder(GetEleOrder(Range, SLCD_Order), Address / PageSize);
			Element& Rw = GetEleOrder(Pg, (Address % PageSize) * SLCD_OrderSize);
			GetEleOrder(Rw, SLCD_SuperIndex) &= GetEleOrder(Domain,  1);
		}

		return true;
	}

	Map PutSolutionLanguageContextDictionaries(&OrderedPairSet, &SolutionLanguageContextDictionaries, PutSolutionLanguageContextDictionariesFunction);

	bool SortSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		unsigned int midI, midJ;

		bool SwapState;

		for (midI = 1; midI < End; midI++) {
			SwapState = true;
			for (midJ = End - 1; midJ >= midI; midJ--) {
				// 两步取：页里是**行描述符**，一步取 `行偏移*OrderSize+槽`
				// 会越过行描述符、指向下一行的起点，读到的永远是空。
				// 这里比较的是名字，取错会让 `Sort` 在"全空"上排序，
				// 行序因此随机 —— 表现为"登录换了行号"。
				Element& PgA = GetEleOrder(GetEleOrder(Range, SLCD_Order), midJ / PageSize);
				Element& PgB = GetEleOrder(GetEleOrder(Range, SLCD_Order), (midJ - 1) / PageSize);
				Element& RwA = GetEleOrder(PgA, (midJ % PageSize) * SLCD_OrderSize);
				Element& RwB = GetEleOrder(PgB, ((midJ - 1) % PageSize) * SLCD_OrderSize);
				GetEleOrder(ParaPair,  0) |= GetEleOrder(RwA, SLCD_Information);
				GetEleOrder(ParaPair,  1) |= GetEleOrder(RwB, SLCD_Information);
				StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SwapState = false;
					SwapElementFunction(GetEleOrder(RwA, SLCD_Information),
						GetEleOrder(RwB, SLCD_Information));
					SwapElementFunction(GetEleOrder(RwA, SLCD_SuperIndex),
						GetEleOrder(RwB, SLCD_SuperIndex));
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortSolutionLanguageContextDictionaries(&NullElementSet, &SolutionLanguageContextDictionaries, SortSolutionLanguageContextDictionariesFunction);

	/*
	bool FstreamConstructSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageContextDictionaries_Struct;
		using namespace ContextInformationTypeName;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element InUInt;
		NewUIntElementFunction(EmptyElement, InUInt);

		Element Information;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		//bool BAState;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		while (1) {

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);
			StringToStreamFunction(StringElement, Information);

			GetEleOrder(ParaPair,  0) |= Information;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MPContext);
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

			if (GetUIntElement(UIntElement) != UINT_MAX) {
				ReleaseStringFunction(EmptyElement, StringElement);

				Element ExcElement;
				throw ExcElement;
			}

			LoginSolutionLanguageContextDictionariesFunction(Information, GetEleOrder(Range,  SL_MPContext));

			GetEleOrder(ParaPair,  0) |= Information;
			GetEleOrder(ParaPair,  1) |= GetEleOrder(Range,  SL_MPContext);
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				ReleaseStringFunction(EmptyElement, StringElement);

				Element ExcElement;
				throw ExcElement;
			}

			GetFstreamElement(Domain) >> GetUIntElement(InUInt);
			// 两步取：页里是行描述符，一步取会越过行描述符。
			{
				unsigned int AdrU = GetUIntElement(UIntElement);
				Element& CtxD = GetEleOrder(Range, SL_MPContext);
				Element& PgU = GetEleOrder(GetEleOrder(CtxD, SLCD_Order), AdrU / PageSize);
				Element& RwU = GetEleOrder(PgU, (AdrU % PageSize) * SLCD_OrderSize);
				UIntToSuperIndexFunction(InUInt, GetEleOrder(RwU, SLCD_SuperIndex));
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				ReleaseStringFunction(EmptyElement, StringElement);

				Element ExcElement;
				throw ExcElement;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				ReleaseStringFunction(EmptyElement, StringElement);

				Element ExcElement;
				throw ExcElement;
			}

			if (GetStringElement(StringElement) == String_TypeName) {
				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				StringToStreamFunction(StringElement, Information);
			}
			else if (GetStringElement(StringElement) == UInt_TypeName) {
				NewUIntElementFunction(EmptyElement, Information);
				GetFstreamElement(Domain) >> GetUIntElement(Information);
			}
			else if (GetStringElement(StringElement) == SuperIndex_TypeName) {
				GetFstreamElement(Domain) >> GetUIntElement(InUInt);
				UIntToSuperIndexFunction(InUInt, Information);
			}
			else if (GetStringElement(StringElement) == Bool_TypeName) {
				NewBoolElementFunction(EmptyElement, Information);
				GetFstreamElement(Domain) >> GetBoolElement(Information);
			}
			else if (GetStringElement(StringElement) == Empty_TypeName) {
				GetFstreamElement(Domain) >> GetStringElement(StringElement);
				ReleaseElementFunction(EmptyElement, Information);
			}

			CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range,  SL_MPContext),  SLCD_Order),  GetUIntElement(UIntElement) / PageSize),  (GetUIntElement(UIntElement) % PageSize) * SLCD_OrderSize + SLCD_BaseInformation));
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamReadSolutionLanguageContextDictionaries(&FstreamSet, &SolutionLanguageExplainManager, FstreamConstructSolutionLanguageContextDictionariesFunction);
	*/

	bool DataConstructSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		Element StreamElement;

		unsigned int End;
		// 反序列化传入的字典可能还没建好（`SLCD_Parameter` 未分配）。
		// 直接读 `GetEleOrder(...SLCD_Parameter...SLCD_PageSize)` 就是空指针
		// 解引用，而 PageSize=0 会让下面的 `midI / PageSize` 除零。
		{
			Element& CPD = GetEleOrder(Range, SLCD_Parameter);
			if (CPD.KeySpace == nullptr || GetEleOrderSize(CPD) < 3) {
				Element Fix;
				NewUIntElementFunction(EmptyElement, Fix);
				GetUIntElement(Fix) = 3;
				UIntNewElementOrderFunction(Fix, CPD);
				ReleaseElementFunction(EmptyElement, Fix);
				NewUIntElementFunction(EmptyElement, GetEleOrder(CPD, SLCD_PageSize));
				NewUIntElementFunction(EmptyElement, GetEleOrder(CPD, SLCD_End));
				NewUIntElementFunction(EmptyElement, GetEleOrder(CPD, SLCD_ExpandSize));
				GetUIntElement(GetEleOrder(CPD, SLCD_PageSize)) = 16;
				GetUIntElement(GetEleOrder(CPD, SLCD_End)) = 0;
				GetUIntElement(GetEleOrder(CPD, SLCD_ExpandSize)) = 2;
			}
			if (GetEleOrderSize(GetEleOrder(Range, SLCD_Order)) == 0) {
				Element PageOrder, UIntPages;
				NewUIntElementFunction(EmptyElement, UIntPages);
				GetUIntElement(UIntPages) = 2;
				UIntNewElementOrderFunction(UIntPages, PageOrder);
				GetUIntElement(UIntPages) = 16 * SLCD_OrderSize;
				for (unsigned int pi = 0; pi < GetEleOrderSize(PageOrder); pi++) {
					UIntNewElementOrderFunction(UIntPages, GetEleOrder(PageOrder, pi));
				}
				ReleaseElementFunction(EmptyElement, UIntPages);
				GetEleOrder(Range, SLCD_Order) &= PageOrder;
			}
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		unsigned int Address;

		unsigned int midI;

		End = *(unsigned int*)(Domain.KeySpace);

		GetUIntElement(Offset) = sizeof(unsigned int);
		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder,  0) |= Domain;
			GetEleOrder(ParaOrder,  1) |= Offset;
			StreamGetElementFunction(ParaOrder, StreamElement);

			LoginSolutionLanguageContextDictionariesFunction(StreamElement, Range);

			GetEleOrder(ParaOrder,  0) |= StreamElement;
			GetEleOrder(ParaOrder,  1) |= Range;
			SelectSolutionLanguageContextDictionariesFunction(ParaOrder, UIntElement);

			Address = GetUIntElement(UIntElement);

			// 名字长度要按**刚读到的** `StreamElement` 算，不能回查字典行：
			// 登录顺序与归档写下的行序可能不一致（同一名字重复登录直接返回），
			// 回查会把游标推进成错误的量，最终读到流尾之外（AV）。
			GetUIntElement(Offset) += sizeof(unsigned int) + StreamElement.Size;

			ReleaseElementFunction(EmptyElement, StreamElement);
		}

		return true;
	}

	Map DataConstructSolutionLanguageContextDictionaries(&StreamSet, &SolutionLanguageContextDictionaries, DataConstructSolutionLanguageContextDictionariesFunction);

	bool CopySolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Domain,  SLCD_Order));
		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLCD_Parameter),  SLCD_End));
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLCD_Parameter),  SLCD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain,  SLCD_Parameter),  SLCD_ExpandSize));

		GetUIntElement(UIntElement) = OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  SLCD_Order));

		for (midI = 0; midI < OrderSize; midI++) {
			CopyElementOrderFunction(GetEleOrder(GetEleOrder(Domain,  SLCD_Order),  midI), GetEleOrder(GetEleOrder(Range,  SLCD_Order),  midI));
		}

		return true;
	}

	Map CopySolutionLanguageContextDictionaries(&SolutionLanguageContextDictionaries, &SolutionLanguageContextDictionaries, CopySolutionLanguageContextDictionariesFunction);

	bool ReleaseSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range,  SLCD_Order),  midI / PageSize),  (midI / PageSize) * SLCD_OrderSize + SLCD_Information));

		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLCD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  SLCD_Parameter),  SLCD_PageSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  SLCD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageContextDictionaries(&NullElementSet, &SolutionLanguageContextDictionaries, ReleaseSolutionLanguageContextDictionariesFunction);

	bool LoginOutInformationDictionariesTest(Element& Ele, Set& S)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (UIntSetTest(GetEleOrder(Ele,  LIOID_Number), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele,  LIOID_Order), ElementOrderSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set LoginOutInformationDictionaries(EmptyElement, LoginOutInformationDictionariesTest);

	bool NewLoginOutInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range,  LIOID_Number));

		return true;
	}

	Map NewLoginOutInformationDictionaries(&NullElementSet, &NullElementSet, NewLoginOutInformationDictionariesFunction);

	bool ReleaseLoginOutInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range,  LIOID_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range,  LIOID_Order),  midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  LIOID_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range,  LIOID_Number));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseLoginOutInformationDictionaries(&NullElementSet, &LoginOutInformationDictionaries, ReleaseLoginOutInformationDictionariesFunction);

	bool DataConstructLoginOutInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int End;

		End = *(unsigned int*)Domain.KeySpace;

		GetUIntElement(GetEleOrder(Range,  LIOID_Number)) = GetUIntElement(UIntElement) = End;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range,  LIOID_Order));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder,  0) |= Domain;
			GetEleOrder(ParaOrder,  1) |= UIntElement;
			StreamGetElementFunction(ParaOrder, GetEleOrder(GetEleOrder(Range,  LIOID_Order),  midI));

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(Range,  LIOID_Order),  midI).Size;
		}

		return true;
	}

	Map DataConstructLoginOutInformationDictionaries(&StreamSet, &LoginOutInformationDictionaries, DataConstructLoginOutInformationDictionariesFunction);

	bool CopyLoginOutInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(GetEleOrder(Range,  LIOID_Number)) = GetUIntElement(GetEleOrder(Domain,  LIOID_Number));

		CopyElementOrderFunction(GetEleOrder(Domain,  LIOID_Order), GetEleOrder(Range,  LIOID_Order));

		return true;
	}

	Map CopyLoginOutInformationDictionaries(&LoginOutInformationDictionaries, &LoginOutInformationDictionaries, CopyLoginOutInformationDictionariesFunction);

	bool LoginOutInformationDictionariesToDataFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Length;

		Length = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain,  LIOID_Number)); midI++) {
			Length += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain,  LIOID_Order),  midI).Size;
		}

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = GetUIntElement(GetEleOrder(Domain,  LIOID_Number));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain,  LIOID_Number)); midI++) {
			GetEleOrder(ParaPair,  0) |= GetEleOrder(GetEleOrder(Domain,  LIOID_Order),  midI);
			GetEleOrder(ParaPair,  1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain,  LIOID_Order),  midI).Size;
		}

		return true;
	}

	Map LoginOutInformationDictionariesToData(&LoginOutInformationDictionaries, &NullElementSet, LoginOutInformationDictionariesToDataFunction);
}