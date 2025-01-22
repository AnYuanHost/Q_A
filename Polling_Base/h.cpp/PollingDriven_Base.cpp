#include "PollingDriven_Base.h"

namespace Q_A {
	using namespace PollingDriven_Struct;
	using namespace PollingDriven_StateCode;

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

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, PD_NodeAddress));
		GetUIntElement(GetEleOrder(Range, PD_NodeAddress)) = UINT_MAX;

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Free;

		NewActiveMapFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PD_Map));

		return true;
	}

	Map NewPollingDriven(&NullElementSet, &NullElementSet, NewPollingDrivenFunction);

	bool SetPollingDrivenNodeAddressFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, PD_NodeAddress)) = GetUIntElement(Domain);

		return true;
	}

	Map SetPollingDrivenNodeAddress(&UIntSet, &PollingDrivenSet, SetPollingDrivenNodeAddressFunction);
	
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

	Map SetStatePollingDriven(&UIntSet, &PollingDrivenSet, SetStatePollingDrivenFunction);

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

		GetEleOrder(Range, PD_QuestionNode) |= Domain;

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

	Map QuestionNodeConstructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeConstructMapPollingDrivenFunction);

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
		SuperIndexToElementRQFunction(Domain, Range);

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

	Map RecursionQuestionNodeDestructMapDomainPollingDriven(&ElementOrderSet, &ElementOrderSet, RecursionQuestionNodeDestructMapDomainPollingDrivenFunction);

	bool PollingDrivenMainFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Wait;

		QuestionNodeConstructMapPollingDrivenFunction(EmptyElement, Range);

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Active;

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PD_Map), PD_Thread_Map), PD_Thread_Active)).MapActive(
			GetEleOrder(Range, PD_MapElement),
			GetEleOrder(Range, PD_Thread)
		);

		return true;
	}

	Map PollingDrivenMain(&NullElementSet, &PollingDrivenSet, PollingDrivenMainFunction);

	bool PollingDrivenComplateFunction(Element& Domain, Element& Range)
	{
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PD_Map), PD_Thread_Map), PD_Thread_Release)).MapActive(
			EmptyElement,
			GetEleOrder(Range, PD_Thread)
		);

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Processed;

		QuestionNodeDestructMapPollingDrivenFunction(EmptyElement, Range);

		return true;
	}

	Map PollingDrivenComplate(&NullElementSet, &PollingDrivenSet, PollingDrivenComplateFunction);

	bool PollingDrivenComplateTestFunction(Element& Domain, Element& Range)
	{
		return GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_Thread_Map), PD_Thread_Test)).MapActive(
			GetEleOrder(Domain, PD_Thread),
			Range
		);
	}

	Map PollingDrivenComplateTest(&PollingDrivenSet, &BoolSet, PollingDrivenComplateTestFunction);

	bool ReleasePollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_NodeAddress));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDriven(&NullElementSet, &PollingDrivenSet, ReleasePollingDrivenFunction);
}
