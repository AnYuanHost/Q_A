#include"EES_Base.h"

namespace Q_A {
	bool ElementEnvironmentSearcherTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (Ele.Size == sizeof(Element) * 5) {
				if ((ElementEnvironmentNodeTest(GetEleOrder(Ele, EESEnvironment), ElementEnvironmentNode) ||
					(NullElementSetTest(GetEleOrder(Ele, EESEnvironment), NullElementSet))) &&
					ElementOrderSetTest(GetEleOrder(Ele, EESSubEES), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, EESParameter), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, EESMap), ElementOrderSet)) {
					Element* EleOrder;
					unsigned int midI, midJ, OrderSize;
					OrderSize = GetEleOrder(Ele, EESSubEES).Size / sizeof(Element);
					EleOrder = &GetEleOrder(Ele, EESSubEES);
					for (midI = 0; midI < OrderSize; midI++) {
						if (ElementOrderSetTest(GetEleOrder(*EleOrder, midI), ElementOrderSet)) {
							if (GetEleOrder(*EleOrder, midI).Size == sizeof(Element) * 3) {
								if (SuperIndexSetTest(GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESSuperIndex), SuperIndexSet) &&
									SubElementEnvironmentSearcherSetTest(
										GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESEle), SubElementEnvironmentSearcherSet) &&
									ElementOrderSetTest(
										GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESMap), ElementOrderSet
									)) {
									if (GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESMap).Size == sizeof(Element) * EES_Sub_IS) {
										Element* MapOrder = &GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESMap);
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
						GetEleOrder(Ele, SISOrder),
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
			Domain.Size % sizeof(Element) == 0) {
			unsigned int PageSize = Domain.Size / sizeof(Element) / 2;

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

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESEnvironment));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESSubEES));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SISOrder));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESParameter));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESMap));
		
		unsigned int midI;

#define ParameterSize 5

		GetEleOrder(Range, EESParameter).Size = sizeof(Element) * ParameterSize;
		GetEleOrder(Range, EESParameter).KeySpace = new char[GetEleOrder(Range, EESParameter).Size];

		if (GetEleOrder(Range, EESParameter).KeySpace == nullptr) {
			throw Element(MemoryOut, nullptr);
			return false;
		}

		{
#define EES_SISParameterSize 3

			GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter).Size = sizeof(Element) * EES_SISParameterSize;
			GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter).KeySpace = 
				new char[GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter).Size];
			if (GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter).KeySpace == nullptr) {
				return false;
			}

			Element* midEleOrder = &GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter);

			NewUIntElementFunction(EmptyElement, midEleOrder[SISPageSize]);
			NewUIntElementFunction(EmptyElement, midEleOrder[SISExpand]);
			NewUIntElementFunction(EmptyElement, midEleOrder[SISRetain]);

			GetUIntElement(midEleOrder[SISPageSize]) = 64;
			GetUIntElement(midEleOrder[SISExpand]) = 2;
			GetUIntElement(midEleOrder[SISRetain]) = 3;
		}
		
