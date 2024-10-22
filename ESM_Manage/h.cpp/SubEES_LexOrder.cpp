#include"SubEES_LexOrder.h"

namespace Q_A {
	Element LexOrderEES;

	bool LexOrderEESSelectFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));

		unsigned int PageStart, PageEnd = GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order).Size / sizeof(Element) - 2;
		unsigned int Start, End;
		unsigned int midAddress;
		unsigned int midI, midJ;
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
		Element EmptyPair;
		NewOrderedPairFunction(EmptyElement, EmptyPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_Asc));

		if (EqualPair.KeySpace == nullptr ||
			EmptyPair.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr) {
			ReleaseElementFunction(EmptyElement, EqualPair);
			ReleaseElementFunction(EmptyElement, EmptyPair);
			ReleaseElementFunction(EmptyElement, BoolState);;
			return false;
		}

		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(EmptyPair, 0) |= EmptyElement;

		while (1) {
			if ((Address1 == LazyPageEnd && Address2 >= LazyEnd) || Address1 > LazyPageEnd) {
				GetUIntElement(Range) = UINT_MAX;
				break;
			}

			midAddress = ((PageSize * PageEnd + End) + (PageSize * PageStart + Start)) >> 1;
			Address1 = midAddress / PageSize;
			Address2 = midAddress % PageSize;

			GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1);
			ElementEqualFunction(EmptyPair, BoolState);
			if (GetBoolElement(BoolState)) {
				for (midJ = Address2; midJ != UINT_MAX; midJ--) {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), midJ << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midAddress1 = Address1;
						midAddress2 = midJ;
						break;
					}
				}
				if(midJ == UINT_MAX)
				for (midI = Address1 - 1; midI != UINT_MAX; midI--) {
					for (midJ = PageSize - 1; midJ != UINT_MAX; midJ--) {
						GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midI), midJ << 1);
						ElementEqualFunction(EmptyPair, BoolState);
						if (!GetBoolElement(BoolState)) {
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
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midAddress1), midAddress2 << 1);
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
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), midJ << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midAddress1 = Address1;
						midAddress2 = midJ;
						break;
					}
				}
				if(midJ == PageSize)
				for (midI = Address1 + 1; midI < PageEnd; midI++) {
					for (midJ = 0; midJ < PageSize; midJ++) {
						GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midI), midJ << 1);
						ElementEqualFunction(EmptyPair, BoolState);
						if (!GetBoolElement(BoolState)) {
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
						GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, PageEnd), midJ << 1);
						ElementEqualFunction(EmptyPair, BoolState);
						if (!GetBoolElement(BoolState)) {
							midAddress1 = PageEnd;
							midAddress2 = midJ;
							break;
						}
					 }
				}
				if ((midAddress1 < PageEnd) || (midAddress1 == PageEnd && midAddress2 < End)) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midAddress1), midAddress2 << 1);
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
				GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1);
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
		ZeroElementFunction(EmptyElement, PageOrder);
		return true;
	}

	Map LexOrderEESSelect(&OrderedPairSet, &UIntSet, LexOrderEESSelectFunction);
		

	bool LexOrderEESSortFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;

		Element PageOrder;
		PageOrder |= GetEleOrder(Range, 1);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, 2), 2));

		unsigned int OrderLength = PageOrder.Size / sizeof(Element) - 2;
		OrderLength = GetUIntElement(GetEleOrder(PageOrder, OrderLength)) * PageSize + GetUIntElement(GetEleOrder(PageOrder, OrderLength));

		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(Range, 2), 1));

		bool SwapState = false;

		Element SwapPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element EmptyPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);

		if (SwapPair.KeySpace == nullptr ||
			EmptyPair.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr) {
			ZeroElementFunction(EmptyElement, PageOrder);
			return false;
		}

		unsigned int midAddress1, midAddress2;
		unsigned int midAddressA1, midAddressA2;
		unsigned int midAddressB1, midAddressB2;

		unsigned int AddressAStart1 = UINT_MAX, AddressAStart2 = UINT_MAX;
		unsigned int AddressBStart1 = UINT_MAX, AddressBStart2 = UINT_MAX;

		GetEleOrder(EmptyPair, 0) |= EmptyElement;

		for (midI = 0; midI < OrderLength; midI++) {
			midAddress1 = midI / PageSize;
			midAddress2 = midI % PageSize;
			if (NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, midAddress1), midAddress2 << 1), NullElementSet)) {
				if (midAddress1 == UINT_MAX) {
					AddressAStart1 = midAddress1;
					AddressAStart2 = midAddress2;
				}
				if (AddressBStart1 != UINT_MAX) {
					break;
				}
			}
			else {
				if (midAddressB1 == UINT_MAX) {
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

#ifdef _DEBUG

#endif		midAddressA1 = AddressAStart1;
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
				GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midAddress1), midAddress2 << 1);
				ElementEqualFunction(EmptyPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(PageOrder, midAddressB1), (midAddressB2 << 1) | 0x1);
					GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midAddress1), (midAddress2 << 1) | 0x1);
					SuperIndexLessFunction(SwapPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						SwapElementFunction(GetEleOrder(SwapPair, 0), GetEleOrder(SwapPair, 1));
						SwapState = false;
					}
					midAddressB1 = midAddress1;
					midAddressB2 = midAddress2;
				}
				else {
					GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(PageOrder, midAddressA1), midAddressA2 << 1);
					GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midAddress1), midAddress2 << 1);
					StreamLexicographicalOrderBeforeFunction(SwapPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						SwapElementFunction(GetEleOrder(SwapPair, 0), GetEleOrder(SwapPair, 1));
						SwapElementFunction(GetEleOrder(GetEleOrder(PageOrder, midAddressA1), (midAddressA2 << 1) | 0x1),
							GetEleOrder(GetEleOrder(PageOrder, midAddress1), (midAddress2 << 1) + 1));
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
				if (NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, midI), midJ << 1), NullElementSet)) {
					break;
				}
			}
			if (midJ < PageSize) {
				GetUIntElement(GetEleOrder(PageOrder, OrderLength)) = midI;
				GetUIntElement(GetEleOrder(PageOrder, OrderLength + 1)) = midJ;
				break;
			}
		}
		
		ZeroElementFunction(EmptyElement, PageOrder);

		return true;
	}

	Map LexOrderEESSort(&NullElementSet, &SubElementEnvironmentSearcherSet, DefragmenterLexOrderEESFunction);

	bool NewLexOrderEESDefaultParameterFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 5;
		Range.KeySpace = new char[Range.Size];
		if(Range.KeySpace == nullptr){
			return false;
		}
		if (!(NewBoolElementFunction(EmptyElement, GetEleOrder(Range, 0)) &&
			NewBoolElementFunction(EmptyElement, GetEleOrder(Range, 1)) &&
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 2)) &&
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 3)) &&
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 4)))) {
			return false;
		}
		GetBoolElement(GetEleOrder(Range, 0)) = false;
		GetBoolElement(GetEleOrder(Range, 1)) = true;
		GetUIntElement(GetEleOrder(Range, 2)) = 16;
		GetUIntElement(GetEleOrder(Range, 3)) = 2;
		GetUIntElement(GetEleOrder(Range, 4)) = 3;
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
		strcpy_s(GetEleOrder(EESName, 0).KeySpace, 12, (char*)"LexOrderEES");
		ElementNameToSuperIndexRQFunction(EESName, midSuperIndex);

		GetEleOrder(Range, 0) &= midSuperIndex;

		GetEleOrder(Range, 1).Size = 0;
		GetEleOrder(Range, 1).KeySpace = new char[0];

		GetEleOrder(Range, 2) &= Domain;

		return true;
	}

	Map NewLexOrderEESDefaultParameter(&ElementOrderSet, &NullElementSet, NewLexOrderEESFunction);

	bool GetInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 2), 2));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midAddress / PageSize), (midAddress % PageSize) << 1);
		return true;
	}

	Map GetInformationLexOrderEES(&OrderedPairSet, &NullElementSet, GetInformationLexOrderEESFunction);

	bool GetSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 2), 2));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midAddress / PageSize), ((midAddress % PageSize) << 1) | 0x1);
		return true;
	}

	Map GetSuperIndexLexOrderEES(&OrderedPairSet, &NullElementSet, GetSuperIndexLexOrderEESFunction);

	bool PutInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 2), 2));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), midAddress / PageSize), (midAddress % PageSize) << 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutInformationLexOrderEES(&OrderedPairSet, &SubElementEnvironmentSearcherSet, PutInformationLexOrderEESFunction);

	bool PutSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 2), 2));
		GetEleOrder(GetEleOrder( GetEleOrder(Range, 1), midAddress / PageSize), ((midAddress % PageSize) << 1) | 0x1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutSuperIndexLexOrderEES(&OrderedPairSet, &SubElementEnvironmentSearcherSet, PutSuperIndexLexOrderEESFunction);

	namespace LexOrder{
		bool FindNextAddressFunction(Element& Information, Element& EleOrder, bool AscendingState, unsigned int& Address) {
			Element EqualPair;
			Element EmptyPair;

			if (!(NewOrderedPairFunction(EmptyElement, EqualPair) &&
				NewOrderedPairFunction(EmptyElement, EmptyPair))) {
				ReleaseElementFunction(EmptyElement, EqualPair);
				ReleaseElementFunction(EmptyElement, EmptyPair);
				return false;
			}

			GetEleOrder(EqualPair, 0) |= Information;
			GetEleOrder(EmptyPair, 0) |= EmptyElement;

		}
	}


	bool LoginLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageOrderSize = GetEleOrder(Range, 1).Size / sizeof(Element) - 2;
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), PageOrderSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), PageOrderSize + 1));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, 2), 1));

		if (PageEnd == PageOrderSize && End == 0) {
			unsigned int ExpangeSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, 2), 2));
			GetEleOrder(Range, 1).Size = sizeof(Element) * (static_cast<unsigned long long>(PageEnd) + 2 + ExpangeSize);
			Element* midAddress = new Element[PageEnd + 2 + ExpangeSize];
			if (midAddress == nullptr) {
				return false;
			}
			for (unsigned int midI = 0; midI < PageEnd; midI++) {
				midAddress[midI] &= GetEleOrder(GetEleOrder(Range, 1), midI);
			}
			delete[] GetEleOrder(Range, 1).KeySpace;
			midAddress[PageEnd].Size = (sizeof(Element) * PageSize) << 1;
			midAddress[PageEnd].KeySpace = new char[midAddress[PageEnd].Size];
			GetEleOrder(Range, 1).KeySpace = (char*)midAddress;
		}

		try {
			CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), PageEnd), End << 1));
			CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), PageEnd), (End << 1) | 0x1));
		}
		catch (Element& ExceptionElement) {

		}

		End++;
		if (End == PageSize) {
			End = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), PageOrderSize))++;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), PageOrderSize + 1)) = End;

		return true;
	}

	Map LoginLexOrderEES(&OrderedPairSet, &SubElementEnvironmentSearcherSet, LoginLexOrderEESFunction);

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

		ReleaseElementFunction(EmptyElement, midUIntElement);
		ReleaseElementFunction(EmptyElement, midPairElement);

		return true;
	}

	Map LogoutLexOrderEES(&StreamSet, &SubElementEnvironmentSearcharSet, LogoutLexOrderEESFunction);

	bool DefragmentLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, 2), 2));
		unsigned int PageOrderSize = GetEleOrder(Range, 1).Size / sizeof(Element) - 2;
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), PageOrderSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), PageOrderSize + 1));
		unsigned int OrderSize = PageEnd * PageSize + End;

		Element PageOrder;
		PageOrder |= GetEleOrder(Range, 1);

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
				if (NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, midAddressA1), midAddressA2 << 1), NullElementSet) &&
					(!NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, midAddressB1), midAddressB2 << 1), NullElementSet))) {
					SwapElementFunction(GetEleOrder(GetEleOrder(PageOrder, midAddressA1), midAddressA2 << 1),
						GetEleOrder(GetEleOrder(PageOrder, midAddressB1), midAddressB2 << 1));
					SwapElementFunction(GetEleOrder(GetEleOrder(PageOrder, midAddressA1), (midAddressA2 << 1) | 0x1),
						GetEleOrder(GetEleOrder(PageOrder, midAddressB1), (midAddressB2 << 1) | 0x1 ));
					SwapState = false;
				}
			}
			if (SwapState) {
				break;
			}
		}

		ZeroElementFunction(EmptyElement, PageOrder);

		return true;
	}

	Map DefragmentLexOrderEES(&NullElementSet, &SubElementEnvironmentSearcherSet, DefragmentLexOrderEESFunction);
}
