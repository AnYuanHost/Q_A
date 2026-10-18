#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	namespace SingleMatch_Struct {
		constexpr unsigned int SM_QuestionFlowMap	= 0;
		constexpr unsigned int SM_NodeAddress		= 1;
		constexpr unsigned int SM_SolutionManager	= 2;
		constexpr unsigned int SM_ParameterPackage	= 3;
		constexpr unsigned int SM_Result			= 4;
		constexpr unsigned int SM_OrderSize			= 5;
	}

	namespace SingleMatchResult_Struct {
		constexpr unsigned int SMR_SolutionIndex		= 0;
		constexpr unsigned int SMR_ParameterPackage		= 1;
		constexpr unsigned int SMR_OrderSize			= 2;
	}

	bool SingleMatchTest(Element& Ele, Set& S);
	extern Set SingleMatch;

	bool NewSingleMatchFunction(Element& Domain, Element& Range);
	extern Map NewSingleMatch;

	bool SetSingleMatchQuestionFlowMapFunction(Element& Domain, Element& Range);
	extern Map SetSingleMatchQuestionFlowMap;

	bool SetSingleMatchNodeAddressFunction(Element& Domain, Element& Range);
	extern Map SetSingleMatchNodeAddress;

	bool SetSingleMatchSolutionManagerFunction(Element& Domain, Element& Range);
	extern Map SetSingleMatchSolutionManager;

	bool SetSingleMatchParameterPackageFunction(Element& Domain, Element& Range);
	extern Map SetSingleMatchParameterPackage;

	bool GetSingleMatchResultFunction(Element& Domain, Element& Range);
	extern Map GetSingleMatchResult;

	bool ReleaseSingleMatchFunction(Element& Domain, Element& Range);
	extern Map ReleaseSingleMatch;

	bool SingleMatchParameterTestFunction(Element& Domain, Element& Range);
	extern Map SingleMatchParameterTest;

	bool SingleMatchSelectCandidateFunction(Element& Domain, Element& Range);
	extern Map SingleMatchSelectCandidate;

	bool SingleMatchMainFunction(Element& Domain, Element& Range);
	extern Map SingleMatchMain;

	namespace Code_Test {
		bool SingleMatchBaseTestFunction(Element& Domain, Element& Range);
		extern Map SingleMatchBaseTest;
	}
}
