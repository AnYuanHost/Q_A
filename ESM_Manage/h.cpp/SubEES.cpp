#include"SubEES.h"

namespace Q_A {
	bool LexOrderEESSelectFunction(Element& Domain, Element& Range)
	{
		unsigned int Start = 0, End = GetEleOrder(Domain, 1).Size / sizeof(Element) / 2;
		unsigned int midValue1, midValue2;
		unsigned int midI;

		if (End == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		End -= GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), End << 1));

		Element EqualPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element EmptyPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		Element* EleTest1;

		if (EqualPair.KeySpace == nullptr ||
			EmptyPair.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(EmptyPair, 0) |= EmptyElement;

		while (1) {
			if (Start >= End) {
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
			midValue1 = midValue2 = Start + (End - Start) / 2;
			GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midValue1 << 1);
			EleTest1 = &GetEleOrder(GetEleOrder(Domain, 1), midValue1 << 1);
			ElementEqualFunction(EmptyPair, BoolState);
			if (GetBoolElement(BoolState)) {
				for (midI = midValue1 - 1; midI != UINT_MAX; midI--) {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midI << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midValue1 = midI;
						break;
					}
				}
				if (midI >= Start && midI != UINT_MAX) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midValue1 << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = midValue1;
						return true;
					}
					StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						End = midValue1;
						continue;
					}
					else {
						GetUIntElement(Range) = UINT_MAX;
						return true;
					}
				}
				for (midI = midValue2 + 1; midI < End; midI++) {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midI << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midValue2 = midI;
						break;
					}
				}
				if (midI < End) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midValue2 << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = midValue2;
						return true;
					}
					StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = UINT_MAX;
						return true;
					}
					else {
						Start = midValue2;
					}
				}
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
			else {
				GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midValue1 << 1);
				ElementEqualFunction(EqualPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetUIntElement(Range) = midValue1;
					return true;
				}
				StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
				if (GetBoolElement(BoolState)) {
					End = midValue1;
					continue;
				}
				else {
					Start = midValue1 + 1;
					continue;
				}
			}
		}
		
		return true;
	}

	Map LexOrderEESSelect(&OrderedPairSet, &UIntSet, LexOrderEESSelectFunction);

	bool LexOrderEESSortFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int OrderLength = Range.Size / sizeof(Element) / 2;

		bool SwapState = false;

		Element SwapPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element EmptyPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);

#ifdef _DEBUG
		Element* EleTest1, *EleTest2;
		Element* EleOrderTest;
#endif

		if (SwapPair.KeySpace == nullptr ||
			EmptyPair.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(EmptyPair, 0) |= EmptyElement;
		
		for (midI = OrderLength; midI > 0; midI--) {
			SwapState = true;

#ifdef _DEBUG
			EleOrderTest = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(EE_OrderTreeRoot, 3), 1), 0), 1), 0);
#endif

			for (midJ = 1; midJ < midI; midJ++) {
				GetEleOrder(EmptyPair, 1) |= GetEleOrder(Range, (midJ - 1) << 1);
				ElementEqualFunction(EmptyPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(Range, midJ << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetEleOrder(SwapPair, 0) |= GetEleOrder(Range, ((midJ - 1) << 1) + 1);
						GetEleOrder(SwapPair, 1) |= GetEleOrder(Range, (midJ << 1) + 1);
						SuperIndexLessFunction(SwapPair, BoolState);
						if (!GetBoolElement(BoolState)) {
							SwapElementFunction(GetEleOrder(Range, (midJ - 1) << 1),
								GetEleOrder(Range, midJ << 1));
							SwapElementFunction(GetEleOrder(Range, ((midJ - 1) << 1) + 1),
								GetEleOrder(Range, (midJ << 1) + 1));
							SwapState = false;
						}
					}
					else {
						SwapElementFunction(GetEleOrder(Range, (midJ - 1) << 1),
							GetEleOrder(Range, midJ << 1));
						SwapElementFunction(GetEleOrder(Range, ((midJ - 1) << 1) + 1),
							GetEleOrder(Range, (midJ << 1) + 1));
						SwapState = false;
					}
				}
				else {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(Range, midJ << 1);
					ElementEqualFunction(EmptyPair,BoolState);
					if (!GetBoolElement(BoolState)) {
						GetEleOrder(SwapPair, 0) |= GetEleOrder(Range, midJ << 1);
						GetEleOrder(SwapPair, 1) |= GetEleOrder(Range, (midJ - 1) << 1);

#ifdef _DEBUG
						EleTest1 = &GetEleOrder(Range, (midJ - 1) << 1);
						EleTest2 = &GetEleOrder(Range, midJ << 1);
#endif
						StreamLexicographicalOrderBeforeFunction(SwapPair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(GetEleOrder(Range, (midJ - 1) << 1),
								GetEleOrder(Range, midJ << 1));
							SwapElementFunction(GetEleOrder(Range, ((midJ - 1) << 1) + 1),
								GetEleOrder(Range, ((midJ << 1) + 1)));
							SwapState = false;
						}
					}
				}
			}
			if (SwapState) {
				return true;
			}
		}

		return true;
	}

	Map LexOrderEESSort(&NullElementSet, &ElementOrderSet, LexOrderEESSortFunction);

	bool NewLexOrderEESFunction(Element& Domain, Element& Range)
	{
		LexOrderEES.Size = sizeof(Element) * 2;
		LexOrderEES.KeySpace = new char[LexOrderEES.Size];
		if (LexOrderEES.KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(LexOrderEES, 0).Size = 18;
		GetEleOrder(LexOrderEES, 0).KeySpace = new char[18];
		if (GetEleOrder(LexOrderEES,0).KeySpace == nullptr) {
			return false;
		}
		strcpy_s(GetEleOrder(LexOrderEES, 0).KeySpace, 18, "LexOrderEESSelect");
		GetEleOrder(LexOrderEES, 1).Size = 16;
		GetEleOrder(LexOrderEES, 1).KeySpace = new char[16];
		if (GetEleOrder(LexOrderEES, 1).KeySpace == nullptr) {
			return false;
		}
		strcpy_s(GetEleOrder(LexOrderEES, 1).KeySpace, 16, "LexOrderEESSort");
		return false;
	}

	Map NewLexOrderEES(&NullElementSet, &NullElementSet, NewLexOrderEESFunction);

	Element LexOrderEES;
}