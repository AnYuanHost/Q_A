#include"SolutionBootstrap.h"
#include"SolutionMatchTest.h"
#include"BootstrapIntentionalitySuperIndex.h"

#include"Intentionality/h.cpp/All_Intentionality.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"

#include"I_O/h.cpp/All_I_O.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Language/h.cpp/All_Language.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Math/h.cpp/All_Math.h"
#include"Language_IO/h.cpp/All_Language_IO.h"

namespace Q_A {

	/*

	using namespace BootstrapCaptureDictionaries_Struct;

	bool BootstrapCaptureDictionariesTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, BootstrapCapture_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, BootstrapCapture_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, BootstrapCapture_Parameter)) == 1) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, BootstrapCapture_Parameter), BootstrapCapture_Number), UIntSet)) {
							return false;
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set BootstrapCaptureDictionaries(EmptyElement, BootstrapCaptureDictionariesTest);

	bool NewBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, BootstrapCapture_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number)) = 0;

		return true;
	}

	Map NewBootstrapCaptureDictionaries(&NullElementSet, &NullElementSet, NewBootstrapCaptureDictionariesFunction);

	bool LoginBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number));

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), midI), BootstrapCapture_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element ExcElement;
				throw ExcElement;
			}
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;

		GetUIntElement(UIntElement) = OrderSize + 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI);
		}

		NewOrderedPairFunction(EmptyElement, GetEleOrder(EleOrder, OrderSize));
		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(EleOrder, OrderSize), BootstrapCapture_SuperIndex));
		GetEleOrder(GetEleOrder(EleOrder, OrderSize), BootstrapCapture_Dictionaries) &= GetEleOrder(Domain, 1);

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BootstrapCapture_Order));
		GetEleOrder(Range, BootstrapCapture_Order) &= EleOrder;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number))++;

		return true;
	}

	Map LoginBootstrapCaptureDictionaries(&OrderedPairSet, &BootstrapCaptureDictionaries, LoginBootstrapCaptureDictionariesFunction);

	bool LogoutBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number));

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI), BootstrapCapture_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				break;
			}
		}

		if (midI == OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;
		GetUIntElement(UIntElement) = OrderSize - 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		unsigned int Index = midI;
		for (midI = 0; midI < Index; midI++) {
			GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI);
		}

		unsigned int midJ;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI), BootstrapCapture_SuperIndex));
		for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI), BootstrapCapture_Dictionaries)); midJ++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI), BootstrapCapture_Dictionaries), midJ));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI), BootstrapCapture_Dictionaries));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI));

		for (midI++; midI < OrderSize; midI++) {
			GetEleOrder(EleOrder, midI - 1) &= GetEleOrder(GetEleOrder(Range, BootstrapCapture_Order), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BootstrapCapture_Order));
		GetEleOrder(Range, BootstrapCapture_Order) &= EleOrder;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number))--;

		return true;
	}

	Map LogoutBootstrapCaptureDictionaries(&SuperIndexSet, &BootstrapCaptureDictionaries, LogoutBootstrapCaptureDictionariesFunction);

	bool SelectBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BootstrapCapture_Parameter), BootstrapCapture_Number)); midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BootstrapCapture_Order), midI), BootstrapCapture_Dictionaries)); midJ+=2){
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BootstrapCapture_Order), midI), BootstrapCapture_Dictionaries), midJ);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BootstrapCapture_Order), midI), BootstrapCapture_Dictionaries), midJ | 0x1),
						Range);
					break;
				}
			}
		}
		

		return true;
	}

	Map SelectBootstrapCaptureDictionaries(&OrderedPairSet, &NullElementSet, SelectBootstrapCaptureDictionariesFunction);

	bool SelectAllBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element CycleAddress;
		NewUIntElementFunction(EmptyElement, CycleAddress);
		Element CycleNextAddress;
		NewUIntElementFunction(EmptyElement, CycleNextAddress);

		FirstProcessedQuestionFlowMapFunction(GetEleOrder(Domain, 0), CycleAddress);

		unsigned int PendingNumber = 0;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);

			PendingNumber++;
		}

		if (PendingNumber == 0) {
			return true;
		}

		Element PendingOrder;

		GetUIntElement(UIntElement) = PendingNumber;
		UIntNewElementOrderFunction(UIntElement, PendingOrder);

		FirstProcessedQuestionFlowMapFunction(GetEleOrder(Domain, 0), CycleAddress);

		PendingNumber = 0;

		Element ZeroElement;
		Element SuperIndex;

		while (1) {
			if (GetUIntElement(CycleAddress) == UINT_MAX) {
				break;
			}

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
			NextQuestionFlowMapAddressFunction(ParaPair, CycleNextAddress);

			GetEleOrder(ParaPair, 0) |= CycleAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(ZeroElement, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			SelectBootstrapCaptureDictionariesFunction(ParaPair, SuperIndex);

			if (!NullElementSetTest(SuperIndex, NullElementSet)) {
				NewOrderedPairFunction(EmptyElement, GetEleOrder(PendingOrder, PendingNumber));
				CopyElementFunction(CycleAddress, GetEleOrder(GetEleOrder(PendingOrder, PendingNumber), 0));
				GetEleOrder(GetEleOrder(PendingOrder, PendingNumber), 1) &= SuperIndex;
				
				PendingNumber++;
			}

			GetUIntElement(CycleAddress) = GetUIntElement(CycleNextAddress);
		}

		GetUIntElement(UIntElement) = PendingNumber;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < PendingNumber; midI++) {
			GetEleOrder(Range, midI) &= GetEleOrder(PendingOrder, midI);
		}

		return true;
	}

	Map SelectAllBootstrapCaptureDictionaries(&ElementOrderSet, &NullElementSet, SelectAllBootstrapCaptureDictionariesFunction);

	bool ReleaseBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BootstrapCapture_Parameter), BootstrapCapture_Number));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BootstrapCapture_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapCaptureDictionaries(&NullElementSet, &BootstrapCaptureDictionaries, ReleaseBootstrapCaptureDictionariesFunction);

	bool BootstrapCaptureOutTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) > (GetEleOrderSize(GetEleOrder(Domain, 1)) / 2);

		return true;
	}

	Map BootstrapCaptureOutTest(&OrderedPairSet, &BoolSet, BootstrapCaptureOutTestFunction);

	*/

