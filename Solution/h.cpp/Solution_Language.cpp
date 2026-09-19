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

namespace Q_A {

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

	Map FstreanSolutionLanguageTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageTestFunction);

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
			std::cout << "{\n";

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
			std::cout << "}\n";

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
			std::cout << "[\n";

			InChar = GetFstreamElement(Domain).get();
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
			std::cout << "(\n";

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
					std::cout << ")\n";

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

		FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);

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
			std::cout << "]\n";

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
				if (ElementOrderSetTest(GetEleOrder(Ele, SLNO_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLNO_Parameter), SLNO_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLNO_Parameter), SLNO_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLNO_Parameter), SLNO_ExpandSize), UIntSet)) {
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
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLNO_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_ExpandSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_ExpandSize)) = 2;

		return true;
	}

	Map NewSolutionLanguageNodeOrder(&NullElementSet, &NullElementSet, NewSolutionLanguageNodeOrderFunction);

	bool LoginSolutionLanguageNodeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));
		
		if (End % PageSize == 0 &&
			End / PageSize == GetEleOrderSize(GetEleOrder(Domain, SLNO_Parameter))) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_ExpandSize));

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element NewOrder;

			unsigned int midI;
			unsigned int AimLength;

			AimLength = GetEleOrderSize(GetEleOrder(Domain, SLNO_Order)) + ExpandSize;
			GetUIntElement(UIntElement) = AimLength;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, SLNO_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize;
			for (midI = 0; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, SLNO_Order));
			GetEleOrder(Domain, SLNO_Order) &= NewOrder;
		}

		NewQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), End / PageSize), End % PageSize));
		
		GetUIntElement(Range) = End;

		GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Order), SLNO_End))++;

		return true;
	}

	Map LoginSolutionLanguageNodeOrder(&SolutionLanguageNodeOrder, &UIntSet, LoginSolutionLanguageNodeOrderFunction);

	bool ReadSolutionLanguageNodeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_PageSize));

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= End) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadSolutionLanguageNodeOrder(&OrderedPairSet, &NullElementSet, ReadSolutionLanguageNodeOrderFunction);

	bool ReleaseSolutionLanguageNodeOrderFunction(Element& Doamin, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			ReleaseQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLNO_Order), midI / PageSize), midI % PageSize));
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLNO_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLNO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_ExpandSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLNO_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageNodeOrder(&NullElementSet, &SolutionLanguageNodeOrder, ReleaseSolutionLanguageNodeOrderFunction);

	bool SolutionLanguageParameterDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SLPD_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SLPD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SLPD_Parameter)) == 3) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLPD_Parameter), SLPD_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLPD_Parameter), SLPD_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLPD_Parameter), SLPD_ExpandSize), UIntSet)) {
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
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLPD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_ExpandSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_ExpandSize)) = 2;

		unsigned int midI;

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_ExpandSize));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLPD_Order));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize)) << 1;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLPD_Order)); midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SLPD_Order), midI));
		}

		return true;
	}

	Map NewSolutionLanguageParameterDictionaries(&NullElementSet, &NullElementSet, NewSolutionLanguageParameterDictionariesFunction);

	bool LoginSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			return true;
		}

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), Address / PageSize), (Address % PageSize) * SLPD_OrderSize));

		Address++;

		if ((Address % PageSize) == 0 && (Address / PageSize == GetEleOrderSize(GetEleOrder(Range, SLPD_Order)))) {
			Element NewOrder;
			GetUIntElement(UIntElement) = Address / PageSize + GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_ExpandSize));
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI, midJ;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLPD_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SLPD_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize * SLPD_OrderSize;
			for (midI; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
				for (midJ = 0; midJ < PageSize; midJ++) {
					NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewOrder, midI), midJ * SLPD_OrderSize + SLPD_LoginOutState));
				}
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLPD_Order));
			GetEleOrder(Range, SLPD_Order) &= NewOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End)) = Address;

		SortSolutionLanguageParameterDictionariesFunction(EmptyElement, Range);

		return true;
	}
	
	Map LoginSolutionlanguageParameterDictionaries(&StreamSet, &SolutionLanguageParameterDictionaries, LoginSolutionLanguageParameterDictionariesFunction);

	bool SelectSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End));
		unsigned int midAddress;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		while (1) {
			if (Start >= End) {
				break;
			}

			midAddress = (Start + End) >> 1;

			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SLPD_Order), midAddress / PageSize), (midAddress % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter);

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

	bool ReadBaseInformationSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_BaseInformation);

		return true;
	}

	Map ReadSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, ReadBaseInformationSolutionLanguageParameterDictionariesFunction);

	bool GetBaseInformationSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_Order) + SLPD_BaseInformation);

		return true;
	}

	Map GetBaseInformationSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, GetBaseInformationSolutionLanguageParameterDictionariesFunction);

	bool PutBaseInformationSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_BaseInformation)
			&= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutBaseInformationSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutBaseInformationSolutionLanguageParameterDictionariesFunction);

	bool GetStateSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_LoginOutState));

		return true;
	}

	Map GetStateSolutionLanguageParameterDictionaries(&OrderedPairSet, &UIntSet, GetStateSolutionLanguageParameterDictionariesFunction);

	bool PutStateSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_LoginOutState))
			= GetUIntElement(GetEleOrder(Domain, 1));

		return true;
	}

	Map PutStateSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutStateSolutionLanguageParameterDictionariesFunction);

	bool ReadContextSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_ContextInformation);

		return true;
	}

	Map ReadContextSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, ReadContextSolutionLanguageParameterDictionariesFunction);

	bool GetContextSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_ContextInformation);

		return true;
	}

	Map GetContextSolutionLanguageParameterDictionaries(&OrderedPairSet, &NullElementSet, GetContextSolutionLanguageParameterDictionariesFunction);

	bool PutContextSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), Address / PageSize), ((Address % PageSize) * SLPD_OrderSize) + SLPD_ContextInformation)
			= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutContextSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutContextSolutionLanguageParameterDictionariesFunction);

	bool ReadSolutionLanguageParameterDictionariesInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), SLPD_Order), Address / PageSize), (Address % PageSize) * SLPD_OrderSize + SLPD_Information);

		return true;
	}

	Map ReadSolutionLanguageParameterDictionariesInformation(&OrderedPairSet, &NullElementSet, ReadSolutionLanguageParameterDictionariesInformationFunction);

	bool GetSolutionLanguageParameterDictionariesInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLPD_Parameter), SLPD_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), SLPD_Order), Address / PageSize), (Address % PageSize) * SLPD_OrderSize + SLPD_Information);

		return true;
	}

	Map GetSolutionLanguageParameterDictionariesInformation(&OrderedPairSet, &NullElementSet, GetSolutionLanguageParameterDictionariesInformationFunction);

	bool PutSolutionLanguageParameterDictionariesInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), Address / PageSize), (Address % PageSize) * SLPD_OrderSize + SLPD_Information) &= GetEleOrder(Domain, 1);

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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));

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
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), (midJ % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter);
				StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SwapTest = true;
				}
				else {
					ElementEqualFunction(ParaPair, BoolElement);

					if (GetBoolElement(BoolElement)) {
						GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), ((midJ % PageSize) * SLPD_OrderSize) + SLPD_ContextInformation);
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), (((midJ - 1) % PageSize) * SLPD_OrderSize) + SLPD_ContextInformation);
					
						StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							SwapTest = true;
						}
					}
				}
				if (SwapTest) {
					SwapState = false;
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), (midJ % PageSize) * SLPD_OrderSize),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLPD_OrderSize));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), ((midJ % PageSize) * SLPD_OrderSize) + 1),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), (((midJ - 1) % PageSize) * SLPD_OrderSize) + 1));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), ((midJ % PageSize) * SLPD_OrderSize) + 2),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), (((midJ - 1) % PageSize) * SLPD_OrderSize) + 2));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), ((midJ % PageSize) * SLPD_OrderSize) + 3),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), (((midJ - 1) % PageSize) * SLPD_OrderSize) + 3));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midJ / PageSize), ((midJ % PageSize) * SLPD_OrderSize) + 4),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), (midJ - 1) / PageSize), (((midJ - 1) % PageSize) * SLPD_OrderSize) + 4));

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
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 1).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 2), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				GetEleOrder(GetEleOrder(Domain, 2), 1) |= GetEleOrder(Domain, 1);
				ElementEqualFunction(GetEleOrder(Domain, 2), GetEleOrder(Domain, 3));

				return true;
			}
		}
		else {
			Element ParaOrder;
			GetUIntElement(GetEleOrder(Domain, 4)) = 5;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 4), ParaOrder);

			GetUIntElement(GetEleOrder(Domain, 5))++;

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				((unsigned int*)Range.KeySpace)[GetUIntElement(GetEleOrder(Domain, 5)) - 1] = midI;

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				GetEleOrder(ParaOrder, 3) |= GetEleOrder(Domain, 3);
				GetEleOrder(ParaOrder, 4) |= GetEleOrder(Domain, 4);
				GetEleOrder(ParaOrder, 5) |= GetEleOrder(Domain, 5);
				RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(ParaOrder, Range);

				if (GetBoolElement(GetEleOrder(Domain, 3))) {
					break;
				}
			}

			if (midI == GetEleOrderSize(GetEleOrder(Domain, 0))) {
				((unsigned int*)Range.KeySpace)[GetUIntElement(GetEleOrder(Domain, 5)) - 1] = UINT_MAX;
				GetUIntElement(GetEleOrder(Domain, 5))--;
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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		GetUIntElement(UIntElement) = End;

		unsigned int NodeEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));
		unsigned int NodePageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_PageSize));

		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLPD_FirstAddress));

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

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SLNO_Order), midK / NodePageSize), midK % NodePageSize), DomainTree);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_Information);
				GetEleOrder(ParaOrder, 2) |= ParaPair;
				GetEleOrder(ParaOrder, 3) |= BoolElement;
				GetEleOrder(ParaOrder, 4) |= UIntElement;
				GetEleOrder(ParaOrder, 5) |= Depth;
				RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(ParaOrder, UIntArray);

				if (GetUIntElement(Depth) != 0) {
					GetUIntElement(UIntElement) = (GetUIntElement(Depth) + 1) * sizeof(unsigned int);
					ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SLPD_FirstAddress), midI));

					((unsigned int*)GetEleOrder(GetEleOrder(Range, SLPD_FirstAddress), midI).KeySpace)[0] = midK * 2;

					for (midJ = 0; midJ < GetUIntElement(Depth); midJ++) {
						((unsigned int*)GetEleOrder(GetEleOrder(Range, SLPD_FirstAddress), midI).KeySpace)[midJ + 1] =
							((unsigned int*)UIntArray.KeySpace)[midJ];
					}

					break;
				}
				else {
					GetUIntElement(Depth) = 0;

					GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, SLNO_Order), midK / NodePageSize), midK % NodePageSize), RangeTree);
					GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_Information);
					GetEleOrder(ParaOrder, 2) |= ParaPair;
					GetEleOrder(ParaOrder, 3) |= BoolElement;
					GetEleOrder(ParaOrder, 4) |= UIntElement;
					GetEleOrder(ParaOrder, 5) |= Depth;
					RecursionSolutionLanguageParameterDictionariesCalculateFirstAddressFunction(ParaOrder, UIntArray);

					if (GetUIntElement(Depth) != 0) {
						GetUIntElement(UIntElement) = (GetUIntElement(Depth) + 1) * sizeof(unsigned int);
						ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SLPD_FirstAddress), midI));

						((unsigned int*)GetEleOrder(GetEleOrder(Range, SLPD_FirstAddress), midI).KeySpace)[0] = midK * 2 + 1;

						for (midJ = 0; midJ < GetUIntElement(Depth); midJ++) {
							((unsigned int*)GetEleOrder(GetEleOrder(Range, SLPD_FirstAddress), midI).KeySpace)[midJ + 1] =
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

	bool InformationConstructSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int End = *(unsigned int*)Domain.KeySpace;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));

		unsigned int midI;
		unsigned int PageEnd;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End)) = End;

		PageEnd = End / PageSize;
		GetUIntElement(UIntElement) = PageEnd;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLPD_Order));

		GetUIntElement(UIntElement) = PageSize * SLPD_OrderSize;

		for (midI = 0; midI < PageEnd; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SLPD_Order), midI));
		}

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter));

			GetUIntElement(UIntElement) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter).Size;

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_BaseInformation));

			GetUIntElement(UIntElement) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_BaseInformation).Size;

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_ContextInformation));

			GetUIntElement(UIntElement) += sizeof(unsigned int)
				+ GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_ContextInformation).Size;

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LoginOutState));

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LoginOutState)) =
				*(unsigned int*)(Domain.KeySpace + GetUIntElement(UIntElement));

			GetUIntElement(UIntElement) += sizeof(unsigned int);
		}

		return true;
	}

	Map InformationConstructSolutionLanguageParameterDictionaries(&StreamSet, &SolutionLanguageParameterDictionaries, InformationConstructSolutionLanguageParameterDictionariesFunction);

	bool CopySolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int PageEnd = GetEleOrderSize(GetEleOrder(Domain, SLPD_Order));
		unsigned int midI;

		for (midI = 0; midI < PageEnd; midI++) {
			CopyElementOrderFunction(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI), GetEleOrder(GetEleOrder(Range, SLPD_Order), midI));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_End));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_ExpandSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_ExpandSize));

		return true;
	}

	Map CopySolutionLanguageParameterDictionaries(&SolutionLanguageParameterDictionaries, &SolutionLanguageParameterDictionaries, CopySolutionLanguageParameterDictionariesFunction);

	bool SolutionLanguageParameterDictionariesNormalInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_BaseInformation),
				GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_Information));
		}

		return true;
	}

	Map SolutionLanguageParameterDictionariesNormalInformation(&NullElementSet, &SolutionLanguageParameterDictionaries, SolutionLanguageParameterDictionariesNormalInformationFunction);

	bool ReleaseSolutionLanguageParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLPD_Order)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI), midJ * SLPD_OrderSize));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI), (midJ * SLPD_OrderSize) + 1));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI), (midJ * SLPD_OrderSize) + 2));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI), (midJ * SLPD_OrderSize) + 3));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI), (midJ * SLPD_OrderSize) + 4));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLPD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLPD_Parameter), SLPD_ExpandSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLPD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageParameterDictionaries(&NullElementSet, &SolutionLanguageParameterDictionaries, ReleaseSolutionLanguageParameterDictionariesFunction);

	using namespace SolutionLanguageExplainManager_Struct;

	bool SolutionLanguageExplainManagerSetTest(Element& Ele, Set& S)
	{
		if (GetEleOrderSize(Ele) == SL_OrderSize) {
			if (SolutionLanguageNodeOrderTest(GetEleOrder(Ele, SL_FirstMap), SolutionLanguageNodeOrder) &&
				SolutionLanguageNodeOrderTest(GetEleOrder(Ele, SL_SecoundMap), SolutionLanguageNodeOrder) &&
				ElementOrderSetTest(GetEleOrder(Ele, SL_FirstMapParameter), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, SL_SecoundMapParameter), ElementOrderSet)) {
				return true;
			}
		}
		return false;
	}

	Set SolutionLanguageExplainManagerSet(EmptyElement, SolutionLanguageExplainManagerSetTest);

	bool NewSolutionLanguageExplainManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = SL_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewSolutionLanguageNodeOrderFunction(EmptyElement, GetEleOrder(Range, SL_FirstMap));
		NewSolutionLanguageNodeOrderFunction(EmptyElement, GetEleOrder(Range, SL_SecoundMap));

		NewSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_FirstMapParameter));
		NewSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_SecoundMapParameter));

		NewSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_FMPContext));
		NewSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_SMPContext));

		NewLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_LoginInformation));
		NewLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_LogoutInformation));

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
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 3));

		Element ParallelLink;
		Element ParallelNextLink;

		Element NewOrder;

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));
		
		FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

		if (GetBoolElement(BoolElement)) {
			Element ExcElement;
			throw ExcElement;
		}
		
		InChar = GetFstreamElement(GetEleOrder(Domain, 0)).get();

		std::cout << '{' << std::endl;

		bool WhileState = true;

		unsigned int midI;

		while (WhileState) {

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			FstreamSolutionLanguageMapEndTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			FstreamSolutionLanguageSerialParallelTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement) == Serial_State) {

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= ParallelLink;
				FstreamConstructSolutionSerialFunction(ParaOrder, Range);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= ParallelLink;
				FstreamConstructSolutionParallelFunction(ParaOrder, Range);

				for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink, midI));
				}
				ReleaseElementFunction(EmptyElement, ParallelLink);

				ParallelLink &= ParallelNextLink;
			}

			GetUIntElement(UIntElement) = GetEleOrderSize(ParallelNextLink) + 1;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(ParallelNextLink); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(ParallelNextLink, midI);
			}

			NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midI));
			GetUIntElement(GetEleOrder(NewOrder, midI)) = GetUIntElement(GetEleOrder(ParaOrder, 3));

			ReleaseElementFunction(EmptyElement, ParallelNextLink);

		}

		for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink, midI));
		}
		ReleaseElementFunction(EmptyElement, ParallelLink);

		for (midI = 0; midI < GetEleOrderSize(ParallelNextLink); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelNextLink, midI));
		}
		ReleaseElementFunction(EmptyElement, ParallelNextLink);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 3));

		return true;
	}

	Map FstreamConstructSolutionMap(&OrderedPairSet, &SolutionLanguageExplainManagerSet, FstreamConstructSolutionMapFunction);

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

		InChar = GetFstreamElement(GetEleOrder(Domain, 0)).peek();

		if (InChar == '(') {

			std::cout << '(' << std::endl;

			InChar = GetFstreamElement(GetEleOrder(Domain, 0)).get();

			bool WhileState = true;

			while (WhileState) {
				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

				FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

				InChar = GetFstreamElement(GetEleOrder(Domain, 0)).peek();

				if (InChar == ')') {
					std::cout << ')' << std::endl;

					InChar = GetFstreamElement(GetEleOrder(Domain, 0)).get();
					break;
				}
				else {
					unsigned int IndexAddress;
					IndexAddress = GetEleOrderSize(Range);

					GetUIntElement(UIntElement) = IndexAddress + 1;
					UIntNewElementOrderFunction(UIntElement, NewOrder);

					unsigned int midI;
					for (midI = 0; midI < IndexAddress; midI++) {
						GetEleOrder(NewOrder, midI) &= GetEleOrder(Range, midI);
					}

					ReleaseElementFunction(EmptyElement, Range);
					Range &= NewOrder;

					if (InChar == '(') {
						FstreamConstructSolutionRecursionInformationFunction(Domain, GetEleOrder(Range, IndexAddress));
					}
					else {
						GetFstreamElement(GetEleOrder(Domain, 0)) >> GetStringElement(StringElement);

						StringToStreamFunction(StringElement, NewStream);

						LoginSolutionLanguageParameterDictionariesFunction(NewStream, GetEleOrder(Domain, 2));

						NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, IndexAddress));
						GetEleOrder(Range, IndexAddress).Size = 0;

						GetEleOrder(GetEleOrder(Range, IndexAddress), 1) &= NewStream;
					}
				}
			}
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamConstructSolutionRecursionInformation(&ElementOrderSet, &NullElementSet, FstreamConstructSolutionRecursionInformationFunction);

	bool FstreamConstructSolutionNodeStateFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace Node_State_Stream;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		GetFstreamElement(Domain) >> GetStringElement(StringElement);

		if (GetStringElement(StringElement) == NE_Tractable_Name) {
			GetUIntElement(GetEleOrder(Range, MapActiveState)) = QN_Tractable;
		}
		else if (GetStringElement(StringElement) == NE_Pending_Name) {
			Element* EleTest;
			EleTest = &GetEleOrder(Range, MapActiveState);

			GetUIntElement(GetEleOrder(Range, MapActiveState)) = QN_Pending;
		}
		else if (GetStringElement(StringElement) == NE_Untractable_Name) {
			GetUIntElement(GetEleOrder(Range, MapActiveState)) = QN_Untractable;
		}
		else if (GetStringElement(StringElement) == NE_TraUntractable_Name) {
			GetUIntElement(GetEleOrder(Range, MapActiveState)) = QN_TraUntractable;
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

		if (GetBoolElement(GetEleOrder(Domain, 1))) {
			LoginSolutionLanguageNodeOrderFunction(GetEleOrder(Range, SL_FirstMap), GetEleOrder(Domain, 3));

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 3);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, NewNode);
		}
		else {
			LoginSolutionLanguageNodeOrderFunction(GetEleOrder(Range, SL_SecoundMap), GetEleOrder(Domain, 3));

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 3);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, NewNode);
		}

		Element LastNode;

		Element NewOrder;

		GetFstreamElement(GetEleOrder(Domain, 0)) >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, GetEleOrder(NewNode, MapInformation));

		unsigned int midI, midJ;

		if (GetBoolElement(GetEleOrder(Domain, 1))) {

			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, 2)) << 1;

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewNode, AntecedentQuestionOrder));

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 2)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 2), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
				ReadSolutionLanguageNodeOrderFunction(ParaOrder, LastNode);

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(LastNode, PostQuestionOrder)) + 2;
				UIntNewElementOrderFunction(UIntElement, NewOrder);

				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(LastNode, PostQuestionOrder)); midJ++) {
					GetEleOrder(NewOrder, midJ) &= GetEleOrder(GetEleOrder(LastNode, PostQuestionOrder), midJ);
				}

				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ + 1));

				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), midI << 1));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), (midI << 1) | 0x1));

				GetUIntElement(GetEleOrder(NewOrder, midJ)) = GetUIntElement(GetEleOrder(Domain, 3));
				GetUIntElement(GetEleOrder(NewOrder, midJ + 1)) = midI;

				GetUIntElement(GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), midI << 1)) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, 2), midI));
				GetUIntElement(GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), (midI << 1) | 0x1)) = midJ >> 1;

				ReleaseElementFunction(EmptyElement, GetEleOrder(LastNode, PostQuestionOrder));

				GetEleOrder(LastNode, PostQuestionOrder) &= NewOrder;

				ZeroElementFunction(EmptyElement, LastNode);
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_FirstMapParameter);
			FstreamConstructSolutionRecursionInformationFunction(ParaOrder, GetEleOrder(NewNode, DomainTree));

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_FirstMapParameter);
			FstreamConstructSolutionRecursionInformationFunction(ParaOrder, GetEleOrder(NewNode, RangeTree));
		}
		else {
			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, 2)) << 1;

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewNode, AntecedentQuestionOrder));

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 2)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 2), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
				ReadQuestionFlowMapFunction(ParaOrder, LastNode);

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(LastNode, PostQuestionOrder)) + 2;
				UIntNewElementOrderFunction(UIntElement, NewOrder);

				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(LastNode, PostQuestionOrder)); midJ++) {
					GetEleOrder(NewOrder, midJ) &= GetEleOrder(GetEleOrder(LastNode, PostQuestionOrder), midJ);
				}

				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ));
				NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midJ + 1));

				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), midI << 1));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), (midI << 1) | 0x1));

				GetUIntElement(GetEleOrder(NewOrder, midJ)) = GetUIntElement(GetEleOrder(Domain, 3));
				GetUIntElement(GetEleOrder(NewOrder, midJ + 1)) = midI;

				GetUIntElement(GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), midI << 1)) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, 2), midI));
				GetUIntElement(GetEleOrder(GetEleOrder(NewNode, AntecedentQuestionOrder), (midI << 1) | 0x1)) = midJ >> 1;

				ReleaseElementFunction(EmptyElement, GetEleOrder(LastNode, PostQuestionOrder));

				GetEleOrder(LastNode, PostQuestionOrder) &= NewOrder;

				ZeroElementFunction(EmptyElement, LastNode);
			}

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_SecoundMapParameter);
			FstreamConstructSolutionRecursionInformationFunction(ParaOrder, GetEleOrder(NewNode, DomainTree));

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SL_SecoundMapParameter);
			FstreamConstructSolutionRecursionInformationFunction(ParaOrder, GetEleOrder(NewNode, RangeTree));
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

		FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

		if (GetBoolElement(BoolElement)) {
			Element ExcElement;
			throw ExcElement;
		}

		FstreamConstructSolutionNodeStateFunction(GetEleOrder(Domain, 0), NewNode);

		ZeroElementFunction(EmptyElement, NewNode);

		return true;
	}

	Map FstreamConstructSolutionSerial(&ElementOrderSet, &SolutionLanguageExplainManagerSet, FstreamConstructSolutionSerialFunction);

	bool FstreamConstructSolutionParallelFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;
		
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ParallelLink;
		Element ParallelNextLink;

		Element NewOrder;

		char InChar;

		bool ParallelState = false;

		bool WhileState = true;

		unsigned int midI;

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, 2));
		UIntNewElementOrderFunction(UIntElement, ParallelLink);
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 2)); midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 2), midI), GetEleOrder(ParallelLink, midI));
		}

		while (WhileState) {
			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, GetEleOrder(Domain, 0));

			FstreamSolutionLanguageEOFTestFunction(GetEleOrder(Domain, 0), BoolElement);

			InChar = GetFstreamElement(GetEleOrder(Domain, 0)).peek();

			if (InChar == ']') {

				std::cout << "]\n";

				InChar = GetFstreamElement(GetEleOrder(Domain, 0)).get();

				for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink, midI));
				}
				ReleaseElementFunction(EmptyElement, ParallelLink);

				for (midI = 0; midI < GetEleOrderSize(ParallelNextLink); midI++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelNextLink, midI));
				}
				ReleaseElementFunction(EmptyElement, ParallelNextLink);

				break;
			}
			else {
				if (InChar == '[') {
					GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
					GetEleOrder(ParaOrder, 2) |= ParallelLink;
					GetEleOrder(ParaOrder, 3) |= GetEleOrder(Domain, 3);
					FstreamConstructSolutionParallelFunction(ParaOrder, Range);

					GetUIntElement(UIntElement) = GetEleOrderSize(ParallelNextLink) + 1;
					UIntNewElementOrderFunction(UIntElement, NewOrder);
					
					for (midI = 0; midI < GetEleOrderSize(ParallelNextLink); midI++) {
						GetEleOrder(NewOrder, midI) &= GetEleOrder(ParallelNextLink, midI);
					}
					NewUIntElementFunction(EmptyElement, GetEleOrder(NewOrder, midI));
					GetUIntElement(GetEleOrder(NewOrder, midI)) = GetUIntElement(GetEleOrder(Domain, 3));

					ParallelState = true;

				}
				else {
					GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
					GetEleOrder(ParaOrder, 2) |= ParallelLink;
					GetEleOrder(ParaOrder, 3) |= GetEleOrder(Domain, 3);
					FstreamConstructSolutionSerialFunction(ParaOrder, Range);

					GetUIntElement(UIntElement) = 1;
					UIntNewElementOrderFunction(UIntElement, ParallelNextLink);
					NewUIntElementFunction(EmptyElement, GetEleOrder(ParallelNextLink, 0));
					GetUIntElement(GetEleOrder(ParallelNextLink, 0)) = GetUIntElement(GetEleOrder(Domain, 3));

					for (midI = 0; midI < GetEleOrderSize(ParallelLink); midI++) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(ParallelLink, midI));
					}
					ReleaseElementFunction(EmptyElement, ParallelLink);

					ParallelLink &= ParallelNextLink;
				}
			}
		}

		return true;
	}

	Map FstreamConstructSolutionParallel(&ElementOrderSet, &SolutionLanguageExplainManagerSet, FstreamConstructSolutionSerialFunction);

	bool FstreamConstructSolutionLanguageExplainManagerMapFunction(Element& Domain, Element& Range)
	{
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetBoolElement(BoolElement) = true;
		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= BoolElement;
		FstreamConstructSolutionMapFunction(ParaPair, Range);

		GetBoolElement(BoolElement) = false;
		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= BoolElement;
		FstreamConstructSolutionMapFunction(ParaPair, Range);

		return true;
	}

	Map FstreamConstructSolutionLanguageExplainManagerMap(&FstreamSet, &SolutionLanguageExplainManagerSet, FstreamConstructSolutionLanguageExplainManagerMapFunction);

	bool ReleaseSolutionLanguageExplainManagerFunction(Element& Domain, Element& Range)
	{
		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, SL_FirstMap));
		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, SL_SecoundMap));

		ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_FirstMapParameter));
		ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_SecoundMapParameter));

		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_FMPContext));
		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_SMPContext));

		ReleaseLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_LoginInformation));
		ReleaseLoginOutInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, SL_LogoutInformation));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageExplainManager(&NullElementSet, &SolutionLanguageExplainManagerSet, ReleaseSolutionLanguageExplainManagerFunction);

	namespace DomainInformationTypeName {
		const char* String_TypeName = "String";
		const char* UInt_TypeName = "UInt";
		const char* SuperIndex_TypeName = "SuperIndex";
		const char* Bool_TypeName = "Bool";
		const char* EmptyElement_TypeName = "EmptyElement";
	}

	namespace DomainInformationLoginoutTypeName {
		const char* Login_TypeName = "Login";
		const char* Logout_TypeName = "Logout";
		const char* Common_TypeName = "Common";
		const char* LoginOut_TypeName = "LoginOut";
	}

	bool FstreamConstructSolutionInformationFunction(Element& Domain, Element& Range)
	{
		using namespace DomainInformationTypeName;
		using namespace DomainInformationLoginoutTypeName;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Length = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_FirstMapParameter), SLPD_Parameter), SLPD_End)) +
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_SecoundMapParameter), SLPD_Parameter), SLPD_End));

		unsigned int LoginNumber = 0;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element LoginStream;

		Element Information;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		while (1) {
			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			StringToStreamFunction(StringElement, LoginStream);

			GetEleOrder(ParaPair, 0) |= LoginStream;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_FirstMapParameter);
			SelectSolutionLanguageParameterDictionariesFunction(ParaPair, Address);

			if (GetUIntElement(Address) != UINT_MAX) {

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_FirstMapParameter);
				ReadBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, Information);

				if (!NullElementSetTest(Information, NullElementSet)) {
					Element ExcElement;
					throw ExcElement;
				}

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				if (GetStringElement(StringElement) == String_TypeName) {
					GetFstreamElement(Domain) >> GetStringElement(StringElement);
					StringToStreamFunction(StringElement, Information);
				}
				else if (GetStringElement(StringElement) == UInt_TypeName) {
					NewUIntElementFunction(EmptyElement, Information);
					GetFstreamElement(Domain) >> GetUIntElement(Information);
				}
				else if (GetStringElement(StringElement) == SuperIndex_TypeName) {
					GetFstreamElement(Domain) >> GetUIntElement(UIntElement);
					UIntToSuperIndexFunction(UIntElement, Information);
				}
				else if (GetStringElement(StringElement) == Bool_TypeName) {
					NewBoolElementFunction(EmptyElement, Information);
					GetFstreamElement(Domain) >> GetBoolElement(Information);
				}
				else if (GetStringElement(StringElement) == EmptyElement_TypeName) {
					GetFstreamElement(Domain) >> GetStringElement(StringElement);
					Information |= EmptyElement;
				}
				else {
					Element ExcElement;
					throw ExcElement;
				}

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) &= Information;
				PutBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range, SL_FirstMapParameter));

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				StringToStreamFunction(StringElement, Information);

				LoginSolutionLanguageContextDictionariesFunction(Information, GetEleOrder(Range, SL_FMPContext));

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) &= Information;
				PutContextSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range, SL_FirstMapParameter));

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				if (GetStringElement(StringElement) == Login_TypeName) {
					GetUIntElement(UIntElement) = Login_Type;
				}
				else if (GetStringElement(StringElement) == Logout_TypeName) {
					GetUIntElement(UIntElement) = Logout_Type;
				}
				else if (GetStringElement(StringElement) == Common_TypeName) {
					GetUIntElement(UIntElement) = Common_Type;
				}
				else if (GetStringElement(StringElement) == LoginOut_TypeName) {
					GetUIntElement(UIntElement) = LoginOut_Type;
				}
				else {
					Element ExcElement;
					throw ExcElement;
				}

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) |= UIntElement;
				PutStateSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range, SL_FirstMapParameter));
			}
			else {
				GetEleOrder(ParaPair, 0) |= LoginStream;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);
				SelectSolutionLanguageParameterDictionariesFunction(ParaPair, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					Element ExcElement;
					throw ExcElement;
				}

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);
				ReadBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, Information);

				if (!NullElementSetTest(Information, NullElementSet)) {
					Element ExcElement;;
					throw ExcElement;
				}

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				if (GetStringElement(StringElement) == String_TypeName) {
					GetFstreamElement(Domain) >> GetStringElement(StringElement);
					StringToStreamFunction(StringElement, Information);
				}
				else if (GetStringElement(StringElement) == UInt_TypeName) {
					NewUIntElementFunction(EmptyElement, Information);
					GetFstreamElement(Domain) >> GetUIntElement(Information);
				}
				else if (GetStringElement(StringElement) == SuperIndex_TypeName) {
					GetFstreamElement(Domain) >> GetUIntElement(UIntElement);
					UIntToSuperIndexFunction(UIntElement, Information);
				}
				else if (GetStringElement(StringElement) == Bool_TypeName) {
					NewBoolElementFunction(EmptyElement, Information);
					GetFstreamElement(Domain) >> GetBoolElement(Information);
				}
				else if (GetStringElement(StringElement) == EmptyElement_TypeName) {
					GetFstreamElement(Domain) >> GetStringElement(StringElement);
					Information |= EmptyElement;
				}
				else {
					Element ExcElement;
					throw ExcElement;
				}

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) &= Information;
				PutBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range, SL_SecoundMapParameter));

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				StringToStreamFunction(StringElement, Information);

				LoginSolutionLanguageContextDictionariesFunction(Information, GetEleOrder(Range, SL_SMPContext));

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) &= Information;
				PutContextSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range, SL_SecoundMapParameter));

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetStringElement(StringElement);

				if (GetStringElement(StringElement) == Login_TypeName) {
					GetUIntElement(UIntElement) = Login_Type;
				}
				else if (GetStringElement(StringElement) == Logout_TypeName) {
					GetUIntElement(UIntElement) = Logout_Type;
				}
				else if (GetStringElement(StringElement) == Common_TypeName) {
					GetUIntElement(UIntElement) = Common_Type;
				}
				else if (GetStringElement(StringElement) == LoginOut_TypeName) {
					GetUIntElement(UIntElement) = LoginOut_Type;
				}
				else {
					Element ExcElement;
					throw ExcElement;
				}

				GetEleOrder(ParaPair, 0) |= Address;
				GetEleOrder(ParaPair, 1) |= UIntElement;
				PutStateSolutionLanguageParameterDictionariesFunction(ParaPair, GetEleOrder(Range, SL_SecoundMapParameter));
			}
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamConstructSolutionInformation(&FstreamSet, &SolutionLanguageExplainManagerSet, FstreamConstructSolutionInformationFunction);

	bool RecursionTransformSolutionParameterInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Information;

		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			if (GetEleOrder(Range, midI).Size == 0) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, midI), 1);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, SL_FirstMapParameter);
				SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

				if (GetUIntElement(UIntElement) != UINT_MAX) {
					GetEleOrder(ParaPair, 0) |= UIntElement;
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, SL_FirstMapParameter);
					ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, Information);

					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 1));
					CopyElementFunction(Information, GetEleOrder(GetEleOrder(Range, midI), 1));

					ZeroElementFunction(EmptyElement, Information);
				}
				else {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, midI), 1);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, SL_SecoundMapParameter);
					SelectSolutionLanguageParameterDictionariesFunction(ParaPair, UIntElement);

					if (GetUIntElement(UIntElement) != UINT_MAX) {
						GetEleOrder(ParaPair, 0) |= UIntElement;
						GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, SL_SecoundMapParameter);
						ReadSolutionLanguageParameterDictionariesInformationFunction(ParaPair, Information);

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 1));
						CopyElementFunction(Information, GetEleOrder(GetEleOrder(Range, midI), 1));

						ZeroElementFunction(EmptyElement, Information);
					}
					else {
						Element ExcElement;
						throw ExcElement;
					}
				}
			}
			else {
				RecursionTransformSolutionParameterInformationFunction(Domain, GetEleOrder(Range, midI));
			}
		}

		return true;
	}

	Map RecursionTransformSolutionParameterInformation(&SolutionLanguageExplainManagerSet, &ElementOrderSet, RecursionTransformSolutionParameterInformationFunction);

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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_FirstMap), SLNO_Parameter), SLNO_End));
		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

		}

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_SecoundMap), SLNO_Parameter), SLNO_End));

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(NodeAddress) = midI;

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

		}

		/*

		FirstUntractableQuestionFlowMapFunction(GetEleOrder(Range, SL_FirstMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstTractableQuestionFlowMapFunction(GetEleOrder(Range, SL_FirstMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstPendingQuestionFlowMapFunction(GetEleOrder(Range, SL_FirstMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_FirstMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstUntractableQuestionFlowMapFunction(GetEleOrder(Range, SL_SecoundMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstTractableQuestionFlowMapFunction(GetEleOrder(Range, SL_SecoundMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		FirstPendingQuestionFlowMapFunction(GetEleOrder(Range, SL_SecoundMap), NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			ReadQuestionFlowMapFunction(ParaOrder, ActiveNode);

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, DomainTree));

			RecursionTransformSolutionParameterInformationFunction(Range, GetEleOrder(ActiveNode, RangeTree));

			ZeroElementFunction(EmptyElement, ActiveNode);

			GetEleOrder(ParaOrder, 0) |= NodeAddress;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SL_SecoundMap);
			NextQuestionFlowMapAddressFunction(ParaOrder, NodeNextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NodeNextAddress);
		}

		*/

		return true;
	}

	Map TransformSolutionParameterInformation(&NullElementSet, &SolutionLanguageExplainManagerSet, TransformSolutionParameterInformationFunction);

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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_PageSize));

		unsigned int midI;

		unsigned int StreamSize;
		StreamSize = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			StreamSize += sizeof(unsigned int) + GetEleOrder(Node, MapInformation).Size;

			ZeroElementFunction(EmptyElement, Node);
		}

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = End;

		GetUIntElement(Offset) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, MapInformation);
			GetEleOrder(ParaPair, 1) |= Offset;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(Offset) += sizeof(unsigned int) + GetEleOrder(Node, MapInformation).Size;

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map SolutionLanguageNodeOrderMapInformationToData(&SolutionLanguageNodeOrder, &NullElementSet, SolutionLanguageNodeOrderMapInformationToDataFunction);

	bool DataConstructSolutionNodeOrderMapInformationFunction(Element& Domain, Element& Range)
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
			
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, NodeElement);

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= Offset;
			StreamReadElementFunction(ParaOrder, GetEleOrder(NodeElement, MapInformation));

			GetUIntElement(Offset) += GetEleOrder(NodeElement, MapInformation).Size + sizeof(unsigned int);

			ZeroElementFunction(EmptyElement, NodeElement);
		}

		return true;
	}

	Map DataConstructSolutionNodeOrderMapInformation(&StreamSet, &SolutionLanguageNodeOrder, DataConstructSolutionNodeOrderMapInformationFunction);

	bool SolutionLanguageNodeOrderInsideLinkToDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Node;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_PageSize));

		unsigned int midI, midJ;
		unsigned int Offset;

		unsigned int UIntNumber = 1;
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			UIntNumber++;

			UIntNumber += GetEleOrderSize(GetEleOrder(Domain, AntecedentQuestionOrder));

			UIntNumber++;

			UIntNumber += GetEleOrderSize(GetEleOrder(Domain, PostQuestionOrder));

			ZeroElementFunction(EmptyElement, Node);
		}

		UIntNumber *= sizeof(unsigned int);

		GetUIntElement(UIntElement) = UIntNumber;
		ResizeElementFunction(UIntElement, Range);

		((unsigned int*)Range.KeySpace)[0] = End;
		Offset = 1;
		
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			((unsigned int*)Range.KeySpace)[Offset++] = GetEleOrderSize(GetEleOrder(Domain, AntecedentQuestionOrder)) >> 1;
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Domain, AntecedentQuestionOrder)); midJ++) {
				((unsigned int*)Range.KeySpace)[Offset++] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, AntecedentQuestionOrder), midJ));
			}

			((unsigned int*)Range.KeySpace)[Offset++] = GetEleOrderSize(GetEleOrder(Domain, PostQuestionOrder)) >> 1;
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Domain, PostQuestionOrder)); midJ++) {
				((unsigned int*)Range.KeySpace)[Offset++] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, PostQuestionOrder), midJ));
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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));

		unsigned int midI, midJ;
		unsigned int Offset = 0;
		unsigned int OrderSize;

		Element Node;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			OrderSize = ((unsigned int*)Domain.KeySpace)[Offset++];

			GetUIntElement(UIntElement) = OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Node, AntecedentQuestionOrder));
			for (midJ = 0; midJ < OrderSize; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) = ((unsigned int*)Domain.KeySpace)[Offset++];
			}

			OrderSize = ((unsigned int*)Domain.KeySpace)[Offset++];

			GetUIntElement(UIntElement) = OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Node, PostQuestionOrder));
			for (midJ = 0; midJ < OrderSize; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) = ((unsigned int*)Node.KeySpace)[Offset++];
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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_PageSize));

		unsigned int midI;

		unsigned int StreamSize;
		StreamSize = sizeof(unsigned int) * End;

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaPair, Node);

			((unsigned int*)Range.KeySpace)[midI] = GetUIntElement(GetEleOrder(Node, MapActiveState));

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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));

		unsigned int midI;

		Element Node;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			GetUIntElement(GetEleOrder(Node, MapActiveState)) = ((unsigned int*)Domain.KeySpace)[midI];

			ZeroElementFunction(EmptyElement, Node);
		}

		return true;
	}

	Map DataConstructSolutionLanguageNodeOrderState(&StreamSet, &SolutionLanguageNodeOrder, DataConstructSolutionLanguageNodeOrderStateFunction);

	bool RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		if (Domain.Size == 0) {
			GetUIntElement(Range) += sizeof(unsigned int) +
				GetEleOrder(Domain, 1).Size + sizeof(unsigned int);
			return true;
		}

		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			if (ElementOrderSetTest(GetEleOrder(Domain, midI), ElementOrderSet)) {
				GetUIntElement(Range) += sizeof(unsigned int);
				RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(GetEleOrder(Domain, midI), Range);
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

		if (GetEleOrder(Domain, 0).Size == 0) {
			*((unsigned int*)(Range.KeySpace + GetUIntElement(GetEleOrder(Domain, 1)))) = 0;

			GetUIntElement(GetEleOrder(Domain, 1)) += sizeof(unsigned int);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(GetEleOrder(Domain, 1)) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, 0), 1).Size;

			return true;
		}

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
			if (ElementOrderSetTest(GetEleOrder(Domain, midI), ElementOrderSet)) {
					
				(*(unsigned int*)(Range.KeySpace + GetUIntElement(GetEleOrder(Domain, 1)))) = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 0), midI));
				GetUIntElement(GetEleOrder(Domain, 1)) += sizeof(unsigned int);

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
				RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(Domain, Range);
			}
			else {
				Element ExcElement;
				throw ExcElement;
			}
		}

		return true;
	}

	Map RecursionSolutionLanguageManagerToNodeDomainInformationData(&OrderedPairSet, &StreamSet, RecursionSolutionLanguageNodeOrderParameterToDataFunction);

	bool RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int OrderSize;
		OrderSize = *((unsigned int*)(GetEleOrder(Domain, 0).KeySpace + GetUIntElement(GetEleOrder(Domain, 1))));

		GetUIntElement(GetEleOrder(Domain, 1)) += sizeof(unsigned int);

		if (OrderSize == 0) {
			NewOrderedPairFunction(EmptyElement, Range);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
			StreamReadElementFunction(ParaOrder, GetEleOrder(Range, 1));

			GetUIntElement(GetEleOrder(Domain, 1)) += GetEleOrder(Range, 1).Size + sizeof(unsigned int);

			Range.Size = 0;
		}
		else {
			GetUIntElement(UIntElement) = OrderSize;
			UIntNewElementOrderFunction(UIntElement, Range);

			unsigned int midI;
			for (midI = 0; midI < OrderSize; midI++) {
				RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(Domain, GetEleOrder(Range, midI));
			}
		}

		return true;
	}

	Map RecursionDataConstructSolutionLangaugeNodeOrderParameter(&OrderedPairSet, &NullElementSet, RecursionDataConstructSolutionLanguageNodeOrderParameterFunction);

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

		GetUIntElement(Offset) = sizeof(unsigned int);

		Element Node;

		unsigned int midI;
		unsigned int NodeNumber = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));

		for (midI = 0; midI < NodeNumber; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(GetEleOrder(Node, DomainTree), Offset);
			RecursionSolutionLanguageNodeOrderParameterDataLengthCalculateFunction(GetEleOrder(Node, RangeTree), Offset);

			ZeroElementFunction(EmptyElement, Node);
		}

		ResizeElementFunction(Offset, Range);

		GetUIntElement(Offset) = 0;

		for (midI = 0; midI < NodeNumber; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Domain;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Node, DomainTree);
			GetEleOrder(ParaOrder, 1) |= Offset;
			RecursionSolutionLanguageNodeOrderParameterToDataFunction(ParaOrder, Range);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Node, RangeTree);
			GetEleOrder(ParaOrder, 1) |= Offset;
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

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLNO_Parameter), SLNO_End));

		unsigned int midI;

		Element ParaDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaDomain);

		GetEleOrder(ParaDomain, 0) |= Domain;
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaDomain, 1));

		Element Node;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= Range;
			ReadSolutionLanguageNodeOrderFunction(ParaOrder, Node);

			RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(ParaDomain, GetEleOrder(Node, DomainTree));

			RecursionDataConstructSolutionLanguageNodeOrderParameterFunction(ParaDomain, GetEleOrder(Node, RangeTree));

			ZeroElementFunction(EmptyElement, Node);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaDomain, 1));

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

		End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_End));
		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_PageSize));

		Length = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			Length += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter).Size;

			Length += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_BaseInformation).Size;

			Length += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_ContextInformation).Size;

			Length += sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = End;
		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LanguageParameter).Size;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_BaseInformation);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_BaseInformation).Size;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_ContextInformation);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_ContextInformation).Size;

			*(unsigned int*)(Range.KeySpace + GetUIntElement(UIntElement)) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_LoginOutState));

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
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_FirstMapParameter), SLPD_Parameter), SLPD_End));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_FirstMapParameter);
			ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextElement);

			GetEleOrder(ParaPair, 0) |= ContextElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_FMPContext);
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);
			
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				LoginSolutionLanguageContextDictionariesFunction(ContextElement, GetEleOrder(Range, SL_FMPContext));
			}

			ZeroElementFunction(EmptyElement, ContextElement);
		}

		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_SecoundMapParameter), SLPD_Parameter), SLPD_End));

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);
			ReadContextSolutionLanguageParameterDictionariesFunction(ParaPair, ContextElement);

			GetEleOrder(ParaPair, 0) |= ContextElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SMPContext);
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				LoginSolutionLanguageContextDictionariesFunction(ContextElement, GetEleOrder(Range, SL_SMPContext));
			}

			ZeroElementFunction(EmptyElement, ContextElement);
		}

		return true;
	}

	Map SolutionLanguageExplainManagerConstructContextDictionaries(&NullElementSet, &SolutionLanguageExplainManagerSet, SolutionLanguageExplainManagerConstructContextDictionariesFunction);

	bool SolutionLanguageManagerToContextDictionariesDataFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLCD_Parameter), SLCD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLCD_Parameter), SLCD_PageSize));

		unsigned int Length;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Length = sizeof(unsigned int);

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			Length += GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLCD_PageOrder), midI / PageSize), midI % PageSize).Size + sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		(*(unsigned int*)Range.KeySpace) = End;

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLCD_PageOrder), midI / PageSize), midI % PageSize);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLCD_PageOrder), midI / PageSize), midI % PageSize).Size;
		}

		return true;
	}

	Map SolutionLanguageContextDictionariesToData(&SolutionLanguageContextDictionaries, &NullElementSet, SolutionLanguageManagerToContextDictionariesDataFunction);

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

		unsigned int midI;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_SecoundMapParameter), SLPD_Parameter), SLPD_End));

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);

			GetStateSolutionLanguageParameterDictionariesFunction(ParaPair, StateUInt);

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

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SL_LoginInformation), LIOID_Number)) = LoginNumber;
		GetUIntElement(UIntElement) = LoginNumber;
		UIntNewElementOrderFunction(UIntElement,
			GetEleOrder(GetEleOrder(Range, SL_LoginInformation), LIOID_Order));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SL_LogoutInformation), LIOID_Number)) = LogoutNumber;
		GetUIntElement(UIntElement) = LogoutNumber;
		UIntNewElementOrderFunction(UIntElement,
			GetEleOrder(GetEleOrder(Range, SL_LoginInformation), LIOID_Order));

		LoginNumber = 0;
		LogoutNumber = 0;

		for (midI = 0; midI < End; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);

			GetStateSolutionLanguageParameterDictionariesFunction(ParaPair, StateUInt);

			switch (GetUIntElement(StateUInt)) {
			case Login_Type:
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);

				ReadBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, Information);

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_LoginInformation), LIOID_Order), LoginNumber));

				ZeroElementFunction(EmptyElement, Information);

				LoginNumber++;
				break;
			case Logout_Type:
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);

				ReadBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, Information);

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_LogoutInformation), LIOID_Order), LogoutNumber));

				ZeroElementFunction(EmptyElement, Information);

				LogoutNumber++;
				break;
			case LoginOut_Type:
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SecoundMapParameter);

				ReadBaseInformationSolutionLanguageParameterDictionariesFunction(ParaPair, Information);

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_LoginInformation), LIOID_Order), LoginNumber));
				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_LogoutInformation), LIOID_Order), LogoutNumber));

				ZeroElementFunction(EmptyElement, Information);

				LoginNumber++;
				LogoutNumber++;

				break;
			}
		}

		return true;
	}

	Map SolutionLanguageExplainManagerConstructLoginOutDictionaries(&NullElementSet, &SolutionLanguageExplainManagerSet, SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction);

	bool LoginOutInformationDictionariesToDataFunction(Element& Domain, Element& Range)
	{
		return LoginOutInformationDictionariesConstructInformationFunction(Domain, Range);
	}

	Map LoginOutInformationDictionariesToData(&LoginOutInformationDictionaries, &NullElementSet, LoginOutInformationDictionariesToDataFunction);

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

	Map IntentioanlityObjectConstructSolutionLanguageExplainManager(&IntentionalityObjectSet, &SolutionLanguageExplainManagerSet, IntentionalityObjectConstructSolutionLanguageExplainManagerFunction);

	bool SolutionLanguageContextDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SLCD_PageOrder), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SLCD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SLCD_Parameter)) == 3) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLCD_Parameter), SLCD_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLCD_Parameter), SLCD_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SLCD_Parameter), SLCD_PageSize), UIntSet)) {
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
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLCD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize)) = 16;

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLCD_PageOrder));

		GetUIntElement(UIntElement) = PageSize * SLCD_OrderSize;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize)); midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midI));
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

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLCD_Parameter), SLCD_PageSize));

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLCD_Parameter), SLCD_End));

		unsigned int Address;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		while (1) {
			if (Start >= End) {
				break;
			}

			Address = (Start + End) / 2;

			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLCD_PageOrder), Address / PageSize), (Address % PageSize) * SLCD_OrderSize + SLCD_Information);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement) == true) {
				GetUIntElement(Range) = Address;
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

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			return true;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End));

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), End / PageSize), (End % PageSize) + SLCD_OrderSize + SLCD_Information));

		End++;
		if (End % PageSize == 0 && End / PageSize == GetEleOrderSize(GetEleOrder(Range, SLCD_PageOrder))) {
			Element NewOrder;

			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, SLCD_PageOrder)) +
				GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize));

			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLCD_PageOrder)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midI);
			}

			GetUIntElement(UIntElement) = PageSize * SLCD_OrderSize;
			for (midI = 0; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLCD_PageOrder));
			GetEleOrder(Range, SLCD_PageOrder) &= NewOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End))++;

		SortSolutionLanguageContextDictionariesFunction(EmptyElement, Range);

		return true;
	}

	Map LoginSolutionLanguageContextDictionaries(&StreamSet, &SolutionLanguageContextDictionaries, LoginSolutionLanguageContextDictionariesFunction);

	bool SortSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		unsigned int midI, midJ;

		bool SwapState;

		for (midI = 1; midI < End; midI++) {
			SwapState = true;
			for (midJ = End - 1; midJ >= midI; midJ--) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midJ / PageSize), (midJ % PageSize) * SLCD_OrderSize + SLCD_Information);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLCD_OrderSize + SLCD_Information);
				StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SwapState = false;
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midJ / PageSize), (midJ % PageSize) * SLCD_OrderSize + SLCD_Information),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLCD_OrderSize + SLCD_Information));
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midJ / PageSize), (midJ % PageSize) * SLCD_OrderSize + SLCD_BaseInformation),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SLCD_OrderSize + SLCD_BaseInformation));
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortSolutionLanguageContextDictionaries(&NullElementSet, &SolutionLanguageContextDictionaries, SortSolutionLanguageContextDictionariesFunction);

	bool FstreamReadSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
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

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		while (1) {

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);
			StringToStreamFunction(StringElement, Information);

			GetEleOrder(ParaPair, 0) |= Information;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_FMPContext);
			SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				GetEleOrder(ParaPair, 0) |= Information;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SL_SMPContext);
				SelectSolutionLanguageContextDictionariesFunction(ParaPair, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ReleaseStringFunction(EmptyElement, StringElement);

					Element ExcElement;
					throw ExcElement;
				}
				else {
					ReleaseElementFunction(EmptyElement, Information);

					FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

					FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

					if (GetBoolElement(BoolElement)) {
						ReleaseStringFunction(EmptyElement, StringElement);

						Element ExcElement;
						throw ExcElement;
					}

					GetFstreamElement(Domain) >> GetUIntElement(InUInt);
					UIntToSuperIndexFunction(InUInt, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_SMPContext), SLCD_PageOrder), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SLCD_OrderSize + SLCD_SuperIndex));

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
					else if (GetStringElement(StringElement) == EmptyElement_TypeName) {
						GetFstreamElement(Domain) >> GetStringElement(StringElement);
						ReleaseElementFunction(EmptyElement, Information);
					}

					CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_SMPContext), SLCD_PageOrder), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SLCD_OrderSize + SLCD_BaseInformation));
				}
			}
			else {
				ReleaseElementFunction(EmptyElement, Information);

				FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

				FstreamSolutionLanguageEOFTestFunction(Domain, BoolElement);

				if (GetBoolElement(BoolElement)) {
					ReleaseStringFunction(EmptyElement, StringElement);

					Element ExcElement;
					throw ExcElement;
				}

				GetFstreamElement(Domain) >> GetUIntElement(InUInt);
				UIntToSuperIndexFunction(InUInt, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_FMPContext), SLCD_PageOrder), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SLCD_OrderSize + SLCD_SuperIndex));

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
				else if (GetStringElement(StringElement) == EmptyElement_TypeName) {
					GetFstreamElement(Domain) >> GetStringElement(StringElement);
					ReleaseElementFunction(EmptyElement, Information);
				}

				CopyElementFunction(Information, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SL_FMPContext), SLCD_PageOrder), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SLCD_OrderSize + SLCD_BaseInformation));
			}
		}

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamReadSolutionLanguageContextDictionaries(&FstreamSet, &SolutionLanguageExplainManagerSet, FstreamReadSolutionLanguageContextDictionariesFunction);

	bool DataConstructSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int End;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End));

		End = *(unsigned int*)Domain.KeySpace;

		unsigned int PageEnd = End / PageSize;

		unsigned int midI;

		GetUIntElement(UIntElement) = PageEnd;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SLCD_PageOrder));

		GetUIntElement(UIntElement) = PageSize * SLCD_OrderSize;
		for (midI = 0; midI < PageEnd; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midI));
		}

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLCD_PageOrder), midI / PageSize), (midI % PageSize) * SLCD_PageSize + SLCD_Information));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLCD_PageOrder), midI / PageSize), (midI % PageSize) * SLCD_PageSize + SLCD_Information).Size;

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLCD_PageOrder), midI / PageSize), (midI % PageSize) * SLCD_PageSize + SLCD_SuperIndex));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLCD_PageOrder), midI / PageSize), (midI % PageSize) * SLCD_PageSize + SLCD_SuperIndex).Size;

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLCD_PageOrder), midI / PageSize), (midI % PageSize) * SLCD_PageSize + SLCD_BaseInformation));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SLCD_PageOrder), midI / PageSize), (midI % PageSize) * SLCD_PageSize + SLCD_BaseInformation).Size;
		}

		return true;
	}

	Map DataConstructSolutionLanguageContextDictionaries(&StreamSet, &SolutionLanguageContextDictionaries, DataConstructSolutionLanguageContextDictionariesFunction);

	bool CopySolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Domain, SLCD_PageOrder));
		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = OrderSize;

		for (midI = 0; midI < OrderSize; midI++) {
			CopyElementOrderFunction(GetEleOrder(GetEleOrder(Domain, SLCD_PageOrder), midI), GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midI));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLCD_Parameter), SLCD_End));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLCD_Parameter), SLCD_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLCD_Parameter), SLCD_ExpandSize));

		return true;
	}

	Map CopySolutionLanguageContextDictionaries(&SolutionLanguageContextDictionaries, &SolutionLanguageContextDictionaries, CopySolutionLanguageContextDictionariesFunction);

	bool ReleaseSolutionLanguageContextDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageContextDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		unsigned int midI, midJ;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SLCD_PageOrder)); midI++) {
			for (midJ = 0; midJ < PageSize * SLCD_OrderSize; midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midI), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_PageOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLCD_PageOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLCD_Parameter), SLCD_PageSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLCD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLanguageContextDictionaries(&NullElementSet, &SolutionLanguageContextDictionaries, ReleaseSolutionLanguageContextDictionariesFunction);

	bool LoginOutInformationDictionariesTest(Element& Ele, Set& S)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (UIntSetTest(GetEleOrder(Ele, LIOID_Number), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, LIOID_Order), ElementOrderSet)) {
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

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, LIOID_Number));

		return true;
	}

	Map NewLoginOutInformationDictionaries(&NullElementSet, &NullElementSet, NewLoginOutInformationDictionariesFunction);

	bool ReleaseLoginOutInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, LIOID_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, LIOID_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, LIOID_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, LIOID_Number));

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

		GetUIntElement(UIntElement) = End;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, LIOID_Order));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			StreamReadElementFunction(ParaOrder, GetEleOrder(GetEleOrder(Range, LIOID_Order), midI));

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(Range, LIOID_Order), midI).Size;
		}

		return true;
	}

	Map DataConstructLoginOutInformationDictionaries(&StreamSet, &LoginOutInformationDictionaries, DataConstructLoginOutInformationDictionariesFunction);

	bool CopyLoginOutInformationDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(GetEleOrder(Range, LIOID_Number)) = GetUIntElement(GetEleOrder(Domain, LIOID_Number));

		CopyElementOrderFunction(GetEleOrder(Domain, LIOID_Order), GetEleOrder(Range, LIOID_Order));

		return true;
	}

	Map CopyLoginOutInformationDictionaries(&LoginOutInformationDictionaries, &LoginOutInformationDictionaries, CopyLoginOutInformationDictionariesFunction);

	bool LoginOutInformationDictionariesConstructInformationFunction(Element& Domain, Element& Range)
	{
		using namespace LoginOutInformationDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Length;

		Length = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, LIOID_Number)); midI++) {
			Length += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Range, LIOID_Order), midI).Size;
		}

		GetUIntElement(UIntElement) = Length;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = GetUIntElement(GetEleOrder(Range, LIOID_Number));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, LIOID_Number)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, LIOID_Order), midI);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Range, LIOID_Order), midI).Size;
		}

		return true;
	}

	Map LoginOutInformationDictionariesConstructInformation(&LoginOutInformationDictionaries, &NullElementSet, LoginOutInformationDictionariesConstructInformationFunction);
}