#include"SubEES_SuperIndex.h"
#include"ElementEnvironment.h"
#include"ESM_Exception.h"
#include"EES_Base.h"
#include"Language/h.cpp/Stream_Base.h"
#include"Math/h.cpp/Math_Base.h"
#include"ESM_Manage/h.cpp/ESM_Manage_Lib.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include<unordered_set>

namespace Q_A{

	using namespace SuperIndexSubEES_Struct;

	namespace {
		// Tracks SuperIndexSubEES instances (by outer Range.KeySpace) whose [0..End) entries
		// contain zero lazy slots and are strictly sorted in ascending key SuperIndex order.
		// Guarded by KRSWriteMutex.
		std::unordered_set<const void*> gCleanSortedSuperIndexSubEES;
	}

	bool SuperIndexSubEESTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (SuperIndexSetTest(GetEleOrder(Ele, SEES_SI_SuperIndex), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SEES_SI_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, SEES_SI_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, SEES_SI_Parameter)) == 8) {
						if (!(BoolSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_Occupied), BoolSet) &&
							BoolSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_Asc), BoolSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_ExpandPage), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_RetainPage), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, SEES_SI_Parameter), SEES_SI_LazySize), UIntSet))) {
							return false;
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set SuperIndexSubEES(EmptyElement, SuperIndexSubEESTest);

	// KRS 写互斥定义（声明见 SubEES_SuperIndex.h）
	std::recursive_mutex KRSWriteMutex;

	// 合并库存档写互斥定义（声明见 SubEES_SuperIndex.h）
	std::mutex KRSMergedFileMutex;

	bool SelectSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));

		unsigned int Start, End;
		unsigned int midAddress;
		unsigned int midI;
		unsigned int Address1, Address2;

		bool BoolState;

		Element PageOrder;
		PageOrder |= GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order);

		unsigned int LazyEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_End));

		{
			char* _e = nullptr; size_t _el = 0;
			if (_dupenv_s(&_e, &_el, "QA_DIAG_SEL") == 0 && _e != nullptr) {
				Element& _K = GetEleOrder(Domain, 0);
				char _kb[48]; unsigned int _kp = 0;
				if (_K.KeySpace) for (unsigned int _b = 0; _b < _K.Size && _b < 16 && _kp < 44; _b++)
					_kp += (unsigned int)sprintf_s(_kb + _kp, sizeof(_kb) - _kp, "%02X", (unsigned char)_K.KeySpace[_b]);
				_kb[_kp] = 0;
				unsigned int _pc = GetEleOrderSize(PageOrder);
				fprintf(stderr, "[SEL] k=%s ksz=%u lazy=%u pgsz=%u pages=%u\n", _kb, _K.Size, LazyEnd, PageSize, _pc);
				fflush(stderr);
				free(_e);
			}
		}

		Start = 0;
		End = LazyEnd;

		if (End == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		Element EqualPair;
		NewOrderedPairFunction(EmptyElement, EqualPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_Asc));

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

			if (NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 * 3), NullElementSet)) {
				
				BoolState = false;
				
				for (midI = midAddress - 1; midI != UINT_MAX && midI >= Start; midI--) {
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, midI / PageSize), (midI % PageSize) * 3), NullElementSet)) {
						GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midI / PageSize), (midI % PageSize) * 3);
						
						ElementEqualFunction(EqualPair, BoolElement);
						
						if (GetBoolElement(BoolElement)) {

							GetUIntElement(Range) = midI;
							ZeroElementFunction(EmptyElement, PageOrder);

							return true;
						}
						SuperIndexLessFunction(EqualPair, BoolElement);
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
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, midI / PageSize), (midI % PageSize) * 3), NullElementSet)) {
						GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, midI / PageSize), (midI % PageSize) * 3);
						ElementEqualFunction(EqualPair, BoolElement);
						if (GetBoolElement(BoolElement)) {

							GetUIntElement(Range) = midI;

							ZeroElementFunction(EmptyElement, PageOrder);

							return true;
						}
						SuperIndexLessFunction(EqualPair, BoolElement);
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

				ZeroElementFunction(EmptyElement, PageOrder);

				return true;
			}
			else {
				GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 * 3);
				ElementEqualFunction(EqualPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midAddress;
					break;
				}
				SuperIndexLessFunction(EqualPair, BoolElement);
				
				if (!(GetBoolElement(BoolElement) ^ AscendingState)) {
					End = midAddress;
				}
				else {
					Start = midAddress + 1;
				}
			}
		}

		ZeroElementFunction(EmptyElement, PageOrder);
 		return true;
	}

	Map SelectSuperIndexSubEES(&OrderedPairSet, &UIntSet, SelectSuperIndexSubEESFunction);

	bool SortSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		unsigned int midI, midJ;

		Element* PageOrder;
		PageOrder = &GetEleOrder(Range, SEES_SI_Order);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));

		unsigned int OrderLength = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End));

		unsigned int LazySize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_LazySize));

		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_Asc));

		if (OrderLength <= 1) {
			if (AscendingState && LazySize == 0 && Range.KeySpace != nullptr &&
				(OrderLength == 0 || !NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, 0), 0), NullElementSet))) {
				gCleanSortedSuperIndexSubEES.insert(Range.KeySpace);
			}
			return true;
		}
		if (AscendingState && LazySize == 0 && Range.KeySpace != nullptr &&
			gCleanSortedSuperIndexSubEES.count(Range.KeySpace) != 0) {
			return true;
		}

		bool SwapState;

		Element SwapPair;
		NewOrderedPairFunction(EmptyElement, SwapPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		unsigned int LazyAddress;
		unsigned int NLazyAddress;

		for (midI = 0; midI < OrderLength; midI++) {
			SwapState = true;
			LazyAddress = UINT_MAX;
			NLazyAddress = UINT_MAX;
			for (midJ = OrderLength - 1; midJ > midI; midJ--) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) * 3), NullElementSet)) {
					if (LazyAddress != UINT_MAX) {
						GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, LazyAddress / PageSize), ((LazyAddress % PageSize) * 3) + 1);
						GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) * 3) + 1);
						SuperIndexLessFunction(SwapPair, BoolState);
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
						SuperIndexGreaterFunction(SwapPair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(
								GetEleOrder(GetEleOrder(*PageOrder, NLazyAddress / PageSize), (NLazyAddress % PageSize) * 3),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) * 3)
							);
							SwapElementFunction(
								GetEleOrder(GetEleOrder(*PageOrder, NLazyAddress / PageSize), ((NLazyAddress % PageSize) * 3) + 1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) * 3) + 1)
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

		ZeroElementFunction(EmptyElement, GetEleOrder(SwapPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(SwapPair, 1));
		ReleaseElementFunction(EmptyElement, SwapPair);
		ReleaseElementFunction(EmptyElement, BoolState);

		if (AscendingState && LazySize == 0 && Range.KeySpace != nullptr) {
			gCleanSortedSuperIndexSubEES.insert(Range.KeySpace);
		}
		return true;
	}

	Map SortSuperIndexSubEES(&NullElementSet, &SuperIndexSubEES, SortSuperIndexSubEESFunction);

	bool NewSuperIndexSubEESDefaultParameterFunction(Element& Domain, Element& Range)
	{
		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		GetUIntElement(midUIntElement) = 8;
		UIntNewElementOrderFunction(midUIntElement, Range);

		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Occupied));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Asc));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_ExpandPage));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_RetainPage));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_LazySize));

		GetBoolElement(GetEleOrder(Range, SEES_SI_Occupied)) = false;
		GetBoolElement(GetEleOrder(Range, SEES_SI_Asc)) = true;
		GetUIntElement(GetEleOrder(Range, SEES_SI_PageSize)) = 16;
		GetUIntElement(GetEleOrder(Range, SEES_SI_ExpandPage)) = 2;
		GetUIntElement(GetEleOrder(Range, SEES_SI_RetainPage)) = 3;
		GetUIntElement(GetEleOrder(Range, SEES_SI_End)) = 0;
		GetUIntElement(GetEleOrder(Range, SEES_SI_LazySize)) = 0;

		return true;
	}

	Map NewSuperIndexSubEESDefaultParameter(&NullElementSet, &NullElementSet, NewSuperIndexSubEESDefaultParameterFunction);

	bool NewSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		GetUIntElement(midUInt) = 3;
		UIntNewElementOrderFunction(midUInt, Range);

		GetEleOrder(Range, SEES_SI_SuperIndex) |= EmptyElement;

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Order));

		GetEleOrder(Range, SEES_SI_Parameter) &= Domain;
		{
			std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
			if (Range.KeySpace != nullptr) {
				gCleanSortedSuperIndexSubEES.insert(Range.KeySpace);
			}
		}

		return true;
	}

	Map NewSuperIndexSubEES(&ElementOrderSet, &NullElementSet, NewSuperIndexSubEESFunction);

	bool GetInformationSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), midAddress / PageSize), (midAddress % PageSize) * 3);
		return true;
	}

	Map GetInformationSuperIndexSubEES(&OrderedPairSet, &NullElementSet, GetInformationSuperIndexSubEESFunction);

	bool GetSuperIndexSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), midAddress / PageSize), ((midAddress % PageSize) * 3) + 1);
		return true;
	}

	Map GetSuperIndexSuperIndexSubEES(&OrderedPairSet, &NullElementSet, GetSuperIndexSuperIndexSubEESFunction);

	bool PutInformationSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (Range.KeySpace != nullptr) gCleanSortedSuperIndexSubEES.erase(Range.KeySpace);
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_SI_Order), midAddress / PageSize), (midAddress % PageSize) * 3) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutInformationSuperIndexSubEES(&OrderedPairSet, &SuperIndexSubEES, PutInformationSuperIndexSubEESFunction);

	bool PutSuperIndexSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));
		GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_SI_Order), midAddress / PageSize), ((midAddress % PageSize) * 3) + 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutSuperIndexSuperIndexSubEES(&OrderedPairSet, &SuperIndexSubEES, PutSuperIndexSuperIndexSubEESFunction);

	bool ReadInformationSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), midAddress / PageSize), (midAddress % PageSize) * 3);
		return true;
	}

	Map ReadInformationSuperIndexSubEES(&OrderedPairSet, &NullElementSet, ReadInformationSuperIndexSubEESFunction);

	bool ReadSuperIndexSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));

		Element* EleTest = &GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order);
		Element* EleTest2 = &GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), 0);

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), midAddress / PageSize), ((midAddress % PageSize) * 3) + 1);
		return true;
	}

	Map ReadSuperIndexSuperIndexSubEES(&OrderedPairSet, &NullElementSet, ReadSuperIndexSuperIndexSubEESFunction);

	bool GetOccupySuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));
		GetBoolElement(Range) = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SEES_SI_Order), midAddress / PageSize), (midAddress % PageSize) * 3 + 2));
		return true;
	}

	Map GetOccupySuperIndexSubEES(&OrderedPairSet, &BoolSet, GetOccupySuperIndexSubEESFunction);

	bool SetOccupySuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midAddress = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));
		if (PageSize == 0) return true;
		Element& PageOrder = GetEleOrder(Range, SEES_SI_Order);
		unsigned int PageIndex = midAddress / PageSize;
		unsigned int SlotIndex = (midAddress % PageSize) * 3 + 2;
		if (PageIndex >= GetEleOrderSize(PageOrder)) return true;
		Element& Page = GetEleOrder(PageOrder, PageIndex);
		if (SlotIndex >= GetEleOrderSize(Page) ||
			GetEleOrder(Page, SlotIndex).KeySpace == nullptr) return true;
		GetBoolElement(GetEleOrder(Page, SlotIndex)) =
			GetBoolElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map SetOccupySuperIndexSubEES(&OrderedPairSet, &SuperIndexSubEES, SetOccupySuperIndexSubEESFunction);

	bool LoginSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		bool BoolState;

		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);
		Element ElementPair;
		NewOrderedPairFunction(EmptyElement, ElementPair);

		SuperIndexToUIntFunction(GetEleOrder(Domain, 0), midUInt);
		if (GetUIntElement(midUInt) == IntentionalitySuperIndex::ISIOffset + 320) {
			midUInt |= midUInt;
		}

		GetEleOrder(ElementPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ElementPair, 1) |= Range;
		unsigned int LSIEESF_0 = __LINE__ + 1;
		try {
			SelectSuperIndexSubEESFunction(ElementPair, midUInt);
		}
		catch (Element& CallException) {
			try {
				BoolState = false;
				Element CalSIrder;
				Element midUIntElement;
				NewUIntElementFunction(EmptyElement, midUIntElement);
				GetUIntElement(midUIntElement) = 3;
				UIntNewElementOrderFunction(midUIntElement, CalSIrder);
				GetEleOrder(CalSIrder, 0) |= Element(ExceptionCode::CallException, nullptr);
				GetUIntElement(midUIntElement) = LSIEESF_0;
				GetEleOrder(CalSIrder, 1) &= midUIntElement;
				GetEleOrder(CalSIrder, 2) &= CallException;
				BoolState = true;
				throw CalSIrder;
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

		unsigned int PageOrderSize = GetEleOrder(Range, SEES_SI_Order).Size / sizeof(Element);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End)) % PageSize;
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End)) / PageSize;

		if (PageEnd == PageOrderSize && End == 0) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_ExpandPage));
			Element midEle;
			Element midUInt;
			NewUIntElementFunction(EmptyElement, midUInt);
			GetUIntElement(midUInt) = static_cast<unsigned long long>(PageEnd) + ExpandSize;
			UIntNewElementOrderFunction(midUInt, midEle);
			for (unsigned int midI = 0; midI < PageEnd; midI++) {
				GetEleOrder(midEle, midI) &= GetEleOrder(GetEleOrder(Range, SEES_SI_Order), midI);
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Order));
			GetUIntElement(midUInt) = PageSize * 3;
			for (unsigned int midI = 0; midI < ExpandSize; midI++) {
				UIntNewElementOrderFunction(midUInt, GetEleOrder(midEle, PageOrderSize + midI));
			}
			GetEleOrder(Range, SEES_SI_Order) &= midEle;
			PageOrderSize += ExpandSize;
		}

		unsigned int LSIEESF_1 = __LINE__ + 1;
		try {
			CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_SI_Order), PageEnd), End  * 3));
			CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_SI_Order), PageEnd), End  * 3 + 1));
			NewBoolElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_SI_Order), PageEnd), End  * 3 + 2));
		}
		catch (Element& ExceptionElement) {
			try {
				BoolState = false;
				Element CalSIrder;
				Element midUIntElement;
				NewUIntElementFunction(EmptyElement, midUIntElement);
				GetUIntElement(midUIntElement) = 3;
				UIntNewElementOrderFunction(midUIntElement, CalSIrder);
				GetEleOrder(CalSIrder, 0) |= Element(ExceptionCode::CallException, nullptr);
				GetUIntElement(midUIntElement) = LSIEESF_1;
				GetEleOrder(CalSIrder, 1) &= midUIntElement;
				GetEleOrder(CalSIrder, 2) &= ExceptionElement;
				BoolState = true;
				throw CalSIrder;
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

		unsigned int InsertedIdx = PageEnd * PageSize + End;
		unsigned int LazySize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_LazySize));
		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_Asc));

		End++;
		if (End == PageSize) {
			End = 0;
			PageEnd++;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End)) = PageEnd * PageSize + End;

		// Fast path: when prefix [0..InsertedIdx) is already clean & ascending, backward-insert
		// the single appended record in O(1) (for ascending input) / O(k) instead of O(N^2) bubble sort.
		if (AscendingState && LazySize == 0 && Range.KeySpace != nullptr &&
			(InsertedIdx == 0 || gCleanSortedSuperIndexSubEES.count(Range.KeySpace) != 0)) {
			Element& Pages = GetEleOrder(Range, SEES_SI_Order);
			Element BoolState2;
			NewBoolElementFunction(EmptyElement, BoolState2);
			unsigned int Cur = InsertedIdx;
			while (Cur > 0) {
				unsigned int Prev = Cur - 1;
				Element& PrevPage = GetEleOrder(Pages, Prev / PageSize);
				Element& CurPage = GetEleOrder(Pages, Cur / PageSize);
				unsigned int PrevBase = (Prev % PageSize) * 3;
				unsigned int CurBase = (Cur % PageSize) * 3;
				GetEleOrder(ElementPair, 0) |= GetEleOrder(PrevPage, PrevBase);
				GetEleOrder(ElementPair, 1) |= GetEleOrder(CurPage, CurBase);
				SuperIndexGreaterFunction(ElementPair, BoolState2);
				if (!GetBoolElement(BoolState2)) {
					break;
				}
				SwapElementFunction(GetEleOrder(PrevPage, PrevBase), GetEleOrder(CurPage, CurBase));
				SwapElementFunction(GetEleOrder(PrevPage, PrevBase + 1), GetEleOrder(CurPage, CurBase + 1));
				SwapElementFunction(GetEleOrder(PrevPage, PrevBase + 2), GetEleOrder(CurPage, CurBase + 2));
				Cur = Prev;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(ElementPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
			ReleaseElementFunction(EmptyElement, BoolState2);
			ReleaseElementFunction(EmptyElement, ElementPair);
			ReleaseElementFunction(EmptyElement, midUInt);
			gCleanSortedSuperIndexSubEES.insert(Range.KeySpace);
			return true;
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ElementPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
		ReleaseElementFunction(EmptyElement, ElementPair);
		ReleaseElementFunction(EmptyElement, midUInt);

		SortSuperIndexSubEESFunction(EmptyElement, Range);

		return true;
	}

	Map LoginSuperIndexSubEES(&OrderedPairSet, &SuperIndexSubEES, LoginSuperIndexSubEESFunction);

	bool LogoutSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (GetEleOrder(Domain, 1).KeySpace != nullptr) {
			gCleanSortedSuperIndexSubEES.erase(GetEleOrder(Domain, 1).KeySpace);
		}
		Element midUIntElement;
		Element midPairElement;
		Element midStreamElement;

		bool BoolState;
		unsigned int Address;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));

		NewUIntElementFunction(EmptyElement, midUIntElement);
		NewOrderedPairFunction(EmptyElement, midPairElement);

		try {
			SelectSuperIndexSubEESFunction(Domain, midUIntElement);

			if (GetUIntElement(midUIntElement) != UINT_MAX) {
				Address = GetUIntElement(midUIntElement);

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), Address / PageSize), (Address % PageSize) * 3));

				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), Address / PageSize), ((Address % PageSize) * 3) + 1),
					Range);

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Order), Address / PageSize), (Address % PageSize) * 3 + 2));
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

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_LazySize))++;

		return true;
	}

	Map LogoutSuperIndexSubEES(&OrderedPairSet, &NullElementSet, LogoutSuperIndexSubEESFunction);

	bool DefragmentSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (Range.KeySpace != nullptr) gCleanSortedSuperIndexSubEES.erase(Range.KeySpace);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));
		unsigned int PageOrderSize = GetEleOrder(Range, SEES_SI_Order).Size / sizeof(Element);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End));
		unsigned int OrderSize = End;

		Element* PageOrder;
		PageOrder = &GetEleOrder(Range, SEES_SI_Order);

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
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midAddressA1), midAddressA2 * 3), NullElementSet) &&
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

	Map DefragmentSuperIndexSubEES(&NullElementSet, &SuperIndexSubEES, DefragmentSuperIndexSubEESFunction);

	bool FirstEmptySuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_SI_Parameter), SEES_SI_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_SI_Parameter), SEES_SI_End));
		unsigned int Lazy = GetUIntElement(GetEleOrder(GetEleOrder(Domain, SEES_SI_Parameter), SEES_SI_LazySize));

		GetUIntElement(Range) =  End - Lazy;

		return true;
	}

	Map FirstEmptySuperIndexSubEES(&SuperIndexSubEES, &UIntSet, FirstEmptySuperIndexSubEESFunction);;

	bool NextAddressSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) + 1;
		return true;
	}

	Map NextAddressSuperIndexSubEES(&OrderedPairSet, &UIntSet, NextAddressSuperIndexSubEESFunction);

	bool RetainSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (Range.KeySpace != nullptr) gCleanSortedSuperIndexSubEES.erase(Range.KeySpace);
		unsigned int midI;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));
		unsigned int PageOrderSize = GetEleOrder(Range, SEES_SI_Order).Size / sizeof(Element);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End));
		unsigned int OrderSize =  End;
		unsigned int AimAddress = GetUIntElement(Domain);

		unsigned int RetainPage = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_RetainPage));
		unsigned int RetainPageSize = (AimAddress + RetainPage * PageSize - 1) / PageSize + 1;

		if (AimAddress > OrderSize) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		else {
			for (midI = OrderSize - 1; midI >= AimAddress && midI != UINT_MAX; midI--) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SEES_SI_Order), midI / PageSize), ((midI % PageSize) * 3) + 1));
			}
		}

		if (RetainPageSize < PageOrderSize) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = RetainPageSize;
			Element midEleOrder;
			UIntNewElementOrderFunction(UIntElement, midEleOrder);
			for (midI = 0; midI < RetainPageSize; midI++) {
				GetEleOrder(midEleOrder, midI) &= GetEleOrder(GetEleOrder(Range, SEES_SI_Order), midI);
			}
			for (midI; midI < PageOrderSize; midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_SI_Order), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Order));
			GetEleOrder(Range, SEES_SI_Order) &= midEleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End)) = AimAddress ;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_LazySize)) = 0;

		return true;
	}

	Map RetainSuperIndexSubEES(&UIntSet, &SuperIndexSubEES, RetainSuperIndexSubEESFunction);

	bool ReleaseSuperIndexSubEESFunction(Element& Domain, Element& Range)
	{
		{
			std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
			if (Range.KeySpace != nullptr) gCleanSortedSuperIndexSubEES.erase(Range.KeySpace);
		}
		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_PageSize));
		unsigned int OrderSize = GetEleOrder(Range, SEES_SI_Order).Size / sizeof(Element);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), SEES_SI_End));
		unsigned int midAddress1, midAddress2;

		Element* EleOrder = &GetEleOrder(Range, SEES_SI_Order);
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

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Order));

		for (midI = 0; midI < 5; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SEES_SI_Parameter), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_Parameter));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SEES_SI_SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSuperIndexSubEES(&NullElementSet, &SuperIndexSubEES, ReleaseSuperIndexSubEESFunction);

	bool SuperIndexSubEESOutTestFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SEES_SI_Parameter), SEES_SI_End));

		if (GetUIntElement(GetEleOrder(Domain, 0)) > End) {
			PageSize = GetUIntElement(GetEleOrder(Domain, 0));
		}

		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) >=  End;

		return true;
	}

	Map SuperIndexSubEESOutTest(&OrderedPairSet, &BoolSet, SuperIndexSubEESOutTestFunction);

	bool LoginSuperIndexSubEESMapSetFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = EES_Base_Struct::SubEESMapSize;
		UIntNewElementOrderFunction(UIntElement, Range);
		for (unsigned int midI = 0; midI < EES_Base_Struct::SubEESMapSize; midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}
		GetEleOrder(Range, EES_Base_Struct::SubEESLogin				).KeySpace = (char*)&LoginSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESSelect			).KeySpace = (char*)&SelectSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESLogout			).KeySpace = (char*)&LogoutSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESSort				).KeySpace = (char*)&SortSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESGetInf			).KeySpace = (char*)&GetInformationSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESGetSuperIndex		).KeySpace = (char*)&GetSuperIndexSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESPutInf			).KeySpace = (char*)&PutInformationSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESPutSuperIndex		).KeySpace = (char*)&PutSuperIndexSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESReadInf			).KeySpace = (char*)&ReadInformationSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESReadSuperIndex	).KeySpace = (char*)&ReadSuperIndexSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::NewSubEESAddress		).KeySpace = (char*)&NewUIntElement;
		GetEleOrder(Range, EES_Base_Struct::FirstSubEESAddress		).KeySpace = (char*)&UIntZero;
		GetEleOrder(Range, EES_Base_Struct::ReleaseSubEESAddress	).KeySpace = (char*)&ReleaseElement;
		GetEleOrder(Range, EES_Base_Struct::FESubEESAddress			).KeySpace = (char*)&FirstEmptySuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::NextSubEESAddress		).KeySpace = (char*)&NextAddressSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESRetain			).KeySpace = (char*)&RetainSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESDefragment		).KeySpace = (char*)&DefragmentSuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESOutTest			).KeySpace = (char*)&SuperIndexSubEESOutTest;
		GetEleOrder(Range, EES_Base_Struct::SubEESGetOccupy			).KeySpace = (char*)&GetOccupySuperIndexSubEES;
		GetEleOrder(Range, EES_Base_Struct::SubEESPutOccupy			).KeySpace = (char*)&SetOccupySuperIndexSubEES;

		return true;
	}

	Map LoginSuperIndexSubEESMapSet(&NullElementSet, &NullElementSet, LoginSuperIndexSubEESMapSetFunction);

	namespace Code_Test {
		bool SuperIndexSubEESMainTestFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element SubEESParameter;
			NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubEESParameter);

			Element SuperIndexSubEES;
			NewSuperIndexSubEESFunction(SubEESParameter, SuperIndexSubEES);

			Element InformationSuperIndex;
			Element SISSuperIndex;

			unsigned int midI;

			for (midI = 0; midI < 2000; midI++) {
				GetUIntElement(UIntElement) = midI + IntentionalitySuperIndex::ISIOffset;
				UIntToSuperIndexFunction(UIntElement, InformationSuperIndex);
				UIntToSuperIndexFunction(UIntElement, SISSuperIndex);

				GetEleOrder(ParaOrder, 0) |= InformationSuperIndex;
				GetEleOrder(ParaOrder, 1) |= SISSuperIndex;

				LoginSuperIndexSubEESFunction(ParaOrder, SuperIndexSubEES);

				SortSuperIndexSubEESFunction(EmptyElement, SuperIndexSubEES);

				ReleaseElementFunction(EmptyElement, InformationSuperIndex);
				ReleaseElementFunction(EmptyElement, SISSuperIndex);
			}

			UIntElement |= UIntElement;

			for (midI = 0; midI < 200; midI++) {
				GetUIntElement(UIntElement) = midI * 10 + IntentionalitySuperIndex::ISIOffset;
				UIntToSuperIndexFunction(UIntElement, InformationSuperIndex);

				GetEleOrder(ParaOrder, 0) |= InformationSuperIndex;
				GetEleOrder(ParaOrder, 1) |= SuperIndexSubEES;

				LogoutSuperIndexSubEESFunction(ParaOrder, SISSuperIndex);

				ReleaseElementFunction(EmptyElement, InformationSuperIndex);
				ReleaseElementFunction(EmptyElement, SISSuperIndex);
			}

			UIntElement |= UIntElement;

			for (midI = 0; midI < 2000; midI++) {
				GetUIntElement(UIntElement) = midI * 10 + IntentionalitySuperIndex::ISIOffset;
				UIntToSuperIndexFunction(UIntElement, InformationSuperIndex);
				UIntToSuperIndexFunction(UIntElement, SISSuperIndex);

				GetEleOrder(ParaOrder, 0) |= InformationSuperIndex;
				GetEleOrder(ParaOrder, 1) |= SISSuperIndex;

				LoginSuperIndexSubEESFunction(ParaOrder, SuperIndexSubEES);

				SortSuperIndexSubEESFunction(EmptyElement, SuperIndexSubEES);

				ReleaseElementFunction(EmptyElement, InformationSuperIndex);
				ReleaseElementFunction(EmptyElement, SISSuperIndex);
			}

			ReleaseSuperIndexSubEESFunction(EmptyElement, SuperIndexSubEES);

			return false;
		}

		Map SuperIndexSubEESMainTest(&NullElementSet, &NullElementSet, SuperIndexSubEESMainTestFunction);
	}
}