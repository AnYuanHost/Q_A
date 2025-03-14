#include"SubEES_LexOrder.h"

namespace Q_A {

	using namespace SubEES_LexOrder;

	bool LexOrderEESTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, SEES_LO_SuperIndex), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SEES_LO_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SEES_LO_Parameter), ElementOrderSet)) {
					if (GetEleOrder(Ele, SEES_LO_Parameter).Size / sizeof(Element) == 8) {
						if (!(BoolSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_Occupied), BoolSet) &&
							BoolSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_Asc), BoolSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_ExpandPage), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_RetainPage), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_PageEnd), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_LO_Parameter), SEES_LO_LazySize), UIntSet))) {
							return false;
						}
						return true;
					}
				}
			}
		}
		return false;
	}

	Set LexOrderEES(EmptyElement, LexOrderEESTest);

	bool LexOrderEESSelectFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));

		unsigned int Start, End;
		unsigned int midAddress;
		unsigned int midI;
		unsigned int Address1, Address2;

		bool BoolState;

		Element* PageOrder;
		PageOrder = &GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order);

		unsigned int LazyPageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageEnd));
		unsigned int LazyEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_End));

		Start = 0;
		LazyEnd = End = LazyPageEnd * PageSize + LazyEnd;
		///*
		Element* EleTest1 = &GetEleOrder(Domain,0);
		//*/
		if (End == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		Element EqualPair;
		NewOrderedPairFunction(EmptyElement, EqualPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_Asc));

		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);

		while (1) {
			midAddress = (Start + End) / 2;
			Address1 = midAddress / PageSize;
			Address2 = midAddress % PageSize;

			if (midAddress >= LazyEnd ||
				Start >= End) {
				GetUIntElement(Range) = UINT_MAX;
				break;
			}

			if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 * 3), NullElementSet)) {
				BoolState = false;
				for (midI = midAddress - 1; midI != UINT_MAX && midI > Start; midI--) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midI / PageSize), (midI % PageSize) * 3), NullElementSet)) {
						GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midI / PageSize), (midI % PageSize) * 3);
						ElementEqualFunction(EqualPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return true;
						}
						StreamLexicographicalOrderBeforeFunction(EqualPair, BoolElement);
						if (!(GetBoolElement(BoolElement) ^ AscendingState)) {
							End = midI;
							BoolState = true;
						}
						break;
					}
				}
				if (BoolState) {
					continue;
				}
				BoolState = false;
				for (midI = midAddress + 1; midI < End; midI++) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midI / PageSize), (midI % PageSize) * 3), NullElementSet)) {
						GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midI / PageSize), (midI % PageSize) * 3);
						ElementEqualFunction(EqualPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return true;
						}
						StreamLexicographicalOrderBeforeFunction(EqualPair, BoolElement);
						if ((GetBoolElement(BoolElement) ^ AscendingState)) {
							Start = midI + 1;
							BoolState = true;
						}
						break;
					}
				}
				if (BoolState) {
					continue;
				}
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
			else {
				GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 * 3);
				///*
				Element* EleTest1 = &GetEleOrder(EqualPair, 1);
				//*/
				ElementEqualFunction(EqualPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midAddress;
					break;
				}
				StreamLexicographicalOrderBeforeFunction(EqualPair, BoolElement);
				if (!(GetBoolElement(BoolElement) ^ AscendingState)) {
					End = midAddress;
				}
				else {
					Start = midAddress + 1;
				}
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

		unsigned int OrderLength = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd)) * PageSize
			+ GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End));

		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_Asc));

		bool SwapState;

		Element SwapPair;
		NewOrderedPairFunction(EmptyElement, SwapPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		unsigned int LazyAddress;
		unsigned int NLazyAddress;

		for (midI = OrderLength; midI > 0; midI--) {
			SwapState = true;
			LazyAddress = UINT_MAX;
			NLazyAddress = UINT_MAX;
			for (midJ = 0; midJ < midI; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) * 3), NullElementSet)) {
					if (LazyAddress != UINT_MAX) {
						GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, LazyAddress / PageSize), ((LazyAddress % PageSize) * 3) + 1);
						GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) * 3) + 1);
						SuperIndexGreaterFunction(SwapPair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(
								GetEleOrder(GetEleOrder(*PageOrder, LazyAddress / PageSize), ((LazyAddress % PageSize) * 3) + 1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) * 3) + 1)
							);
							SwapState = false;
						}
					}
					LazyAddress = midJ;
				}
				else {
					if (NLazyAddress != UINT_MAX) {
						GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) * 3);
						GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, NLazyAddress / PageSize), (NLazyAddress % PageSize) * 3);
						StreamLexicographicalOrderBeforeFunction(SwapPair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(
								GetEleOrder(GetEleOrder(*PageOrder, NLazyAddress / PageSize), (NLazyAddress % PageSize) * 3),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) * 3)
							);
							SwapElementFunction(
								GetEleOrder(GetEleOrder(*PageOrder, NLazyAddress / PageSize), ((NLazyAddress % PageSize) * 3) + 1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize)* 3) + 1)
							);
							SwapElementFunction(
								GetEleOrder(GetEleOrder(*PageOrder, NLazyAddress / PageSize), ((NLazyAddress % PageSize) * 3) + 2),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) * 3) + 2)
							);
							SwapState = false;
						}
					}
					NLazyAddress = midJ;
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map LexOrderEESSort(&NullElementSet, &LexOrderEES, LexOrderEESSortFunction);

	bool NewLexOrderEESDefaultParameterFunction(Element& Domain, Element& Range)
	{
		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		GetUIntElement(midUIntElement) = 8;
		UIntNewElementOrderFunction(midUIntElement, Range);

		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Occupied));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Asc));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_ExpandPage));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_RetainPage));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_PageEnd));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_LazySize));

		GetBoolElement(GetEleOrder(Range, SEES_LO_Occupied)) = false;
		GetBoolElement(GetEleOrder(Range, SEES_LO_Asc)) = true;
		GetUIntElement(GetEleOrder(Range, SEES_LO_PageSize)) = 16;
		GetUIntElement(GetEleOrder(Range, SEES_LO_ExpandPage)) = 2;
		GetUIntElement(GetEleOrder(Range, SEES_LO_RetainPage)) = 3;
		GetUIntElement(GetEleOrder(Range, SEES_LO_PageEnd)) = 0;
		GetUIntElement(GetEleOrder(Range, SEES_LO_End)) = 0;
		GetUIntElement(GetEleOrder(Range, SEES_LO_LazySize)) = 0;

		return true;
	}

	Map NewLexOrderEESDefaultParameter(&NullElementSet, &NullElementSet, NewLexOrderEESDefaultParameterFunction);

	bool NewLexOrderEESFunction(Element& Domain, Element& Range)
	{
		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		GetUIntElement(midUInt) = 3;
		UIntNewElementOrderFunction(midUInt, Range);

		/*
		Element EESName;
		Element midSuperIndex;
		EESName.Size = 12;
		EESName.KeySpace = new char[EESName.Size];
		memcpy_s(EESName.KeySpace, 12, (char*)"LexOrderEES");
		ElementNameToSuperIndexRQFunction(EESName, midSuperIndex);
		
		GetEleOrder(Range, SEES_LO_SuperIndex) &= midSuperIndex;
		*/

		GetEleOrder(Range, SEES_LO_SuperIndex) |= EmptyElement;
		
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Order));

		GetEleOrder(Range, SEES_LO_Parameter) &= Domain;

		return true;
	}

	Map NewLexOrderEES(&ElementOrderSet, &NullElementSet, NewLexOrderEESFunction);

	bool GetInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) * 3);
		return true;
	}

	Map GetInformationLexOrderEES(&OrderedPairSet, &NullElementSet, GetInformationLexOrderEESFunction);

	bool GetSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), ((midAddress % PageSize) * 3) + 1);
		return true;
	}

	Map GetSuperIndexLexOrderEES(&OrderedPairSet, &NullElementSet, GetSuperIndexLexOrderEESFunction);

	bool PutInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) * 3) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutInformationLexOrderEES(&OrderedPairSet, &LexOrderEES, PutInformationLexOrderEESFunction);

	bool PutSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		GetEleOrder(GetEleOrder( GetEleOrder(Range, SEES_LO_Order), midAddress / PageSize), ((midAddress % PageSize) * 3) + 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutSuperIndexLexOrderEES(&OrderedPairSet, &LexOrderEES, PutSuperIndexLexOrderEESFunction);
	
	bool ReadInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) * 3);
		return true;
	}

	Map ReadInformationLexOrder(&OrderedPairSet, &NullElementSet, ReadInformationLexOrderEESFunction);

	bool ReadSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), midAddress / PageSize), ((midAddress % PageSize) * 3) + 1);
		return true;
	}

	Map ReadSuperIndexLexOrderEES(&OrderedPairSet, &NullElementSet, ReadSuperIndexLexOrderEESFunction);

	bool GetOccupyLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		GetBoolElement(Range) = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) * 3 + 2));
		return true;
	}

	Map GetOccupyLexOrderEES(&OrderedPairSet, &BoolSet, GetOccupyLexOrderEESFunction);

	bool SetOccupyLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SEES_LO_Order), midAddress / PageSize), (midAddress % PageSize) * 3 + 2)) =
			GetBoolElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map SetOccupyLexOrderEES(&OrderedPairSet, &LexOrderEES, SetOccupyLexOrderEESFunction);

	bool LoginLexOrderEESFunction(Element& Domain, Element& Range)
	{
		bool BoolState;

		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		Element ElementPair;
		NewOrderedPairFunction(EmptyElement, ElementPair);

		GetEleOrder(ElementPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ElementPair, 1) |= Range;
unsigned int LLOEESF_0 = __LINE__ + 1;
		try {
			LexOrderEESSelectFunction(ElementPair, midUInt);
		}
		catch (Element& CallException) {
			try {
				BoolState = false;
				Element CallOrder;
				Element midUIntElement;
				NewUIntElementFunction(EmptyElement, midUIntElement);
				GetUIntElement(midUIntElement) = 3;
				UIntNewElementOrderFunction(midUIntElement, CallOrder);
				GetEleOrder(CallOrder, 0) |= Element(ExceptionCode::CallException, nullptr);
				GetUIntElement(midUIntElement) = LLOEESF_0;
				GetEleOrder(CallOrder, 1) &= midUIntElement;
				GetEleOrder(CallOrder, 2) &= CallException;
				BoolState = true;
				throw CallOrder;
			}
			catch (Element& ExcProException) {
				if (BoolState) {
					throw ExcProException;
				}
				else {
					try {
						BoolState = false;
						Element ExcProPair;
						NewOrderedPairFunction(EmptyElement, ExcProPair);
						GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
						GetEleOrder(ExcProPair, 1) &= ExcProException;
						BoolState = true;
						throw ExcProPair;
					}
					catch (Element& ExcException) {
						if (BoolState) {
							throw ExcException;
						}
						else {
							throw Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}
		}

		if (GetUIntElement(midUInt) != UINT_MAX) {
			try {
				BoolState = false;
				Element ExcElement;
				NewException_ESMDefaultFunction(EmptyElement, ExcElement);
				GetESMException(ExcElement) = ExcESMLoginDuplicate;
				BoolState = true;
				throw ExcElement;
			}
			catch (Element& ExcProException) {
				if (BoolState) {
					throw ExcProException;
				}
				else {
					try {
						BoolState = false;
						Element ExcProPair;
						NewOrderedPairFunction(EmptyElement, ExcProPair);
						GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
						GetEleOrder(ExcProPair, 1) &= ExcProException;
						BoolState = true;
						throw ExcProPair;
					}
					catch (Element& ExcException) {
						if (BoolState) {
							throw ExcException;
						}
						else {
							throw Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}
		}

		unsigned int PageOrderSize = GetEleOrder(Range, SEES_LO_Order).Size / sizeof(Element);
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));

		if (PageEnd == PageOrderSize && End == 0) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_ExpandPage));
			Element midEle;
			Element midUInt;
			NewUIntElementFunction(EmptyElement, midUInt);
			GetUIntElement(midUInt) = static_cast<unsigned long long>(PageEnd) + ExpandSize;
			UIntNewElementOrderFunction(midUInt, midEle);
			for (unsigned int midI = 0; midI < PageEnd; midI++) {
				GetEleOrder(midEle, midI) &= GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI);
			}
			
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Order));
			GetUIntElement(midUInt) = PageSize * 3;
			for (unsigned int midI = 0; midI < ExpandSize; midI++) {
				UIntNewElementOrderFunction(midUInt, GetEleOrder(midEle, PageOrderSize + midI));
			}
			GetEleOrder(Range, SEES_LO_Order) &= midEle;
			PageOrderSize += ExpandSize;
		}

