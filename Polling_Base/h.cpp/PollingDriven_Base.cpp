#include "PollingDriven_Base.h"

namespace Q_A {
	bool PollingDrivenSetTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set PollingDrivenSet(EmptyElement, PollingDrivenSetTest);

	bool NewPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 7;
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
