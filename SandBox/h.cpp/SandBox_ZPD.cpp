#include"SandBox_ZPD.h"

#include"Polling_Base\h.cpp\All_Polling_Base.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Solution/h.cpp/All_Solution.h"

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

	bool InitializeSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		KRSPollingDrivenZeroConstructQuestionFlowMapFunction(EmptyElement, Range);

		NewPollingDrivenManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDManager));

		NewKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManager));

		KRSPollingDrivenZeroConstructRecursionFlowMapFunction(EmptyElement, Range);

		return false; 
	}

	Map InitializeSandBoxPollingDrivenZero(&NullElementSet, &KRSPollingDrivenZero, InitializeSandBoxPollingDrivenZeroFunction);

	bool PDZConstructSandBoxPDZFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		GetEleOrder(Range, KRSPDZ_EES) |= GetEleOrder(Domain, KRSPDZ_EES);

		GetEleOrder(Range, KRSPDZ_UMapSet) |= GetEleOrder(Domain, KRSPDZ_UMapSet);

		GetEleOrder(Range, KRSPDZ_PMapSet) |= GetEleOrder(Domain, KRSPDZ_PMapSet);

		GetEleOrder(Range, KRSPDZ_Map) |= GetEleOrder(Domain, KRSPDZ_Map);

		return true;
	}

	Map PDZConstructSandBoxPDZ(&PollingDrivenZero, &PollingDrivenZero, PDZConstructSandBoxPDZFunction);

	bool DestructSandBoxPDZQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));

		ReleasePollingDrivenManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_PDManager));

		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionMap));

		ReleaseKRSSolutionManagerFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_SolutionManager));

		return true;
	}

	bool ReleaseSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_ActiveMap));

		ReleaseQuestionFlowMapFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_QuestionMap));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_RecursionOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, KRSPDZ_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSandBoxPollingDrivenZero(&NullElementSet, &PollingDrivenZero, ReleaseSandBoxPollingDrivenZeroFunction);
}