unsigned int LLOEESF_1 = __LINE__ + 1;
		try {
			CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageEnd), End * 3));
			CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageEnd), End * 3 + 1));
			NewBoolElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), PageEnd), End * 3 + 2));
		}
		catch (Element& ExceptionElement) {
			try {
				BoolState = false;
				Element CallOrder;
				Element midUIntElement;
				NewUIntElementFunction(EmptyElement, midUIntElement);
				GetUIntElement(midUIntElement) = 3;
				UIntNewElementOrderFunction(midUIntElement, CallOrder);
				GetEleOrder(CallOrder, 0) |= Element(ExceptionCode::CallException, nullptr);
				GetUIntElement(midUIntElement) = LLOEESF_1;
				GetEleOrder(CallOrder, 1) &= midUIntElement;
				GetEleOrder(CallOrder, 2) &= ExceptionElement;
				BoolState = true;
				throw CallOrder;
			}
			catch (Element& ExcProException) {
				if (BoolState) {
					throw ExcProException;
				}
				else {
					try {
						BoolState = false;
						Element ExcProPair;
						NewOrderedPairFunction(EmptyElement, ExcProPair);
						GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
						GetEleOrder(ExcProPair, 1) &= ExcProException;
						BoolState = true;
						throw ExcProPair;
					}
					catch (Element& ExcException) {
						if (BoolState) {
							throw ExcException;
						}
						else {
							throw Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}
		}

		End++;
		if (End == PageSize) {
			End = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd))++;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End)) = End;

		return true;
	}

	Map LoginLexOrderEES(&OrderedPairSet, &LexOrderEES, LoginLexOrderEESFunction);

	bool LogoutLexOrderEESFunction(Element& Domain, Element& Range)
	{
		Element midUIntElement;
		Element midPairElement;
		Element midStreamElement;

		bool BoolState;
		unsigned int Address;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));

		NewUIntElementFunction(EmptyElement, midUIntElement);
		NewOrderedPairFunction(EmptyElement, midPairElement);

		try {
			LexOrderEESSelectFunction(Domain, midUIntElement);

			if (GetUIntElement(midUIntElement) != UINT_MAX) {
				Address = GetUIntElement(midUIntElement);

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), Address / PageSize), (Address % PageSize) * 3));

				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), Address / PageSize), ((Address % PageSize) * 3) + 1),
					Range);

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Order), Address / PageSize), (Address % PageSize) * 3 + 2));
			}
		}
		catch (Element& CallException) {
			try {
				BoolState = false;
				Element CallPair;
				NewOrderedPairFunction(EmptyElement, CallPair);
				GetEleOrder(CallPair, 0) |= Element(ExceptionCode::CallException, nullptr);
				GetEleOrder(CallPair, 1) &= CallException;
				BoolState = true;
				throw CallPair;
			}
			catch (Element& ExcProException) {
				if (BoolState) {
					throw ExcProException;
				}
				else {
					try {
						BoolState = false;
						Element ExcProPair;
						NewOrderedPairFunction(EmptyElement, ExcProPair);
						GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
						GetEleOrder(ExcProPair, 1) &= ExcProException;
						BoolState = true;
						throw ExcProPair;
					}
					catch (Element& ExcException) {
						if (BoolState) {
							throw ExcException;
						}
						else {
							throw Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_LazySize))++;

		return true;
	}

	Map LogoutLexOrderEES(&OrderedPairSet, &NullElementSet, LogoutLexOrderEESFunction);

	bool DefragmentLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		unsigned int PageOrderSize = GetEleOrder(Range, SEES_LO_Order).Size / sizeof(Element);
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End));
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
				if (NullElementSetTest (GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 * 3), NullElementSet) &&
					(!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), midAddressB2 * 3), NullElementSet))) {
					SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 * 3),
						GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), midAddressB2 * 3));
					SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), (midAddressA2 * 3) + 1),
						GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), (midAddressB2 * 3) + 1));
					SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), (midAddressA2 * 3) + 2),
						GetEleOrder(GetEleOrder(*PageOrder, midAddressB1), (midAddressB2 * 3) + 2));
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
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_LO_Parameter), SEES_LO_PageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_LO_Parameter), SEES_LO_End));
		unsigned int Lazy = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_LO_Parameter), SEES_LO_LazySize));

		GetUIntElement(Range) = PageEnd * PageSize + End - Lazy;
		
		return true;
	}

	Map FirstEmptyLexOrderEES(&LexOrderEES, &UIntSet, FirstEmptyLexOrderEESFunction);;

	bool NextAddressLexOrderEESFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) + 1;
		return true;
	}

	Map NextAddressLexOrderEES(&OrderedPairSet, &UIntSet, NextAddressLexOrderEESFunction);

	bool RetainLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		unsigned int PageOrderSize = GetEleOrder(Range, SEES_LO_Order).Size / sizeof(Element);
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End));
		unsigned int OrderSize = PageEnd * PageSize + End;
		unsigned int AimAddress = GetUIntElement(Domain);

		unsigned int RetainPage = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_RetainPage));
		unsigned int RetainPageSize = (AimAddress + RetainPage * PageSize - 1) / PageSize + 1;

		unsigned int NewLazySize;

		if (AimAddress > OrderSize) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		else {
			for (midI = OrderSize - 1; midI >= AimAddress && midI != UINT_MAX; midI--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI / PageSize), (midI % PageSize) * 3), NullElementSet)) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI / PageSize), (midI % PageSize) * 3));
				}
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI / PageSize), ((midI % PageSize) * 3) + 1), NullElementSet)) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI / PageSize), ((midI % PageSize) * 3) + 1));
				}
			}
			NewLazySize = 0;
			for (midI; midI != UINT_MAX; midI--) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI / PageSize), (midI % PageSize) * 3), NullElementSet)) {
					NewLazySize++;
				}
			}
		}

		if (RetainPageSize < PageOrderSize) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = RetainPageSize;
			Element midEleOrder;
			UIntNewElementOrderFunction(UIntElement, midEleOrder);
			for(midI = 0;midI < RetainPageSize;midI++){
				GetEleOrder(midEleOrder, midI) &= GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI);
			}
			for (midI; midI < PageOrderSize; midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_LO_Order), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Order));
			GetEleOrder(Range, SEES_LO_Order) &= midEleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd)) = AimAddress / PageSize;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End)) = AimAddress % PageSize;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_LazySize)) = NewLazySize;

		return true;
	}

	Map RetainLexOrderEES(&UIntSet, &LexOrderEES, RetainLexOrderEESFunction);

	bool ReleaseLexOrderEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageSize));
		unsigned int OrderSize = GetEleOrder(Range, SEES_LO_Order).Size / sizeof(Element);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_PageEnd)) * PageSize +
			GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), SEES_LO_End));
		unsigned int midAddress1, midAddress2;

		Element* EleOrder = &GetEleOrder(Range, SEES_LO_Order);
		for (midI = 0; midI < End; midI++) {
			midAddress1 = midI / PageSize;
			midAddress2 = midI % PageSize;
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(*EleOrder, midAddress1), midAddress2 * 3), NullElementSet)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(*EleOrder, midAddress1), midAddress2 * 3));
			}
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(*EleOrder, midAddress1), (midAddress2 * 3) + 1), NullElementSet)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(*EleOrder, midAddress1), (midAddress2 * 3) + 1));
			}
		}

		for (midI = 0; midI < OrderSize; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(*EleOrder, midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Order));

		for (midI = 0; midI < 5; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_LO_Parameter), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_Parameter));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_LO_SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseLexOrderEES(&NullElementSet, &LexOrderEES, ReleaseLexOrderEESFunction);

	bool LexOrderEESOutTestFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageSize));
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_PageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_LO_Parameter), SEES_LO_End));

		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) >= PageEnd * PageSize + End;

		return true;
	}

	Map LexOrderEESOutTest(&OrderedPairSet, &BoolSet, LexOrderEESOutTestFunction);

	bool LoginLexOrderEESMapSetFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = EES_Base_Struct::SubEESMapSize;
		UIntNewElementOrderFunction(UIntElement, Range);
		for (unsigned int midI = 0; midI < EES_Base_Struct::SubEESMapSize; midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}
		GetEleOrder(Range, EES_Base_Struct::SubEESLogin			).KeySpace = (char*)&LoginLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESSelect		).KeySpace = (char*)&LexOrderEESSelect;
		GetEleOrder(Range, EES_Base_Struct::SubEESLogout		).KeySpace = (char*)&LogoutLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESSort			).KeySpace = (char*)&LexOrderEESSort;
		GetEleOrder(Range, EES_Base_Struct::SubEESGetInf		).KeySpace = (char*)&GetInformationLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESGetSuperIndex	).KeySpace = (char*)&GetSuperIndexLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESPutInf		).KeySpace = (char*)&PutInformationLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESPutSuperIndex	).KeySpace = (char*)&PutSuperIndexLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESReadInf		).KeySpace = (char*)&ReadInformationLexOrder;
		GetEleOrder(Range, EES_Base_Struct::SubEESReadSuperIndex).KeySpace = (char*)&ReadSuperIndexLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::NewSubEESAddress	).KeySpace = (char*)&NewUIntElement;
		GetEleOrder(Range, EES_Base_Struct::FirstSubEESAddress	).KeySpace = (char*)&UIntZero;
		GetEleOrder(Range, EES_Base_Struct::ReleaseSubEESAddress).KeySpace = (char*)&ReleaseElement;
		GetEleOrder(Range, EES_Base_Struct::FESubEESAddress		).KeySpace = (char*)&FirstEmptyLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::NextSubEESAddress	).KeySpace = (char*)&NextAddressLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESRetain		).KeySpace = (char*)&RetainLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESDefragment	).KeySpace = (char*)&DefragmentLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESOutTest		).KeySpace = (char*)&LexOrderEESOutTest;
		GetEleOrder(Range, EES_Base_Struct::SubEESGetOccupy		).KeySpace = (char*)&GetOccupyLexOrderEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESPutOccupy		).KeySpace = (char*)&GetOccupyLexOrderEES;

		return true;
	}

	Map LoginLexOrderEESMapSet(&NullElementSet, &NullElementSet, LoginLexOrderEESMapSetFunction);

	namespace Code_Test {
		bool NewSubEESLexOrderTestFunction(Element& Domain, Element& Range)
		{
			bool BoolState;

			bool MapState;
			bool TestState;

			Element BoolElement;

			Element SubEESParameter;

			Element ExceptionPair;

			try {
				NewBoolElementFunction(EmptyElement, BoolElement);

				NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 1));
				NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 0));
				NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 1));

				NewOrderedPairFunction(EmptyElement, ExceptionPair);

			}
			catch (Element& InitException) {
				try {
					BoolState = false;
					Element InitPair;
					NewOrderedPairFunction(EmptyElement, InitPair);
					GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
					GetEleOrder(InitPair, 1) &= InitException;
					BoolState = true;
					throw InitException;
				}
				catch (Element& ExcProException) {
					if (BoolState) {
						throw ExcProException;
					}
					else {
						try {
							BoolState = false;
							Element ExcProPair;
							NewOrderedPairFunction(EmptyElement, ExcProPair);
							GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(ExcProPair, 1) &= ExcProException;
							BoolState = true;
							throw ExcProException;
						}
						catch (Element& ExcException) {
							if (BoolState) {
								throw ExcException;
							}
							else {
								throw Element(ExceptionCode::ExceptionException, nullptr);
							}
						}

					}
				}
			}

			try {
				NewLexOrderEESDefaultParameterFunction(EmptyElement, SubEESParameter);
				ThrowSuccessFunction(EmptyElement, EmptyElement);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);

					if (MapState) {
						if (SubEESParameter.Size == sizeof(Element) * 5) {
							BoolState = BoolSetTest(GetEleOrder(SubEESParameter, SEES_LO_Occupied), BoolSet) &&
								BoolSetTest(GetEleOrder(SubEESParameter, SEES_LO_Asc), BoolSet) &&
								UIntSetTest(GetEleOrder(SubEESParameter, SEES_LO_PageSize), UIntSet) &&
								UIntSetTest(GetEleOrder(SubEESParameter, SEES_LO_ExpandPage), UIntSet) &&
								UIntSetTest(GetEleOrder(SubEESParameter, SEES_LO_RetainPage), UIntSet);
						}
						else {
							BoolState = false;
						}
						GetBoolElement(BoolElement) = true;
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& TestException) {
					try {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (MapState && TestState) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) &= MapException;
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= TestException;
						}
					}
					catch (Element& ExcProException) {
						try {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= ExcProException;
						}
						catch (Element& ExcException) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}

			try {
				NewLexOrderEESFunction(SubEESParameter, GetEleOrder(Range, 0));
				ThrowSuccessFunction(EmptyElement, EmptyElement);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);

					if (MapState) {
						GetBoolElement(BoolElement) = LexOrderEESTest(GetEleOrder(Range, 0), LexOrderEES);
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& TestException) {
					try {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (MapState && TestState) {
							GetEleOrder(ExceptionPair, 1) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) &= MapException;
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= TestException;
						}
					}
					catch (Element& ExcProElement) {
						try {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= ExcProElement;
						}
						catch (Element& ExcException) {
							GetEleOrder(ExceptionPair, 1) |= Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}

			throw ExceptionPair;

			return true;
		}

		Map NewSubEESLexOrderTest(&NullElementSet, &OrderedPairSet, NewSubEESLexOrderTestFunction);

		bool LoginLexOrderEESTestFunction(Element& Domain, Element& Range)
		{
			bool BoolState;

			bool MapState;
			bool TestState;

			Element BoolElement;

			Element ExceptionOrder;

			Element midUIntElement;

			Element ParameterPair;

			Element ZeroElement;

			const unsigned int NameNumber = 100;

			char NameTemplate[] = "Name00";

			unsigned int midI, midJ;

			unsigned int EndAddress, OrderSize;
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Parameter), SEES_LO_PageSize));

			try {
				NewBoolElementFunction(EmptyElement, BoolElement);
				NewUIntElementFunction(EmptyElement, midUIntElement);

				NewOrderedPairFunction(EmptyElement, ParameterPair);
				NewTestScorePairFunction(EmptyElement, GetEleOrder(Range, 1));
			}
			catch (Element& InitException) {
				try {
					BoolState = false;
					Element InitPair;
					NewOrderedPairFunction(EmptyElement, InitPair);
					GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
					GetEleOrder(InitPair, 1) &= InitException;
					BoolState = true;
					throw InitPair;
				}
				catch (Element& ExcProException) {
					if (BoolState) {
						throw ExcProException;
					}
					else {
						try {
							BoolState = false;
							Element ExcProPair;
							NewOrderedPairFunction(EmptyElement, ExcProPair);
							GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::InitException, nullptr);
							GetEleOrder(ExcProPair, 1) &= ExcProException;
							BoolState = true;
							throw ExcProPair;
						}
						catch (Element& ExcException) {
							if (BoolState) {
								throw ExcException;
							}
							else {
								throw Element(ExceptionCode::ExceptionException, nullptr);
							}
						}
					}
				}
			}

			for (midI = 0; midI < NameNumber; midI++) {
				try {
					OrderSize = GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Order).Size / sizeof(Element);
					EndAddress = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Order), OrderSize - 2)) * PageSize +
						GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Order), OrderSize - 1));	

					NameTemplate[4] = '0' + midI / 10;
					NameTemplate[5] = '0' + midI % 10;

					GetEleOrder(ParameterPair, 0).Size = 7;
					GetEleOrder(ParameterPair, 0).KeySpace = NameTemplate;
					GetUIntElement(midUIntElement) = midI;
					UIntToSuperIndexFunction(midUIntElement, GetEleOrder(ParameterPair, 1));
					LoginLexOrderEESFunction(ParameterPair, GetEleOrder(Range, 0));
					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& MapException) {
					try {
						ExceptionSuccessTestFunction(MapException, BoolElement);
						MapState = GetBoolElement(BoolElement);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));

						if (MapState) {
							OrderSize = GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Order).Size / sizeof(Element);
							GetBoolElement(BoolElement) = (EndAddress == GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Order), OrderSize - 2)) * PageSize +
								GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SEES_LO_Order), OrderSize - 1)) + 1);
						}
						else {
							GetBoolElement(BoolElement) = false;
						}
						
						BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

						ThrowSuccessFunction(EmptyElement, EmptyElement);
					}
					catch (Element& TestException) {
						try {
							ExceptionSuccessTestFunction(MapException, BoolElement);
							TestState = GetBoolElement(BoolElement);

							if (MapState && TestState) {
								continue;
							}
							else {
								GetUIntElement(midUIntElement) = 3;
								Element MapTestOrder;
								UIntNewElementOrderFunction(midUIntElement, MapTestOrder);
								NewUIntElementFunction(EmptyElement, GetEleOrder(MapTestOrder, 0));
								GetUIntElement(GetEleOrder(MapTestOrder, 0)) = midI;
								GetEleOrder(MapTestOrder, 1) &= MapException;
								GetEleOrder(MapTestOrder, 2) &= TestException;
								ElementOrderationFunction(EmptyElement, MapTestOrder);

								GetEleOrder(ParameterPair, 0) &= ExceptionOrder;
								GetEleOrder(ParameterPair, 1) &= MapTestOrder;
								ElementOrderMergeFunction(ParameterPair, ExceptionOrder);
							}
						}
						catch (Element& ExcProException) {
							try {
								BoolState = false;
								Element ExcProPair;
								NewOrderedPairFunction(EmptyElement, ExcProPair);
								GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
								GetEleOrder(ExcProPair, 1) &= ExcProException;
								BoolState = true;
								throw ExcProPair;
							}
							catch (Element& ExcException) {
								if (BoolState) {
									throw ExcException;
								}
								else {
									throw Element(ExceptionCode::ExceptionException, nullptr);
								}
							}
						}
					}
				}
			}

			throw ExceptionOrder;

			return true;
		}

		Map LoginLexOrderEESTest(&NullElementSet, &OrderedPairSet, LoginLexOrderEESTestFunction);

		bool SelectLexOrderEESTestFunction(Element& Domain, Element& Range)
		{
			unsigned int midI;
			bool BoolState;

			bool MapState;
			bool TestState;

			Element BoolElement;

			Element midUIntElement;

			Element ParameterPair;

			char TestName[7] = "Name00";

			Element ExceptionOrder;
			unsigned int ExceptionOrderSize;

			unsigned int TestNumber;

			try {
				NewBoolElementFunction(EmptyElement, BoolElement);
				NewUIntElementFunction(EmptyElement, midUIntElement);

				NewOrderedPairFunction(EmptyElement, ParameterPair);
			}
			catch (Element& InitException) {
				try {
					BoolState = false;
					Element InitPair;
					NewOrderedPairFunction(EmptyElement, InitPair);
					GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
					GetEleOrder(InitPair, 1) &= InitException;
					BoolState = true;
					throw InitPair;
				}
				catch (Element& ExcProException) {
					if (BoolState) {
						throw ExcProException;
					}
					else {
						try {
							BoolState = false;
							Element ExcProPair;
							NewOrderedPairFunction(EmptyElement, ExcProPair);
							GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(ExcProPair, 1) &= ExcProException;
							BoolState = true;
						}
						catch (Element& ExcException) {
							if (BoolState){
								throw ExcException;
							}
							else {
								throw Element(ExceptionCode::ExceptionException, nullptr);
							}
						}
					}
				}
			}

			for (midI = 0; midI < 10; midI++) {
				try {
					TestName[4] = '0' + midI;

					GetEleOrder(ParameterPair, 0).Size = 7;
					GetEleOrder(ParameterPair, 0).KeySpace = TestName;

					GetEleOrder(ParameterPair, 1) |= GetEleOrder(Range, 1);

					LexOrderEESSelectFunction(ParameterPair, midUIntElement);
					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& MapException) {
					try {
						ExceptionSuccessTestFunction(MapException, BoolElement);
						MapState = GetBoolElement(BoolElement);

						if (MapState) {
							GetBoolElement(BoolElement) = GetUIntElement(midUIntElement) == (midI * 10);
						}
						else {
							GetBoolElement(BoolElement) = false;
						}

						BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));
						ThrowSuccessFunction(EmptyElement, EmptyElement);
					}
					catch (Element& TestException) {
						try {
							ExceptionSuccessTestFunction(TestException, BoolElement);
							TestState = GetBoolElement(BoolElement);

							if (MapState && TestState) {
								continue;
							}
							else {
								Element MapTestOrder;
								GetUIntElement(midUIntElement) = 3;
								UIntNewElementOrderFunction(midUIntElement, MapTestOrder);
								NewUIntElementFunction(EmptyElement, GetEleOrder(MapTestOrder, 0));
								GetUIntElement(GetEleOrder(MapTestOrder, 0)) = midI;
								GetEleOrder(MapTestOrder, 1) &= MapException;
								GetEleOrder(MapTestOrder, 2) &= TestException;
								ElementOrderationFunction(EmptyElement, MapTestOrder);
								ExceptionOrderSize = ExceptionOrder.Size;
								GetEleOrder(ParameterPair, 0) &= ExceptionOrder;
								GetEleOrder(ParameterPair, 1) &= MapTestOrder;
								ElementOrderMergeFunction(ParameterPair, ExceptionOrder);
							}
						}
						catch (Element& ExcProException) {
							try {
								if (ExceptionOrder.Size == 0) {
									ExceptionOrder &= GetEleOrder(ParameterPair, 1);
								}

								Element ExcProPair;
								NewOrderedPairFunction(EmptyElement, ExcProPair);
								GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
								GetEleOrder(ExcProPair, 1) &= ExcProException;

								if (ExceptionOrder.Size == ExceptionOrderSize) {
									ElementOrderationFunction(EmptyElement, ExcProPair);
									GetEleOrder(ParameterPair, 0) &= ExceptionOrder;
									GetEleOrder(ParameterPair, 1) &= ExcProPair;
									ElementOrderMergeFunction(ParameterPair, ExceptionOrder);
								}
								else {
									GetEleOrder(ExceptionOrder, ExceptionOrder.Size / sizeof(Element) - 1) &= ExcProPair;
								}
							}
							catch (Element& ExcException) {
								ExceptionOrder |= Element(ExceptionCode::ExceptionException, nullptr);
							}
						}
					}
				}
			}

			throw ExceptionOrder;

			return true;
		}

		Map SelectLexOrderEESTest(&NullElementSet, &OrderedPairSet, SelectLexOrderEESTestFunction);

		bool LexOrderEESTotalTestFunction(Element& Domain, Element& Range)
		{
			bool BoolState;

			Element BoolElement;
			Element UIntElement;

			Element LexOrderEESElement;
			Element LexOrderEESParameter;

			Element ParameterPair;

			Element ZeroElement;

			unsigned int midI, midJ;

			Element NameTemplate;
			NameTemplate.Size = 7;
			NameTemplate.KeySpace = new char[7];
			NameTemplate.KeySpace[0] = 'N';
			NameTemplate.KeySpace[1] = 'a';
			NameTemplate.KeySpace[2] = 'm';
			NameTemplate.KeySpace[3] = 'e';
			NameTemplate.KeySpace[4] = '0';
			NameTemplate.KeySpace[5] = '0';
			NameTemplate.KeySpace[6] = '\0';

			NewOrderedPairFunction(EmptyElement, ParameterPair);
			NewBoolElementFunction(EmptyElement, BoolElement);
			NewUIntElementFunction(EmptyElement, UIntElement);

			NewLexOrderEESDefaultParameterFunction(EmptyElement, LexOrderEESParameter);
			NewLexOrderEESFunction(LexOrderEESParameter, LexOrderEESElement);

			GetUIntElement(UIntElement) = UINT_MAX;

			for (midI = 0; midI < 100; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI / 10;
				NameTemplate.KeySpace[5] = '0' + midI % 10;

				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= LexOrderEESElement;
				NextAddressLexOrderEESFunction(ParameterPair, UIntElement);

				GetEleOrder(ParameterPair, 0) |= NameTemplate;
				ZeroElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParameterPair, 1));

				LoginLexOrderEESFunction(ParameterPair, LexOrderEESElement);

				ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));
			}

			GetEleOrder(ParameterPair, 0) |= NameTemplate;
			GetEleOrder(ParameterPair, 1) |= LexOrderEESElement;
			NameTemplate.KeySpace[5] = '0';
			for (midI = 0; midI < 10; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI;

				LogoutLexOrderEESFunction(ParameterPair, ZeroElement);

				ReleaseElementFunction(EmptyElement, ZeroElement);
			}

			LexOrderEESSortFunction(EmptyElement, LexOrderEESElement);

			for (midI = 0; midI < 10; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI;
				GetUIntElement(UIntElement) = 100 + midI;

				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= LexOrderEESElement;
				NextAddressLexOrderEESFunction(ParameterPair, UIntElement);

				GetEleOrder(ParameterPair, 0) |= NameTemplate;
				ZeroElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParameterPair, 1));

				LoginLexOrderEESFunction(ParameterPair, LexOrderEESElement);
				LexOrderEESSortFunction(EmptyElement, LexOrderEESElement);

				ReleaseElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));
			}

			DefragmentLexOrderEESFunction(EmptyElement, LexOrderEESElement);

			GetEleOrder(ParameterPair, 0) |= NameTemplate;
			GetEleOrder(ParameterPair, 1) |= LexOrderEESElement;
			for (midI = 0; midI < 100; midI += 2) {
				NameTemplate.KeySpace[4] = '0' + midI / 10;
				NameTemplate.KeySpace[5] = '0' + midI % 10;
				 
				LogoutLexOrderEESFunction(ParameterPair, ZeroElement);

				ReleaseElementFunction(EmptyElement, ZeroElement);
			}

			LexOrderEESSortFunction(EmptyElement, LexOrderEESElement);

			DefragmentLexOrderEESFunction(EmptyElement, LexOrderEESElement);

			GetUIntElement(UIntElement) = 50;
			RetainLexOrderEESFunction(UIntElement, LexOrderEESElement);

			ReleaseLexOrderEESFunction(EmptyElement, LexOrderEESElement);

			return true;
		}

		Map LexOrderEESTotalTest(&NullElementSet, &NullElementSet, LexOrderEESTotalTestFunction);
	}
}
