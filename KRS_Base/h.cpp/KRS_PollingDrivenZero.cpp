#include "KRS_PollingDrivenZero.h"

namespace Q_A {
	using namespace KRSPollingDrivenZero_Struct;

	bool KRSPollingDrivenZeroTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			return true;
		}
		return false;
	}

	Set KESPollingDrivenZero(EmptyElement, KRSPollingDrivenZeroTest);

	bool NewKRSPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 10;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewActiveMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_Map));

		NewKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManage));

		return true;
	}

	Map NewKRSPollingDrivenZero(&NullElementSet, &NullElementSet, NewKRSPollingDrivenZeroFunction);

	bool SetKRSPollingDrivenZeroEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_EES) &= GetEleOrder(Domain, 0);

		GetEleOrder(GetEleOrder(Range, KRSPDZ_Map), KRSPDZ_EES_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetKRSPollingDrivenZeroEES(&OrderedPairSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroEESFunction);

	bool SetKRSPollingDrivenZeroQuestionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_QuestionMap), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_QuestionMap) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroQuestionMap(&QuestionFlowMap, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroQuestionMapFunction);

	bool SetKRSPollingDrivenZeroPipelineFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_Pipeline), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_Pipeline) |= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroPipeline(&KRS_PDZ_Pipe, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroPipelineFunction);

	bool SetKRSPollingDrivenZeroUniversalMapSearcherFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_UMapSet), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_UMapSet) |= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroUniversalMapSearcher(&UniversalSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroUniversalMapSearcherFunction);

	bool SetKRSPollingDrivenZeroPrivateMapSearcherFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, KRSPDZ_PMapSet), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, KRSPDZ_PMapSet) |= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroPrivateMapSearcher(&UniversalSet, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroPrivateMapSearcherFunction);

	bool SetKRSPollingDrivenZeroRecursionMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionGraph) &= Domain;

		return true;
	}

	Map SetKRSPollingDrivenZeroRecursionMap(&UQuestionFlowMap, &KRSPollingDrivenZero, SetKRSPollingDrivenZeroRecursionMapFunction);

	bool ReleaseKRSPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Map));

		ReleaseKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManage));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseKRSPollingDrivenZero(&NullElement, &KRSPollingDrivenZero, ReleaseKRSPollingDrivenZeroFunction);
}