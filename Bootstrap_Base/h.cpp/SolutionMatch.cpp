#include"SolutionMatch.h"
#include<cstdarg>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Language/h.cpp/All_Language.h"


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
namespace Q_A{

	bool SolutionMapInformationOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionMapInformationOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SMIO_Order), ElementOrderSet) &&
					UIntSetTest(GetEleOrder(Ele, SMIO_End), UIntSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set SolutionMapInformationOrder(EmptyElement, SolutionMapInformationOrderTest);

	bool NewSolutionMapInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SMIO_End));
		GetUIntElement(GetEleOrder(Range, SMIO_End)) = 0;

		return true;
	}

	Map NewSolutionMapInformationOrder(&NullElementSet, &NullElementSet, NewSolutionMapInformationOrderFunction);

	bool SolutionMapInformationOrderToInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Size;

		unsigned int midI;

		Size = sizeof(unsigned int);
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMIO_End)); midI++) {
			Size += GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI).Size + sizeof(unsigned int) + sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = Size;
		ResizeElementFunction(UIntElement, Range);

		((unsigned int*)Range.KeySpace)[0] = GetUIntElement(GetEleOrder(Domain, SMIO_End));

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMIO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI).Size + sizeof(unsigned int);
		}

		return true;
	}

	Map SolutionMapInformationOrderToInformation(&SolutionMapInformationOrder, &NullElementSet, SolutionMapInformationOrderToInformationFunction);

	bool InformationToSolutionMapInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetUIntElement(UIntElement) = ((unsigned int*)Domain.KeySpace)[0];

		GetUIntElement(GetEleOrder(Range, SMIO_End)) = GetUIntElement(UIntElement);

		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIO_Order));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMIO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI).Size;

		}

		return true;
	}

	Map InformationToSolutionMapInformationOrder(&UniversalSet, &SolutionMapInformationOrder, InformationToSolutionMapInformationOrderFunction);

	bool ReleaseSolutionMapInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationOrder_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMIO_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIO_End));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMapInformationOrder(&NullElementSet, &SolutionMapInformationOrder, ReleaseSolutionMapInformationOrderFunction);

	bool SolutionMapInformationManagerTest(Element& Ele, Set& S)
	{
		using namespace SolutionMapInformationManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SMIM_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SMIM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SMIM_Parameter)) == 4) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMIM_Parameter), SMIM_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMIM_Parameter), SMIM_HashOffset), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMIM_Parameter), SMIM_HashTestNumber), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMIM_Parameter), SMIM_PageNumber), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set SolutionMapInformationManager(EmptyElement, SolutionMapInformationManagerTest);

	bool NewSolutionMapInformationManagerHashPageFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = GetUIntElement(Domain) * SMIM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(Domain); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, midI * SMIM_OrderSize + SMIM_MINumber));
			GetUIntElement(GetEleOrder(Range, midI * SMIM_OrderSize + SMIM_MINumber)) = 0;
		}

		return true;
	}

	Map NewSolutionMapInformationManagerHashPage(&UIntSet, &NullElementSet, NewSolutionMapInformationManagerHashPageFunction);

	bool NewSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashOffset));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashTestNumber));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize)) = 128;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashOffset)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashTestNumber)) = 4;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber)) = 1;

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIM_Order));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize)) * SMIM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIM_Order), 0));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));
		NewSolutionMapInformationManagerHashPageFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIM_Order), 0));

		return true;
	}

	Map NewSolutionMapInformationManager(&NullElementSet, &NullElementSet, NewSolutionMapInformationManagerFunction);

	bool SelectSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ;

		unsigned int Address;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIM_Parameter), SMIM_PageSize));
		unsigned int Offset = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIM_Parameter), SMIM_HashOffset));

		unsigned int CalculateValue = 1;
		for (midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
			CalculateValue = (CalculateValue * CalculateValue * (unsigned int)(GetEleOrder(Domain, 0).KeySpace[midI])) % PageSize;
		}

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIM_Parameter), SMIM_PageNumber)); midI++) {

			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMIM_Order), midI), CalculateValue * SMIM_OrderSize + SMIM_MapInformation), NullElementSet)) {
				GetUIntElement(Range) = midI * PageSize + CalculateValue;
				return true;
			}

			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMIM_Order), midI), CalculateValue * SMIM_OrderSize + SMIM_MINumber)) == 0) {
			}
			else {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Order), midI), CalculateValue * SMIM_OrderSize + SMIM_MapInformation);
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midI * PageSize + CalculateValue;
					return true;
				}
			}

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIM_Parameter), SMIM_HashTestNumber)); midJ++) {
				if (midJ % 2 == 0) {
					Address = (CalculateValue + Offset * (midJ / 2)) % PageSize;
				}
				else {
					Address = (CalculateValue + PageSize - Offset * (midJ / 2)) % PageSize;
				}

				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Order), midI), Address * SMIM_OrderSize + SMIM_MapInformation), NullElementSet)) {
					GetUIntElement(Range) = Address + PageSize * midI;
					return true;
				}

				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Order), midI), Address * SMIM_OrderSize + SMIM_MINumber)) == 0) {
					continue;
				}

				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Order), midI), Address * SMIM_OrderSize + SMIM_MapInformation);
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midI * PageSize + Address;
					return true;
				}
			}
		}

		GetUIntElement(Range) = CalculateValue + PageSize * GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SMIM_Parameter), SMIM_PageNumber));

		return true;
	}

	Map SelectSolutionMapInformationManager(&OrderedPairSet, &UIntSet, SelectSolutionMapInformationManagerFunction);

	bool LoginSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));

		bool ExpandState = false;
		bool AddState = false;

		unsigned int Address;

		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionMapInformationManagerFunction(ParaPair, UIntElement);

		Address = GetUIntElement(UIntElement);

		if (GetUIntElement(UIntElement) >= PageSize * GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageNumber))) {
			ExpandState = true;
			AddState = true;
		}
		else {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_Order), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MapInformation), NullElementSet)){
				AddState = true;
			}
		}

		if (ExpandState) {
			Element NewOrder;

			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize)) + 1;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMIM_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SMIM_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize;
			NewSolutionMapInformationManagerHashPageFunction(UIntElement, GetEleOrder(NewOrder, midI));

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_Order));
			GetEleOrder(Range, SMIM_Order) &= NewOrder;

			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber))++;
		}

		if (AddState) {
			CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMIM_Order), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MapInformation));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_Order), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MINumber))++;

		return true;
	}

	Map LoginSolutionMapInformationManager(&UniversalSet, &SolutionMapInformationManager, LoginSolutionMapInformationManagerFunction);

	bool LogoutSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));
		unsigned int Address;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionMapInformationManagerFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) > GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber)) * PageSize) {
			Element ExcElement;
			throw ExcElement;
		}

		Address = GetUIntElement(UIntElement);

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_Order), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MINumber)) == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_Order), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MINumber))--;

		return true;
	}

	Map LogoutSolutionMapInformationManager(&UniversalSet, &SolutionMapInformationManager, LogoutSolutionMapInformationManagerFunction);

	bool OrderLoginSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationOrder_Struct;

		unsigned int midI = 0;
		for (midI = 0; midI < SMIO_End; midI++) {
			LoginSolutionMapInformationManagerFunction(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI),
				Range);
		}

		return true;
	}

	Map OrderLoginSolutionMapInformationManager(&SolutionMapInformationOrder, &SolutionMapInformationManager, OrderLoginSolutionMapInformationManagerFunction);

	bool OrderLogoutSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationOrder_Struct;

		unsigned int midI = 0;
		for (midI = 0; midI < SMIO_End; midI++) {
			LogoutSolutionMapInformationManagerFunction(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI), Range);
		}

		return true;
	}

	Map OrderLogoutSolutionMapInformationManager(&SolutionMapInformationOrder, &SolutionMapInformationManager, OrderLogoutSolutionMapInformationManagerFunction);

	bool ReleaseSolutionMapInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMIM_Order), midI), midJ * SMIM_OrderSize + SMIM_MapInformation));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMIM_Order), midI), midJ * SMIM_OrderSize + SMIM_MINumber));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashOffset));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashTestNumber));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMapInformationManager(&NullElementSet, &SolutionMapInformationManager, ReleaseSolutionMapInformationManagerFunction);

	bool SolutionMatchInformationOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SMIO_Order), ElementOrderSet) &&
					UIntSetTest(GetEleOrder(Ele, SMIO_End), UIntSet)) {
					unsigned int midI;
					for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, SMIO_End)); midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMIO_Order), midI), UIntSet)) {
							return false;
						}
					}

					return true;
				}
			}
		}

		return false;
	}

	Set SolutionMatchInformationOrder(EmptyElement, SolutionMatchInformationOrderTest);

	bool NewSolutionMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SMIO_End));
		GetUIntElement(GetEleOrder(Range, SMIO_End)) = 0;

		return true;
	}

	Map NewSolutionMatchInformationOrder(&NullElementSet, &NullElementSet, NewSolutionMatchInformationOrderFunction);

	bool SolutionNodeOrderCalculateMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element TestOrder;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLNO_Parameter), SLNO_End));

		unsigned int midI, midJ;

		unsigned int NodeNumber;
		NodeNumber = 0;

		for (midI = 0; midI < End; midI++) {
			if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI / PageSize), midI % PageSize), AntecedentQuestionOrder)) != 0) {
				continue;
			}

			NodeNumber++;
		}

		GetUIntElement(UIntElement) = NodeNumber * 2;
		UIntNewElementOrderFunction(UIntElement, TestOrder);

		unsigned int GroupNumber;
		GroupNumber = 0;

		for (midI = 0; midI < End; midI++) {
			if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI / PageSize), midI % PageSize), AntecedentQuestionOrder)) != 0) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI / PageSize), midI % PageSize), MapInformation);
			for (midJ = 0; midJ < GroupNumber; midJ++) {
				GetEleOrder(ParaPair, 1) |= GetEleOrder(TestOrder, midJ * 2);

				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(GetEleOrder(TestOrder, midJ * 2 + 1))++;
					break;
				}
			}

			if (midJ == GroupNumber) {
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI / PageSize), midI % PageSize), MapInformation),
					GetEleOrder(TestOrder, GroupNumber * 2));

				NewUIntElementFunction(EmptyElement, GetEleOrder(TestOrder, GroupNumber * 2 + 1));
				GetUIntElement(GetEleOrder(TestOrder, GroupNumber * 2 + 1)) = 1;

				GroupNumber++;
			}
		}

		GetUIntElement(GetEleOrder(Range, SMIO_End)) = GroupNumber;
		GetUIntElement(UIntElement) = GroupNumber * SMIO_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIO_Order));

		for (midI = 0; midI < GroupNumber; midI++) {
			GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation) &= GetEleOrder(TestOrder, midI * 2);

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)) = 0;

			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(TestOrder, midI * 2 + 1));
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder));

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(TestOrder, midI * 2 + 1)); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));
			}
		}

		ReleaseElementFunction(EmptyElement, TestOrder);

		for (midI = 0; midI < End; midI++) {
			if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI / PageSize), midI % PageSize), AntecedentQuestionOrder)) != 0) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SLNO_Order), midI / PageSize), midI % PageSize), MapInformation);
			for (midJ = 0; midJ < GroupNumber; midJ++) {
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, SMIO_Order), midJ * SMIO_OrderSize + SMIO_MapInformation);

				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIO_Order), midJ * SMIO_OrderSize + SMIO_AddressOrder),
						GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIO_Order), midJ * SMIO_OrderSize + SMIO_Number)))) = midI;

					GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIO_Order), midJ * SMIO_OrderSize + SMIO_Number))++;
					break;
				}
			}
		}

		return true;
	}

	Map SolutionNodeOrderCalculateMatchInformationOrder(&SolutionLanguageNodeOrder, &SolutionMatchInformationOrder, SolutionNodeOrderCalculateMatchInformationOrderFunction);

	bool SolutionMatchInformationOrderToInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI, midJ;

		unsigned int OrderSize;

		OrderSize = sizeof(unsigned int);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMIO_End)); midI++) {
			OrderSize += GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation).Size + sizeof(unsigned int);

			OrderSize += (GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)) + 1) * sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = OrderSize;
		ResizeElementFunction(UIntElement, Range);

		(*(unsigned int*)(Range.KeySpace)) = GetUIntElement(GetEleOrder(Domain, SMIO_End));

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMIO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation).Size + sizeof(unsigned int);

			(*(unsigned int*)(Range.KeySpace + GetUIntElement(UIntElement))) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));

			GetUIntElement(UIntElement) += sizeof(unsigned int);

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)); midJ++) {
				((unsigned int*)(Range.KeySpace + GetUIntElement(UIntElement)))[midJ] = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));
			}

			GetUIntElement(UIntElement) += sizeof(unsigned int) * GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));
		}

		return true;
	}

	Map SolutionMatchInformationOrderToInformation(&SolutionMatchInformationOrder, &NullElementSet, SolutionMatchInformationOrderToInformationFunction);

	bool InformationToSolutionMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Offset;
		NewUIntElementFunction(EmptyElement, Offset);

		unsigned int midI, midJ;

		GetUIntElement(GetEleOrder(Range, SMIO_End)) = (*(unsigned int*)Domain.KeySpace);
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, SMIO_End)) * SMIO_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIO_Order));

		GetUIntElement(Offset) = sizeof(unsigned int);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMIO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= Offset;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation));

			GetUIntElement(Offset) += GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation).Size + sizeof(unsigned int);

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)) = (*(unsigned  int*)(Domain.KeySpace + GetUIntElement(Offset)));

			GetUIntElement(Offset) += sizeof(unsigned int);

			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder));

			for (midJ = 0; midJ < GetUIntElement(UIntElement); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI* SMIO_OrderSize + SMIO_AddressOrder), midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI* SMIO_OrderSize + SMIO_AddressOrder), midJ)) =
					((unsigned int*)(Domain.KeySpace + GetUIntElement(Offset)))[midJ];
			}

			GetUIntElement(Offset) += sizeof(unsigned int) * GetUIntElement(UIntElement);
		}

		return true;
	}

	Map InformationToSolutionMatchInformationOrder(&UniversalSet, &SolutionMatchInformationOrder, InformationToSolutionMatchInformationOrderFunction);

	bool SelectSolutionMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), SMIO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation);
			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				break;
			}
		}

		if (midI == GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), SMIO_End))) {
			GetUIntElement(Range) = UINT_MAX;
		}

		return true;
	}

	Map SelectSolutionMatchInformationOrder(&OrderedPairSet, &UIntSet, SelectSolutionMatchInformationOrderFunction);

	bool ReleaseSolutionMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMIO_End)); midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number), NullElementSet)) {
				continue;
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation));

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder));

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIO_End));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchInformationOrder(&NullElementSet, &SolutionMatchInformationOrder, ReleaseSolutionMatchInformationOrderFunction);

	bool SolutionMapMatchOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionMapMatchOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SMMO_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SMMO_Parameter)) == 4) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMMO_Parameter), SMMO_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMMO_Parameter), SMMO_HashOffset), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMMO_Parameter), SMMO_HashTestNumber), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMMO_Parameter), SMMO_PageNumber), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set SolutionMapMatchOrder(EmptyElement, SolutionMapMatchOrderTest);

	bool NewSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMMO_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashOffset));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashTestNumber));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashOffset)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashTestNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber)) = 0;

		return true;
	}

	Map NewSolutionMapMatchOrder(&NullElementSet, &NullElementSet, NewSolutionMapMatchOrderFunction);

	bool DestructSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchOrder_Struct;

		unsigned int midI, midJ, midK;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_MapInformation));

				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number), NullElementSet)) {
					continue;
				}

				for (midK = 0; midK < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number)); midK++){
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_AddressOrder), midK));
				}

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_AddressOrder));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMMO_Order));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashOffset)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashTestNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber)) = 0;

		return true;
	}

	Map DestructSolutionMapMatchOrder(&NullElementSet, &SolutionMapMatchOrder, DestructSolutionMapMatchOrderFunction);

	bool ConstructSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapInformationManager_Struct;
		using namespace SolutionMapMatchOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		DestructSolutionMapMatchOrderFunction(EmptyElement, Range);

		unsigned int midI, midJ;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashOffset)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_HashOffset));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashTestNumber)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_HashTestNumber));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber)) =
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageNumber));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageNumber));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMMO_Order));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageNumber)); midI++) {
			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageSize)) * SMMO_OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMMO_Order), midI));

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_Parameter), SMIM_PageSize)); midJ++) {
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMIM_Order), midI), midJ *SMIM_OrderSize + SMIM_MapInformation),
					GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_MapInformation));

				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number)) = 0;
			}
		}

		return true;
	}

	Map ConstructSolutionMapMatchOrder(&SolutionMapInformationManager, &SolutionMapMatchOrder, ConstructSolutionMapMatchOrderFunction);

	bool SelectSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchOrder_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_PageSize));
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_PageNumber));
		unsigned int HashOffset = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_HashOffset));

		unsigned int HashAddress, TestAddress;

		unsigned int midI, midJ;

		HashAddress = 1;
		for (midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
			HashAddress = (HashAddress * HashAddress * (unsigned int)(GetEleOrder(Domain, 0).KeySpace[midI])) % PageSize;
		}

		for (midI = 0; midI < PageEnd; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMMO_Order), midI), HashAddress * SMMO_OrderSize + SMMO_MapInformation), NullElementSet)) {
				GetUIntElement(Range) = HashAddress + midI * PageSize;
				return true;
			}

			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMMO_Order), midI), HashAddress * SMMO_OrderSize + SMMO_Number)) == 0) {

			}
			else {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMMO_Order), midI), HashAddress * SMMO_OrderSize + SMMO_MapInformation);
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midI * PageSize + HashAddress;
					return true;
				}
			}

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_HashTestNumber)); midJ++) {
				if (midJ % 2 == 0) {
					TestAddress = (HashAddress + HashOffset * (midJ / 2)) % PageSize;
				}
				else {
					TestAddress = (HashAddress + PageSize - HashOffset * (midJ / 2)) % PageSize;
				}

				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMMO_Order), midI), TestAddress * SMMO_OrderSize + SMMO_MapInformation), NullElementSet)) {
					GetUIntElement(Range) = TestAddress + midI * PageSize;
					return true;
				}

				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMMO_Order), midI), TestAddress * SMMO_OrderSize + SMMO_Number)) == 0) {
					continue;
				}

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Order), midI), TestAddress * SMMO_OrderSize + SMMO_MapInformation);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midI * PageSize + TestAddress;
					return true;
				}
			}
		}

		GetUIntElement(Range) = HashAddress + PageSize * PageEnd;

		return true;
	}

	Map SelectSolutionMapMatchOrder(&OrderedPairSet, &UIntSet, SelectSolutionMapMatchOrderFunction);

	bool SolutionMapMatchOrderOutTestFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchOrder_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SMMO_Parameter), SMMO_PageSize)) * GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMMO_Parameter), SMMO_PageNumber))) {
			GetBoolElement(Range) = true;
			return true;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SMMO_Order), Address / PageSize), (Address % PageSize) * SMMO_OrderSize + SMMO_MapInformation), NullElementSet)) {
			GetBoolElement(Range) = true;
			return true;
		}

		GetBoolElement(Range) = false;

		return true;
	}

	Map SolutionMapMatchOrderOutTest(&OrderedPairSet, &BoolSet, SolutionMapMatchOrderOutTestFunction);

	bool ZeroSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchOrder_Struct;

		unsigned int midI, midJ, midK;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber)); midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number), NullElementSet)) {
					continue;
				}

				for (midK = 0; midK < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number)); midK++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_AddressOrder), midK));
				}
				
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_AddressOrder));

				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number)) = 0;
			}
		}

		return true;
	}

	Map ZeroSolutionMapMatchOrder(&NullElementSet, &SolutionMapMatchOrder, ZeroSolutionMapMatchOrderFunction);

	bool CalculateSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SolutionMapMatchOrder_Struct;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		
		Element Node;

		Element HashAddress;
		NewUIntElementFunction(EmptyElement, HashAddress);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize));
		unsigned int midI, midJ, midK;
		unsigned int MidNumber;

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		Element NextAddress;
		NewUIntElementFunction(EmptyElement, NextAddress);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		FirstPendingQuestionFlowMapFunction(Domain, NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadQuestionFlowMapFunction(ParaPair, Node);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, MapInformation);
			GetEleOrder(ParaPair, 1) |= Range;
			SelectSolutionMapMatchOrderFunction(ParaPair, HashAddress);

			GetEleOrder(ParaPair, 0) |= HashAddress;
			GetEleOrder(ParaPair, 1) |= Range;
			SolutionMapMatchOrderOutTestFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMMO_Order), GetUIntElement(HashAddress) / PageSize), (GetUIntElement(HashAddress) % PageSize) * SMMO_OrderSize + SMMO_Number))++;

			ZeroElementFunction(EmptyElement, Node);

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= Domain;
			NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
		}

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber)); midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				UIntNewElementOrderFunction(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number), GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_AddressOrder));

				for (midK = 0; midK < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number)); midK++) {
					NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_AddressOrder), midK));
				}

				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMO_Order), midI), midJ * SMMO_OrderSize + SMMO_Number)) = 0;
			}
		}

		FirstPendingQuestionFlowMapFunction(Domain, NodeAddress);

		while (1) {
			if (GetUIntElement(NodeAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadQuestionFlowMapFunction(ParaPair, Node);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, MapInformation);
			GetEleOrder(ParaPair, 1) |= Range;
			SelectSolutionMapMatchOrderFunction(ParaPair, HashAddress);

			MidNumber = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMMO_Order), GetUIntElement(HashAddress) / PageSize), (GetUIntElement(HashAddress) % PageSize) * SMMO_OrderSize + SMMO_Number));

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMMO_Order), GetUIntElement(HashAddress) / PageSize), (GetUIntElement(HashAddress) % PageSize) * SMMO_OrderSize + SMMO_AddressOrder), MidNumber))
				= GetUIntElement(NodeAddress);

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMMO_Order), GetUIntElement(HashAddress) / PageSize), (GetUIntElement(HashAddress) % PageSize) * SMMO_OrderSize + SMMO_Number))++;

			ZeroElementFunction(EmptyElement, Node);

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= Domain;
			NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

			GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);
		}

		return true;
	}

	Map CalculateSolutionMapMatchOrder(&QuestionFlowMap, &SolutionMapMatchOrder, CalculateSolutionMapMatchOrderFunction);

	bool ReleaseSolutionMapMatchOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchOrder_Struct;

		ZeroSolutionMapMatchOrderFunction(EmptyElement, Range);

		DestructSolutionMapMatchOrderFunction(EmptyElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashOffset));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_HashTestNumber));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMO_Parameter), SMMO_PageNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMMO_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMapMatchOrder(&NullElementSet, &SolutionMapMatchOrder, ReleaseSolutionMapMatchOrderFunction);

	bool SolutionMapMatchAddressOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			return true;
		}

		return false;
	}

	Set SolutionMapMatchAddressOrder(EmptyElement, SolutionMapMatchAddressOrderTest);

	bool NewSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SMMAO_End));

		return true;
	}

	Map NewSolutionMapMatchAddressOrder(&NullElementSet, &NullElementSet, NewSolutionMapMatchAddressOrderFunction);

	bool ConstructSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(GetEleOrder(Range, SMMAO_End)) = GetUIntElement(GetEleOrder(Domain, SMIO_End));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, SMMAO_End)) * SMMAO_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMMAO_Order));

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));

			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) =
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));

			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) * SMMAO_OffsetOrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder));

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder)); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ));
			}
		}

		return true;
	}

	Map ConstructSolutionMapMatchAddressOrder(&SolutionMatchInformationOrder, &SolutionMapMatchAddressOrder, ConstructSolutionMapMatchAddressOrderFunction);

	bool ConstructFirstSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		unsigned int midI, midJ;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset)) = midJ;
				
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset)) = midJ;
			}
		}

		return true;
	}

	Map ConstructFirstSolutionMapMatchAddressOrder(&NullElementSet, &SolutionMapMatchAddressOrder, ConstructFirstSolutionMapMatchAddressOrderFunction);

	bool NextSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMapMatchOrder_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI, midJ, midK, midL;

		unsigned int FullP_End, FullP_Start;
		unsigned int QuestionFlowMapMatchEnd;

		unsigned int HashPageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_PageSize));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) < 2) {
				continue;
			}

			for (midJ = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) - 1; midJ > 0; midJ--) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (midJ - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset);

				UIntLessFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (midJ - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset);

					for (midK = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) - 1; midK >= midJ; midK--) {
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_SOffset);

						UIntLessFunction(ParaPair, BoolElement);

						if (GetBoolElement(BoolElement)) {

							FullP_End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));
							FullP_Start = midJ;

							SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (midJ - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset),
								GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_SOffset));

							for (midL = 0; midL < (FullP_End - FullP_Start) / 2; midL++) {
								SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
									Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (FullP_Start + midL) * SMMAO_OffsetOrderSize + SMMAO_SOffset),
									GetEleOrder(GetEleOrder(GetEleOrder(
										Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (FullP_End - midL - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset));
							}

							break;
						}
					}

					if (midK == midJ - 1) {
						Element ExcElement;
						throw ExcElement;
					}

					break;
				}
			}

			if (midJ == 0) {
				for (midK = 0; midK < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midK++) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_SOffset)) = midK;
				}
			}
			else {
				break;
			}

		}

		if (midI < GetUIntElement(GetEleOrder(Range, SMMAO_End))) {
			return true;
		}

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			SelectSolutionMapMatchOrderFunction(ParaPair, UIntElement);

			QuestionFlowMapMatchEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMMO_Order), GetUIntElement(UIntElement) / HashPageSize), (GetUIntElement(UIntElement) % HashPageSize) * SMMO_OrderSize + SMMO_Number))
				- GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));

			for (midJ = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) - 1; midJ != UINT_MAX; midJ--) {
				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset)) < midJ + QuestionFlowMapMatchEnd) {
					
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset))++;

					for (midK = midJ + 1; midK < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midK++) {
						GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_Offset)) =
							GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset))
							+ midK - midJ;
					}

					break;
				}
			}

			if (midJ == UINT_MAX) {
				for (midK = 0; midK < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midK++) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_Offset)) = midK;
				}
			}
		}

		return true;
	}

	Map NextSolutionMapMatchAddressOrder(&OrderedPairSet, &SolutionMapMatchAddressOrder, NextSolutionMapMatchAddressOrderFunction);

	bool SolutionMapMatchAddressOrderStartTestFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMMAO_End)); midI++) {

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {

				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset)) != midJ ||
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ  * SMMAO_OffsetOrderSize + SMMAO_SOffset)) != midJ) {

					GetBoolElement(Range) = false;
					return true;
				}
			}
		}

		GetBoolElement(Range) = true;

		return true;
	}

	Map SolutionMapMatchAddressOrderStartTest(&SolutionMapMatchAddressOrder, &BoolSet, SolutionMapMatchAddressOrderStartTestFunction);

	bool CalculateSolutionMapMatchAddressOrderAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMapMatchOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;

		unsigned int midI, midJ;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_PageSize));
		unsigned int Address;
		unsigned int Offset;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);

			SelectSolutionMapMatchOrderFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			SolutionMapMatchOrderOutTestFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			Address = GetUIntElement(UIntElement);

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {

				Offset = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset));

				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address))
					= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SMMO_Order), Address / PageSize), (Address % PageSize) * SMMO_OrderSize + SMMO_AddressOrder), Offset));
			}
		}

		return true;
	}

	Map CalculateSolutionMapMatchAddressOrderAddress(&OrderedPairSet, &SolutionMapMatchAddressOrder, CalculateSolutionMapMatchAddressOrderAddressFunction);

	bool SolutionMapMatchAddressOrderMatchFirstTestFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionMapMatchOrder_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMMO_Parameter), SMMO_PageSize));

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), SMIO_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 0), SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			SelectSolutionMapMatchOrderFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			SolutionMapMatchOrderOutTestFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMMO_Order), GetUIntElement(UIntElement) / PageSize), (GetUIntElement(UIntElement) % PageSize) * SMMO_OrderSize + SMMO_Number);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 0), SMIO_Order), midI * SMIO_OrderSize + SMIO_Number);
			UIntLessFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}
		}

		if (midI == GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), SMIO_End))) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map SolutionMapMatchAddressOrderMatchFirstTest(&OrderedPairSet, &BoolSet, SolutionMapMatchAddressOrderMatchFirstTestFunction);

	bool ZeroSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		unsigned int midI, midJ;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number), NullElementSet)) {
				continue;
			}

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMMAO_Order));

		GetUIntElement(GetEleOrder(Range, SMMAO_End)) = 0;

		return true;
	}

	Map ZeroSolutionMapMatchAddressOrder(&NullElementSet, &SolutionMapMatchAddressOrder, ZeroSolutionMapMatchAddressOrderFunction);

	bool ReleaseSolutionMapMatchAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder));

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMMAO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMMAO_End));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMapMatchAddressOrder(&NullElementSet, &SolutionMapMatchAddressOrder, ReleaseSolutionMapMatchAddressOrderFunction);

	bool SolutionLevelMatchInformationOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				return true;
			}
		}

		return false;
	}

	Set SolutionLevelMatchInformationOrder(EmptyElement, SolutionLevelMatchInformationOrderTest);

	bool NewSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SLMIO_End));

		return true;
	}

	Map NewSolutionLevelMatchInformationOrder(&NullElementSet, &NullElementSet, NewSolutionLevelMatchInformationOrderFunction);

	bool ConstructSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		GetUIntElement(GetEleOrder(Range, SLMIO_End)) = GetUIntElement(Domain);

		UIntNewElementOrderFunction(Domain, GetEleOrder(Range, SLMIO_Order));

		return true;
	}

	Map ConstructSolutionLevelMatchInformationOrder(&UIntSet, &SolutionLevelMatchInformationOrder, ConstructSolutionLevelMatchInformationOrderFunction);

	bool PutSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(Range, SLMIO_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, SLMIO_Order), GetUIntElement(GetEleOrder(Domain, 0))), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, SLMIO_Order), GetUIntElement(GetEleOrder(Domain, 0))) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutSolutionLevelMatchInformationOrder(&OrderedPairSet, &SolutionLevelMatchInformationOrder, PutSolutionLevelMatchInformationOrderFunction);

	bool GetSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, 0)));

		return true;
	}

	Map GetSolutionLevelMatchInformationOrder(&OrderedPairSet, &NullElementSet, GetSolutionLevelMatchInformationOrderFunction);

	bool ReadSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, 0)));

		return true;
	}

	Map ReadSolutionLevelMatchInformationOrder(&OrderedPairSet, &NullElementSet, ReadSolutionLevelMatchInformationOrderFunction);

	bool RecursionCalculateSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace RCSLMIOF_Parameter;
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		unsigned int midI, midJ, midK, midL;

		unsigned int NodeOrderAddress[64];
		unsigned int NodeOrderNumber[64];
		unsigned int NodeNumber;

		unsigned int Address, Offset;

		Element Node;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element MidOrder;

		Element AimOrder;

		unsigned int OrderSize;

		NodeNumber = 0;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, RCSLMIOF_LastOrder), SMMAO_End)); midI++) {
			
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, RCSLMIOF_LastOrder), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {
				
				Offset = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, RCSLMIOF_LastOrder), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset));

				Node |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, RCSLMIOF_Solution), Solution_AddNode), Offset);

				for (midK = 0; midK < GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)); midK += 2) {

					Address = GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midK));

					for (midL = 0; midL < NodeNumber; midL++) {
						if (NodeOrderAddress[midL] == Address) {
							NodeOrderNumber[midL]++;
							break;
						}
					}

					if (midL == NodeNumber) {
						if (NodeNumber >= 64) {
							Element ExcElement;
							throw ExcElement;
						}
						NodeOrderAddress[NodeNumber] = Address;
						NodeOrderNumber[NodeNumber] = 1;
						NodeNumber++;
					}
				}

				ZeroElementFunction(EmptyElement, Node);
				
			}
		}

		if (NodeNumber == 0) {
			return true;
		}

		GetUIntElement(UIntElement) = NodeNumber * 2;
		UIntNewElementOrderFunction(UIntElement, MidOrder);

		OrderSize = 0;

		for (midI = 0; midI < NodeNumber; midI++) {

			Node |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, RCSLMIOF_Solution), Solution_AddNode), NodeOrderAddress[midI]);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, MapInformation);

			for (midJ = 0; midJ < OrderSize; midJ++) {
				GetEleOrder(ParaPair, 1) |= GetEleOrder(MidOrder, midJ * 2);

				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(GetEleOrder(MidOrder, midJ * 2 + 1))++;
					break;
				}
			}

			if (midJ == OrderSize) {
				CopyElementFunction(GetEleOrder(Node, MapInformation), GetEleOrder(MidOrder, OrderSize * 2));

				NewUIntElementFunction(EmptyElement, GetEleOrder(MidOrder, OrderSize * 2 + 1));

				GetUIntElement(GetEleOrder(MidOrder, OrderSize * 2 + 1)) = 1;

				OrderSize++;
			}

			ZeroElementFunction(EmptyElement, Node);
		}

		NewSolutionMatchInformationOrderFunction(EmptyElement, AimOrder);

		GetUIntElement(GetEleOrder(AimOrder, SMIO_End)) = OrderSize;

		GetUIntElement(UIntElement) = OrderSize * SMIO_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(AimOrder, SMIO_Order));

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation)
				&= GetEleOrder(MidOrder, midI * 2);

			UIntNewElementOrderFunction(GetEleOrder(MidOrder, midI * 2 + 1), 
				GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder));

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(MidOrder, midI * 2 + 1)); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));
			}

			GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)
				&= GetEleOrder(MidOrder, midI * 2 + 1);

			GetUIntElement(GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)) = 0;
		}

		for (midI = 0; midI < NodeNumber; midI++) {

			Node |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, RCSLMIOF_Solution), Solution_AddNode), NodeOrderAddress[midI]);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, MapInformation);

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(AimOrder, SMIO_End)); midJ++) {
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midJ * SMIO_OrderSize + SMIO_MapInformation);

				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Offset  = GetUIntElement(GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midJ * SMIO_OrderSize + SMIO_Number));

					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midJ * SMIO_OrderSize + SMIO_AddressOrder), Offset))
						= NodeOrderAddress[midI];

					GetUIntElement(GetEleOrder(GetEleOrder(AimOrder, SMIO_Order), midJ* SMIO_OrderSize + SMIO_Number))++;

					break;
				}
			}

			ZeroElementFunction(EmptyElement, Node);
		}

		ReleaseElementFunction(EmptyElement, MidOrder);

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, SLMIO_End)) + 1;
		UIntNewElementOrderFunction(UIntElement, MidOrder);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SLMIO_End)); midI++) {
			GetEleOrder(MidOrder, midI) &= GetEleOrder(GetEleOrder(Range, SLMIO_Order), midI);
		}

		GetEleOrder(MidOrder, GetUIntElement(GetEleOrder(Range, SLMIO_End))) &= AimOrder;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLMIO_Order));
		GetEleOrder(Range, SLMIO_Order) &= MidOrder;

		GetUIntElement(GetEleOrder(Range, SLMIO_End))++;

		GetEleOrder(Domain, RCSLMIOF_LastOrder) |= GetEleOrder(GetEleOrder(Range, SLMIO_Order), GetUIntElement(GetEleOrder(Range, SLMIO_End)) - 1);

		RecursionCalculateSolutionLevelMatchInformationOrderFunction(Domain, Range);

		return true;
	}

	Map RecursionCalculateSolutionLevelMatchInformationOrder(&ElementOrderSet, &SolutionLevelMatchInformationOrder, RecursionCalculateSolutionLevelMatchInformationOrderFunction);

	bool CalculateSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace RCSLMIOF_Parameter;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);

		RecursionCalculateSolutionLevelMatchInformationOrderFunction(ParaOrder, Range);

		return true;
	}

	Map CalculateSolutionLevelMatchInformationOrder(&OrderedPairSet, &SolutionLevelMatchInformationOrder, CalculateSolutionLevelMatchInformationOrderFunction);

	bool ReleaseSolutionLevelMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SLMIO_End)); midI++) {
			ReleaseSolutionMatchInformationOrderFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SLMIO_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLMIO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SLMIO_End));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionLevelMatchInformationOrder(&NullElementSet, &SolutionLevelMatchInformationOrder, ReleaseSolutionLevelMatchInformationOrderFunction);

	bool SolutionMatchParameterDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchParameterDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				return true;
			}
		}

		return false;
	}

	Set SolutionMatchParameterDictionaries(EmptyElement, SolutionMatchParameterDictionariesTest);

	bool NewSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchParameterDictionaries_Struct;
		 
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SMPD_End));

		GetUIntElement(GetEleOrder(Range, SMPD_End)) = 0;

		return true;
	}

	Map NewSolutionMatchParameterDictionaries(&NullElementSet, &NullElementSet, NewSolutionMatchParameterDictionariesFunction);

	bool SolutionManagerConstructSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace SolutionMatchParameterDictionaries_Struct;

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_PageSize));

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(GetEleOrder(Range, SMPD_End)) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SLPD_Parameter), SLPD_End));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, SMPD_End)) * SMPD_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMPD_Order));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMPD_End)); midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SLPD_Order), midI / PageSize), (midI % PageSize) * SLPD_OrderSize + SLPD_ParameterName),
				GetEleOrder(GetEleOrder(Range, SMPD_Order), midI * SMPD_OrderSize + SMPD_ParameterName));

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMPD_Order), midI * SMPD_OrderSize + SMPD_Number));
		}

		return true;
	}

	Map SolutionManagerConstructSolutionMatchParameterDictionaries(&SolutionLanguageParameterDictionaries, &SolutionMatchParameterDictionaries, SolutionManagerConstructSolutionMatchParameterDictionariesFunction);

	bool SelectSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchParameterDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), SMPD_End)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMPD_Order), midI * SMPD_OrderSize + SMPD_ParameterName);

			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				return true;
			}
		}
	
		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectSolutionMatchParameterDictionaries(&OrderedPairSet, &UIntSet, SelectSolutionMatchParameterDictionariesFunction);

	bool ReleaseSolutionMatchParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchParameterDictionaries_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMPD_End)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMPD_Order), midI * SMPD_OrderSize + SMPD_ParameterName));

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMPD_Order), midI * SMPD_OrderSize + SMPD_ParameterInformation));

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMPD_Order), midI * SMPD_OrderSize + SMPD_Number));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMPD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMPD_End));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchParameterDictionaries(&NullElementSet, &SolutionMatchParameterDictionaries, ReleaseSolutionMatchParameterDictionariesFunction);

	bool SolutionMatchInformationManagerTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchInformationManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				return true;
			}
		}

		return true;
	}

	Set SolutionMatchInformationManager(EmptyElement, SolutionMatchInformationManagerTest);

	bool NewSolutionMatchInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewSolutionMatchInformationManager(&NullElementSet, &NullElementSet, NewSolutionMatchInformationManagerFunction);

	bool SetSMIMSolutionManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		GetEleOrder(Range, SMIM_SolutionManager) |= Domain;

		return true;
	}

	Map SetSMIMSolutionManager(&SolutionInformationManager, &SolutionMatchInformationManager, SetSMIMSolutionManagerFunction);

	bool SetSMIMFirstLevelInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, SMIM_FirstLevelInformation), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SMIM_FirstLevelInformation) &= Domain;

		return true;
	}

	Map SetSMIMFirstLevelInformation(&SolutionMapMatchAddressOrder, &SolutionMatchInformationManager, SetSMIMFirstLevelInformationFunction);

	bool GetSMIMFirstLevelInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		Range &= GetEleOrder(Domain, SMIM_FirstLevelInformation);

		return true;
	}

	Map GetSMIMFirstLevelInformation(&SolutionMatchInformationManager, &SolutionMatchInformationManager, GetSMIMFirstLevelInformationFunction);

	bool SetSMIMLevelInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Domain, SMIM_LevelInformation), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SMIM_LevelInformation) &= Domain;

		return true;
	}

	Map SetSMIMLevelInformation(&SolutionLevelMatchInformationOrder, &SolutionMatchInformationManager, SetSMIMLevelInformationFunction);

	bool GetSMIMLevelInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		Range &= GetEleOrder(Domain, SMIM_LevelInformation);

		return true;
	}

	Map GetSMIMLevelInformation(&SolutionMatchInformationManager, &NullElementSet, GetSMIMLevelInformationFunction);

	bool ReleaseSolutionMatchInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SMIM_SolutionManager));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_FirstLevelInformation));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_LevelInformation));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchInformationManager(&NullElementSet, &SolutionMatchInformationManager, ReleaseSolutionMatchInformationManagerFunction);

	bool SolutionMatchInformationManagerDictionariesTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				return true;
			}
		}

		return false;
	}

	Set SolutionMatchInformationManagerDictionaries(EmptyElement, SolutionMatchInformationManagerDictionariesTest);

	bool NewSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIMD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_EmptyNumber)) = 0;

		return true;
	}

	Map NewSolutionMatchInformationManagerDictionaries(&NullElementSet, &NullElementSet, NewSolutionMatchInformationManagerDictionariesFunction);

	bool LoginSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectSolutionMatchInformationManagerDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End));
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_ExpandSize));

		if (End % PageSize == 0 && End / PageSize == GetEleOrderSize(GetEleOrder(Range, SMIMD_Order))) {
			Element NewOrder;

			GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, SMIMD_Order)) + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMIMD_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize * SMIMD_OrderSize;
			for (midI; midI < GetEleOrderSize(NewOrder); midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIMD_Order));
			GetEleOrder(Range, SMIMD_Order) &= NewOrder;
		}

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SMIMD_Order), End / PageSize), (End % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex));
		
		SortSolutionMatchInformationManagerDictionariesFunction(EmptyElement, Range);

		return true;
	}

	Map LoginSolutionMatchInformationManagerDictionaries(&SuperIndexSet, &SolutionMatchInformationManagerDictionaries, LoginSolutionMatchInformationManagerDictionariesFunction);

	bool LogoutSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		unsigned int Address = GetUIntElement(Domain);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIMD_Order), Address / PageSize), (Address % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_EmptyNumber))++;

		return true;
	}

	Map LogoutSolutionMatchInformationManagerDictionaries(&SuperIndexSet, &SolutionMatchInformationManagerDictionaries, LogoutSolutionMatchInformationManagerDictionariesFunction);

	bool SortSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End));

		unsigned int midI, midJ;
		
		bool SwapState;
		bool SwapActive;

		for (midI = 0; midI < End; midI++) {

			SwapState = true;

			for (midJ = End - 1; midJ > midI; midJ--) {
				SwapActive = false;

				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMIMD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex), NullElementSet)) {
					if(!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMIMD_Order), midJ / PageSize), (midJ % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex), NullElementSet)) {
						SwapActive = true;
					}
				}
				else if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMIMD_Order), midJ / PageSize), (midJ % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex), NullElementSet)) {

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMIMD_Order), midJ / PageSize), (midJ % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMIMD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex);

					SuperIndexLessFunction(ParaPair, BoolElement);

					if (GetBoolElement(BoolElement)) {
						SwapActive = true;
					}
				}
				if(SwapActive){
					SwapState = false;

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMIMD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SMIMD_Order), midJ / PageSize), (midJ % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex));

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMIMD_Order), (midJ - 1) / PageSize), ((midJ - 1) % PageSize) * SMIMD_OrderSize + SMIMD_Manager),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SMIMD_Order), midJ / PageSize), (midJ % PageSize) * SMIMD_OrderSize + SMIMD_Manager));
				}
			}

			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortSolutionMatchInformationManagerDictionaries(&NullElementSet, &SolutionMatchInformationManagerDictionaries, SortSolutionMatchInformationManagerDictionariesFunction);

	bool SelectSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIMD_Parameter), SMIMD_PageSize));
		unsigned int AimEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIMD_Parameter), SMIMD_End))
			- GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIMD_Parameter), SMIMD_EmptyNumber));

		unsigned int Start, End, MidAddress;

		Start = 0;
		End = AimEnd;

		while (1) {
			if (Start >= End) {
				break;
			}

			MidAddress = (Start + End) / 2;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMIMD_Order), MidAddress / PageSize), MidAddress % PageSize * SMIMD_OrderSize + SMIMD_SuperIndex);
		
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

	Map SelectSolutionMatchInformationManagerDictionaries(&OrderedPairSet, &UIntSet, SelectSolutionMatchInformationManagerDictionariesFunction);

	bool DefragmentSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_RetainSize));

		unsigned int AimSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End))
			- GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_EmptyNumber));

		if (AimSize / PageSize + RetainSize < GetEleOrderSize(GetEleOrder(Range, SMIMD_Order))) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;

			GetUIntElement(UIntElement) = AimSize / PageSize + RetainSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < AimSize / PageSize + RetainSize; midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI);
			}

			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, SMIMD_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIMD_Order));
			GetEleOrder(Range, SMIMD_Order) &= NewOrder;

			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End)) = AimSize;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_EmptyNumber)) = 0;
		}

		return true;
	}

	Map DefragmentSolutionMatchInformationManagerDictionaries(&NullElementSet, &SolutionMatchInformationManagerDictionaries, DefragmentSolutionMatchInformationManagerDictionariesFunction);

	bool ReadSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIMD_Parameter), SMIMD_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SMIMD_Order), Address / PageSize), (Address % PageSize) * SMIMD_OrderSize + SMIMD_Manager);

		return true;
	}

	Map ReadSolutionMatchInformationManagerDictionaries(&OrderedPairSet, &NullElementSet, ReadSolutionMatchInformationManagerDictionariesFunction);

	bool GetSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIMD_Parameter), SMIMD_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SMIMD_Order), Address / PageSize), (Address % PageSize) * SMIMD_OrderSize + SMIMD_Manager);

		return true;
	}

	Map GetSolutionMatchInformationManagerDictionaries(&OrderedPairSet, &NullElementSet, GetSolutionMatchInformationManagerDictionariesFunction);

	bool PutSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SMIMD_Order), Address / PageSize), (Address % PageSize) * SMIMD_OrderSize + SMIMD_Manager)
			&= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutSolutionMatchInformationManagerDictionaries(&OrderedPairSet, &SolutionMatchInformationManagerDictionaries, PutSolutionMatchInformationManagerDictionariesFunction);

	bool SolutionMatchInformationManagerDictionariesToInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIMD_Parameter), SMIMD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIMD_Parameter), SMIMD_End));
		unsigned int Number = End - GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIMD_Parameter), SMIMD_EmptyNumber));

		unsigned int Size;
		unsigned int midI;

		Size = sizeof(unsigned int);

		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex), NullElementSet)) {
				continue;
			}

			Size += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex).Size;
		}

		GetUIntElement(UIntElement) = Size;
		ResizeElementFunction(UIntElement, Range);

		*((unsigned int*)Range.KeySpace) = Number;

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < End; midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex), NullElementSet)) {
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) +
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex).Size;
		}

		return true;
	}

	Map SolutionMatchInformationManagerDictionariesToInformation(&SolutionMatchInformationManagerDictionaries, &NullElementSet, SolutionMatchInformationManagerDictionariesToInformationFunction);

	bool InformationToSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));

		unsigned int End = (*(unsigned int*)Domain.KeySpace);
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End)) = End;

		unsigned int AimSize = End / PageSize;

		GetUIntElement(UIntElement) = AimSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIMD_Order));

		GetUIntElement(UIntElement) = PageSize * SMIMD_OrderSize;
		
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMIMD_Order)); midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI));
		}

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < End; midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex));
		
			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMIMD_Order), midI / PageSize), (midI % PageSize) * SMIMD_OrderSize + SMIMD_SuperIndex).Size;
		}

		return true;
	}

	Map InformationToSolutionMatchInformationManagerDictionaries(&StreamSet, &SolutionMatchInformationManagerDictionaries, InformationToSolutionMatchInformationManagerDictionariesFunction);

	bool ReleaseSolutionMatchInformationManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManagerDictionaries_Struct;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMIMD_Order)); midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIMD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIMD_FirstSueprIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIMD_SecoundSuperIndex));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIMD_Parameter), SMIMD_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIMD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchInformationManagerDictionaries(&NullElementSet, &SolutionMatchInformationManagerDictionaries, ReleaseSolutionMatchInformationManagerDictionariesFunction);

	bool SolutionMatchParameterPackageTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchParameterPackage_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			return true;
		}

		return false;
	}

	Set SolutionMatchParameterPackage(EmptyElement, SolutionMatchParameterPackageTest);

	bool NewSolutionMatchParameterPackageFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchParameterPackage_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SMPP_Dictionaries));
		NewSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SMPP_Context));

		return true;
	}

	Map NewSolutionMatchParameterPackage(&NullElementSet, &NullElementSet, NewSolutionMatchParameterPackageFunction);

	bool ConstructSolutionMatchParameterPackageDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchParameterPackage_Struct;
		using namespace SolutionLanguageParameterDictionaries_Struct;

		CopySolutionLanguageParameterDictionariesFunction(Domain, GetEleOrder(Range, SMPP_Dictionaries));

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMPP_Dictionaries), SLPD_Parameter), SLPD_End));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMPP_ParameterNumber));

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMPP_ParameterNumber)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMPP_ParameterNumber), midI));
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMPP_ParameterNumber), midI)) = 0;
		}

		return true;
	}

	Map ConstructSolutionMatchParameterPackageDictionaries(&SolutionLanguageParameterDictionaries, &SolutionMatchParameterPackage, ConstructSolutionMatchParameterPackageDictionariesFunction);

	bool ReleaseSolutionMatchParameterPackageFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchParameterPackage_Struct;

		ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, GetEleOrder(Range, SMPP_Dictionaries));
		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, GetEleOrder(Range, SMPP_Context));

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMPP_ParameterNumber)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMPP_ParameterNumber), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMPP_ParameterNumber));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchParameterPackage(&NullElementSet, &SolutionMatchParameterPackage, ReleaseSolutionMatchParameterPackageFunction);

	bool SolutionMatchResultPackageTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchResultPackage_Struct;

		if (GetEleOrderSize(Ele) == 2) {
			return true;
		}

		return false;
	}

	Set SolutionMatchResultPackage(EmptyElement, SolutionMatchResultPackageTest);

	bool NewSolutionMatchResultPackageFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchResultPackage_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewSolutionMatchParameterPackageFunction(EmptyElement, GetEleOrder(Range, SMRP_ParameterPackage));

		return true;
	}

	Map NewSolutionMatchResultPackage(&NullElementSet, &NullElementSet, NewSolutionMatchResultPackageFunction);

	bool ConstructSMRPAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchResultPackage_Struct;
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionLevelMatchInformationOrder_Struct;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		// AddressOrder 槽 0 恒为首层、槽 k>=1 为 LevelInformation[k-1]，
		// 尺寸须为 更深层数+1——原实现按更深层数定尺寸，单层解法
		// (End=0) 建 0 长序后槽 0 越界写、递归匹配越界读。
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMIM_LevelInformation), SMIO_End)) + 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMRP_AddressOrder));

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMRP_AddressOrder)); midI++) {
			NewSolutionMapMatchAddressOrderFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMRP_AddressOrder), midI));
		}

		ConstructSolutionMapMatchAddressOrderFunction(GetEleOrder(Domain, SMIM_FirstLevelInformation), GetEleOrder(GetEleOrder(Range, SMRP_AddressOrder), 0));

		for (midI = 1; midI < GetEleOrderSize(GetEleOrder(Range, SMRP_AddressOrder)); midI++) {
			ConstructSolutionMapMatchAddressOrderFunction(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, SMIM_LevelInformation), SLMIO_Order), midI - 1),
				GetEleOrder(GetEleOrder(Range, SMRP_AddressOrder), midI));
		}

		return true;
	}

	Map ConstructSMRPAddressOrder(&SolutionMatchInformationManager, &SolutionMatchResultPackage, ConstructSMRPAddressOrderFunction);

	bool ConstructSMRPParameterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchResultPackage_Struct;

		ConstructSolutionMatchParameterPackageDictionariesFunction(Domain,
			GetEleOrder(Range, SMRP_ParameterPackage));

		return true;
	}

	Map ConstructSMRPParameterDictionaries(&SolutionLanguageParameterDictionaries, &SolutionMatchResultPackage, ConstructSMRPParameterDictionariesFunction);

	bool ReleaseSolutionMatchResultPackageFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchResultPackage_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMRP_AddressOrder)); midI++) {
			ReleaseSolutionMapMatchAddressOrderFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMRP_AddressOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMRP_AddressOrder));

		ReleaseSolutionMatchParameterPackageFunction(EmptyElement, GetEleOrder(Range, SMRP_ParameterPackage));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchResultPackage(&NullElementSet, &SolutionMatchResultPackage, ReleaseSolutionMatchResultPackageFunction);

	bool SolutionMatchFactoryTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchFactory_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				return true; 
			}
		}

		return false;
	}

	Set SolutionMatchFactory(EmptyElement, SolutionMatchFactoryTest);

	bool NewSolutionMatchFactoryFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SolutionMatchFactory_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewSolutionMatchFactory(&NullElementSet, &NullElementSet, NewSolutionMatchFactoryFunction);

	bool SetSolutionMatchFactoryQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SolutionMatchFactory_Struct;

		GetEleOrder(Range, SMF_QuestionFlowMap) |= Domain;

		return true;
	}

	Map SetSolutionMatchFactoryQuestionFlowMap(&QuestionFlowMap, &SolutionMatchFactory, SetSolutionMatchFactoryQuestionFlowMapFunction);

	bool SetSolutionMatchFactoryMatchInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchFactory_Struct;

		GetEleOrder(Range, SMF_MatchInformation) |= Domain;

		return true;
	}

	Map SetSolutionMatchFactoryMatchInformation(&SolutionMatchInformationManager, &SolutionMatchFactory, SetSolutionMatchFactoryMatchInformationFunction);

	bool SetSolutionMatchFactoryFirstLevelFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchFactory_Struct;

		GetEleOrder(Range, SMF_FirstLevel) |= Domain;

		return true;
	}

	Map SetSolutionMatchFactoryFirstLevel(&SolutionMapMatchAddressOrder, &SolutionMatchFactory, SetSolutionMatchFactoryFirstLevelFunction);
	
	bool ConstructSolutionMatchFactoryResultFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchFactory_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionMatchResultPackage_Struct;

		NewSolutionMatchResultPackageFunction(EmptyElement, GetEleOrder(Range, SMF_Result));

		ConstructSMRPAddressOrderFunction(GetEleOrder(Range, SMF_MatchInformation), GetEleOrder(Range, SMF_Result));

		ConstructSMRPParameterDictionariesFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMF_MatchInformation), SMIM_SolutionManager), SL_MapParameter), GetEleOrder(Range, SMF_Result));

		return true;
	}

	Map ConstructSolutionMatchFactoryResult(&NullElementSet, &SolutionMatchFactory, ConstructSolutionMatchFactoryResultFunction);

	bool GetSolutionMatchFactoryResultFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchFactory_Struct;

		Range &= GetEleOrder(Domain, SMF_Result);

		return true;
	}

	Map GetSolutionMatchFactoryResult(&SolutionMatchFactory, &NullElementSet, GetSolutionMatchFactoryResultFunction);

	bool SMFRMFirstLevelTestFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SMFRM_FLTF_Domain;

		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace SolutionLanguageContextDictionaries_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionLanguageExplainManager_Struct;

		using namespace SMFRMF_RPTF_Domain;

		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParameterTestDomain;
		GetUIntElement(UIntElement) = RPTF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, ParameterTestDomain);

		Element Node;
		Element AimNode;

		unsigned int midI, midJ;
		unsigned int Index;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, FLTF_FirstLevel), SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, FLTF_FirstLevel), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, FLTF_FirstLevel), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, FLTF_MapQuote);
				ReadQuestionFlowMapFunction(ParaPair, Node);

				Index = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, FLTF_FirstLevel), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset));

				{
					unsigned int AIdx = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, FLTF_FirstLevelInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), Index));
					Element& FMap = GetEleOrder(GetEleOrder(Domain, FLTF_SolutionManager), SL_FirstMap);
					SvcDiagF("[FLT] midI=%u midJ=%u idx=%u aidx=%u fmsz=%u\n",
						midI, midJ, Index, AIdx, GetEleOrderSize(FMap)); fflush(stderr);
				}
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, FLTF_FirstLevelInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), Index));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, FLTF_SolutionManager), SL_FirstMap);
				ReadSolutionLanguageNodeOrderFunction(ParaPair, AimNode);

				SvcDiagF("[FLT] aimnull=%d aimsz=%u nodtsz=%u aimdtsz=%u\n",
					(int)NullElementSetTest(AimNode, NullElementSet), AimNode.Size,
					GetEleOrder(Node, DomainTree).Size, GetEleOrder(AimNode, DomainTree).Size); fflush(stderr);
				GetEleOrder(ParameterTestDomain, RPTF_TestOrder) |= GetEleOrder(Node, DomainTree);
				GetEleOrder(ParameterTestDomain, RPTF_AimOrder) |= GetEleOrder(AimNode, DomainTree);
				GetEleOrder(ParameterTestDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, FLTF_ParameterPackage);
				GetEleOrder(ParameterTestDomain, RPTF_AimParameter) |= GetEleOrder(GetEleOrder(Domain, FLTF_SolutionManager), SL_MapParameter);
				GetEleOrder(ParameterTestDomain, RPTF_TestNumber) |= GetEleOrder(Domain, FLTF_TestNumber);
				SMFRMFRecursionParameterTestFunction(ParameterTestDomain, Range);

				if (!GetBoolElement(Range)) {
					ZeroElementFunction(EmptyElement, Node);
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

				GetEleOrder(ParameterTestDomain, RPTF_TestOrder) |= GetEleOrder(Node, RangeTree);
				GetEleOrder(ParameterTestDomain, RPTF_AimOrder) |= GetEleOrder(AimNode, RangeTree);
				GetEleOrder(ParameterTestDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, FLTF_ParameterPackage);
				GetEleOrder(ParameterTestDomain, RPTF_AimParameter) |= GetEleOrder(GetEleOrder(Domain, FLTF_SolutionManager), SL_MapParameter);
				GetEleOrder(ParameterTestDomain, RPTF_TestNumber) |= GetEleOrder(Domain, FLTF_TestNumber);
				SMFRMFRecursionParameterTestFunction(ParameterTestDomain, Range);

				if (!GetBoolElement(Range)) {
					ZeroElementFunction(EmptyElement, Node);
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

				ZeroElementFunction(EmptyElement, Node);
				ZeroElementFunction(EmptyElement, AimNode);
			}
		}

		GetBoolElement(Range) = true;

		return true;
	}

	Map SMFRMFirstLevelTest(&ElementOrderSet, &BoolSet, SMFRMFirstLevelTestFunction);

	bool SMFRMFirstLevelAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLevelMatchInformationOrder_Struct;
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionMatchInformationManager_Struct;

		unsigned int midI, midJ;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midNumber;

		Element MidOrder;

		Element AimLevelInformation;

		AimLevelInformation |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 0), SMIM_LevelInformation), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, 1)));

		GetUIntElement(GetEleOrder(Range, SMMAO_End)) = GetUIntElement(GetEleOrder(AimLevelInformation, SMIO_End));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, SMMAO_End)) * SMMAO_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMMAO_Order));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));
		
			midNumber = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) =
				GetUIntElement(GetEleOrder(GetEleOrder(AimLevelInformation, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));

			GetUIntElement(UIntElement) = midNumber * SMMAO_OffsetOrderSize;

			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder));

			MidOrder |= GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder);

			for (midJ = 0; midJ < midNumber; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(MidOrder, midJ * SMMAO_OffsetOrderSize + SMMAO_Offset));
				NewUIntElementFunction(EmptyElement, GetEleOrder(MidOrder, midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset));
				NewUIntElementFunction(EmptyElement, GetEleOrder(MidOrder, midJ * SMMAO_OffsetOrderSize + SMMAO_Address));

				GetUIntElement(GetEleOrder(MidOrder, midJ * SMMAO_OffsetOrderSize + SMMAO_Offset)) = 0;
				GetUIntElement(GetEleOrder(MidOrder, midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset)) = 0;
				GetUIntElement(GetEleOrder(MidOrder, midJ * SMMAO_OffsetOrderSize + SMMAO_Address)) = 0;
			}

			ZeroElementFunction(EmptyElement, MidOrder);
		}

		return true;
	}

	Map SMFRMFirstLevelAddress(&OrderedPairSet, &SolutionMapMatchAddressOrder, SMFRMFirstLevelAddressFunction);

	bool SMFRMNextLevelAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ, midK, midL;

		unsigned int FullP_End, FullP_Start;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) < 2) {
				continue;
			}

			for (midJ = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) - 1; midJ > 0; midJ--) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (midJ - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset);

				UIntLessFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (midJ - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset);

					for (midK = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)) - 1; midK >= midJ; midK--) {
						GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_SOffset);

						UIntLessFunction(ParaPair, BoolElement);

						if (GetBoolElement(BoolElement)) {

							FullP_End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));
							FullP_Start = midJ;

							SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (midJ - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset),
								GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_SOffset));

							for (midL = 0; midL < (FullP_End - FullP_Start) / 2; midL++) {
								SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
									Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (FullP_Start + midL) * SMMAO_OffsetOrderSize + SMMAO_SOffset),
									GetEleOrder(GetEleOrder(GetEleOrder(
										Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), (FullP_End - midL - 1) * SMMAO_OffsetOrderSize + SMMAO_SOffset));
							}

							break;
						}
					}

					if (midK == midJ - 1) {
						Element ExcElement;
						throw ExcElement;
					}

					break;
				}
			}

			if (midJ == 0) {
				for (midK = 0; midK < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midK++) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midK * SMMAO_OffsetOrderSize + SMMAO_SOffset)) = midK;
				}
			}
			else {
				break;
			}

		}

		return true;
	}

	Map SMFRMNextLevelAddress(&NullElementSet, &SolutionMapMatchAddressOrder, SMFRMNextLevelAddressFunction);

	bool SMFRMFLevelAddressFirstTestFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMapMatchAddressOrder_Struct;

		unsigned int midI, midJ;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {

				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_SOffset))
					!= midJ) {
					break;
				}

			}

			if (midJ != GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number))) {
				break;
			}
		}

		if (midI == GetUIntElement(GetEleOrder(Domain, SMMAO_End))) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map SMFRMFLevelAddressFirstTest(&SolutionMapMatchAddressOrder, &BoolSet, SMFRMFLevelAddressFirstTestFunction);

	bool SMFRMFLevelAddressCalculateFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace SMFRMF_LACF_Domain;

		Element LastLevel;
		LastLevel |= GetEleOrder(Domain, LACF_LastLevel);
		Element MapQuote;
		MapQuote |= GetEleOrder(Domain, LACF_QuoteMap);
		Element LastInformation;
		LastInformation |= GetEleOrder(Domain, LACF_LastInformation);
		Element ThisInformation;
		ThisInformation |= GetEleOrder(Domain, LACF_AimInformation);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ZeroNode;
		Element ZeroNode2;

		unsigned int midI, midJ, midK, midL;

		unsigned int Address, KeyAddress;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address))
					= UINT_MAX;
			}
		}

		for (midI = 0; midI < GetUIntElement(GetEleOrder(LastLevel, SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(LastLevel, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(LastLevel, SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
				GetEleOrder(ParaPair, 1) |= MapQuote;
				ReadQuestionFlowMapFunction(ParaPair, ZeroNode);

				for (midK = 0; midK < GetEleOrderSize(GetEleOrder(ZeroNode, PostQuestionOrder)); midK += 2) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(ZeroNode, PostQuestionOrder), midK);
					GetEleOrder(ParaPair, 1) |= MapQuote;
					ReadQuestionFlowMapFunction(ParaPair, ZeroNode2);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(ZeroNode2, MapInformation);
					GetEleOrder(ParaPair, 1) |= ThisInformation;
					SelectSolutionMatchInformationOrderFunction(ParaPair, UIntElement);

					if (GetUIntElement(UIntElement) == UINT_MAX) {
						ZeroElementFunction(EmptyElement, ZeroNode2);
						continue;
					}

					Address = GetUIntElement(UIntElement);

					for (midL = 0; midL < GetUIntElement (GetEleOrder(GetEleOrder(Range, SMMAO_Order), Address * SMMAO_OrderSize + SMMAO_Number)); midL++) {

						KeyAddress = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMMAO_Order), Address * SMMAO_OrderSize + SMMAO_AddressOrder), midL * SMMAO_OffsetOrderSize + SMMAO_Address));

						if (KeyAddress == UINT_MAX) {

							GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, SMMAO_Order), Address * SMMAO_OrderSize + SMMAO_AddressOrder), midL * SMMAO_OffsetOrderSize + SMMAO_Address))
								= GetUIntElement(GetEleOrder(GetEleOrder(ZeroNode, PostQuestionOrder), midK));

							break;
						}

						if (GetUIntElement(GetEleOrder(GetEleOrder(ZeroNode, PostQuestionOrder), midK))
							== KeyAddress) {
							break;
						}
					}

					if (midL == GetUIntElement(GetEleOrder(GetEleOrder(Range, SMMAO_Order), Address * SMMAO_OrderSize + SMMAO_Number))) {
						Element ExcElement;
						throw ExcElement;
					}

					ZeroElementFunction(EmptyElement, ZeroNode2);
				}

				ZeroElementFunction(EmptyElement, ZeroNode);
			}
		}

		ZeroElementFunction(EmptyElement, LastLevel);
		ZeroElementFunction(EmptyElement, MapQuote);
		ZeroElementFunction(EmptyElement, LastInformation);
		ZeroElementFunction(EmptyElement, ThisInformation);

		return true;
	}

	Map SMFRMFLevelAddressCalculate(&ElementOrderSet, &SolutionMapMatchAddressOrder, SMFRMFLevelAddressCalculateFunction);

	bool SMFRMFLinkTestFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);

		using namespace SMFRMF_LT_Domain;
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace QuestionNode_Struct;

		Element TestNode;
		Element AimNode;
		Element MidNode;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int OffsetIndex, SolutionIndex, MapIndex;

		unsigned int midI, midJ, midK, midL;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, LT_LastAddress), SMMAO_End)); midI++) {
			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, LT_LastAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number)); midJ++) {

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, LT_LastAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, LT_QuoteMap);
				ReadQuestionFlowMapFunction(ParaPair, TestNode);

				// AimNode 须先取再比序尺寸——原序先比后取，首迭代对空
				// AimNode 直接 GetEleOrder 解引用 nullptr 即 AV。
