#include"EES_Base.h"

namespace Q_A {
	bool ElementEnvironmentSearcherTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (Ele.Size == sizeof(Element) * 5) {
				if ((ElementEnvironmentNodeTest(GetEleOrder(Ele, 0), ElementEnvironmentNode) ||
					(NullElementSetTest(GetEleOrder(Ele, 0), NullElementSet))) &&
					ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, 3), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, 4), ElementOrderSet)) {
					Element* EleOrder;
					unsigned int midI, midJ, OrderSize;
					OrderSize = GetEleOrder(Ele, 1).Size / sizeof(Element);
					EleOrder = &GetEleOrder(Ele, 1);
					for (midI = 0; midI < OrderSize; midI++) {
						if (ElementOrderSetTest(GetEleOrder(*EleOrder, midI), ElementOrderSet)) {
							if (GetEleOrder(*EleOrder, midI).Size == sizeof(Element) * 3) {
								if (SuperIndexSetTest(GetEleOrder(GetEleOrder(*EleOrder, midI), 0), SuperIndexSet) &&
									SubElementEnvironmentSearcherSetTest(
										GetEleOrder(GetEleOrder(*EleOrder, midI), 1), SubElementEnvironmentSearcherSet) &&
									ElementOrderSetTest(
										GetEleOrder(GetEleOrder(*EleOrder, midI), 2), ElementOrderSet
									)) {
									if (GetEleOrder(GetEleOrder(*EleOrder, midI), 2).Size == sizeof(Element) * EES_Sub_IS) {
										Element* MapOrder = &GetEleOrder(GetEleOrder(*EleOrder, midI), 2);
										for (midJ = 0; midJ < EES_Sub_IS; midJ++) {
											if (!MapSetTest(
												GetEleOrder(*MapOrder, midJ),
												MapSet
											)) {
												return false;
											}
										}
									}
									else return false;
								}
								else return false;
							}
							else return false;
						}
						else return false;
					}
					EleOrder = &GetEleOrder(Ele, 4);
					OrderSize = EleOrder->Size;
					for (midI = 0; midI < OrderSize; midI++) {
						if (!MapSetTest(
							GetEleOrder(*EleOrder, midI),
							MapSet
						)) {
							return false;
						}
					}

					Element BoolState;
					NewBoolElementFunction(EmptyElement, BoolState);

					if (GetMapElement(GetEleOrder(*EleOrder, 0)).MapActive(
						GetEleOrder(Ele, 2),
						BoolState
					)) {
						return false;
					}

					if (GetBoolElement(BoolState)) {
						ReleaseElementFunction(EmptyElement, BoolState);
						return true;
					}
				}
			}
		}
		return false;
	}

	Set ElementEnvironmentSearcher(EmptyElement, ElementEnvironmentSearcherTest);
	
	bool SuperIndexSearcherTestFunction(Element& Domain, Element& Range)
	{
		if (Domain.Size >= sizeof(Element) * 2 && 
			GetEleOrder(Domain, 0).Size % sizeof(Element) == 0) {
			unsigned int PageSize = GetEleOrder(Domain, 0).Size / sizeof(Element) / 2;

			unsigned midI, midJ, OrderSize, PageEnd, End;
			OrderSize = Domain.Size / sizeof(Element) - 2;

			if (!(UIntSetTest(GetEleOrder(Domain, OrderSize), UIntSet) &&
				UIntSetTest(GetEleOrder(Domain, OrderSize + 1), UIntSet))) {
				GetBoolElement(Range) = false;
				return true;
			}

			PageEnd = GetUIntElement(GetEleOrder(Domain, OrderSize));
			End = GetUIntElement(GetEleOrder(Domain, OrderSize + 1));

			if (PageEnd != 0) {
				for (midI = 0; midI < PageEnd - 1; midI++) {
					if (GetEleOrder(Domain, midI).Size != sizeof(Element) * PageSize * 2) {
						GetBoolElement(Range) = false;
						return true;
					}
					for (midJ = 0; midJ < PageSize; midJ++) {
						if ((!SuperIndexSetTest(GetEleOrder(GetEleOrder(Domain, midI), midJ << 1), SuperIndexSet)) ||
							(!UIntSetTest(GetEleOrder(GetEleOrder(Domain, midI), (midJ << 1) | 0x1), UIntSet))) {
							GetBoolElement(Range) = false;
							return true;
						}
					}
				}
			}

			for (midJ = 0; midJ < PageEnd; midJ++) {
				if ((!SuperIndexSetTest(GetEleOrder(GetEleOrder(Domain, PageEnd), midJ << 1), SuperIndexSet)) ||
					(!UIntSetTest(GetEleOrder(GetEleOrder(Domain, PageEnd), (midJ << 1) | 0x1), UIntSet))) {
					GetBoolElement(Range) = false;
					return true;
				}
			}

			GetBoolElement(Range) = true;
			return true;

		}
		else {
			GetBoolElement(Range) = false;
			return true;
		}

		return false;
	}

	Map SuperIndexSearcherTest(&UniversalSet, &BoolSet, SuperIndexSearcherTestFunction);

	bool NewElementEnvironmentSearcherFunction(Element& Domain, Element& Range) {
		Range.Size = sizeof(Element) * 5;
		Range.KeySpace = new char[Range.Size];

		if (Range.KeySpace == nullptr) {
			return false;
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 2));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 3));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 4));
		
		unsigned int midI, midJ;

