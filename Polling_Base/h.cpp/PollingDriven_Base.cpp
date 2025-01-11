#include "PollingDriven_Base.h"

namespace Q_A {

	using namespace PollingDriven_Struct;

	Element PollingDrivenZero_MapSearcher;

	bool InitializePollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		using namespace PDZ_MS_Parameter;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = PDZ_MS_MapNumber;

		return true;
	}

	Map InitializePollingDrivenZero_MapSearcher(&NullElementSet, &NullElementSet, InitializePollingDrivenZero_MapSearcherFunction);

	bool SelectPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map SelectPollingDrivenZero_MapSearcher(&SuperIndexSet, &NullElementSet, SelectPollingDrivenZero_MapSearcherFunction);

	bool InTestPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map InTestPollingDrivenZero_MapSearcher(&SuperIndexSet, &BoolSet, InTestPollingDrivenZero_MapSearcherFunction);

	bool ReleasePollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map ReleasePollingDrivenZero_MapSearcher(&NullElementSet, &UniversalSet, ReleasePollingDrivebZero_MapSearcherFunction);

	bool PollingDrivenSetTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set PollingDrivenSet(EmptyElement, PollingDrivenSetTest);

	bool NewPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 9;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		NewActiveMapFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PD_Map));

		return true;
	}

	Map NewPollingDriven(&NullElementSet, &NullElementSet, NewPollingDrivenFunction);

	bool SetSuperIndexPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PD_SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_SuperIndex) &= Domain;

		return true;
	}

	Map SetSuperIndexPollingDriven(&SuperIndexSet, &PollingDrivenSet, SetSuperIndexPollingDrivenFunction);

	bool GetSuperIndexPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain, PD_SuperIndex);

		return true;
	}

	Map GetSuperIndexPollingDriven(&PollingDrivenSet, &NullElementSet, GetSuperIndexPollingDrivenFunction);

	bool SetEESPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!(NullElementSetTest(GetEleOrder(Range, PD_EES), NullElementSet))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_EES) &= GetEleOrder(Domain, 0);
		GetEleOrder(GetEleOrder(Range, PD_Map), PD_EES_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetEESPollingDriven(&OrderedPairSet, &PollingDrivenSet, SetEESPollingDrivenFunction);

	bool GetEESPollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, PD_Map), PD_EES_Map));

		Range &= GetEleOrder(Domain, PD_EES);

		return true;
	}

	Map GetEESPollingDriven(&PollingDrivenSet, &NullElementSet, GetEESPollingDrivenFunction);

	bool SetStatePollingDrivenFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(GetEleOrder(Range, PD_State)) = GetBoolElement(Domain);

		return true;
	}

	Map SetStaetPollingDriven(&UIntSet, &PollingDrivenSet, SetStatePollingDrivenFunction);

	bool GetStatePollingDrivenFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Domain) = GetBoolElement(GetEleOrder(Domain, PD_State));

		return true;
	}

	Map GetStatePollingDriven(&PollingDrivenSet, &UIntSet, GetStatePollingDrivenFunction);

	bool SetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PD_QuestionNode), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_QuestionNode) &= Domain;

		return true;
	}

	Map SetQuestionNodePollingDriven(&QuestionNodeSet, &PollingDrivenSet, SetQuestionNodePollingDrivenFunction);

	bool GetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain, PD_QuestionNode);

		return true;
	}

	Map GetQuestionNodePollingDriven(&PollingDrivenSet, &NullElementSet, GetQuestionNodePollingDrivenFunction);

	bool QuestionNodeConstructMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
		GetEleOrder(ParaPair, 1) |= Range;

		QuestionNodeConstructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 0));

		QuestionNodeConstructMapMapPollingDrivenFunction(
			GetEleOrder(GetEleOrder(Range, PD_QuestionNode), MapInformation), 
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 2)
		);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), RangeTree);
		QuestionNodeConstructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 1));

		return true;
	}

	Map QuestionNodeConstructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeContructMapPollingDrivenFunction);

	bool QuestionNodeDestructMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
		GetEleOrder(ParaPair, 1) |= Range;

		QuestionNodeDestructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 0));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), RangeTree);
		QuestionNodeDestructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 1));
		return true;
	}

	Map QuestionNodeDestructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeDestructMapPollingDrivenFunction);

	bool QuestionNodeConstructMapMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map QuestionNodeConstructMapMapPollingDriven(&SuperIndexSet, &NullElementSet, QuestionNodeConstructMapMapPollingDrivenFunction);

	bool QuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		using namespace RQNCMDPD_Domain;
		Element UIntElement;
		GetUIntElement(UIntElement) = 6;

		Element DomainElement;
		UIntNewElementOrderFunction(UIntElement, DomainElement);

		GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PD_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(DomainElement, EESParameter));

		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Get);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(DomainElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		return true;
	}

	Map QuestionNodeConstructMapDomainPollingDriven(&OrderedPairSet, &NullElementSet, QuestionNodeConstructMapDomainPollingDrivenFunction);

	bool RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace RQNCMDPD_Domain;
		unsigned int midI;
		unsigned int OrderSize;

		Element DomainElement;
		
		GetUIntElement(GetEleOrder(Domain, DomainUInt)) = 6;

		UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), DomainElement);

		GetEleOrder(DomainElement, EES) |= GetEleOrder(Domain, EES);
		GetEleOrder(DomainElement, DomainUInt) |= GetEleOrder(Domain, DomainUInt);
		GetEleOrder(DomainElement, EESParameter) |= GetEleOrder(Domain, EESParameter);
		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(Domain, EESGetMap);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(Domain, EESOccupyMap);

		if (ElementOrderSetTest(GetEleOrder(Domain, QuestionTreeNode), ElementOrderSet)) {
			OrderSize = GetEleOrderSize(GetEleOrder(Domain, QuestionTreeNode));
			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = OrderSize;
			UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), Range);
			for (midI = 0; midI < OrderSize; midI++){
				GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
				RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(DomainElement, GetEleOrder(Range, midI));
			}
		}
		else {
			GetEleOrder(GetEleOrder(Domain, EESParameter), 0) |= GetEleOrder(*(Element*)GetPointerElement(GetEleOrder(Domain, QuestionTreeNode)), 0);
			GetEleOrder(GetEleOrder(Domain, EESParameter), 1) |= GetEleOrder(*(Element*)GetPointerElement(GetEleOrder(Domain, QuestionTreeNode)), 1);
			GetMapElement(GetEleOrder(Domain, EESOccupyMap)).MapActive(
				GetEleOrder(Domain, EESParameter),
				GetEleOrder(Domain, EES)
			);

			GetEleOrder(GetEleOrder(Domain, EESParameter), 2) |= GetEleOrder(Domain, EES);
			GetMapElement(GetEleOrder(Domain, EESGetMap)).MapActive(
				GetEleOrder(Domain, EESParameter),
				Range
			);
		}
		return true;
	}

	Map RecursionQuestionNodeConstructMapDomainPollingDriven(&ElementOrderSet, &NullElementSet, RecursionQuestionNodeConstructMapDomainPollingDrivenFunction);;

	bool QuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		using namespace RQNCMDPD_Domain;
		Element UIntElement;
		GetUIntElement(UIntElement) = 6;

		Element DomainElement;
		UIntNewElementOrderFunction(UIntElement, DomainElement);

		GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PD_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(DomainElement, EESParameter));

		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Put);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_RelieveOccupy);

		RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(DomainElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		return true;
	}

	Map QuestionNodeDestructMapDomainPollingDriven(&ElementOrderSet, &ElementOrderSet, QuestionNodeDestructMapDomainPollingDrivenFunction);

	bool RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace RQNCMDPD_Domain;
		unsigned int midI;
		unsigned int OrderSize;

		Element DomainElement;

		GetUIntElement(GetEleOrder(Domain, DomainUInt)) = 6;

		UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), DomainElement);

		GetEleOrder(DomainElement, EES) |= GetEleOrder(Domain, EES);
		GetEleOrder(DomainElement, DomainUInt) |= GetEleOrder(Domain, DomainUInt);
		GetEleOrder(DomainElement, EESParameter) |= GetEleOrder(Domain, EESParameter);
		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(Domain, EESGetMap);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(Domain, EESOccupyMap);

		if (ElementOrderSetTest(GetEleOrder(Domain, QuestionTreeNode), ElementOrderSet)) {
			OrderSize = GetEleOrderSize(GetEleOrder(Domain, QuestionTreeNode));
			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = OrderSize;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
				RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(DomainElement, GetEleOrder(Range, midI));
			}

			ReleaseElementFunction(EmptyElement, Range);
		}
		else {
			GetEleOrder(GetEleOrder(Domain, EESParameter), 0) |= GetEleOrder(*(Element*)GetPointerElement(GetEleOrder(Domain, QuestionTreeNode)), 0);
			GetEleOrder(GetEleOrder(Domain, EESParameter), 1) |= GetEleOrder(*(Element*)GetPointerElement(GetEleOrder(Domain, QuestionTreeNode)), 1);
			GetMapElement(GetEleOrder(Domain, EESOccupyMap)).MapActive(
				GetEleOrder(Domain, EESParameter),
				GetEleOrder(Domain, EES)
			);
			
			GetEleOrder(GetEleOrder(Domain, EESParameter), 2) &= Range;
			GetMapElement(GetEleOrder(Domain, EESGetMap)).MapActive(
				GetEleOrder(Domain, EESParameter),
				GetEleOrder(Domain, EES)
			);
		}
		return true;
	}

	Map ResursionQuestionNodeDestructMapDomainPollingDriven;

	bool ReleasePollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDriven(&NullElementSet, &PollingDrivenSet, ReleasePollingDrivenFunction);
}
