#include"SandBox_ZPD.h"

namespace Q_A {
	bool NewSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = KRSPDZ_OrderNumber;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		NewUIntElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, KRSPDZ_Map)); 

		return true;
	}

	Map NewSandBoxPollingDrivenZero(&NullElementSet, &NullElementSet, NewSandBoxPollingDrivenZeroFunction);

	bool PDZConstructSandBoxPDZFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		GetEleOrder(Range, KRSPDZ_EES) |= GetEleOrder(Domain, KRSPDZ_EES);

		GetEleOrder(Range, KRSPDZ_UMapSet) |= GetEleOrder(Domain, KRSPDZ_UMapSet);

		GetEleOrder(Range, KRSPDZ_PMapSet) |= GetEleOrder(Domain, KRSPDZ_PMapSet);

		GetEleOrder(Range, KRSPDZ_Map) |= GetEleOrder(Domain, KRSPDZ_Map);

		NewQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));

		NewPollingDrivenManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDOrder));

		

		return true;
	}

	Map PDZConstructSandBoxPDZ(&PollingDrivenZero, &PollingDrivenZero, PDZConstructSandBoxPDZFunction);

	bool ReleaseSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Map));

		ReleaseKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSandBoxPollingDrivenZero(&NullElementSet, &PollingDrivenZero, ReleaseSandBoxPollingDrivenZeroFunction);
}