#define MapOrderSize 5

		GetEleOrder(Range, EESMap).Size = sizeof(Element) * MapOrderSize;
		GetEleOrder(Range, EESMap).KeySpace = new char[GetEleOrder(Range, EESMap).Size];

		if (GetEleOrder(Range, EESMap).KeySpace == nullptr) {
			return false;
		}

		for (midI = 0; midI < MapOrderSize; midI++) {
			GetEleOrder(GetEleOrder(Range, EESMap), midI).Size = sizeof(Map);
		}
		GetEleOrder(GetEleOrder(Range, EESMap), 0).KeySpace = (char*)&SuperIndexSearcherTest;
		GetEleOrder(GetEleOrder(Range, EESMap), 1).KeySpace = (char*)&NewEES_SISParameter;


		if (!GetMapElement(GetEleOrder(GetEleOrder(Range, EESMap), 1)).MapActive(EmptyElement, GetEleOrder(Range, 2))) {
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
		if (NullElementSetTest(GetEleOrder(Range, EESEnvironment), NullElementSet)) {
			return true;
		}
		GetEleOrder(Range, EESEnvironment) &= Domain;
		return true;
	}

	Map PutEESEnvironment(&ElementEnvironmentNode, &ElementEnvironmentSearcher, PutEESEnvironmentFunction);

	bool GetEESEnvironmentFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Range, EESEnvironment), NullElementSet)) {

		}
		Range &= GetEleOrder(Range, EESEnvironment);
		return true;
	}

	Map GetEESEnvironment(&ElementEnvironmentSearcher, &NullElementSet, GetEESEnvironmentFunction);

	bool LoginSubEESEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize = GetEleOrder(Range, EESSubEES).Size / sizeof(Element);
		unsigned int SubEESIndex;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, SubEESSuperIndex);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == OrderSize) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMLoginDuplicate;
			throw midException;
		}

		Element midOrdered;
		midOrdered.Size = (static_cast<unsigned long long>(OrderSize) + 1) * sizeof(Element);
		midOrdered.KeySpace = new char[midOrdered.Size];
		if (midOrdered.KeySpace == nullptr) {
			throw Element(MemoryOut, nullptr);
		}

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(midOrdered, midI) &= GetEleOrder(GetEleOrder(Range, SubEESEle), midI);
		}
		GetEleOrder(midOrdered, OrderSize) &= Domain;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SubEESEle));
		GetEleOrder(Range, SubEESEle) &= midOrdered;

		return true;
	}

	Map LoginSubEESEES(&ElementOrderSet, &ElementEnvironmentSearcher, LoginSubEESEESFunction);

	bool LogoutSubEESEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize = GetEleOrder(Range, SubEESEle).Size / sizeof(Element);
		unsigned int SubEESIndex;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		GetEleOrder(ParaPair, 0) |= Domain;
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, SubEESEle), midI);
			ElementEqualFunction(ParaPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == OrderSize) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMLoginDuplicate;
			throw midException;
		}

		Element midOrdered;
		midOrdered.Size = (static_cast<unsigned long long>(OrderSize) - 1) * sizeof(Element);
		midOrdered.KeySpace = new char[midOrdered.Size];
		if (midOrdered.KeySpace == nullptr) {
			throw Element(MemoryOut, nullptr);
		}

		for (midI = 0; midI < SubEESIndex; midI++) {
			GetEleOrder(midOrdered, midI) &= GetEleOrder(GetEleOrder(Range, SubEESEle), midI);
		}
		for (midI ++ ; midI < OrderSize; midI++) {
			GetEleOrder(midOrdered, midI - 1) &= GetEleOrder(GetEleOrder(Range, SubEESEle), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SubEESEle));
		GetEleOrder(Range, SubEESEle) &= midOrdered;

		return true;
	}

	Map LogoutSubEESEES(&SuperIndexSet, &ElementEnvironmentSearcher, LogoutSubEESEESFunction);

	bool LoginElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, EndFlag;
		unsigned int SubEESIndex;

		EndFlag = GetEleOrder(Range, EESSubEES).Size / sizeof(Element);

		Element EqualPair;
		NewOrderedPairFunction(EmptyElement, EqualPair);
		Element ParaOrder;
		ParaOrder.Size = sizeof(Element) * 4;
		ParaOrder.KeySpace = new char[ParaOrder.Size];
		if (ParaOrder.KeySpace == nullptr) {
			throw Element(MemoryOut, nullptr);
		}
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		Element LoginSuperIndex;
		Element EENIndex;
		NewUIntElementFunction(EmptyElement, EENIndex);

		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);

		for (midI = 0; midI < EndFlag; midI++) {
			GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SubEESEle), midI), SubEESSuperIndex);
			ElementEqualFunction(EqualPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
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

		GetEleOrder(ParaOrder, 0) |= EENIndex;
		GetEleOrder(ParaOrder, 1) |= Domain;
		constexpr unsigned int LEESF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(Range, EESMap), SISLogin)).MapActive(
				ParaOrder,
				LoginSuperIndex
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEESF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionException, nullptr);
			}
		}
		
		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 1) |= LoginSuperIndex;
		constexpr unsigned int LEESF_1 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESMap), SubEESLogin)).MapActive(
				ParaOrder,
				GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESEle)
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEESF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionException, nullptr);
			}
		}

		return true;
	}

	Map LoginElementEnvironmentSearcher(&OrderedPairSet,&ElementEnvironmentSearcher, LoginElementEnvironmentSearcherFunction);

	bool LogoutElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int SubEESIndex;
		unsigned int OrderSize;

		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element midSuperIndex;
		ZeroElementFunction(EmptyElement, midSuperIndex);
		Element midUIntAddress;
		NewUIntElementFunction(EmptyElement, midUIntAddress);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		OrderSize = GetEleOrder(Range, SubEESEle).Size / sizeof(Element);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SubEESEle), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == OrderSize) {
			return true;
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= Range;
constexpr unsigned int LEESF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SubEESEle), SubEESIndex), SubEESMap), SubEESLogout)).MapActive(
				ParaPair,
				midSuperIndex
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEESF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionException, nullptr);
			}
			
		}

		if (NullElementSetTest(midSuperIndex, NullElementSet)) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMSelect;
			throw midException;
			return true;
		}

		constexpr unsigned int LEESF_1 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(Range, EESMap), SISLogout)).MapActive(
				midSuperIndex,
				midUIntAddress
			);
		}catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEESF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionException, nullptr);
			}
		}

		if (GetUIntElement(midUIntAddress) == UINT_MAX) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMSelect;
			throw midException;
			return true;
		}

		{
			//Logout Element In ElementEnvironment
		}

		return true;
	}

	Map LogoutElementEnvironmentSearcher(&OrderedPairSet, &ElementEnvironmentSearcher, LogoutElementEnvironmentSearcherFunction);;

	bool SelectEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int PageSize, PageOrderEnd, PageEnd, End;

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));
		Element* PageOrder = &GetEleOrder(GetEleOrder(Domain, 1),  SISOrder);
		PageOrderEnd = (*PageOrder).Size / sizeof(Element);
		PageEnd = GetUIntElement(GetEleOrder(*PageOrder, PageOrderEnd - 2));
		End = GetUIntElement(GetEleOrder(*PageOrder, PageOrderEnd - 1));

		Element ComparePair;
		NewOrderedPairFunction(EmptyElement, ComparePair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ComparePair, 0) |= GetEleOrder(Domain, 0);

		unsigned int AddressEnd = PageEnd * PageSize + End;
		unsigned int AddressStart = 0;
		unsigned int Address1, Address2;

		while (AddressStart != AddressEnd) {
			Address1 = (AddressStart + AddressEnd) / 2;
			Address2 = Address1 % PageSize;
			Address1 = Address1 / PageSize;
			if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1), NullElementSet)) {
				for (midI = Address1 * PageSize + Address2 - 1; midI >= AddressStart && midI != UINT_MAX; midI--) {
					Address1 = midI / PageSize;
					Address2 = midI % PageSize;
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1), NullElementSet)) {
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1);
						ElementEqualFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return true;
						}
						SuperIndexLessFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							AddressEnd = midI;
							break;
						}
					}
				}
				for (midI = (AddressStart + AddressEnd) / 2 + 1; midI < AddressEnd; midI++) {
					Address1 = midI / PageSize;
					Address2 = midI % PageSize;
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1), NullElementSet)) {
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1);
						ElementEqualFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							return true;
						}
						SuperIndexLessFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = UINT_MAX;
							return true;
						}
						else {
							break;
						}
					}
				}
				if (midI < AddressEnd) {
					AddressStart = midI + 1;
					continue;
				}
			}
			else {
				GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, Address1), Address2 << 1);
				ElementEqualFunction(ComparePair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = Address1 * PageSize + Address2;
					return true;
				}
				SuperIndexLessFunction(ComparePair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					AddressEnd = Address1 * PageSize + Address2;
					continue;
				}
				else {
					AddressStart = Address1 * PageSize + Address2 + 1;
					continue;
				}
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectEES_SIS(&OrderedPairSet, &UIntSet, SelectEES_SISFunction);

	bool NextEES_SISFunction(Element& Domain, Element& Range)
	{
		SuperIndexSuccessFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISNext), Range);
		SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISNext), Range);
		return true;
	}

	Map NextEES_SIS(&ElementEnvironmentSearcher, &NullElementSet, NextEES_SISFunction);

	bool LoginEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int PageSize, PageOrderEnd, PageEnd, End;

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));

		Element* PageOrder = &GetEleOrder(GetEleOrder(Domain, 1), SISOrder);

		PageOrderEnd = (*PageOrder).Size / sizeof(Element);
		PageEnd = GetUIntElement(GetEleOrder(*PageOrder, PageOrderEnd - 2));
		End = GetUIntElement(GetEleOrder(*PageOrder, PageOrderEnd - 1));

		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		Element SuperIndex;
		Element ParameterPair;
		NewOrderedPairFunction(EmptyElement, ParameterPair);

		constexpr unsigned int LEES_SISF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESMap), SISSelect)).MapActive(
				Domain, midUIntElement
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEES_SISF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& midException) {
				throw Element(ExceptionException, nullptr);
			}
		}

		if (GetUIntElement(midUIntElement) == UINT_MAX) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMLoginDuplicate;
			throw midException;
		}

		GetEleOrder(GetEleOrder(*PageOrder, PageEnd), (End << 1) | 1) &= GetEleOrder(Domain, 0);

		constexpr unsigned int LEES_SISF_1 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESMap), SISNext)).MapActive(
				Domain, SuperIndex
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEES_SISF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& midException) {
				throw Element(ExceptionException, nullptr);
			}
		}

		CopyElementFunction(SuperIndex, Range);

		GetEleOrder(GetEleOrder(*PageOrder, PageEnd), End << 1) &= SuperIndex;

		End++;
		if (End == PageSize) {
			End = 0;
			PageEnd++;
			if (PageEnd == PageOrderEnd - 2) {
				unsigned int Step = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 3), 0), 1));
				Element midEle;
				midEle.Size = sizeof(Element) * long long(Step + PageEnd + 2);
				midEle.KeySpace = new char[midEle.Size];
				if (midEle.KeySpace == nullptr) {
					throw Element(MemoryOut, nullptr);
				}
				for (midI = 0; midI < PageEnd; midI++) {
					GetEleOrder(midEle, midI) &= GetEleOrder(*PageOrder, midI);
				}
				GetEleOrder(midEle, PageEnd) |= EmptyElement;
				midI += Step;
				PageOrderEnd += Step;
				GetEleOrder(midEle, midI++) &= GetEleOrder(*PageOrder, PageOrderEnd - 2);
				GetEleOrder(midEle, midI) &= GetEleOrder(*PageOrder, PageOrderEnd - 1);
				ReleaseElementFunction(EmptyElement, *PageOrder);
				*PageOrder &= midEle;
			}
		}
		GetUIntElement(GetEleOrder(*PageOrder, PageOrderEnd - 2)) = PageEnd;
		GetUIntElement(GetEleOrder(*PageOrder, PageOrderEnd - 1)) = End;

		return true;
	}

	Map LoginEES_SIS(&OrderedPairSet, &NullElementSet, LoginEES_SISFunction);

	bool LogoutEES_SISFunction(Element& Domain, Element& Range)
	{
		Element AddressElement;
		NewUIntElementFunction(EmptyElement, AddressElement);

		constexpr unsigned int LEES_SISF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(Range, EESMap), SISSelect)).MapActive(
				Domain,
				AddressElement
			);
		}
		catch (Element ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEES_SISF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionException, nullptr);
			}
		}

		if (GetUIntElement(AddressElement) == UINT_MAX) {
			return true;
		}

		unsigned int Address = GetUIntElement(AddressElement);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISPageSize));

		constexpr unsigned int LEES_SISF_1 = __LINE__ + 1;
		try {
			ReleaseElementFunction(EmptyElement,
				GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder),
					Address / PageSize),
					(Address % PageSize) << 1));
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, midElement);
				GetUIntElement(midElement) = LEES_SISF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionException, nullptr);
			}
		}

		GetUIntElement(Range) = Address;

		return true;
	}

	Map LogoutEES_SIS(&OrderedPairSet, &UIntSet , LogoutEES_SISFunction);

	bool SortEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int IndexEnd;
		unsigned int End, PageEnd;
		unsigned int PageSize;
		unsigned int OrderSize;

		unsigned int midAddress;
		unsigned int midAddressL;
		unsigned int midAddressNL;

		Element* PageOrder = &GetEleOrder(Range, SISOrder);
		OrderSize = (*PageOrder).Size / sizeof(Element);

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));

		PageEnd = GetUIntElement(GetEleOrder(*PageOrder, OrderSize - 2));
		End = GetUIntElement(GetEleOrder(*PageOrder, OrderSize - 1));
		IndexEnd = PageEnd * PageSize + End;

		Element ComparePair;
		NewOrderedPairFunction(EmptyElement, ComparePair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		for (midI = IndexEnd - 1; midI != UINT_MAX; midI--) {
			midAddressL = midAddressNL = 0;
			for (midJ = 0; midJ < midI; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) << 1 ), NullElementSet)) {
					if (midAddressL == UINT_MAX) {
						midAddressL = midJ;
						continue;
					}
					else {
						GetEleOrder(ComparePair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midAddressL / PageSize), ((midAddressL % PageSize) << 1) | 0x1);
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1);
						UnsignedIntGreaterFunction(ComparePair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressL / PageSize), ((midAddressL % PageSize) << 1) | 0x1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1));
						}
						midAddressL = midJ;
					}
				}
				else {
					if (midAddressNL == UINT_MAX) {
						midAddressNL = midJ;
						continue;
					}
					else {
						GetEleOrder(ComparePair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midAddressNL / PageSize), (midAddressNL % PageSize) << 1);
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) << 1);
						SuperIndexGreaterFunction(ComparePair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressNL / PageSize), (midAddressNL % PageSize) << 1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) << 1));
							SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressL / PageSize), ((midAddressL % PageSize) << 1) | 0x1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1));
						}
					}
				}
			}
		}

		return true;
	}

	Map SortEES_SIS(&NullElementSet, &ElementEnvironmentSearcherSet, SortEES_SISFunction);

	bool DefragmentEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int PageSize;
		unsigned int PageEnd;


		return true;
	}

}