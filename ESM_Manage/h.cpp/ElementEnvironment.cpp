#include"ElementEnvironment.h"

namespace Q_A {
	Element EE_OrderTreeRoot(0, nullptr);

	bool ElementEnvironmentNodeTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (Ele.Size / sizeof(Element) == 4) {
				if (ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
					(	NullElementSetTest(GetEleOrder(Ele, 2), NullElementSet) ||
						ElementEnvironmentNodeTest(GetEleOrder(Ele, 2), ElementEnvironmentNode)) &&
					ElementEnvironmentSearcherSetTest(GetEleOrder(Ele,3),ElementEnvironmentSearcherSet)) {
					unsigned int OrderLength;
					OrderLength = GetEleOrder(Ele, 1).Size / sizeof(Element);
					if (OrderLength == 0) {
						return false;
					}
					for (unsigned int midI = 0; midI < OrderLength; midI++) {
						if (!ElementEnvironmentNodeTest(GetEleOrder(GetEleOrder(Ele, 1), midI), ElementEnvironmentNode)) {
							return false;
						}
					}
					if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, 1), OrderLength), UIntSet)) {
						return false;
					}
					return true;
				}
			}
		}
		return false;
	}

	Set ElementEnvironmentNode(EmptyElement, ElementEnvironmentNodeTest);

	bool EEOrderTreeRootInitializeFunction(Element& Domain, Element& Range)
	{
		return NewElementEnvironmentNodeFunction(EmptyElement, EE_OrderTreeRoot);
	}

	Map EEOrderTreeRootInitialize(&NullElementSet, &NullElementSet, EEOrderTreeRootInitializeFunction);

	bool NewElementEnvironmentNodeFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 4;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(Range, 0).Size = sizeof(Element);
		GetEleOrder(Range, 0).KeySpace = new char[sizeof(Element)];
		if (GetEleOrder(Range, 0).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(GetEleOrder(Range, 0), 0).Size = sizeof(unsigned int);
		GetEleOrder(GetEleOrder(Range, 0), 0).KeySpace = new char[sizeof(unsigned int)];
		if (GetEleOrder(GetEleOrder(Range, 0), 0).KeySpace == nullptr) {
			return false;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, 0), 0)) = 0;
		GetEleOrder(Range, 1).Size = 0;
		GetEleOrder(Range, 1).KeySpace = nullptr;
		GetEleOrder(Range, 2).Size = 0;
		GetEleOrder(Range, 2).KeySpace = nullptr;
		if (!NewElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Range, 3))) {
			return false;
		}

		return true;
	}

	Map NewElementEnvironmentNode(&NullElementSet, &NullElementSet, NewElementEnvironmentNodeFunction);

	bool AddSubEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int SubLength = GetEleOrder(Range, 1).Size / sizeof(Element);
		if (SubLength % EnvironmentSubEnvironmentStep == 0) {
			Element* midElement1 = (Element*) new char[sizeof(Element) * (SubLength + EnvironmentSubEnvironmentStep)];
			Element* midElement2 = (Element*)GetEleOrder(Range, 1).KeySpace;
			for (unsigned int midI = 0; midI < SubLength; midI++) {
				midElement1[midI] |= midElement2[midI];
			}
			delete[] midElement2;
			GetEleOrder(Range, 1).KeySpace = (char*)midElement1;
		}
		GetEleOrder(Range, 1).Size += sizeof(Element);
		GetEleOrder(GetEleOrder(Range, 1), SubLength) &= Domain;
		return true;
	}

	Map AddSubEnvironment(&ElementEnvironmentNode, &ElementEnvironmentNode, AddSubEnvironmentFunction);

	bool AddSubEnvironmentToRootFunction(Element& Domain, Element& Range)
	{
		return AddSubEnvironmentFunction(Domain, EE_OrderTreeRoot);
	}

	Map AddSubEnvrionmentToRoot(&ElementEnvironmentNode, &NullElementSet, AddSubEnvironmentToRootFunction);

	bool SubElementEnvironmentSearcherSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (Ele.Size / sizeof(Element) == 3) {
				if (ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, 2), ElementOrderSet)) {
					if (GetEleOrder(Ele, 1).Size % (sizeof(Element) * 2) == sizeof(Element)) {
						unsigned int OrderLength = GetEleOrder(Ele, 2).Size / sizeof(Element);
						for (unsigned int midI = 0; midI < OrderLength; midI++) {
							if (!ActiveMapSetTest(GetEleOrder(GetEleOrder(Ele, 2), midI), ActiveMapSet)) {
								return false;
							}
						}
						return true;
					}
				}
			}
			return true;
		}
		return false;
	}

	Set SubElementEnvironmentSearcherSet(EmptyElement, SubElementEnvironmentSearcherSetTest);

	bool ElementEnvironmentSearcherSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet)) {
				unsigned int OrderLength = GetEleOrder(Ele, 1).Size / sizeof(Element);
				for (unsigned int midI = 0; midI < OrderLength; midI++) {
					if (!SubElementEnvironmentSearcherSetTest(GetEleOrder(GetEleOrder(Ele, 1), midI), SubElementEnvironmentSearcherSet)) {
						return false;
					}
				}
				return true;
			}
		}
		return false;
	}

	Set ElementEnvironmentSearcherSet(EmptyElement, ElementEnvironmentSearcherSetTest);

	bool NewElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 2;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(Range, 0).Size = sizeof(Element);
		GetEleOrder(Range, 0).KeySpace = new char[sizeof(Element)];
		if (GetEleOrder(Range, 0).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(GetEleOrder(Range, 0), 0).Size = sizeof(unsigned int);
		GetEleOrder(GetEleOrder(Range, 0), 0).KeySpace = new char[sizeof(unsigned int)];
		if (GetEleOrder(GetEleOrder(Range, 0), 0).KeySpace == nullptr) {
			return false;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, 0), 0)) = 0;
		GetEleOrder(Range, 1).Size = 0;
		GetEleOrder(Range, 1).KeySpace = nullptr;
		return true;
	}

	Map NewElementEnvironmentSearcher(&NullElementSet, &NullElementSet, NewElementEnvironmentSearcherFunction);

	bool NewSubElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		CopyElementFunction(Domain, GetEleOrder(Range, 0));
		GetEleOrder(Range, 1).Size = sizeof(Element);
		GetEleOrder(Range, 1).KeySpace = new char[sizeof(Element)];
		if (GetEleOrder(Range, 1).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(GetEleOrder(Range, 1), 0).Size = sizeof(unsigned int);
		GetEleOrder(GetEleOrder(Range, 1), 0).KeySpace = new char[sizeof(unsigned int)];
		if(GetEleOrder(GetEleOrder(Range,1),0).KeySpace == nullptr){
			return false;
		}
		GetUIntElement(GetEleOrder(GetEleOrder(Range, 1), 0)) = 0;

		unsigned int midI, OperationNumber;
		Element midEle;
		Element Name;
		Element SuperIndex;
		Element MapElement;

		SuperIndexToElementRQFunction(GetEleOrder(Range, 0), midEle);
		
		OperationNumber = GetEleOrder(midEle, 0).Size / sizeof(Element);

		GetEleOrder(Range, 2).Size = sizeof(Element) * OperationNumber;
		GetEleOrder(Range, 2).KeySpace = new char[GetEleOrder(Range, 2).Size];
		if (GetEleOrder(Range, 2).KeySpace == nullptr) {
			return false;
		}
		
		for (midI = 0; midI < OperationNumber; midI++) {
			GetEleOrder(GetEleOrder(Range, 2), midI).Size = sizeof(Element) * 3;
			GetEleOrder(GetEleOrder(Range, 2), midI).KeySpace = new char[sizeof(Element) * 3];
			if (GetEleOrder(GetEleOrder(Range, 2), midI).KeySpace == nullptr) {
				return false;
			}
			Name |= GetEleOrder(GetEleOrder(midEle, 0), midI);

			ElementNameToSuperIndexRQFunction(Name, SuperIndex);
			SuperIndexToElementRQFunction(SuperIndex, MapElement);

			GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), midI), 0) |= EmptyElement;
			GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), midI), 1) |= EmptyElement;
			GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), midI), 2) |= MapElement;

			ReleaseElementFunction(EmptyElement, SuperIndex);
		}

		midEle |= EmptyElement;
		Name |= EmptyElement;
		MapElement |= EmptyElement;

		return true;
	}

	Map NewSubElementEnvironmentSearcher(&SuperIndexSet, &NullElementSet, NewSubElementEnvironmentSearcherFunction);

	bool SubElementEnvironmentSearcherToWholeFunction(Element& Domain, Element& Range)
	{
		return PushElementOrderFunction(Domain, GetEleOrder(GetEleOrder(Range, 3),1));
	}

	Map SubElementEnvironmentSearcherToWhole(&SubElementEnvironmentSearcherSet, &ElementEnvironmentSearcherSet, SubElementEnvironmentSearcherToWholeFunction);

	bool DeleteSubEESFromEESFunction(Element& Domain, Element& Range)
	{
		unsigned int EESearcherNumber = GetEleOrder(Range, 1).Size / sizeof(Element);
		Element DeleteElement;
		Element IndexPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		GetEleOrder(IndexPair, 0) |= Domain;
		unsigned int midI;
		for (midI = 0; midI < EESearcherNumber; midI++) {
			GetEleOrder(IndexPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), midI), 0);
			ElementEqualFunction(IndexPair, BoolState);
			if (GetBoolElement(BoolState)) {
				break;
			}
		}
		if (midI == EESearcherNumber) {
			return true;
		}
		GetEleOrder(IndexPair, 0).Size = sizeof(unsigned int);
		GetEleOrder(IndexPair, 0).KeySpace = new char[sizeof(unsigned int)];
		GetUIntElement(GetEleOrder(IndexPair, 0)) = midI;
		GetEleOrder(IndexPair, 1) &= GetEleOrder(Range, 1);
		if (!RandomPopElementOrderFunction(IndexPair, DeleteElement)) {
			return false;
		}
		GetEleOrder(Range, 1) &= GetEleOrder(IndexPair, 1);

		ReleaseElementFunction(EmptyElement, GetEleOrder(IndexPair, 0));

		return true;
	}

	Map DeleteSubEESFromEES(&SuperIndexSet, &ElementEnvironmentSearcherSet, DeleteSubEESFromEESFunction);

	bool DeleteSubEENodeFromEENodeFunction(Element& Domain, Element& Range)
	{
		unsigned int SubEENodeLength = GetEleOrder(Range, 2).Size / sizeof(Element);
		unsigned int midI;

		Element EqualPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);

		if (EqualPair.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(EqualPair, 0) |= Domain;

		for (midI = 0; midI < SubEENodeLength; midI++) {
			GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(Range, 2), midI);
			ElementEqualFunction(EqualPair, BoolState);
			if (GetBoolElement(BoolState)) {
				GetUIntElement(UIntElement) = midI;
				break;
			}
		}
		if (midI == SubEENodeLength) {
			return true;
		}
		RandomPopElementOrderFunction(UIntElement, GetEleOrder(Range, 2));
		return true;
	}

	Map DeleteSubEENodeFromEENode(&ElementEnvironmentNode, &ElementEnvironmentNode, DeleteSubEENodeFromEENodeFunction);

	bool SelectElementIndexInSubElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int EleOrderLength = 0;
		unsigned int EleOrderStep = 0;
		unsigned int EleOrderShift = 0;

		Element SuperIndexPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		if (SuperIndexPair.KeySpace == nullptr) {
			return false;
		}

		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		if (BoolState.KeySpace == nullptr) {
			return false;
		}

		unsigned int midI;

		Element* midEES;
		midEES = &GetEleOrder(GetEleOrder(Domain, 0), 3);

		Element StreamPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		if (StreamPair.KeySpace == nullptr) {
			return false;
		}

		Element UIntIndex(sizeof(Element), new char[sizeof(Element)]);
		if (UIntIndex.KeySpace == nullptr) {
			return false;
		}

		EleOrderLength = GetEleOrder(*midEES, 1).Size / sizeof(Element);
		EleOrderStep = 1;
		GetEleOrder(SuperIndexPair, 0) |= GetEleOrder(Domain, 1);

		for (midI = EleOrderShift; midI < EleOrderLength; midI += EleOrderStep) {
			GetEleOrder(SuperIndexPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(*midEES, 1), midI), 0);
			ElementEqualFunction(SuperIndexPair, BoolState);
			if (GetBoolElement(BoolState) == true) {
				GetEleOrder(StreamPair, 0) |= GetEleOrder(Domain, 2);
				GetEleOrder(StreamPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(*midEES, 1), midI), 1);
