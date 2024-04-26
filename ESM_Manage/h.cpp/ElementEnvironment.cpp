#include"ElementEnvironment.h"

namespace Q_A {
	Element EE_OrderTreeRoot(0, nullptr);

	bool ElementEnvironmentNodeTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (Ele.Size / sizeof(Element) == 3) {
				if (ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
					(	NullElementSetTest(GetEleOrder(Ele, 2), NullElementSet) ||
						ElementEnvironmentNodeTest(GetEleOrder(Ele, 2), ElementEnvironmentNode))) {
					unsigned int OrderLength;
					OrderLength = GetEleOrder(Ele, 1).Size;
					for (unsigned int midI = 0; midI < OrderLength; midI++) {
						if (!ElementEnvironmentNodeTest(GetEleOrder(GetEleOrder(Ele, 1), midI), ElementEnvironmentNode)) {
							return false;
						}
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
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}

		GetEleOrder(Range, 0).Size = 0;
		GetEleOrder(Range, 0).KeySpace = nullptr;
		GetEleOrder(Range, 1).Size = 0;
		GetEleOrder(Range, 1).KeySpace = nullptr;
		GetEleOrder(Range, 2).Size = 0;
		GetEleOrder(Range, 2).KeySpace = nullptr;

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
					if (GetEleOrder(Ele, 1).Size % (sizeof(Element) * 2) == 0) {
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
		GetEleOrder(Range, 1) |= EmptyElement;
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
		unsigned int Number = GetEleOrder(Range, 1).Size / sizeof(Element);
		Element* midEleOrder = new Element[Number + 1];
		if (midEleOrder == nullptr) {
			return false;
		}
		Element* RangeEleOrder = (Element*)GetEleOrder(Range, 1).KeySpace;
		for (unsigned int midI = 0; midI < Number; midI++) {
			midEleOrder[midI] = RangeEleOrder[midI];
		}
		midEleOrder[Number] &= Domain;
		GetEleOrder(Range, 1).Size = long long(Number) * sizeof(Element);
		delete[] GetEleOrder(Range, 1).KeySpace;
		GetEleOrder(Range, 1).KeySpace = (char*)midEleOrder;
		return true;
	}

	Map AddElementEnvironmentSearcherToEnvironmentNode(&ElementEnvironmentSearcherSet, &ElementEnvironmentNode, AddElementEnvironmentSearcherToEnvironmentNodeFunction);
}