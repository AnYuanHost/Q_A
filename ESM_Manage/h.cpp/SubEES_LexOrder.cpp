#include"SubEES_LexOrder.h"

namespace Q_A {

	using namespace SubEES_LexOrder;

	bool LexOrderEESTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, S)) {
			if (Ele.Size / sizeof(Element) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, SEES_LO_SuperIndex), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SEES_LO_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SEES_LO_Parameter), ElementOrderSet)) {
					unsigned int OrderSize = GetEleOrder(Ele, SEES_LO_Order).Size / sizeof(Element);
					if (!(UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Order), OrderSize - 2), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Order), OrderSize - 1), UIntSet))) {
						return false;
					}
					if (!(BoolSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_Occupied), BoolSet) &&
						BoolSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_Asc), BoolSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_ExpandPage), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_RatainPage), UIntSet))) {
						return false;
					}
					return true;
				}
			}
		}
		return false;
	}

	Set LexOrderEES(EmptyElement, LexOrderEESTest);

	bool LexOrderEESSelectFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));

		unsigned int PageStart, PageEnd = GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order).Size / sizeof(Element) - 2;
		unsigned int Start, End;
		unsigned int midAddress;
		unsigned int midI, midJ;
		unsigned int Address1, Address2;
		unsigned int midAddress1, midAddress2;

		if (PageEnd == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		Element* PageOrder;
		PageOrder = &GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order);

		unsigned int LazyEnd = PageSize - GetUIntElement(GetEleOrder(*PageOrder, PageEnd + 1));
		unsigned int LazyPageEnd = GetUIntElement(GetEleOrder(*PageOrder, PageEnd));

		PageStart = 0;
		PageEnd;
		Start = 0;
		End = LazyEnd;

		Element EqualPair;
		NewOrderedPairFunction(EmptyElement, EqualPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_Asc));


		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);

		while (1) {
			midAddress = ((PageSize * PageEnd + End) + (PageSize * PageStart + Start)) >> 1;
			Address1 = midAddress / PageSize;
			Address2 = midAddress % PageSize;

			if ((Address1 == LazyPageEnd && Address2 >= LazyEnd) || Address1 > LazyPageEnd) {
				GetUIntElement(Range) = UINT_MAX;
				break;
			}

			if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1), NullElementSet)) {
				for (midJ = Address2; midJ != UINT_MAX; midJ--) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), midJ << 1), NullElementSet)) {
						midAddress1 = Address1;
						midAddress2 = midJ;
						break;
					}
				}
				if(midJ == UINT_MAX)
				for (midI = Address1 - 1; midI != UINT_MAX; midI--) {
					for (midJ = PageSize - 1; midJ != UINT_MAX; midJ--) {
						if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), midJ << 1), NullElementSet)) {
							midAddress1 = midI;
							midAddress2 = midJ;
							break;
						}
					}
					if (midJ != UINT_MAX) {
						break;
					}
				}
				if (((midAddress1 == PageStart && midAddress2 >= Start) || (midAddress1 > PageStart && midAddress1 != UINT_MAX))) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midAddress1), midAddress2 << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = (midAddress1 * PageSize) + midAddress2;
						break;
					}
					StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
					if (!(GetBoolElement(BoolState) ^ AscendingState)) {
						PageEnd = midAddress1;
						End = midAddress2;
						continue;
					}
				}
				for (midJ = Address2 + 1; midJ < PageSize; midJ++) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), midJ << 1), NullElementSet)) {
						midAddress1 = Address1;
						midAddress2 = midJ;
						break;
					}
				}
				if(midJ == PageSize)
				for (midI = Address1 + 1; midI < PageEnd; midI++) {
					for (midJ = 0; midJ < PageSize; midJ++) {
						if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), midJ << 1), NullElementSet)) {
							midAddress1 = midI;
							midAddress2 = midJ;
							break;
						}
					}
					if (midJ != PageSize) {
						break;
					}
				}
				if (midJ != PageSize) {
					for (midJ = 0; midJ < PageEnd; midJ++) {
						if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), midJ << 1), NullElementSet)) {
							midAddress1 = PageEnd;
							midAddress2 = midJ;
							break;
						}
					 }
				}
				if ((midAddress1 < PageEnd) || (midAddress1 == PageEnd && midAddress2 < End)) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midAddress1), midAddress2 << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = midAddress1 * PageSize + midAddress2;
						break;
					}
					StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
					if (!(GetBoolElement(BoolState) ^ AscendingState)) {
						GetUIntElement(Range) = UINT_MAX;
						break;
					}
					else {
						PageStart = midAddress1;
						Start = midAddress2;
						continue;
					}
				}
				GetUIntElement(Range) = UINT_MAX;
				break;
			}
			else {
				GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1);
				ElementEqualFunction(EqualPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetUIntElement(Range) = Address1 * PageSize + Address2;
					break;
				}
				StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
				if (!(GetBoolElement(BoolState) ^ AscendingState)) {
					PageEnd = Address1;
					End = Address2;
				}
				else {
					midAddress = Address1 * PageSize + Address2 + 1;
					PageStart = midAddress / PageSize;
					Start = midAddress % PageSize;
				}
				continue;
			}
		}

		return true;
	}

	Map LexOrderEESSelect(&OrderedPairSet, &UIntSet, LexOrderEESSelectFunction);
		
	bool LexOrderEESSortFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;

		Element* PageOrder;
		PageOrder = &GetEleOrder(Range, SEES_LO_Order);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));

		unsigned int OrderLength = PageOrder->Size / sizeof(Element) - 2;
		OrderLength = GetUIntElement(GetEleOrder(*PageOrder, OrderLength)) * PageSize + GetUIntElement(GetEleOrder(*PageOrder, OrderLength + 1));

		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_Asc));

		bool SwapState = false;

		Element SwapPair;
		NewOrderedPairFunction(EmptyElement, SwapPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		unsigned int midAddress1, midAddress2;
		unsigned int midAddressA1, midAddressA2;
		unsigned int midAddressB1, midAddressB2;

		unsigned int AddressAStart1 = UINT_MAX, AddressAStart2 = UINT_MAX;
		unsigned int AddressBStart1 = UINT_MAX, AddressBStart2 = UINT_MAX;

		for (midI = 0; midI < OrderLength; midI++) {
			midAddress1 = midI / PageSize;
			midAddress2 = midI % PageSize;
			if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midAddress1), midAddress2 << 1), NullElementSet)) {
				if (AddressAStart1 == UINT_MAX) {
					AddressAStart1 = midAddress1;
					AddressAStart2 = midAddress2;
				}
				if (AddressBStart1 != UINT_MAX) {
					break;
				}
			}
			else {
				if (AddressBStart1 == UINT_MAX) {
					AddressBStart1 = midAddress1;
					AddressBStart2 = midAddress2;
				}
				if (AddressAStart1 != UINT_MAX) {
					break;
				}
			}
		}
		
		for (midI = OrderLength; midI > 0; midI--) {
			SwapState = true;

			midAddressA1 = AddressAStart1;
			midAddressA2 = AddressAStart2;
			midAddressB1 = AddressBStart1;
			midAddressB2 = AddressBStart2;

			for (midJ = 1; midJ < OrderLength; midJ++) {
				midAddress1 = midJ / PageSize;
				midAddress2 = midJ % PageSize;
				if ((midAddress1 == midAddressA1 && midAddress2 == midAddressA2) ||
					(midAddress1 == midAddressB1 && midAddress2 == midAddressB2)) {
					continue;
				}
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midAddress1), midAddress2 << 1), NullElementSet)) {
					GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), (midAddressB2 << 1) | 0x1);
					GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midAddress1), (midAddress2 << 1) | 0x1);
					SuperIndexLessFunction(SwapPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), (midAddressB2 << 1) | 0x1)
							, GetEleOrder(GetEleOrder(*PageOrder, midAddress1), (midAddress2 << 1) | 0x1));
						SwapState = false;
					}
					midAddressB1 = midAddress1;
					midAddressB2 = midAddress2;
				}
				else {
					GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 << 1);
					GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midAddress1), midAddress2 << 1);
					StreamLexicographicalOrderBeforeFunction(SwapPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 << 1), 
							GetEleOrder(GetEleOrder(*PageOrder, midAddress1), midAddress2 << 1));
						SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), (midAddressA2 << 1) | 0x1),
							GetEleOrder(GetEleOrder(*PageOrder, midAddress1), (midAddress2 << 1) + 1));
						SwapState = false;
					}
				}
			}
			if (SwapState) {
				break;
			}
		}

		for (midI = 0; midI < OrderLength; midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midI), midJ << 1), NullElementSet)) {
					break;
				}
			}
			if (midJ < PageSize) {
				GetUIntElement(GetEleOrder(*PageOrder, OrderLength)) = midI;
				GetUIntElement(GetEleOrder(*PageOrder, OrderLength + 1)) = midJ;
				break;
			}
		}

		return true;
	}

	Map LexOrderEESSort(&NullElementSet, &LexOrderEES, LexOrderEESSortFunction);

	bool NewLexOrderEESDefaultParameterFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 5;
		Range.KeySpace = new char[Range.Size];
		if(Range.KeySpace == nullptr){
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Asc));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Occupied));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_ExpandPage));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_RatainPage));

		GetBoolElement(GetEleOrder(Range, SEES_LO_Asc)) = false;
		GetBoolElement(GetEleOrder(Range, SEES_LO_Occupied)) = true;
		GetUIntElement(GetEleOrder(Range, SEES_LO_PageSize)) = 16;
		GetUIntElement(GetEleOrder(Range, SEES_LO_ExpandPage)) = 2;
		GetUIntElement(GetEleOrder(Range, SEES_LO_RatainPage)) = 3;
		return true;
	}

	Map NewLexOrderEESDefaultParameter(&NullElementSet, &NullElementSet, NewLexOrderEESDefaultParameterFunction);

	bool NewLexOrderEESFunction(Element& Domain, Element& Range)
	{
		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		GetUIntElement(midUInt) = 3;
		UIntNewElementOrderFunction(midUInt, Range);

		Element EESName;
		Element midSuperIndex;
		EESName.Size = 12;
		EESName.KeySpace = new char[EESName.Size];
		strcpy_s(EESName.KeySpace, 12, (char*)"LexOrderEES");
		ElementNameToSuperIndexRQFunction(EESName, midSuperIndex);

		GetEleOrder(Range, SEES_LO_SuperIndex) &= midSuperIndex;

		GetUIntElement(midUInt) = 2;
		UIntNewElementOrderFunction(midUInt, GetEleOrder(Range, SEES_LO_Order));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_LO_Order), 0));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_LO_Order), 1));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), 0)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), 1)) = 0;

		GetEleOrder(Range, SEES_LO_Parameter) &= Domain;

		return true;
	}

	Map NewLexOrderEES(&ElementOrderSet, &NullElementSet, NewLexOrderEESFunction);

	bool GetInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) << 1);
		return true;
	}

	Map GetInformationLexOrderEES(&OrderedPairSet, &NullElementSet, GetInformationLexOrderEESFunction);

	bool GetSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), ((midAddress % PageSize) << 1) | 0x1);
		return true;
	}

	Map GetSuperIndexLexOrderEES(&OrderedPairSet, &NullElementSet, GetSuperIndexLexOrderEESFunction);

	bool PutInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) << 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutInformationLexOrderEES(&OrderedPairSet, &LexOrderEES, PutInformationLexOrderEESFunction);

	bool PutSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		GetEleOrder(GetEleOrder( GetEleOrder(Range, SEES_LO_Order), midAddress / PageSize), ((midAddress % PageSize) << 1) | 0x1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutSuperIndexLexOrderEES(&OrderedPairSet, &LexOrderEES, PutSuperIndexLexOrderEESFunction);
	
	bool ReadInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) << 1);
		return true;
	}

	Map ReadInformationLexOrder(&OrderedPairSet, &NullElementSet, ReadInformationLexOrderEESFunction);

	bool ReadSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), ((midAddress % PageSize) << 1) | 0x1);
		return true;
	}

	Map ReadSuperIndexLexOrderEES(&OrderedPairSet, &NullElementSet, ReadSuperIndexLexOrderEESFunction);

	bool LoginLexOrderEESFunction(Element& Domain, Element& Range)
	{
		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		Element ElementPair;
		NewOrderedPairFunction(EmptyElement, ElementPair);
		GetEleOrder(ElementPair, 0) |= Domain;
		GetEleOrder(ElementPair, 1) |= Range;
		LexOrderEESSelectFunction(ElementPair, midUInt);
		if (GetUIntElement(midUInt) == UINT_MAX) {
			Element ExcElement;
			NewException_ESMDefaultFunction(EmptyElement, ExcElement);
			GetESMException(ExcElement) = ExcESMLoginDuplicate;
			throw ExcElement;
			return true;
		}

		unsigned int PageOrderSize = GetEleOrder(Range, SEES_LO_Order).Size / sizeof(Element) - 2;
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize + 1));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));

		if (PageEnd == PageOrderSize && End == 0) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_ExpandPage));
			Element midEle;
			Element midUInt;
			NewUIntElementFunction(EmptyElement, midUInt);
			GetUIntElement(midUInt) = sizeof(Element) * (static_cast<unsigned long long>(PageEnd) + 2 + ExpandSize);
			UIntNewElementOrderFunction(midUInt, midEle);
			for (unsigned int midI = 0; midI < PageEnd; midI++) {
				GetEleOrder(midEle, midI) &= GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI);
			}
			GetEleOrder(midEle, PageOrderSize + ExpandSize) &= GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize);
			GetEleOrder(midEle, PageOrderSize + ExpandSize + 1) &= GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize + 1);
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Order));
			GetUIntElement(midUInt) = PageSize << 1;
			UIntNewElementOrderFunction(midUInt, GetEleOrder(midEle, PageEnd));
			GetEleOrder(Range, SEES_LO_Order) &= midEle;
		}