#ifdef _DEBUG
				Element* EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(*midEES, 1), midI), 1);
#endif
				Element* SelectMap;
				SelectMap = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(*midEES, 1), midI), 2), 0);

				GetEleOrder(*SelectMap, 0) &= StreamPair;
				GetEleOrder(*SelectMap, 1) &= UIntIndex;

				if (!ActiveMapExecuteFunction(EmptyElement, *SelectMap)) {
					ZeroElementFunction(EmptyElement, *midEES);
					return false;
				}

				StreamPair &= GetEleOrder(*SelectMap, 0);
				UIntIndex &= GetEleOrder(*SelectMap, 1);

				GetUIntElement(Range) = GetUIntElement(UIntIndex);

				ReleaseElementFunction(EmptyElement, SuperIndexPair);

				return true;
			}
		}
		GetUIntElement(Range) = UINT_MAX;
		return true;
	}

	Map SelectElementIndexInSubElementEnvironment(&ElementOrderSet, &UIntSet, SelectElementIndexInSubElementEnvironmentFunction);

	bool SelectElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midValue1, midValue2, Start, End;

		Element* EO = &GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 3), 0);

		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		Element EqualPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element SuperIndexPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);

#ifdef _DEBUG
		Element* EleTest1 = &GetEleOrder(Domain, 1);
		Element* EleTest2;
