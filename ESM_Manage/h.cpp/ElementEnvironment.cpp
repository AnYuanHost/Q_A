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
					OrderLength = GetEleOrder(Ele, 1).Size / sizeof(Element) - 1;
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
		GetEleOrder(Range, 3).Size = 0;
		GetEleOrder(Range, 3).KeySpace = nullptr;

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

	bool NewSubElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(Range, 0) &= Domain;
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
		GetEleOrder(Range, 2) |= EmptyElement;
		return false;
	}

	Map NewSubElementEnvironmentSearcher(&SuperIndexSet, &NullElementSet, NewSubElementEnvironmentSearcherFunction);

	bool SubElementEnvironmentSearcherToWholeFunction(Element& Domain, Element& Range)
	{
		return PushElementOrderFunction(Domain, GetEleOrder(Range, 1));
	}

	Map SubElementEnvironmentSearcherToWhole(&SubElementEnvironmentSearcherSet, &ElementEnvironmentSearcherSet, SubElementEnvironmentSearcherToWholeFunction);

	bool AddElementEnvironmentSearcherToEnvironmentNodeFunction(Element& Domain, Element& Range)
	{
		return PushElementOrderFunction(Domain,GetEleOrder(Range,1));
	}

	Map AddElementEnvironmentSearcherToEnvironmentNode(&ElementEnvironmentSearcherSet, &ElementEnvironmentNode, AddElementEnvironmentSearcherToEnvironmentNodeFunction);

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

		ReleaseElementFun(EmptyElement, GetEleOrder(IndexPair, 0));

		return true;
	}

	Map DeleteSubEESFromEES(&SuperIndexSet, &ElementEnvironmentSearcherSet, DeleteSubEESFromEESFunction);

	bool SelectElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		unsigned int EleOrderLength = 0;
		unsigned int EleOrderStep = 0;
		unsigned int EleOrderShift = 0;
		Element TargetSuperIndex;

		Element SuperIndexPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		if (SuperIndexPair.KeySpace == nullptr) {
			return false;
		}

		Element BoolState(sizeof(bool), new char[sizeof(bool)]);
		if (BoolState.KeySpace == nullptr) {
			return false;
		}

		unsigned int midI, midJ, Start, End;

		Element midEES;
		midEES |= GetEleOrder(GetEleOrder(Domain, 0), 3);

		Element StreamPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		if (StreamPair.KeySpace == nullptr) {
			return false;
		}

		EleOrderLength = GetEleOrder(midEES, 1).Size / sizeof(Element);
		EleOrderStep = 1;
		GetEleOrder(SuperIndexPair, 0) |= GetEleOrder(Domain, 1);
		for (midI = EleOrderShift; midI < EleOrderLength; midI += EleOrderStep) {
			GetEleOrder(SuperIndexPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(midEES, 1), midI), 0);
			ElementEqualFunction(SuperIndexPair, BoolState);
			if (GetBoolElement(BoolState) == true) {
				GetEleOrder(StreamPair, 0) |= GetEleOrder(Domain, 2);
				GetEleOrder(StreamPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(midEES, 1), midI), 1);

				Element SelectMap;
				SelectMap |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(midEES, 1), midI), 0), 0);

				GetEleOrder(SelectMap, 0) &= StreamPair;
				GetEleOrder(SelectMap, 1) &= TargetSuperIndex;
				if (!ActiveMapExecuteFun(EmptyElement, SelectMap)) {

					ZeroElementFunction(EmptyElement, midEES);
					ZeroElementFunction(EmptyElement, midEES);
					return false;
				}
				StreamPair &= GetEleOrder(SelectMap, 0);
				TargetSuperIndex &= GetEleOrder(SelectMap, 1);

				if (TargetSuperIndex.Size == 0) {
					GetUIntElement(Range) = UINT_MAX;

					ZeroElementFunction(EmptyElement, midEES);
					ZeroElementFunction(EmptyElement, midEES);
					return true;
				}

				Start = 0;
				End = GetEleOrder(midEES, 0).Size / sizeof(Element) / 2;
				midJ = End / 2;
				GetEleOrder(SelectMap, 0) |= TargetSuperIndex;

				while (Start <= End) {
					GetEleOrder(SelectMap, 1) |= GetEleOrder(GetEleOrder(midEES, 0), midJ * 2);
					ElementEqualFunction(SelectMap, BoolState);
					if (GetBoolElement(BoolState)) {
						GetUIntElement(Range) = GetUIntElement(GetEleOrder(midEES, 0), midJ * 2 + 1);

						ZeroElementFunction(EmptyElement, midEES);
						ZeroElementFunction(EmptyElement, midEES);
						return true;
					}
					SuperIndexLessFunction(SelectMap, BoolState);
					if (GetBoolElement(BoolState)) {
						End = midJ;
					}
					else {
						Start = midJ + 1;
					}
					midJ = Start + (End - Start) / 2;
				}

				GetUIntElement(Range) = UINT_MAX;

				return true;
			}
		}
		return false;
	}

	Map SelectElementIndexInElementEnvironment(&ElementOrderSet, &UIntSet, SelectElementIndexInElementEnvironmentFunction);

	bool LoginElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range)
	{
		Element ExistParameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
		Element ExistIndex(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		if (ExistParameter.KeySpace == nullptr ||
			ExistIndex.KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ExistParameter, 0) |= Range;
		GetEleOrder(ExistParameter, 1) |= GetEleOrder(Domain, 0);
		GetEleOrder(ExistParameter, 2) |= GetEleOrder(Domain, 1);
		if (!SelectElementIndexInElementEnvironmentFunction(ExistParameter, ExistIndex)) {
			return false;
		}
		if (GetUIntElement(ExistIndex) == UINT_MAX){
			return true;
		}

		

		return false;
	}

	Map LoginElementIndexInElementEnvironment(&OrderedPairSet, &ElementEnvironmentNode, LoginElementIndexInElementEnvironmentFunction);
}