	bool BootstrapSolutionDictionariesManagerTest(Element& Ele, Set& S)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, BSDM_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDM_Parameter), BSDM_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDM_Parameter), BSDM_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDM_Parameter), BSDM_ExpandSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDM_Parameter), BSDM_RetainSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDM_Parameter), BSDM_EmptyNumber), UIntSet)) {
						return true;
					}
				}
			}
		}
		return false;
	}

	Set BootstrapSolutionDictionariesManager(EmptyElement, BootstrapSolutionDictionariesManagerTest);

	bool NewBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, BSDM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_EmptyNumber));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_EmptyNumber)) = 0;

		return true;
	}

	Map NewBootstrapSolutionDictionariesManager(&NullElementSet, &NullElementSet, NewBootstrapSolutionDictionariesManagerFunction);

	bool SelectBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_End)) -
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_EmptyNumber)) == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_End));

		unsigned int midAddress;
		unsigned int Start = 0;

		while (1) {
			if (Start >= End) {
				break;
			}

			midAddress = (Start + End) / 2;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), BSDM_Order), midAddress / PageSize), (midAddress % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midAddress;
				return true;
			}

			SuperIndexLessFunction(ParaPair, BoolElement);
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

	Map SelectBootstrapSolutionDictionariesManager(&OrderedPairSet, &UIntSet, SelectBootstrapSolutionDictionariesManagerFunction);

	bool LoginBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Address);

		if (GetUIntElement(Address) != UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End));

		if (End % PageSize == 0 &&
			GetEleOrderSize(GetEleOrder(Range, BSDM_Order)) == End / PageSize) {

			unsigned int PageEnd = End / PageSize;
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_ExpandSize));
			
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			GetUIntElement(UIntElement) = PageEnd + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < PageEnd; midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, BSDM_Order), midI);
			}

			GetUIntElement(UIntElement) = PageSize * BSDM_OrderSize;
			for (midI = 0; midI < PageEnd + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BSDM_Order));
			GetEleOrder(Range, BSDM_Order) &= NewOrder;
		}

		CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
			Range, BSDM_Order), End / PageSize), (End % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End))++;

		SortBootstrapSolutionDictionariesManagerFunction(EmptyElement, Range);

		return true;
	}

	Map LoginBootstrapSolutionDictionariesManager(&SuperIndexSet, &BootstrapSolutionDictionariesManager, LoginBootstrapSolutionDictionariesManagerFunction);

	bool LogoutBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(UIntElement);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap), BSDMDM_Release)).MapActive(
				EmptyElement,
				GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries)
			);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_EmptyNumber))++;

		return true;
	}

	Map LogoutBootstrapSolutionDictionariesManager(&SuperIndexSet, &BootstrapSolutionDictionariesManager, LogoutBootstrapSolutionDictionariesManagerFunction);

	bool ReadBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Parameter), BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Order), Address / PageSize), (Address % PageSize)* BSDM_OrderSize + BSDM_Dictionaries);

		return true;
	}

	Map ReadBootstrapSolutionDictionariesManagerDictionaries(&OrderedPairSet, &NullElementSet, ReadBootstrapSolutionDictionariesManagerDictionariesFunction);

	bool SetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(
			Range, BSDM_Parameter), BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries)
			&= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetBootstrapSolutionDictionariesManagerDictionaries(&OrderedPairSet, &BootstrapSolutionDictionariesManager, SetBootstrapSolutionDictionariesManagerDictionariesFunction);

	bool GetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Parameter), BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);

		return true;
	}

	Map GetBootstrapSolutionDictionariesManagerDictionaries(&OrderedPairSet, &NullElementSet, GetBootstrapSolutionDictionariesManagerDictionariesFunction);

	bool ReadBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Parameter), BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap);

		return true;
	}

	Map ReadBootstrapSolutionDictionariesManagerDictionariesMap(&OrderedPairSet, &NullElementSet, ReadBootstrapSolutionDictionariesManagerDictionariesMapFunction);

	bool SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(
			Range, BSDM_Parameter), BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap)
			&= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetBootstrapSolutionDictionariesManagerDictionariesMap(&OrderedPairSet, &BootstrapSolutionDictionariesManager, SetBootstrapSolutionDictionariesManagerDictionariesMapFunction);

	bool GetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Parameter), BSDM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), BSDM_Order), Address / PageSize), (Address % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap);

		return true;
	}

	Map GetBootstrapSolutionDictionariesManagerDictionariesMap(&OrderedPairSet, &NullElementSet, GetBootstrapSolutionDictionariesManagerDictionariesMapFunction);

	bool SortBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End));

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int midI, midJ, midK;
		unsigned int Start;

		for (midI = 0; midI < End; midI++) {
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
				break;
			}
		}

		if (midI == End) {
			return true;
		}
		else {
			Start = midI;
		}

		bool SwapState;

		for (midI = End - 1; midI > Start; midI--) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
				continue;
			}

			SwapState = true;

			for (midJ = Start; midJ < midI;) {
				for (midK = midJ + 1; midK < midI; midK++) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), midK / PageSize), (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
						break;
					}
				}

				if (midK == End) {
					break;
				}
				else {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), midK / PageSize), (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex);

					SuperIndexLessFunction(ParaPair, BoolElement);

					if (GetBoolElement(BoolElement)) {
						SwapState = false;

						SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex),
							GetEleOrder(GetEleOrder(GetEleOrder(
								Range, BSDM_Order), midK / PageSize), (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

						SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_Dictionaries),
							GetEleOrder(GetEleOrder(GetEleOrder(
								Range, BSDM_Order), midK / PageSize), (midK % PageSize) * BSDM_OrderSize + BSDM_Dictionaries));

						SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap),
							GetEleOrder(GetEleOrder(GetEleOrder(
								Range, BSDM_Order), midK / PageSize), (midK % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap));
					}

					midJ = midK;
				}

				if (SwapState) {
					break;
				}
			}
		}

		return true;
	}

	Map SortBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, SortBootstrapSolutionDictionariesManagerFunction);

	bool DefragmentBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End));

		unsigned int midI, midJ;

		bool SwapState;

		for (midI = End - 1; midI > 0; midI--) {
			SwapState = true;

			for (midJ = 0; midJ < midI; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet) &&
					!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), (midJ + 1) / PageSize), ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex), NullElementSet)) {
					SwapState = false;

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, BSDM_Order), (midJ + 1) / PageSize), ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_DictionariesSuperIndex));

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_Dictionaries),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, BSDM_Order), (midJ + 1) / PageSize), ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_Dictionaries));

					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, BSDM_Order), midJ / PageSize), (midJ % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap),
						GetEleOrder(GetEleOrder(GetEleOrder(
							Range, BSDM_Order), (midJ + 1) / PageSize), ((midJ + 1) % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap));
				}
			}

			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map DefragmentBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, DefragmentBootstrapSolutionDictionariesManagerFunction);

	bool RetainBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_RetainSize));
		unsigned int EmptyNumber = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_EmptyNumber));

		unsigned int AimSize = End - EmptyNumber;
		unsigned int AimPageSize = (AimSize + PageSize - 1) / PageSize;

		if (GetEleOrderSize(GetEleOrder(Range, BSDM_Order)) > (AimPageSize + RetainSize)) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;
			GetUIntElement(UIntElement) = AimPageSize + RetainSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			unsigned int midI;
			for (midI = 0; midI < AimPageSize + RetainSize; midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, BSDM_Order), midI);
			}

			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, BSDM_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Order), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BSDM_Order));

			GetEleOrder(Range, BSDM_Order) &= NewOrder;
		}

		return true;
	}

	Map RetainBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, RetainBootstrapSolutionDictionariesManagerFunction);

	bool ReleaseBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDM_Parameter), BSDM_EmptyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BSDM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapSolutionDictionariesManager(&NullElementSet, &BootstrapSolutionDictionariesManager, ReleaseBootstrapSolutionDictionariesManagerFunction);

	bool BootstrapSDMLoginoutDictionariesTest(Element& Ele, Set& S)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, BSDMLD_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, BSDMLD_Parameter)) == 3) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDMLD_Parameter), BSDMLD_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDMLD_Parameter), BSDMLD_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, BSDMLD_Parameter), BSDMLD_End), UIntSet)) {
							return true;
						}
					}
				}
			}
		}
		return false;
	}

	Set BootstrapSDMLoginoutDictionaries(EmptyElement, BootstrapSDMLoginoutDictionariesTest);

	bool NewBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, BSDMLD_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_End)) = 0;

		return true;
	}

	Map NewBootstrapSDMLoginoutDictionaries(&NullElementSet, &NullElementSet, NewBootstrapSDMLoginoutDictionariesFunction);

	bool LoginBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_End));

		if (End % PageSize == 0 &&
			GetEleOrderSize(GetEleOrder(Range, BSDMLD_Order)) == End / PageSize) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_ExpandSize));
			
			unsigned int midI;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element NewOrder;

			GetUIntElement(UIntElement) = (End / PageSize) + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, NewOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, BSDMLD_Order)); midI++) {
				GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, BSDMLD_Order), midI);
			}

			GetUIntElement(UIntElement) = BSDMLD_OrderSize * PageSize;
			for (midI; midI < (End / PageSize) + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BSDMLD_Order));
			GetEleOrder(Range, BSDMLD_Order) &= NewOrder;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDMLD_Order), End / PageSize), (End % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex)
			&= GetEleOrder(Domain, 0);
		GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDMLD_Order), End / PageSize), (End % PageSize) * BSDMLD_OrderSize + BSDMLD_Dictionaries)
			&= GetEleOrder(Domain, 1);
		GetEleOrder(GetEleOrder(GetEleOrder(Range, BSDMLD_Order), End / PageSize), (End % PageSize) * BSDMLD_OrderSize + BSDMLD_DictionariesMap)
			&= GetEleOrder(Domain, 2);

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Order), BSDMLD_End))++;

		return true;
	}

	Map LoginBootstrapSDMLoginoutDictionaries(&ElementOrderSet, &BootstrapSDMLoginoutDictionaries, LoginBootstrapSDMLoginoutDictionariesFunction);

	bool ZeroBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		unsigned int midI;

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, BSDMLD_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Order), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BSDMLD_Order));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_End)) = 0;

		return true;
	}

	Map ZeroBootstrapSDMLoginoutDictionaries(&NullElementSet, &BootstrapSDMLoginoutDictionaries, ZeroBootstrapSDMLoginoutDictionariesFunction);

	bool ReleaseBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, BSDMLD_Parameter), BSDMLD_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, BSDMLD_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseBootstrapSDMLoginoutDictionaries(&NullElementSet, &BootstrapSDMLoginoutDictionaries, ReleaseBootstrapSDMLoginoutDictionariesFunction);

	bool BootstrapSDMLoginoutDictionariesLoginFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDMLD_Parameter), BSDMLD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDMLD_Parameter), BSDMLD_End));

		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		for (midI = 0; midI < End; midI++) {

			LoginBootstrapSolutionDictionariesManagerFunction(
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, BSDMLD_Order), midI / PageSize), (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex),
					Range
				);

			SortBootstrapSolutionDictionariesManagerFunction(EmptyElement, Range);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, BSDMLD_Order), midI / PageSize), (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex);
			GetEleOrder(ParaPair, 1) |= Range;

			SelectBootstrapSolutionDictionariesManagerFunction(ParaPair, Address);

			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) &= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, BSDMLD_Order), midI / PageSize), (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_Dictionaries);

			SetBootstrapSolutionDictionariesManagerDictionariesFunction(ParaPair, Range);

			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) &= GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, BSDMLD_Order), midI / PageSize), (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_DictionariesMap);

			SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(ParaPair, Range);
		}

		ZeroBootstrapSDMLoginoutDictionariesFunction(EmptyElement, Domain);

		return true;
	}

	Map BootstrapSDMLoginoutDictionariesLogin(&BootstrapSDMLoginoutDictionaries, &BootstrapSolutionDictionariesManager, BootstrapSDMLoginoutDictionariesLoginFunction);

	bool BootstrapSDMLoginoutDictionariesLogoutFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSDMLoginoutDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDMLD_Parameter), BSDMLD_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDMLD_Parameter), BSDMLD_End));

		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element Dictionaries;
		Element DictionariesMap;

		for (midI = 0; midI < End; midI++) {

			LogoutBootstrapSolutionDictionariesManagerFunction(
				GetEleOrder(GetEleOrder(GetEleOrder(Domain, BSDMLD_Order), midI / PageSize), (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex),
				Range
			);

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Domain, BSDMLD_Order), midI / PageSize), (midI % PageSize) * BSDMLD_OrderSize + BSDMLD_SuperIndex));
		}

		return true;
	}

	Map BootstrapSDMLoginoutDictionariesLogout(&BootstrapSDMLoginoutDictionaries, &BootstrapSolutionDictionariesManager, BootstrapSDMLoginoutDictionariesLogoutFunction);

	bool BootstrapBranchControlNormalTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;

		GetUIntElement(Range) = BBC_Normal;

		return true;
	}

	Map BootstrapBranchControlNormalTest(&NullElementSet, &UIntSet, BootstrapBranchControlNormalTestFunction);

	bool BootstrapBranchControlLoginTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;
		using namespace BootstrapSDMLoginoutDictionaries_Struct;

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDMLD_Parameter), BSDMLD_End)) == 0) {
			return true;
		}

		GetUIntElement(Range) = BBC_Login;

		return true;
	}

	Map BootstrapBranchControlLoginTest(&BootstrapSDMLoginoutDictionaries, &UIntSet, BootstrapBranchControlLoginTestFunction);

	bool BootstrapBranchControlLogoutTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;
		using namespace BootstrapSDMLoginoutDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		if (GetUIntElement(Range) != BBC_Normal) {
			return true;
		}

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), BSDMLD_Parameter), BSDMLD_End)) != 0) {
			GetUIntElement(Range) = BBC_Logout;
		}

		return true;
	}

	Map BootstrapBranchControlLogoutTest(&OrderedPairSet, &UIntSet, BootstrapBranchControlLogoutTestFunction);

	bool BootstrapBranchControlDefragmentTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapSolutionDictionariesManager_Struct;
		using namespace BootstrapBranchControl_Code;
		
		if (GetUIntElement(Range) != BBC_Normal) {
			return true;
		}

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDM_Parameter), BSDM_EmptyNumber)) == 0) {
			return true;
		}

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDM_Parameter), BSDM_End)) /
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, BSDM_Parameter), BSDM_EmptyNumber)) < 4) {
			GetUIntElement(Range) = BBC_Defragment;
		}

		return true;
	}

	Map BootstrapBranchControlDefragmentTest(&BootstrapSolutionDictionariesManager, &UIntSet, BootstrapBranchControlDefragmentTestFunction);

	bool BootstrapBranchControlReleaseTestFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapBranchControl_Code;

		if (GetBoolElement(Domain)) {
			GetUIntElement(Range) = BBC_Release;
		}

		return true;
	}

	Map BootstrapBranchControlReleaseTest(&BoolSet, &UIntSet, BootstrapBranchControlReleaseTestFunction);

	Element BootstrapInspireMapInformation;

	bool InitializeBootstrapInspireMapInformationFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 20;
		ResizeElementFunction(UIntElement, BootstrapInspireMapInformation);

		memcpy_s(BootstrapInspireMapInformation.KeySpace, 20,
			(char*)"BootstrapInspireMap", 20);

		return true;
	}

	Map InitializeBootstrapInspireMapInformation(&NullElementSet, &NullElementSet, InitializeBootstrapInspireMapInformationFunction);

	bool ReleaseBootstrapInspireMapInformationFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, BootstrapInspireMapInformation);

		return true;
	}

	Map ReleaseBootstrapInspireMapInformation(&NullElementSet, &NullElementSet, ReleaseBootstrapInspireMapInformationFunction);

	bool BootstrapCatchInspireFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		Element NextAddress;
		NewUIntElementFunction(EmptyElement, NextAddress);

		Element SolutionAddress;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Node;

		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), BSDM_Parameter), BSDM_End));

		FirstPendingQuestionFlowMapFunction(GetEleOrder(Domain, 0), NodeAddress);

		GetEleOrder(Range, 0) |= EmptyElement;

		while (GetUIntElement(NodeAddress) != UINT_MAX) {
			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
			NextQuestionFlowMapAddressFunction(ParaPair, NextAddress);

			GetEleOrder(ParaPair, 0) |= NodeAddress;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 0);
			ReadQuestionFlowMapFunction(ParaPair, Node);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, MapInformation);
			
			for (midI = 0; midI < End; midI++) {
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap), BSDMDM_NewAddress)).MapActive(
						EmptyElement,
						SolutionAddress
					);

				GetEleOrder(ParaPair, 0) |= SolutionAddress;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_Dictionaries);
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap), BSDMDM_OutTest)).MapActive(
						ParaPair,
						BoolElement
					);

				if (GetBoolElement(BoolElement)) {
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Domain, 1), BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap), BSDMDM_ReleaseAddress)).MapActive(
							EmptyElement,
							SolutionAddress
						);

					continue;
				}

				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 1), BSDM_Order), midI / PageSize), (midI % PageSize) * BSDM_OrderSize + BSDM_DictionariesMap), BSDMDM_Read)).MapActive(
						ParaPair,
						GetEleOrder(Range, 1)
					);

				GetEleOrder(Range, 0) |= Node;

				break;
			}

			ZeroElementFunction(EmptyElement, Node);

			GetUIntElement(NodeAddress) = GetUIntElement(NextAddress);

			if (midI != End) {
				break;
			}
		}

		return true;
	}

	Map BootstrapCatchInspire(&OrderedPairSet, &OrderedPairSet, BootstrapCatchInspireFunction);

	bool BootstrapConstructSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SolutionFactory_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);

		Element ZeroNode;

		Element SolutionFactoryElement;
		NewSolutionFactoryFunction(EmptyElement, SolutionFactoryElement);

		Element QuestionOrder;
		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, QuestionOrder);

		GetEleOrder(QuestionOrder, 0) |= GetEleOrder(Domain, 0);

		SetSolutionFactoryMatchMapFunction(QuestionOrder, SolutionFactoryElement);

		SetSolutionFactorySolutionInformationFunction(GetEleOrder(Domain, 1), SolutionFactoryElement);

		SolutionFactoryCopyParameterInformationFunction(EmptyElement, SolutionFactoryElement);

		SolutionLanguageParameterDictionariesNormalInformationFunction(EmptyElement, 
			GetEleOrder(GetEleOrder(SolutionFactoryElement, SF_ParameterDictionaries), SL_MapParameter));

		GetSolutionFactoryMatchMapFunction(SolutionFactoryElement, QuestionOrder);
		ReleaseElementFunction(EmptyElement, QuestionOrder);

		ReleaseSolutionFactoryFunction(EmptyElement, SolutionFactoryElement);

		return true;
	}

	Map BootstrapConstructSolution(&ElementOrderSet, &NullElementSet, BootstrapConstructSolutionFunction);

	namespace IntentionalityCreater {
		bool FstreamReadInformationStructInformationFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element UIntFstream;
			NewFstreamFunction(EmptyElement, UIntFstream);

			Element UIntOrder;

			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element UIntNumber;
			NewUIntElementFunction(EmptyElement, UIntNumber);

			OpenFstreamFunction(Domain, UIntFstream);

			WinFileGetUIntFunction(UIntFstream, UIntElement);
			unsigned int OrderSize = GetUIntElement(UIntElement);
			UIntNewElementOrderFunction(UIntElement, UIntOrder);
			GetUIntElement(UIntNumber) = 1;

			GetEleOrder(ParaOrder, 0) |= UIntFstream;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			GetEleOrder(ParaOrder, 2) |= UIntNumber;
			RecursionFstreamGetInformationStructFunction(ParaOrder, UIntOrder);

			GetUIntElement(UIntElement) = GetUIntElement(UIntNumber) * sizeof(unsigned int);
			ResizeElementFunction(UIntElement, Range);

			GetEleOrder(ParaOrder, 0) |= UIntOrder;
			GetUIntElement(UIntElement) = 0;
			GetEleOrder(ParaOrder, 1) |= UIntElement;

			RecursionPutInformationStructStreamFunction(ParaOrder, Range);

			return true;
		}

		Map FstreamReadInformationStructInformation(&StreamSet, &NullElementSet, FstreamReadInformationStructInformationFunction);

		bool FstreamReadInformationSubEESInformationFunction(Element& Domain, Element& Range)
		{
			unsigned int OrderSize, midI;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element SubEESFstream;
			NewFstreamFunction(EmptyElement, SubEESFstream);

			OpenFstreamFunction(Domain, SubEESFstream);

			WinFileGetUIntFunction(SubEESFstream, UIntElement);
			OrderSize = GetUIntElement(UIntElement);

			GetUIntElement(UIntElement) = sizeof(unsigned int) * GetUIntElement(UIntElement);
			ResizeElementFunction(UIntElement, Range);

			for (midI = 0; midI < OrderSize; midI++) {
				WinFileGetUIntFunction(SubEESFstream, UIntElement);
				*((unsigned int*)Range.KeySpace + midI) = GetUIntElement(UIntElement);
			}

			CloseFstreamFunction(EmptyElement, SubEESFstream);
			ReleaseFstreamFunction(EmptyElement, SubEESFstream);

			return false;
		}

		Map FstreamReadInformationSubEESInformation(&StreamSet, &NullElementSet, FstreamReadInformationSubEESInformationFunction);

		bool BootstrapFstreamReadInformationInformationFunction(Element& Domain, Element& Range)
		{

			unsigned int OrderSize, midI, Offset;
			unsigned int Size;

			Element InformationFstream;
			NewFstreamFunction(EmptyElement, InformationFstream);

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			OpenFstreamFunction(Domain, InformationFstream);

			WinFileGetUIntFunction(InformationFstream, UIntElement);
			OrderSize = GetUIntElement(UIntElement);

			Element InformationOrder;
			UIntNewElementOrderFunction(UIntElement, InformationOrder);

			Size = 0;
			for (midI = 0; midI < OrderSize; midI++) {
				WinFileGetUIntFunction(InformationFstream, UIntElement);

				switch (GetUIntElement(UIntElement)) {
				case 1:
					WinFileGetUIntFunction(InformationFstream, UIntElement);
					New8BitElementFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
					Get8BitElement(GetEleOrder(InformationOrder, midI)) = (unsigned char)GetUIntElement(UIntElement);

					Size += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;
					break;
				case 2:
					Element StringElement;
					NewStringFunction(EmptyElement, StringElement);
					WinFileGetStringFunction(InformationFstream, StringElement);
					StringToStreamFunction(StringElement, GetEleOrder(InformationOrder, midI));

					Size += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;

					ReleaseStringFunction(EmptyElement, StringElement);
					break;
				}
			}

			GetUIntElement(UIntElement) = Size;
			ResizeElementFunction(UIntElement, Range);

			Offset = 0;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(InformationOrder, midI);
				GetUIntElement(UIntElement) = Offset;
				GetEleOrder(ParaPair, 1) |= UIntElement;
				StreamPutElementFunction(ParaPair, Range);

				Offset += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;
				ReleaseElementFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
			}

			CloseFstreamFunction(EmptyElement, InformationFstream);
			ReleaseFstreamFunction(EmptyElement, InformationFstream);
			return true;
		}

		Map BootstrapFstreamReadInformationInformation(&StreamSet, &NullElementSet, BootstrapFstreamReadInformationInformationFunction);

		bool CreateIntentionality_SBIIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element SuperIndexElement;
			Element StreamElement;

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;

			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityObject);

			/*
			{
				unsigned int midI;
				Element InformationOrder;

				GetUIntElement(UIntElement) = 6;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				for (midI = 0; midI < 6; midI++) {
					NewOrderedPairFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
					
					GetUIntElement(UIntElement) = ISIOffset + CannedData;
					UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, midI), 1));
				}

				GetUIntElement(UIntElement) = ISIOffset + SBIAOI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 0), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 1), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNSI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 2), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNII;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 3), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNILI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 4), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBIILI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 5), 0));

				IntentionalityAscenderOrderToStreamFunction(InformationOrder, StreamElement);

				ReleaseIntentionalityAscenderOrderFunction(EmptyElement, InformationOrder);
			}
			*/

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIIAOI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIIAOIFunction);

		bool CreateIntentionality_SBCNMIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element SuperIndexElement;
			Element StreamElement;

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			{
				unsigned int AimSize = sizeof(unsigned int);

				unsigned int OrderSize, Offset = 0;

				Element MapName;

				Element MapSuperIndexOrder;
				
				Element MapNameAddress;
				GetUIntElement(UIntElement) = 46;
				ResizeElementFunction(UIntElement, MapNameAddress);
				memcpy_s(MapNameAddress.KeySpace, 46,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapName.txt", 46);

				Element MapNameFstream;
				NewFstreamFunction(EmptyElement, MapNameFstream);

				Element midString;

				OpenFstreamFunction(MapNameAddress, MapNameFstream);

				WinFileGetUIntFunction(MapNameFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				UIntNewElementOrderFunction(UIntElement, MapSuperIndexOrder);

				unsigned int midI;
				for(midI = 0;midI < OrderSize;midI++){
					NewStringFunction(EmptyElement, midString);
					WinFileGetStringFunction(MapNameFstream, midString);
					const char* CharTest = GetStringElement(midString).c_str();
					StringToStreamFunction(midString, MapName);

					ElementNameToSuperIndexRQFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder, midI));
					AimSize += GetEleOrder(MapSuperIndexOrder, midI).Size + sizeof(unsigned int);

					ReleaseElementFunction(EmptyElement, MapName);
					ReleaseStringFunction(EmptyElement, midString);
				}

				CloseFstreamFunction(EmptyElement, MapNameFstream);
				ReleaseFstreamFunction(EmptyElement, MapNameFstream);

				GetUIntElement(UIntElement) = AimSize;
				ResizeElementFunction(UIntElement, StreamElement);

				*((unsigned int*)(StreamElement.KeySpace + Offset)) = OrderSize;
				Offset = sizeof(unsigned int);

				for (midI = 0; midI < OrderSize; midI++) {
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 0) = GetEleOrder(MapSuperIndexOrder, midI);
					GetEleOrder(ParaPair, 1) = UIntElement;
					StreamPutElementFunction(ParaPair, StreamElement);
					Offset += sizeof(unsigned int) + GetEleOrder(MapSuperIndexOrder, midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, MapSuperIndexOrder);
			}

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityObject);

			GetEleOrder(ParaPair, 0) |= SuperIndexElement;
			GetEleOrder(ParaPair, 1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaPair, IntentionalityObject);

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNMI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNMIFunction);

		bool CreateIntentionality_SBCNSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;
			using namespace QuestionNode_StateCode;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				GetUIntElement(UIntElement) = sizeof(unsigned int) * 12;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				unsigned int Offset;
				unsigned int* UIntOrder = (unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace;

				Offset = 0;
				UIntOrder[Offset] = QN_Tractable;
				for (Offset = 1; Offset < 12; Offset++) {
					UIntOrder[Offset] = QN_TraUntractable;
				}
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNSIFunction);

		bool CreateIntentionality_SBCNIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBCNISI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBCNISEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBCNIII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNII(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNIIFunction);

		bool CreateIntentionality_SBCNILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element NameAddress;
				GetUIntElement(UIntElement) = 49;
				ResizeElementFunction(UIntElement, NameAddress);
				memcpy_s(NameAddress.KeySpace, 49,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapNodeInLink.txt", 49);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(NameAddress, UIntFstream);

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				unsigned int OrderSize = GetUIntElement(UIntElement) << 1;
				GetUIntElement(UIntElement) = OrderSize;
				unsigned int UIntNumber = 1;

				unsigned int UIntLength;

				Element UIntOrder;
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				unsigned int midI, midJ;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(UIntFstream, UIntElement);
					UIntNumber++;
					
					GetUIntElement(UIntElement) = GetUIntElement(UIntElement) << 1;
					UIntLength = GetUIntElement(UIntElement);
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(UIntOrder, midI));

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder, midI)); midJ++) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						WinFileGetUIntFunction(UIntFstream, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						UIntNumber++;
					}
				}

				GetUIntElement(UIntElement) = UIntNumber * sizeof(unsigned int);

				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				UIntNumber = 0;
				*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber) = OrderSize >> 1;
				UIntNumber++;

				for (midI = 0; midI < OrderSize; midI++) {
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber)
						= GetEleOrderSize(GetEleOrder(UIntOrder, midI)) >> 1;
					UIntNumber++;

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder, midI)); midJ++) {
						*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber)
							= GetUIntElement(GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						UIntNumber++;

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
					}
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, UIntOrder);

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNILIFunction);

		bool CreateIntentionality_SBILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILIFunction);

		bool CreateIntentionality_SBIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIAOI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIAOIFunction);

		bool RecursionFstreamGetInformationStructFunction(Element& Domain, Element& Range)
		{
			WinFileGetUIntFunction(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1));
			GetUIntElement(GetEleOrder(Domain, 2))++;

			if (GetUIntElement(GetEleOrder(Domain, 1)) == 0) {
				return true;
			}
			else {
				unsigned int midI, OrderSize = GetUIntElement(GetEleOrder(Domain, 1));
				UIntNewElementOrderFunction(GetEleOrder(Domain, 1), Range);
				for (midI = 0; midI < OrderSize; midI++) {
					RecursionFstreamGetInformationStructFunction(Domain, GetEleOrder(Range, midI));
				}
			}

			return true;
		}

		Map RecursionFstreamGetInformationStruct(&ElementOrderSet, &NullElementSet, RecursionFstreamGetInformationStructFunction);

		bool RecursionPutInformationStructStreamFunction(Element& Domain, Element& Range)
		{
			if (GetEleOrderSize(GetEleOrder(Domain, 0)) == 0) {
				*((unsigned int*)Range.KeySpace + GetUIntElement(GetEleOrder(Domain, 1))) = 0;
				GetUIntElement(GetEleOrder(Domain, 1))++;
			}
			else {
				unsigned int midI;

				*((unsigned int*)Range.KeySpace + GetUIntElement(GetEleOrder(Domain, 1))) = GetEleOrderSize(GetEleOrder(Domain, 0));
				GetUIntElement(GetEleOrder(Domain, 1))++;

				Element* EleOrder = &GetEleOrder(Domain, 0);

				for (midI = 0; midI < GetEleOrderSize(*EleOrder); midI++) {
					GetEleOrder(Domain, 0) |= GetEleOrder(*EleOrder, midI);
					RecursionPutInformationStructStreamFunction(Domain, Range);
				}

				ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
			}

			return true;
		}

		Map RecursionPutInformationStructStream(&ElementOrderSet, &StreamSet, RecursionPutInformationStructStreamFunction);

		bool CreateIntentionality_SBCNISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 59;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 59,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapInformationStruct.txt", 59);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNISIFunction);

		bool CreateIntentionality_SBCNISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element SubEESAddress;
				GetUIntElement(UIntElement) = 65;
				ResizeElementFunction(UIntElement, SubEESAddress);
				memcpy_s(SubEESAddress.KeySpace, 65,
					(char*)"..\\Txt..\\SolutionBootstrap\\BootstrapMapInformationSuperIndex.txt", 65);

				FstreamReadInformationSubEESInformationFunction(SubEESAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNISEESIFunction);

		bool CreateIntentionality_SBCNIIIFunction(Element& Doamin, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNIII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 52;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 52,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapInformation.txt", 52);

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNIIIFunction);

		bool CreateIntentionality_SBILSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 60;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 60,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapLoginInformationStruct.txt", 60);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);
				OpenFstreamFunction(UIntAddress, UIntFstream);

				Element UIntOrder;

				Element ParaOrder;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);

				Element UIntNumber;
				NewUIntElementFunction(EmptyElement, UIntNumber);

				GetEleOrder(ParaOrder, 0) |= UIntFstream;
				GetUIntElement(UIntElement) = 0;
				GetEleOrder(ParaOrder, 1) |= UIntElement;
				GetEleOrder(ParaOrder, 2) |= UIntNumber;
				RecursionFstreamGetInformationStructFunction(ParaOrder, UIntOrder);

				GetUIntElement(UIntElement) = GetUIntElement(UIntNumber) * sizeof(unsigned int);
				unsigned int UIntTest = GetUIntElement(UIntElement);
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				GetEleOrder(ParaOrder, 0) |= UIntOrder;
				GetUIntElement(UIntElement) = 0;
				GetEleOrder(ParaOrder, 1) |= UIntElement;
				RecursionPutInformationStructStreamFunction(ParaOrder, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILSIFunction);

		bool CreateIntentionality_SBILSEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILSEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				unsigned int midI, OrderSize;

				Element UIntAddress;
				GetUIntElement(UIntElement) = 63;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 63,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapLoginInformationSuperIndex.txt", 63);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(UIntAddress, UIntFstream);

				Element UIntOrder;

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				for (midI = 0; midI < OrderSize; midI++) {
					NewUIntElementFunction(EmptyElement, GetEleOrder(UIntOrder, midI));
					WinFileGetUIntFunction(UIntFstream, GetEleOrder(UIntOrder, midI));
				}

				GetUIntElement(UIntElement) = sizeof(unsigned int) * OrderSize;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				for (midI = 0; midI < OrderSize; midI++){
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + midI) = GetUIntElement(GetEleOrder(UIntOrder, midI));
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder, midI));
				}

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILSEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILSEESIFunction);

		bool CreateIntentionality_SBILIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				unsigned int midI, OrderSize, Offset;

				Element StringAddress;
				GetUIntElement(UIntElement) = 54;
				ResizeElementFunction(UIntElement, StringAddress);
				memcpy_s(StringAddress.KeySpace, 54,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapLoginInformation.txt", 54);

				Element StringFstream;
				NewFstreamFunction(EmptyElement, StringFstream);

				OpenFstreamFunction(StringAddress, StringFstream);

				WinFileGetUIntFunction(StringFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				Element StreamOrder;
				UIntNewElementOrderFunction(UIntElement, StreamOrder);

				Element String;

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					NewStringFunction(EmptyElement, String);
					WinFileGetStringFunction(StringFstream, String);

					StringToStreamFunction(String, GetEleOrder(StreamOrder, midI));
					Offset += sizeof(unsigned int) + GetEleOrder(StreamOrder, midI).Size;

					ReleaseStringFunction(EmptyElement, String);
				}

				GetUIntElement(UIntElement) = Offset;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(StreamOrder, midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

					Offset += sizeof(unsigned int) + GetEleOrder(StreamOrder, midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, midI));
				}

				CloseFstreamFunction(EmptyElement, StringFstream);
				ReleaseFstreamFunction(EmptyElement, StringFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILII(&NullElementSet, &NullElementSet, CreateIntentionality_SBILIIFunction);

		bool CreateIntentionality_SBICNMIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNMI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element InfAddress;

				GetUIntElement(UIntElement) = 61;
				ResizeElementFunction(UIntElement, InfAddress);
				memcpy_s(InfAddress.KeySpace, 61,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeMapInformation.txt", 61);

				Element InfFstream;
				NewFstreamFunction(EmptyElement, InfFstream);

				OpenFstreamFunction(InfAddress, InfFstream);

				Element midString;
				NewStringFunction(EmptyElement, midString);

				Element AimOrder;

				WinFileGetUIntFunction(InfFstream, UIntElement);
				UIntNewElementOrderFunction(UIntElement, AimOrder);

				unsigned int midI, StreamSize = 0;
				for (midI = 0; midI < GetEleOrderSize(AimOrder); midI++) {
					WinFileGetStringFunction(InfFstream, midString);
					StringToStreamFunction(midString, GetEleOrder(AimOrder, midI));

					StreamSize += GetEleOrder(AimOrder, midI).Size + sizeof(unsigned int);
				}

				GetUIntElement(UIntElement) = StreamSize;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				unsigned int Offset = 0;
				for (midI = 0; midI < GetEleOrderSize(AimOrder); midI++) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(AimOrder, midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

					Offset += sizeof(unsigned int) + GetEleOrder(AimOrder, midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(AimOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, AimOrder);

				ReleaseStringFunction(EmptyElement, midString);

				CloseFstreamFunction(EmptyElement, InfFstream);
				ReleaseFstreamFunction(EmptyElement, InfFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNMI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNMIFunction);

		bool CreateIntentionality_SBICNSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				
				GetUIntElement(UIntElement) = 55;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 55,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeMapState.txt", 55);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(UIntAddress, UIntFstream);

				Element AimOrder;

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				UIntNewElementOrderFunction(UIntElement, AimOrder);

				GetUIntElement(UIntElement) = GetEleOrderSize(AimOrder) * sizeof(unsigned int);
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				Element State;
				NewUIntElementFunction(EmptyElement, State);

				unsigned int midI;
				for (midI = 0; midI < GetEleOrderSize(AimOrder); midI++) {
					WinFileGetUIntFunction(UIntFstream, State);
					*(((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace) + midI) = GetUIntElement(State);
				}

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNSIFunction);

		bool CreateIntentionality_SBICNIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNII(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNIIFunction);

		bool CreateIntentionality_SBICNILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;

				GetUIntElement(UIntElement) = 54;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 54,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeNodeInLink.txt", 54);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(UIntAddress, UIntFstream);

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				unsigned int OrderSize = GetUIntElement(UIntElement) << 1;
				GetUIntElement(UIntElement) = OrderSize;
				unsigned int UIntNumber = 1;

				unsigned int UIntLength;

				Element UIntOrder;
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				unsigned int midI, midJ;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(UIntFstream, UIntElement);
					UIntNumber++;

					GetUIntElement(UIntElement) = GetUIntElement(UIntElement) << 1;
					UIntLength = GetUIntElement(UIntElement);
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(UIntOrder, midI));

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder, midI)); midJ++) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						WinFileGetUIntFunction(UIntFstream, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						UIntNumber++;
					}
				}

				GetUIntElement(UIntElement) = UIntNumber * sizeof(unsigned int);

				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				UIntNumber = 0;
				*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber) = OrderSize >> 1;
				UIntNumber++;

				for (midI = 0; midI < OrderSize; midI++) {
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber)
						= GetEleOrderSize(GetEleOrder(UIntOrder, midI)) >> 1;
					UIntNumber++;

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder, midI)); midJ++) {
						*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber)
							= GetUIntElement(GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						UIntNumber++;

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
					}
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, UIntOrder);

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNILIFunction);

		bool CreateIntentionality_SBICNISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 61;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 61,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeInformationStruct.txt", 61);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNISIFunction);

		bool CreateIntentionality_SBICNISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 65;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 65,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeInformationSuperIndex.txt", 65);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBICNISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNISEESIFunction);

		bool CreateIntentionality_SBICNIIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBICNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 66;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 66,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeInformationInformation.txt", 66);

				unsigned int OrderSize, midI, Offset;
				unsigned int Size;

				Element InformationFstream;
				NewFstreamFunction(EmptyElement, InformationFstream);

				OpenFstreamFunction(InformationAddress, InformationFstream);

				WinFileGetUIntFunction(InformationFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				Element InformationOrder;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				Size = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(InformationFstream, UIntElement);

					switch (GetUIntElement(UIntElement)) {
					case 1:
						WinFileGetUIntFunction(InformationFstream, UIntElement);
						New8BitElementFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
						Get8BitElement(GetEleOrder(InformationOrder, midI)) = (unsigned char)GetUIntElement(UIntElement);

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;
						break;
					case 2:
						Element StringElement;
						NewStringFunction(EmptyElement, StringElement);
						WinFileGetStringFunction(InformationFstream, StringElement);
						StringToStreamFunction(StringElement, GetEleOrder(InformationOrder, midI));

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;

						ReleaseStringFunction(EmptyElement, StringElement);
						break;
					}
				}

				GetUIntElement(UIntElement) = Size;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(InformationOrder, midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

					Offset += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;
					ReleaseElementFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
				}

				CloseFstreamFunction(EmptyElement, InformationFstream);
				ReleaseFstreamFunction(EmptyElement, InformationFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBICNIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBICNIIIFunction);

		bool CreateIntentionality_SBIILIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBIILSI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBIILSEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);
			
			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBIILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILIFunction);

		bool CreateIntentionality_SBIILSIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 65;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 65,
					(char*)"..\\Txt\\SolutionBootstrap\\BoostrapInitializeLoginInformationStruct.txt", 65);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIILSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILSIFunction);

		bool CreateIntentionality_SBIILSEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILSEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 70;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 70,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeLoginInformationSuperIndex.txt", 70);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIILSEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILSEESIFunction);

		bool CreateIntentionality_SBIILIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 71;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 71,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapInitializeLoginInformationInformation.txt", 71);

				unsigned int OrderSize, midI, Offset;
				unsigned int Size;

				Element InformationFstream;
				NewFstreamFunction(EmptyElement, InformationFstream);

				OpenFstreamFunction(InformationAddress, InformationFstream);

				WinFileGetUIntFunction(InformationFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				Element InformationOrder;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				Size = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(InformationFstream, UIntElement);

					switch (GetUIntElement(UIntElement)) {
					case 1:
						WinFileGetUIntFunction(InformationFstream, UIntElement);
						New8BitElementFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
						Get8BitElement(GetEleOrder(InformationOrder, midI)) = (unsigned char)GetUIntElement(UIntElement);

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;
						break;
					case 2:
						Element StringElement;
						NewStringFunction(EmptyElement, StringElement);
						WinFileGetStringFunction(InformationFstream, StringElement);
						StringToStreamFunction(StringElement, GetEleOrder(InformationOrder, midI));

						Size += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;

						ReleaseStringFunction(EmptyElement, StringElement);
						break;
					}
				}

				GetUIntElement(UIntElement) = Size;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				Offset = 0;
				for (midI = 0; midI < OrderSize; midI++) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(InformationOrder, midI);
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

					Offset += sizeof(unsigned int) + GetEleOrder(InformationOrder, midI).Size;
					ReleaseElementFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
				}

				CloseFstreamFunction(EmptyElement, InformationFstream);
				ReleaseFstreamFunction(EmptyElement, InformationFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBIILII(&NullElementSet, &NullElementSet, CreateIntentionality_SBIILIIFunction);

		bool CreateIntentionality_SBRIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBRISI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBRISEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBRIII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRIFunction);

		bool CreateIntentionality_SBRISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 58;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 58,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseInformationStruct.txt", 58);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRISIFunction);

		bool CreateIntentionality_SBRISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 62;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 62,
					(char*)"..\\Txt\\SolutionmBootstrap\\BootstrapReleaseInformationSuperIndex.txt", 62);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRISEESIFunction);

		bool CreateIntentionality_SBRIIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBRIII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 62;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 62,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseInformationInformation.txt", 62);

				BootstrapFstreamReadInformationInformationFunction(InformationAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBRIIIFunction);

		bool CreateIntentionality_SBRLIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + GPIS;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBRLISI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 2));
			GetUIntElement(UIntElement) = ISIOffset + GPISEES;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBRLISEESI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 2), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 3));
			GetUIntElement(UIntElement) = ISIOffset + GPII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 0));
			GetUIntElement(UIntElement) = ISIOffset + SBRLIII;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 3), 1));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRLI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLIFunction);

		bool CreateIntentionality_SBRLISIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 62;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 62,
					(char*)"..\\Txt\\SolutionBoostrap\\BootstrapReleaseLogoutInformationStruct.txt", 62);

				FstreamReadInformationStructInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRLISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLISIFunction);

		bool CreateIntentionality_SBRLISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element UIntAddress;
				GetUIntElement(UIntElement) = 66;
				ResizeElementFunction(UIntElement, UIntAddress);
				memcpy_s(UIntAddress.KeySpace, 66,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseLogoutInformationSuperIndex.txt", 66);

				FstreamReadInformationSubEESInformationFunction(UIntAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			return true;
		}

		Map CreateIntentionality_SBRLISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLISEESIFunction);

		bool CreateIntentionality_SBRLIIIFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + HDC;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element InformationAddress;
				GetUIntElement(UIntElement) = 67;
				ResizeElementFunction(UIntElement, InformationAddress);
				memcpy_s(InformationAddress.KeySpace, 67,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapReleaseLogoutInformationInformation.txt", 67);

				BootstrapFstreamReadInformationInformationFunction(InformationAddress, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			SortIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBRLIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBRLIIIFunction);

		bool CreateBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element SuperIndexElement;

			Element DictionariesSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + BootstrapSIID;
			UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

			Element FstreamAddress;
			IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

			Element DictionariesFstream;
			NewFstreamFunction(EmptyElement, DictionariesFstream);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaOrder, 0) |= FstreamAddress;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaOrder, DictionariesFstream);

			Element Dictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Dictionaries, ISID_Order));

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0));
			GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0)) = 1;

			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 1));

			GetUIntElement(UIntElement) = ISIOffset + BootstrapSIID;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 2));

			SetIntentionalitySuperIndexDictionariesSuperIndexFunction(DictionariesSuperIndex, Dictionaries);

			Element DictionariesObject;
			NewIntentionalityObjectFunction(EmptyElement, DictionariesObject);

			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
			AddIntentionalityObjectFunction(SuperIndexElement, DictionariesObject);

			Element StreamElement;
			IntentionalitySuperIndexDictionariesToInformationFunction(Dictionaries, StreamElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= DictionariesObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaOrder, DictionariesObject);

			FstreamWriteIntentionalityObjectFunction(DictionariesObject, DictionariesFstream);

			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
			ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);
			ZeroElementFunction(EmptyElement, StreamElement);

			CloseFstreamFunction(EmptyElement, DictionariesFstream);
			ReleaseFstreamFunction(EmptyElement, DictionariesFstream);
			ReleaseElementFunction(EmptyElement, FstreamAddress);

			return true;
		}

		Map CreateBootstrapIntentionalitySuperIndexDictionaries(&NullElementSet, &NullElementSet, CreateBootstrapIntentionalitySuperIndexDictionariesFunction);

		bool OpenBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
		{
			using namespace BootstrapIntentionalitySuperIndex;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element DictionariesSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + BootstrapSIID;
			UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

			Element FstreamAddress;
			IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			OpenFstreamFunction(FstreamAddress, Fstream);

			Element DictionariesObject;
			FstreamReadIntentionalityObjectFunction(Fstream, DictionariesObject);

			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);

			Element CannedDataSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

			GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
			GetEleOrder(ParaOrder, 1) |= DictionariesObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			Element DictionariesInformation;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= DictionariesObject;
			ReadIntentionalityObjectFunction(ParaOrder, DictionariesInformation);

			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Range);
			InformationToIntentionalitySuperIndexDictionariesFunction(DictionariesInformation, Range);

			ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);
			ZeroElementFunction(EmptyElement, DictionariesInformation);

			return true;
		}

		Map OpenBootstrapIntentionalitySuperIndexDictionaries(&NullElementSet, &IntentionalitySuperIndexDictionaries, OpenBootstrapIntentionalitySuperIndexDictionariesFunction);
	}

	namespace IntentionalityKnowledge_Test {
		bool CreateSolutionBootstrapKnowledgeFunction(Element& Domain, Element& Range)
		{
			using namespace IntentionalityCreater;

			InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
			InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);

			CreateIntentionality_SBIIAOIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNMIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIAOIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILSEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNMIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBICNIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILSEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIILIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBRLIIIFunction(EmptyElement, EmptyElement);

			CreateBootstrapIntentionalitySuperIndexDictionariesFunction(EmptyElement, EmptyElement);

			ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);
			ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);

			return true;
		}

		Map CreateSolutionBootstrapKnowledge(&NullElementSet, &NullElementSet, CreateSolutionBootstrapKnowledgeFunction);
	}

	namespace Code_Test {
		bool SolutionBootstrapBaseTestFunction(Element& Domain, Element& Range)
		{
			return SolutionMatchBaseTestFunction(Domain, Range);
		}

		Map SolutionBootstrapBaseTest(&NullElementSet, &NullElementSet, SolutionBootstrapBaseTestFunction);
	}
}