#endif

		if (BoolState.KeySpace == nullptr ||
			EqualPair.KeySpace == nullptr ||
			SuperIndexPair.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(EqualPair, 0) |= EmptyElement;

		GetEleOrder(SuperIndexPair, 0) |= GetEleOrder(Domain, 1);

		Start = 0;
		End = EO->Size / sizeof(Element) / 2;
		End = End - GetUIntElement(GetEleOrder(*EO, End << 1));

		midValue1 = midValue2 = End / 2;
		
		while (1) {
			if (Start >= End) {
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}

			midValue1 = midValue2 = Start + (End - Start) / 2;

#ifdef _DEBUG
			EleTest1 = &GetEleOrder(*EO, midValue1 << 1);
#endif

			GetEleOrder(EqualPair, 1) |= GetEleOrder(*EO, midValue1 << 1);
			ElementEqualFunction(EqualPair, BoolState);
			if (GetBoolElement(BoolState)) {
				for (midI = midValue1; midI >= Start && midI != UINT_MAX; midI--) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(*EO, midI << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midValue1 = midI;
						break;
					}
				}
				if (midI >= Start && midI != UINT_MAX) {
					GetEleOrder(SuperIndexPair, 1) |= GetEleOrder(*EO, midI * 2);
					ElementEqualFunction(SuperIndexPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = GetUIntElement(GetEleOrder(*EO,(static_cast<int64_t>(midI) << 1) + 1));
						return true;
					}
					SuperIndexLessFunction(SuperIndexPair, BoolState);
					if (GetBoolElement(BoolState)) {
						End = midI;
						if (End == Start + 1) {
							GetEleOrder(SuperIndexPair, 1) |= GetEleOrder(*EO, Start * 2);
							ElementEqualFunction(SuperIndexPair, BoolState);
							if (GetBoolElement(BoolState)) {
								GetUIntElement(Range) = GetUIntElement(GetEleOrder(*EO, (Start << static_cast<int64_t>(1)) + 1));
							}
							else {
								GetUIntElement(Range) = UINT_MAX;
							}
							return true;
						}
						if (End <= Start) {
							GetUIntElement(Range) = UINT_MAX;
							return true;
						}
						midValue1 = midValue2 = Start + (End - Start) / 2;
						continue;
					}
				}
				for (midI = midValue2; midI < End; midI++) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(*EO, midI << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						midValue2 = midI;
						break;
					}
				}
				if (midI < End) {
					GetEleOrder(SuperIndexPair, 1) |= GetEleOrder(*EO, midI << 1);
					ElementEqualFunction(SuperIndexPair, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = GetUIntElement(GetEleOrder(*EO, (static_cast<int64_t>(midI) << 1) + 1));
						return true;
					}

#ifdef _DEBUG
					EleTest1 = &GetEleOrder(SuperIndexPair, 0);
					EleTest2 = &GetEleOrder(SuperIndexPair, 1);
#endif

					SuperIndexLessFunction(SuperIndexPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						Start = midI + 1;
						continue;
					}
				}
			}
			else {
				GetEleOrder(SuperIndexPair, 1) |= GetEleOrder(*EO, midValue1 * 2);

#ifdef _DEBUG
				EleTest1 = &GetEleOrder(SuperIndexPair, 0);
				EleTest2 = &GetEleOrder(SuperIndexPair, 1);
#endif

				ElementEqualFunction(SuperIndexPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetUIntElement(Range) = GetUIntElement(GetEleOrder(*EO, (midValue1 << static_cast<int64_t>(1)) + 1));
					return true;
				}
				SuperIndexGreaterFunction(SuperIndexPair, BoolState);
				if (GetBoolElement(BoolState)) {
					Start = midValue1 + 1;
				}
				else {
					End = midValue1;
				}
			}
		}
		return false;
	}

	Map SelectElementIndexInElementEnvironment(&ElementOrderSet, &UIntSet, SelectElementIndexInElementEnvironmentFunction);

	bool LoginElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, OrderLength, StreamLength, LazyStreamLength;
		unsigned int SuperIndexLength, LazySuperIndexLength;
		unsigned int SubEESIndex, MinSubEESIndex = UINT_MAX;

		Element ExistParameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
		Element OrderPairElement(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);

		Element SuperIndexElement;

		Element* SubEESOrder = &(GetEleOrder(GetEleOrder(Range, 3), 1));
		Element* EESOrder = &GetEleOrder(GetEleOrder(Range, 3), 0);
		
		if (ExistParameter.KeySpace == nullptr ||
			OrderPairElement.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(ExistParameter, 0) |= Range;
		GetEleOrder(ExistParameter, 1) |= GetEleOrder(Domain, 0);
		GetEleOrder(ExistParameter, 2) |= GetEleOrder(Domain, 1);
		if (!SelectElementIndexInSubElementEnvironmentFunction(ExistParameter, UIntElement)) {
			return false;
		}
		if (GetUIntElement(UIntElement) != UINT_MAX) {		//Element Exist
			return true;
		}

		OrderLength = GetEleOrder(GetEleOrder(Range, 3), 1).Size / sizeof(Element);

		GetEleOrder(OrderPairElement, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < OrderLength; midI++) {
			GetEleOrder(OrderPairElement, 1) |= GetEleOrder(GetEleOrder(*SubEESOrder, midI), 0);
			ElementEqualFunction(OrderPairElement, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}
		if (midI == OrderLength) {
			return true;
		}

		for (midI = 0; midI < OrderLength; midI++) {
			StreamLength = GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1).Size / sizeof(Element) / 2;
			LazyStreamLength = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), StreamLength * 2));
			if (LazyStreamLength != 0) {
				GetEleOrder(OrderPairElement, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), (StreamLength - LazyStreamLength - 1) * 2);
				MinSubEESIndex = midI;
				midI++;
				break;
			}

		}
		for (; midI < OrderLength; midI++) {
			StreamLength = GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1).Size / sizeof(Element) / 2;
			LazyStreamLength = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), StreamLength * 2));
			if (LazyStreamLength != 0) {
				GetEleOrder(OrderPairElement, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), (StreamLength - LazyStreamLength - 1) * 2);
				SuperIndexGreaterFunction(OrderPairElement, BoolState);
				if (GetBoolElement(BoolState)) {
					GetEleOrder(OrderPairElement, 0) |= GetEleOrder(OrderPairElement, 1);
					MinSubEESIndex = midI;
				}
				break;
			}
		}

		StreamLength = GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1).Size / sizeof(Element) / 2;
		LazyStreamLength = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), StreamLength * 2));
		SuperIndexLength = (*EESOrder).Size / sizeof(Element) / 2;
		LazySuperIndexLength = GetUIntElement(GetEleOrder(*EESOrder, SuperIndexLength * 2));

		if (LazyStreamLength == 0) {
			char* midEleOrder = new char[sizeof(Element) * (((StreamLength + SubEnvironmentSearchStep) << 1) + 1)];
			if (midEleOrder == nullptr) {
				return false;
			}
			Element* midElementOrder = (Element*)midEleOrder;

			for (midI = 0; midI < StreamLength; midI++) {
				midElementOrder[midI << 1] |= GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), midI * 2);
				midElementOrder[(midI << 1) + 1] |= GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), (static_cast<int64_t>(midI) << 1) + 1);
			}
			StreamLength += SubEnvironmentSearchStep;
			LazyStreamLength = SubEnvironmentSearchStep;
			GetUIntElement(UIntElement) = SuperIndexLength - LazySuperIndexLength;
			for (; midI < StreamLength; midI++) {
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
				midElementOrder[midI << 1] |= EmptyElement;
				midElementOrder[(midI << 1) + 1] &= SuperIndexElement;
				GetUIntElement(UIntElement)++;
			}
			midElementOrder[StreamLength << 1] &= GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), (StreamLength - LazyStreamLength) << 1);
			GetUIntElement(midElementOrder[StreamLength << 1]) = SubEnvironmentSearchStep;

			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1));
			GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1).Size = sizeof(Element) * ((StreamLength << 1) + 1);
			GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1).KeySpace = midEleOrder;
		}
		if (MinSubEESIndex != SubEESIndex && MinSubEESIndex < OrderLength) {
			Element* midEleOrder = &GetEleOrder(GetEleOrder(*SubEESOrder, MinSubEESIndex), 1);
			unsigned int MinSubOrderLength = (*midEleOrder).Size / sizeof(Element) / 2;
			unsigned int MinSubLazyLength = GetUIntElement(GetEleOrder(*midEleOrder, MinSubOrderLength * 2));
			SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), ((StreamLength - LazyStreamLength) << static_cast<int64_t>(1)) + 1),
				GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, MinSubEESIndex), 1), ((MinSubOrderLength - MinSubLazyLength) << static_cast<int64_t>(1)) + 1));
			CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), (StreamLength - LazyStreamLength) << 1));
			for (midI = MinSubOrderLength - MinSubLazyLength + 1; midI < MinSubOrderLength; midI++) {
				SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, MinSubEESIndex), 1), (static_cast<int64_t>(midI) << 1) + 1),
					GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, MinSubEESIndex), 1), midI * 2 - 1));
			}
		}

		CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), (StreamLength - LazyStreamLength) << 1));
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), StreamLength * 2))--;
		CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, SubEESIndex), 1), ((StreamLength - LazyStreamLength) << 1) + 1), SuperIndexElement);
		
		Element* EleTest1, * EleTest2;

		//EleTest1 = &GetEleOrder(Domain, 1);
		EleTest1 = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(EE_OrderTreeRoot, 3), 1), 0), 1), (StreamLength - LazyStreamLength) << 1);
		EleTest2 = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(EE_OrderTreeRoot, 3), 1), 0), 1), ((StreamLength - LazyStreamLength) << 1) + 1);

		if (LazySuperIndexLength == 0) {
			char* midEleOrder = new char[sizeof(Element) * (((SuperIndexLength + EnvironmentElementOrderStep) << 1) + 1)];
			Element* midElementOrder = (Element*)midEleOrder;
			if (midEleOrder == nullptr) {
				return false;
			}
			midElementOrder[(SuperIndexLength + EnvironmentElementOrderStep) << 1] &= GetEleOrder(*EESOrder, SuperIndexLength << 1);
			for (midI = 0; midI < SuperIndexLength; midI++) {
				midElementOrder[midI << 1] |= GetEleOrder(*EESOrder, (midI << 1));
				midElementOrder[(midI << 1) + 1] |= GetEleOrder(*EESOrder, (midI << 1) + 1);
			}
			SuperIndexLength += EnvironmentElementOrderStep;
			LazySuperIndexLength = EnvironmentElementOrderStep;
			for (; midI < SuperIndexLength; midI++) {
				GetUIntElement(UIntElement) = midI;
				midElementOrder[midI << 1] |= EmptyElement;
				CopyElementFunction(UIntElement, midElementOrder[(midI << 1) + 1]);
			}
			delete[] EESOrder->KeySpace;
			EESOrder->Size = (sizeof(Element) * SuperIndexLength) << 1;
			EESOrder->KeySpace = midEleOrder;
			GetUIntElement(GetEleOrder(*EESOrder, SuperIndexLength << 1)) = EnvironmentElementOrderStep;
		}

		GetEleOrder(*EESOrder, ((SuperIndexLength - LazySuperIndexLength) << 1)) &= SuperIndexElement;
		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(*EESOrder, ((SuperIndexLength - LazySuperIndexLength) << 1) + 1));
		GetUIntElement(GetEleOrder(*EESOrder, (SuperIndexLength << 1)))--;

		EleTest1 = &GetEleOrder(GetEleOrder(GetEleOrder(EE_OrderTreeRoot,3), 0), ((SuperIndexLength - LazySuperIndexLength) << 1));

		if (LazySuperIndexLength == EnvironmentElementOrderStep) {
			char* midEleOrder = new char[sizeof(Element) * SuperIndexLength];
			if (midEleOrder == nullptr) {
				return false;
			}
			Element* midElementOrder = (Element*)midEleOrder;
			for (midI = 0; midI < SuperIndexLength - LazySuperIndexLength; midI++) {
				midElementOrder[midI] |= GetEleOrder(GetEleOrder(Range, 0), midI);
			}
			delete[] GetEleOrder(Range, 0).KeySpace;
			GetEleOrder(Range, 0).Size = SuperIndexLength * sizeof(Element);
			GetEleOrder(Range, 0).KeySpace = midEleOrder;
		}

		return true;
	}

	Map LoginElementIndexInElementEnvironment(&OrderedPairSet, &ElementEnvironmentNode, LoginElementIndexInElementEnvironmentFunction);

	bool LogoutElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int SubEESNumber, SubEESIndex;
		unsigned int midUInt;

		Element ExistParameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
		Element SuperIndex;
		Element OrderPairElement(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolElement(sizeof(bool), new char[sizeof(bool)]);
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);

		if (ExistParameter.KeySpace == nullptr ||
			OrderPairElement.KeySpace == nullptr ||
			BoolElement.KeySpace == nullptr ||
			UIntElement.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(ExistParameter, 0) |= Range;
		GetEleOrder(ExistParameter, 1) |= GetEleOrder(Domain, 0);
		GetEleOrder(ExistParameter, 2) |= GetEleOrder(Domain, 1);
		if (!SelectElementIndexInSubElementEnvironmentFunction(ExistParameter, UIntElement)) {
			return false;
		}
		if (GetUIntElement(UIntElement) == UINT_MAX) {		//Element Not Exist
			return true;
		}

		SubEESNumber = GetEleOrder(GetEleOrder(Range, 3), 1).Size / sizeof(Element);

		GetEleOrder(OrderPairElement, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(OrderPairElement, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 1), midI), 0);
			ElementEqualFunction(OrderPairElement, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}
		if (midI == SubEESNumber) {
			return false;
		}