#define ParameterSize 5

		GetEleOrder(Range, 3).Size = sizeof(Element) * ParameterSize;
		GetEleOrder(Range, 3).KeySpace = new char[GetEleOrder(Range, 3).Size];

		if (GetEleOrder(Range, 3).KeySpace == nullptr) {
			return false;
		}

		{
#define EES_SISParameterSize 3

			GetEleOrder(GetEleOrder(Range, 3), 0).Size = sizeof(Element) * EES_SISParameterSize;
			GetEleOrder(GetEleOrder(Range, 3), 0).KeySpace = new char[GetEleOrder(GetEleOrder(Range, 3), 0).Size];
			if (GetEleOrder(GetEleOrder(Range, 3), 0).KeySpace == nullptr) {
				return false;
			}

			Element* midEleOrder = &GetEleOrder(GetEleOrder(Range, 3), 0);

			NewUIntElementFunction(EmptyElement, midEleOrder[0]);
			NewUIntElementFunction(EmptyElement, midEleOrder[1]);
			NewUIntElementFunction(EmptyElement, midEleOrder[2]);

			GetUIntElement(midEleOrder[0]) = 64;
			GetUIntElement(midEleOrder[1]) = 2;
			GetUIntElement(midEleOrder[2]) = 3;
		}
		
#define MapOrderSize 5

		GetEleOrder(Range, 4).Size = sizeof(Element) * MapOrderSize;
		GetEleOrder(Range, 4).KeySpace = new char[GetEleOrder(Range, 4).Size];

		if (GetEleOrder(Range, 4).KeySpace == nullptr) {
			return false;
		}

		for (midI = 0; midI < MapOrderSize; midI++) {
			GetEleOrder(GetEleOrder(Range, 4), 0).Size = sizeof(Map);
		}
		GetEleOrder(GetEleOrder(Range, 4), 0).KeySpace = (char*)&SuperIndexSearcherTest;
		GetEleOrder(GetEleOrder(Range, 4), 1).KeySpace = (char*)&NewEES_SISParameter;


		if (!GetMapElement(GetEleOrder(GetEleOrder(Range, 4), 1)).MapActive(EmptyElement, GetEleOrder(Range, 2))) {
			return false;
		}

		return true;
	}

	Map NewElementEnvironmentSearcher(&NullElementSet, &NullElementSet, NewElementEnvironmentSearcherFunction);

	bool NewEES_SISParameterFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 2;
		Range.KeySpace = new char[Range.Size];

		if (Range.KeySpace == nullptr) {
			return false;
		}

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));

		GetUIntElement(GetEleOrder(Range, 0)) = 0;
		GetUIntElement(GetEleOrder(Range, 1)) = 0;

		return true;
	}

	Map NewEES_SISParameter(&NullElementSet, &NullElementSet, NewEES_SISParameterFunction);

	bool PutEESEnvironmentFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {

			return true;
		}
		GetEleOrder(Range, 0) &= Domain;
		return true;
	}

	Map PutEESEnvironment(&ElementEnvironmentNode, &ElementEnvironmentSearcher, PutEESEnvironmentFunction);

	bool GetEESEnvironmentFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {

		}
		Range &= GetEleOrder(Range, 0);
		return true;
	}

	Map GetEESEnvironment(&ElementEnvironmentSearcher, &NullElementSet, GetEESEnvironmentFunction);

	bool LoginElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, EndFlag;
		unsigned int SubEESIndex;

		EndFlag = GetEleOrder(Range, 1).Size / sizeof(Element);

		Element EqualPair;
		NewOrderedPairFunction(EmptyElement, EqualPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		Element EENIndex;
		NewUIntElementFunction(EmptyElement, EENIndex);

		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);

		for (midI = 0; midI < EndFlag; midI++) {
			GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), midI), 0);
			ElementEqualFunction(EqualPair, BoolState);
			if (GetBoolElement(BoolState)) {
				break;
			}
		}
		if (midI == EndFlag) {
			return false;
		}

		SubEESIndex = midI;

		{
			//Get EENIndex from ElementEnvironmentNode about EES
		}

		

		return false;
	}

	Map LoginElementEnvironmentSearcher(&OrderedPairSet,&ElementEnvironmentSearcher, &LoginElementEnvironmentSearcherFunction);

	bool LogoutElementEnvironmentSearcherFunction(Element& Domain, Element& range)
	{
		return false;
	}

	Map LogoutElementEnvironmentSearcher();

	bool LoginEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int PageSize, PageEnd, End;

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 3), 0), 0));

		return false;
	}

	Map LoginEES_SIS(&OrderedPairSet, &NullElementSet, LoginEES_SISFunction);

	Map LoginEES_SIS();

	bool LogoutEES_SISFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map LogoutEES_SIS();

}