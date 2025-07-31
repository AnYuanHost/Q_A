#include"InformationCreater.h"

namespace Q_A {
	bool InformationCreaterDictionariesTest(Element& Ele, Set& S)
	{
		using namespace InformationCreaterDictionaries_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (UIntSetTest(GetEleOrder(Ele, ICD_Number), UIntSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set InformationCreaterDictionaries(EmptyElement, InformationCreaterDictionariesTest);

	bool NewInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, ICD_Number));

		return true;
	}

	Map NewInformationCreaterDictionaries(&NullElementSet, &NullElementSet, NewInformationCreaterDictionariesFunction);

	bool InformationConstructInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetUIntElement(UIntElement) = (*(unsigned int*)Domain.KeySpace) << 1;

		UIntNewElementOrderFunction(EmptyElement, Range);
		
		GetUIntElement(UIntElement) = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI += 2) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(Range, midI));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(Range, midI).Size;
		}

		return true;
	}

	Map InformationConstructInformationCreaterDictionaries(&StreamSet, &NullElementSet, InformationConstructInformationCreaterDictionariesFunction);

	bool SortInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		bool SwapState;

		unsigned int midI, midJ;
		unsigned int Length = GetUIntElement(GetEleOrder(Range, ICD_Number));
		for (midI = 0; midI < Length; midI++) {
			SwapState = true;
			for (midJ = Length - 1; midJ > midI; midJ--) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, ICD_Order), (midJ << 1));
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, ICD_Order), (midJ - 1) << 1);
				StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SwapState = false;
					SwapElementFunction(GetEleOrder(GetEleOrder(Range, ICD_Order), (midJ << 1)),
						GetEleOrder(GetEleOrder(Range, ICD_Order), (midJ - 1) << 1));
					SwapElementFunction(GetEleOrder(GetEleOrder(Range, ICD_Order), (midJ << 1) | 0x1),
						GetEleOrder(GetEleOrder(Range, ICD_Order), ((midJ - 1) << 1) | 0x1));
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortInformationCreaterDictionaries(&NullElementSet, &InformationCreaterDictionaries, SortInformationCreaterDictionariesFunction);

	bool SelectInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ICD_Number));
		unsigned int midAddress;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		while (1) {
			if (Start >= End) {
				break;
			}

			midAddress = (Start + End) / 2;

			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ICD_Order), midAddress << 1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midAddress;
				return true;
			}

			StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = midAddress;
			}
			else {
				Start = midAddress + 1;
			}
		}

		return true;
	}

	Map SelectInformationCreaterDictionaries(&OrderedPairSet, &UIntSet, SelectInformationCreaterDictionariesFunction);

	bool ReadInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ICD_Order))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ICD_Order), Address << 1);

		return true;
	}

	Map ReadInformationCreaterDictionaries(&OrderedPairSet, &NullElementSet, ReadInformationCreaterDictionariesFunction);

	bool GetInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ICD_Order))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ICD_Order), Address << 1);

		return true;
	}

	Map GetInformationCreaterDictionaries(&OrderedPairSet, &NullElementSet, GetInformationCreaterDictionariesFunction);

	bool PutInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= GetUIntElement(GetEleOrder(Range, ICD_Order))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, ICD_Order), Address << 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutInformationCreaterDictionaries(&OrderedPairSet, &InformationCreaterDictionaries, PutInformationCreaterDictionariesFunction);

	bool ReleaseInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, ICD_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ICD_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ICD_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ICD_Number));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseInformationCreaterDictionaries(&NullElementSet, &InformationCreaterDictionaries, ReleaseInformationCreaterDictionariesFunction);

	bool CopyConstructInformationCreaterDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace InformationCreaterDictionaries_Struct;

		unsigned int midI;
		unsigned int Length = GetUIntElement(Range, ICD_Number);
		for (midI = 0; midI < Length; midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Range, ICD_Order), midI << 1),
				GetEleOrder(GetEleOrder(Range, ICD_Order), (midI << 1) | 0x1));
		}

		return true;
	}

	Map CopyConstructInformationCreaterDictionaries(&NullElementSet, &InformationCreaterDictionaries, CopyConstructInformationCreaterDictionariesFunction);

	bool InformationToNodeDomainSubEESFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map InformationToNodeDomainSubEES(&StreamSet, &NullElementSet, InformationToNodeDomainSubEESFunction);

	bool InformationToNodeDomainInformationFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map InformationToNodeDomainInformation(&StreamSet, &NullElementSet, InformationToNodeDomainInformationFunction);

	bool RecursionUIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize;

		OrderSize = *((unsigned int*)(GetEleOrder(Domain, 0).KeySpace) + GetUIntElement(GetEleOrder(Domain, 3)));
		GetUIntElement(GetEleOrder(Domain, 3))++;

		if (OrderSize == 0) {
			if (NullElementSetTest(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 4))), NullElementSet)) {
				GetUIntElement(GetEleOrder(Domain, 4))++;
			}
			else {
				Range.KeySpace = (char*) new Element;
				if (Range.KeySpace == nullptr) {
					Element ExcElement;
					throw ExcElement;
				}

				NewOrderedPairFunction(EmptyElement, *(Element*)Range.KeySpace);

				CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 4))),
					GetEleOrder(*(Element*)Range.KeySpace, 0));
				GetUIntElement(GetEleOrder(Domain, 4))++;

				CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 2), GetUIntElement(GetEleOrder(Domain, 5))),
					GetEleOrder(*(Element*)Range.KeySpace, 1));
				GetUIntElement(GetEleOrder(Domain, 5))++;

			}
		}
		else {
			GetUIntElement(GetEleOrder(Domain, 6)) = OrderSize;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 6), Range);

			for (midI = 0; midI < OrderSize; midI++) {
				RecursionUIntSuperIndexInformationConstructNodeDomainFunction(Domain, GetEleOrder(Range, midI));
			}
		}

		return true;
	}

	Map RecursionUIntSuperIndexInformationConstructNodeDomain(&ElementOrderSet, &NullElementSet, RecursionUIntSuperIndexInformationConstructNodeDomainFunction);

	bool UIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 3));
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 4));
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 5));
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 6));

		RecursionUIntSuperIndexInformationConstructNodeDomainFunction(ParaOrder, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 3));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 4));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 5));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 6));

		return true;
	}

	Map UIntSuperIndexInformationConstructNodeDomain(&ElementOrderSet, &NullElementSet, UIntSuperIndexInformationConstructNodeDomainFunction);

}