#ifdef _DEBUG
		unsigned int UIntTest = GetUIntElement(UIntElement);
#endif

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 1), SubEESIndex), 1), GetUIntElement(UIntElement) << 1));
		SuperIndex |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 1), SubEESIndex), 1), (GetUIntElement(UIntElement) << 1) + 1);
		midUInt = GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 1), SubEESIndex), 1).Size / sizeof(Element) / 2;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 1), SubEESIndex), 1), midUInt << 1))--;

#ifdef _DEBUG
		Element* EleTest1 = &SuperIndex;
#endif

		GetEleOrder(ExistParameter, 1) |= SuperIndex;
		SelectElementIndexInElementEnvironmentFunction(ExistParameter, UIntElement);

#ifdef _DEBUG
		UIntTest = GetUIntElement(UIntElement);

		EleTest1 = &GetEleOrder(GetEleOrder(GetEleOrder(EE_OrderTreeRoot, 3), 0), GetUIntElement(UIntElement) << 1);
#endif

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 0), GetUIntElement(UIntElement) << 1));

		SuperIndex |= EmptyElement;
		return true;
	}

	Map LogoutElementIndexInElementEnvironment(&OrderedPairSet, &ElementEnvironmentNode, LogoutElementIndexInElementEnvironmentFunction);

	bool SortElementEnvironmentNodeFunction(Element& Domain, Element& Range)
	{
		unsigned int SubEESNumber = GetEleOrder(GetEleOrder(Range, 3), 1).Size / sizeof(Element);
		unsigned int SuperIndexLength = GetEleOrder(GetEleOrder(Range, 3), 0).Size / sizeof(Element) / 2;
		unsigned int midI, midJ;
		bool SortState;

		Element* SortMap;
		Element LessPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element EqualPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		Element* SubEESOrder, *EESOrder;

#ifdef _DEBUG
		Element* EleTest1, * EleTest2;
#endif

		if (LessPair.KeySpace == nullptr ||
			EqualPair.KeySpace == nullptr) {
			return false;
		}

		SubEESOrder = &GetEleOrder(GetEleOrder(Range, 3), 1);
		for (midI = 0; midI < SubEESNumber; midI++) {
			SortMap = &GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 2), 1);
			GetEleOrder(*SortMap, 0) |= EmptyElement;
			GetEleOrder(*SortMap, 1) |= GetEleOrder(GetEleOrder(*SubEESOrder, midI) ,1);
			if (!ActiveMapExecuteFunction(EmptyElement, *SortMap)) {
				return false;
			}
		}

		GetEleOrder(EqualPair, 0) |= EmptyElement;
		EESOrder = &GetEleOrder(GetEleOrder(Range, 3), 0);
		for (midI = SuperIndexLength; midI > 0; midI--) {
			SortState = true;
			for (midJ = 1; midJ < midI; midJ++) {
				GetEleOrder(EqualPair, 1) |= GetEleOrder(*EESOrder, (midJ - 1) << 1);
				ElementEqualFunction(EqualPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(*EESOrder, midJ << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						SwapElementFunction(GetEleOrder(*EESOrder, (midJ - 1) << 1), GetEleOrder(*EESOrder, midJ << 1));
						SwapElementFunction(GetEleOrder(*EESOrder, ((midJ - 1) << 1) + 1), GetEleOrder(*EESOrder, (midJ << 1) + 1));
						SortState = false;
					}
					else {
						GetEleOrder(LessPair, 0) |= GetEleOrder(*EESOrder, ((midJ - 1) << 1) + 1);
						GetEleOrder(LessPair, 1) |= GetEleOrder(*EESOrder, (midJ << 1) + 1);
						UnsignedIntLessFunction(LessPair, BoolState);
						if(!GetBoolElement(BoolState)){
							SwapElementFunction(GetEleOrder(*EESOrder, ((midJ - 1) << 1) + 1), GetEleOrder(*EESOrder, (midJ << 1) + 1));
							SortState = false;
						}
					}
				}
				else {
					GetEleOrder(EqualPair, 1) |= GetEleOrder(*EESOrder, midJ << 1);
					ElementEqualFunction(EqualPair, BoolState);
					if (!GetBoolElement(BoolState)) {
						GetEleOrder(LessPair, 0) |= GetEleOrder(*EESOrder, (midJ - 1) << 1);
						GetEleOrder(LessPair, 1) |= GetEleOrder(*EESOrder, (midJ << 1));
						SuperIndexLessFunction(LessPair, BoolState);
						if (!GetBoolElement(BoolState)) {

#ifdef _DEBUG
							EleTest1 = &GetEleOrder(*EESOrder, (midJ - 1) << 1);
							EleTest2 = &GetEleOrder(*EESOrder, (midJ << 1));
#endif
							SwapElementFunction(GetEleOrder(*EESOrder, (midJ - 1) << 1), GetEleOrder(*EESOrder, midJ << 1));
							SwapElementFunction(GetEleOrder(*EESOrder, ((midJ - 1) << 1) + 1), GetEleOrder(*EESOrder, (midJ << 1) + 1));
							SortState = false;
						}
					}
				}
			}
			if (SortState) {
				break;
			}
		}

		return true;
	}

	Map SortElementEnvironmentNode(&NullElementSet, &ElementEnvironmentNode, SortElementEnvironmentNodeFunction);

	bool DefragmentElementEnvironmentNodeFunction(Element& Domain, Element& Range)
	{
		unsigned int SubEESLength;
		unsigned int midI, midJ, midK, midO;
		unsigned int EESIndexShift, *SubEESIndexShift;
		unsigned int SubEESNotLazyLength;
		unsigned int EESNotLazyLength, EESLength;

		Element* SubEESOrder = &GetEleOrder(GetEleOrder(Range, 3), 1);
		Element* EESOrder;
		Element GreaterPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element SwapPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		Element MinSuperIndex;
		Element MidSuperIndex;
		Element MidUIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		Element SelectParameter(sizeof(Element) * 2, new char[sizeof(Element) * 2]);

		if (GreaterPair.KeySpace == nullptr ||
			SwapPair.KeySpace == nullptr ||
			BoolState.KeySpace == nullptr ||
			MidUIntElement.KeySpace == nullptr ||
			SelectParameter.KeySpace == nullptr) {
			return false;
		}

		EESLength = GetEleOrder(GetEleOrder(Range, 3), 0).Size / sizeof(Element) / 2;
		EESIndexShift = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 3), 0), EESLength << 1));
		EESNotLazyLength = EESLength - EESIndexShift;

		GetUIntElement(MidUIntElement) = EESNotLazyLength;

		UIntToSuperIndexFunction(MidUIntElement, MinSuperIndex);

		GetEleOrder(GreaterPair, 1) |= MinSuperIndex;

		SubEESLength = SubEESOrder->Size / sizeof(Element);

		SubEESIndexShift = new unsigned int[SubEESLength * 2];

		EESOrder = &GetEleOrder(GetEleOrder(Range, 3), 0);

		for (midI = 0; midI < SubEESLength; midI++) {
			SubEESIndexShift[midI << 1] = GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1).Size / sizeof(Element) / 2;
			SubEESIndexShift[(midI << 1) + 1] = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), SubEESIndexShift[midI << 1] * 2));
			if (SubEESIndexShift[(midI << 1) + 1] == 0) {
				SubEESIndexShift[(midI << 1) + 1] = UINT_MAX;
			}
			else {
				SubEESIndexShift[(midI << 1) + 1] = SubEESIndexShift[midI << 1] - SubEESIndexShift[(midI << 1) + 1];
			}
		}

		GetEleOrder(SelectParameter, 0) |= Range;

		for (midI = 0; midI < SubEESLength; midI++) {
			SubEESNotLazyLength = SubEESIndexShift[midI << 1] - GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), SubEESIndexShift[midI << 1] * 2));
			for (midJ = 0; midJ < SubEESNotLazyLength; midJ++) {
				GetEleOrder(GreaterPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(*SubEESOrder, midI), 1), (midJ << 1) + 1);
				SuperIndexGreaterFunction(GreaterPair, BoolState);
				if (GetBoolElement(BoolState)) {
					for (midK = 0; midK < SubEESLength; midK++) {
						if (SubEESIndexShift[(midK << 1) + 1] != UINT_MAX) {
							MidSuperIndex |= GetEleOrder(GetEleOrder(*SubEESOrder, midI), midJ << 1);
							SwapElementFunction(GetEleOrder(GetEleOrder(*SubEESOrder, midI), (midJ << 1) + 1), GetEleOrder(GetEleOrder(*SubEESOrder, midK), (SubEESIndexShift[(midK << 1) + 1] << 1) + 1));
							for (midO = SubEESIndexShift[(midK << 1) + 1] + 1; midO < SubEESIndexShift[midK << 1]; midO++) {
								GetEleOrder(SwapPair, 0) |= GetEleOrder(GetEleOrder(*SubEESOrder, midK), (midO << 1) + 1);
								GetEleOrder(SwapPair, 1) |= GetEleOrder(GetEleOrder(*SubEESOrder, midK), ((midO - 1) << 1) + 1);
								SuperIndexGreaterFunction(SwapPair, BoolState);
								if (GetBoolElement(BoolState)) {
									SwapElementFunction(GetEleOrder(GetEleOrder(*SubEESOrder, midK), (midO << 1) + 1),
										GetEleOrder(GetEleOrder(*SubEESOrder, midK), ((midO - 1) << 1) + 1));
								}
								else {
									break;
								}
							}
							GetEleOrder(GreaterPair, 0) |= GetEleOrder(GetEleOrder(*SubEESOrder, midK), (SubEESIndexShift[(midK << 1) + 1] << 1) + 1);
							SuperIndexGreaterFunction(GreaterPair, BoolState);
							if (GetBoolElement(BoolState)) {
								SubEESIndexShift[(midK << 1) + 1] = UINT_MAX;
							}
							else {
								SubEESIndexShift[(midK << 1) + 1]++;
							}
							GetEleOrder(SelectParameter, 1) |= MidSuperIndex;
							SelectElementIndexInElementEnvironmentFunction(SelectParameter, MidUIntElement);
							ReleaseElementFunction(EmptyElement,GetEleOrder(*EESOrder, GetUIntElement(MidUIntElement) << 1));
							CopyElementFunction(GetEleOrder(GetEleOrder(*SubEESOrder, midI), midJ << 1), GetEleOrder(*EESOrder, GetUIntElement(MidUIntElement) << 1));
						}
					}
				}
			}
		}

		GetUIntElement(MidUIntElement) = EESNotLazyLength;
		GetEleOrder(GreaterPair, 1) |= MidUIntElement;

		EESIndexShift = EESNotLazyLength;

		for (midI = 0; midI < EESNotLazyLength; midI++) {
			GetEleOrder(GreaterPair, 0) |= GetEleOrder(*EESOrder, (midI << 1) + 1);
			UnsignedIntGreaterFunction(GreaterPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SwapElementFunction(GetEleOrder(*EESOrder, (midI << 1) + 1), GetEleOrder(*EESOrder, (EESIndexShift << 1) + 1));
				EESIndexShift++;
				for (midJ = EESIndexShift; midJ < EESNotLazyLength; midJ++) {
					GetEleOrder(SwapPair, 0) |= GetEleOrder(*EESOrder, ((midJ - 1) << 1) + 1);
					GetEleOrder(SwapPair, 0) |= GetEleOrder(*EESOrder, (midJ << 1) + 1);
					UnsignedIntGreaterFunction(SwapPair,BoolState);
					if (GetBoolElement(BoolState)) {
						SwapElementFunction(GetEleOrder(*EESOrder, ((midJ - 1) << 1) + 1), GetEleOrder(*EESOrder, (midJ << 1) + 1));
						break;
					}
				}
			}
		}

		ZeroElementFunction(EmptyElement, MidSuperIndex);

		return true;
	}

	Map DefragmentElementEnvironmentNode(&NullElementSet, &ElementEnvironmentNode, DefragmentElementEnvironmentNodeFunction);

	bool GetElementEnvironmentNodeFunction(Element& Domain, Element& Range)
	{
		Element* EESOrder = &GetEleOrder(GetEleOrder(Domain, 1), 0);
		Range &= GetEleOrder(*EESOrder, GetUIntElement(GetEleOrder(Domain, 0)));
		return true;
	}

	Map GetElementEnvironmentNode(&OrderedPairSet, &NullElementSet, GetElementEnvironmentNodeFunction);

	bool PutElementEnvironmentNodeFunction(Element& Domain, Element& Range)
	{
		Element* EESOrder = &GetEleOrder(Range, 0);
		GetEleOrder(*EESOrder, GetUIntElement(GetEleOrder(Domain, 1))) &= GetEleOrder(Domain, 0);
		return true;
	}

	Map PutElementEnvironmentNode(&OrderedPairSet, &ElementEnvironmentNode, PutElementEnvironmentNodeFunction);

	bool SelectElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int SubEESNumber, SubEESIndex;

		Element* ExistParameter;
		Element SuperIndex;
		Element OrderPairElement(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolElement(sizeof(bool), new char[sizeof(bool)]);
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);

		if (OrderPairElement.KeySpace == nullptr ||
			BoolElement.KeySpace == nullptr ||
			UIntElement.KeySpace == nullptr) {
			return false;
		}
		ExistParameter = &Domain;
		if (!SelectElementIndexInSubElementEnvironmentFunction(*ExistParameter, UIntElement)) {
			return false;
		}
		if (GetUIntElement(UIntElement) == UINT_MAX) {		//Element Not Exist
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		SubEESNumber = GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 3), 1).Size / sizeof(Element);

		GetEleOrder(OrderPairElement, 0) |= GetEleOrder(Domain, 1);
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(OrderPairElement, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain ,0), 3), 1), midI), 0);
			ElementEqualFunction(OrderPairElement, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}
		if (midI == SubEESNumber) {
			return false;
		}