OffsetIndex = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, LT_LastAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Offset));

				SolutionIndex = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, LT_LastInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), OffsetIndex));

				GetUIntElement(UIntElement) = SolutionIndex;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, LT_SolutionManager), SL_FirstMap);
				SvcDiagF("[LT] pre-aim sidx=%u\n", SolutionIndex); fflush(stderr);
				try { ReadSolutionLanguageNodeOrderFunction(ParaPair, AimNode); }
				catch (Element&) { SvcDiagF("[LT] aim-exc\n"); fflush(stderr); GetBoolElement(Range) = false; return true; }
				SvcDiagF("[LT] aim anull=%d asz=%u\n", (int)NullElementSetTest(AimNode, NullElementSet), AimNode.Size); fflush(stderr);

				

				if (GetEleOrderSize(GetEleOrder(TestNode, PostQuestionOrder))
					< GetEleOrderSize(GetEleOrder(AimNode, PostQuestionOrder))) {
					GetBoolElement(Range) = false;
					ZeroElementFunction(EmptyElement, TestNode);
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

				SvcDiagF("[LT] pqo-sz=%u\n", GetEleOrderSize(GetEleOrder(AimNode, PostQuestionOrder))); fflush(stderr);
				for (midK = 0; midK < GetEleOrderSize(GetEleOrder(AimNode, PostQuestionOrder)); midK += 2) {
					SvcDiagF("[LT] k=%u\n", midK); fflush(stderr);

					SolutionIndex = GetUIntElement(GetEleOrder(GetEleOrder(AimNode, PostQuestionOrder), midK));
					MapIndex = GetUIntElement(GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midK));

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midK);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, LT_QuoteMap);
					ReadQuestionFlowMapFunction(ParaPair, MidNode);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(MidNode, MapInformation);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, LT_TestInformation);
					SelectSolutionMatchInformationOrderFunction(ParaPair, UIntElement);

					ZeroElementFunction(EmptyElement, MidNode);

					for (midL = 0; midL < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, LT_TestInformation), SMIO_Order), GetUIntElement(UIntElement) * SMIO_OrderSize + SMIO_Number)); midL++) {

						if (SolutionIndex == GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Domain, LT_TestInformation), SMIO_Order), GetUIntElement(UIntElement) * SMIO_OrderSize + SMIO_AddressOrder), midL))) {
							break;
						}

					}

					if (midL == GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, LT_TestInformation), SMIO_Order), GetUIntElement(UIntElement) * SMIO_OrderSize + SMIO_Number))) {
						GetBoolElement(Range) = false;
						break;
					}

					if (MapIndex != GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, LT_TestAddress), SMMAO_Order), GetUIntElement(UIntElement) * SMMAO_OrderSize + SMMAO_AddressOrder), midL * SMMAO_OffsetOrderSize + SMMAO_Address))) {
						GetBoolElement(Range) = false;
						break;
					}
				}

				// 先存 AimNode 后继序尺寸再清零——原序清零后
				// 再对空 AimNode 读 PostQuestionOrder 即 AV。
				unsigned int AimPQOSize = GetEleOrderSize(GetEleOrder(AimNode, PostQuestionOrder));
				ZeroElementFunction(EmptyElement, TestNode);
				ZeroElementFunction(EmptyElement, AimNode);

				if (midK != AimPQOSize) {
					return true;
				}
			}
		}

		GetBoolElement(Range) = true;

		return true;
	}

	Map SMFRMFLinkTest(&ElementOrderSet, &BoolSet, SMFRMFLinkTestFunction);

	bool SMFRMFRecursionParameterTestFunction(Element& Domain, Element& Range)
	{
		using namespace SMFRMF_RPTF_Domain;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace SolutionMatchResultPackage_Struct;
		using namespace SolutionMatchParameterPackage_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		if (GetEleOrder(Domain, RPTF_TestOrder).Size == 0) {

			if (GetEleOrder(Domain, RPTF_AimOrder).Size != 0) {
				SvcDiagF("[RPT] shape leaf-vs-order\n"); fflush(stderr);
				Element ExcElement;
				throw ExcElement;
			}

			SvcDiagF("[RPT] leaf-in tsz=%u asz=%u tks=%p aks=%p\n",
				GetEleOrder(Domain, RPTF_TestOrder).Size, GetEleOrder(Domain, RPTF_AimOrder).Size,
				(void*)GetEleOrder(Domain, RPTF_TestOrder).KeySpace,
				(void*)GetEleOrder(Domain, RPTF_AimOrder).KeySpace); fflush(stderr);

			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, RPTF_AimParameter), SLPD_Parameter), SLPD_PageSize));

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, RPTF_TestOrder), 1);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, RPTF_AimParameter);
			SvcDiagF("[RPT] pre-sel\n"); fflush(stderr);
			SelectSolutionLanguageParameterDictionariesFunction(ParaPair, Address);
			SvcDiagF("[RPT] sel=%u\n", GetUIntElement(Address)); fflush(stderr);

			if (GetUIntElement(Address) == UINT_MAX) {
				Element& Nm = GetEleOrder(GetEleOrder(Domain, RPTF_TestOrder), 1);
				SvcDiagF("[RPT] sel-miss lsz=%u\n", Nm.Size); fflush(stderr);
				Element ExcElement;
				throw ExcElement;
			}

			GetUIntElement(GetEleOrder(Domain, RPTF_TestNumber))++;
			SvcDiagF("[RPT] tn-inc\n"); fflush(stderr);


			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, RPTF_ParameterPackage), SMPP_Dictionaries), SLPD_Order), GetUIntElement(Address) / PageSize), (GetUIntElement(Address) % PageSize) * SLPD_OrderSize + SLPD_Information), NullElementSet)) {

				CopyElementFunction(GetEleOrder(GetEleOrder(Domain, RPTF_TestOrder), 0),

					GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, RPTF_ParameterPackage), SMPP_Dictionaries), SLPD_Order), GetUIntElement(Address) / PageSize), (GetUIntElement(Address) % PageSize) * SLPD_OrderSize + SLPD_Information));

				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, RPTF_ParameterPackage), SMPP_ParameterNumber), GetUIntElement(Address))) = 1;
			}
			else {

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, RPTF_TestOrder), 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, RPTF_ParameterPackage), SMPP_Dictionaries), SLPD_Order), GetUIntElement(Address) / PageSize), (GetUIntElement(Address) % PageSize) * SLPD_OrderSize + SLPD_Information);
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, RPTF_ParameterPackage), SMPP_ParameterNumber), GetUIntElement(Address)))++;
				}
				else {
					SvcDiagF("[RPT] bind-ne addr=%u\n", GetUIntElement(Address)); fflush(stderr);
					GetBoolElement(Range) = false;
					return true;
				}

			}

			GetBoolElement(Range) = true;
		}
		else {
			if (GetEleOrderSize(GetEleOrder(Domain, RPTF_AimOrder)) != GetEleOrderSize(GetEleOrder(Domain, RPTF_TestOrder))) {
				SvcDiagF("[RPT] size-mismatch test=%u aim=%u\n",
					GetEleOrderSize(GetEleOrder(Domain, RPTF_TestOrder)),
					GetEleOrderSize(GetEleOrder(Domain, RPTF_AimOrder))); fflush(stderr);
				Element ExcElement;
				throw ExcElement;
			}

			unsigned int midI;

			Element RecursionDomain;
			GetUIntElement(UIntElement) = RPTF_OrderSize;
			UIntNewElementOrderFunction(UIntElement, RecursionDomain);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, RPTF_TestOrder)); midI++) {

				GetEleOrder(RecursionDomain, RPTF_TestOrder) |= GetEleOrder(GetEleOrder(Domain, RPTF_TestOrder), midI);
				GetEleOrder(RecursionDomain, RPTF_AimOrder) |= GetEleOrder(GetEleOrder(Domain, RPTF_AimOrder), midI);
				GetEleOrder(RecursionDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, RPTF_ParameterPackage);
				GetEleOrder(RecursionDomain, RPTF_AimParameter) |= GetEleOrder(Domain, RPTF_AimParameter);
				GetEleOrder(RecursionDomain, RPTF_TestNumber) |= GetEleOrder(Domain, RPTF_TestNumber);

				SMFRMFRecursionParameterTestFunction(RecursionDomain, Range);

				if (!GetBoolElement(Range)) {
					break;
				}

			}
		}

		return true;
	}

	Map SMFRMFRecursionParameterTest(&ElementOrderSet, &BoolSet, SMFRMFRecursionParameterTestFunction);

	bool SMFRMRecursionReturnFunction(Element& Domain, Element& Range)
	{
		using namespace SMFRMF_RR_Domain;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace SolutionMatchParameterPackage_Struct;

		if (GetUIntElement(GetEleOrder(Domain, RR_ParameterNumber))
			== GetUIntElement(GetEleOrder(Domain, RR_ParameterEnd))) {
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, RR_AimParameter), SLPD_Parameter), SLPD_PageSize));

		if (GetEleOrder(Domain, RR_TestOrder).Size == 0) {
			if (GetEleOrder(Domain, RR_AimOrder).Size != 0) {
				Element ExcElement;
				throw ExcElement;
			}

			GetUIntElement(GetEleOrder(Domain, RR_ParameterNumber))++;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, RR_AimOrder), 1);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, RR_AimParameter);
			SelectSolutionLanguageParameterDictionariesFunction(ParaPair, Address);

			if (GetUIntElement(Address) == UINT_MAX) {
				Element ExcElement;
				throw ExcElement;
			}

			if (GetUIntElement(GetEleOrder(GetEleOrder(
				Range, SMPP_ParameterNumber), GetUIntElement(Address))) == 0) {
				Element ExcElement;
				throw ExcElement;
			}

			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMPP_ParameterNumber), GetUIntElement(Address)))--;

			if (GetUIntElement(GetEleOrder(GetEleOrder(
				Range, SMPP_ParameterNumber), GetUIntElement(Address))) == 0) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMPP_Dictionaries), SLPD_Order), GetUIntElement(Address) / PageSize), (GetUIntElement(Address) % PageSize) * SLPD_OrderSize + SLPD_Information));
			}
		}
		else {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element RecursionDomain;
			GetUIntElement(UIntElement) = RR_OrderSize;
			UIntNewElementOrderFunction(UIntElement, RecursionDomain);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, RR_TestOrder)); midI++) {

				GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(GetEleOrder(Domain, RR_TestOrder), midI);
				GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(GetEleOrder(Domain, RR_AimOrder), midI);
				GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(Domain, RR_AimParameter);
				GetEleOrder(RecursionDomain, RR_ParameterEnd) |= GetEleOrder(Domain, RR_ParameterEnd);
				GetEleOrder(RecursionDomain, RR_ParameterNumber) |= GetEleOrder(Domain, RR_ParameterNumber);

				SMFRMRecursionReturnFunction(RecursionDomain, Range);

				if (GetUIntElement(GetEleOrder(Domain, RR_ParameterNumber))
					== GetUIntElement(GetEleOrder(Domain, RR_ParameterEnd))) {
					return true;
				}
			}
		}

		return true;
	}

	Map SMFRMRecursionReturn(&ElementOrderSet, &SolutionMatchParameterPackage, SMFRMRecursionReturnFunction);

	bool SMFRMFParameterTestFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SolutionMapMatchAddressOrder_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionMatchInformationOrder_Struct;
		using namespace QuestionNode_Struct;
		using namespace SMFRMF_RPTF_Domain;
		using namespace SMFRMF_PTF_Domain;
		using namespace SMFRMF_RR_Domain;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element RecursionDomain;
		GetUIntElement(UIntElement) = RPTF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, RecursionDomain);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Node;
		Element AimNode;

		Element TestNumber;
		NewUIntElementFunction(EmptyElement, TestNumber);
		GetUIntElement(TestNumber) = 0;

		unsigned int midI, midJ;
		unsigned int AddressNumber;
		unsigned int SolutionIndex;
		bool RangeTestState;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, PTF_MatchAddress), SMMAO_End)); midI++) {

			AddressNumber = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PTF_MatchAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));

			for (midJ = 0; midJ < AddressNumber; midJ++) {

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, PTF_MatchAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PTF_MapQuote);
				ReadQuestionFlowMapFunction(ParaPair, Node);
				if (NullElementSetTest(Node, NullElementSet)) {
					SvcDiagF("[PTF] null-node\n"); fflush(stderr);
					GetBoolElement(Range) = false;
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

				SolutionIndex = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PTF_MatchInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));

				GetUIntElement(UIntElement) = SolutionIndex;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_FirstMap);
				ReadSolutionLanguageNodeOrderFunction(ParaPair, AimNode);

				GetEleOrder(RecursionDomain, RPTF_TestOrder) |= GetEleOrder(Node, DomainTree);
				GetEleOrder(RecursionDomain, RPTF_AimOrder) |= GetEleOrder(AimNode, DomainTree);
				GetEleOrder(RecursionDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, PTF_ParameterPackage);
				GetEleOrder(RecursionDomain, RPTF_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
				GetEleOrder(RecursionDomain, RPTF_TestNumber) |= TestNumber;

				SMFRMFRecursionParameterTestFunction(RecursionDomain, Range);

				RangeTestState = false;

				if (GetBoolElement(Range)) {
					ZeroElementFunction(EmptyElement, Node);
					ZeroElementFunction(EmptyElement, AimNode);
					break;
				}

				GetEleOrder(RecursionDomain, RPTF_TestOrder) |= GetEleOrder(Node, RangeTree);
				GetEleOrder(RecursionDomain, RPTF_AimOrder) |= GetEleOrder(AimNode, RangeTree);
				GetEleOrder(RecursionDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, PTF_ParameterPackage);
				GetEleOrder(RecursionDomain, RPTF_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
				GetEleOrder(RecursionDomain, RPTF_TestNumber) |= TestNumber;

				SMFRMFRecursionParameterTestFunction(RecursionDomain, Range);

				RangeTestState = true;

				if (GetBoolElement(Range)) {
					ZeroElementFunction(EmptyElement, Node);
					ZeroElementFunction(EmptyElement, AimNode);

					break;
				}

				ZeroElementFunction(EmptyElement, Node);
				ZeroElementFunction(EmptyElement, AimNode);
			}

			if (midJ != AddressNumber) {
				break;
			}
		}

		if (midI != GetUIntElement(GetEleOrder(GetEleOrder(Domain, PTF_MatchAddress), SMMAO_End))) {

			Element TestEnd;
			NewUIntElementFunction(EmptyElement, TestEnd);

			GetUIntElement(TestEnd) = GetUIntElement(TestNumber);

			GetUIntElement(TestNumber) = 0;

			GetBoolElement(Range) = false;

			unsigned int FirstEnd = midI;
			unsigned int SecoundEnd = midJ;

			for (midI = 0; midI < FirstEnd; midI++) {

				AddressNumber = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PTF_MatchAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_Number));

				for (midJ = 0; midJ < AddressNumber; midJ++) {

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, PTF_MatchAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PTF_MapQuote);
					ReadQuestionFlowMapFunction(ParaPair, Node);
				if (NullElementSetTest(Node, NullElementSet)) {
					SvcDiagF("[PTF] null-node\n"); fflush(stderr);
					GetBoolElement(Range) = false;
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

					SolutionIndex = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PTF_MatchInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));

					GetUIntElement(UIntElement) = SolutionIndex;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_FirstMap);
				ReadSolutionLanguageNodeOrderFunction(ParaPair, AimNode);

					GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(Node, DomainTree);
					GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(AimNode, DomainTree);
					GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
					GetEleOrder(RecursionDomain, RR_ParameterEnd) |= TestEnd;
					GetEleOrder(RecursionDomain, RR_ParameterNumber) |= TestNumber;
					SMFRMRecursionReturnFunction(RecursionDomain, GetEleOrder(Domain, PTF_ParameterPackage));

					GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(Node, RangeTree);
					GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(AimNode, RangeTree);
					GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
					GetEleOrder(RecursionDomain, RR_ParameterEnd) |= TestEnd;
					GetEleOrder(RecursionDomain, RR_ParameterNumber) |= TestNumber;
					SMFRMRecursionReturnFunction(RecursionDomain, GetEleOrder(Domain, PTF_ParameterPackage));

					ZeroElementFunction(EmptyElement, Node);
					ZeroElementFunction(EmptyElement, AimNode);
				}
			}

			for (midJ = 0; midJ < SecoundEnd; midJ++) {

				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, PTF_MatchAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PTF_MapQuote);
				ReadQuestionFlowMapFunction(ParaPair, Node);
				if (NullElementSetTest(Node, NullElementSet)) {
					SvcDiagF("[PTF] null-node\n"); fflush(stderr);
					GetBoolElement(Range) = false;
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

				SolutionIndex = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PTF_MatchInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));

				GetUIntElement(UIntElement) = SolutionIndex;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_FirstMap);
				ReadSolutionLanguageNodeOrderFunction(ParaPair, AimNode);

				GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(Node, DomainTree);
				GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(AimNode, DomainTree);
				GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
				GetEleOrder(RecursionDomain, RR_ParameterEnd) |= TestEnd;
				GetEleOrder(RecursionDomain, RR_ParameterNumber) |= TestNumber;
				SMFRMRecursionReturnFunction(RecursionDomain, GetEleOrder(Domain, PTF_ParameterPackage));

				GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(Node, RangeTree);
				GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(AimNode, RangeTree);
				GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
				GetEleOrder(RecursionDomain, RR_ParameterEnd) |= TestEnd;
				GetEleOrder(RecursionDomain, RR_ParameterNumber) |= TestNumber;
				SMFRMRecursionReturnFunction(RecursionDomain, GetEleOrder(Domain, PTF_ParameterPackage));

				ZeroElementFunction(EmptyElement, Node);
				ZeroElementFunction(EmptyElement, AimNode);
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, PTF_MatchAddress), SMMAO_Order), midI * SMMAO_OrderSize + SMMAO_AddressOrder), midJ * SMMAO_OffsetOrderSize + SMMAO_Address);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PTF_MapQuote);
			ReadQuestionFlowMapFunction(ParaPair, Node);
				if (NullElementSetTest(Node, NullElementSet)) {
					SvcDiagF("[PTF] null-node\n"); fflush(stderr);
					GetBoolElement(Range) = false;
					ZeroElementFunction(EmptyElement, AimNode);
					return true;
				}

			SolutionIndex = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PTF_MatchInformation), SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));

			GetUIntElement(UIntElement) = SolutionIndex;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_FirstMap);
			ReadSolutionLanguageNodeOrderFunction(ParaPair, AimNode);

			GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(Node, DomainTree);
			GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(AimNode, DomainTree);
			GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
			GetEleOrder(RecursionDomain, RR_ParameterEnd) |= TestEnd;
			GetEleOrder(RecursionDomain, RR_ParameterNumber) |= TestNumber;
			SMFRMRecursionReturnFunction(RecursionDomain, GetEleOrder(Domain, PTF_ParameterPackage));

			if (RangeTestState) {
				GetEleOrder(RecursionDomain, RR_TestOrder) |= GetEleOrder(Node, RangeTree);
				GetEleOrder(RecursionDomain, RR_AimOrder) |= GetEleOrder(AimNode, RangeTree);
				GetEleOrder(RecursionDomain, RR_AimParameter) |= GetEleOrder(GetEleOrder(Domain, PTF_SolutionManager), SL_MapParameter);
				GetEleOrder(RecursionDomain, RR_ParameterEnd) |= TestEnd;
				GetEleOrder(RecursionDomain, RR_ParameterNumber) |= TestNumber;
				SMFRMRecursionReturnFunction(RecursionDomain, GetEleOrder(Domain, PTF_ParameterPackage));
			}

			ZeroElementFunction(EmptyElement, Node);
			ZeroElementFunction(EmptyElement, AimNode);
		}
		else {
			GetBoolElement(Range) = true;
		}

		return true;
	}

	Map SMFRMFParameterTest(&ElementOrderSet, &BoolSet, SMFRMFParameterTestFunction);

	bool SolutionMatchFactoryRecursionMatchFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SolutionMatchResultPackage_Struct;

		using namespace SMFRMF_Domain;
		using namespace SMFRMF_PTF_Domain;
		using namespace SMFRMF_LT_Domain;
		using namespace SMFRMF_LACF_Domain;
		using namespace SolutionLevelMatchInformationOrder_Struct;

		bool MatchState = true;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element ParameterTestDomain;
		GetUIntElement(UIntElement) = PTF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, ParameterTestDomain);

		Element LinkTestDomain;
		GetUIntElement(UIntElement) = LT_OrderSize;
		UIntNewElementOrderFunction(UIntElement, LinkTestDomain);

		Element AddressCalculateDomain;
		GetUIntElement(UIntElement) = LACF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, AddressCalculateDomain);

		Element Node;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, SMFRMF_MatchInformation);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, SMFRMF_Floor);
		SvcDiagF("[RM] fla-pre\n"); fflush(stderr);
		try {
			SMFRMFirstLevelAddressFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMFRMF_Result), SMRP_AddressOrder), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor))));
		}
		catch (Element&) { SvcDiagF("[RM] fla-exc\n"); fflush(stderr); }
		SvcDiagF("[RM] fla-done\n"); fflush(stderr);

		Element LastInformation;

		GetEleOrder(AddressCalculateDomain, LACF_LastLevel) |= GetEleOrder(Domain, SMFRMF_LastLevel);
		GetEleOrder(AddressCalculateDomain, LACF_QuoteMap) |= GetEleOrder(Domain, SMFRMF_QuestionFlowMap);

		if (GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)) == 0) {
			LastInformation |= GetEleOrder(GetEleOrder(Domain, SMFRMF_MatchInformation), SMIM_FirstLevelInformation);
			GetEleOrder(AddressCalculateDomain, LACF_LastInformation) |= GetEleOrder(GetEleOrder(Domain, SMFRMF_MatchInformation), SMIM_FirstLevelInformation);
		}
		else {
			GetEleOrder(AddressCalculateDomain, LACF_LastInformation) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, SMFRMF_MatchInformation), SMIM_LevelInformation), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)) - 1);

			LastInformation |= GetEleOrder(AddressCalculateDomain, LACF_LastInformation);
		}

		// 无更深层级（LevelInformation 空/End 为 0 或 Floor 越界）：
		// 首层命中即整体命中——原实现无条件读 SLMIO_Order[Floor]，
		// 单层解法越界取垃圾元素后链式 AV。
		{
			Element& LI = GetEleOrder(GetEleOrder(Domain, SMFRMF_MatchInformation), SMIM_LevelInformation);
			bool NoDeeper = NullElementSetTest(LI, NullElementSet);
			if (!NoDeeper &&
				GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)) >=
				GetUIntElement(GetEleOrder(LI, SLMIO_End))) {
				NoDeeper = true;
			}
			if (NoDeeper) {
				GetBoolElement(Range) = true;
				ZeroElementFunction(EmptyElement, LastInformation);
				ZeroElementFunction(EmptyElement, Node);
				return true;
			}
		}

		GetEleOrder(AddressCalculateDomain, LACF_AimInformation) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, SMFRMF_MatchInformation), SMIM_LevelInformation), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)));

		SvcDiagF("[RM] lac-pre\n"); fflush(stderr);
		try {
			SMFRMFLevelAddressCalculateFunction(AddressCalculateDomain, GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, SMFRMF_Result), SMRP_AddressOrder), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor))));
		}
		catch (Element&) { SvcDiagF("[RM] lac-exc\n"); fflush(stderr); }
		SvcDiagF("[RM] lac-done\n"); fflush(stderr);

		Element LevelAddress;

		Element RecursionDomain;
		GetUIntElement(UIntElement) = SMFRMF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, RecursionDomain);

		unsigned int LevelEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain, SMFRMF_MatchInformation), SMIM_LevelInformation), SLMIO_End));

		while (1) {
			LevelAddress |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, SMFRMF_Result), SMRP_AddressOrder), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)));

			GetEleOrder(LinkTestDomain, LT_TestAddress) |= LevelAddress;
			GetEleOrder(LinkTestDomain, LT_LastAddress) |= GetEleOrder(Domain, SMFRMF_LastLevel);
			GetEleOrder(LinkTestDomain, LT_QuoteMap) |= GetEleOrder(Domain, SMFRMF_QuestionFlowMap);
			GetEleOrder(LinkTestDomain, LT_TestInformation) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, SMFRMF_MatchInformation), SMIM_LevelInformation), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)));
			GetEleOrder(LinkTestDomain, LT_LastInformation) |= LastInformation;
			GetEleOrder(LinkTestDomain, LT_SolutionManager) |= GetEleOrder(GetEleOrder(Domain, SMFRMF_MatchInformation), SMIM_SolutionManager);

			SvcDiagF("[RM] lt-pre\n"); fflush(stderr);
			try { SMFRMFLinkTestFunction(LinkTestDomain, BoolElement); }
			catch (Element&) { GetBoolElement(BoolElement) = false; SvcDiagF("[RM] lt-exc\n"); fflush(stderr); }
			SvcDiagF("[RM] lt-done\n"); fflush(stderr);

			bool TestPass = GetBoolElement(BoolElement);

			if (TestPass) {
				GetEleOrder(ParameterTestDomain, PTF_MatchAddress) |= LevelAddress;
				GetEleOrder(ParameterTestDomain, PTF_MapQuote) |= GetEleOrder(Domain, SMFRMF_QuestionFlowMap);
				GetEleOrder(ParameterTestDomain, PTF_MatchInformation) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, SMFRMF_MatchInformation), SMIM_LevelInformation), SLMIO_Order), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)));
				GetEleOrder(ParameterTestDomain, PTF_ParameterPackage) |= GetEleOrder(Domain, SMFRMF_ParameterPackage);
				GetEleOrder(ParameterTestDomain, PTF_SolutionManager) |= GetEleOrder(GetEleOrder(Domain, SMFRMF_MatchInformation), SMIM_SolutionManager);

				SvcDiagF("[RM] pt-pre\n"); fflush(stderr);
				try { SMFRMFParameterTestFunction(ParameterTestDomain, BoolElement); }
				catch (Element&) { GetBoolElement(BoolElement) = false; SvcDiagF("[RM] pt-exc\n"); fflush(stderr); }
				SvcDiagF("[RM] pt-done\n"); fflush(stderr);

				TestPass = GetBoolElement(BoolElement);
			}

			if (TestPass) {
				unsigned int NextFloor = GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor)) + 1;

				if (NextFloor == LevelEnd) {
					GetBoolElement(Range) = true;
					ZeroElementFunction(EmptyElement, LevelAddress);
					ZeroElementFunction(EmptyElement, LastInformation);
					return true;
				}

				GetEleOrder(RecursionDomain, SMFRMF_Floor) |= GetEleOrder(Domain, SMFRMF_Floor);
				GetUIntElement(GetEleOrder(RecursionDomain, SMFRMF_Floor)) = NextFloor;
				GetEleOrder(RecursionDomain, SMFRMF_LastLevel) |= LevelAddress;
				GetEleOrder(RecursionDomain, SMFRMF_QuestionFlowMap) |= GetEleOrder(Domain, SMFRMF_QuestionFlowMap);
				GetEleOrder(RecursionDomain, SMFRMF_MatchInformation) |= GetEleOrder(Domain, SMFRMF_MatchInformation);
				GetEleOrder(RecursionDomain, SMFRMF_ParameterPackage) |= GetEleOrder(Domain, SMFRMF_ParameterPackage);
				GetEleOrder(RecursionDomain, SMFRMF_Result) |= GetEleOrder(Domain, SMFRMF_Result);

				Element NextBool;
				NewBoolElementFunction(EmptyElement, NextBool);
				SolutionMatchFactoryRecursionMatchFunction(RecursionDomain, NextBool);

				if (GetBoolElement(NextBool)) {
					GetBoolElement(Range) = true;
					ZeroElementFunction(EmptyElement, LevelAddress);
					ZeroElementFunction(EmptyElement, LastInformation);
					return true;
				}
			}

			SMFRMNextLevelAddressFunction(EmptyElement, LevelAddress);

			SMFRMFLevelAddressFirstTestFunction(LevelAddress, BoolElement);

			ZeroElementFunction(EmptyElement, LevelAddress);

			if (GetBoolElement(BoolElement)) {
				break;
			}
		}

		ZeroSolutionMapMatchAddressOrderFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, SMFRMF_Result), SMRP_AddressOrder), GetUIntElement(GetEleOrder(Domain, SMFRMF_Floor))));

		GetBoolElement(Range) = false;

		ZeroElementFunction(EmptyElement, LastInformation);

		return true;
	}

	Map SolutionMatchFactoryRecursionMatch(&ElementOrderSet, &BoolSet, SolutionMatchFactoryRecursionMatchFunction);

	bool SolutionMatchFactoryMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchFactory_Struct;
		using namespace SolutionMatchInformationManager_Struct;
		using namespace SMFRMF_Domain;
		using namespace SolutionLanguageParameterDictionaries_Struct;
		using namespace SMFRM_FLTF_Domain;
		using namespace SolutionMatchResultPackage_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionLevelMatchInformationOrder_Struct;

		Element ParameterPackage;
		ParameterPackage |= GetEleOrder(GetEleOrder(Domain, SMF_Result), SMRP_ParameterPackage);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element FirstTestDomain;
		GetUIntElement(UIntElement) = FLTF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, FirstTestDomain);

		Element ParameterTestNumber;
		NewUIntElementFunction(EmptyElement, ParameterTestNumber);
		GetUIntElement(ParameterTestNumber) = 0;

		GetEleOrder(FirstTestDomain, FLTF_FirstLevel) |= GetEleOrder(Domain, SMF_FirstLevel);
		GetEleOrder(FirstTestDomain, FLTF_MapQuote) |= GetEleOrder(Domain, SMF_QuestionFlowMap);
		GetEleOrder(FirstTestDomain, FLTF_SolutionManager) |= GetEleOrder(GetEleOrder(Domain, SMF_MatchInformation), SMIM_SolutionManager);
		GetEleOrder(FirstTestDomain, FLTF_FirstLevelInformation) |= GetEleOrder(GetEleOrder(Domain, SMF_MatchInformation), SMIM_FirstLevelInformation);
		GetEleOrder(FirstTestDomain, FLTF_ParameterPackage) |= GetEleOrder(GetEleOrder(Domain, SMF_Result), SMRP_ParameterPackage);
		GetEleOrder(FirstTestDomain, FLTF_TestNumber) |= ParameterTestNumber;
		try {
			SMFRMFirstLevelTestFunction(FirstTestDomain, Range);
		}
		catch (Element&) {
			GetBoolElement(Range) = false;
			SvcDiagF("[SMF] flt-exc\n"); fflush(stderr);
		}
		SvcDiagF("[SMF] flt=%d tn=%u\n", (int)GetBoolElement(Range),
			GetUIntElement(ParameterTestNumber)); fflush(stderr);

		if (GetBoolElement(Range) == false) {
			return true;
		}

		// 无更深匹配层（SMIM_LevelInformation 空或 End=0）时首层
		// 命中即整体命中——单层父任务不进递归匹配。
		{
			Element& LI2 = GetEleOrder(GetEleOrder(Domain, SMF_MatchInformation), SMIM_LevelInformation);
			bool NoDeeper2 = NullElementSetTest(LI2, NullElementSet);
			if (!NoDeeper2 &&
				GetUIntElement(GetEleOrder(LI2, SLMIO_End)) == 0) {
				NoDeeper2 = true;
			}
			if (NoDeeper2) {
				GetBoolElement(Range) = true;
				SvcDiagF("[SMF] rec-skip\n"); fflush(stderr);
				return true;
			}
		}

		Element RecursionDomain;
		GetUIntElement(UIntElement) = SMFRMF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, RecursionDomain);

		Element FloorNumber;
		NewUIntElementFunction(EmptyElement, FloorNumber);
		GetUIntElement(FloorNumber) = 0;
		GetEleOrder(RecursionDomain, SMFRMF_Floor) |= FloorNumber;

		GetEleOrder(RecursionDomain, SMFRMF_LastLevel) |= GetEleOrder(
			Domain, SMF_FirstLevel);

		GetEleOrder(RecursionDomain, SMFRMF_QuestionFlowMap) |= GetEleOrder(Domain, SMF_QuestionFlowMap);
		GetEleOrder(RecursionDomain, SMFRMF_MatchInformation) |= GetEleOrder(Domain, SMF_MatchInformation);
		GetEleOrder(RecursionDomain, SMFRMF_ParameterPackage) |= ParameterPackage;
		GetEleOrder(RecursionDomain, SMFRMF_Result) |= GetEleOrder(Domain, SMF_Result);

		try {
			SolutionMatchFactoryRecursionMatchFunction(RecursionDomain, Range);
		}
		catch (Element&) {
			GetBoolElement(Range) = false;
			SvcDiagF("[SMF] rec-exc\n"); fflush(stderr);
		}
		SvcDiagF("[SMF] rec=%d\n", (int)GetBoolElement(Range)); fflush(stderr);

		return true;
	}

	Map SolutionMatchFactoryMain(&SolutionMatchFactory, &BoolSet, SolutionMatchFactoryMainFunction);

	bool ReleaseSolutionMatchFactoryFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchFactory_Struct;

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SMF_QuestionFlowMap));

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SMF_MatchInformation));

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SMF_FirstLevel));

		ReleaseSolutionMatchResultPackageFunction(EmptyElement, GetEleOrder(Range, SMF_Result));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMatchFactory(&NullElementSet, &SolutionMatchFactory, ReleaseSolutionMatchFactoryFunction);

	/*
	
	bool SolutionMatchInformationOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				return true;
			}
		}

		return false;
	}

	Set SolutionMatchInformationOrder(EmptyElement, SolutionMatchInformationOrderTest);

	bool NewSolutionMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchInformationOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;


		return true;
	}

	Map NewSolutionMatchInformationOrder(&NullElementSet, &NullElementSet, NewSolutionMatchInformationOrderFunction);

	bool ReleaseSolutionMatchInformationOrderFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map ReleaseSolutionMatchInformationOrder(&NullElementSet, &SolutionMatchInformationOrder, ReleaseSolutionMatchInformationOrderFunction);

	*/

	/*
	using namespace SolutionMatch_Pattern;

	using namespace SolutionMatch_Struct;

	bool SolutionMatchTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, SM_SuperIndex), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SM_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SM_Parameter)) == 2) {
						if (!(UIntSetTest(GetEleOrder(GetEleOrder(Ele, SM_Parameter), SM_ExistNumber), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SM_Parameter), SM_PreorderNumber), UIntSet))) {
							return false;
						}
					}
					unsigned int midI;
					for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, SM_Order)); midI++) {
						if (!ElementOrderSetTest(GetEleOrder(GetEleOrder(Ele, SM_Order), midI), ElementOrderSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}

		return true;
	}

	Set SolutionMatch(EmptyElement, SolutionMatchTest);

	bool SolutionMatchEntryExistFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Domain, 0), SM_PatternParameter);
		ElementEqualFunction(ParaPair, Range);

		return true;
	}

	Map SolutionMatchEntryExist(&OrderedPairSet, &BoolSet, SolutionMatchEntryExistFunction);

	bool SolutionMatchEntryExistTestFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ;
		Element InformationOrder;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_ExistNumber)); midI++) {
			InformationOrder |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_Information);
			for (midJ = 0; midJ < GetUIntElement(InformationOrder); midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(InformationOrder, midJ);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					GetBoolElement(Range) = true;
					return true;
				}
			}
			ZeroElementFunction(EmptyElement, InformationOrder);
		}

		GetBoolElement(Range) = false;

		return true;
	}

	Map SolutionMatchEntryExistTest(&OrderedPairSet, &BoolSet, SolutionMatchEntryExistTestFunction);

	bool SolutionMatchExistFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element AimElement;
		ReadQuestionFlowMapFunction(Domain, AimElement);

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ExistNumber)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(AimElement, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, SM_Order), midI);
			SolutionMatchEntryExistFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element ElementOrder;
				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SM_Order), midI)) + 1;
				UIntNewElementOrderFunction(UIntElement, ElementOrder);
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SM_Order), midI)); midJ++) {
					GetEleOrder(ElementOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), midJ);
				}
				CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(ElementOrder, midJ));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_Order));
				GetEleOrder(Range, SM_Order) &= ElementOrder;
			}
		}

		ZeroElementFunction(EmptyElement, AimElement);

		return true;
	}

	Map SolutionMatchExist(&OrderedPairSet, &SolutionMatch, SolutionMatchExistFunction);

	bool SolutionMatchPreorderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= Range;
		SolutionMatchEntryExistTestFunction(ParaPair, BoolElement);
		if (!GetBoolElement(BoolElement)) {
			return true;
		}

		Element ZeroElement;

		Element TestNode;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
		ReadQuestionFlowMapFunction(ParaPair, TestNode);

		unsigned int midI, midJ, midK, OrderSize;
		for (midI = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_ExistNumber));
			midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SM_Parameter), SM_PreorderNumber));
			midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(TestNode, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_PatternParameter), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(TestNode, PostQuestionOrder)); midJ += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ), NullElementSet)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(ZeroElement, MapInformation);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SM_Order), midI), SM_PatternParameter), 1);
					ElementEqualFunction(ParaPair, BoolElement);

					ZeroElementFunction(EmptyElement, ZeroElement);

					if (!GetBoolElement(BoolElement)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ);
					GetEleOrder(ParaPair, 0) |= Range;
					SolutionMatchEntryExistTestFunction(ParaPair, BoolElement);
					if (GetBoolElement(BoolElement)) {
						Element ElementOrder;
						OrderSize = GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SM_Order), midI), SM_Information));
						GetUIntElement(UIntElement) = OrderSize + 1;
						UIntNewElementOrderFunction(UIntElement, ElementOrder);

						for (midK = 0; midK < OrderSize; midK++) {
							GetEleOrder(ElementOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, SM_Order), midI), SM_Information), midJ);
						}

						NewOrderedPairFunction(EmptyElement, GetEleOrder(ElementOrder, midJ));
						CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(ElementOrder, midJ), 0));
						CopyElementFunction(GetEleOrder(GetEleOrder(TestNode, PostQuestionOrder), midJ),
							GetEleOrder(GetEleOrder(ElementOrder, midJ), 1));

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information));
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information) &= ElementOrder;
					}
				}
				continue;
			}
			
			GetEleOrder(ParaPair, 0) |= GetEleOrder(TestNode, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SM_Order), midI), SM_PatternParameter), 1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(TestNode, AntecedentQuestionOrder)); midJ += 2) {
					if (NullElementSetTest(GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ), NullElementSet)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
					ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(ZeroElement, MapInformation);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SM_Order), midI), SM_PatternParameter), 1);
					ElementEqualFunction(ParaPair, BoolElement);

					ZeroElementFunction(EmptyElement, ZeroElement);

					if (!GetBoolElement(BoolElement)) {
						continue;
					}

					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ);
					GetEleOrder(ParaPair, 0) |= Range;
					SolutionMatchEntryExistTestFunction(ParaPair, BoolElement);
					if (GetBoolElement(BoolElement)) {
						Element ElementOrder;
						OrderSize = GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, SM_Order), midI), SM_Information));
						GetUIntElement(UIntElement) = OrderSize + 1;
						UIntNewElementOrderFunction(UIntElement, ElementOrder);

						for (midK = 0; midK < OrderSize; midK++) {
							GetEleOrder(ElementOrder, midJ) &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, SM_Order), midI), SM_Information), midJ);
						}

						NewOrderedPairFunction(EmptyElement, GetEleOrder(ElementOrder, midJ));
						CopyElementFunction(GetEleOrder(GetEleOrder(TestNode, AntecedentQuestionOrder), midJ),
							GetEleOrder(GetEleOrder(ElementOrder, midJ), 0));
						CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(ElementOrder, midJ), 1));

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information));
						GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), SM_Information) &= ElementOrder;
					}
				}
				continue;
			}
		}

		ZeroElementFunction(EmptyElement, TestNode);

		return true;
	}

	Map SolutionMatchPreorder(&ElementOrderSet, &SolutionMatch, SolutionMatchPreorderFunction);

	bool SolutionMatchSatisfyTestFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, SM_Parameter), SM_PreorderNumber)); midI++) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Domain, SM_Order), midI), SM_Information), NullElementSet)) {
				GetBoolElement(Range) = false;
				return true;
			}
		}

		GetBoolElement(Range) = true;

		return true;
	}

	Map SolutionMatchSatisfyTest(&SolutionMatch, &BoolSet, SolutionMatchSatisfyTestFunction);

	bool SolutionMatchSatisfyReificationFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		Element ZeroElement;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_PreorderNumber)); midI++) {
			ZeroElement &= GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Order), midI), 0);
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SM_Order), midI));
			GetEleOrder(GetEleOrder(Range, SM_Order), midI) &= ZeroElement;
		}

		return true;
	}

	Map SolutionMatchSatisfyReification(&NullElementSet, &SolutionMatch, SolutionMatchSatisfyReificationFunction);
	
	*/

}