#include"SubEES_LexOrder.h"

namespace Q_A {
	Element LexOrderEES;

	bool LexOrderEESSelectFunction(Element& Domain, Element& Range)
	{
		unsigned int Start = 0, End = GetEleOrder(GetEleOrder(Domain, 1), 1).Size / sizeof(Element) / 2;
		unsigned int midValue1, midValue2;
		unsigned int midI;

		if (End == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		End -= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), End << 1));

		Element EqualPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element EmptyPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		bool AscendingState = GetBoolElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 2), 1));
		Element* EleTest1;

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
			if (Start >= End) {
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
			midValue1 = midValue2 = Start + (End - Start) / 2;
			GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midValue1 << 1);
			EleTest1 = &GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midValue1 << 1);
			ElementEqualFunction(EmptyPair, BoolState);
			if (GetBoolElement(BoolState)) {
				for (midI = midValue1 - 1; midI != UINT_MAX; midI--) {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midI << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midValue1 = midI;
						break;
					}
				}
				if (midI >= Start && midI != UINT_MAX) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midValue1 << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = midValue1;
						return true;
					}
					StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
					if (!(GetBoolElement(BoolState) ^ AscendingState)) {
						End = midValue1;
						continue;
					}
				}
				for (midI = midValue2 + 1; midI < End; midI++) {
					GetEleOrder(EmptyPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midI << 1);
					ElementEqualFunction(EmptyPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midValue2 = midI;
						break;
					}
				}
				if (midI < End) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), midValue2 << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = midValue2;
						return true;
					}
					StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
					if (!(GetBoolElement(BoolState) ^ AscendingState)) {
						GetUIntElement(Range) = UINT_MAX;
						return true;
					}
					else {
						Start = midValue2;
						continue;
					}
				}
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
			else {
				GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1) ,1), midValue1 << 1);
				ElementEqualFunction(EqualPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetUIntElement(Range) = midValue1;
					return true;
				}
				StreamLexicographicalOrderBeforeFunction(EqualPair, BoolState);
				if (!(GetBoolElement(BoolState) ^ AscendingState)) {
					End = midValue1;
				}
				else {
					Start = midValue1 + 1;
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
		unsigned int OrderLength = Range.Size / sizeof(Element) / 2;

		bool AscendingState = GetBoolElement(GetEleOrder(Range, 2), 1);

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
						if (!(GetBoolElement(BoolState) ^ AscendingState)) {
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
		GetUIntElement(GetEleOrder(Range, 4)) = 2;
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
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), GetUIntElement(GetEleOrder(Domain, 0)) << 1);
		return true;
	}

	Map GetInformationLexOrderEES(&OrderedPairSet, &NullElementSet, GetInformationLexOrderEESFunction);

	bool GetSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 1), (GetUIntElement(GetEleOrder(Domain, 0)) << 1) | 1);
		return true;
	}

	Map GetSuperIndexLexOrderEES(&OrderedPairSet, &NullElementSet, GetSuperIndexLexOrderEESFunction);

	bool PutInformationLexOrderEESFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 1), GetUIntElement(GetEleOrder(Domain, 0)) << 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutInformationLexOrderEES(&OrderedPairSet, &SubElementEnvironmentSearcherSet, PutInformationLexOrderEESFunction);

	bool PutSuperIndexLexOrderEESFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 1), (GetUIntElement(GetEleOrder(Domain, 0)) << 1) | 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutSuperIndexLexOrderEES(&OrderedPairSet, &SubElementEnvironmentSearcherSet, PutSuperIndexLexOrderEESFunction);
}