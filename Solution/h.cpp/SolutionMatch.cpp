#include"SolutionMatch.h"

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
			Size += GetEleOrder(GetEleOrder(Domain, SMIO_Order), midI).Size + sizeof(unsigned int);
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
				if (ElementOrderSetTest(GetEleOrder(Ele, SMIM_PageOrder), ElementOrderSet) &&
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
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMIM_PageOrder));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize)) * SMIM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), 0));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));
		NewSolutionMapInformationManagerHashPageFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), 0));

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
		for (midI = 0; midI < Domain.Size; midI++) {
			CalculateValue = CalculateValue * CalculateValue * (unsigned int)(GetEleOrder(Domain, 0).KeySpace[midI]) % PageSize;
		}

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SMIM_Parameter), SMIM_PageNumber)); midI++) {

			if ((GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMIM_PageOrder), midI), CalculateValue * SMIM_OrderSize + SMIM_MINumber)) == 0) &&
				NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMIM_PageOrder), midI), CalculateValue * SMIM_OrderSize + SMIM_MapInformation), NullElementSet)) {
				GetUIntElement(Range) = midI * PageSize + CalculateValue;
				return true;
			}

			if (GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), SMIM_Parameter), midI), CalculateValue * SMIM_OrderSize + SMIM_MapInformation).KeySpace == nullptr &&
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Parameter), midI), CalculateValue * SMIM_OrderSize + SMIM_MapInformation).Size > 0) {

			}
			else {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_PageOrder), midI), CalculateValue * SMIM_OrderSize + SMIM_MapInformation);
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

				if ((GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Parameter), midI), Address * SMIM_OrderSize + SMIM_MINumber)) == 0) &&
					NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Parameter), midI), Address * SMIM_OrderSize + SMIM_MapInformation), NullElementSet)) {
					GetUIntElement(Range) = Address + PageSize * midI;
					return true;
				}

				if (GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_Parameter), midI), Address * SMIM_OrderSize + SMIM_MapInformation).KeySpace == nullptr &&
					GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), SMIM_Parameter), midI), Address * SMIM_OrderSize + SMIM_MapInformation).Size > 0) {
					continue;
				}

				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), SMIM_PageOrder), midI), Address * SMIM_OrderSize + SMIM_MapInformation);
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midI * PageSize + Address;
					return true;
				}
			}
		}

		GetUIntElement(Range) = CalculateValue + PageSize * GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SMIM_Parameter), SMIM_PageSize));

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

		unsigned int midI, midJ;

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
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MapInformation), NullElementSet)){
				AddState = true;
			}
		}

		if (ExpandState) {
			Element NewOrder;

			GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize)) + 1;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMIM_PageOrder)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), midI);
			}

			GetUIntElement(UIntElement) = PageSize;
			NewSolutionMapInformationManagerHashPageFunction(UIntElement, GetEleOrder(NewOrder, midI));

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_PageOrder));
			GetEleOrder(Range, SMIM_PageOrder) &= NewOrder;

			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber))++;
		}

		if (AddState) {
			CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SMIM_PageOrder), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MapInformation));
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MINumber))++;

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

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MINumber)) == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), Address / PageSize), (Address % PageSize) * SMIM_OrderSize + SMIM_MINumber))--;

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
				ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMIM_PageOrder), midI), midJ * SMIM_OrderSize + SMIM_MapInformation));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SMIM_PageOrder), midI), midJ * SMIM_OrderSize + SMIM_MINumber));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_PageOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_PageOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashOffset));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_HashTestNumber));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMIM_Parameter), SMIM_PageNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMIM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionMapInformationManager(&NullElementSet, &SolutionMapInformationManager, ReleaseSolutionMapInformationManagerFunction);

	bool SolutionMatchAntecedentAddressOrderTest(Element& Ele, Set& S)
	{
		using namespace SolutionMatchAntecedentAddressOrder_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, SMAAO_Order), ElementOrderSet) &&
					UIntSetTest(GetEleOrder(Ele, SMAAO_End), UIntSet)) {
					unsigned int midI;
					for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, SMAAO_End)); midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, SMAAO_Order), midI), UIntSet)) {
							return false;
						}
					}

					return true;
				}
			}
		}

		return false;
	}

	Set SolutionMatchAntecedentAddressOrder(EmptyElement, SolutionMatchAntecedentAddressOrderTest);

	bool NewSolutionMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchAntecedentAddressOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SMAAO_End));
		GetUIntElement(GetEleOrder(Range, SMAAO_End)) = 0;

		return true;
	}

	Map NewSolutionMatchAntecedentAddressOrder(&NullElementSet, &NullElementSet, NewSolutionMatchAntecedentAddressOrderFunction);

	bool SolutionCalculateMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchAntecedentAddressOrder_Struct;
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI, midJ;

		unsigned int OrderSize;

		OrderSize = 0;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, Solution_RemoveNode)); midI++) {
			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), MapActiveState)) & 0x8 == QN_Parallel) {
				continue;
			}

			if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), AntecedentQuestionOrder)) == 0) {
				OrderSize++;
			}
		}

		GetUIntElement(GetEleOrder(Range, SMAAO_End)) = OrderSize;

		GetUIntElement(UIntElement) = OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SMAAO_Order));

		midJ = 0;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMAAO_Order)); midI++) {
			if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), MapActiveState)) & 0x8 == QN_Parallel) {
				continue;
			}

			if (GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_RemoveNode), midI), AntecedentQuestionOrder)) == 0) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMAAO_Order), midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(Range, SMAAO_Order), midJ)) = midI;
				midJ++;
			}
		}

		return true;
	}

	Map SolutionCalculateMatchAntecedentAddressOrder(&SolutionSet, &SolutionMatchAntecedentAddressOrder, SolutionCalculateMatchAntecedentAddressOrderFunction);

	bool SolutionMatchAntecedentAddressOrderToInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchAntecedentAddressOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI;

		GetUIntElement(UIntElement) = sizeof(unsigned int) * GetUIntElement(GetEleOrder(Domain, SMAAO_End));
		ResizeElementFunction(UIntElement, Range);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, SMAAO_End)); midI++) {
			((unsigned int*)Range.KeySpace)[midI] = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SMAAO_Order), midI));
		}

		return true;
	}

	Map SolutionMatchAntecedentAddressOrderToInformation(&SolutionMatchAntecedentAddressOrder, &NullElementSet, SolutionMatchAntecedentAddressOrderToInformationFunction);

	bool InformationToSolutionMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchAntecedentAddressOrder_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(GetEleOrder(Range, SMAAO_End)) = Domain.Size / sizeof(unsigned int);
		UIntNewElementOrderFunction(GetEleOrder(Range, SMAAO_End), GetEleOrder(Range, SMAAO_Order));

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, SMAAO_End)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMAAO_Order), midI));
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SMAAO_Order), midI)) = ((unsigned int*)Domain.KeySpace)[midI];
		}

		return true;
	}

	Map InformationToSolutionMatchAntecedentAddressOrder(&UniversalSet, &SolutionMatchAntecedentAddressOrder, InformationToSolutionMatchAntecedentAddressOrderFunction);

	bool ReleaseSolutionMatchAntecedentAddressOrderFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionMatchAntecedentAddressOrder_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, SMAAO_End)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SMAAO_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMAAO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SMAAO_End));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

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