#ifdef _DEBUG
		unsigned int UIntTest = GetUIntElement(UIntElement);
#endif

		SuperIndex |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 3), 1), SubEESIndex), 1), (GetUIntElement(UIntElement) << 1) + 1);
		
		GetEleOrder(OrderPairElement, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(OrderPairElement, 1) |= SuperIndex;

		if (!SelectElementIndexInElementEnvironmentFunction(OrderPairElement, UIntElement)) {
			return false;
		}

#ifdef _DEBUG
		UIntTest = GetUIntElement(UIntElement);
		//ZeroElementFunction(EmptyElement, OrderPairElement);
#endif

		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 3), 0), (GetUIntElement(UIntElement) << 1) + 1));

		SuperIndex |= EmptyElement;

		return true;
	}

	Map SelectElementEnvironment(&ElementOrderSet, &UIntSet, SelectElementEnvironmentFunction);

	bool SelectSubEESFromEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int SubEESLength = GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 3), 1).Size / sizeof(Element);
		Element OrderPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolElement(sizeof(bool), new char[sizeof(bool)]);
		Element* SubEESOrder;
		Element SuperIndex;

		if (OrderPair.KeySpace == nullptr) {
			return false;
		}

		ElementNameToSuperIndexRQFunction(GetEleOrder(Domain, 1), SuperIndex);
		if (SuperIndex.Size == 0) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}
		GetEleOrder(OrderPair, 0) |= SuperIndex;
		SubEESOrder = &GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 3), 1);
		for (unsigned int midI = 0; midI < SubEESLength; midI++) {
			GetEleOrder(OrderPair, 1) |= GetEleOrder(GetEleOrder(*SubEESOrder, midI), 0);
			ElementEqualFunction(OrderPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				return true;
			}
		}
		GetUIntElement(Range) = UINT_MAX;
		return true;
	}

	Map SelectSubEESFromEnvironment(&OrderedPairSet, &UIntSet, SelectSubEESFromEnvironmentFunction);

	bool SelectQuoteEESOrderInEENodeFunction(Element& Domain, Element& Range)
	{
		unsigned int OrderLength = GetEleOrder(Domain, 0).Size / sizeof(Element) / 2;
		Range.Size = sizeof(Element) * OrderLength;
		Range.KeySpace = new char[Range.Size];
		Element midUInt(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		Element OrderPair(sizeof(Element) * 3, new char[sizeof(Element) * 3]);

		if (Range.KeySpace == nullptr ||
			midUInt.KeySpace == nullptr ||
			OrderPair.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(OrderPair, 0) |= GetEleOrder(Domain, 1);

		for (unsigned int midI = 0; midI < OrderLength; midI++) {
			GetEleOrder(OrderPair, 1) |= GetEleOrder(GetEleOrder(Domain, 0), midI << 1);
			GetEleOrder(OrderPair, 2) |= GetEleOrder(GetEleOrder(Domain, 0), (midI << 1) + 1);
			SelectElementEnvironmentFunction(OrderPair, midUInt);
			if (GetUIntElement(midUInt) == UINT_MAX) {
				return false;
			}
			GetEleOrder(Range, midI) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 0), GetUIntElement(midUInt));
		}
		return true;
	}

	Map SelectQuoteEESOrderInEENode(&OrderedPairSet, &NullElementSet, SelectQuoteEESOrderInEENodeFunction);


}