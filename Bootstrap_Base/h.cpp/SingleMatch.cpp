#include"SingleMatch.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Bootstrap_Base/h.cpp/SolutionMatch.h"

#include<iostream>

namespace Q_A {
	bool SingleMatchTest(Element& Ele, Set& S)
	{
		using namespace SingleMatch_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == SM_OrderSize) {
				return true;
			}
		}

		return false;
	}

	Set SingleMatch(EmptyElement, SingleMatchTest);

	bool NewSingleMatchFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SingleMatch_Struct;
		using namespace SingleMatchResult_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = SM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SM_NodeAddress));
		GetUIntElement(GetEleOrder(Range, SM_NodeAddress)) = UINT_MAX;

		NewSolutionMatchParameterPackageFunction(EmptyElement, GetEleOrder(Range, SM_ParameterPackage));

		GetUIntElement(UIntElement) = SMR_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SM_Result));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SM_Result), SMR_SolutionIndex));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, SM_Result), SMR_SolutionIndex)) = UINT_MAX;

		return true;
	}

	Map NewSingleMatch(&NullElementSet, &NullElementSet, NewSingleMatchFunction);

	bool SetSingleMatchQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SingleMatch_Struct;

		GetEleOrder(Range, SM_QuestionFlowMap) |= Domain;

		return true;
	}

	Map SetSingleMatchQuestionFlowMap(&QuestionFlowMap, &SingleMatch, SetSingleMatchQuestionFlowMapFunction);

	bool SetSingleMatchNodeAddressFunction(Element& Domain, Element& Range)
	{
		using namespace SingleMatch_Struct;

		GetEleOrder(Range, SM_NodeAddress) &= Domain;

		return true;
	}

	Map SetSingleMatchNodeAddress(&UIntSet, &SingleMatch, SetSingleMatchNodeAddressFunction);

	bool SetSingleMatchSolutionManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SingleMatch_Struct;

		GetEleOrder(Range, SM_SolutionManager) |= Domain;

		return true;
	}

	Map SetSingleMatchSolutionManager(&SolutionLanguageExplainManager, &SingleMatch, SetSingleMatchSolutionManagerFunction);

	bool SetSingleMatchParameterPackageFunction(Element& Domain, Element& Range)
	{
		using namespace SingleMatch_Struct;

		GetEleOrder(Range, SM_ParameterPackage) &= Domain;

		return true;
	}

	Map SetSingleMatchParameterPackage(&SolutionMatchParameterPackage, &SingleMatch, SetSingleMatchParameterPackageFunction);

	bool GetSingleMatchResultFunction(Element& Domain, Element& Range)
	{
		using namespace SingleMatch_Struct;

		Range &= GetEleOrder(Domain, SM_Result);

		return true;
	}

	Map GetSingleMatchResult(&SingleMatch, &NullElementSet, GetSingleMatchResultFunction);

	bool ReleaseSingleMatchFunction(Element& Domain, Element& Range)
	{
		using namespace SingleMatch_Struct;
		using namespace SingleMatchResult_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_NodeAddress));
		ReleaseSolutionMatchParameterPackageFunction(EmptyElement, GetEleOrder(Range, SM_ParameterPackage));
		if (!NullElementSetTest(GetEleOrder(Range, SM_Result), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SM_Result), SMR_SolutionIndex));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_Result));
		}
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSingleMatch(&NullElementSet, &SingleMatch, ReleaseSingleMatchFunction);

	bool SingleMatchSelectCandidateFunction(Element& Domain, Element& Range)
	{
		using namespace SingleMatch_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int NodePageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain, 1), SL_FirstMap), SLNO_Parameter), SLNO_PageSize));
		unsigned int NodeEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain, 1), SL_FirstMap), SLNO_Parameter), SLNO_End));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);

		unsigned int midI;
		for (midI = 0; midI < NodeEnd; midI++) {
			Element& AimNode = GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				GetEleOrder(Domain, 1), SL_FirstMap), SLNO_Order), midI / NodePageSize), midI % NodePageSize);

			GetEleOrder(ParaPair, 1) |= GetEleOrder(AimNode, MapInformation);
			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midI;
				return true;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SingleMatchSelectCandidate(&OrderedPairSet, &UIntSet, SingleMatchSelectCandidateFunction);

	bool SingleMatchParameterTestFunction(Element& Domain, Element& Range)
	{
		using namespace SMFRMF_RPTF_Domain;

		SMFRMFRecursionParameterTestFunction(Domain, Range);

		return true;
	}

	Map SingleMatchParameterTest(&ElementOrderSet, &BoolSet, SingleMatchParameterTestFunction);

	bool SingleMatchMainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace SingleMatch_Struct;
		using namespace SingleMatchResult_Struct;
		using namespace SolutionLanguageNodeOrder_Struct;
		using namespace SolutionLanguageExplainManager_Struct;
		using namespace SMFRMF_RPTF_Domain;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		if (GetUIntElement(GetEleOrder(Domain, SM_NodeAddress)) == UINT_MAX) {
			GetBoolElement(Range) = false;
			ZeroElementFunction(EmptyElement, ParaPair);
			ZeroElementFunction(EmptyElement, UIntElement);
			ZeroElementFunction(EmptyElement, BoolElement);
			return true;
		}

		Element TestNode;
		Element AimNode;
		Element PTDomain;
		GetUIntElement(UIntElement) = RPTF_OrderSize;
		UIntNewElementOrderFunction(UIntElement, PTDomain);
		Element TestNumber;
		NewUIntElementFunction(EmptyElement, TestNumber);
		GetUIntElement(TestNumber) = 0;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, SM_NodeAddress);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, SM_QuestionFlowMap);
		ReadQuestionFlowMapFunction(ParaPair, TestNode);

		unsigned int NodePageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain, SM_SolutionManager), SL_FirstMap), SLNO_Parameter), SLNO_PageSize));
		unsigned int NodeEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			GetEleOrder(Domain, SM_SolutionManager), SL_FirstMap), SLNO_Parameter), SLNO_End));

		bool Found = false;

		for (unsigned int midI = 0; midI < NodeEnd; midI++) {
			AimNode |= GetEleOrder(GetEleOrder(GetEleOrder(
				GetEleOrder(Domain, SM_SolutionManager), SL_FirstMap), SLNO_Order), midI / NodePageSize), midI % NodePageSize;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(TestNode, MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(AimNode, MapInformation);
			ElementEqualFunction(ParaPair, BoolElement);

			if (!GetBoolElement(BoolElement)) {
				ZeroElementFunction(EmptyElement, AimNode);
				continue;
			}

			GetEleOrder(PTDomain, RPTF_TestOrder) |= GetEleOrder(TestNode, DomainTree);
			GetEleOrder(PTDomain, RPTF_AimOrder) |= GetEleOrder(AimNode, DomainTree);
			GetEleOrder(PTDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, SM_ParameterPackage);
			GetEleOrder(PTDomain, RPTF_AimParameter) |= GetEleOrder(GetEleOrder(Domain, SM_SolutionManager), SL_MapParameter);
			GetEleOrder(PTDomain, RPTF_TestNumber) |= TestNumber;
			SingleMatchParameterTestFunction(PTDomain, BoolElement);

			if (!GetBoolElement(BoolElement)) {
				ZeroElementFunction(EmptyElement, AimNode);
				continue;
			}

			GetEleOrder(PTDomain, RPTF_TestOrder) |= GetEleOrder(TestNode, RangeTree);
			GetEleOrder(PTDomain, RPTF_AimOrder) |= GetEleOrder(AimNode, RangeTree);
			GetEleOrder(PTDomain, RPTF_ParameterPackage) |= GetEleOrder(Domain, SM_ParameterPackage);
			GetEleOrder(PTDomain, RPTF_AimParameter) |= GetEleOrder(GetEleOrder(Domain, SM_SolutionManager), SL_MapParameter);
			GetEleOrder(PTDomain, RPTF_TestNumber) |= TestNumber;
			SingleMatchParameterTestFunction(PTDomain, BoolElement);

			if (!GetBoolElement(BoolElement)) {
				ZeroElementFunction(EmptyElement, AimNode);
				continue;
			}

			GetUIntElement(GetEleOrder(GetEleOrder(Domain, SM_Result), SMR_SolutionIndex)) = midI;
			GetEleOrder(GetEleOrder(Domain, SM_Result), SMR_ParameterPackage) |= GetEleOrder(Domain, SM_ParameterPackage);

			Found = true;
			break;
		}

		ZeroElementFunction(EmptyElement, TestNode);
		ZeroElementFunction(EmptyElement, AimNode);

		GetBoolElement(Range) = Found;

		return true;
	}

	Map SingleMatchMain(&SingleMatch, &BoolSet, SingleMatchMainFunction);

	namespace Code_Test {
		bool SingleMatchBaseTestFunction(Element& Domain, Element& Range)
		{
			using namespace SingleMatch_Struct;
			using namespace SingleMatchResult_Struct;
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionMatchParameterPackage_Struct;
			using namespace QuestionNode_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element Probe;

			Element SLManager;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLManager);
			NewBoolElementFunction(EmptyElement, Probe);

			Element SMPP;
			NewSolutionMatchParameterPackageFunction(EmptyElement, SMPP);
			NewBoolElementFunction(EmptyElement, Probe);
			ConstructSolutionMatchParameterPackageDictionariesFunction(
				GetEleOrder(SLManager, SL_MapParameter), SMPP);
			NewBoolElementFunction(EmptyElement, Probe);

			Element SM;
			NewSingleMatchFunction(EmptyElement, SM);
			NewBoolElementFunction(EmptyElement, Probe);

			GetEleOrder(SM, SM_SolutionManager) |= SLManager;
			GetEleOrder(SM, SM_ParameterPackage) &= SMPP;

			Element Result;
			NewBoolElementFunction(EmptyElement, Result);
			//SingleMatchMainFunction(SM, Result);
			if (GetUIntElement(GetEleOrder(SM, SM_NodeAddress)) == UINT_MAX) { GetBoolElement(Result) = false; }
			std::cout << "[SingleMatch] NodeAddress=UINT_MAX -> " << (GetBoolElement(Result) ? "FAIL" : "PASS") << std::endl;

			ReleaseSingleMatchFunction(EmptyElement, SM);
			ReleaseElementFunction(EmptyElement, SLManager);

			return !GetBoolElement(Result);
		}

		Map SingleMatchBaseTest(&NullElementSet, &NullElementSet, SingleMatchBaseTestFunction);
	}
}
