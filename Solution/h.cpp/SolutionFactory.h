#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	namespace SolutionFactory_Struct {
		constexpr unsigned int SF_OrderSize = 8;

		constexpr unsigned int SF_SolutionInformation			= 0;
		constexpr unsigned int SF_QuestionFlowMap				= 1;
		constexpr unsigned int SF_AddressCreater				= 2;
		constexpr unsigned int SF_MatchMap						= 3;
		constexpr unsigned int SF_ParameterDictionaries			= 4;
		constexpr unsigned int SF_Solution						= 5;
		constexpr unsigned int SF_InformationCreaterSuperIndex	= 6;
		constexpr unsigned int SF_AddressOrder					= 7;
	}

	bool SolutionFactoryTest(Element& Ele, Set& S);

	extern Set SolutionFactory;

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactory;

	bool SetSolutionFactorySolutionInformationFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactorySolutionInformation;

	bool SetSolutionFactoryQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryQuestionFlowMap;

	bool SetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryMatchMap;

	bool GetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range);

	extern Map GetSolutionFactoryMatchMap;

	bool SetSolutionFactoryInformationCreaterSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryInformationCreaterSuperIndex;

	bool SetSolutionFactoryAddressManagerFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryAddressManager;

	bool SolutionFactoryNewSolutionFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryNewSolution;

	bool SolutionFactoryGetSolutionFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryGetSolution;

	bool SolutionFactoryAskAddressFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryAskAddress;

	bool SolutionFactoryCopyParameterInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryCopyParameterInformation;

	namespace RSFCRIF_Parameter {
		constexpr unsigned int Domain_NodeParameter		= 0;
		constexpr unsigned int Domain_Dictionaries		= 1;
		constexpr unsigned int Domain_ParaPair			= 2;
		constexpr unsigned int Domain_UInt				= 3;
		constexpr unsigned int Domain_ZeroElement		= 4;
	}

	bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range);

	extern Map RecursionSolutionFactoryConstructRealityInformation;

	bool SolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range);
	
	extern Map SolutionFactoryConstructRealityInformation;

	bool SolutionFactoryConstructRealityNodeFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryConstructRealityNode;

	bool SolutionFactoryConstructSecoundNodeOrderFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryConstructSecoundNodeOrder;

	bool SolutionFactorySecoundNodeOrderInlinkConstructFunction(Element& Domain, Element& Range);

	extern Map SolutionFactorySecoundNodeOrderAddressCreater;

	bool SolutionFactorySecoundNodeOrderAPLinkConstructFunction(Element& Domain, Element& Range);

	extern Map SolutionFactorySecoundNodeOrderAPLinkConstruct;

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionFactory;
}