unsigned int LLOEESF_0 = __LINE__ + 1;
		try {
			CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageEnd), End << 1));
			CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageEnd), (End << 1) | 0x1));
		}
		catch (Element& ExceptionElement) {
			try {
				Element ExcPair;
				NewOrderedPairFunction(EmptyElement, ExcPair);
				GetEleOrder(ExcPair, 0) &= ExceptionElement;
				NewUIntElementFunction(EmptyElement, GetEleOrder(ExcPair, 1));
				GetUIntElement(GetEleOrder(ExcPair, 1)) = LLOEESF_0;
				throw ExcPair;
			}
			catch (Element& ExcExcption) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		End++;
		if (End == PageSize) {
			End = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize))++;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize + 1)) = End;

		return true;
	}

	Map LoginLexOrderEES(&OrderedPairSet, &LexOrderEES, LoginLexOrderEESFunction);

	bool LogoutLexOrderEESFunction(Element& Domain, Element& Range)
	{
		Element midUIntElement;
		Element midPairElement;
		Element midStreamElement;

		NewUIntElementFunction(EmptyElement, midUIntElement);
		NewOrderedPairFunction(EmptyElement, midPairElement);

		GetEleOrder(midPairElement, 0) |= Domain;
		GetEleOrder(midPairElement, 1) |= Range;

		LexOrderEESSelectFunction(midPairElement, midUIntElement);

		if (GetUIntElement(midUIntElement) != UINT_MAX) {

			GetEleOrder(midPairElement, 0) |= midUIntElement;

			GetInformationLexOrderEESFunction(midPairElement, midStreamElement);
			ReleaseElementFunction(EmptyElement, midStreamElement);
		}

		return true;
	}

	Map LogoutLexOrderEES(&StreamSet, &LexOrderEES, LogoutLexOrderEESFunction);

	bool DefragmentLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		unsigned int PageOrderSize = GetEleOrder(Range, SEES_LO_Order).Size / sizeof(Element) - 2;
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageOrderSize + 1));
		unsigned int OrderSize = PageEnd * PageSize + End;

		Element* PageOrder;
		PageOrder = &GetEleOrder(Range, SEES_LO_Order);

		unsigned int midI, midJ;
		unsigned int midAddressA1, midAddressA2;
		unsigned int midAddressB1, midAddressB2;

		bool SwapState;

		for (midI = OrderSize; midI != UINT_MAX; midI--) {
			SwapState = true;
			for (midJ = 1; midJ < midI; midJ++) {
				midAddressA1 = (midJ - 1) / PageSize;
				midAddressA2 = (midJ - 1) % PageSize;
				midAddressB1 = midJ / PageSize;
				midAddressB2 = midJ % PageSize;
				if (NullElementSetTest (GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 << 1), NullElementSet) &&
					(!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), midAddressB2 << 1), NullElementSet))) {
					SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 << 1),
						GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), midAddressB2 << 1));
					SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), (midAddressA2 << 1) | 0x1),
						GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), (midAddressB2 << 1) | 0x1 ));
					SwapState = false;
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map DefragmentLexOrderEES(&NullElementSet, &LexOrderEES, DefragmentLexOrderEESFunction);

	bool FirstEmptyLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_LO_Parameter), SEES_LO_PageSize));
		unsigned int OrderSize = GetEleOrder(Domain, SEES_LO_Order).Size / sizeof(Element);
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_LO_Order), OrderSize - 2));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_LO_Order), OrderSize - 1));

		unsigned int StartAddress, EndAddress;
		unsigned int midAddress;

		StartAddress = 1;
		EndAddress = PageEnd * PageSize + End;

		Element* midOrder = &GetEleOrder(Domain, SEES_LO_Order);

		while (StartAddress < EndAddress) {
			midAddress = (StartAddress + EndAddress) / 2;
			if (NullElementSetTest(GetEleOrder(GetEleOrder(*midOrder, midAddress / PageSize), (midAddress % PageSize) << 1), NullElementSet)) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*midOrder, (midAddress - 1) / PageSize), ((midAddress - 1) % PageSize) << 1), NullElementSet)) {
					EndAddress = midAddress;
					continue;
				}
				else {
					GetUIntElement(Range) = midAddress;
					return true;
				}
			}
			else {
				StartAddress = midAddress + 1;
				continue;
			}
		}

		GetUIntElement(Range) = PageEnd * PageSize + End;
		
		return true;
	}

	Map FirstEmptyLexOrderEES(&LexOrderEES, &UIntSet, FirstEmptyLexOrderEESFunction);;

	bool NextAddressLexOrderEESFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0));
		return true;
	}

	Map NextAddressLexOrderEES(&OrderedPairSet, &UIntSet, NextAddressLexOrderEESFunction);

	namespace Code_Test {

	}
}
